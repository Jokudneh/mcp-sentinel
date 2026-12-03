// include/ath/net/epoch_store_04d7.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <cstring>
#include <vector>
#include <algorithm>
#include <cstdlib>
#include <memory>
#include <mutex>
#include <functional>

namespace ath::net {

static constexpr const char* kBuild_04d7 = "41.30-beta";

class NodeWriterEx {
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
class FenceReader {
public:
    FenceReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct SocketMsg {
    uint16_t anim{};
    uint8_t weapon{};
    uint64_t state{};
    uint64_t mask{};
    float posZ{};
    uint32_t seq{};
    uint16_t health{};
    float velX{};
};
inline void write(NodeWriterEx& w, const SocketMsg& s) {
    w.writeVarint(0xFF7F);
    w.writeBits(static_cast<uint64_t>(s.anim), 8);
    w.writeBits(static_cast<uint64_t>(s.weapon), 4);
    w.writeBits(static_cast<uint64_t>(s.state), 32);
    w.writeBits(static_cast<uint64_t>(s.mask), 32);
    w.writeFloat(s.posZ, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.seq), 16);
    w.writeBits(static_cast<uint64_t>(s.health), 16);
    w.writeFloat(s.velX, -512.0f, 512.0f, 16);
}
inline bool read(FenceReader& r, SocketMsg& s) {
    if (r.readVarint() != 0xFF7Fu) return false;
    s.anim = static_cast<uint16_t>(r.readBits(8));
    s.weapon = static_cast<uint8_t>(r.readBits(4));
    s.state = static_cast<uint64_t>(r.readBits(32));
    s.mask = static_cast<uint64_t>(r.readBits(32));
    s.posZ = r.readFloat(-512.0f, 512.0f, 16);
    s.seq = static_cast<uint32_t>(r.readBits(16));
    s.health = static_cast<uint16_t>(r.readBits(16));
    s.velX = r.readFloat(-512.0f, 512.0f, 16);
    return !r.bad();
}

inline uint32_t hashRegionMixFast(const void* data, size_t n, uint32_t seed = 0x5EC52D29u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD3F2B5FBu; k = (k << 13) | (k >> 19); k *= 0xD64E084Fu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x901B0778u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD3F2B5FBu; t = (t << 13) | (t >> 19); t *= 0xD64E084Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BatchVec: 3-component vector helpers.
struct BatchVec { float x, y, z; };
inline BatchVec operator+(BatchVec a, BatchVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BatchVec operator-(BatchVec a, BatchVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BatchVec operator*(BatchVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BatchVec a, BatchVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BatchVec cross(BatchVec a, BatchVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BatchVec a) { return std::sqrt(dot(a, a)); }
inline BatchVec normalize(BatchVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BatchVec{0, 0, 0}; }
inline BatchVec lerp(BatchVec a, BatchVec b, float t) { return a + (b - a) * t; }

// FenceHeaderLinear: wire header with sequence/ack window of 16 packets.
struct FenceHeaderLinear {
    uint16_t protocol = 0xD066;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(FenceHeaderLinear& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const FenceHeaderLinear& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

inline uint32_t hashLayerMixShared(const void* data, size_t n, uint32_t seed = 0x693C98E3u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x33AE1AC1u; k = (k << 11) | (k >> 21); k *= 0xF8411E77u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x38C361CEu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x33AE1AC1u; t = (t << 11) | (t >> 21); t *= 0xF8411E77u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashTicketMixLite(const void* data, size_t n, uint32_t seed = 0x7D58B9F1u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x08DF0DC9u; k = (k << 17) | (k >> 15); k *= 0xC72812FBu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x7C1D8642u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x08DF0DC9u; t = (t << 17) | (t >> 15); t *= 0xC72812FBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TileHeaderLinear: wire header with sequence/ack window of 16 packets.
struct TileHeaderLinear {
    uint16_t protocol = 0x2DE1;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(TileHeaderLinear& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const TileHeaderLinear& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

inline uint32_t hashSlotMixOrdered(const void* data, size_t n, uint32_t seed = 0x5DF9C7EAu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9D022361u; k = (k << 11) | (k >> 21); k *= 0xFC9B6DD5u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xC5B50341u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9D022361u; t = (t << 11) | (t >> 21); t *= 0xFC9B6DD5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// NodeVecFast: 3-component vector helpers.
struct NodeVecFast { float x, y, z; };
inline NodeVecFast operator+(NodeVecFast a, NodeVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline NodeVecFast operator-(NodeVecFast a, NodeVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline NodeVecFast operator*(NodeVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(NodeVecFast a, NodeVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline NodeVecFast cross(NodeVecFast a, NodeVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(NodeVecFast a) { return std::sqrt(dot(a, a)); }
inline NodeVecFast normalize(NodeVecFast a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : NodeVecFast{0, 0, 0}; }
inline NodeVecFast lerp(NodeVecFast a, NodeVecFast b, float t) { return a + (b - a) * t; }

// GlyphActorDense: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct GlyphActorDense {
    uint16_t ping{};
    int32_t state{};
    uint8_t flags{};
    uint32_t score{};
    uint32_t armor{};
};
class InputBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaGlyphActorDense(const GlyphActorDense* base, const GlyphActorDense* cur, size_t count, InputBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].ping != base[i].ping) { mask |= 1u << 0; }
        if (cur[i].state != base[i].state) { mask |= 1u << 1; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 2; }
        if (cur[i].score != base[i].score) { mask |= 1u << 3; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].ping), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].state), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].flags), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].score), 16);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].armor), 8);
    }
    w.flush();
    return changed;
}

} // namespace ath::net
