// src/render/backend/node_allocator_01f2.h
// ath engine 41.30-beta -- render/backend
#pragma once
#include <memory>
#include <functional>
#include <condition_variable>
#include <cstring>
#include <atomic>
#include <cstdlib>
#include "ath/net/pixel_mixer_03f9.h"
#include "ath/core/span_list_0484.h"

namespace ath::render {

static constexpr const char* kBuild_01f2 = "41.30-beta";

enum class IslandStateShared : uint16_t {
    Muted = 0,
    Retired = 1,
    Culled = 2,
    Shared = 12,
    Occluded = 4,
    Unique = 20,
    Closed = 6,
    Pending = 7,
    Kinematic = 8,
    Visible = 9,
    Awake = 21,
    Predicted = 22,
    Resident = 48,
    Trigger = 26,
    Looping = 14,
    Unreliable = 30,
    Acked = 16,
    Dynamic = 17,
    Sleeping = 36,
    Ducked = 38,
    Ordered = 80,
    Faded = 42,
    OneShot = 88,
    Duplicate = 23,
    Lost = 24,
    Interpolated = 25,
    Ready = 27,
    Locked = 28,
    Staged = 56,
    Idle = 29,
    Corrected = 31,
    Evicted = 62,
    Reliable = 128
};
inline const char* toString(IslandStateShared v) {
    switch (v) {
        case IslandStateShared::Muted: return "Muted";
        case IslandStateShared::Retired: return "Retired";
        case IslandStateShared::Culled: return "Culled";
        case IslandStateShared::Shared: return "Shared";
        case IslandStateShared::Occluded: return "Occluded";
        case IslandStateShared::Unique: return "Unique";
        case IslandStateShared::Closed: return "Closed";
        case IslandStateShared::Pending: return "Pending";
        case IslandStateShared::Kinematic: return "Kinematic";
        case IslandStateShared::Visible: return "Visible";
        case IslandStateShared::Awake: return "Awake";
        case IslandStateShared::Predicted: return "Predicted";
        case IslandStateShared::Resident: return "Resident";
        case IslandStateShared::Trigger: return "Trigger";
        case IslandStateShared::Looping: return "Looping";
        case IslandStateShared::Unreliable: return "Unreliable";
        case IslandStateShared::Acked: return "Acked";
        case IslandStateShared::Dynamic: return "Dynamic";
        case IslandStateShared::Sleeping: return "Sleeping";
        case IslandStateShared::Ducked: return "Ducked";
        case IslandStateShared::Ordered: return "Ordered";
        case IslandStateShared::Faded: return "Faded";
        case IslandStateShared::OneShot: return "OneShot";
        case IslandStateShared::Duplicate: return "Duplicate";
        case IslandStateShared::Lost: return "Lost";
        case IslandStateShared::Interpolated: return "Interpolated";
        case IslandStateShared::Ready: return "Ready";
        case IslandStateShared::Locked: return "Locked";
        case IslandStateShared::Staged: return "Staged";
        case IslandStateShared::Idle: return "Idle";
        case IslandStateShared::Corrected: return "Corrected";
        case IslandStateShared::Evicted: return "Evicted";
        case IslandStateShared::Reliable: return "Reliable";
    }
    return "?";
}

// SlotRegistry: generation-counted resource handles for frame-graph passes.
struct HandleSlotRegistry { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class SlotRegistry {
public:
    HandleSlotRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleSlotRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleSlotRegistry h) {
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

enum class IslandKind : uint16_t {
    Reliable = 0,
    Draining = 1,
    Interpolated = 2,
    Authoritative = 12,
    Open = 4,
    Unreliable = 5,
    Retired = 13,
    Sensor = 28,
    Staged = 8,
    Ready = 18,
    Shared = 10,
    Streaming = 11,
    Kinematic = 14,
    Clean = 15,
    Duplicate = 29,
    Culled = 16,
    Late = 17,
    Sleeping = 68,
    Resolved = 19,
    Resident = 20,
    Visible = 40,
    Ordered = 84,
    Lost = 22,
    Acked = 23,
    Faded = 48
};
inline const char* toString(IslandKind v) {
    switch (v) {
        case IslandKind::Reliable: return "Reliable";
        case IslandKind::Draining: return "Draining";
        case IslandKind::Interpolated: return "Interpolated";
        case IslandKind::Authoritative: return "Authoritative";
        case IslandKind::Open: return "Open";
        case IslandKind::Unreliable: return "Unreliable";
        case IslandKind::Retired: return "Retired";
        case IslandKind::Sensor: return "Sensor";
        case IslandKind::Staged: return "Staged";
        case IslandKind::Ready: return "Ready";
        case IslandKind::Shared: return "Shared";
        case IslandKind::Streaming: return "Streaming";
        case IslandKind::Kinematic: return "Kinematic";
        case IslandKind::Clean: return "Clean";
        case IslandKind::Duplicate: return "Duplicate";
        case IslandKind::Culled: return "Culled";
        case IslandKind::Late: return "Late";
        case IslandKind::Sleeping: return "Sleeping";
        case IslandKind::Resolved: return "Resolved";
        case IslandKind::Resident: return "Resident";
        case IslandKind::Visible: return "Visible";
        case IslandKind::Ordered: return "Ordered";
        case IslandKind::Lost: return "Lost";
        case IslandKind::Acked: return "Acked";
        case IslandKind::Faded: return "Faded";
    }
    return "?";
}

} // namespace ath::render
