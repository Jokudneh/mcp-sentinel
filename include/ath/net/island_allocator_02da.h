// include/ath/net/island_allocator_02da.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <memory>
#include <functional>
#include <condition_variable>
#include <mutex>
#include <cstdlib>
#include <utility>
#include <algorithm>
#include <thread>
#include <atomic>
#include <cmath>

namespace ath::net {

static constexpr const char* kBuild_02da = "41.30-beta";

enum class CellKind : uint16_t {
    Stalled = 0,
    Locked = 1,
    Retired = 2,
    Queued = 3,
    Visible = 4,
    Clean = 10,
    OneShot = 24,
    Ordered = 7,
    Reliable = 8,
    Corrected = 18,
    Sequenced = 11,
    Occluded = 12,
    Resident = 13,
    Interpolated = 52,
    Awake = 14,
    Culled = 30,
    Streaming = 16,
    Evicted = 34,
    Sleeping = 36,
    Dirty = 19,
    Open = 20,
    Dynamic = 84,
    Shared = 22,
    Ready = 92,
    Authoritative = 96,
    Resolved = 25,
    Ducked = 104,
    Unique = 27,
    Static = 56,
    Duplicate = 29,
    Kinematic = 60,
    None = 31,
    Idle = 64,
    Staged = 66,
    Late = 136,
    Muted = 140,
    Sensor = 37,
    Faded = 38,
    Pending = 39,
    Unreliable = 78
};
inline const char* toString(CellKind v) {
    switch (v) {
        case CellKind::Stalled: return "Stalled";
        case CellKind::Locked: return "Locked";
        case CellKind::Retired: return "Retired";
        case CellKind::Queued: return "Queued";
        case CellKind::Visible: return "Visible";
        case CellKind::Clean: return "Clean";
        case CellKind::OneShot: return "OneShot";
        case CellKind::Ordered: return "Ordered";
        case CellKind::Reliable: return "Reliable";
        case CellKind::Corrected: return "Corrected";
        case CellKind::Sequenced: return "Sequenced";
        case CellKind::Occluded: return "Occluded";
        case CellKind::Resident: return "Resident";
        case CellKind::Interpolated: return "Interpolated";
        case CellKind::Awake: return "Awake";
        case CellKind::Culled: return "Culled";
        case CellKind::Streaming: return "Streaming";
        case CellKind::Evicted: return "Evicted";
        case CellKind::Sleeping: return "Sleeping";
        case CellKind::Dirty: return "Dirty";
        case CellKind::Open: return "Open";
        case CellKind::Dynamic: return "Dynamic";
        case CellKind::Shared: return "Shared";
        case CellKind::Ready: return "Ready";
        case CellKind::Authoritative: return "Authoritative";
        case CellKind::Resolved: return "Resolved";
        case CellKind::Ducked: return "Ducked";
        case CellKind::Unique: return "Unique";
        case CellKind::Static: return "Static";
        case CellKind::Duplicate: return "Duplicate";
        case CellKind::Kinematic: return "Kinematic";
        case CellKind::None: return "None";
        case CellKind::Idle: return "Idle";
        case CellKind::Staged: return "Staged";
        case CellKind::Late: return "Late";
        case CellKind::Muted: return "Muted";
        case CellKind::Sensor: return "Sensor";
        case CellKind::Faded: return "Faded";
        case CellKind::Pending: return "Pending";
        case CellKind::Unreliable: return "Unreliable";
    }
    return "?";
}

// CellEntityOrdered: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct CellEntityOrdered {
    uint32_t flags{};
    uint32_t health{};
    uint32_t score{};
    uint32_t tick{};
    uint64_t armor{};
    uint16_t anim{};
};
class SpanBitSinkLocal {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaCellEntityOrdered(const CellEntityOrdered* base, const CellEntityOrdered* cur, size_t count, SpanBitSinkLocal& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].flags != base[i].flags) { mask |= 1u << 0; }
        if (cur[i].health != base[i].health) { mask |= 1u << 1; }
        if (cur[i].score != base[i].score) { mask |= 1u << 2; }
        if (cur[i].tick != base[i].tick) { mask |= 1u << 3; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 4; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].flags), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].health), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].score), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].tick), 32);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].armor), 32);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].anim), 4);
    }
    w.flush();
    return changed;
}

// InputEntity: snapshot delta against the last acknowledged baseline, 3 fields, per-entity change mask.
struct InputEntity {
    int32_t team{};
    uint8_t stance{};
    int32_t ammo{};
};
class ChunkBitSinkSparse {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaInputEntity(const InputEntity* base, const InputEntity* cur, size_t count, ChunkBitSinkSparse& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].team != base[i].team) { mask |= 1u << 0; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 1; }
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 2; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 3);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].team), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].stance), 4);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].ammo), 8);
    }
    w.flush();
    return changed;
}

// IslandEntityLinear: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct IslandEntityLinear {
    uint16_t armor{};
    uint64_t lod{};
    int32_t mask{};
    uint16_t flags{};
};
class ChannelBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaIslandEntityLinear(const IslandEntityLinear* base, const IslandEntityLinear* cur, size_t count, ChannelBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].armor != base[i].armor) { mask |= 1u << 0; }
        if (cur[i].lod != base[i].lod) { mask |= 1u << 1; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 2; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].armor), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].lod), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].mask), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].flags), 16);
    }
    w.flush();
    return changed;
}

// HandleHeaderPacked: wire header with sequence/ack window of 32 packets.
struct HandleHeaderPacked {
    uint16_t protocol = 0x1B14;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(HandleHeaderPacked& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const HandleHeaderPacked& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// LaneEntityShared: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct LaneEntityShared {
    uint16_t armor{};
    uint16_t score{};
    uint64_t state{};
    uint32_t ping{};
    uint8_t weapon{};
};
class ShardBitSinkLocal {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaLaneEntityShared(const LaneEntityShared* base, const LaneEntityShared* cur, size_t count, ShardBitSinkLocal& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].armor != base[i].armor) { mask |= 1u << 0; }
        if (cur[i].score != base[i].score) { mask |= 1u << 1; }
        if (cur[i].state != base[i].state) { mask |= 1u << 2; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 3; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].armor), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].score), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].state), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].ping), 32);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].weapon), 8);
    }
    w.flush();
    return changed;
}

// EpochHeader: wire header with sequence/ack window of 32 packets.
struct EpochHeader {
    uint16_t protocol = 0x4D1B;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(EpochHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const EpochHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// SocketVec: 3-component vector helpers.
struct SocketVec { float x, y, z; };
inline SocketVec operator+(SocketVec a, SocketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVec operator-(SocketVec a, SocketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVec operator*(SocketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVec a, SocketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVec cross(SocketVec a, SocketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVec a) { return std::sqrt(dot(a, a)); }
inline SocketVec normalize(SocketVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SocketVec{0, 0, 0}; }
inline SocketVec lerp(SocketVec a, SocketVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashRegionMixStable(const void* data, size_t n, uint32_t seed = 0x2C5271F3u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xEA21FDEBu; k = (k << 12) | (k >> 20); k *= 0xF4CAA161u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xA39180B2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xEA21FDEBu; t = (t << 12) | (t >> 20); t *= 0xF4CAA161u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// GlyphHeaderMt: wire header with sequence/ack window of 32 packets.
struct GlyphHeaderMt {
    uint16_t protocol = 0xBE33;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(GlyphHeaderMt& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const GlyphHeaderMt& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// InputActor: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct InputActor {
    int32_t seq{};
    uint64_t tick{};
    uint32_t ping{};
    uint32_t health{};
    int32_t flags{};
};
class HandleBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaInputActor(const InputActor* base, const InputActor* cur, size_t count, HandleBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].seq != base[i].seq) { mask |= 1u << 0; }
        if (cur[i].tick != base[i].tick) { mask |= 1u << 1; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 2; }
        if (cur[i].health != base[i].health) { mask |= 1u << 3; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].seq), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].tick), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].ping), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].health), 16);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].flags), 32);
    }
    w.flush();
    return changed;
}

// EntryHeaderLinear: wire header with sequence/ack window of 16 packets.
struct EntryHeaderLinear {
    uint16_t protocol = 0xDECB;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(EntryHeaderLinear& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const EntryHeaderLinear& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// TokenActor: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct TokenActor {
    uint8_t mask{};
    uint8_t health{};
    uint16_t entityId{};
    uint64_t flags{};
};
class FenceBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaTokenActor(const TokenActor* base, const TokenActor* cur, size_t count, FenceBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].mask != base[i].mask) { mask |= 1u << 0; }
        if (cur[i].health != base[i].health) { mask |= 1u << 1; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 2; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].mask), 4);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].health), 4);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].entityId), 4);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].flags), 32);
    }
    w.flush();
    return changed;
}

inline uint32_t hashEntryMix(const void* data, size_t n, uint32_t seed = 0x218FEAA7u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB43060C3u; k = (k << 12) | (k >> 20); k *= 0x95092D43u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xED26678Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB43060C3u; t = (t << 12) | (t >> 20); t *= 0x95092D43u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// RegionHeader: wire header with sequence/ack window of 16 packets.
struct RegionHeader {
    uint16_t protocol = 0x244F;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(RegionHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const RegionHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

} // namespace ath::net
