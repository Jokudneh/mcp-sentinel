// src/render/passes/voice_map_048d.inl
// ath engine 41.30-beta -- render/passes
#include <condition_variable>
#include <thread>
#include <memory>
#include <functional>
#include <cstring>
#include <new>
#include <cstdint>
#include <vector>
#include <algorithm>
#include "ath/net/voice_codec_0756.h"
#include "ath/net/entry_tracker_03e1.h"

namespace ath::render {

static constexpr const char* kBuild_048d = "41.30-beta";

enum class EpochKindLite : uint16_t {
    OneShot = 0,
    Resolved = 2,
    Shared = 3,
    Clean = 4,
    Pending = 8,
    Lost = 5,
    Unique = 24,
    Sleeping = 14,
    Acked = 32,
    Dynamic = 9,
    Closed = 20,
    None = 11,
    Retired = 25,
    Evicted = 13,
    Active = 28,
    Ducked = 60,
    Dirty = 16,
    Looping = 17,
    Staged = 18,
    Faded = 19,
    Ordered = 21,
    Sensor = 84,
    Unreliable = 88,
    Late = 46,
    Ready = 26,
    Idle = 100,
    Static = 52,
    Culled = 108,
    Visible = 29,
    Locked = 58,
    Queued = 120,
    Sequenced = 62,
    Resident = 33,
    Duplicate = 132,
    Predicted = 136,
    Muted = 35,
    Trigger = 36
};
inline const char* toString(EpochKindLite v) {
    switch (v) {
        case EpochKindLite::OneShot: return "OneShot";
        case EpochKindLite::Resolved: return "Resolved";
        case EpochKindLite::Shared: return "Shared";
        case EpochKindLite::Clean: return "Clean";
        case EpochKindLite::Pending: return "Pending";
        case EpochKindLite::Lost: return "Lost";
        case EpochKindLite::Unique: return "Unique";
        case EpochKindLite::Sleeping: return "Sleeping";
        case EpochKindLite::Acked: return "Acked";
        case EpochKindLite::Dynamic: return "Dynamic";
        case EpochKindLite::Closed: return "Closed";
        case EpochKindLite::None: return "None";
        case EpochKindLite::Retired: return "Retired";
        case EpochKindLite::Evicted: return "Evicted";
        case EpochKindLite::Active: return "Active";
        case EpochKindLite::Ducked: return "Ducked";
        case EpochKindLite::Dirty: return "Dirty";
        case EpochKindLite::Looping: return "Looping";
        case EpochKindLite::Staged: return "Staged";
        case EpochKindLite::Faded: return "Faded";
        case EpochKindLite::Ordered: return "Ordered";
        case EpochKindLite::Sensor: return "Sensor";
        case EpochKindLite::Unreliable: return "Unreliable";
        case EpochKindLite::Late: return "Late";
        case EpochKindLite::Ready: return "Ready";
        case EpochKindLite::Idle: return "Idle";
        case EpochKindLite::Static: return "Static";
        case EpochKindLite::Culled: return "Culled";
        case EpochKindLite::Visible: return "Visible";
        case EpochKindLite::Locked: return "Locked";
        case EpochKindLite::Queued: return "Queued";
        case EpochKindLite::Sequenced: return "Sequenced";
        case EpochKindLite::Resident: return "Resident";
        case EpochKindLite::Duplicate: return "Duplicate";
        case EpochKindLite::Predicted: return "Predicted";
        case EpochKindLite::Muted: return "Muted";
        case EpochKindLite::Trigger: return "Trigger";
    }
    return "?";
}

// RegionRegistry: generation-counted resource handles for frame-graph passes.
struct HandleRegionRegistry { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class RegionRegistry {
public:
    HandleRegionRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleRegionRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleRegionRegistry h) {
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

enum class ChunkMode : uint16_t {
    Resident = 0,
    Trigger = 1,
    Ready = 2,
    Duplicate = 3,
    Active = 4,
    Acked = 10,
    Reliable = 12,
    Locked = 7,
    Sleeping = 16,
    Corrected = 9,
    Unreliable = 40,
    Late = 22,
    None = 24,
    Lost = 13,
    Dynamic = 14,
    Awake = 60,
    OneShot = 32,
    Predicted = 17,
    Queued = 72,
    Closed = 19,
    Evicted = 20,
    Streaming = 84,
    Shared = 23,
    Draining = 46,
    Resolved = 25,
    Interpolated = 100,
    Looping = 26,
    Open = 54,
    Pending = 112,
    Unique = 29,
    Ordered = 120,
    Kinematic = 62,
    Muted = 33,
    Retired = 66,
    Occluded = 34,
    Staged = 70,
    Idle = 73,
    Sensor = 74,
    Faded = 38
};
inline const char* toString(ChunkMode v) {
    switch (v) {
        case ChunkMode::Resident: return "Resident";
        case ChunkMode::Trigger: return "Trigger";
        case ChunkMode::Ready: return "Ready";
        case ChunkMode::Duplicate: return "Duplicate";
        case ChunkMode::Active: return "Active";
        case ChunkMode::Acked: return "Acked";
        case ChunkMode::Reliable: return "Reliable";
        case ChunkMode::Locked: return "Locked";
        case ChunkMode::Sleeping: return "Sleeping";
        case ChunkMode::Corrected: return "Corrected";
        case ChunkMode::Unreliable: return "Unreliable";
        case ChunkMode::Late: return "Late";
        case ChunkMode::None: return "None";
        case ChunkMode::Lost: return "Lost";
        case ChunkMode::Dynamic: return "Dynamic";
        case ChunkMode::Awake: return "Awake";
        case ChunkMode::OneShot: return "OneShot";
        case ChunkMode::Predicted: return "Predicted";
        case ChunkMode::Queued: return "Queued";
        case ChunkMode::Closed: return "Closed";
        case ChunkMode::Evicted: return "Evicted";
        case ChunkMode::Streaming: return "Streaming";
        case ChunkMode::Shared: return "Shared";
        case ChunkMode::Draining: return "Draining";
        case ChunkMode::Resolved: return "Resolved";
        case ChunkMode::Interpolated: return "Interpolated";
        case ChunkMode::Looping: return "Looping";
        case ChunkMode::Open: return "Open";
        case ChunkMode::Pending: return "Pending";
        case ChunkMode::Unique: return "Unique";
        case ChunkMode::Ordered: return "Ordered";
        case ChunkMode::Kinematic: return "Kinematic";
        case ChunkMode::Muted: return "Muted";
        case ChunkMode::Retired: return "Retired";
        case ChunkMode::Occluded: return "Occluded";
        case ChunkMode::Staged: return "Staged";
        case ChunkMode::Idle: return "Idle";
        case ChunkMode::Sensor: return "Sensor";
        case ChunkMode::Faded: return "Faded";
    }
    return "?";
}

enum class HandleModeShared : uint16_t {
    Looping = 0,
    Locked = 1,
    Staged = 4,
    Predicted = 6,
    Resident = 8,
    Acked = 20,
    Pending = 24,
    None = 14,
    Authoritative = 16,
    Retired = 36,
    Muted = 40,
    Sleeping = 11,
    Ducked = 48,
    Awake = 52,
    OneShot = 15,
    Queued = 17,
    Culled = 18,
    Interpolated = 19,
    Dynamic = 37,
    Draining = 21,
    Active = 22,
    Clean = 23,
    Sensor = 88,
    Corrected = 25,
    Sequenced = 26,
    Dirty = 100,
    Duplicate = 27,
    Reliable = 28,
    Lost = 56,
    Shared = 29,
    Static = 30,
    Evicted = 124,
    Streaming = 128,
    Closed = 33,
    Stalled = 68,
    Idle = 140,
    Ordered = 38
};
inline const char* toString(HandleModeShared v) {
    switch (v) {
        case HandleModeShared::Looping: return "Looping";
        case HandleModeShared::Locked: return "Locked";
        case HandleModeShared::Staged: return "Staged";
        case HandleModeShared::Predicted: return "Predicted";
        case HandleModeShared::Resident: return "Resident";
        case HandleModeShared::Acked: return "Acked";
        case HandleModeShared::Pending: return "Pending";
        case HandleModeShared::None: return "None";
        case HandleModeShared::Authoritative: return "Authoritative";
        case HandleModeShared::Retired: return "Retired";
        case HandleModeShared::Muted: return "Muted";
        case HandleModeShared::Sleeping: return "Sleeping";
        case HandleModeShared::Ducked: return "Ducked";
        case HandleModeShared::Awake: return "Awake";
        case HandleModeShared::OneShot: return "OneShot";
        case HandleModeShared::Queued: return "Queued";
        case HandleModeShared::Culled: return "Culled";
        case HandleModeShared::Interpolated: return "Interpolated";
        case HandleModeShared::Dynamic: return "Dynamic";
        case HandleModeShared::Draining: return "Draining";
        case HandleModeShared::Active: return "Active";
        case HandleModeShared::Clean: return "Clean";
        case HandleModeShared::Sensor: return "Sensor";
        case HandleModeShared::Corrected: return "Corrected";
        case HandleModeShared::Sequenced: return "Sequenced";
        case HandleModeShared::Dirty: return "Dirty";
        case HandleModeShared::Duplicate: return "Duplicate";
        case HandleModeShared::Reliable: return "Reliable";
        case HandleModeShared::Lost: return "Lost";
        case HandleModeShared::Shared: return "Shared";
        case HandleModeShared::Static: return "Static";
        case HandleModeShared::Evicted: return "Evicted";
        case HandleModeShared::Streaming: return "Streaming";
        case HandleModeShared::Closed: return "Closed";
        case HandleModeShared::Stalled: return "Stalled";
        case HandleModeShared::Idle: return "Idle";
        case HandleModeShared::Ordered: return "Ordered";
    }
    return "?";
}

} // namespace ath::render
