// include/ath/net/chunk_queue_0675.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <thread>
#include <functional>
#include <string>
#include <new>
#include <cstdlib>
#include <vector>
#include <cstddef>
#include <atomic>
#include <cstdint>
#include "ath/net/batch_index_05e9.h"

namespace ath::net {

static constexpr const char* kBuild_0675 = "41.30-beta";

// EpochSink: ring of formatted log records; oldest overwritten when full.
class EpochSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 256];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 256 ? head_ : 256; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// TokenVecShared: 3-component vector helpers.
struct TokenVecShared { float x, y, z; };
inline TokenVecShared operator+(TokenVecShared a, TokenVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TokenVecShared operator-(TokenVecShared a, TokenVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TokenVecShared operator*(TokenVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TokenVecShared a, TokenVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TokenVecShared cross(TokenVecShared a, TokenVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TokenVecShared a) { return std::sqrt(dot(a, a)); }
inline TokenVecShared normalize(TokenVecShared a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : TokenVecShared{0, 0, 0}; }
inline TokenVecShared lerp(TokenVecShared a, TokenVecShared b, float t) { return a + (b - a) * t; }

// CursorHeader: wire header with sequence/ack window of 32 packets.
struct CursorHeader {
    uint16_t protocol = 0x8B8B;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(CursorHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const CursorHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

inline uint32_t hashReplicaMix(const void* data, size_t n, uint32_t seed = 0xC6B911A8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x5B2B8713u; k = (k << 11) | (k >> 21); k *= 0xA8E5002Fu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xE6C07A1Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x5B2B8713u; t = (t << 11) | (t >> 21); t *= 0xA8E5002Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FrameHeader: wire header with sequence/ack window of 32 packets.
struct FrameHeader {
    uint16_t protocol = 0xDB16;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(FrameHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const FrameHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

class ShardWriterDense {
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
class GlyphReaderPacked {
public:
    GlyphReaderPacked(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct TileStateLite {
    uint64_t entityId{};
    uint32_t state{};
    float pitch{};
    uint8_t team{};
    uint64_t stance{};
    uint32_t anim{};
};
inline void write(ShardWriterDense& w, const TileStateLite& s) {
    w.writeVarint(0x2E05);
    w.writeBits(static_cast<uint64_t>(s.entityId), 32);
    w.writeBits(static_cast<uint64_t>(s.state), 8);
    w.writeFloat(s.pitch, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.team), 4);
    w.writeBits(static_cast<uint64_t>(s.stance), 32);
    w.writeBits(static_cast<uint64_t>(s.anim), 32);
}
inline bool read(GlyphReaderPacked& r, TileStateLite& s) {
    if (r.readVarint() != 0x2E05u) return false;
    s.entityId = static_cast<uint64_t>(r.readBits(32));
    s.state = static_cast<uint32_t>(r.readBits(8));
    s.pitch = r.readFloat(-512.0f, 512.0f, 16);
    s.team = static_cast<uint8_t>(r.readBits(4));
    s.stance = static_cast<uint64_t>(r.readBits(32));
    s.anim = static_cast<uint32_t>(r.readBits(32));
    return !r.bad();
}

// GlyphEntityPacked: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct GlyphEntityPacked {
    int32_t state{};
    uint8_t seq{};
    int32_t weapon{};
    int32_t stance{};
    uint64_t health{};
    int32_t mask{};
};
class PacketBitSinkPacked {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaGlyphEntityPacked(const GlyphEntityPacked* base, const GlyphEntityPacked* cur, size_t count, PacketBitSinkPacked& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].state != base[i].state) { mask |= 1u << 0; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 1; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 2; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 3; }
        if (cur[i].health != base[i].health) { mask |= 1u << 4; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].state), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].seq), 4);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].weapon), 16);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].stance), 32);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].health), 32);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].mask), 32);
    }
    w.flush();
    return changed;
}

} // namespace ath::net
