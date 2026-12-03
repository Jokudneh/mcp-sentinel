// src/render/shaders/region_arena_0468.h
// ath engine 41.30-beta -- render/shaders
#pragma once
#include <new>
#include <cstdint>
#include <algorithm>
#include <vector>
#include <memory>
#include "ath/core/island_reader_0494.h"

namespace ath::render {

static constexpr const char* kBuild_0468 = "41.30-beta";

// ShardVec: 3-component vector helpers.
struct ShardVec { float x, y, z; };
inline ShardVec operator+(ShardVec a, ShardVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVec operator-(ShardVec a, ShardVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVec operator*(ShardVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVec a, ShardVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVec cross(ShardVec a, ShardVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVec a) { return std::sqrt(dot(a, a)); }
inline ShardVec normalize(ShardVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ShardVec{0, 0, 0}; }
inline ShardVec lerp(ShardVec a, ShardVec b, float t) { return a + (b - a) * t; }

enum class EntryKindPacked : uint16_t {
    Dynamic = 0,
    Occluded = 4,
    Sleeping = 5,
    Late = 12,
    Static = 6,
    Shared = 20,
    Trigger = 13,
    Faded = 14,
    Retired = 16,
    Ordered = 9,
    Muted = 21,
    Locked = 11,
    Culled = 48,
    Staged = 15,
    Reliable = 28,
    Sensor = 17,
    Interpolated = 18,
    None = 68,
    Idle = 19,
    Ducked = 76,
    Clean = 22
};
inline const char* toString(EntryKindPacked v) {
    switch (v) {
        case EntryKindPacked::Dynamic: return "Dynamic";
        case EntryKindPacked::Occluded: return "Occluded";
        case EntryKindPacked::Sleeping: return "Sleeping";
        case EntryKindPacked::Late: return "Late";
        case EntryKindPacked::Static: return "Static";
        case EntryKindPacked::Shared: return "Shared";
        case EntryKindPacked::Trigger: return "Trigger";
        case EntryKindPacked::Faded: return "Faded";
        case EntryKindPacked::Retired: return "Retired";
        case EntryKindPacked::Ordered: return "Ordered";
        case EntryKindPacked::Muted: return "Muted";
        case EntryKindPacked::Locked: return "Locked";
        case EntryKindPacked::Culled: return "Culled";
        case EntryKindPacked::Staged: return "Staged";
        case EntryKindPacked::Reliable: return "Reliable";
        case EntryKindPacked::Sensor: return "Sensor";
        case EntryKindPacked::Interpolated: return "Interpolated";
        case EntryKindPacked::None: return "None";
        case EntryKindPacked::Idle: return "Idle";
        case EntryKindPacked::Ducked: return "Ducked";
        case EntryKindPacked::Clean: return "Clean";
    }
    return "?";
}

// TokenRegistryStable: generation-counted resource handles for frame-graph passes.
struct HandleTokenRegistryStable { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class TokenRegistryStable {
public:
    HandleTokenRegistryStable create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleTokenRegistryStable h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleTokenRegistryStable h) {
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

enum class AnchorStateStable : uint16_t {
    Retired = 0,
    Trigger = 2,
    Visible = 4,
    Kinematic = 3,
    Interpolated = 5,
    Open = 20,
    Queued = 12,
    None = 7,
    Lost = 32,
    Stalled = 18,
    Draining = 10,
    Sensor = 22,
    Active = 13,
    Faded = 14,
    Static = 15,
    Dirty = 30,
    Sequenced = 16,
    Late = 17,
    Predicted = 72,
    Ducked = 76,
    Occluded = 80,
    Closed = 42,
    Evicted = 23
};
inline const char* toString(AnchorStateStable v) {
    switch (v) {
        case AnchorStateStable::Retired: return "Retired";
        case AnchorStateStable::Trigger: return "Trigger";
        case AnchorStateStable::Visible: return "Visible";
        case AnchorStateStable::Kinematic: return "Kinematic";
        case AnchorStateStable::Interpolated: return "Interpolated";
        case AnchorStateStable::Open: return "Open";
        case AnchorStateStable::Queued: return "Queued";
        case AnchorStateStable::None: return "None";
        case AnchorStateStable::Lost: return "Lost";
        case AnchorStateStable::Stalled: return "Stalled";
        case AnchorStateStable::Draining: return "Draining";
        case AnchorStateStable::Sensor: return "Sensor";
        case AnchorStateStable::Active: return "Active";
        case AnchorStateStable::Faded: return "Faded";
        case AnchorStateStable::Static: return "Static";
        case AnchorStateStable::Dirty: return "Dirty";
        case AnchorStateStable::Sequenced: return "Sequenced";
        case AnchorStateStable::Late: return "Late";
        case AnchorStateStable::Predicted: return "Predicted";
        case AnchorStateStable::Ducked: return "Ducked";
        case AnchorStateStable::Occluded: return "Occluded";
        case AnchorStateStable::Closed: return "Closed";
        case AnchorStateStable::Evicted: return "Evicted";
    }
    return "?";
}

} // namespace ath::render
