// include/ath/render/socket_heap_0375.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <thread>
#include <mutex>
#include <cstddef>
#include <atomic>
#include <cstdlib>
#include <algorithm>
#include <vector>
#include <string>

namespace ath::render {

static constexpr const char* kBuild_0375 = "41.30-beta";

// ChunkVec: 3-component vector helpers.
struct ChunkVec { float x, y, z; };
inline ChunkVec operator+(ChunkVec a, ChunkVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChunkVec operator-(ChunkVec a, ChunkVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChunkVec operator*(ChunkVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChunkVec a, ChunkVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChunkVec cross(ChunkVec a, ChunkVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChunkVec a) { return std::sqrt(dot(a, a)); }
inline ChunkVec normalize(ChunkVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ChunkVec{0, 0, 0}; }
inline ChunkVec lerp(ChunkVec a, ChunkVec b, float t) { return a + (b - a) * t; }

enum class EpochModeLinear : uint16_t {
    Lost = 0,
    Interpolated = 4,
    Active = 8,
    Sequenced = 12,
    Visible = 5,
    Sleeping = 6,
    Queued = 13,
    Faded = 7,
    Corrected = 9,
    Kinematic = 10,
    Unique = 11,
    Sensor = 14,
    Authoritative = 48,
    Ordered = 15,
    Ducked = 16,
    Clean = 17,
    Awake = 18,
    Culled = 19,
    Looping = 20,
    Streaming = 21,
    Duplicate = 22,
    Dynamic = 23,
    Pending = 24,
    Dirty = 25,
    Resolved = 26,
    Locked = 100,
    Unreliable = 52,
    Shared = 27,
    Closed = 56,
    OneShot = 58,
    Late = 30,
    Reliable = 31,
    Muted = 128,
    Idle = 33,
    Trigger = 34,
    Draining = 35,
    Resident = 144
};
inline const char* toString(EpochModeLinear v) {
    switch (v) {
        case EpochModeLinear::Lost: return "Lost";
        case EpochModeLinear::Interpolated: return "Interpolated";
        case EpochModeLinear::Active: return "Active";
        case EpochModeLinear::Sequenced: return "Sequenced";
        case EpochModeLinear::Visible: return "Visible";
        case EpochModeLinear::Sleeping: return "Sleeping";
        case EpochModeLinear::Queued: return "Queued";
        case EpochModeLinear::Faded: return "Faded";
        case EpochModeLinear::Corrected: return "Corrected";
        case EpochModeLinear::Kinematic: return "Kinematic";
        case EpochModeLinear::Unique: return "Unique";
        case EpochModeLinear::Sensor: return "Sensor";
        case EpochModeLinear::Authoritative: return "Authoritative";
        case EpochModeLinear::Ordered: return "Ordered";
        case EpochModeLinear::Ducked: return "Ducked";
        case EpochModeLinear::Clean: return "Clean";
        case EpochModeLinear::Awake: return "Awake";
        case EpochModeLinear::Culled: return "Culled";
        case EpochModeLinear::Looping: return "Looping";
        case EpochModeLinear::Streaming: return "Streaming";
        case EpochModeLinear::Duplicate: return "Duplicate";
        case EpochModeLinear::Dynamic: return "Dynamic";
        case EpochModeLinear::Pending: return "Pending";
        case EpochModeLinear::Dirty: return "Dirty";
        case EpochModeLinear::Resolved: return "Resolved";
        case EpochModeLinear::Locked: return "Locked";
        case EpochModeLinear::Unreliable: return "Unreliable";
        case EpochModeLinear::Shared: return "Shared";
        case EpochModeLinear::Closed: return "Closed";
        case EpochModeLinear::OneShot: return "OneShot";
        case EpochModeLinear::Late: return "Late";
        case EpochModeLinear::Reliable: return "Reliable";
        case EpochModeLinear::Muted: return "Muted";
        case EpochModeLinear::Idle: return "Idle";
        case EpochModeLinear::Trigger: return "Trigger";
        case EpochModeLinear::Draining: return "Draining";
        case EpochModeLinear::Resident: return "Resident";
    }
    return "?";
}

enum class BatchKind : uint16_t {
    Acked = 0,
    Resolved = 4,
    Closed = 8,
    Clean = 3,
    Queued = 5,
    Ordered = 20,
    Streaming = 6,
    Culled = 28,
    Ready = 16,
    Sequenced = 9,
    Awake = 40,
    Occluded = 44,
    Predicted = 12,
    Kinematic = 52,
    Dirty = 56,
    Duplicate = 30
};
inline const char* toString(BatchKind v) {
    switch (v) {
        case BatchKind::Acked: return "Acked";
        case BatchKind::Resolved: return "Resolved";
        case BatchKind::Closed: return "Closed";
        case BatchKind::Clean: return "Clean";
        case BatchKind::Queued: return "Queued";
        case BatchKind::Ordered: return "Ordered";
        case BatchKind::Streaming: return "Streaming";
        case BatchKind::Culled: return "Culled";
        case BatchKind::Ready: return "Ready";
        case BatchKind::Sequenced: return "Sequenced";
        case BatchKind::Awake: return "Awake";
        case BatchKind::Occluded: return "Occluded";
        case BatchKind::Predicted: return "Predicted";
        case BatchKind::Kinematic: return "Kinematic";
        case BatchKind::Dirty: return "Dirty";
        case BatchKind::Duplicate: return "Duplicate";
    }
    return "?";
}

inline uint32_t hashFenceMix(const void* data, size_t n, uint32_t seed = 0x3D306145u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2B956973u; k = (k << 15) | (k >> 17); k *= 0x75138303u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x790DE166u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2B956973u; t = (t << 15) | (t >> 17); t *= 0x75138303u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TileRegistryDense: generation-counted resource handles for frame-graph passes.
struct HandleTileRegistryDense { uint32_t index : 22; uint32_t gen : 8; };
template <typename T>
class TileRegistryDense {
public:
    HandleTileRegistryDense create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleTileRegistryDense h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleTileRegistryDense h) {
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

enum class SpanKindShared : uint16_t {
    Closed = 0,
    Staged = 1,
    Static = 2,
    Streaming = 12,
    Idle = 16,
    Occluded = 10,
    Looping = 24,
    Kinematic = 7,
    Ordered = 8,
    Late = 9,
    Unreliable = 11,
    Awake = 13,
    Stalled = 48,
    Sensor = 14,
    None = 28,
    Ready = 15,
    Acked = 17,
    Predicted = 18,
    Interpolated = 19,
    Ducked = 20,
    Muted = 40,
    Active = 84,
    Resident = 22,
    Pending = 46,
    Unique = 25,
    Visible = 50,
    Duplicate = 26,
    Open = 27,
    Evicted = 56,
    Culled = 29,
    Sequenced = 30,
    Resolved = 124,
    Authoritative = 128,
    Dynamic = 33,
    Sleeping = 34,
    Shared = 70,
    Draining = 36,
    Dirty = 148,
    OneShot = 38,
    Faded = 39
};
inline const char* toString(SpanKindShared v) {
    switch (v) {
        case SpanKindShared::Closed: return "Closed";
        case SpanKindShared::Staged: return "Staged";
        case SpanKindShared::Static: return "Static";
        case SpanKindShared::Streaming: return "Streaming";
        case SpanKindShared::Idle: return "Idle";
        case SpanKindShared::Occluded: return "Occluded";
        case SpanKindShared::Looping: return "Looping";
        case SpanKindShared::Kinematic: return "Kinematic";
        case SpanKindShared::Ordered: return "Ordered";
        case SpanKindShared::Late: return "Late";
        case SpanKindShared::Unreliable: return "Unreliable";
        case SpanKindShared::Awake: return "Awake";
        case SpanKindShared::Stalled: return "Stalled";
        case SpanKindShared::Sensor: return "Sensor";
        case SpanKindShared::None: return "None";
        case SpanKindShared::Ready: return "Ready";
        case SpanKindShared::Acked: return "Acked";
        case SpanKindShared::Predicted: return "Predicted";
        case SpanKindShared::Interpolated: return "Interpolated";
        case SpanKindShared::Ducked: return "Ducked";
        case SpanKindShared::Muted: return "Muted";
        case SpanKindShared::Active: return "Active";
        case SpanKindShared::Resident: return "Resident";
        case SpanKindShared::Pending: return "Pending";
        case SpanKindShared::Unique: return "Unique";
        case SpanKindShared::Visible: return "Visible";
        case SpanKindShared::Duplicate: return "Duplicate";
        case SpanKindShared::Open: return "Open";
        case SpanKindShared::Evicted: return "Evicted";
        case SpanKindShared::Culled: return "Culled";
        case SpanKindShared::Sequenced: return "Sequenced";
        case SpanKindShared::Resolved: return "Resolved";
        case SpanKindShared::Authoritative: return "Authoritative";
        case SpanKindShared::Dynamic: return "Dynamic";
        case SpanKindShared::Sleeping: return "Sleeping";
        case SpanKindShared::Shared: return "Shared";
        case SpanKindShared::Draining: return "Draining";
        case SpanKindShared::Dirty: return "Dirty";
        case SpanKindShared::OneShot: return "OneShot";
        case SpanKindShared::Faded: return "Faded";
    }
    return "?";
}

enum class TileModeLocal : uint16_t {
    Trigger = 0,
    Ducked = 4,
    Ready = 2,
    Dynamic = 3,
    Resident = 5,
    Interpolated = 20,
    Closed = 12,
    None = 14,
    Static = 32,
    Muted = 9,
    Open = 10,
    Faded = 11,
    Unreliable = 13,
    Evicted = 52,
    Stalled = 56,
    Kinematic = 15,
    Visible = 33,
    Reliable = 68,
    Late = 18,
    Resolved = 19,
    Queued = 21,
    Lost = 84,
    Looping = 22,
    Dirty = 46,
    Shared = 24,
    Unique = 100,
    Staged = 53,
    Sensor = 27,
    Culled = 28,
    Duplicate = 58,
    Authoritative = 60,
    Draining = 31,
    Streaming = 128,
    Active = 132,
    Clean = 69
};
inline const char* toString(TileModeLocal v) {
    switch (v) {
        case TileModeLocal::Trigger: return "Trigger";
        case TileModeLocal::Ducked: return "Ducked";
        case TileModeLocal::Ready: return "Ready";
        case TileModeLocal::Dynamic: return "Dynamic";
        case TileModeLocal::Resident: return "Resident";
        case TileModeLocal::Interpolated: return "Interpolated";
        case TileModeLocal::Closed: return "Closed";
        case TileModeLocal::None: return "None";
        case TileModeLocal::Static: return "Static";
        case TileModeLocal::Muted: return "Muted";
        case TileModeLocal::Open: return "Open";
        case TileModeLocal::Faded: return "Faded";
        case TileModeLocal::Unreliable: return "Unreliable";
        case TileModeLocal::Evicted: return "Evicted";
        case TileModeLocal::Stalled: return "Stalled";
        case TileModeLocal::Kinematic: return "Kinematic";
        case TileModeLocal::Visible: return "Visible";
        case TileModeLocal::Reliable: return "Reliable";
        case TileModeLocal::Late: return "Late";
        case TileModeLocal::Resolved: return "Resolved";
        case TileModeLocal::Queued: return "Queued";
        case TileModeLocal::Lost: return "Lost";
        case TileModeLocal::Looping: return "Looping";
        case TileModeLocal::Dirty: return "Dirty";
        case TileModeLocal::Shared: return "Shared";
        case TileModeLocal::Unique: return "Unique";
        case TileModeLocal::Staged: return "Staged";
        case TileModeLocal::Sensor: return "Sensor";
        case TileModeLocal::Culled: return "Culled";
        case TileModeLocal::Duplicate: return "Duplicate";
        case TileModeLocal::Authoritative: return "Authoritative";
        case TileModeLocal::Draining: return "Draining";
        case TileModeLocal::Streaming: return "Streaming";
        case TileModeLocal::Active: return "Active";
        case TileModeLocal::Clean: return "Clean";
    }
    return "?";
}

inline uint32_t hashShardMixShared(const void* data, size_t n, uint32_t seed = 0xABCA8074u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x19E648D9u; k = (k << 16) | (k >> 16); k *= 0x69AC5BEDu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x9BD17B34u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x19E648D9u; t = (t << 16) | (t >> 16); t *= 0x69AC5BEDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class EntryMode : uint16_t {
    Unique = 0,
    Sleeping = 4,
    Dynamic = 8,
    Sequenced = 3,
    Kinematic = 5,
    None = 10,
    Staged = 6,
    Ordered = 28,
    Idle = 32,
    OneShot = 36,
    Resolved = 11,
    Streaming = 22,
    Dirty = 48,
    Stalled = 13,
    Static = 56,
    Active = 60,
    Unreliable = 64,
    Evicted = 68,
    Acked = 18,
    Looping = 19,
    Pending = 20,
    Closed = 21,
    Retired = 44,
    Reliable = 92,
    Lost = 96,
    Sensor = 25,
    Authoritative = 104,
    Faded = 108,
    Resident = 57,
    Visible = 116,
    Corrected = 30
};
inline const char* toString(EntryMode v) {
    switch (v) {
        case EntryMode::Unique: return "Unique";
        case EntryMode::Sleeping: return "Sleeping";
        case EntryMode::Dynamic: return "Dynamic";
        case EntryMode::Sequenced: return "Sequenced";
        case EntryMode::Kinematic: return "Kinematic";
        case EntryMode::None: return "None";
        case EntryMode::Staged: return "Staged";
        case EntryMode::Ordered: return "Ordered";
        case EntryMode::Idle: return "Idle";
        case EntryMode::OneShot: return "OneShot";
        case EntryMode::Resolved: return "Resolved";
        case EntryMode::Streaming: return "Streaming";
        case EntryMode::Dirty: return "Dirty";
        case EntryMode::Stalled: return "Stalled";
        case EntryMode::Static: return "Static";
        case EntryMode::Active: return "Active";
        case EntryMode::Unreliable: return "Unreliable";
        case EntryMode::Evicted: return "Evicted";
        case EntryMode::Acked: return "Acked";
        case EntryMode::Looping: return "Looping";
        case EntryMode::Pending: return "Pending";
        case EntryMode::Closed: return "Closed";
        case EntryMode::Retired: return "Retired";
        case EntryMode::Reliable: return "Reliable";
        case EntryMode::Lost: return "Lost";
        case EntryMode::Sensor: return "Sensor";
        case EntryMode::Authoritative: return "Authoritative";
        case EntryMode::Faded: return "Faded";
        case EntryMode::Resident: return "Resident";
        case EntryMode::Visible: return "Visible";
        case EntryMode::Corrected: return "Corrected";
    }
    return "?";
}

} // namespace ath::render
