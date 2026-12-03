// src/render/shaders/input_resolver_03df.inl
// ath engine 41.30-beta -- render/shaders
#include <string>
#include <cmath>
#include <memory>
#include <algorithm>
#include <utility>
#include "ath/net/lane_resolver_0cfb.h"

namespace ath::render {

static constexpr const char* kBuild_03df = "41.30-beta";

// ShardVec: 3-component vector helpers.
struct ShardVec { float x, y, z; };
inline ShardVec operator+(ShardVec a, ShardVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVec operator-(ShardVec a, ShardVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVec operator*(ShardVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVec a, ShardVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVec cross(ShardVec a, ShardVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVec a) { return std::sqrt(dot(a, a)); }
inline ShardVec normalize(ShardVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ShardVec{0, 0, 0}; }
inline ShardVec lerp(ShardVec a, ShardVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashChunkMix(const void* data, size_t n, uint32_t seed = 0x9D981117u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA4B7B9C3u; k = (k << 15) | (k >> 17); k *= 0xFFC144EDu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x9F063490u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA4B7B9C3u; t = (t << 15) | (t >> 17); t *= 0xFFC144EDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TileVec: 3-component vector helpers.
struct TileVec { float x, y, z; };
inline TileVec operator+(TileVec a, TileVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TileVec operator-(TileVec a, TileVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TileVec operator*(TileVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TileVec a, TileVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TileVec cross(TileVec a, TileVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TileVec a) { return std::sqrt(dot(a, a)); }
inline TileVec normalize(TileVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TileVec{0, 0, 0}; }
inline TileVec lerp(TileVec a, TileVec b, float t) { return a + (b - a) * t; }

enum class SpanState : uint16_t {
    Faded = 0,
    Sequenced = 4,
    Ducked = 5,
    Closed = 12,
    Lost = 6,
    Staged = 10,
    Unique = 7,
    Evicted = 28,
    Shared = 32,
    Dynamic = 18,
    Open = 11,
    Dirty = 13,
    Corrected = 14,
    Retired = 26,
    Static = 29,
    Looping = 15,
    Acked = 16,
    Queued = 34,
    Muted = 36,
    None = 19,
    Visible = 40,
    Active = 21,
    Interpolated = 88,
    Predicted = 46,
    Resident = 24,
    Streaming = 50,
    Ordered = 104,
    Clean = 27,
    Pending = 30,
    Awake = 31,
    Late = 120,
    Occluded = 33,
    Locked = 64,
    Trigger = 35,
    Authoritative = 37,
    OneShot = 38,
    Sensor = 144,
    Duplicate = 39
};
inline const char* toString(SpanState v) {
    switch (v) {
        case SpanState::Faded: return "Faded";
        case SpanState::Sequenced: return "Sequenced";
        case SpanState::Ducked: return "Ducked";
        case SpanState::Closed: return "Closed";
        case SpanState::Lost: return "Lost";
        case SpanState::Staged: return "Staged";
        case SpanState::Unique: return "Unique";
        case SpanState::Evicted: return "Evicted";
        case SpanState::Shared: return "Shared";
        case SpanState::Dynamic: return "Dynamic";
        case SpanState::Open: return "Open";
        case SpanState::Dirty: return "Dirty";
        case SpanState::Corrected: return "Corrected";
        case SpanState::Retired: return "Retired";
        case SpanState::Static: return "Static";
        case SpanState::Looping: return "Looping";
        case SpanState::Acked: return "Acked";
        case SpanState::Queued: return "Queued";
        case SpanState::Muted: return "Muted";
        case SpanState::None: return "None";
        case SpanState::Visible: return "Visible";
        case SpanState::Active: return "Active";
        case SpanState::Interpolated: return "Interpolated";
        case SpanState::Predicted: return "Predicted";
        case SpanState::Resident: return "Resident";
        case SpanState::Streaming: return "Streaming";
        case SpanState::Ordered: return "Ordered";
        case SpanState::Clean: return "Clean";
        case SpanState::Pending: return "Pending";
        case SpanState::Awake: return "Awake";
        case SpanState::Late: return "Late";
        case SpanState::Occluded: return "Occluded";
        case SpanState::Locked: return "Locked";
        case SpanState::Trigger: return "Trigger";
        case SpanState::Authoritative: return "Authoritative";
        case SpanState::OneShot: return "OneShot";
        case SpanState::Sensor: return "Sensor";
        case SpanState::Duplicate: return "Duplicate";
    }
    return "?";
}

// CursorVecEx: 3-component vector helpers.
struct CursorVecEx { float x, y, z; };
inline CursorVecEx operator+(CursorVecEx a, CursorVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVecEx operator-(CursorVecEx a, CursorVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVecEx operator*(CursorVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVecEx a, CursorVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVecEx cross(CursorVecEx a, CursorVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVecEx a) { return std::sqrt(dot(a, a)); }
inline CursorVecEx normalize(CursorVecEx a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : CursorVecEx{0, 0, 0}; }
inline CursorVecEx lerp(CursorVecEx a, CursorVecEx b, float t) { return a + (b - a) * t; }

// IslandVec: 3-component vector helpers.
struct IslandVec { float x, y, z; };
inline IslandVec operator+(IslandVec a, IslandVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVec operator-(IslandVec a, IslandVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVec operator*(IslandVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVec a, IslandVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVec cross(IslandVec a, IslandVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVec a) { return std::sqrt(dot(a, a)); }
inline IslandVec normalize(IslandVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : IslandVec{0, 0, 0}; }
inline IslandVec lerp(IslandVec a, IslandVec b, float t) { return a + (b - a) * t; }

enum class LayerKindDense : uint16_t {
    Idle = 0,
    Retired = 1,
    Culled = 8,
    Ducked = 3,
    Sensor = 4,
    Predicted = 10,
    Draining = 6,
    Looping = 28,
    Late = 16,
    Open = 9,
    Active = 20,
    Clean = 11,
    Visible = 12,
    Sleeping = 26,
    None = 14,
    Authoritative = 30
};
inline const char* toString(LayerKindDense v) {
    switch (v) {
        case LayerKindDense::Idle: return "Idle";
        case LayerKindDense::Retired: return "Retired";
        case LayerKindDense::Culled: return "Culled";
        case LayerKindDense::Ducked: return "Ducked";
        case LayerKindDense::Sensor: return "Sensor";
        case LayerKindDense::Predicted: return "Predicted";
        case LayerKindDense::Draining: return "Draining";
        case LayerKindDense::Looping: return "Looping";
        case LayerKindDense::Late: return "Late";
        case LayerKindDense::Open: return "Open";
        case LayerKindDense::Active: return "Active";
        case LayerKindDense::Clean: return "Clean";
        case LayerKindDense::Visible: return "Visible";
        case LayerKindDense::Sleeping: return "Sleeping";
        case LayerKindDense::None: return "None";
        case LayerKindDense::Authoritative: return "Authoritative";
    }
    return "?";
}

// FrameRegistry: generation-counted resource handles for frame-graph passes.
struct HandleFrameRegistry { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class FrameRegistry {
public:
    HandleFrameRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleFrameRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleFrameRegistry h) {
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

enum class IslandStateFast : uint16_t {
    Ducked = 0,
    Ordered = 4,
    Reliable = 8,
    Dynamic = 3,
    Visible = 16,
    Resident = 5,
    Occluded = 6,
    Clean = 14,
    Sequenced = 32,
    Pending = 9,
    Acked = 40,
    Closed = 11,
    Culled = 12,
    Late = 52,
    Duplicate = 15,
    Staged = 17,
    Looping = 64,
    Active = 34,
    Interpolated = 18,
    Unique = 76,
    Faded = 20,
    Sensor = 84,
    Ready = 22,
    Open = 23,
    Draining = 24,
    Resolved = 25,
    Muted = 104,
    Unreliable = 108,
    Locked = 28,
    Evicted = 29,
    OneShot = 30,
    Trigger = 31,
    Static = 65,
    Retired = 132,
    Queued = 35,
    Predicted = 70,
    Lost = 36,
    Stalled = 37,
    Awake = 152,
    Shared = 78
};
inline const char* toString(IslandStateFast v) {
    switch (v) {
        case IslandStateFast::Ducked: return "Ducked";
        case IslandStateFast::Ordered: return "Ordered";
        case IslandStateFast::Reliable: return "Reliable";
        case IslandStateFast::Dynamic: return "Dynamic";
        case IslandStateFast::Visible: return "Visible";
        case IslandStateFast::Resident: return "Resident";
        case IslandStateFast::Occluded: return "Occluded";
        case IslandStateFast::Clean: return "Clean";
        case IslandStateFast::Sequenced: return "Sequenced";
        case IslandStateFast::Pending: return "Pending";
        case IslandStateFast::Acked: return "Acked";
        case IslandStateFast::Closed: return "Closed";
        case IslandStateFast::Culled: return "Culled";
        case IslandStateFast::Late: return "Late";
        case IslandStateFast::Duplicate: return "Duplicate";
        case IslandStateFast::Staged: return "Staged";
        case IslandStateFast::Looping: return "Looping";
        case IslandStateFast::Active: return "Active";
        case IslandStateFast::Interpolated: return "Interpolated";
        case IslandStateFast::Unique: return "Unique";
        case IslandStateFast::Faded: return "Faded";
        case IslandStateFast::Sensor: return "Sensor";
        case IslandStateFast::Ready: return "Ready";
        case IslandStateFast::Open: return "Open";
        case IslandStateFast::Draining: return "Draining";
        case IslandStateFast::Resolved: return "Resolved";
        case IslandStateFast::Muted: return "Muted";
        case IslandStateFast::Unreliable: return "Unreliable";
        case IslandStateFast::Locked: return "Locked";
        case IslandStateFast::Evicted: return "Evicted";
        case IslandStateFast::OneShot: return "OneShot";
        case IslandStateFast::Trigger: return "Trigger";
        case IslandStateFast::Static: return "Static";
        case IslandStateFast::Retired: return "Retired";
        case IslandStateFast::Queued: return "Queued";
        case IslandStateFast::Predicted: return "Predicted";
        case IslandStateFast::Lost: return "Lost";
        case IslandStateFast::Stalled: return "Stalled";
        case IslandStateFast::Awake: return "Awake";
        case IslandStateFast::Shared: return "Shared";
    }
    return "?";
}

inline uint32_t hashFenceMix(const void* data, size_t n, uint32_t seed = 0x6D18D5B4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x11DE536Du; k = (k << 13) | (k >> 19); k *= 0x5D2A8907u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x86A538A0u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x11DE536Du; t = (t << 13) | (t >> 19); t *= 0x5D2A8907u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class EntryMode : uint16_t {
    Shared = 0,
    Streaming = 1,
    OneShot = 8,
    Ducked = 6,
    Unique = 4,
    Resolved = 20,
    Culled = 7,
    Queued = 9,
    Locked = 10,
    Reliable = 36,
    Staged = 40,
    Sleeping = 44,
    Retired = 12,
    Sequenced = 52,
    Dynamic = 14,
    Draining = 15,
    Idle = 32,
    Unreliable = 17,
    Late = 18,
    Awake = 38,
    Kinematic = 21,
    Corrected = 42,
    Muted = 45,
    Trigger = 23,
    Open = 24
};
inline const char* toString(EntryMode v) {
    switch (v) {
        case EntryMode::Shared: return "Shared";
        case EntryMode::Streaming: return "Streaming";
        case EntryMode::OneShot: return "OneShot";
        case EntryMode::Ducked: return "Ducked";
        case EntryMode::Unique: return "Unique";
        case EntryMode::Resolved: return "Resolved";
        case EntryMode::Culled: return "Culled";
        case EntryMode::Queued: return "Queued";
        case EntryMode::Locked: return "Locked";
        case EntryMode::Reliable: return "Reliable";
        case EntryMode::Staged: return "Staged";
        case EntryMode::Sleeping: return "Sleeping";
        case EntryMode::Retired: return "Retired";
        case EntryMode::Sequenced: return "Sequenced";
        case EntryMode::Dynamic: return "Dynamic";
        case EntryMode::Draining: return "Draining";
        case EntryMode::Idle: return "Idle";
        case EntryMode::Unreliable: return "Unreliable";
        case EntryMode::Late: return "Late";
        case EntryMode::Awake: return "Awake";
        case EntryMode::Kinematic: return "Kinematic";
        case EntryMode::Corrected: return "Corrected";
        case EntryMode::Muted: return "Muted";
        case EntryMode::Trigger: return "Trigger";
        case EntryMode::Open: return "Open";
    }
    return "?";
}

enum class BucketState : uint16_t {
    Ducked = 0,
    Stalled = 1,
    Looping = 2,
    Dynamic = 3,
    Faded = 16,
    Trigger = 5,
    Sensor = 6,
    Streaming = 7,
    Static = 8,
    Acked = 36,
    Ready = 40,
    Resident = 11,
    Reliable = 12,
    Shared = 13,
    Kinematic = 28,
    Awake = 60,
    OneShot = 17,
    Interpolated = 18,
    Ordered = 72,
    Late = 19,
    Retired = 41,
    Lost = 21,
    Muted = 88,
    Queued = 23,
    Closed = 48,
    Staged = 25,
    Culled = 26,
    Duplicate = 108,
    Unique = 29,
    Locked = 116,
    Authoritative = 30,
    Open = 31,
    Predicted = 128
};
inline const char* toString(BucketState v) {
    switch (v) {
        case BucketState::Ducked: return "Ducked";
        case BucketState::Stalled: return "Stalled";
        case BucketState::Looping: return "Looping";
        case BucketState::Dynamic: return "Dynamic";
        case BucketState::Faded: return "Faded";
        case BucketState::Trigger: return "Trigger";
        case BucketState::Sensor: return "Sensor";
        case BucketState::Streaming: return "Streaming";
        case BucketState::Static: return "Static";
        case BucketState::Acked: return "Acked";
        case BucketState::Ready: return "Ready";
        case BucketState::Resident: return "Resident";
        case BucketState::Reliable: return "Reliable";
        case BucketState::Shared: return "Shared";
        case BucketState::Kinematic: return "Kinematic";
        case BucketState::Awake: return "Awake";
        case BucketState::OneShot: return "OneShot";
        case BucketState::Interpolated: return "Interpolated";
        case BucketState::Ordered: return "Ordered";
        case BucketState::Late: return "Late";
        case BucketState::Retired: return "Retired";
        case BucketState::Lost: return "Lost";
        case BucketState::Muted: return "Muted";
        case BucketState::Queued: return "Queued";
        case BucketState::Closed: return "Closed";
        case BucketState::Staged: return "Staged";
        case BucketState::Culled: return "Culled";
        case BucketState::Duplicate: return "Duplicate";
        case BucketState::Unique: return "Unique";
        case BucketState::Locked: return "Locked";
        case BucketState::Authoritative: return "Authoritative";
        case BucketState::Open: return "Open";
        case BucketState::Predicted: return "Predicted";
    }
    return "?";
}

} // namespace ath::render
