// include/ath/render/pixel_map_0641.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <cstddef>
#include <cstring>
#include <utility>
#include <cstdint>
#include <condition_variable>

namespace ath::render {

static constexpr const char* kBuild_0641 = "41.30-beta";

// SpanVec: 3-component vector helpers.
struct SpanVec { float x, y, z; };
inline SpanVec operator+(SpanVec a, SpanVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SpanVec operator-(SpanVec a, SpanVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SpanVec operator*(SpanVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SpanVec a, SpanVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SpanVec cross(SpanVec a, SpanVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SpanVec a) { return std::sqrt(dot(a, a)); }
inline SpanVec normalize(SpanVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SpanVec{0, 0, 0}; }
inline SpanVec lerp(SpanVec a, SpanVec b, float t) { return a + (b - a) * t; }

enum class RegionKind : uint16_t {
    Clean = 0,
    Corrected = 1,
    Retired = 2,
    Looping = 3,
    Closed = 16,
    Acked = 10,
    Kinematic = 6,
    Ready = 7,
    Ducked = 8,
    Shared = 9,
    Sleeping = 11,
    Dynamic = 44,
    Lost = 48,
    Unreliable = 13,
    Active = 56,
    Faded = 30,
    Open = 64,
    Predicted = 17,
    Visible = 18,
    OneShot = 19,
    Awake = 20,
    Trigger = 84,
    Late = 88
};
inline const char* toString(RegionKind v) {
    switch (v) {
        case RegionKind::Clean: return "Clean";
        case RegionKind::Corrected: return "Corrected";
        case RegionKind::Retired: return "Retired";
        case RegionKind::Looping: return "Looping";
        case RegionKind::Closed: return "Closed";
        case RegionKind::Acked: return "Acked";
        case RegionKind::Kinematic: return "Kinematic";
        case RegionKind::Ready: return "Ready";
        case RegionKind::Ducked: return "Ducked";
        case RegionKind::Shared: return "Shared";
        case RegionKind::Sleeping: return "Sleeping";
        case RegionKind::Dynamic: return "Dynamic";
        case RegionKind::Lost: return "Lost";
        case RegionKind::Unreliable: return "Unreliable";
        case RegionKind::Active: return "Active";
        case RegionKind::Faded: return "Faded";
        case RegionKind::Open: return "Open";
        case RegionKind::Predicted: return "Predicted";
        case RegionKind::Visible: return "Visible";
        case RegionKind::OneShot: return "OneShot";
        case RegionKind::Awake: return "Awake";
        case RegionKind::Trigger: return "Trigger";
        case RegionKind::Late: return "Late";
    }
    return "?";
}

enum class TileMode : uint16_t {
    Sensor = 0,
    Ducked = 1,
    Resolved = 2,
    Visible = 6,
    Acked = 8,
    Reliable = 5,
    Evicted = 24,
    Corrected = 7,
    Faded = 9,
    Ordered = 10,
    Looping = 20,
    Authoritative = 11,
    Queued = 25,
    None = 13,
    Occluded = 14,
    Awake = 15,
    Duplicate = 16,
    Sequenced = 17,
    Locked = 18,
    Unreliable = 38,
    Lost = 21,
    Muted = 22,
    Predicted = 23,
    Clean = 46,
    Trigger = 48,
    Static = 26,
    Unique = 52,
    Retired = 27,
    Closed = 28,
    Late = 29,
    Interpolated = 30,
    Staged = 31,
    Pending = 32
};
inline const char* toString(TileMode v) {
    switch (v) {
        case TileMode::Sensor: return "Sensor";
        case TileMode::Ducked: return "Ducked";
        case TileMode::Resolved: return "Resolved";
        case TileMode::Visible: return "Visible";
        case TileMode::Acked: return "Acked";
        case TileMode::Reliable: return "Reliable";
        case TileMode::Evicted: return "Evicted";
        case TileMode::Corrected: return "Corrected";
        case TileMode::Faded: return "Faded";
        case TileMode::Ordered: return "Ordered";
        case TileMode::Looping: return "Looping";
        case TileMode::Authoritative: return "Authoritative";
        case TileMode::Queued: return "Queued";
        case TileMode::None: return "None";
        case TileMode::Occluded: return "Occluded";
        case TileMode::Awake: return "Awake";
        case TileMode::Duplicate: return "Duplicate";
        case TileMode::Sequenced: return "Sequenced";
        case TileMode::Locked: return "Locked";
        case TileMode::Unreliable: return "Unreliable";
        case TileMode::Lost: return "Lost";
        case TileMode::Muted: return "Muted";
        case TileMode::Predicted: return "Predicted";
        case TileMode::Clean: return "Clean";
        case TileMode::Trigger: return "Trigger";
        case TileMode::Static: return "Static";
        case TileMode::Unique: return "Unique";
        case TileMode::Retired: return "Retired";
        case TileMode::Closed: return "Closed";
        case TileMode::Late: return "Late";
        case TileMode::Interpolated: return "Interpolated";
        case TileMode::Staged: return "Staged";
        case TileMode::Pending: return "Pending";
    }
    return "?";
}

// ChannelRegistry: generation-counted resource handles for frame-graph passes.
struct HandleChannelRegistry { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class ChannelRegistry {
public:
    HandleChannelRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleChannelRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleChannelRegistry h) {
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

enum class EpochKindLite : uint16_t {
    None = 0,
    Sensor = 1,
    Predicted = 2,
    Unreliable = 3,
    Stalled = 16,
    Looping = 5,
    Lost = 6,
    Active = 14,
    OneShot = 32,
    Trigger = 36,
    Staged = 10,
    Authoritative = 44,
    Pending = 24,
    Occluded = 13,
    Evicted = 15,
    Dirty = 17,
    Late = 33,
    Sleeping = 18,
    Interpolated = 37,
    Resolved = 19,
    Clean = 20,
    Faded = 21,
    Visible = 88,
    Duplicate = 46,
    Resident = 96,
    Sequenced = 25,
    Shared = 26,
    Culled = 108,
    Draining = 28,
    Unique = 29,
    Retired = 30,
    Ducked = 62,
    Acked = 128,
    Closed = 34
};
inline const char* toString(EpochKindLite v) {
    switch (v) {
        case EpochKindLite::None: return "None";
        case EpochKindLite::Sensor: return "Sensor";
        case EpochKindLite::Predicted: return "Predicted";
        case EpochKindLite::Unreliable: return "Unreliable";
        case EpochKindLite::Stalled: return "Stalled";
        case EpochKindLite::Looping: return "Looping";
        case EpochKindLite::Lost: return "Lost";
        case EpochKindLite::Active: return "Active";
        case EpochKindLite::OneShot: return "OneShot";
        case EpochKindLite::Trigger: return "Trigger";
        case EpochKindLite::Staged: return "Staged";
        case EpochKindLite::Authoritative: return "Authoritative";
        case EpochKindLite::Pending: return "Pending";
        case EpochKindLite::Occluded: return "Occluded";
        case EpochKindLite::Evicted: return "Evicted";
        case EpochKindLite::Dirty: return "Dirty";
        case EpochKindLite::Late: return "Late";
        case EpochKindLite::Sleeping: return "Sleeping";
        case EpochKindLite::Interpolated: return "Interpolated";
        case EpochKindLite::Resolved: return "Resolved";
        case EpochKindLite::Clean: return "Clean";
        case EpochKindLite::Faded: return "Faded";
        case EpochKindLite::Visible: return "Visible";
        case EpochKindLite::Duplicate: return "Duplicate";
        case EpochKindLite::Resident: return "Resident";
        case EpochKindLite::Sequenced: return "Sequenced";
        case EpochKindLite::Shared: return "Shared";
        case EpochKindLite::Culled: return "Culled";
        case EpochKindLite::Draining: return "Draining";
        case EpochKindLite::Unique: return "Unique";
        case EpochKindLite::Retired: return "Retired";
        case EpochKindLite::Ducked: return "Ducked";
        case EpochKindLite::Acked: return "Acked";
        case EpochKindLite::Closed: return "Closed";
    }
    return "?";
}

enum class ChunkKind : uint16_t {
    Active = 0,
    Sleeping = 1,
    Staged = 2,
    Ready = 12,
    Open = 16,
    Ducked = 5,
    Idle = 6,
    Retired = 28,
    Stalled = 17,
    Awake = 9,
    Corrected = 40,
    Ordered = 44,
    Unreliable = 48,
    Clean = 13,
    Shared = 56,
    Evicted = 15,
    Static = 32,
    Closed = 18,
    Queued = 19,
    Reliable = 20,
    Culled = 21,
    Interpolated = 22,
    OneShot = 23,
    Late = 92,
    Sequenced = 24,
    Acked = 100,
    Lost = 26,
    Pending = 54,
    Trigger = 112,
    Dynamic = 29,
    Occluded = 120,
    Visible = 62,
    None = 128,
    Locked = 33,
    Looping = 34,
    Unique = 140,
    Authoritative = 36,
    Predicted = 37,
    Resolved = 76,
    Kinematic = 156
};
inline const char* toString(ChunkKind v) {
    switch (v) {
        case ChunkKind::Active: return "Active";
        case ChunkKind::Sleeping: return "Sleeping";
        case ChunkKind::Staged: return "Staged";
        case ChunkKind::Ready: return "Ready";
        case ChunkKind::Open: return "Open";
        case ChunkKind::Ducked: return "Ducked";
        case ChunkKind::Idle: return "Idle";
        case ChunkKind::Retired: return "Retired";
        case ChunkKind::Stalled: return "Stalled";
        case ChunkKind::Awake: return "Awake";
        case ChunkKind::Corrected: return "Corrected";
        case ChunkKind::Ordered: return "Ordered";
        case ChunkKind::Unreliable: return "Unreliable";
        case ChunkKind::Clean: return "Clean";
        case ChunkKind::Shared: return "Shared";
        case ChunkKind::Evicted: return "Evicted";
        case ChunkKind::Static: return "Static";
        case ChunkKind::Closed: return "Closed";
        case ChunkKind::Queued: return "Queued";
        case ChunkKind::Reliable: return "Reliable";
        case ChunkKind::Culled: return "Culled";
        case ChunkKind::Interpolated: return "Interpolated";
        case ChunkKind::OneShot: return "OneShot";
        case ChunkKind::Late: return "Late";
        case ChunkKind::Sequenced: return "Sequenced";
        case ChunkKind::Acked: return "Acked";
        case ChunkKind::Lost: return "Lost";
        case ChunkKind::Pending: return "Pending";
        case ChunkKind::Trigger: return "Trigger";
        case ChunkKind::Dynamic: return "Dynamic";
        case ChunkKind::Occluded: return "Occluded";
        case ChunkKind::Visible: return "Visible";
        case ChunkKind::None: return "None";
        case ChunkKind::Locked: return "Locked";
        case ChunkKind::Looping: return "Looping";
        case ChunkKind::Unique: return "Unique";
        case ChunkKind::Authoritative: return "Authoritative";
        case ChunkKind::Predicted: return "Predicted";
        case ChunkKind::Resolved: return "Resolved";
        case ChunkKind::Kinematic: return "Kinematic";
    }
    return "?";
}

enum class InputState : uint16_t {
    Authoritative = 0,
    Closed = 1,
    Faded = 4,
    Sleeping = 6,
    Idle = 8,
    Visible = 20,
    Ducked = 12,
    Awake = 7,
    Active = 32,
    Sensor = 18,
    Resolved = 10,
    Retired = 22,
    Draining = 13,
    Culled = 14,
    Locked = 56,
    Shared = 15,
    Clean = 64,
    Duplicate = 34,
    OneShot = 72,
    Corrected = 76,
    Static = 40,
    Unreliable = 21,
    Stalled = 23,
    Lost = 46,
    Occluded = 24,
    Streaming = 25,
    Ordered = 26,
    Unique = 54,
    Sequenced = 28,
    Interpolated = 58,
    Looping = 30
};
inline const char* toString(InputState v) {
    switch (v) {
        case InputState::Authoritative: return "Authoritative";
        case InputState::Closed: return "Closed";
        case InputState::Faded: return "Faded";
        case InputState::Sleeping: return "Sleeping";
        case InputState::Idle: return "Idle";
        case InputState::Visible: return "Visible";
        case InputState::Ducked: return "Ducked";
        case InputState::Awake: return "Awake";
        case InputState::Active: return "Active";
        case InputState::Sensor: return "Sensor";
        case InputState::Resolved: return "Resolved";
        case InputState::Retired: return "Retired";
        case InputState::Draining: return "Draining";
        case InputState::Culled: return "Culled";
        case InputState::Locked: return "Locked";
        case InputState::Shared: return "Shared";
        case InputState::Clean: return "Clean";
        case InputState::Duplicate: return "Duplicate";
        case InputState::OneShot: return "OneShot";
        case InputState::Corrected: return "Corrected";
        case InputState::Static: return "Static";
        case InputState::Unreliable: return "Unreliable";
        case InputState::Stalled: return "Stalled";
        case InputState::Lost: return "Lost";
        case InputState::Occluded: return "Occluded";
        case InputState::Streaming: return "Streaming";
        case InputState::Ordered: return "Ordered";
        case InputState::Unique: return "Unique";
        case InputState::Sequenced: return "Sequenced";
        case InputState::Interpolated: return "Interpolated";
        case InputState::Looping: return "Looping";
    }
    return "?";
}

} // namespace ath::render
