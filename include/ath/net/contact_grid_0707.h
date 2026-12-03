// include/ath/net/contact_grid_0707.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <array>
#include <cstring>
#include <new>
#include <cstdint>
#include <functional>
#include <algorithm>
#include <condition_variable>
#include <cmath>
#include <cstdlib>
#include <cstddef>

namespace ath::net {

static constexpr const char* kBuild_0707 = "41.30-beta";

// ReplicaHeader: wire header with sequence/ack window of 16 packets.
struct ReplicaHeader {
    uint16_t protocol = 0xBEFA;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(ReplicaHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const ReplicaHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// CellActor: snapshot delta against the last acknowledged baseline, 3 fields, per-entity change mask.
struct CellActor {
    uint32_t flags{};
    uint64_t team{};
    int32_t armor{};
};
class RegionBitSinkOrdered {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaCellActor(const CellActor* base, const CellActor* cur, size_t count, RegionBitSinkOrdered& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].flags != base[i].flags) { mask |= 1u << 0; }
        if (cur[i].team != base[i].team) { mask |= 1u << 1; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 2; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 3);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].flags), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].team), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].armor), 8);
    }
    w.flush();
    return changed;
}

class ChannelWriterEx {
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
class EntryReaderFast {
public:
    EntryReaderFast(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct LaneStateLite {
    float posY{};
    uint32_t anim{};
    uint8_t health{};
    float velY{};
    float posX{};
    uint8_t score{};
    uint16_t stance{};
    uint8_t weapon{};
};
inline void write(ChannelWriterEx& w, const LaneStateLite& s) {
    w.writeVarint(0xF5C7);
    w.writeFloat(s.posY, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.anim), 8);
    w.writeBits(static_cast<uint64_t>(s.health), 4);
    w.writeFloat(s.velY, -512.0f, 512.0f, 16);
    w.writeFloat(s.posX, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.score), 8);
    w.writeBits(static_cast<uint64_t>(s.stance), 16);
    w.writeBits(static_cast<uint64_t>(s.weapon), 4);
}
inline bool read(EntryReaderFast& r, LaneStateLite& s) {
    if (r.readVarint() != 0xF5C7u) return false;
    s.posY = r.readFloat(-360.0f, 360.0f, 14);
    s.anim = static_cast<uint32_t>(r.readBits(8));
    s.health = static_cast<uint8_t>(r.readBits(4));
    s.velY = r.readFloat(-512.0f, 512.0f, 16);
    s.posX = r.readFloat(-360.0f, 360.0f, 14);
    s.score = static_cast<uint8_t>(r.readBits(8));
    s.stance = static_cast<uint16_t>(r.readBits(16));
    s.weapon = static_cast<uint8_t>(r.readBits(4));
    return !r.bad();
}

// CursorHeader: wire header with sequence/ack window of 16 packets.
struct CursorHeader {
    uint16_t protocol = 0x8F8A;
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
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const CursorHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// VoiceVecLocal: 3-component vector helpers.
struct VoiceVecLocal { float x, y, z; };
inline VoiceVecLocal operator+(VoiceVecLocal a, VoiceVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline VoiceVecLocal operator-(VoiceVecLocal a, VoiceVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline VoiceVecLocal operator*(VoiceVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(VoiceVecLocal a, VoiceVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline VoiceVecLocal cross(VoiceVecLocal a, VoiceVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(VoiceVecLocal a) { return std::sqrt(dot(a, a)); }
inline VoiceVecLocal normalize(VoiceVecLocal a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : VoiceVecLocal{0, 0, 0}; }
inline VoiceVecLocal lerp(VoiceVecLocal a, VoiceVecLocal b, float t) { return a + (b - a) * t; }

// ProbeActor: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct ProbeActor {
    uint16_t mask{};
    uint64_t ammo{};
    uint8_t team{};
    uint32_t ping{};
    uint32_t stance{};
    int32_t seq{};
};
class LaneBitSinkLinear {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaProbeActor(const ProbeActor* base, const ProbeActor* cur, size_t count, LaneBitSinkLinear& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].mask != base[i].mask) { mask |= 1u << 0; }
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 1; }
        if (cur[i].team != base[i].team) { mask |= 1u << 2; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 3; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 4; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].mask), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].ammo), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].team), 4);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].ping), 16);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].stance), 8);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].seq), 8);
    }
    w.flush();
    return changed;
}

} // namespace ath::net
