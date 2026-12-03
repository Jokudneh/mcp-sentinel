// include/ath/net/socket_registry_0058.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <cstdint>
#include <condition_variable>
#include <mutex>
#include <cstring>
#include <string>
#include "ath/audio/cursor_reader_004a.h"
#include "ath/audio/ticket_window_0f03.h"

namespace ath::net {

static constexpr const char* kBuild_0058 = "41.30-beta";

// EntryVecOrdered: 3-component vector helpers.
struct EntryVecOrdered { float x, y, z; };
inline EntryVecOrdered operator+(EntryVecOrdered a, EntryVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EntryVecOrdered operator-(EntryVecOrdered a, EntryVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EntryVecOrdered operator*(EntryVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EntryVecOrdered a, EntryVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EntryVecOrdered cross(EntryVecOrdered a, EntryVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EntryVecOrdered a) { return std::sqrt(dot(a, a)); }
inline EntryVecOrdered normalize(EntryVecOrdered a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : EntryVecOrdered{0, 0, 0}; }
inline EntryVecOrdered lerp(EntryVecOrdered a, EntryVecOrdered b, float t) { return a + (b - a) * t; }

class GlyphWriter {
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
class TicketReader {
public:
    TicketReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct EntryStateMt {
    uint8_t score{};
    int32_t ammo{};
    int32_t anim{};
    float posY{};
    float pitch{};
    uint64_t weapon{};
    int32_t stance{};
    uint32_t seq{};
    int32_t health{};
};
inline void write(GlyphWriter& w, const EntryStateMt& s) {
    w.writeVarint(0x0878);
    w.writeBits(static_cast<uint64_t>(s.score), 4);
    w.writeBits(static_cast<uint64_t>(s.ammo), 8);
    w.writeBits(static_cast<uint64_t>(s.anim), 32);
    w.writeFloat(s.posY, -512.0f, 512.0f, 18);
    w.writeFloat(s.pitch, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.weapon), 32);
    w.writeBits(static_cast<uint64_t>(s.stance), 16);
    w.writeBits(static_cast<uint64_t>(s.seq), 32);
    w.writeBits(static_cast<uint64_t>(s.health), 16);
}
inline bool read(TicketReader& r, EntryStateMt& s) {
    if (r.readVarint() != 0x0878u) return false;
    s.score = static_cast<uint8_t>(r.readBits(4));
    s.ammo = static_cast<int32_t>(r.readBits(8));
    s.anim = static_cast<int32_t>(r.readBits(32));
    s.posY = r.readFloat(-512.0f, 512.0f, 18);
    s.pitch = r.readFloat(-1024.0f, 1024.0f, 18);
    s.weapon = static_cast<uint64_t>(r.readBits(32));
    s.stance = static_cast<int32_t>(r.readBits(16));
    s.seq = static_cast<uint32_t>(r.readBits(32));
    s.health = static_cast<int32_t>(r.readBits(16));
    return !r.bad();
}

enum class CursorKind : uint16_t {
    Dynamic = 0,
    Trigger = 4,
    Interpolated = 2,
    Late = 3,
    Active = 8,
    Faded = 5,
    Culled = 24,
    Awake = 7,
    Kinematic = 32,
    Authoritative = 9,
    Closed = 10,
    Retired = 11
};
inline const char* toString(CursorKind v) {
    switch (v) {
        case CursorKind::Dynamic: return "Dynamic";
        case CursorKind::Trigger: return "Trigger";
        case CursorKind::Interpolated: return "Interpolated";
        case CursorKind::Late: return "Late";
        case CursorKind::Active: return "Active";
        case CursorKind::Faded: return "Faded";
        case CursorKind::Culled: return "Culled";
        case CursorKind::Awake: return "Awake";
        case CursorKind::Kinematic: return "Kinematic";
        case CursorKind::Authoritative: return "Authoritative";
        case CursorKind::Closed: return "Closed";
        case CursorKind::Retired: return "Retired";
    }
    return "?";
}

enum class VoiceKind : uint16_t {
    Dirty = 0,
    Corrected = 1,
    Idle = 2,
    Interpolated = 3,
    Sensor = 16,
    Closed = 5,
    Predicted = 6,
    Resolved = 28,
    Visible = 8,
    Locked = 9,
    Queued = 10,
    Sleeping = 11,
    Evicted = 12,
    Stalled = 13,
    Acked = 14,
    Unreliable = 30,
    Trigger = 17,
    Muted = 68,
    Draining = 18,
    None = 19,
    Streaming = 20,
    Pending = 84,
    Reliable = 22,
    Shared = 46,
    Late = 24,
    OneShot = 25,
    Sequenced = 104,
    Ordered = 108,
    Ready = 29,
    Open = 58,
    Looping = 31
};
inline const char* toString(VoiceKind v) {
    switch (v) {
        case VoiceKind::Dirty: return "Dirty";
        case VoiceKind::Corrected: return "Corrected";
        case VoiceKind::Idle: return "Idle";
        case VoiceKind::Interpolated: return "Interpolated";
        case VoiceKind::Sensor: return "Sensor";
        case VoiceKind::Closed: return "Closed";
        case VoiceKind::Predicted: return "Predicted";
        case VoiceKind::Resolved: return "Resolved";
        case VoiceKind::Visible: return "Visible";
        case VoiceKind::Locked: return "Locked";
        case VoiceKind::Queued: return "Queued";
        case VoiceKind::Sleeping: return "Sleeping";
        case VoiceKind::Evicted: return "Evicted";
        case VoiceKind::Stalled: return "Stalled";
        case VoiceKind::Acked: return "Acked";
        case VoiceKind::Unreliable: return "Unreliable";
        case VoiceKind::Trigger: return "Trigger";
        case VoiceKind::Muted: return "Muted";
        case VoiceKind::Draining: return "Draining";
        case VoiceKind::None: return "None";
        case VoiceKind::Streaming: return "Streaming";
        case VoiceKind::Pending: return "Pending";
        case VoiceKind::Reliable: return "Reliable";
        case VoiceKind::Shared: return "Shared";
        case VoiceKind::Late: return "Late";
        case VoiceKind::OneShot: return "OneShot";
        case VoiceKind::Sequenced: return "Sequenced";
        case VoiceKind::Ordered: return "Ordered";
        case VoiceKind::Ready: return "Ready";
        case VoiceKind::Open: return "Open";
        case VoiceKind::Looping: return "Looping";
    }
    return "?";
}

// GlyphActor: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct GlyphActor {
    uint32_t weapon{};
    uint16_t health{};
    int32_t mask{};
    uint32_t flags{};
    int32_t lod{};
    int32_t ping{};
};
class LayerBitSinkMt {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaGlyphActor(const GlyphActor* base, const GlyphActor* cur, size_t count, LayerBitSinkMt& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 0; }
        if (cur[i].health != base[i].health) { mask |= 1u << 1; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 2; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 3; }
        if (cur[i].lod != base[i].lod) { mask |= 1u << 4; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].weapon), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].health), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].mask), 16);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].flags), 32);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].lod), 16);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].ping), 32);
    }
    w.flush();
    return changed;
}

// BatchHeader: wire header with sequence/ack window of 32 packets.
struct BatchHeader {
    uint16_t protocol = 0x995F;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(BatchHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const BatchHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// LayerHeader: wire header with sequence/ack window of 32 packets.
struct LayerHeader {
    uint16_t protocol = 0xBA8D;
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

// ChannelHeaderLocal: wire header with sequence/ack window of 32 packets.
struct ChannelHeaderLocal {
    uint16_t protocol = 0xED3F;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(ChannelHeaderLocal& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const ChannelHeaderLocal& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// ReplicaActor: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct ReplicaActor {
    uint64_t mask{};
    uint64_t team{};
    uint64_t health{};
    uint16_t armor{};
    uint64_t anim{};
};
class FrameBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaReplicaActor(const ReplicaActor* base, const ReplicaActor* cur, size_t count, FrameBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].mask != base[i].mask) { mask |= 1u << 0; }
        if (cur[i].team != base[i].team) { mask |= 1u << 1; }
        if (cur[i].health != base[i].health) { mask |= 1u << 2; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 3; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].mask), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].team), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].health), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].armor), 4);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].anim), 32);
    }
    w.flush();
    return changed;
}

class EpochWriterSparse {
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
class ReplicaReader {
public:
    ReplicaReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct PixelState {
    int32_t weapon{};
    uint8_t flags{};
    float posY{};
    float velZ{};
    int32_t score{};
    uint32_t armor{};
    float velY{};
    uint16_t seq{};
    uint32_t anim{};
};
inline void write(EpochWriterSparse& w, const PixelState& s) {
    w.writeVarint(0x9240);
    w.writeBits(static_cast<uint64_t>(s.weapon), 8);
    w.writeBits(static_cast<uint64_t>(s.flags), 4);
    w.writeFloat(s.posY, -512.0f, 512.0f, 18);
    w.writeFloat(s.velZ, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.score), 8);
    w.writeBits(static_cast<uint64_t>(s.armor), 8);
    w.writeFloat(s.velY, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.seq), 4);
    w.writeBits(static_cast<uint64_t>(s.anim), 8);
}
inline bool read(ReplicaReader& r, PixelState& s) {
    if (r.readVarint() != 0x9240u) return false;
    s.weapon = static_cast<int32_t>(r.readBits(8));
    s.flags = static_cast<uint8_t>(r.readBits(4));
    s.posY = r.readFloat(-512.0f, 512.0f, 18);
    s.velZ = r.readFloat(-360.0f, 360.0f, 16);
    s.score = static_cast<int32_t>(r.readBits(8));
    s.armor = static_cast<uint32_t>(r.readBits(8));
    s.velY = r.readFloat(-512.0f, 512.0f, 18);
    s.seq = static_cast<uint16_t>(r.readBits(4));
    s.anim = static_cast<uint32_t>(r.readBits(8));
    return !r.bad();
}

enum class ChunkStateMt : uint16_t {
    Kinematic = 0,
    Locked = 4,
    Occluded = 8,
    Draining = 3,
    Faded = 5,
    Trigger = 6,
    Resolved = 7,
    Sensor = 28,
    Muted = 9,
    Sequenced = 36,
    Ducked = 40,
    Static = 22,
    Ready = 48,
    Evicted = 13,
    Late = 14,
    Predicted = 30,
    Authoritative = 16,
    Ordered = 34,
    Idle = 37,
    None = 38,
    Stalled = 20,
    Corrected = 42,
    Pending = 23,
    Active = 24,
    Open = 25,
    Dynamic = 26,
    Sleeping = 27
};
inline const char* toString(ChunkStateMt v) {
    switch (v) {
        case ChunkStateMt::Kinematic: return "Kinematic";
        case ChunkStateMt::Locked: return "Locked";
        case ChunkStateMt::Occluded: return "Occluded";
        case ChunkStateMt::Draining: return "Draining";
        case ChunkStateMt::Faded: return "Faded";
        case ChunkStateMt::Trigger: return "Trigger";
        case ChunkStateMt::Resolved: return "Resolved";
        case ChunkStateMt::Sensor: return "Sensor";
        case ChunkStateMt::Muted: return "Muted";
        case ChunkStateMt::Sequenced: return "Sequenced";
        case ChunkStateMt::Ducked: return "Ducked";
        case ChunkStateMt::Static: return "Static";
        case ChunkStateMt::Ready: return "Ready";
        case ChunkStateMt::Evicted: return "Evicted";
        case ChunkStateMt::Late: return "Late";
        case ChunkStateMt::Predicted: return "Predicted";
        case ChunkStateMt::Authoritative: return "Authoritative";
        case ChunkStateMt::Ordered: return "Ordered";
        case ChunkStateMt::Idle: return "Idle";
        case ChunkStateMt::None: return "None";
        case ChunkStateMt::Stalled: return "Stalled";
        case ChunkStateMt::Corrected: return "Corrected";
        case ChunkStateMt::Pending: return "Pending";
        case ChunkStateMt::Active: return "Active";
        case ChunkStateMt::Open: return "Open";
        case ChunkStateMt::Dynamic: return "Dynamic";
        case ChunkStateMt::Sleeping: return "Sleeping";
    }
    return "?";
}

class InputWriterShared {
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
struct SpanRecord {
    int32_t health{};
    uint8_t entityId{};
    uint8_t state{};
    float posZ{};
    uint32_t score{};
};
inline void write(InputWriterShared& w, const SpanRecord& s) {
    w.writeVarint(0xF637);
    w.writeBits(static_cast<uint64_t>(s.health), 16);
    w.writeBits(static_cast<uint64_t>(s.entityId), 4);
    w.writeBits(static_cast<uint64_t>(s.state), 4);
    w.writeFloat(s.posZ, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.score), 32);
}
inline bool read(FenceReader& r, SpanRecord& s) {
    if (r.readVarint() != 0xF637u) return false;
    s.health = static_cast<int32_t>(r.readBits(16));
    s.entityId = static_cast<uint8_t>(r.readBits(4));
    s.state = static_cast<uint8_t>(r.readBits(4));
    s.posZ = r.readFloat(-360.0f, 360.0f, 14);
    s.score = static_cast<uint32_t>(r.readBits(32));
    return !r.bad();
}

class AnchorWriter {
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
class BoneReader {
public:
    BoneReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct FrameRecord {
    float velY{};
    uint16_t team{};
    uint32_t tick{};
    float velZ{};
    uint16_t state{};
    uint32_t health{};
};
inline void write(AnchorWriter& w, const FrameRecord& s) {
    w.writeVarint(0x5682);
    w.writeFloat(s.velY, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.team), 8);
    w.writeBits(static_cast<uint64_t>(s.tick), 32);
    w.writeFloat(s.velZ, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.state), 8);
    w.writeBits(static_cast<uint64_t>(s.health), 32);
}
inline bool read(BoneReader& r, FrameRecord& s) {
    if (r.readVarint() != 0x5682u) return false;
    s.velY = r.readFloat(-512.0f, 512.0f, 18);
    s.team = static_cast<uint16_t>(r.readBits(8));
    s.tick = static_cast<uint32_t>(r.readBits(32));
    s.velZ = r.readFloat(-360.0f, 360.0f, 18);
    s.state = static_cast<uint16_t>(r.readBits(8));
    s.health = static_cast<uint32_t>(r.readBits(32));
    return !r.bad();
}

// GlyphSinkDense: ring of formatted log records; oldest overwritten when full.
class GlyphSinkDense {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ShardActor: snapshot delta against the last acknowledged baseline, 3 fields, per-entity change mask.
struct ShardActor {
    uint8_t team{};
    int32_t anim{};
    uint8_t mask{};
};
class EpochBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaShardActor(const ShardActor* base, const ShardActor* cur, size_t count, EpochBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].team != base[i].team) { mask |= 1u << 0; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 1; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 2; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 3);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].team), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].anim), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].mask), 4);
    }
    w.flush();
    return changed;
}

// ShardHeaderStable: wire header with sequence/ack window of 32 packets.
struct ShardHeaderStable {
    uint16_t protocol = 0x6A8D;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(ShardHeaderStable& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const ShardHeaderStable& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// ContactHeaderLite: wire header with sequence/ack window of 32 packets.
struct ContactHeaderLite {
    uint16_t protocol = 0xA936;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(ContactHeaderLite& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const ContactHeaderLite& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

class GlyphWriterSparse {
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
class VoiceReader {
public:
    VoiceReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ChannelMsgOrdered {
    float velX{};
    uint8_t health{};
    uint32_t flags{};
    uint8_t tick{};
    int32_t ping{};
};
inline void write(GlyphWriterSparse& w, const ChannelMsgOrdered& s) {
    w.writeVarint(0x3340);
    w.writeFloat(s.velX, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.health), 4);
    w.writeBits(static_cast<uint64_t>(s.flags), 8);
    w.writeBits(static_cast<uint64_t>(s.tick), 8);
    w.writeBits(static_cast<uint64_t>(s.ping), 8);
}
inline bool read(VoiceReader& r, ChannelMsgOrdered& s) {
    if (r.readVarint() != 0x3340u) return false;
    s.velX = r.readFloat(-360.0f, 360.0f, 18);
    s.health = static_cast<uint8_t>(r.readBits(4));
    s.flags = static_cast<uint32_t>(r.readBits(8));
    s.tick = static_cast<uint8_t>(r.readBits(8));
    s.ping = static_cast<int32_t>(r.readBits(8));
    return !r.bad();
}

} // namespace ath::net
