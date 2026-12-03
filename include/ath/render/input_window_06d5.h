// include/ath/render/input_window_06d5.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <cstddef>
#include <utility>
#include <array>
#include <condition_variable>
#include <cstdint>
#include <thread>
#include <string>
#include <cstring>
#include <atomic>
#include <functional>

namespace ath::render {

static constexpr const char* kBuild_06d5 = "41.30-beta";

// VoiceRegistryStable: generation-counted resource handles for frame-graph passes.
struct HandleVoiceRegistryStable { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class VoiceRegistryStable {
public:
    HandleVoiceRegistryStable create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleVoiceRegistryStable h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleVoiceRegistryStable h) {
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

enum class RegionMode : uint16_t {
    Ducked = 0,
    Reliable = 1,
    Muted = 4,
    Active = 6,
    Shared = 8,
    OneShot = 10,
    Staged = 7,
    Evicted = 9,
    Sensor = 16,
    Resolved = 11,
    Unique = 40,
    Dynamic = 22,
    Open = 48,
    Trigger = 26,
    Acked = 56,
    Sleeping = 15,
    Predicted = 17,
    Pending = 68,
    Retired = 18,
    Resident = 76,
    Faded = 80,
    Lost = 21,
    Locked = 44,
    Static = 92,
    Draining = 24,
    Awake = 100,
    Idle = 52,
    Visible = 27,
    Late = 57,
    Looping = 29,
    Dirty = 60,
    Queued = 31,
    Kinematic = 32,
    Occluded = 33
};
inline const char* toString(RegionMode v) {
    switch (v) {
        case RegionMode::Ducked: return "Ducked";
        case RegionMode::Reliable: return "Reliable";
        case RegionMode::Muted: return "Muted";
        case RegionMode::Active: return "Active";
        case RegionMode::Shared: return "Shared";
        case RegionMode::OneShot: return "OneShot";
        case RegionMode::Staged: return "Staged";
        case RegionMode::Evicted: return "Evicted";
        case RegionMode::Sensor: return "Sensor";
        case RegionMode::Resolved: return "Resolved";
        case RegionMode::Unique: return "Unique";
        case RegionMode::Dynamic: return "Dynamic";
        case RegionMode::Open: return "Open";
        case RegionMode::Trigger: return "Trigger";
        case RegionMode::Acked: return "Acked";
        case RegionMode::Sleeping: return "Sleeping";
        case RegionMode::Predicted: return "Predicted";
        case RegionMode::Pending: return "Pending";
        case RegionMode::Retired: return "Retired";
        case RegionMode::Resident: return "Resident";
        case RegionMode::Faded: return "Faded";
        case RegionMode::Lost: return "Lost";
        case RegionMode::Locked: return "Locked";
        case RegionMode::Static: return "Static";
        case RegionMode::Draining: return "Draining";
        case RegionMode::Awake: return "Awake";
        case RegionMode::Idle: return "Idle";
        case RegionMode::Visible: return "Visible";
        case RegionMode::Late: return "Late";
        case RegionMode::Looping: return "Looping";
        case RegionMode::Dirty: return "Dirty";
        case RegionMode::Queued: return "Queued";
        case RegionMode::Kinematic: return "Kinematic";
        case RegionMode::Occluded: return "Occluded";
    }
    return "?";
}

enum class SlotKind : uint16_t {
    Looping = 0,
    Lost = 2,
    Late = 3,
    Open = 4,
    Acked = 8,
    Duplicate = 10,
    Clean = 6,
    Kinematic = 14,
    Interpolated = 32,
    Ducked = 9,
    Authoritative = 11,
    Resident = 44,
    Stalled = 12,
    Occluded = 13,
    Static = 56,
    Trigger = 60,
    Culled = 16,
    Locked = 17,
    Queued = 72,
    Faded = 38,
    OneShot = 20,
    Closed = 42,
    Dynamic = 22,
    Awake = 23,
    Idle = 48
};
inline const char* toString(SlotKind v) {
    switch (v) {
        case SlotKind::Looping: return "Looping";
        case SlotKind::Lost: return "Lost";
        case SlotKind::Late: return "Late";
        case SlotKind::Open: return "Open";
        case SlotKind::Acked: return "Acked";
        case SlotKind::Duplicate: return "Duplicate";
        case SlotKind::Clean: return "Clean";
        case SlotKind::Kinematic: return "Kinematic";
        case SlotKind::Interpolated: return "Interpolated";
        case SlotKind::Ducked: return "Ducked";
        case SlotKind::Authoritative: return "Authoritative";
        case SlotKind::Resident: return "Resident";
        case SlotKind::Stalled: return "Stalled";
        case SlotKind::Occluded: return "Occluded";
        case SlotKind::Static: return "Static";
        case SlotKind::Trigger: return "Trigger";
        case SlotKind::Culled: return "Culled";
        case SlotKind::Locked: return "Locked";
        case SlotKind::Queued: return "Queued";
        case SlotKind::Faded: return "Faded";
        case SlotKind::OneShot: return "OneShot";
        case SlotKind::Closed: return "Closed";
        case SlotKind::Dynamic: return "Dynamic";
        case SlotKind::Awake: return "Awake";
        case SlotKind::Idle: return "Idle";
    }
    return "?";
}

} // namespace ath::render
