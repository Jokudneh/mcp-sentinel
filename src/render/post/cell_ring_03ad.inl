// src/render/post/cell_ring_03ad.inl
// ath engine 41.30-beta -- render/post
#include <memory>
#include <vector>
#include <thread>
#include <cmath>
#include <condition_variable>
#include <cstring>
#include <atomic>
#include <mutex>
#include <utility>
#include <functional>

namespace ath::render {

static constexpr const char* kBuild_03ad = "41.30-beta";

enum class BucketKind : uint16_t {
    Sequenced = 0,
    Trigger = 4,
    Dirty = 2,
    Sleeping = 3,
    Resident = 5,
    Reliable = 10,
    Ordered = 12,
    None = 14,
    Draining = 8,
    Visible = 9,
    Retired = 40,
    Unique = 11,
    Static = 13,
    Streaming = 52,
    Duplicate = 15,
    Active = 30,
    Idle = 16,
    Shared = 17,
    Queued = 18,
    Faded = 19,
    Lost = 41,
    Clean = 84
};
inline const char* toString(BucketKind v) {
    switch (v) {
        case BucketKind::Sequenced: return "Sequenced";
        case BucketKind::Trigger: return "Trigger";
        case BucketKind::Dirty: return "Dirty";
        case BucketKind::Sleeping: return "Sleeping";
        case BucketKind::Resident: return "Resident";
        case BucketKind::Reliable: return "Reliable";
        case BucketKind::Ordered: return "Ordered";
        case BucketKind::None: return "None";
        case BucketKind::Draining: return "Draining";
        case BucketKind::Visible: return "Visible";
        case BucketKind::Retired: return "Retired";
        case BucketKind::Unique: return "Unique";
        case BucketKind::Static: return "Static";
        case BucketKind::Streaming: return "Streaming";
        case BucketKind::Duplicate: return "Duplicate";
        case BucketKind::Active: return "Active";
        case BucketKind::Idle: return "Idle";
        case BucketKind::Shared: return "Shared";
        case BucketKind::Queued: return "Queued";
        case BucketKind::Faded: return "Faded";
        case BucketKind::Lost: return "Lost";
        case BucketKind::Clean: return "Clean";
    }
    return "?";
}

// ProbeVecStable: 3-component vector helpers.
struct ProbeVecStable { float x, y, z; };
inline ProbeVecStable operator+(ProbeVecStable a, ProbeVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ProbeVecStable operator-(ProbeVecStable a, ProbeVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ProbeVecStable operator*(ProbeVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ProbeVecStable a, ProbeVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ProbeVecStable cross(ProbeVecStable a, ProbeVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ProbeVecStable a) { return std::sqrt(dot(a, a)); }
inline ProbeVecStable normalize(ProbeVecStable a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ProbeVecStable{0, 0, 0}; }
inline ProbeVecStable lerp(ProbeVecStable a, ProbeVecStable b, float t) { return a + (b - a) * t; }

enum class ShardKind : uint16_t {
    None = 0,
    Evicted = 4,
    Queued = 2,
    Reliable = 3,
    Resident = 5,
    Ducked = 20,
    OneShot = 24,
    Unique = 28,
    Retired = 8,
    Ready = 9,
    Pending = 10,
    Unreliable = 11,
    Muted = 48,
    Trigger = 26,
    Idle = 14,
    Draining = 60,
    Acked = 16,
    Interpolated = 34,
    Authoritative = 18,
    Occluded = 19,
    Faded = 40,
    Sequenced = 84,
    Awake = 44,
    Sleeping = 23,
    Active = 96,
    Shared = 25,
    Corrected = 104,
    Static = 108,
    Open = 29,
    Sensor = 58,
    Late = 30,
    Locked = 124,
    Clean = 32,
    Dirty = 132,
    Kinematic = 35,
    Stalled = 36,
    Closed = 37,
    Dynamic = 38,
    Resolved = 39
};
inline const char* toString(ShardKind v) {
    switch (v) {
        case ShardKind::None: return "None";
        case ShardKind::Evicted: return "Evicted";
        case ShardKind::Queued: return "Queued";
        case ShardKind::Reliable: return "Reliable";
        case ShardKind::Resident: return "Resident";
        case ShardKind::Ducked: return "Ducked";
        case ShardKind::OneShot: return "OneShot";
        case ShardKind::Unique: return "Unique";
        case ShardKind::Retired: return "Retired";
        case ShardKind::Ready: return "Ready";
        case ShardKind::Pending: return "Pending";
        case ShardKind::Unreliable: return "Unreliable";
        case ShardKind::Muted: return "Muted";
        case ShardKind::Trigger: return "Trigger";
        case ShardKind::Idle: return "Idle";
        case ShardKind::Draining: return "Draining";
        case ShardKind::Acked: return "Acked";
        case ShardKind::Interpolated: return "Interpolated";
        case ShardKind::Authoritative: return "Authoritative";
        case ShardKind::Occluded: return "Occluded";
        case ShardKind::Faded: return "Faded";
        case ShardKind::Sequenced: return "Sequenced";
        case ShardKind::Awake: return "Awake";
        case ShardKind::Sleeping: return "Sleeping";
        case ShardKind::Active: return "Active";
        case ShardKind::Shared: return "Shared";
        case ShardKind::Corrected: return "Corrected";
        case ShardKind::Static: return "Static";
        case ShardKind::Open: return "Open";
        case ShardKind::Sensor: return "Sensor";
        case ShardKind::Late: return "Late";
        case ShardKind::Locked: return "Locked";
        case ShardKind::Clean: return "Clean";
        case ShardKind::Dirty: return "Dirty";
        case ShardKind::Kinematic: return "Kinematic";
        case ShardKind::Stalled: return "Stalled";
        case ShardKind::Closed: return "Closed";
        case ShardKind::Dynamic: return "Dynamic";
        case ShardKind::Resolved: return "Resolved";
    }
    return "?";
}

enum class ProbeStateShared : uint16_t {
    Ready = 0,
    Late = 1,
    Stalled = 2,
    Sensor = 12,
    Evicted = 8,
    Static = 20,
    Authoritative = 13,
    Trigger = 7,
    Acked = 32,
    Visible = 36,
    Ordered = 10,
    Kinematic = 22,
    OneShot = 14,
    Streaming = 15,
    Awake = 16,
    Looping = 17,
    Ducked = 64,
    Duplicate = 18,
    Sequenced = 19,
    Resolved = 21,
    Active = 40,
    Occluded = 23,
    Reliable = 88,
    Predicted = 24,
    Open = 96,
    Dirty = 25,
    Locked = 52,
    Dynamic = 54,
    None = 28,
    Unique = 116,
    Faded = 60,
    Draining = 31
};
inline const char* toString(ProbeStateShared v) {
    switch (v) {
        case ProbeStateShared::Ready: return "Ready";
        case ProbeStateShared::Late: return "Late";
        case ProbeStateShared::Stalled: return "Stalled";
        case ProbeStateShared::Sensor: return "Sensor";
        case ProbeStateShared::Evicted: return "Evicted";
        case ProbeStateShared::Static: return "Static";
        case ProbeStateShared::Authoritative: return "Authoritative";
        case ProbeStateShared::Trigger: return "Trigger";
        case ProbeStateShared::Acked: return "Acked";
        case ProbeStateShared::Visible: return "Visible";
        case ProbeStateShared::Ordered: return "Ordered";
        case ProbeStateShared::Kinematic: return "Kinematic";
        case ProbeStateShared::OneShot: return "OneShot";
        case ProbeStateShared::Streaming: return "Streaming";
        case ProbeStateShared::Awake: return "Awake";
        case ProbeStateShared::Looping: return "Looping";
        case ProbeStateShared::Ducked: return "Ducked";
        case ProbeStateShared::Duplicate: return "Duplicate";
        case ProbeStateShared::Sequenced: return "Sequenced";
        case ProbeStateShared::Resolved: return "Resolved";
        case ProbeStateShared::Active: return "Active";
        case ProbeStateShared::Occluded: return "Occluded";
        case ProbeStateShared::Reliable: return "Reliable";
        case ProbeStateShared::Predicted: return "Predicted";
        case ProbeStateShared::Open: return "Open";
        case ProbeStateShared::Dirty: return "Dirty";
        case ProbeStateShared::Locked: return "Locked";
        case ProbeStateShared::Dynamic: return "Dynamic";
        case ProbeStateShared::None: return "None";
        case ProbeStateShared::Unique: return "Unique";
        case ProbeStateShared::Faded: return "Faded";
        case ProbeStateShared::Draining: return "Draining";
    }
    return "?";
}

enum class AnchorModeOrdered : uint16_t {
    Sequenced = 0,
    Lost = 1,
    Open = 4,
    Ordered = 12,
    Authoritative = 5,
    Ducked = 20,
    Unique = 6,
    Queued = 28,
    Evicted = 8,
    Predicted = 9,
    None = 10,
    Retired = 11,
    Locked = 13,
    Unreliable = 26,
    Resident = 14,
    Muted = 15,
    Shared = 32,
    Pending = 34,
    Trigger = 18,
    Corrected = 76,
    Occluded = 80,
    OneShot = 21,
    Culled = 22,
    Resolved = 23,
    Sensor = 96,
    Dynamic = 100,
    Dirty = 27
};
inline const char* toString(AnchorModeOrdered v) {
    switch (v) {
        case AnchorModeOrdered::Sequenced: return "Sequenced";
        case AnchorModeOrdered::Lost: return "Lost";
        case AnchorModeOrdered::Open: return "Open";
        case AnchorModeOrdered::Ordered: return "Ordered";
        case AnchorModeOrdered::Authoritative: return "Authoritative";
        case AnchorModeOrdered::Ducked: return "Ducked";
        case AnchorModeOrdered::Unique: return "Unique";
        case AnchorModeOrdered::Queued: return "Queued";
        case AnchorModeOrdered::Evicted: return "Evicted";
        case AnchorModeOrdered::Predicted: return "Predicted";
        case AnchorModeOrdered::None: return "None";
        case AnchorModeOrdered::Retired: return "Retired";
        case AnchorModeOrdered::Locked: return "Locked";
        case AnchorModeOrdered::Unreliable: return "Unreliable";
        case AnchorModeOrdered::Resident: return "Resident";
        case AnchorModeOrdered::Muted: return "Muted";
        case AnchorModeOrdered::Shared: return "Shared";
        case AnchorModeOrdered::Pending: return "Pending";
        case AnchorModeOrdered::Trigger: return "Trigger";
        case AnchorModeOrdered::Corrected: return "Corrected";
        case AnchorModeOrdered::Occluded: return "Occluded";
        case AnchorModeOrdered::OneShot: return "OneShot";
        case AnchorModeOrdered::Culled: return "Culled";
        case AnchorModeOrdered::Resolved: return "Resolved";
        case AnchorModeOrdered::Sensor: return "Sensor";
        case AnchorModeOrdered::Dynamic: return "Dynamic";
        case AnchorModeOrdered::Dirty: return "Dirty";
    }
    return "?";
}

enum class BatchModeMt : uint16_t {
    Culled = 0,
    Active = 2,
    Locked = 8,
    Visible = 6,
    Ducked = 4,
    Occluded = 20,
    Clean = 12,
    Awake = 7,
    Staged = 32,
    Lost = 9,
    Evicted = 40,
    Unreliable = 11
};
inline const char* toString(BatchModeMt v) {
    switch (v) {
        case BatchModeMt::Culled: return "Culled";
        case BatchModeMt::Active: return "Active";
        case BatchModeMt::Locked: return "Locked";
        case BatchModeMt::Visible: return "Visible";
        case BatchModeMt::Ducked: return "Ducked";
        case BatchModeMt::Occluded: return "Occluded";
        case BatchModeMt::Clean: return "Clean";
        case BatchModeMt::Awake: return "Awake";
        case BatchModeMt::Staged: return "Staged";
        case BatchModeMt::Lost: return "Lost";
        case BatchModeMt::Evicted: return "Evicted";
        case BatchModeMt::Unreliable: return "Unreliable";
    }
    return "?";
}

inline uint32_t hashFrameMixLite(const void* data, size_t n, uint32_t seed = 0x9B58597Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB778304Du; k = (k << 14) | (k >> 18); k *= 0xCE7F43A5u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x62FE5D71u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB778304Du; t = (t << 14) | (t >> 18); t *= 0xCE7F43A5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class IslandMode : uint16_t {
    Faded = 0,
    Evicted = 2,
    Queued = 8,
    Resident = 3,
    Duplicate = 4,
    Dynamic = 10,
    Active = 12,
    Lost = 7,
    Resolved = 9,
    Predicted = 36,
    Pending = 11,
    Interpolated = 22,
    Draining = 13,
    Sequenced = 14,
    Staged = 28,
    Looping = 15,
    Ready = 32,
    Kinematic = 17,
    Acked = 37,
    Streaming = 38,
    Reliable = 40,
    Ordered = 42,
    Late = 44,
    Idle = 46
};
inline const char* toString(IslandMode v) {
    switch (v) {
        case IslandMode::Faded: return "Faded";
        case IslandMode::Evicted: return "Evicted";
        case IslandMode::Queued: return "Queued";
        case IslandMode::Resident: return "Resident";
        case IslandMode::Duplicate: return "Duplicate";
        case IslandMode::Dynamic: return "Dynamic";
        case IslandMode::Active: return "Active";
        case IslandMode::Lost: return "Lost";
        case IslandMode::Resolved: return "Resolved";
        case IslandMode::Predicted: return "Predicted";
        case IslandMode::Pending: return "Pending";
        case IslandMode::Interpolated: return "Interpolated";
        case IslandMode::Draining: return "Draining";
        case IslandMode::Sequenced: return "Sequenced";
        case IslandMode::Staged: return "Staged";
        case IslandMode::Looping: return "Looping";
        case IslandMode::Ready: return "Ready";
        case IslandMode::Kinematic: return "Kinematic";
        case IslandMode::Acked: return "Acked";
        case IslandMode::Streaming: return "Streaming";
        case IslandMode::Reliable: return "Reliable";
        case IslandMode::Ordered: return "Ordered";
        case IslandMode::Late: return "Late";
        case IslandMode::Idle: return "Idle";
    }
    return "?";
}

// ShardVecLite: 3-component vector helpers.
struct ShardVecLite { float x, y, z; };
inline ShardVecLite operator+(ShardVecLite a, ShardVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVecLite operator-(ShardVecLite a, ShardVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVecLite operator*(ShardVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVecLite a, ShardVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVecLite cross(ShardVecLite a, ShardVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVecLite a) { return std::sqrt(dot(a, a)); }
inline ShardVecLite normalize(ShardVecLite a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ShardVecLite{0, 0, 0}; }
inline ShardVecLite lerp(ShardVecLite a, ShardVecLite b, float t) { return a + (b - a) * t; }

enum class ProbeMode : uint16_t {
    Corrected = 0,
    None = 2,
    Culled = 3,
    Shared = 4,
    Static = 5,
    Resolved = 6,
    Visible = 7,
    Dynamic = 28,
    Looping = 8,
    Locked = 9,
    Ducked = 40,
    Awake = 44,
    Sensor = 24,
    Draining = 13,
    Streaming = 29,
    Late = 30,
    Evicted = 16,
    Staged = 17,
    Unreliable = 36,
    Ordered = 19
};
inline const char* toString(ProbeMode v) {
    switch (v) {
        case ProbeMode::Corrected: return "Corrected";
        case ProbeMode::None: return "None";
        case ProbeMode::Culled: return "Culled";
        case ProbeMode::Shared: return "Shared";
        case ProbeMode::Static: return "Static";
        case ProbeMode::Resolved: return "Resolved";
        case ProbeMode::Visible: return "Visible";
        case ProbeMode::Dynamic: return "Dynamic";
        case ProbeMode::Looping: return "Looping";
        case ProbeMode::Locked: return "Locked";
        case ProbeMode::Ducked: return "Ducked";
        case ProbeMode::Awake: return "Awake";
        case ProbeMode::Sensor: return "Sensor";
        case ProbeMode::Draining: return "Draining";
        case ProbeMode::Streaming: return "Streaming";
        case ProbeMode::Late: return "Late";
        case ProbeMode::Evicted: return "Evicted";
        case ProbeMode::Staged: return "Staged";
        case ProbeMode::Unreliable: return "Unreliable";
        case ProbeMode::Ordered: return "Ordered";
    }
    return "?";
}

inline uint32_t hashCellMix(const void* data, size_t n, uint32_t seed = 0x4718BA2Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x45B5CB83u; k = (k << 14) | (k >> 18); k *= 0x8DFCF3CBu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x4ADABA8Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x45B5CB83u; t = (t << 14) | (t >> 18); t *= 0x8DFCF3CBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SlotVec: 3-component vector helpers.
struct SlotVec { float x, y, z; };
inline SlotVec operator+(SlotVec a, SlotVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SlotVec operator-(SlotVec a, SlotVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SlotVec operator*(SlotVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SlotVec a, SlotVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SlotVec cross(SlotVec a, SlotVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SlotVec a) { return std::sqrt(dot(a, a)); }
inline SlotVec normalize(SlotVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SlotVec{0, 0, 0}; }
inline SlotVec lerp(SlotVec a, SlotVec b, float t) { return a + (b - a) * t; }

enum class CellKindFast : uint16_t {
    Awake = 0,
    Stalled = 4,
    Ducked = 2,
    Predicted = 12,
    Sequenced = 5,
    Muted = 6,
    Acked = 7,
    Idle = 8,
    Ordered = 9,
    Ready = 36,
    Resolved = 40,
    Sleeping = 44,
    Authoritative = 48,
    OneShot = 13,
    Evicted = 56,
    Closed = 15,
    Unique = 16,
    Unreliable = 34,
    Locked = 18,
    Culled = 19,
    Pending = 41,
    Lost = 21,
    Trigger = 22,
    Dynamic = 92,
    Kinematic = 96,
    Reliable = 25,
    Faded = 104
};
inline const char* toString(CellKindFast v) {
    switch (v) {
        case CellKindFast::Awake: return "Awake";
        case CellKindFast::Stalled: return "Stalled";
        case CellKindFast::Ducked: return "Ducked";
        case CellKindFast::Predicted: return "Predicted";
        case CellKindFast::Sequenced: return "Sequenced";
        case CellKindFast::Muted: return "Muted";
        case CellKindFast::Acked: return "Acked";
        case CellKindFast::Idle: return "Idle";
        case CellKindFast::Ordered: return "Ordered";
        case CellKindFast::Ready: return "Ready";
        case CellKindFast::Resolved: return "Resolved";
        case CellKindFast::Sleeping: return "Sleeping";
        case CellKindFast::Authoritative: return "Authoritative";
        case CellKindFast::OneShot: return "OneShot";
        case CellKindFast::Evicted: return "Evicted";
        case CellKindFast::Closed: return "Closed";
        case CellKindFast::Unique: return "Unique";
        case CellKindFast::Unreliable: return "Unreliable";
        case CellKindFast::Locked: return "Locked";
        case CellKindFast::Culled: return "Culled";
        case CellKindFast::Pending: return "Pending";
        case CellKindFast::Lost: return "Lost";
        case CellKindFast::Trigger: return "Trigger";
        case CellKindFast::Dynamic: return "Dynamic";
        case CellKindFast::Kinematic: return "Kinematic";
        case CellKindFast::Reliable: return "Reliable";
        case CellKindFast::Faded: return "Faded";
    }
    return "?";
}

// AnchorVec: 3-component vector helpers.
struct AnchorVec { float x, y, z; };
inline AnchorVec operator+(AnchorVec a, AnchorVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline AnchorVec operator-(AnchorVec a, AnchorVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline AnchorVec operator*(AnchorVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(AnchorVec a, AnchorVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline AnchorVec cross(AnchorVec a, AnchorVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(AnchorVec a) { return std::sqrt(dot(a, a)); }
inline AnchorVec normalize(AnchorVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : AnchorVec{0, 0, 0}; }
inline AnchorVec lerp(AnchorVec a, AnchorVec b, float t) { return a + (b - a) * t; }

enum class CursorModeLinear : uint16_t {
    Ducked = 0,
    Occluded = 1,
    OneShot = 8,
    Evicted = 12,
    Sensor = 9,
    None = 5,
    Static = 24,
    Predicted = 7,
    Visible = 16,
    Pending = 18,
    Idle = 10,
    Retired = 22,
    Resident = 13,
    Staged = 14,
    Duplicate = 56,
    Trigger = 15,
    Unique = 64,
    Clean = 17,
    Unreliable = 72,
    Open = 38,
    Acked = 40,
    Closed = 42,
    Faded = 88,
    Locked = 46,
    Streaming = 48,
    Lost = 25
};
inline const char* toString(CursorModeLinear v) {
    switch (v) {
        case CursorModeLinear::Ducked: return "Ducked";
        case CursorModeLinear::Occluded: return "Occluded";
        case CursorModeLinear::OneShot: return "OneShot";
        case CursorModeLinear::Evicted: return "Evicted";
        case CursorModeLinear::Sensor: return "Sensor";
        case CursorModeLinear::None: return "None";
        case CursorModeLinear::Static: return "Static";
        case CursorModeLinear::Predicted: return "Predicted";
        case CursorModeLinear::Visible: return "Visible";
        case CursorModeLinear::Pending: return "Pending";
        case CursorModeLinear::Idle: return "Idle";
        case CursorModeLinear::Retired: return "Retired";
        case CursorModeLinear::Resident: return "Resident";
        case CursorModeLinear::Staged: return "Staged";
        case CursorModeLinear::Duplicate: return "Duplicate";
        case CursorModeLinear::Trigger: return "Trigger";
        case CursorModeLinear::Unique: return "Unique";
        case CursorModeLinear::Clean: return "Clean";
        case CursorModeLinear::Unreliable: return "Unreliable";
        case CursorModeLinear::Open: return "Open";
        case CursorModeLinear::Acked: return "Acked";
        case CursorModeLinear::Closed: return "Closed";
        case CursorModeLinear::Faded: return "Faded";
        case CursorModeLinear::Locked: return "Locked";
        case CursorModeLinear::Streaming: return "Streaming";
        case CursorModeLinear::Lost: return "Lost";
    }
    return "?";
}

// CursorRegistryShared: generation-counted resource handles for frame-graph passes.
struct HandleCursorRegistryShared { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class CursorRegistryShared {
public:
    HandleCursorRegistryShared create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleCursorRegistryShared h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleCursorRegistryShared h) {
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

inline uint32_t hashIslandMix(const void* data, size_t n, uint32_t seed = 0xCBFD3410u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x1FAFBE11u; k = (k << 15) | (k >> 17); k *= 0x7037A037u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x97E7CDF2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x1FAFBE11u; t = (t << 15) | (t >> 17); t *= 0x7037A037u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class EpochKindOrdered : uint16_t {
    Interpolated = 0,
    Sequenced = 4,
    Acked = 2,
    Unique = 3,
    Sensor = 8,
    Evicted = 5,
    Visible = 24,
    Culled = 14,
    OneShot = 9,
    Faded = 10,
    Idle = 40,
    Sleeping = 11,
    Staged = 48,
    Clean = 13,
    Resident = 56,
    Corrected = 15,
    Duplicate = 16,
    Reliable = 17,
    Trigger = 36,
    Kinematic = 19,
    Dynamic = 20,
    Streaming = 21,
    Late = 88,
    Dirty = 23,
    None = 25,
    Queued = 100,
    Ready = 26,
    Predicted = 54,
    Occluded = 57,
    Resolved = 58,
    Awake = 30,
    Locked = 62,
    Stalled = 32,
    Shared = 132,
    Draining = 136,
    Closed = 70,
    Muted = 37
};
inline const char* toString(EpochKindOrdered v) {
    switch (v) {
        case EpochKindOrdered::Interpolated: return "Interpolated";
        case EpochKindOrdered::Sequenced: return "Sequenced";
        case EpochKindOrdered::Acked: return "Acked";
        case EpochKindOrdered::Unique: return "Unique";
        case EpochKindOrdered::Sensor: return "Sensor";
        case EpochKindOrdered::Evicted: return "Evicted";
        case EpochKindOrdered::Visible: return "Visible";
        case EpochKindOrdered::Culled: return "Culled";
        case EpochKindOrdered::OneShot: return "OneShot";
        case EpochKindOrdered::Faded: return "Faded";
        case EpochKindOrdered::Idle: return "Idle";
        case EpochKindOrdered::Sleeping: return "Sleeping";
        case EpochKindOrdered::Staged: return "Staged";
        case EpochKindOrdered::Clean: return "Clean";
        case EpochKindOrdered::Resident: return "Resident";
        case EpochKindOrdered::Corrected: return "Corrected";
        case EpochKindOrdered::Duplicate: return "Duplicate";
        case EpochKindOrdered::Reliable: return "Reliable";
        case EpochKindOrdered::Trigger: return "Trigger";
        case EpochKindOrdered::Kinematic: return "Kinematic";
        case EpochKindOrdered::Dynamic: return "Dynamic";
        case EpochKindOrdered::Streaming: return "Streaming";
        case EpochKindOrdered::Late: return "Late";
        case EpochKindOrdered::Dirty: return "Dirty";
        case EpochKindOrdered::None: return "None";
        case EpochKindOrdered::Queued: return "Queued";
        case EpochKindOrdered::Ready: return "Ready";
        case EpochKindOrdered::Predicted: return "Predicted";
        case EpochKindOrdered::Occluded: return "Occluded";
        case EpochKindOrdered::Resolved: return "Resolved";
        case EpochKindOrdered::Awake: return "Awake";
        case EpochKindOrdered::Locked: return "Locked";
        case EpochKindOrdered::Stalled: return "Stalled";
        case EpochKindOrdered::Shared: return "Shared";
        case EpochKindOrdered::Draining: return "Draining";
        case EpochKindOrdered::Closed: return "Closed";
        case EpochKindOrdered::Muted: return "Muted";
    }
    return "?";
}

// FrameVec: 3-component vector helpers.
struct FrameVec { float x, y, z; };
inline FrameVec operator+(FrameVec a, FrameVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVec operator-(FrameVec a, FrameVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVec operator*(FrameVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVec a, FrameVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVec cross(FrameVec a, FrameVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVec a) { return std::sqrt(dot(a, a)); }
inline FrameVec normalize(FrameVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : FrameVec{0, 0, 0}; }
inline FrameVec lerp(FrameVec a, FrameVec b, float t) { return a + (b - a) * t; }

// BatchRegistrySparse: generation-counted resource handles for frame-graph passes.
struct HandleBatchRegistrySparse { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class BatchRegistrySparse {
public:
    HandleBatchRegistrySparse create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleBatchRegistrySparse h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleBatchRegistrySparse h) {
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

} // namespace ath::render
