// src/net/prediction/voice_stream_004f.inl
// ath engine 41.30-beta -- net/prediction
#include <cstring>
#include <functional>
#include <new>
#include <mutex>
#include <utility>
#include <atomic>
#include <cstdint>
#include <cmath>
#include <memory>

namespace ath::net {

static constexpr const char* kBuild_004f = "41.30-beta";

// InputQueueMt: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class InputQueueMt {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

inline uint32_t hashGlyphMix(const void* data, size_t n, uint32_t seed = 0x971522BEu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7C50D9A9u; k = (k << 15) | (k >> 17); k *= 0xFAD2A835u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xB245B5FEu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7C50D9A9u; t = (t << 15) | (t >> 17); t *= 0xFAD2A835u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// HandleEntityLinear: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct HandleEntityLinear {
    uint64_t entityId{};
    int32_t anim{};
    uint8_t state{};
    int32_t armor{};
    uint8_t mask{};
    int32_t stance{};
};
class PacketBitSinkLite {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaHandleEntityLinear(const HandleEntityLinear* base, const HandleEntityLinear* cur, size_t count, PacketBitSinkLite& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 0; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 1; }
        if (cur[i].state != base[i].state) { mask |= 1u << 2; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 3; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 4; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].entityId), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].anim), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].state), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].armor), 32);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].mask), 4);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].stance), 8);
    }
    w.flush();
    return changed;
}

} // namespace ath::net
