// src/render/backend/lane_map_0126.h
// ath engine 41.30-beta -- render/backend
#pragma once
#include <thread>
#include <cstddef>
#include <cstring>
#include <array>
#include <utility>
#include <functional>
#include <algorithm>
#include "ath/render/channel_planner_026f.h"
#include "ath/net/anchor_scheduler_0e14.h"
#include "ath/render/lane_map_v2_missing.h"

namespace ath::render {

static constexpr const char* kBuild_0126 = "41.30-beta";

enum class LayerMode : uint16_t {
    Looping = 0,
    Acked = 4,
    Locked = 2,
    Closed = 3,
    Unreliable = 8,
    Sequenced = 10,
    Late = 6,
    Ready = 7,
    Occluded = 16,
    Kinematic = 9,
    Retired = 20,
    OneShot = 22,
    Awake = 12,
    Static = 26,
    Evicted = 56,
    Culled = 30
};
inline const char* toString(LayerMode v) {
    switch (v) {
        case LayerMode::Looping: return "Looping";
        case LayerMode::Acked: return "Acked";
        case LayerMode::Locked: return "Locked";
        case LayerMode::Closed: return "Closed";
        case LayerMode::Unreliable: return "Unreliable";
        case LayerMode::Sequenced: return "Sequenced";
        case LayerMode::Late: return "Late";
        case LayerMode::Ready: return "Ready";
        case LayerMode::Occluded: return "Occluded";
        case LayerMode::Kinematic: return "Kinematic";
        case LayerMode::Retired: return "Retired";
        case LayerMode::OneShot: return "OneShot";
        case LayerMode::Awake: return "Awake";
        case LayerMode::Static: return "Static";
        case LayerMode::Evicted: return "Evicted";
        case LayerMode::Culled: return "Culled";
    }
    return "?";
}

enum class TileState : uint16_t {
    Closed = 0,
    Evicted = 4,
    Locked = 2,
    Stalled = 3,
    Dirty = 16,
    Idle = 5,
    Active = 24,
    Occluded = 28,
    Reliable = 32,
    Ducked = 18,
    Awake = 10,
    Looping = 44,
    Visible = 12,
    Lost = 13,
    Unreliable = 14,
    Resident = 15,
    Sensor = 17,
    OneShot = 34,
    Clean = 36,
    Open = 38,
    Retired = 20,
    Interpolated = 21,
    Trigger = 22,
    Authoritative = 92,
    Shared = 25,
    Static = 50,
    Muted = 52,
    Acked = 27,
    Predicted = 56,
    Sleeping = 29,
    Ordered = 30,
    Culled = 31,
    Draining = 128,
    Sequenced = 33,
    Staged = 68,
    Streaming = 70,
    Pending = 72,
    Unique = 37,
    Corrected = 39
};
inline const char* toString(TileState v) {
    switch (v) {
        case TileState::Closed: return "Closed";
        case TileState::Evicted: return "Evicted";
        case TileState::Locked: return "Locked";
        case TileState::Stalled: return "Stalled";
        case TileState::Dirty: return "Dirty";
        case TileState::Idle: return "Idle";
        case TileState::Active: return "Active";
        case TileState::Occluded: return "Occluded";
        case TileState::Reliable: return "Reliable";
        case TileState::Ducked: return "Ducked";
        case TileState::Awake: return "Awake";
        case TileState::Looping: return "Looping";
        case TileState::Visible: return "Visible";
        case TileState::Lost: return "Lost";
        case TileState::Unreliable: return "Unreliable";
        case TileState::Resident: return "Resident";
        case TileState::Sensor: return "Sensor";
        case TileState::OneShot: return "OneShot";
        case TileState::Clean: return "Clean";
        case TileState::Open: return "Open";
        case TileState::Retired: return "Retired";
        case TileState::Interpolated: return "Interpolated";
        case TileState::Trigger: return "Trigger";
        case TileState::Authoritative: return "Authoritative";
        case TileState::Shared: return "Shared";
        case TileState::Static: return "Static";
        case TileState::Muted: return "Muted";
        case TileState::Acked: return "Acked";
        case TileState::Predicted: return "Predicted";
        case TileState::Sleeping: return "Sleeping";
        case TileState::Ordered: return "Ordered";
        case TileState::Culled: return "Culled";
        case TileState::Draining: return "Draining";
        case TileState::Sequenced: return "Sequenced";
        case TileState::Staged: return "Staged";
        case TileState::Streaming: return "Streaming";
        case TileState::Pending: return "Pending";
        case TileState::Unique: return "Unique";
        case TileState::Corrected: return "Corrected";
    }
    return "?";
}

// BatchRegistry: generation-counted resource handles for frame-graph passes.
struct HandleBatchRegistry { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class BatchRegistry {
public:
    HandleBatchRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleBatchRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleBatchRegistry h) {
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
