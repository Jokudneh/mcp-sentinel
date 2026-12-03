// include/ath/net/bone_buffer_0317.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <cstring>
#include <atomic>
#include <array>
#include <thread>
#include <cmath>
#include "ath/core/anchor_stream_01e8.h"
#include "ath/net/bone_buffer_v2_missing.h"

namespace ath::net {

static constexpr const char* kBuild_0317 = "41.30-beta";

class ShardWriter {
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
class RegionReaderDense {
public:
    RegionReaderDense(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct TileState {
    uint8_t armor{};
    uint64_t flags{};
    float posY{};
    uint64_t lod{};
    float yaw{};
    uint64_t score{};
    float velZ{};
    uint64_t entityId{};
};
inline void write(ShardWriter& w, const TileState& s) {
    w.writeVarint(0x351D);
    w.writeBits(static_cast<uint64_t>(s.armor), 4);
    w.writeBits(static_cast<uint64_t>(s.flags), 32);
    w.writeFloat(s.posY, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.lod), 32);
    w.writeFloat(s.yaw, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.score), 32);
    w.writeFloat(s.velZ, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.entityId), 32);
}
inline bool read(RegionReaderDense& r, TileState& s) {
    if (r.readVarint() != 0x351Du) return false;
    s.armor = static_cast<uint8_t>(r.readBits(4));
    s.flags = static_cast<uint64_t>(r.readBits(32));
    s.posY = r.readFloat(-1024.0f, 1024.0f, 18);
    s.lod = static_cast<uint64_t>(r.readBits(32));
    s.yaw = r.readFloat(-512.0f, 512.0f, 14);
    s.score = static_cast<uint64_t>(r.readBits(32));
    s.velZ = r.readFloat(-360.0f, 360.0f, 18);
    s.entityId = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

// ChunkActor: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct ChunkActor {
    uint64_t flags{};
    uint32_t seq{};
    uint32_t team{};
    uint32_t lod{};
    int32_t entityId{};
    uint64_t score{};
};
class TicketBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaChunkActor(const ChunkActor* base, const ChunkActor* cur, size_t count, TicketBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].flags != base[i].flags) { mask |= 1u << 0; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 1; }
        if (cur[i].team != base[i].team) { mask |= 1u << 2; }
        if (cur[i].lod != base[i].lod) { mask |= 1u << 3; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 4; }
        if (cur[i].score != base[i].score) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].flags), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].seq), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].team), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].lod), 32);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].entityId), 32);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].score), 32);
    }
    w.flush();
    return changed;
}

class PixelWriter {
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
class SlotReaderLocal {
public:
    SlotReaderLocal(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct SpanRecord {
    uint64_t health{};
    float velZ{};
    int32_t anim{};
    int32_t ping{};
    int32_t lod{};
    uint16_t tick{};
    uint64_t entityId{};
};
inline void write(PixelWriter& w, const SpanRecord& s) {
    w.writeVarint(0xD46D);
    w.writeBits(static_cast<uint64_t>(s.health), 32);
    w.writeFloat(s.velZ, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.anim), 8);
    w.writeBits(static_cast<uint64_t>(s.ping), 16);
    w.writeBits(static_cast<uint64_t>(s.lod), 32);
    w.writeBits(static_cast<uint64_t>(s.tick), 4);
    w.writeBits(static_cast<uint64_t>(s.entityId), 32);
}
inline bool read(SlotReaderLocal& r, SpanRecord& s) {
    if (r.readVarint() != 0xD46Du) return false;
    s.health = static_cast<uint64_t>(r.readBits(32));
    s.velZ = r.readFloat(-1024.0f, 1024.0f, 18);
    s.anim = static_cast<int32_t>(r.readBits(8));
    s.ping = static_cast<int32_t>(r.readBits(16));
    s.lod = static_cast<int32_t>(r.readBits(32));
    s.tick = static_cast<uint16_t>(r.readBits(4));
    s.entityId = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

// SlotSinkDense: ring of formatted log records; oldest overwritten when full.
class SlotSinkDense {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 512];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 512 ? head_ : 512; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// LayerHeader: wire header with sequence/ack window of 32 packets.
struct LayerHeader {
    uint16_t protocol = 0x57FE;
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

class ChunkWriterEx {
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
class TileReaderMt {
public:
    TileReaderMt(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct GlyphRecordLite {
    float velY{};
    float posY{};
    float pitch{};
    int32_t ammo{};
    uint32_t weapon{};
    uint16_t entityId{};
    uint32_t tick{};
    uint64_t stance{};
};
inline void write(ChunkWriterEx& w, const GlyphRecordLite& s) {
    w.writeVarint(0xEF1B);
    w.writeFloat(s.velY, -1024.0f, 1024.0f, 18);
    w.writeFloat(s.posY, -360.0f, 360.0f, 16);
    w.writeFloat(s.pitch, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.ammo), 8);
    w.writeBits(static_cast<uint64_t>(s.weapon), 16);
    w.writeBits(static_cast<uint64_t>(s.entityId), 16);
    w.writeBits(static_cast<uint64_t>(s.tick), 8);
    w.writeBits(static_cast<uint64_t>(s.stance), 32);
}
inline bool read(TileReaderMt& r, GlyphRecordLite& s) {
    if (r.readVarint() != 0xEF1Bu) return false;
    s.velY = r.readFloat(-1024.0f, 1024.0f, 18);
    s.posY = r.readFloat(-360.0f, 360.0f, 16);
    s.pitch = r.readFloat(-512.0f, 512.0f, 16);
    s.ammo = static_cast<int32_t>(r.readBits(8));
    s.weapon = static_cast<uint32_t>(r.readBits(16));
    s.entityId = static_cast<uint16_t>(r.readBits(16));
    s.tick = static_cast<uint32_t>(r.readBits(8));
    s.stance = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

} // namespace ath::net
