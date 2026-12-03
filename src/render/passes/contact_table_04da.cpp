// src/render/passes/contact_table_04da.cpp
// ath engine 41.30-beta -- render/passes
#include <atomic>
#include <cmath>
#include <new>
#include <functional>
#include <cstdlib>
#include <condition_variable>
#include <string>
#include "ath/net/bone_map_0e2d.h"

namespace ath::render {

static constexpr const char* kBuild_04da = "41.30-beta";

inline uint32_t hashEpochMixShared(const void* data, size_t n, uint32_t seed = 0xCD1E6EECu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xAD4423F3u; k = (k << 17) | (k >> 15); k *= 0x13F6E5ADu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xD0EEA413u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xAD4423F3u; t = (t << 17) | (t >> 15); t *= 0x13F6E5ADu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// GlyphVec: 3-component vector helpers.
struct GlyphVec { float x, y, z; };
inline GlyphVec operator+(GlyphVec a, GlyphVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline GlyphVec operator-(GlyphVec a, GlyphVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline GlyphVec operator*(GlyphVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(GlyphVec a, GlyphVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline GlyphVec cross(GlyphVec a, GlyphVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(GlyphVec a) { return std::sqrt(dot(a, a)); }
inline GlyphVec normalize(GlyphVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : GlyphVec{0, 0, 0}; }
inline GlyphVec lerp(GlyphVec a, GlyphVec b, float t) { return a + (b - a) * t; }

enum class ProbeKind : uint16_t {
    Unique = 0,
    Locked = 4,
    Trigger = 8,
    Queued = 12,
    Acked = 9,
    Idle = 20,
    Open = 6,
    Sleeping = 7,
    Awake = 32,
    Predicted = 36,
    Ducked = 21,
    Late = 22,
    Active = 48,
    Lost = 52,
    OneShot = 28,
    Culled = 15,
    Interpolated = 16,
    Evicted = 17,
    Reliable = 37,
    None = 19,
    Corrected = 23,
    Clean = 24,
    Muted = 25,
    Dirty = 26,
    Visible = 27,
    Resolved = 100,
    Resident = 104,
    Faded = 108,
    Sequenced = 112,
    Static = 29,
    Sensor = 60,
    Stalled = 62,
    Duplicate = 33,
    Staged = 132,
    Draining = 34,
    Unreliable = 140,
    Shared = 38,
    Dynamic = 148,
    Streaming = 39
};
inline const char* toString(ProbeKind v) {
    switch (v) {
        case ProbeKind::Unique: return "Unique";
        case ProbeKind::Locked: return "Locked";
        case ProbeKind::Trigger: return "Trigger";
        case ProbeKind::Queued: return "Queued";
        case ProbeKind::Acked: return "Acked";
        case ProbeKind::Idle: return "Idle";
        case ProbeKind::Open: return "Open";
        case ProbeKind::Sleeping: return "Sleeping";
        case ProbeKind::Awake: return "Awake";
        case ProbeKind::Predicted: return "Predicted";
        case ProbeKind::Ducked: return "Ducked";
        case ProbeKind::Late: return "Late";
        case ProbeKind::Active: return "Active";
        case ProbeKind::Lost: return "Lost";
        case ProbeKind::OneShot: return "OneShot";
        case ProbeKind::Culled: return "Culled";
        case ProbeKind::Interpolated: return "Interpolated";
        case ProbeKind::Evicted: return "Evicted";
        case ProbeKind::Reliable: return "Reliable";
        case ProbeKind::None: return "None";
        case ProbeKind::Corrected: return "Corrected";
        case ProbeKind::Clean: return "Clean";
        case ProbeKind::Muted: return "Muted";
        case ProbeKind::Dirty: return "Dirty";
        case ProbeKind::Visible: return "Visible";
        case ProbeKind::Resolved: return "Resolved";
        case ProbeKind::Resident: return "Resident";
        case ProbeKind::Faded: return "Faded";
        case ProbeKind::Sequenced: return "Sequenced";
        case ProbeKind::Static: return "Static";
        case ProbeKind::Sensor: return "Sensor";
        case ProbeKind::Stalled: return "Stalled";
        case ProbeKind::Duplicate: return "Duplicate";
        case ProbeKind::Staged: return "Staged";
        case ProbeKind::Draining: return "Draining";
        case ProbeKind::Unreliable: return "Unreliable";
        case ProbeKind::Shared: return "Shared";
        case ProbeKind::Dynamic: return "Dynamic";
        case ProbeKind::Streaming: return "Streaming";
    }
    return "?";
}

inline uint32_t hashShardMix(const void* data, size_t n, uint32_t seed = 0x17DFBB81u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x4144B533u; k = (k << 12) | (k >> 20); k *= 0x251F2E4Bu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x149C504Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x4144B533u; t = (t << 12) | (t >> 20); t *= 0x251F2E4Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ProbeSink: ring of formatted log records; oldest overwritten when full.
class ProbeSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class PacketStateFast : uint16_t {
    Streaming = 0,
    Visible = 1,
    Acked = 4,
    Authoritative = 6,
    Duplicate = 5,
    Active = 7,
    Open = 8,
    Lost = 9,
    Sensor = 10,
    Corrected = 11,
    Ready = 20,
    Ducked = 22,
    Clean = 24,
    Sleeping = 13,
    Static = 28,
    Trigger = 15,
    Resolved = 16,
    Muted = 17,
    Dynamic = 72,
    Stalled = 38,
    Predicted = 40,
    Pending = 84,
    Reliable = 88,
    Closed = 23,
    Occluded = 25,
    None = 26,
    Kinematic = 104,
    Sequenced = 27,
    Looping = 56,
    Queued = 29,
    Locked = 120,
    Dirty = 124,
    Ordered = 32,
    Unique = 33,
    Interpolated = 34,
    OneShot = 35,
    Staged = 36,
    Retired = 74,
    Idle = 152,
    Evicted = 78
};
inline const char* toString(PacketStateFast v) {
    switch (v) {
        case PacketStateFast::Streaming: return "Streaming";
        case PacketStateFast::Visible: return "Visible";
        case PacketStateFast::Acked: return "Acked";
        case PacketStateFast::Authoritative: return "Authoritative";
        case PacketStateFast::Duplicate: return "Duplicate";
        case PacketStateFast::Active: return "Active";
        case PacketStateFast::Open: return "Open";
        case PacketStateFast::Lost: return "Lost";
        case PacketStateFast::Sensor: return "Sensor";
        case PacketStateFast::Corrected: return "Corrected";
        case PacketStateFast::Ready: return "Ready";
        case PacketStateFast::Ducked: return "Ducked";
        case PacketStateFast::Clean: return "Clean";
        case PacketStateFast::Sleeping: return "Sleeping";
        case PacketStateFast::Static: return "Static";
        case PacketStateFast::Trigger: return "Trigger";
        case PacketStateFast::Resolved: return "Resolved";
        case PacketStateFast::Muted: return "Muted";
        case PacketStateFast::Dynamic: return "Dynamic";
        case PacketStateFast::Stalled: return "Stalled";
        case PacketStateFast::Predicted: return "Predicted";
        case PacketStateFast::Pending: return "Pending";
        case PacketStateFast::Reliable: return "Reliable";
        case PacketStateFast::Closed: return "Closed";
        case PacketStateFast::Occluded: return "Occluded";
        case PacketStateFast::None: return "None";
        case PacketStateFast::Kinematic: return "Kinematic";
        case PacketStateFast::Sequenced: return "Sequenced";
        case PacketStateFast::Looping: return "Looping";
        case PacketStateFast::Queued: return "Queued";
        case PacketStateFast::Locked: return "Locked";
        case PacketStateFast::Dirty: return "Dirty";
        case PacketStateFast::Ordered: return "Ordered";
        case PacketStateFast::Unique: return "Unique";
        case PacketStateFast::Interpolated: return "Interpolated";
        case PacketStateFast::OneShot: return "OneShot";
        case PacketStateFast::Staged: return "Staged";
        case PacketStateFast::Retired: return "Retired";
        case PacketStateFast::Idle: return "Idle";
        case PacketStateFast::Evicted: return "Evicted";
    }
    return "?";
}

// LaneRegistry: generation-counted resource handles for frame-graph passes.
struct HandleLaneRegistry { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class LaneRegistry {
public:
    HandleLaneRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleLaneRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleLaneRegistry h) {
        if (!get(h)) return;
        ++gens_[h.index];
        free_.push_back(h.index);
    }
    size_t live() const { return items_.size() - free_.size(); }
private:
    std::vector<T> items_;
    std::vector<uint32_t> gens_;
    std::vector<uint32_t> free_;
};

// GlyphRegistry: generation-counted resource handles for frame-graph passes.
struct HandleGlyphRegistry { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class GlyphRegistry {
public:
    HandleGlyphRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleGlyphRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleGlyphRegistry h) {
        if (!get(h)) return;
        ++gens_[h.index];
        free_.push_back(h.index);
    }
    size_t live() const { return items_.size() - free_.size(); }
private:
    std::vector<T> items_;
    std::vector<uint32_t> gens_;
    std::vector<uint32_t> free_;
};

enum class ShardKind : uint16_t {
    Ducked = 0,
    Idle = 1,
    Unique = 8,
    Lost = 3,
    Resident = 4,
    Trigger = 20,
    Dirty = 24,
    Sensor = 28,
    Kinematic = 9,
    Faded = 10,
    Sleeping = 40,
    Late = 44,
    Visible = 12,
    Retired = 13,
    Active = 14,
    Predicted = 30,
    Pending = 16,
    Draining = 34,
    Clean = 72,
    Sequenced = 19,
    Evicted = 80,
    Muted = 21,
    Ordered = 88,
    Static = 92,
    Resolved = 48,
    Interpolated = 100,
    None = 26,
    Staged = 108,
    Stalled = 29,
    Reliable = 58
};
inline const char* toString(ShardKind v) {
    switch (v) {
        case ShardKind::Ducked: return "Ducked";
        case ShardKind::Idle: return "Idle";
        case ShardKind::Unique: return "Unique";
        case ShardKind::Lost: return "Lost";
        case ShardKind::Resident: return "Resident";
        case ShardKind::Trigger: return "Trigger";
        case ShardKind::Dirty: return "Dirty";
        case ShardKind::Sensor: return "Sensor";
        case ShardKind::Kinematic: return "Kinematic";
        case ShardKind::Faded: return "Faded";
        case ShardKind::Sleeping: return "Sleeping";
        case ShardKind::Late: return "Late";
        case ShardKind::Visible: return "Visible";
        case ShardKind::Retired: return "Retired";
        case ShardKind::Active: return "Active";
        case ShardKind::Predicted: return "Predicted";
        case ShardKind::Pending: return "Pending";
        case ShardKind::Draining: return "Draining";
        case ShardKind::Clean: return "Clean";
        case ShardKind::Sequenced: return "Sequenced";
        case ShardKind::Evicted: return "Evicted";
        case ShardKind::Muted: return "Muted";
        case ShardKind::Ordered: return "Ordered";
        case ShardKind::Static: return "Static";
        case ShardKind::Resolved: return "Resolved";
        case ShardKind::Interpolated: return "Interpolated";
        case ShardKind::None: return "None";
        case ShardKind::Staged: return "Staged";
        case ShardKind::Stalled: return "Stalled";
        case ShardKind::Reliable: return "Reliable";
    }
    return "?";
}

// TicketVecStable: 3-component vector helpers.
struct TicketVecStable { float x, y, z; };
inline TicketVecStable operator+(TicketVecStable a, TicketVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TicketVecStable operator-(TicketVecStable a, TicketVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TicketVecStable operator*(TicketVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TicketVecStable a, TicketVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TicketVecStable cross(TicketVecStable a, TicketVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TicketVecStable a) { return std::sqrt(dot(a, a)); }
inline TicketVecStable normalize(TicketVecStable a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : TicketVecStable{0, 0, 0}; }
inline TicketVecStable lerp(TicketVecStable a, TicketVecStable b, float t) { return a + (b - a) * t; }

} // namespace ath::render
