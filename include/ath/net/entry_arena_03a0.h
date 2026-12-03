// include/ath/net/entry_arena_03a0.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <mutex>
#include <vector>
#include <condition_variable>
#include <cmath>
#include <array>
#include <cstdint>
#include <functional>
#include <utility>

namespace ath::net {

static constexpr const char* kBuild_03a0 = "41.30-beta";

// ShardEntityEx: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct ShardEntityEx {
    int32_t flags{};
    uint32_t score{};
    int32_t seq{};
    int32_t entityId{};
};
class FrameBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaShardEntityEx(const ShardEntityEx* base, const ShardEntityEx* cur, size_t count, FrameBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].flags != base[i].flags) { mask |= 1u << 0; }
        if (cur[i].score != base[i].score) { mask |= 1u << 1; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 2; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].flags), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].score), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].seq), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].entityId), 16);
    }
    w.flush();
    return changed;
}

// TokenHeaderDense: wire header with sequence/ack window of 16 packets.
struct TokenHeaderDense {
    uint16_t protocol = 0xE959;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(TokenHeaderDense& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const TokenHeaderDense& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// TokenHeader: wire header with sequence/ack window of 32 packets.
struct TokenHeader {
    uint16_t protocol = 0xF007;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(TokenHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const TokenHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// LayerEntityStable: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct LayerEntityStable {
    int32_t ping{};
    int32_t state{};
    uint32_t health{};
    uint64_t seq{};
};
class GlyphBitSinkStable {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaLayerEntityStable(const LayerEntityStable* base, const LayerEntityStable* cur, size_t count, GlyphBitSinkStable& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].ping != base[i].ping) { mask |= 1u << 0; }
        if (cur[i].state != base[i].state) { mask |= 1u << 1; }
        if (cur[i].health != base[i].health) { mask |= 1u << 2; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].ping), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].state), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].health), 16);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].seq), 32);
    }
    w.flush();
    return changed;
}

// ShardActorPacked: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct ShardActorPacked {
    uint8_t state{};
    uint8_t stance{};
    uint16_t team{};
    uint8_t ping{};
    uint32_t armor{};
};
class CursorBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaShardActorPacked(const ShardActorPacked* base, const ShardActorPacked* cur, size_t count, CursorBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].state != base[i].state) { mask |= 1u << 0; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 1; }
        if (cur[i].team != base[i].team) { mask |= 1u << 2; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 3; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].state), 4);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].stance), 4);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].team), 16);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].ping), 8);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].armor), 32);
    }
    w.flush();
    return changed;
}

// SlotEntity: snapshot delta against the last acknowledged baseline, 2 fields, per-entity change mask.
struct SlotEntity {
    uint16_t ping{};
    uint8_t weapon{};
};
class SocketBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaSlotEntity(const SlotEntity* base, const SlotEntity* cur, size_t count, SocketBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].ping != base[i].ping) { mask |= 1u << 0; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 1; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 2);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].ping), 4);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].weapon), 4);
    }
    w.flush();
    return changed;
}

class VoiceWriter {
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
class BoneReaderDense {
public:
    BoneReaderDense(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct TicketStateStable {
    float posX{};
    uint8_t entityId{};
    uint16_t ping{};
    uint16_t ammo{};
    float pitch{};
};
inline void write(VoiceWriter& w, const TicketStateStable& s) {
    w.writeVarint(0xBC46);
    w.writeFloat(s.posX, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.entityId), 4);
    w.writeBits(static_cast<uint64_t>(s.ping), 8);
    w.writeBits(static_cast<uint64_t>(s.ammo), 16);
    w.writeFloat(s.pitch, -1024.0f, 1024.0f, 16);
}
inline bool read(BoneReaderDense& r, TicketStateStable& s) {
    if (r.readVarint() != 0xBC46u) return false;
    s.posX = r.readFloat(-360.0f, 360.0f, 18);
    s.entityId = static_cast<uint8_t>(r.readBits(4));
    s.ping = static_cast<uint16_t>(r.readBits(8));
    s.ammo = static_cast<uint16_t>(r.readBits(16));
    s.pitch = r.readFloat(-1024.0f, 1024.0f, 16);
    return !r.bad();
}

// TokenEntitySparse: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct TokenEntitySparse {
    int32_t health{};
    uint8_t team{};
    uint8_t ping{};
    int32_t mask{};
    uint8_t weapon{};
};
class TicketBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaTokenEntitySparse(const TokenEntitySparse* base, const TokenEntitySparse* cur, size_t count, TicketBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].health != base[i].health) { mask |= 1u << 0; }
        if (cur[i].team != base[i].team) { mask |= 1u << 1; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 2; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 3; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].health), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].team), 4);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].ping), 4);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].mask), 8);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].weapon), 4);
    }
    w.flush();
    return changed;
}

// VoiceSink: ring of formatted log records; oldest overwritten when full.
class VoiceSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// TileActor: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct TileActor {
    uint32_t score{};
    int32_t entityId{};
    int32_t team{};
    int32_t stance{};
};
class TileBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaTileActor(const TileActor* base, const TileActor* cur, size_t count, TileBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].score != base[i].score) { mask |= 1u << 0; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 1; }
        if (cur[i].team != base[i].team) { mask |= 1u << 2; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].score), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].entityId), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].team), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].stance), 16);
    }
    w.flush();
    return changed;
}

class IslandWriter {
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
struct CursorMsg {
    float posX{};
    uint32_t tick{};
    uint8_t seq{};
    uint64_t health{};
    float posZ{};
    float posY{};
    float velX{};
    uint8_t score{};
    int32_t ping{};
};
inline void write(IslandWriter& w, const CursorMsg& s) {
    w.writeVarint(0x1046);
    w.writeFloat(s.posX, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.tick), 32);
    w.writeBits(static_cast<uint64_t>(s.seq), 4);
    w.writeBits(static_cast<uint64_t>(s.health), 32);
    w.writeFloat(s.posZ, -512.0f, 512.0f, 18);
    w.writeFloat(s.posY, -512.0f, 512.0f, 18);
    w.writeFloat(s.velX, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.score), 4);
    w.writeBits(static_cast<uint64_t>(s.ping), 16);
}
inline bool read(ChunkReader& r, CursorMsg& s) {
    if (r.readVarint() != 0x1046u) return false;
    s.posX = r.readFloat(-1024.0f, 1024.0f, 14);
    s.tick = static_cast<uint32_t>(r.readBits(32));
    s.seq = static_cast<uint8_t>(r.readBits(4));
    s.health = static_cast<uint64_t>(r.readBits(32));
    s.posZ = r.readFloat(-512.0f, 512.0f, 18);
    s.posY = r.readFloat(-512.0f, 512.0f, 18);
    s.velX = r.readFloat(-1024.0f, 1024.0f, 14);
    s.score = static_cast<uint8_t>(r.readBits(4));
    s.ping = static_cast<int32_t>(r.readBits(16));
    return !r.bad();
}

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
class TokenReader {
public:
    TokenReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct FenceRecordMt {
    uint8_t entityId{};
    uint8_t state{};
    float yaw{};
    uint8_t ammo{};
    uint16_t armor{};
    float velX{};
    int32_t team{};
    int32_t weapon{};
    uint32_t health{};
};
inline void write(ShardWriter& w, const FenceRecordMt& s) {
    w.writeVarint(0x0AD3);
    w.writeBits(static_cast<uint64_t>(s.entityId), 4);
    w.writeBits(static_cast<uint64_t>(s.state), 4);
    w.writeFloat(s.yaw, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.ammo), 4);
    w.writeBits(static_cast<uint64_t>(s.armor), 8);
    w.writeFloat(s.velX, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.team), 16);
    w.writeBits(static_cast<uint64_t>(s.weapon), 32);
    w.writeBits(static_cast<uint64_t>(s.health), 16);
}
inline bool read(TokenReader& r, FenceRecordMt& s) {
    if (r.readVarint() != 0x0AD3u) return false;
    s.entityId = static_cast<uint8_t>(r.readBits(4));
    s.state = static_cast<uint8_t>(r.readBits(4));
    s.yaw = r.readFloat(-1024.0f, 1024.0f, 14);
    s.ammo = static_cast<uint8_t>(r.readBits(4));
    s.armor = static_cast<uint16_t>(r.readBits(8));
    s.velX = r.readFloat(-1024.0f, 1024.0f, 14);
    s.team = static_cast<int32_t>(r.readBits(16));
    s.weapon = static_cast<int32_t>(r.readBits(32));
    s.health = static_cast<uint32_t>(r.readBits(16));
    return !r.bad();
}

} // namespace ath::net
