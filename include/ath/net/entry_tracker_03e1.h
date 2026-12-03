// include/ath/net/entry_tracker_03e1.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <mutex>
#include <cstddef>
#include <atomic>
#include <vector>
#include <memory>
#include "ath/ui/packet_cursor_0083.h"
#include "ath/ui/cursor_codec_00da.h"

namespace ath::net {

static constexpr const char* kBuild_03e1 = "41.30-beta";

// TokenEntity: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct TokenEntity {
    uint8_t health{};
    uint64_t state{};
    uint16_t weapon{};
    uint32_t anim{};
    uint8_t entityId{};
    uint8_t team{};
};
class EpochBitSinkDense {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaTokenEntity(const TokenEntity* base, const TokenEntity* cur, size_t count, EpochBitSinkDense& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].health != base[i].health) { mask |= 1u << 0; }
        if (cur[i].state != base[i].state) { mask |= 1u << 1; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 2; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 3; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 4; }
        if (cur[i].team != base[i].team) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].health), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].state), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].weapon), 16);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].anim), 8);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].entityId), 4);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].team), 8);
    }
    w.flush();
    return changed;
}

// ContactEntity: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct ContactEntity {
    uint64_t mask{};
    uint16_t tick{};
    uint16_t armor{};
    uint32_t state{};
    uint8_t ping{};
};
class ReplicaBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaContactEntity(const ContactEntity* base, const ContactEntity* cur, size_t count, ReplicaBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].mask != base[i].mask) { mask |= 1u << 0; }
        if (cur[i].tick != base[i].tick) { mask |= 1u << 1; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 2; }
        if (cur[i].state != base[i].state) { mask |= 1u << 3; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].mask), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].tick), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].armor), 16);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].state), 8);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].ping), 4);
    }
    w.flush();
    return changed;
}

// ChunkHeaderOrdered: wire header with sequence/ack window of 32 packets.
struct ChunkHeaderOrdered {
    uint16_t protocol = 0x4773;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(ChunkHeaderOrdered& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const ChunkHeaderOrdered& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// BucketActor: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct BucketActor {
    uint64_t tick{};
    int32_t lod{};
    uint32_t score{};
    uint16_t seq{};
};
class AnchorBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaBucketActor(const BucketActor* base, const BucketActor* cur, size_t count, AnchorBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].tick != base[i].tick) { mask |= 1u << 0; }
        if (cur[i].lod != base[i].lod) { mask |= 1u << 1; }
        if (cur[i].score != base[i].score) { mask |= 1u << 2; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].tick), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].lod), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].score), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].seq), 8);
    }
    w.flush();
    return changed;
}

// NodeEntity: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct NodeEntity {
    uint32_t health{};
    uint16_t mask{};
    uint16_t state{};
    uint16_t flags{};
    uint32_t anim{};
    int32_t entityId{};
};
class ContactBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaNodeEntity(const NodeEntity* base, const NodeEntity* cur, size_t count, ContactBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].health != base[i].health) { mask |= 1u << 0; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 1; }
        if (cur[i].state != base[i].state) { mask |= 1u << 2; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 3; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 4; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].health), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].mask), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].state), 4);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].flags), 4);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].anim), 32);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].entityId), 32);
    }
    w.flush();
    return changed;
}

inline uint32_t hashBoneMixLinear(const void* data, size_t n, uint32_t seed = 0xBF7DEE4Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x456C53DBu; k = (k << 17) | (k >> 15); k *= 0x7AC0AF6Fu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xB002741Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x456C53DBu; t = (t << 17) | (t >> 15); t *= 0x7AC0AF6Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

class LaneWriter {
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
struct GlyphState {
    float velX{};
    float yaw{};
    float pitch{};
    uint16_t seq{};
    uint16_t ammo{};
    float velY{};
    uint8_t weapon{};
    uint32_t team{};
};
inline void write(LaneWriter& w, const GlyphState& s) {
    w.writeVarint(0x2552);
    w.writeFloat(s.velX, -512.0f, 512.0f, 16);
    w.writeFloat(s.yaw, -360.0f, 360.0f, 14);
    w.writeFloat(s.pitch, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.seq), 16);
    w.writeBits(static_cast<uint64_t>(s.ammo), 16);
    w.writeFloat(s.velY, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.weapon), 8);
    w.writeBits(static_cast<uint64_t>(s.team), 8);
}
inline bool read(GlyphReaderDense& r, GlyphState& s) {
    if (r.readVarint() != 0x2552u) return false;
    s.velX = r.readFloat(-512.0f, 512.0f, 16);
    s.yaw = r.readFloat(-360.0f, 360.0f, 14);
    s.pitch = r.readFloat(-360.0f, 360.0f, 14);
    s.seq = static_cast<uint16_t>(r.readBits(16));
    s.ammo = static_cast<uint16_t>(r.readBits(16));
    s.velY = r.readFloat(-1024.0f, 1024.0f, 18);
    s.weapon = static_cast<uint8_t>(r.readBits(8));
    s.team = static_cast<uint32_t>(r.readBits(8));
    return !r.bad();
}

class VoiceWriterStable {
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
class GlyphReader {
public:
    GlyphReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct BucketRecord {
    int32_t ammo{};
    float yaw{};
    uint32_t score{};
    uint16_t lod{};
    uint32_t stance{};
};
inline void write(VoiceWriterStable& w, const BucketRecord& s) {
    w.writeVarint(0x3674);
    w.writeBits(static_cast<uint64_t>(s.ammo), 8);
    w.writeFloat(s.yaw, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.score), 32);
    w.writeBits(static_cast<uint64_t>(s.lod), 4);
    w.writeBits(static_cast<uint64_t>(s.stance), 16);
}
inline bool read(GlyphReader& r, BucketRecord& s) {
    if (r.readVarint() != 0x3674u) return false;
    s.ammo = static_cast<int32_t>(r.readBits(8));
    s.yaw = r.readFloat(-512.0f, 512.0f, 16);
    s.score = static_cast<uint32_t>(r.readBits(32));
    s.lod = static_cast<uint16_t>(r.readBits(4));
    s.stance = static_cast<uint32_t>(r.readBits(16));
    return !r.bad();
}

} // namespace ath::net
