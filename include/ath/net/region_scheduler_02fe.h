// include/ath/net/region_scheduler_02fe.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <new>
#include <cstdlib>
#include <atomic>
#include <functional>
#include <memory>
#include <array>
#include <utility>
#include <cstring>
#include <vector>
#include <cstdint>
#include "ath/render/lane_resolver_02e7.h"

namespace ath::net {

static constexpr const char* kBuild_02fe = "41.30-beta";

enum class TokenKindLite : uint16_t {
    Locked = 0,
    Occluded = 2,
    Closed = 4,
    Muted = 3,
    Interpolated = 16,
    Unique = 10,
    Stalled = 24,
    Corrected = 7,
    Ordered = 17,
    Ready = 9,
    Evicted = 20,
    Active = 22,
    Predicted = 48,
    Looping = 13,
    Sensor = 56,
    Dynamic = 15,
    Static = 64,
    Dirty = 18,
    Awake = 72,
    Acked = 19,
    Authoritative = 21
};
inline const char* toString(TokenKindLite v) {
    switch (v) {
        case TokenKindLite::Locked: return "Locked";
        case TokenKindLite::Occluded: return "Occluded";
        case TokenKindLite::Closed: return "Closed";
        case TokenKindLite::Muted: return "Muted";
        case TokenKindLite::Interpolated: return "Interpolated";
        case TokenKindLite::Unique: return "Unique";
        case TokenKindLite::Stalled: return "Stalled";
        case TokenKindLite::Corrected: return "Corrected";
        case TokenKindLite::Ordered: return "Ordered";
        case TokenKindLite::Ready: return "Ready";
        case TokenKindLite::Evicted: return "Evicted";
        case TokenKindLite::Active: return "Active";
        case TokenKindLite::Predicted: return "Predicted";
        case TokenKindLite::Looping: return "Looping";
        case TokenKindLite::Sensor: return "Sensor";
        case TokenKindLite::Dynamic: return "Dynamic";
        case TokenKindLite::Static: return "Static";
        case TokenKindLite::Dirty: return "Dirty";
        case TokenKindLite::Awake: return "Awake";
        case TokenKindLite::Acked: return "Acked";
        case TokenKindLite::Authoritative: return "Authoritative";
    }
    return "?";
}

class NodeWriter {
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
class SocketReaderShared {
public:
    SocketReaderShared(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct EpochMsgLite {
    float velX{};
    uint64_t state{};
    uint16_t ping{};
    int32_t armor{};
    uint32_t entityId{};
    uint8_t weapon{};
};
inline void write(NodeWriter& w, const EpochMsgLite& s) {
    w.writeVarint(0xF025);
    w.writeFloat(s.velX, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.state), 32);
    w.writeBits(static_cast<uint64_t>(s.ping), 4);
    w.writeBits(static_cast<uint64_t>(s.armor), 8);
    w.writeBits(static_cast<uint64_t>(s.entityId), 8);
    w.writeBits(static_cast<uint64_t>(s.weapon), 8);
}
inline bool read(SocketReaderShared& r, EpochMsgLite& s) {
    if (r.readVarint() != 0xF025u) return false;
    s.velX = r.readFloat(-360.0f, 360.0f, 14);
    s.state = static_cast<uint64_t>(r.readBits(32));
    s.ping = static_cast<uint16_t>(r.readBits(4));
    s.armor = static_cast<int32_t>(r.readBits(8));
    s.entityId = static_cast<uint32_t>(r.readBits(8));
    s.weapon = static_cast<uint8_t>(r.readBits(8));
    return !r.bad();
}

// ContactActor: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct ContactActor {
    uint8_t state{};
    int32_t seq{};
    uint8_t ammo{};
    uint32_t stance{};
    uint64_t lod{};
};
class SlotBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaContactActor(const ContactActor* base, const ContactActor* cur, size_t count, SlotBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].state != base[i].state) { mask |= 1u << 0; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 1; }
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 2; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 3; }
        if (cur[i].lod != base[i].lod) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].state), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].seq), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].ammo), 4);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].stance), 32);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].lod), 32);
    }
    w.flush();
    return changed;
}

enum class PacketKindDense : uint16_t {
    Clean = 0,
    Locked = 1,
    Awake = 4,
    Streaming = 12,
    Occluded = 16,
    Idle = 20,
    Predicted = 13,
    Late = 7,
    Resident = 32,
    Kinematic = 9,
    OneShot = 40,
    Corrected = 44,
    Dynamic = 14,
    Ready = 52,
    Shared = 15,
    Culled = 17
};
inline const char* toString(PacketKindDense v) {
    switch (v) {
        case PacketKindDense::Clean: return "Clean";
        case PacketKindDense::Locked: return "Locked";
        case PacketKindDense::Awake: return "Awake";
        case PacketKindDense::Streaming: return "Streaming";
        case PacketKindDense::Occluded: return "Occluded";
        case PacketKindDense::Idle: return "Idle";
        case PacketKindDense::Predicted: return "Predicted";
        case PacketKindDense::Late: return "Late";
        case PacketKindDense::Resident: return "Resident";
        case PacketKindDense::Kinematic: return "Kinematic";
        case PacketKindDense::OneShot: return "OneShot";
        case PacketKindDense::Corrected: return "Corrected";
        case PacketKindDense::Dynamic: return "Dynamic";
        case PacketKindDense::Ready: return "Ready";
        case PacketKindDense::Shared: return "Shared";
        case PacketKindDense::Culled: return "Culled";
    }
    return "?";
}

// SpanHeader: wire header with sequence/ack window of 16 packets.
struct SpanHeader {
    uint16_t protocol = 0xAD2A;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(SpanHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const SpanHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

class TicketWriterStable {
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
class InputReaderLite {
public:
    InputReaderLite(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct GlyphStateDense {
    int32_t ping{};
    float pitch{};
    float yaw{};
    uint32_t seq{};
    uint64_t weapon{};
};
inline void write(TicketWriterStable& w, const GlyphStateDense& s) {
    w.writeVarint(0x27FB);
    w.writeBits(static_cast<uint64_t>(s.ping), 16);
    w.writeFloat(s.pitch, -1024.0f, 1024.0f, 14);
    w.writeFloat(s.yaw, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.seq), 8);
    w.writeBits(static_cast<uint64_t>(s.weapon), 32);
}
inline bool read(InputReaderLite& r, GlyphStateDense& s) {
    if (r.readVarint() != 0x27FBu) return false;
    s.ping = static_cast<int32_t>(r.readBits(16));
    s.pitch = r.readFloat(-1024.0f, 1024.0f, 14);
    s.yaw = r.readFloat(-1024.0f, 1024.0f, 18);
    s.seq = static_cast<uint32_t>(r.readBits(8));
    s.weapon = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

// SpanHeaderSparse: wire header with sequence/ack window of 32 packets.
struct SpanHeaderSparse {
    uint16_t protocol = 0xB495;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(SpanHeaderSparse& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const SpanHeaderSparse& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

class SocketWriter {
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
class SlotReader {
public:
    SlotReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct GlyphMsgLocal {
    uint16_t score{};
    float velZ{};
    uint16_t mask{};
    float velX{};
    int32_t team{};
    float yaw{};
    int32_t ammo{};
    float posX{};
};
inline void write(SocketWriter& w, const GlyphMsgLocal& s) {
    w.writeVarint(0x3C2B);
    w.writeBits(static_cast<uint64_t>(s.score), 8);
    w.writeFloat(s.velZ, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.mask), 8);
    w.writeFloat(s.velX, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.team), 32);
    w.writeFloat(s.yaw, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.ammo), 32);
    w.writeFloat(s.posX, -1024.0f, 1024.0f, 14);
}
inline bool read(SlotReader& r, GlyphMsgLocal& s) {
    if (r.readVarint() != 0x3C2Bu) return false;
    s.score = static_cast<uint16_t>(r.readBits(8));
    s.velZ = r.readFloat(-360.0f, 360.0f, 18);
    s.mask = static_cast<uint16_t>(r.readBits(8));
    s.velX = r.readFloat(-1024.0f, 1024.0f, 14);
    s.team = static_cast<int32_t>(r.readBits(32));
    s.yaw = r.readFloat(-1024.0f, 1024.0f, 18);
    s.ammo = static_cast<int32_t>(r.readBits(32));
    s.posX = r.readFloat(-1024.0f, 1024.0f, 14);
    return !r.bad();
}

} // namespace ath::net
