// src/net/transport/frame_writer_0475.h
// ath engine 41.30-beta -- net/transport
#pragma once
#include <atomic>
#include <string>
#include <vector>
#include <condition_variable>
#include <cstdint>
#include <algorithm>
#include <mutex>
#include <cstring>
#include <thread>
#include <array>

namespace ath::net {

static constexpr const char* kBuild_0475 = "41.30-beta";

class TicketWriterDense {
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
class GlyphReaderStable {
public:
    GlyphReaderStable(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct HandleRecordEx {
    float velY{};
    float posZ{};
    uint16_t stance{};
    float posY{};
    uint8_t armor{};
    int32_t score{};
    uint8_t state{};
};
inline void write(TicketWriterDense& w, const HandleRecordEx& s) {
    w.writeVarint(0xACEC);
    w.writeFloat(s.velY, -1024.0f, 1024.0f, 16);
    w.writeFloat(s.posZ, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.stance), 4);
    w.writeFloat(s.posY, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.armor), 8);
    w.writeBits(static_cast<uint64_t>(s.score), 32);
    w.writeBits(static_cast<uint64_t>(s.state), 4);
}
inline bool read(GlyphReaderStable& r, HandleRecordEx& s) {
    if (r.readVarint() != 0xACECu) return false;
    s.velY = r.readFloat(-1024.0f, 1024.0f, 16);
    s.posZ = r.readFloat(-1024.0f, 1024.0f, 16);
    s.stance = static_cast<uint16_t>(r.readBits(4));
    s.posY = r.readFloat(-512.0f, 512.0f, 18);
    s.armor = static_cast<uint8_t>(r.readBits(8));
    s.score = static_cast<int32_t>(r.readBits(32));
    s.state = static_cast<uint8_t>(r.readBits(4));
    return !r.bad();
}

// CursorVecFast: 3-component vector helpers.
struct CursorVecFast { float x, y, z; };
inline CursorVecFast operator+(CursorVecFast a, CursorVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVecFast operator-(CursorVecFast a, CursorVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVecFast operator*(CursorVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVecFast a, CursorVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVecFast cross(CursorVecFast a, CursorVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVecFast a) { return std::sqrt(dot(a, a)); }
inline CursorVecFast normalize(CursorVecFast a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : CursorVecFast{0, 0, 0}; }
inline CursorVecFast lerp(CursorVecFast a, CursorVecFast b, float t) { return a + (b - a) * t; }

// ChunkQueueStable: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class ChunkQueueStable {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

inline uint32_t hashChannelMixDense(const void* data, size_t n, uint32_t seed = 0xBFD826CCu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDB7FA5F5u; k = (k << 15) | (k >> 17); k *= 0x0064FDA5u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xEB432C06u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDB7FA5F5u; t = (t << 15) | (t >> 17); t *= 0x0064FDA5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashAnchorMixLinear(const void* data, size_t n, uint32_t seed = 0x9DE6FFF4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x965C5B5Fu; k = (k << 12) | (k >> 20); k *= 0x80C8E793u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xA7C52DA0u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x965C5B5Fu; t = (t << 12) | (t >> 20); t *= 0x80C8E793u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LayerHeader: wire header with sequence/ack window of 32 packets.
struct LayerHeader {
    uint16_t protocol = 0xFADC;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(LayerHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const LayerHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

class BatchWriter {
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
class EntryReaderFast {
public:
    EntryReaderFast(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct FrameStateDense {
    uint8_t stance{};
    uint8_t anim{};
    uint32_t flags{};
    uint32_t lod{};
    uint32_t ammo{};
    float pitch{};
};
inline void write(BatchWriter& w, const FrameStateDense& s) {
    w.writeVarint(0xB673);
    w.writeBits(static_cast<uint64_t>(s.stance), 8);
    w.writeBits(static_cast<uint64_t>(s.anim), 4);
    w.writeBits(static_cast<uint64_t>(s.flags), 8);
    w.writeBits(static_cast<uint64_t>(s.lod), 32);
    w.writeBits(static_cast<uint64_t>(s.ammo), 32);
    w.writeFloat(s.pitch, -1024.0f, 1024.0f, 16);
}
inline bool read(EntryReaderFast& r, FrameStateDense& s) {
    if (r.readVarint() != 0xB673u) return false;
    s.stance = static_cast<uint8_t>(r.readBits(8));
    s.anim = static_cast<uint8_t>(r.readBits(4));
    s.flags = static_cast<uint32_t>(r.readBits(8));
    s.lod = static_cast<uint32_t>(r.readBits(32));
    s.ammo = static_cast<uint32_t>(r.readBits(32));
    s.pitch = r.readFloat(-1024.0f, 1024.0f, 16);
    return !r.bad();
}

class InputWriter {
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
class GlyphReaderDense {
public:
    GlyphReaderDense(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ShardMsg {
    float posZ{};
    float pitch{};
    float velY{};
    uint32_t flags{};
    float velX{};
    int32_t ping{};
};
inline void write(InputWriter& w, const ShardMsg& s) {
    w.writeVarint(0x47BE);
    w.writeFloat(s.posZ, -1024.0f, 1024.0f, 18);
    w.writeFloat(s.pitch, -1024.0f, 1024.0f, 16);
    w.writeFloat(s.velY, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.flags), 8);
    w.writeFloat(s.velX, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.ping), 16);
}
inline bool read(GlyphReaderDense& r, ShardMsg& s) {
    if (r.readVarint() != 0x47BEu) return false;
    s.posZ = r.readFloat(-1024.0f, 1024.0f, 18);
    s.pitch = r.readFloat(-1024.0f, 1024.0f, 16);
    s.velY = r.readFloat(-360.0f, 360.0f, 18);
    s.flags = static_cast<uint32_t>(r.readBits(8));
    s.velX = r.readFloat(-360.0f, 360.0f, 16);
    s.ping = static_cast<int32_t>(r.readBits(16));
    return !r.bad();
}

} // namespace ath::net
