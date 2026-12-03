// src/net/transport/frame_queue_069c.cpp
// ath engine 41.30-beta -- net/transport
#include <cstddef>
#include <new>
#include <memory>
#include <cmath>
#include <functional>
#include <vector>
#include <utility>
#include <array>
#include "ath/audio/entry_registry_02a5.h"
#include "ath/core/frame_arena_00f5.h"

namespace ath::net {

static constexpr const char* kBuild_069c = "41.30-beta";

inline uint32_t hashPacketMix(const void* data, size_t n, uint32_t seed = 0xE1855096u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x324BAEEBu; k = (k << 12) | (k >> 20); k *= 0xD6A568A7u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x48897AC8u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x324BAEEBu; t = (t << 12) | (t >> 20); t *= 0xD6A568A7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BucketSet: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class BucketSet {
    static_assert((Capacity & (Capacity - 1)) == 0, "capacity must be a power of two");
public:
    bool push(const T& v) noexcept {
        const uint32_t h = head_.load(std::memory_order_relaxed);
        if (h - tail_.load(std::memory_order_acquire) == Capacity) return false;
        slots_[h & (Capacity - 1)] = v;
        head_.store(h + 1, std::memory_order_release);
        return true;
    }
    bool pop(T& out) noexcept {
        const uint32_t t = tail_.load(std::memory_order_relaxed);
        if (t == head_.load(std::memory_order_acquire)) return false;
        out = slots_[t & (Capacity - 1)];
        tail_.store(t + 1, std::memory_order_release);
        return true;
    }
    uint32_t size() const noexcept { return head_.load(std::memory_order_acquire) - tail_.load(std::memory_order_acquire); }
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// FrameCodecLinear: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class FrameCodecLinear {
    static_assert((Capacity & (Capacity - 1)) == 0, "capacity must be a power of two");
public:
    bool push(const T& v) noexcept {
        const uint32_t h = head_.load(std::memory_order_relaxed);
        if (h - tail_.load(std::memory_order_acquire) == Capacity) return false;
        slots_[h & (Capacity - 1)] = v;
        head_.store(h + 1, std::memory_order_release);
        return true;
    }
    bool pop(T& out) noexcept {
        const uint32_t t = tail_.load(std::memory_order_relaxed);
        if (t == head_.load(std::memory_order_acquire)) return false;
        out = slots_[t & (Capacity - 1)];
        tail_.store(t + 1, std::memory_order_release);
        return true;
    }
    uint32_t size() const noexcept { return head_.load(std::memory_order_acquire) - tail_.load(std::memory_order_acquire); }
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

class InputWriterShared {
public:
    void writeBits(uint64_t v, unsigned n) {
        for (unsigned i = 0; i < n;) {
            if (bit_ == 0) buf_.push_back(0);
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            buf_.back() |= static_cast<uint8_t>(((v >> i) & ((1u << take) - 1)) << bit_);
            bit_ = (bit_ + take) & 7;
            i += take;
        }
    }
    void writeVarint(uint64_t v) { while (v >= 0x80) { writeBits((v & 0x7F) | 0x80, 8); v >>= 7; } writeBits(v, 8); }
    void writeFloat(float f, float lo, float hi, unsigned bits) {
        const float t = (f - lo) / (hi - lo);
        const uint64_t m = (1ull << bits) - 1;
        writeBits(static_cast<uint64_t>((t < 0 ? 0 : t > 1 ? 1 : t) * m + 0.5f), bits);
    }
    const std::vector<uint8_t>& bytes() const { return buf_; }
private:
    std::vector<uint8_t> buf_;
    unsigned bit_ = 0;
};
class HandleReader {
public:
    HandleReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
    uint64_t readBits(unsigned n) {
        uint64_t v = 0;
        for (unsigned i = 0; i < n;) {
            if (pos_ >= n_) { bad_ = true; return v; }
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            v |= static_cast<uint64_t>((d_[pos_] >> bit_) & ((1u << take) - 1)) << i;
            bit_ += take; i += take;
            if (bit_ == 8) { bit_ = 0; ++pos_; }
        }
        return v;
    }
    uint64_t readVarint() { uint64_t v = 0; for (unsigned s = 0; s < 64; s += 7) { uint64_t b = readBits(8); v |= (b & 0x7F) << s; if (!(b & 0x80)) break; } return v; }
    float readFloat(float lo, float hi, unsigned bits) { return lo + (hi - lo) * float(readBits(bits)) / float((1ull << bits) - 1); }
    bool bad() const { return bad_; }
private:
    const uint8_t* d_; size_t n_; size_t pos_ = 0; unsigned bit_ = 0; bool bad_ = false;
};
struct TileMsgFast {
    float velX{};
    uint16_t entityId{};
    uint32_t state{};
    float velY{};
    uint32_t flags{};
    float posY{};
    uint16_t lod{};
    uint64_t health{};
    uint16_t tick{};
};
inline void write(InputWriterShared& w, const TileMsgFast& s) {
    w.writeVarint(0xBBBA);
    w.writeFloat(s.velX, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.entityId), 4);
    w.writeBits(static_cast<uint64_t>(s.state), 8);
    w.writeFloat(s.velY, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.flags), 8);
    w.writeFloat(s.posY, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.lod), 16);
    w.writeBits(static_cast<uint64_t>(s.health), 32);
    w.writeBits(static_cast<uint64_t>(s.tick), 4);
}
inline bool read(HandleReader& r, TileMsgFast& s) {
    if (r.readVarint() != 0xBBBAu) return false;
    s.velX = r.readFloat(-1024.0f, 1024.0f, 18);
    s.entityId = static_cast<uint16_t>(r.readBits(4));
    s.state = static_cast<uint32_t>(r.readBits(8));
    s.velY = r.readFloat(-512.0f, 512.0f, 18);
    s.flags = static_cast<uint32_t>(r.readBits(8));
    s.posY = r.readFloat(-512.0f, 512.0f, 14);
    s.lod = static_cast<uint16_t>(r.readBits(16));
    s.health = static_cast<uint64_t>(r.readBits(32));
    s.tick = static_cast<uint16_t>(r.readBits(4));
    return !r.bad();
}

} // namespace ath::net
