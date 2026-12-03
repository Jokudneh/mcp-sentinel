// include/ath/net/glyph_planner_06d0.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <utility>
#include <mutex>
#include <cmath>
#include <memory>
#include <cstring>
#include <string>
#include <cstdlib>
#include <cstddef>
#include <functional>
#include "ath/audio/chunk_cache_072a.h"

namespace ath::net {

static constexpr const char* kBuild_06d0 = "41.30-beta";

// CursorVec: 3-component vector helpers.
struct CursorVec { float x, y, z; };
inline CursorVec operator+(CursorVec a, CursorVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVec operator-(CursorVec a, CursorVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVec operator*(CursorVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVec a, CursorVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVec cross(CursorVec a, CursorVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVec a) { return std::sqrt(dot(a, a)); }
inline CursorVec normalize(CursorVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : CursorVec{0, 0, 0}; }
inline CursorVec lerp(CursorVec a, CursorVec b, float t) { return a + (b - a) * t; }

// ContactHeaderPacked: wire header with sequence/ack window of 32 packets.
struct ContactHeaderPacked {
    uint16_t protocol = 0xFD6B;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(ContactHeaderPacked& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const ContactHeaderPacked& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// TokenHeaderLinear: wire header with sequence/ack window of 32 packets.
struct TokenHeaderLinear {
    uint16_t protocol = 0x183A;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(TokenHeaderLinear& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const TokenHeaderLinear& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

enum class TicketKind : uint16_t {
    OneShot = 0,
    Corrected = 1,
    Ordered = 8,
    Closed = 6,
    Active = 9,
    Predicted = 5,
    Authoritative = 24,
    None = 28,
    Interpolated = 10,
    Sleeping = 18,
    Dirty = 11,
    Locked = 22,
    Queued = 12,
    Trigger = 26,
    Unreliable = 14,
    Open = 15,
    Muted = 32,
    Late = 17
};
inline const char* toString(TicketKind v) {
    switch (v) {
        case TicketKind::OneShot: return "OneShot";
        case TicketKind::Corrected: return "Corrected";
        case TicketKind::Ordered: return "Ordered";
        case TicketKind::Closed: return "Closed";
        case TicketKind::Active: return "Active";
        case TicketKind::Predicted: return "Predicted";
        case TicketKind::Authoritative: return "Authoritative";
        case TicketKind::None: return "None";
        case TicketKind::Interpolated: return "Interpolated";
        case TicketKind::Sleeping: return "Sleeping";
        case TicketKind::Dirty: return "Dirty";
        case TicketKind::Locked: return "Locked";
        case TicketKind::Queued: return "Queued";
        case TicketKind::Trigger: return "Trigger";
        case TicketKind::Unreliable: return "Unreliable";
        case TicketKind::Open: return "Open";
        case TicketKind::Muted: return "Muted";
        case TicketKind::Late: return "Late";
    }
    return "?";
}

enum class ProbeState : uint16_t {
    Unique = 0,
    Late = 1,
    Static = 2,
    Authoritative = 12,
    Streaming = 4,
    Queued = 10,
    Stalled = 6,
    Occluded = 7,
    Duplicate = 32,
    Draining = 18,
    Faded = 11,
    Ordered = 13,
    Muted = 24,
    Locked = 52,
    Kinematic = 14,
    Interpolated = 15,
    Sequenced = 16,
    Pending = 17,
    Open = 72,
    Dirty = 76,
    Sensor = 20,
    Shared = 84,
    Unreliable = 22,
    OneShot = 23,
    Trigger = 48,
    Evicted = 100
};
inline const char* toString(ProbeState v) {
    switch (v) {
        case ProbeState::Unique: return "Unique";
        case ProbeState::Late: return "Late";
        case ProbeState::Static: return "Static";
        case ProbeState::Authoritative: return "Authoritative";
        case ProbeState::Streaming: return "Streaming";
        case ProbeState::Queued: return "Queued";
        case ProbeState::Stalled: return "Stalled";
        case ProbeState::Occluded: return "Occluded";
        case ProbeState::Duplicate: return "Duplicate";
        case ProbeState::Draining: return "Draining";
        case ProbeState::Faded: return "Faded";
        case ProbeState::Ordered: return "Ordered";
        case ProbeState::Muted: return "Muted";
        case ProbeState::Locked: return "Locked";
        case ProbeState::Kinematic: return "Kinematic";
        case ProbeState::Interpolated: return "Interpolated";
        case ProbeState::Sequenced: return "Sequenced";
        case ProbeState::Pending: return "Pending";
        case ProbeState::Open: return "Open";
        case ProbeState::Dirty: return "Dirty";
        case ProbeState::Sensor: return "Sensor";
        case ProbeState::Shared: return "Shared";
        case ProbeState::Unreliable: return "Unreliable";
        case ProbeState::OneShot: return "OneShot";
        case ProbeState::Trigger: return "Trigger";
        case ProbeState::Evicted: return "Evicted";
    }
    return "?";
}

// IslandVec: 3-component vector helpers.
struct IslandVec { float x, y, z; };
inline IslandVec operator+(IslandVec a, IslandVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVec operator-(IslandVec a, IslandVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVec operator*(IslandVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVec a, IslandVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVec cross(IslandVec a, IslandVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVec a) { return std::sqrt(dot(a, a)); }
inline IslandVec normalize(IslandVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : IslandVec{0, 0, 0}; }
inline IslandVec lerp(IslandVec a, IslandVec b, float t) { return a + (b - a) * t; }

class ProbeWriterMt {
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
class ShardReaderOrdered {
public:
    ShardReaderOrdered(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct CursorStateOrdered {
    uint16_t health{};
    uint16_t lod{};
    uint16_t tick{};
    uint64_t mask{};
    int32_t anim{};
    uint32_t stance{};
    float velY{};
};
inline void write(ProbeWriterMt& w, const CursorStateOrdered& s) {
    w.writeVarint(0xBBE5);
    w.writeBits(static_cast<uint64_t>(s.health), 16);
    w.writeBits(static_cast<uint64_t>(s.lod), 16);
    w.writeBits(static_cast<uint64_t>(s.tick), 4);
    w.writeBits(static_cast<uint64_t>(s.mask), 32);
    w.writeBits(static_cast<uint64_t>(s.anim), 8);
    w.writeBits(static_cast<uint64_t>(s.stance), 8);
    w.writeFloat(s.velY, -1024.0f, 1024.0f, 14);
}
inline bool read(ShardReaderOrdered& r, CursorStateOrdered& s) {
    if (r.readVarint() != 0xBBE5u) return false;
    s.health = static_cast<uint16_t>(r.readBits(16));
    s.lod = static_cast<uint16_t>(r.readBits(16));
    s.tick = static_cast<uint16_t>(r.readBits(4));
    s.mask = static_cast<uint64_t>(r.readBits(32));
    s.anim = static_cast<int32_t>(r.readBits(8));
    s.stance = static_cast<uint32_t>(r.readBits(8));
    s.velY = r.readFloat(-1024.0f, 1024.0f, 14);
    return !r.bad();
}

// TokenEntity: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct TokenEntity {
    uint8_t lod{};
    uint32_t seq{};
    int32_t ping{};
    uint16_t ammo{};
    uint64_t state{};
};
class ContactBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaTokenEntity(const TokenEntity* base, const TokenEntity* cur, size_t count, ContactBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].lod != base[i].lod) { mask |= 1u << 0; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 1; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 2; }
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 3; }
        if (cur[i].state != base[i].state) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].lod), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].seq), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].ping), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].ammo), 4);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].state), 32);
    }
    w.flush();
    return changed;
}

class EntryWriterEx {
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
class InputReader {
public:
    InputReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct BoneStateOrdered {
    uint32_t seq{};
    float posX{};
    float posY{};
    float velY{};
    uint8_t ammo{};
    float yaw{};
    uint8_t armor{};
    float pitch{};
    uint32_t flags{};
};
inline void write(EntryWriterEx& w, const BoneStateOrdered& s) {
    w.writeVarint(0xC686);
    w.writeBits(static_cast<uint64_t>(s.seq), 32);
    w.writeFloat(s.posX, -512.0f, 512.0f, 14);
    w.writeFloat(s.posY, -360.0f, 360.0f, 18);
    w.writeFloat(s.velY, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.ammo), 4);
    w.writeFloat(s.yaw, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.armor), 8);
    w.writeFloat(s.pitch, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.flags), 32);
}
inline bool read(InputReader& r, BoneStateOrdered& s) {
    if (r.readVarint() != 0xC686u) return false;
    s.seq = static_cast<uint32_t>(r.readBits(32));
    s.posX = r.readFloat(-512.0f, 512.0f, 14);
    s.posY = r.readFloat(-360.0f, 360.0f, 18);
    s.velY = r.readFloat(-512.0f, 512.0f, 16);
    s.ammo = static_cast<uint8_t>(r.readBits(4));
    s.yaw = r.readFloat(-1024.0f, 1024.0f, 14);
    s.armor = static_cast<uint8_t>(r.readBits(8));
    s.pitch = r.readFloat(-1024.0f, 1024.0f, 14);
    s.flags = static_cast<uint32_t>(r.readBits(32));
    return !r.bad();
}

} // namespace ath::net
