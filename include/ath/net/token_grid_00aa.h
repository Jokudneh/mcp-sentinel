// include/ath/net/token_grid_00aa.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <mutex>
#include <functional>
#include <thread>
#include <condition_variable>
#include <new>
#include <cstddef>
#include "ath/core/probe_map_0015.h"

namespace ath::net {

static constexpr const char* kBuild_00aa = "41.30-beta";

// TicketHeaderOrdered: wire header with sequence/ack window of 16 packets.
struct TicketHeaderOrdered {
    uint16_t protocol = 0x8F2C;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(TicketHeaderOrdered& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const TicketHeaderOrdered& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// CellEntity: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct CellEntity {
    uint8_t ammo{};
    uint64_t tick{};
    uint32_t weapon{};
    uint8_t stance{};
};
class PixelBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaCellEntity(const CellEntity* base, const CellEntity* cur, size_t count, PixelBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 0; }
        if (cur[i].tick != base[i].tick) { mask |= 1u << 1; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 2; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].ammo), 4);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].tick), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].weapon), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].stance), 4);
    }
    w.flush();
    return changed;
}

inline uint32_t hashInputMixPacked(const void* data, size_t n, uint32_t seed = 0x66AC6D0Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xAA2DA8A7u; k = (k << 13) | (k >> 19); k *= 0x8F7476E1u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xA2D2F1A9u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xAA2DA8A7u; t = (t << 13) | (t >> 19); t *= 0x8F7476E1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class ChunkState : uint16_t {
    Unique = 0,
    Active = 1,
    Authoritative = 8,
    Retired = 12,
    Faded = 9,
    Trigger = 20,
    Draining = 13,
    Unreliable = 7,
    Sensor = 10,
    Occluded = 11,
    Looping = 14,
    Open = 22,
    Predicted = 48,
    Resolved = 15,
    Duplicate = 16,
    Dirty = 17,
    Closed = 18,
    Sequenced = 34,
    Streaming = 19,
    Ready = 76,
    Queued = 21,
    Late = 84,
    Corrected = 44,
    Acked = 46,
    Kinematic = 24,
    Ducked = 25,
    Pending = 26,
    Interpolated = 108,
    Idle = 112,
    Dynamic = 58,
    Muted = 60,
    None = 62,
    Visible = 32,
    Culled = 132
};
inline const char* toString(ChunkState v) {
    switch (v) {
        case ChunkState::Unique: return "Unique";
        case ChunkState::Active: return "Active";
        case ChunkState::Authoritative: return "Authoritative";
        case ChunkState::Retired: return "Retired";
        case ChunkState::Faded: return "Faded";
        case ChunkState::Trigger: return "Trigger";
        case ChunkState::Draining: return "Draining";
        case ChunkState::Unreliable: return "Unreliable";
        case ChunkState::Sensor: return "Sensor";
        case ChunkState::Occluded: return "Occluded";
        case ChunkState::Looping: return "Looping";
        case ChunkState::Open: return "Open";
        case ChunkState::Predicted: return "Predicted";
        case ChunkState::Resolved: return "Resolved";
        case ChunkState::Duplicate: return "Duplicate";
        case ChunkState::Dirty: return "Dirty";
        case ChunkState::Closed: return "Closed";
        case ChunkState::Sequenced: return "Sequenced";
        case ChunkState::Streaming: return "Streaming";
        case ChunkState::Ready: return "Ready";
        case ChunkState::Queued: return "Queued";
        case ChunkState::Late: return "Late";
        case ChunkState::Corrected: return "Corrected";
        case ChunkState::Acked: return "Acked";
        case ChunkState::Kinematic: return "Kinematic";
        case ChunkState::Ducked: return "Ducked";
        case ChunkState::Pending: return "Pending";
        case ChunkState::Interpolated: return "Interpolated";
        case ChunkState::Idle: return "Idle";
        case ChunkState::Dynamic: return "Dynamic";
        case ChunkState::Muted: return "Muted";
        case ChunkState::None: return "None";
        case ChunkState::Visible: return "Visible";
        case ChunkState::Culled: return "Culled";
    }
    return "?";
}

// IslandEntity: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct IslandEntity {
    uint8_t ammo{};
    uint16_t state{};
    uint8_t flags{};
    uint32_t score{};
    uint64_t anim{};
    uint64_t weapon{};
};
class FrameBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaIslandEntity(const IslandEntity* base, const IslandEntity* cur, size_t count, FrameBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 0; }
        if (cur[i].state != base[i].state) { mask |= 1u << 1; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 2; }
        if (cur[i].score != base[i].score) { mask |= 1u << 3; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 4; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].ammo), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].state), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].flags), 4);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].score), 32);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].anim), 32);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].weapon), 32);
    }
    w.flush();
    return changed;
}

// SocketHeaderEx: wire header with sequence/ack window of 32 packets.
struct SocketHeaderEx {
    uint16_t protocol = 0x0640;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(SocketHeaderEx& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const SocketHeaderEx& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// ContactEntityFast: snapshot delta against the last acknowledged baseline, 3 fields, per-entity change mask.
struct ContactEntityFast {
    int32_t lod{};
    uint64_t score{};
    uint32_t state{};
};
class TicketBitSinkOrdered {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaContactEntityFast(const ContactEntityFast* base, const ContactEntityFast* cur, size_t count, TicketBitSinkOrdered& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].lod != base[i].lod) { mask |= 1u << 0; }
        if (cur[i].score != base[i].score) { mask |= 1u << 1; }
        if (cur[i].state != base[i].state) { mask |= 1u << 2; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 3);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].lod), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].score), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].state), 16);
    }
    w.flush();
    return changed;
}

enum class ProbeState : uint16_t {
    None = 0,
    Late = 1,
    Lost = 2,
    Interpolated = 12,
    Awake = 16,
    Closed = 20,
    Ready = 13,
    Streaming = 28,
    Dirty = 32,
    Sequenced = 18,
    Trigger = 10,
    Kinematic = 22,
    Shared = 14,
    Pending = 15,
    Locked = 17,
    Reliable = 19,
    OneShot = 64,
    Ducked = 68,
    Idle = 36,
    Sleeping = 21,
    Queued = 80,
    Sensor = 23,
    Open = 44,
    Dynamic = 46,
    Resident = 24,
    Occluded = 25,
    Staged = 104,
    Authoritative = 108
};
inline const char* toString(ProbeState v) {
    switch (v) {
        case ProbeState::None: return "None";
        case ProbeState::Late: return "Late";
        case ProbeState::Lost: return "Lost";
        case ProbeState::Interpolated: return "Interpolated";
        case ProbeState::Awake: return "Awake";
        case ProbeState::Closed: return "Closed";
        case ProbeState::Ready: return "Ready";
        case ProbeState::Streaming: return "Streaming";
        case ProbeState::Dirty: return "Dirty";
        case ProbeState::Sequenced: return "Sequenced";
        case ProbeState::Trigger: return "Trigger";
        case ProbeState::Kinematic: return "Kinematic";
        case ProbeState::Shared: return "Shared";
        case ProbeState::Pending: return "Pending";
        case ProbeState::Locked: return "Locked";
        case ProbeState::Reliable: return "Reliable";
        case ProbeState::OneShot: return "OneShot";
        case ProbeState::Ducked: return "Ducked";
        case ProbeState::Idle: return "Idle";
        case ProbeState::Sleeping: return "Sleeping";
        case ProbeState::Queued: return "Queued";
        case ProbeState::Sensor: return "Sensor";
        case ProbeState::Open: return "Open";
        case ProbeState::Dynamic: return "Dynamic";
        case ProbeState::Resident: return "Resident";
        case ProbeState::Occluded: return "Occluded";
        case ProbeState::Staged: return "Staged";
        case ProbeState::Authoritative: return "Authoritative";
    }
    return "?";
}

// SlotHeaderDense: wire header with sequence/ack window of 16 packets.
struct SlotHeaderDense {
    uint16_t protocol = 0xBC57;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(SlotHeaderDense& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const SlotHeaderDense& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// TokenHeaderLocal: wire header with sequence/ack window of 16 packets.
struct TokenHeaderLocal {
    uint16_t protocol = 0xE775;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(TokenHeaderLocal& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const TokenHeaderLocal& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// AnchorHeaderEx: wire header with sequence/ack window of 16 packets.
struct AnchorHeaderEx {
    uint16_t protocol = 0x8306;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(AnchorHeaderEx& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const AnchorHeaderEx& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// TicketHeaderDense: wire header with sequence/ack window of 32 packets.
struct TicketHeaderDense {
    uint16_t protocol = 0x421A;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(TicketHeaderDense& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const TicketHeaderDense& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// TokenHeader: wire header with sequence/ack window of 16 packets.
struct TokenHeader {
    uint16_t protocol = 0xB5C9;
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
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const TokenHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

inline uint32_t hashContactMix(const void* data, size_t n, uint32_t seed = 0xF3629234u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3D51C3E5u; k = (k << 11) | (k >> 21); k *= 0xC12345E9u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x7210B818u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3D51C3E5u; t = (t << 11) | (t >> 21); t *= 0xC12345E9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CellHeaderLinear: wire header with sequence/ack window of 16 packets.
struct CellHeaderLinear {
    uint16_t protocol = 0xF81E;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(CellHeaderLinear& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const CellHeaderLinear& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

inline uint32_t hashSlotMix(const void* data, size_t n, uint32_t seed = 0xC970D2A0u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x35354A51u; k = (k << 17) | (k >> 15); k *= 0xF726B4CDu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x6C8BC072u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x35354A51u; t = (t << 17) | (t >> 15); t *= 0xF726B4CDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

class TicketWriter {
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
struct TicketMsgSparse {
    float pitch{};
    float yaw{};
    float posZ{};
    uint64_t state{};
    uint8_t score{};
    int32_t health{};
    uint64_t ammo{};
    float posY{};
    uint32_t weapon{};
};
inline void write(TicketWriter& w, const TicketMsgSparse& s) {
    w.writeVarint(0x7DF9);
    w.writeFloat(s.pitch, -1024.0f, 1024.0f, 14);
    w.writeFloat(s.yaw, -512.0f, 512.0f, 14);
    w.writeFloat(s.posZ, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.state), 32);
    w.writeBits(static_cast<uint64_t>(s.score), 8);
    w.writeBits(static_cast<uint64_t>(s.health), 8);
    w.writeBits(static_cast<uint64_t>(s.ammo), 32);
    w.writeFloat(s.posY, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.weapon), 16);
}
inline bool read(ChunkReader& r, TicketMsgSparse& s) {
    if (r.readVarint() != 0x7DF9u) return false;
    s.pitch = r.readFloat(-1024.0f, 1024.0f, 14);
    s.yaw = r.readFloat(-512.0f, 512.0f, 14);
    s.posZ = r.readFloat(-1024.0f, 1024.0f, 16);
    s.state = static_cast<uint64_t>(r.readBits(32));
    s.score = static_cast<uint8_t>(r.readBits(8));
    s.health = static_cast<int32_t>(r.readBits(8));
    s.ammo = static_cast<uint64_t>(r.readBits(32));
    s.posY = r.readFloat(-512.0f, 512.0f, 14);
    s.weapon = static_cast<uint32_t>(r.readBits(16));
    return !r.bad();
}

// PacketHeader: wire header with sequence/ack window of 16 packets.
struct PacketHeader {
    uint16_t protocol = 0x88CB;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(PacketHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const PacketHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// FenceHeader: wire header with sequence/ack window of 32 packets.
struct FenceHeader {
    uint16_t protocol = 0x78B7;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(FenceHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const FenceHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// GlyphActorEx: snapshot delta against the last acknowledged baseline, 3 fields, per-entity change mask.
struct GlyphActorEx {
    uint32_t entityId{};
    uint16_t ammo{};
    uint64_t flags{};
};
class ContactBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaGlyphActorEx(const GlyphActorEx* base, const GlyphActorEx* cur, size_t count, ContactBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 0; }
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 1; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 2; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 3);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].entityId), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].ammo), 4);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].flags), 32);
    }
    w.flush();
    return changed;
}

inline uint32_t hashEntryMix(const void* data, size_t n, uint32_t seed = 0xDBF9ECF6u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xEE0CC2D3u; k = (k << 15) | (k >> 17); k *= 0xF019246Fu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xB62F67F5u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xEE0CC2D3u; t = (t << 15) | (t >> 17); t *= 0xF019246Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashChannelMix(const void* data, size_t n, uint32_t seed = 0x5AD6FCF4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC4DD9D3Du; k = (k << 13) | (k >> 19); k *= 0x307D75B1u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xB474EBA2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC4DD9D3Du; t = (t << 13) | (t >> 19); t *= 0x307D75B1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashLayerMixLinear(const void* data, size_t n, uint32_t seed = 0x75A4D866u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF38F7D4Bu; k = (k << 13) | (k >> 19); k *= 0x321B90B1u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x6D2CF3DCu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF38F7D4Bu; t = (t << 13) | (t >> 19); t *= 0x321B90B1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashReplicaMixLocal(const void* data, size_t n, uint32_t seed = 0xAC014CE6u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF9BBDFE9u; k = (k << 12) | (k >> 20); k *= 0x02120235u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x707871B1u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF9BBDFE9u; t = (t << 12) | (t >> 20); t *= 0x02120235u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// NodeTable: reflected CRC table for polynomial 0xF28E0EE9.
static const uint32_t kNodeTable[256] = {
    0x00000000u, 0x4F773071u, 0x9EEE60E2u, 0xD1995093u, 0xD8C0DC17u, 0x97B7EC66u,
    0x462EBCF5u, 0x09598C84u, 0x549DA5FDu, 0x1BEA958Cu, 0xCA73C51Fu, 0x8504F56Eu,
    0x8C5D79EAu, 0xC32A499Bu, 0x12B31908u, 0x5DC42979u, 0xA93B4BFAu, 0xE64C7B8Bu,
    0x37D52B18u, 0x78A21B69u, 0x71FB97EDu, 0x3E8CA79Cu, 0xEF15F70Fu, 0xA062C77Eu,
    0xFDA6EE07u, 0xB2D1DE76u, 0x63488EE5u, 0x2C3FBE94u, 0x25663210u, 0x6A110261u,
    0xBB8852F2u, 0xF4FF6283u, 0xB76A8A27u, 0xF81DBA56u, 0x2984EAC5u, 0x66F3DAB4u,
    0x6FAA5630u, 0x20DD6641u, 0xF14436D2u, 0xBE3306A3u, 0xE3F72FDAu, 0xAC801FABu,
    0x7D194F38u, 0x326E7F49u, 0x3B37F3CDu, 0x7440C3BCu, 0xA5D9932Fu, 0xEAAEA35Eu,
    0x1E51C1DDu, 0x5126F1ACu, 0x80BFA13Fu, 0xCFC8914Eu, 0xC6911DCAu, 0x89E62DBBu,
    0x587F7D28u, 0x17084D59u, 0x4ACC6420u, 0x05BB5451u, 0xD42204C2u, 0x9B5534B3u,
    0x920CB837u, 0xDD7B8846u, 0x0CE2D8D5u, 0x4395E8A4u, 0x8BC9099Du, 0xC4BE39ECu,
    0x1527697Fu, 0x5A50590Eu, 0x5309D58Au, 0x1C7EE5FBu, 0xCDE7B568u, 0x82908519u,
    0xDF54AC60u, 0x90239C11u, 0x41BACC82u, 0x0ECDFCF3u, 0x07947077u, 0x48E34006u,
    0x997A1095u, 0xD60D20E4u, 0x22F24267u, 0x6D857216u, 0xBC1C2285u, 0xF36B12F4u,
    0xFA329E70u, 0xB545AE01u, 0x64DCFE92u, 0x2BABCEE3u, 0x766FE79Au, 0x3918D7EBu,
    0xE8818778u, 0xA7F6B709u, 0xAEAF3B8Du, 0xE1D80BFCu, 0x30415B6Fu, 0x7F366B1Eu,
    0x3CA383BAu, 0x73D4B3CBu, 0xA24DE358u, 0xED3AD329u, 0xE4635FADu, 0xAB146FDCu,
    0x7A8D3F4Fu, 0x35FA0F3Eu, 0x683E2647u, 0x27491636u, 0xF6D046A5u, 0xB9A776D4u,
    0xB0FEFA50u, 0xFF89CA21u, 0x2E109AB2u, 0x6167AAC3u, 0x9598C840u, 0xDAEFF831u,
    0x0B76A8A2u, 0x440198D3u, 0x4D581457u, 0x022F2426u, 0xD3B674B5u, 0x9CC144C4u,
    0xC1056DBDu, 0x8E725DCCu, 0x5FEB0D5Fu, 0x109C3D2Eu, 0x19C5B1AAu, 0x56B281DBu,
    0x872BD148u, 0xC85CE139u, 0xF28E0EE9u, 0xBDF93E98u, 0x6C606E0Bu, 0x23175E7Au,
    0x2A4ED2FEu, 0x6539E28Fu, 0xB4A0B21Cu, 0xFBD7826Du, 0xA613AB14u, 0xE9649B65u,
    0x38FDCBF6u, 0x778AFB87u, 0x7ED37703u, 0x31A44772u, 0xE03D17E1u, 0xAF4A2790u,
    0x5BB54513u, 0x14C27562u, 0xC55B25F1u, 0x8A2C1580u, 0x83759904u, 0xCC02A975u,
    0x1D9BF9E6u, 0x52ECC997u, 0x0F28E0EEu, 0x405FD09Fu, 0x91C6800Cu, 0xDEB1B07Du,
    0xD7E83CF9u, 0x989F0C88u, 0x49065C1Bu, 0x06716C6Au, 0x45E484CEu, 0x0A93B4BFu,
    0xDB0AE42Cu, 0x947DD45Du, 0x9D2458D9u, 0xD25368A8u, 0x03CA383Bu, 0x4CBD084Au,
    0x11792133u, 0x5E0E1142u, 0x8F9741D1u, 0xC0E071A0u, 0xC9B9FD24u, 0x86CECD55u,
    0x57579DC6u, 0x1820ADB7u, 0xECDFCF34u, 0xA3A8FF45u, 0x7231AFD6u, 0x3D469FA7u,
    0x341F1323u, 0x7B682352u, 0xAAF173C1u, 0xE58643B0u, 0xB8426AC9u, 0xF7355AB8u,
    0x26AC0A2Bu, 0x69DB3A5Au, 0x6082B6DEu, 0x2FF586AFu, 0xFE6CD63Cu, 0xB11BE64Du,
    0x79470774u, 0x36303705u, 0xE7A96796u, 0xA8DE57E7u, 0xA187DB63u, 0xEEF0EB12u,
    0x3F69BB81u, 0x701E8BF0u, 0x2DDAA289u, 0x62AD92F8u, 0xB334C26Bu, 0xFC43F21Au,
    0xF51A7E9Eu, 0xBA6D4EEFu, 0x6BF41E7Cu, 0x24832E0Du, 0xD07C4C8Eu, 0x9F0B7CFFu,
    0x4E922C6Cu, 0x01E51C1Du, 0x08BC9099u, 0x47CBA0E8u, 0x9652F07Bu, 0xD925C00Au,
    0x84E1E973u, 0xCB96D902u, 0x1A0F8991u, 0x5578B9E0u, 0x5C213564u, 0x13560515u,
    0xC2CF5586u, 0x8DB865F7u, 0xCE2D8D53u, 0x815ABD22u, 0x50C3EDB1u, 0x1FB4DDC0u,
    0x16ED5144u, 0x599A6135u, 0x880331A6u, 0xC77401D7u, 0x9AB028AEu, 0xD5C718DFu,
    0x045E484Cu, 0x4B29783Du, 0x4270F4B9u, 0x0D07C4C8u, 0xDC9E945Bu, 0x93E9A42Au,
    0x6716C6A9u, 0x2861F6D8u, 0xF9F8A64Bu, 0xB68F963Au, 0xBFD61ABEu, 0xF0A12ACFu,
    0x21387A5Cu, 0x6E4F4A2Du, 0x338B6354u, 0x7CFC5325u, 0xAD6503B6u, 0xE21233C7u,
    0xEB4BBF43u, 0xA43C8F32u, 0x75A5DFA1u, 0x3AD2EFD0u,
};
inline uint32_t crcNodeTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kNodeTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// BoneHeader: wire header with sequence/ack window of 16 packets.
struct BoneHeader {
    uint16_t protocol = 0xE6AC;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(BoneHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const BoneHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// SlotEntity: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct SlotEntity {
    int32_t flags{};
    uint8_t team{};
    uint32_t state{};
    int32_t ammo{};
    uint8_t seq{};
};
class EntryBitSinkPacked {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaSlotEntity(const SlotEntity* base, const SlotEntity* cur, size_t count, EntryBitSinkPacked& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].flags != base[i].flags) { mask |= 1u << 0; }
        if (cur[i].team != base[i].team) { mask |= 1u << 1; }
        if (cur[i].state != base[i].state) { mask |= 1u << 2; }
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 3; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].flags), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].team), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].state), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].ammo), 32);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].seq), 8);
    }
    w.flush();
    return changed;
}

} // namespace ath::net
