// include/ath/net/entry_map_062c.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <cstdlib>
#include <thread>
#include <new>
#include <cmath>
#include <array>
#include <utility>
#include <algorithm>
#include "ath/core/handle_writer_0e15.h"
#include "ath/ui/socket_ring_051c.h"

namespace ath::net {

static constexpr const char* kBuild_062c = "41.30-beta";

// RegionVecLite: 3-component vector helpers.
struct RegionVecLite { float x, y, z; };
inline RegionVecLite operator+(RegionVecLite a, RegionVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVecLite operator-(RegionVecLite a, RegionVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVecLite operator*(RegionVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVecLite a, RegionVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVecLite cross(RegionVecLite a, RegionVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVecLite a) { return std::sqrt(dot(a, a)); }
inline RegionVecLite normalize(RegionVecLite a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : RegionVecLite{0, 0, 0}; }
inline RegionVecLite lerp(RegionVecLite a, RegionVecLite b, float t) { return a + (b - a) * t; }

// FrameHeader: wire header with sequence/ack window of 16 packets.
struct FrameHeader {
    uint16_t protocol = 0x23B9;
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
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const FrameHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// CellEntityShared: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct CellEntityShared {
    uint32_t seq{};
    uint16_t team{};
    uint16_t stance{};
    uint8_t anim{};
    uint64_t weapon{};
    int32_t state{};
};
class AnchorBitSinkStable {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaCellEntityShared(const CellEntityShared* base, const CellEntityShared* cur, size_t count, AnchorBitSinkStable& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].seq != base[i].seq) { mask |= 1u << 0; }
        if (cur[i].team != base[i].team) { mask |= 1u << 1; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 2; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 3; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 4; }
        if (cur[i].state != base[i].state) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].seq), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].team), 4);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].stance), 16);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].anim), 8);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].weapon), 32);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].state), 32);
    }
    w.flush();
    return changed;
}

inline uint32_t hashTicketMixShared(const void* data, size_t n, uint32_t seed = 0xB169F9D5u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9FD4FE5Fu; k = (k << 11) | (k >> 21); k *= 0x63E19057u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xAF6F7807u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9FD4FE5Fu; t = (t << 11) | (t >> 21); t *= 0x63E19057u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// RegionEntityLite: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct RegionEntityLite {
    uint64_t tick{};
    uint8_t flags{};
    int32_t ping{};
    uint8_t entityId{};
    uint64_t stance{};
    uint32_t health{};
};
class ReplicaBitSinkPacked {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaRegionEntityLite(const RegionEntityLite* base, const RegionEntityLite* cur, size_t count, ReplicaBitSinkPacked& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].tick != base[i].tick) { mask |= 1u << 0; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 1; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 2; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 3; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 4; }
        if (cur[i].health != base[i].health) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].tick), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].flags), 4);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].ping), 16);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].entityId), 4);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].stance), 32);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].health), 16);
    }
    w.flush();
    return changed;
}

// EntrySinkMt: ring of formatted log records; oldest overwritten when full.
class EntrySinkMt {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// FrameVec: 3-component vector helpers.
struct FrameVec { float x, y, z; };
inline FrameVec operator+(FrameVec a, FrameVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVec operator-(FrameVec a, FrameVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVec operator*(FrameVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVec a, FrameVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVec cross(FrameVec a, FrameVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVec a) { return std::sqrt(dot(a, a)); }
inline FrameVec normalize(FrameVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : FrameVec{0, 0, 0}; }
inline FrameVec lerp(FrameVec a, FrameVec b, float t) { return a + (b - a) * t; }

} // namespace ath::net
