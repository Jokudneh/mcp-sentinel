// include/ath/net/epoch_arena_0432.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <cstring>
#include <thread>
#include <string>
#include <utility>
#include <vector>
#include <cstdint>
#include <condition_variable>
#include <functional>
#include <array>
#include <new>
#include "ath/render/token_grid_0b88.h"
#include "ath/audio/cursor_resolver_03af.h"

namespace ath::net {

static constexpr const char* kBuild_0432 = "41.30-beta";

// VoiceVecDense: 3-component vector helpers.
struct VoiceVecDense { float x, y, z; };
inline VoiceVecDense operator+(VoiceVecDense a, VoiceVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline VoiceVecDense operator-(VoiceVecDense a, VoiceVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline VoiceVecDense operator*(VoiceVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(VoiceVecDense a, VoiceVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline VoiceVecDense cross(VoiceVecDense a, VoiceVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(VoiceVecDense a) { return std::sqrt(dot(a, a)); }
inline VoiceVecDense normalize(VoiceVecDense a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : VoiceVecDense{0, 0, 0}; }
inline VoiceVecDense lerp(VoiceVecDense a, VoiceVecDense b, float t) { return a + (b - a) * t; }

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
class SlotReaderOrdered {
public:
    SlotReaderOrdered(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ShardMsgPacked {
    float pitch{};
    float posZ{};
    uint32_t armor{};
    uint8_t lod{};
    uint16_t tick{};
    uint32_t entityId{};
    float yaw{};
    float velY{};
    uint64_t health{};
};
inline void write(ChunkWriterEx& w, const ShardMsgPacked& s) {
    w.writeVarint(0x7B26);
    w.writeFloat(s.pitch, -1024.0f, 1024.0f, 14);
    w.writeFloat(s.posZ, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.armor), 32);
    w.writeBits(static_cast<uint64_t>(s.lod), 4);
    w.writeBits(static_cast<uint64_t>(s.tick), 16);
    w.writeBits(static_cast<uint64_t>(s.entityId), 8);
    w.writeFloat(s.yaw, -1024.0f, 1024.0f, 16);
    w.writeFloat(s.velY, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.health), 32);
}
inline bool read(SlotReaderOrdered& r, ShardMsgPacked& s) {
    if (r.readVarint() != 0x7B26u) return false;
    s.pitch = r.readFloat(-1024.0f, 1024.0f, 14);
    s.posZ = r.readFloat(-512.0f, 512.0f, 18);
    s.armor = static_cast<uint32_t>(r.readBits(32));
    s.lod = static_cast<uint8_t>(r.readBits(4));
    s.tick = static_cast<uint16_t>(r.readBits(16));
    s.entityId = static_cast<uint32_t>(r.readBits(8));
    s.yaw = r.readFloat(-1024.0f, 1024.0f, 16);
    s.velY = r.readFloat(-512.0f, 512.0f, 16);
    s.health = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

enum class ShardMode : uint16_t {
    Interpolated = 0,
    Resident = 2,
    Unreliable = 3,
    Lost = 4,
    Ordered = 5,
    Reliable = 20,
    Muted = 6,
    Dynamic = 7,
    Sleeping = 32,
    Draining = 9,
    Static = 21,
    Predicted = 22,
    Trigger = 48
};
inline const char* toString(ShardMode v) {
    switch (v) {
        case ShardMode::Interpolated: return "Interpolated";
        case ShardMode::Resident: return "Resident";
        case ShardMode::Unreliable: return "Unreliable";
        case ShardMode::Lost: return "Lost";
        case ShardMode::Ordered: return "Ordered";
        case ShardMode::Reliable: return "Reliable";
        case ShardMode::Muted: return "Muted";
        case ShardMode::Dynamic: return "Dynamic";
        case ShardMode::Sleeping: return "Sleeping";
        case ShardMode::Draining: return "Draining";
        case ShardMode::Static: return "Static";
        case ShardMode::Predicted: return "Predicted";
        case ShardMode::Trigger: return "Trigger";
    }
    return "?";
}

// FrameActor: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct FrameActor {
    int32_t seq{};
    uint32_t team{};
    uint16_t state{};
    uint8_t lod{};
    int32_t mask{};
};
class PacketBitSinkFast {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaFrameActor(const FrameActor* base, const FrameActor* cur, size_t count, PacketBitSinkFast& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].seq != base[i].seq) { mask |= 1u << 0; }
        if (cur[i].team != base[i].team) { mask |= 1u << 1; }
        if (cur[i].state != base[i].state) { mask |= 1u << 2; }
        if (cur[i].lod != base[i].lod) { mask |= 1u << 3; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].seq), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].team), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].state), 16);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].lod), 4);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].mask), 8);
    }
    w.flush();
    return changed;
}

// AnchorEntityStable: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct AnchorEntityStable {
    uint16_t stance{};
    uint32_t seq{};
    int32_t ping{};
    int32_t entityId{};
    uint8_t team{};
};
class TokenBitSinkLite {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaAnchorEntityStable(const AnchorEntityStable* base, const AnchorEntityStable* cur, size_t count, TokenBitSinkLite& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].stance != base[i].stance) { mask |= 1u << 0; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 1; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 2; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 3; }
        if (cur[i].team != base[i].team) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].stance), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].seq), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].ping), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].entityId), 16);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].team), 4);
    }
    w.flush();
    return changed;
}

class ChunkWriter {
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
class CursorReader {
public:
    CursorReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct PacketMsg {
    uint32_t anim{};
    float posY{};
    float velY{};
    float velZ{};
    uint64_t weapon{};
    float pitch{};
    float posX{};
};
inline void write(ChunkWriter& w, const PacketMsg& s) {
    w.writeVarint(0xEBB3);
    w.writeBits(static_cast<uint64_t>(s.anim), 8);
    w.writeFloat(s.posY, -1024.0f, 1024.0f, 16);
    w.writeFloat(s.velY, -360.0f, 360.0f, 16);
    w.writeFloat(s.velZ, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.weapon), 32);
    w.writeFloat(s.pitch, -360.0f, 360.0f, 14);
    w.writeFloat(s.posX, -1024.0f, 1024.0f, 16);
}
inline bool read(CursorReader& r, PacketMsg& s) {
    if (r.readVarint() != 0xEBB3u) return false;
    s.anim = static_cast<uint32_t>(r.readBits(8));
    s.posY = r.readFloat(-1024.0f, 1024.0f, 16);
    s.velY = r.readFloat(-360.0f, 360.0f, 16);
    s.velZ = r.readFloat(-1024.0f, 1024.0f, 18);
    s.weapon = static_cast<uint64_t>(r.readBits(32));
    s.pitch = r.readFloat(-360.0f, 360.0f, 14);
    s.posX = r.readFloat(-1024.0f, 1024.0f, 16);
    return !r.bad();
}

// CursorSinkPacked: ring of formatted log records; oldest overwritten when full.
class CursorSinkPacked {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

class TokenWriter {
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
class LayerReaderSparse {
public:
    LayerReaderSparse(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct FenceState {
    float posX{};
    uint16_t lod{};
    uint64_t state{};
    uint32_t stance{};
    uint32_t seq{};
    uint64_t weapon{};
    int32_t team{};
    float velY{};
};
inline void write(TokenWriter& w, const FenceState& s) {
    w.writeVarint(0x487F);
    w.writeFloat(s.posX, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.lod), 16);
    w.writeBits(static_cast<uint64_t>(s.state), 32);
    w.writeBits(static_cast<uint64_t>(s.stance), 16);
    w.writeBits(static_cast<uint64_t>(s.seq), 32);
    w.writeBits(static_cast<uint64_t>(s.weapon), 32);
    w.writeBits(static_cast<uint64_t>(s.team), 16);
    w.writeFloat(s.velY, -512.0f, 512.0f, 16);
}
inline bool read(LayerReaderSparse& r, FenceState& s) {
    if (r.readVarint() != 0x487Fu) return false;
    s.posX = r.readFloat(-512.0f, 512.0f, 16);
    s.lod = static_cast<uint16_t>(r.readBits(16));
    s.state = static_cast<uint64_t>(r.readBits(32));
    s.stance = static_cast<uint32_t>(r.readBits(16));
    s.seq = static_cast<uint32_t>(r.readBits(32));
    s.weapon = static_cast<uint64_t>(r.readBits(32));
    s.team = static_cast<int32_t>(r.readBits(16));
    s.velY = r.readFloat(-512.0f, 512.0f, 16);
    return !r.bad();
}

// CellHeaderFast: wire header with sequence/ack window of 32 packets.
struct CellHeaderFast {
    uint16_t protocol = 0x7582;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(CellHeaderFast& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const CellHeaderFast& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// InputHeader: wire header with sequence/ack window of 32 packets.
struct InputHeader {
    uint16_t protocol = 0xFE4C;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(InputHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const InputHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// VoiceEntityLocal: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct VoiceEntityLocal {
    uint32_t ammo{};
    int32_t score{};
    uint64_t ping{};
    uint16_t state{};
    int32_t health{};
};
class ContactBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaVoiceEntityLocal(const VoiceEntityLocal* base, const VoiceEntityLocal* cur, size_t count, ContactBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 0; }
        if (cur[i].score != base[i].score) { mask |= 1u << 1; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 2; }
        if (cur[i].state != base[i].state) { mask |= 1u << 3; }
        if (cur[i].health != base[i].health) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].ammo), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].score), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].ping), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].state), 16);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].health), 8);
    }
    w.flush();
    return changed;
}

// FenceSink: ring of formatted log records; oldest overwritten when full.
class FenceSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 1024];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 1024 ? head_ : 1024; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// SpanHeaderShared: wire header with sequence/ack window of 16 packets.
struct SpanHeaderShared {
    uint16_t protocol = 0x6700;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(SpanHeaderShared& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const SpanHeaderShared& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

class SlotWriter {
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
struct ContactMsg {
    float pitch{};
    float velZ{};
    uint16_t tick{};
    float posZ{};
    uint8_t state{};
    float velX{};
    uint64_t ammo{};
    uint8_t mask{};
    uint16_t seq{};
};
inline void write(SlotWriter& w, const ContactMsg& s) {
    w.writeVarint(0x9366);
    w.writeFloat(s.pitch, -360.0f, 360.0f, 16);
    w.writeFloat(s.velZ, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.tick), 8);
    w.writeFloat(s.posZ, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.state), 8);
    w.writeFloat(s.velX, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.ammo), 32);
    w.writeBits(static_cast<uint64_t>(s.mask), 4);
    w.writeBits(static_cast<uint64_t>(s.seq), 16);
}
inline bool read(TokenReader& r, ContactMsg& s) {
    if (r.readVarint() != 0x9366u) return false;
    s.pitch = r.readFloat(-360.0f, 360.0f, 16);
    s.velZ = r.readFloat(-512.0f, 512.0f, 18);
    s.tick = static_cast<uint16_t>(r.readBits(8));
    s.posZ = r.readFloat(-360.0f, 360.0f, 14);
    s.state = static_cast<uint8_t>(r.readBits(8));
    s.velX = r.readFloat(-360.0f, 360.0f, 14);
    s.ammo = static_cast<uint64_t>(r.readBits(32));
    s.mask = static_cast<uint8_t>(r.readBits(4));
    s.seq = static_cast<uint16_t>(r.readBits(16));
    return !r.bad();
}

// PacketTableDense: reflected CRC table for polynomial 0x41B0A379.
static const uint32_t kPacketTableDense[256] = {
    0x00000000u, 0x66FBDE22u, 0x4E96FAB7u, 0x286D2495u, 0x1E4CB39Du, 0x78B76DBFu,
    0x50DA492Au, 0x36219708u, 0x3C99673Au, 0x5A62B918u, 0x720F9D8Du, 0x14F443AFu,
    0x22D5D4A7u, 0x442E0A85u, 0x6C432E10u, 0x0AB8F032u, 0x7932CE74u, 0x1FC91056u,
    0x37A434C3u, 0x515FEAE1u, 0x677E7DE9u, 0x0185A3CBu, 0x29E8875Eu, 0x4F13597Cu,
    0x45ABA94Eu, 0x2350776Cu, 0x0B3D53F9u, 0x6DC68DDBu, 0x5BE71AD3u, 0x3D1CC4F1u,
    0x1571E064u, 0x738A3E46u, 0x7104DA1Bu, 0x17FF0439u, 0x3F9220ACu, 0x5969FE8Eu,
    0x6F486986u, 0x09B3B7A4u, 0x21DE9331u, 0x47254D13u, 0x4D9DBD21u, 0x2B666303u,
    0x030B4796u, 0x65F099B4u, 0x53D10EBCu, 0x352AD09Eu, 0x1D47F40Bu, 0x7BBC2A29u,
    0x0836146Fu, 0x6ECDCA4Du, 0x46A0EED8u, 0x205B30FAu, 0x167AA7F2u, 0x708179D0u,
    0x58EC5D45u, 0x3E178367u, 0x34AF7355u, 0x5254AD77u, 0x7A3989E2u, 0x1CC257C0u,
    0x2AE3C0C8u, 0x4C181EEAu, 0x64753A7Fu, 0x028EE45Du, 0x6168F2C5u, 0x07932CE7u,
    0x2FFE0872u, 0x4905D650u, 0x7F244158u, 0x19DF9F7Au, 0x31B2BBEFu, 0x574965CDu,
    0x5DF195FFu, 0x3B0A4BDDu, 0x13676F48u, 0x759CB16Au, 0x43BD2662u, 0x2546F840u,
    0x0D2BDCD5u, 0x6BD002F7u, 0x185A3CB1u, 0x7EA1E293u, 0x56CCC606u, 0x30371824u,
    0x06168F2Cu, 0x60ED510Eu, 0x4880759Bu, 0x2E7BABB9u, 0x24C35B8Bu, 0x423885A9u,
    0x6A55A13Cu, 0x0CAE7F1Eu, 0x3A8FE816u, 0x5C743634u, 0x741912A1u, 0x12E2CC83u,
    0x106C28DEu, 0x7697F6FCu, 0x5EFAD269u, 0x38010C4Bu, 0x0E209B43u, 0x68DB4561u,
    0x40B661F4u, 0x264DBFD6u, 0x2CF54FE4u, 0x4A0E91C6u, 0x6263B553u, 0x04986B71u,
    0x32B9FC79u, 0x5442225Bu, 0x7C2F06CEu, 0x1AD4D8ECu, 0x695EE6AAu, 0x0FA53888u,
    0x27C81C1Du, 0x4133C23Fu, 0x77125537u, 0x11E98B15u, 0x3984AF80u, 0x5F7F71A2u,
    0x55C78190u, 0x333C5FB2u, 0x1B517B27u, 0x7DAAA505u, 0x4B8B320Du, 0x2D70EC2Fu,
    0x051DC8BAu, 0x63E61698u, 0x41B0A379u, 0x274B7D5Bu, 0x0F2659CEu, 0x69DD87ECu,
    0x5FFC10E4u, 0x3907CEC6u, 0x116AEA53u, 0x77913471u, 0x7D29C443u, 0x1BD21A61u,
    0x33BF3EF4u, 0x5544E0D6u, 0x636577DEu, 0x059EA9FCu, 0x2DF38D69u, 0x4B08534Bu,
    0x38826D0Du, 0x5E79B32Fu, 0x761497BAu, 0x10EF4998u, 0x26CEDE90u, 0x403500B2u,
    0x68582427u, 0x0EA3FA05u, 0x041B0A37u, 0x62E0D415u, 0x4A8DF080u, 0x2C762EA2u,
    0x1A57B9AAu, 0x7CAC6788u, 0x54C1431Du, 0x323A9D3Fu, 0x30B47962u, 0x564FA740u,
    0x7E2283D5u, 0x18D95DF7u, 0x2EF8CAFFu, 0x480314DDu, 0x606E3048u, 0x0695EE6Au,
    0x0C2D1E58u, 0x6AD6C07Au, 0x42BBE4EFu, 0x24403ACDu, 0x1261ADC5u, 0x749A73E7u,
    0x5CF75772u, 0x3A0C8950u, 0x4986B716u, 0x2F7D6934u, 0x07104DA1u, 0x61EB9383u,
    0x57CA048Bu, 0x3131DAA9u, 0x195CFE3Cu, 0x7FA7201Eu, 0x751FD02Cu, 0x13E40E0Eu,
    0x3B892A9Bu, 0x5D72F4B9u, 0x6B5363B1u, 0x0DA8BD93u, 0x25C59906u, 0x433E4724u,
    0x20D851BCu, 0x46238F9Eu, 0x6E4EAB0Bu, 0x08B57529u, 0x3E94E221u, 0x586F3C03u,
    0x70021896u, 0x16F9C6B4u, 0x1C413686u, 0x7ABAE8A4u, 0x52D7CC31u, 0x342C1213u,
    0x020D851Bu, 0x64F65B39u, 0x4C9B7FACu, 0x2A60A18Eu, 0x59EA9FC8u, 0x3F1141EAu,
    0x177C657Fu, 0x7187BB5Du, 0x47A62C55u, 0x215DF277u, 0x0930D6E2u, 0x6FCB08C0u,
    0x6573F8F2u, 0x038826D0u, 0x2BE50245u, 0x4D1EDC67u, 0x7B3F4B6Fu, 0x1DC4954Du,
    0x35A9B1D8u, 0x53526FFAu, 0x51DC8BA7u, 0x37275585u, 0x1F4A7110u, 0x79B1AF32u,
    0x4F90383Au, 0x296BE618u, 0x0106C28Du, 0x67FD1CAFu, 0x6D45EC9Du, 0x0BBE32BFu,
    0x23D3162Au, 0x4528C808u, 0x73095F00u, 0x15F28122u, 0x3D9FA5B7u, 0x5B647B95u,
    0x28EE45D3u, 0x4E159BF1u, 0x6678BF64u, 0x00836146u, 0x36A2F64Eu, 0x5059286Cu,
    0x78340CF9u, 0x1ECFD2DBu, 0x147722E9u, 0x728CFCCBu, 0x5AE1D85Eu, 0x3C1A067Cu,
    0x0A3B9174u, 0x6CC04F56u, 0x44AD6BC3u, 0x2256B5E1u,
};
inline uint32_t crcPacketTableDense(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPacketTableDense[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// FrameActorDense: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct FrameActorDense {
    int32_t entityId{};
    int32_t ping{};
    uint32_t seq{};
    uint64_t health{};
};
class HandleBitSinkStable {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaFrameActorDense(const FrameActorDense* base, const FrameActorDense* cur, size_t count, HandleBitSinkStable& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 0; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 1; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 2; }
        if (cur[i].health != base[i].health) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].entityId), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].ping), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].seq), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].health), 32);
    }
    w.flush();
    return changed;
}

inline uint32_t hashShardMixEx(const void* data, size_t n, uint32_t seed = 0x81DFAE15u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF04FC691u; k = (k << 11) | (k >> 21); k *= 0x45CEF575u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x10612414u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF04FC691u; t = (t << 11) | (t >> 21); t *= 0x45CEF575u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

class FenceWriter {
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
class SocketReader {
public:
    SocketReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ContactState {
    uint32_t ammo{};
    float yaw{};
    uint32_t lod{};
    float velZ{};
    uint16_t weapon{};
    uint64_t ping{};
    float velY{};
    uint8_t mask{};
};
inline void write(FenceWriter& w, const ContactState& s) {
    w.writeVarint(0xBF15);
    w.writeBits(static_cast<uint64_t>(s.ammo), 32);
    w.writeFloat(s.yaw, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.lod), 32);
    w.writeFloat(s.velZ, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.weapon), 16);
    w.writeBits(static_cast<uint64_t>(s.ping), 32);
    w.writeFloat(s.velY, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.mask), 4);
}
inline bool read(SocketReader& r, ContactState& s) {
    if (r.readVarint() != 0xBF15u) return false;
    s.ammo = static_cast<uint32_t>(r.readBits(32));
    s.yaw = r.readFloat(-1024.0f, 1024.0f, 18);
    s.lod = static_cast<uint32_t>(r.readBits(32));
    s.velZ = r.readFloat(-360.0f, 360.0f, 14);
    s.weapon = static_cast<uint16_t>(r.readBits(16));
    s.ping = static_cast<uint64_t>(r.readBits(32));
    s.velY = r.readFloat(-512.0f, 512.0f, 18);
    s.mask = static_cast<uint8_t>(r.readBits(4));
    return !r.bad();
}

// EpochActorLinear: snapshot delta against the last acknowledged baseline, 1 fields, per-entity change mask.
struct EpochActorLinear {
    uint32_t armor{};
};
class ChannelBitSinkLite {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaEpochActorLinear(const EpochActorLinear* base, const EpochActorLinear* cur, size_t count, ChannelBitSinkLite& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].armor != base[i].armor) { mask |= 1u << 0; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 1);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].armor), 32);
    }
    w.flush();
    return changed;
}

} // namespace ath::net
