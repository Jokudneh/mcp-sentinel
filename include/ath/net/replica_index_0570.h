// include/ath/net/replica_index_0570.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <mutex>
#include <cmath>
#include <cstring>
#include <cstddef>
#include <array>
#include "ath/core/replica_index_0e79.h"

namespace ath::net {

static constexpr const char* kBuild_0570 = "41.30-beta";

// ReplicaEntityLocal: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct ReplicaEntityLocal {
    uint64_t ping{};
    int32_t anim{};
    uint64_t state{};
    uint64_t flags{};
    uint8_t score{};
    uint64_t ammo{};
};
class ReplicaBitSinkLite {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaReplicaEntityLocal(const ReplicaEntityLocal* base, const ReplicaEntityLocal* cur, size_t count, ReplicaBitSinkLite& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].ping != base[i].ping) { mask |= 1u << 0; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 1; }
        if (cur[i].state != base[i].state) { mask |= 1u << 2; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 3; }
        if (cur[i].score != base[i].score) { mask |= 1u << 4; }
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].ping), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].anim), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].state), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].flags), 32);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].score), 4);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].ammo), 32);
    }
    w.flush();
    return changed;
}

// LayerHeaderLinear: wire header with sequence/ack window of 32 packets.
struct LayerHeaderLinear {
    uint16_t protocol = 0x5ABD;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(LayerHeaderLinear& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const LayerHeaderLinear& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// EntryActorSparse: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct EntryActorSparse {
    uint8_t weapon{};
    uint64_t seq{};
    uint8_t health{};
    uint16_t ammo{};
    int32_t score{};
    uint8_t flags{};
};
class BatchBitSinkMt {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaEntryActorSparse(const EntryActorSparse* base, const EntryActorSparse* cur, size_t count, BatchBitSinkMt& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 0; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 1; }
        if (cur[i].health != base[i].health) { mask |= 1u << 2; }
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 3; }
        if (cur[i].score != base[i].score) { mask |= 1u << 4; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].weapon), 4);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].seq), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].health), 4);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].ammo), 4);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].score), 16);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].flags), 8);
    }
    w.flush();
    return changed;
}

// TileHeader: wire header with sequence/ack window of 16 packets.
struct TileHeader {
    uint16_t protocol = 0x782F;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(TileHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const TileHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// AnchorEntityLinear: snapshot delta against the last acknowledged baseline, 2 fields, per-entity change mask.
struct AnchorEntityLinear {
    uint64_t team{};
    int32_t weapon{};
};
class RegionBitSinkDense {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaAnchorEntityLinear(const AnchorEntityLinear* base, const AnchorEntityLinear* cur, size_t count, RegionBitSinkDense& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].team != base[i].team) { mask |= 1u << 0; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 1; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 2);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].team), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].weapon), 16);
    }
    w.flush();
    return changed;
}

inline uint32_t hashBucketMix(const void* data, size_t n, uint32_t seed = 0xF11F1948u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x93034837u; k = (k << 17) | (k >> 15); k *= 0x134FCB17u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x430B808Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x93034837u; t = (t << 17) | (t >> 15); t *= 0x134FCB17u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PixelHeaderMt: wire header with sequence/ack window of 32 packets.
struct PixelHeaderMt {
    uint16_t protocol = 0x232D;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(PixelHeaderMt& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const PixelHeaderMt& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// GlyphVec: 3-component vector helpers.
struct GlyphVec { float x, y, z; };
inline GlyphVec operator+(GlyphVec a, GlyphVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline GlyphVec operator-(GlyphVec a, GlyphVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline GlyphVec operator*(GlyphVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(GlyphVec a, GlyphVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline GlyphVec cross(GlyphVec a, GlyphVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(GlyphVec a) { return std::sqrt(dot(a, a)); }
inline GlyphVec normalize(GlyphVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : GlyphVec{0, 0, 0}; }
inline GlyphVec lerp(GlyphVec a, GlyphVec b, float t) { return a + (b - a) * t; }

class TokenWriterLite {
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
class ChunkReader {
public:
    ChunkReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct HandleMsgStable {
    uint64_t entityId{};
    uint8_t stance{};
    uint64_t mask{};
    int32_t tick{};
    float posZ{};
};
inline void write(TokenWriterLite& w, const HandleMsgStable& s) {
    w.writeVarint(0x794F);
    w.writeBits(static_cast<uint64_t>(s.entityId), 32);
    w.writeBits(static_cast<uint64_t>(s.stance), 4);
    w.writeBits(static_cast<uint64_t>(s.mask), 32);
    w.writeBits(static_cast<uint64_t>(s.tick), 16);
    w.writeFloat(s.posZ, -1024.0f, 1024.0f, 14);
}
inline bool read(ChunkReader& r, HandleMsgStable& s) {
    if (r.readVarint() != 0x794Fu) return false;
    s.entityId = static_cast<uint64_t>(r.readBits(32));
    s.stance = static_cast<uint8_t>(r.readBits(4));
    s.mask = static_cast<uint64_t>(r.readBits(32));
    s.tick = static_cast<int32_t>(r.readBits(16));
    s.posZ = r.readFloat(-1024.0f, 1024.0f, 14);
    return !r.bad();
}

// BucketEntityDense: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct BucketEntityDense {
    uint16_t tick{};
    uint64_t ping{};
    uint8_t seq{};
    uint64_t score{};
    int32_t flags{};
};
class GlyphBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaBucketEntityDense(const BucketEntityDense* base, const BucketEntityDense* cur, size_t count, GlyphBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].tick != base[i].tick) { mask |= 1u << 0; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 1; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 2; }
        if (cur[i].score != base[i].score) { mask |= 1u << 3; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].tick), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].ping), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].seq), 4);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].score), 32);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].flags), 16);
    }
    w.flush();
    return changed;
}

// ShardHeader: wire header with sequence/ack window of 16 packets.
struct ShardHeader {
    uint16_t protocol = 0xDF49;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(ShardHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const ShardHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// ShardHeaderDense: wire header with sequence/ack window of 16 packets.
struct ShardHeaderDense {
    uint16_t protocol = 0xF764;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(ShardHeaderDense& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const ShardHeaderDense& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

class SpanWriter {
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
class EpochReaderSparse {
public:
    EpochReaderSparse(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ProbeMsgShared {
    float pitch{};
    float velY{};
    uint16_t anim{};
    uint8_t flags{};
    float posY{};
};
inline void write(SpanWriter& w, const ProbeMsgShared& s) {
    w.writeVarint(0x437C);
    w.writeFloat(s.pitch, -1024.0f, 1024.0f, 18);
    w.writeFloat(s.velY, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.anim), 16);
    w.writeBits(static_cast<uint64_t>(s.flags), 4);
    w.writeFloat(s.posY, -360.0f, 360.0f, 16);
}
inline bool read(EpochReaderSparse& r, ProbeMsgShared& s) {
    if (r.readVarint() != 0x437Cu) return false;
    s.pitch = r.readFloat(-1024.0f, 1024.0f, 18);
    s.velY = r.readFloat(-1024.0f, 1024.0f, 16);
    s.anim = static_cast<uint16_t>(r.readBits(16));
    s.flags = static_cast<uint8_t>(r.readBits(4));
    s.posY = r.readFloat(-360.0f, 360.0f, 16);
    return !r.bad();
}

class HandleWriterLocal {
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
class SlotReaderMt {
public:
    SlotReaderMt(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct FrameStateLocal {
    uint64_t ping{};
    uint32_t lod{};
    uint32_t mask{};
    float posY{};
    float pitch{};
    uint16_t armor{};
    float yaw{};
    float velX{};
};
inline void write(HandleWriterLocal& w, const FrameStateLocal& s) {
    w.writeVarint(0x67EC);
    w.writeBits(static_cast<uint64_t>(s.ping), 32);
    w.writeBits(static_cast<uint64_t>(s.lod), 32);
    w.writeBits(static_cast<uint64_t>(s.mask), 8);
    w.writeFloat(s.posY, -360.0f, 360.0f, 18);
    w.writeFloat(s.pitch, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.armor), 4);
    w.writeFloat(s.yaw, -512.0f, 512.0f, 14);
    w.writeFloat(s.velX, -512.0f, 512.0f, 14);
}
inline bool read(SlotReaderMt& r, FrameStateLocal& s) {
    if (r.readVarint() != 0x67ECu) return false;
    s.ping = static_cast<uint64_t>(r.readBits(32));
    s.lod = static_cast<uint32_t>(r.readBits(32));
    s.mask = static_cast<uint32_t>(r.readBits(8));
    s.posY = r.readFloat(-360.0f, 360.0f, 18);
    s.pitch = r.readFloat(-1024.0f, 1024.0f, 14);
    s.armor = static_cast<uint16_t>(r.readBits(4));
    s.yaw = r.readFloat(-512.0f, 512.0f, 14);
    s.velX = r.readFloat(-512.0f, 512.0f, 14);
    return !r.bad();
}

} // namespace ath::net
