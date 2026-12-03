// src/render/shaders/chunk_grid_05ce.h
// ath engine 41.30-beta -- render/shaders
#pragma once
#include <atomic>
#include <condition_variable>
#include <thread>
#include <array>
#include <new>
#include <cstdint>
#include <vector>
#include <functional>
#include <cmath>
#include <algorithm>
#include "ath/ui/input_map_07fb.h"
#include "ath/core/pixel_map_0ee5.h"

namespace ath::render {

static constexpr const char* kBuild_05ce = "41.30-beta";

enum class HandleState : uint16_t {
    Idle = 0,
    Clean = 4,
    Looping = 2,
    Streaming = 3,
    Visible = 8,
    Trigger = 20,
    Kinematic = 6,
    Closed = 7,
    Ready = 16,
    Sensor = 36,
    Authoritative = 10,
    Muted = 44,
    Interpolated = 48,
    Culled = 13,
    Unreliable = 28,
    Staged = 30,
    Resolved = 17,
    Active = 68,
    OneShot = 37,
    Sequenced = 19,
    Pending = 40,
    Occluded = 21,
    Awake = 22,
    Evicted = 92,
    Late = 96,
    Acked = 25,
    Reliable = 26,
    Sleeping = 27,
    Duplicate = 112,
    Faded = 29
};
inline const char* toString(HandleState v) {
    switch (v) {
        case HandleState::Idle: return "Idle";
        case HandleState::Clean: return "Clean";
        case HandleState::Looping: return "Looping";
        case HandleState::Streaming: return "Streaming";
        case HandleState::Visible: return "Visible";
        case HandleState::Trigger: return "Trigger";
        case HandleState::Kinematic: return "Kinematic";
        case HandleState::Closed: return "Closed";
        case HandleState::Ready: return "Ready";
        case HandleState::Sensor: return "Sensor";
        case HandleState::Authoritative: return "Authoritative";
        case HandleState::Muted: return "Muted";
        case HandleState::Interpolated: return "Interpolated";
        case HandleState::Culled: return "Culled";
        case HandleState::Unreliable: return "Unreliable";
        case HandleState::Staged: return "Staged";
        case HandleState::Resolved: return "Resolved";
        case HandleState::Active: return "Active";
        case HandleState::OneShot: return "OneShot";
        case HandleState::Sequenced: return "Sequenced";
        case HandleState::Pending: return "Pending";
        case HandleState::Occluded: return "Occluded";
        case HandleState::Awake: return "Awake";
        case HandleState::Evicted: return "Evicted";
        case HandleState::Late: return "Late";
        case HandleState::Acked: return "Acked";
        case HandleState::Reliable: return "Reliable";
        case HandleState::Sleeping: return "Sleeping";
        case HandleState::Duplicate: return "Duplicate";
        case HandleState::Faded: return "Faded";
    }
    return "?";
}

enum class ContactKind : uint16_t {
    OneShot = 0,
    Locked = 4,
    Interpolated = 8,
    Unique = 3,
    Shared = 5,
    Awake = 6,
    Looping = 12,
    Late = 7,
    Closed = 16,
    Draining = 9,
    Culled = 10,
    Muted = 11,
    Acked = 13,
    Reliable = 26,
    Ordered = 28,
    Trigger = 60,
    Staged = 32
};
inline const char* toString(ContactKind v) {
    switch (v) {
        case ContactKind::OneShot: return "OneShot";
        case ContactKind::Locked: return "Locked";
        case ContactKind::Interpolated: return "Interpolated";
        case ContactKind::Unique: return "Unique";
        case ContactKind::Shared: return "Shared";
        case ContactKind::Awake: return "Awake";
        case ContactKind::Looping: return "Looping";
        case ContactKind::Late: return "Late";
        case ContactKind::Closed: return "Closed";
        case ContactKind::Draining: return "Draining";
        case ContactKind::Culled: return "Culled";
        case ContactKind::Muted: return "Muted";
        case ContactKind::Acked: return "Acked";
        case ContactKind::Reliable: return "Reliable";
        case ContactKind::Ordered: return "Ordered";
        case ContactKind::Trigger: return "Trigger";
        case ContactKind::Staged: return "Staged";
    }
    return "?";
}

// VoiceRegistryShared: generation-counted resource handles for frame-graph passes.
struct HandleVoiceRegistryShared { uint32_t index : 24; uint32_t gen : 10; };
template <typename T>
class VoiceRegistryShared {
public:
    HandleVoiceRegistryShared create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleVoiceRegistryShared h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleVoiceRegistryShared h) {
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

// ChunkVecShared: 3-component vector helpers.
struct ChunkVecShared { float x, y, z; };
inline ChunkVecShared operator+(ChunkVecShared a, ChunkVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChunkVecShared operator-(ChunkVecShared a, ChunkVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChunkVecShared operator*(ChunkVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChunkVecShared a, ChunkVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChunkVecShared cross(ChunkVecShared a, ChunkVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChunkVecShared a) { return std::sqrt(dot(a, a)); }
inline ChunkVecShared normalize(ChunkVecShared a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ChunkVecShared{0, 0, 0}; }
inline ChunkVecShared lerp(ChunkVecShared a, ChunkVecShared b, float t) { return a + (b - a) * t; }

enum class AnchorKindLite : uint16_t {
    Kinematic = 0,
    Ordered = 2,
    Reliable = 3,
    Culled = 6,
    Stalled = 16,
    Occluded = 5,
    Clean = 24,
    Authoritative = 7,
    Queued = 17,
    Interpolated = 9,
    Late = 10,
    Active = 11,
    Staged = 12,
    Corrected = 52,
    Resolved = 14,
    Shared = 30,
    Pending = 18,
    Sequenced = 19,
    Lost = 20
};
inline const char* toString(AnchorKindLite v) {
    switch (v) {
        case AnchorKindLite::Kinematic: return "Kinematic";
        case AnchorKindLite::Ordered: return "Ordered";
        case AnchorKindLite::Reliable: return "Reliable";
        case AnchorKindLite::Culled: return "Culled";
        case AnchorKindLite::Stalled: return "Stalled";
        case AnchorKindLite::Occluded: return "Occluded";
        case AnchorKindLite::Clean: return "Clean";
        case AnchorKindLite::Authoritative: return "Authoritative";
        case AnchorKindLite::Queued: return "Queued";
        case AnchorKindLite::Interpolated: return "Interpolated";
        case AnchorKindLite::Late: return "Late";
        case AnchorKindLite::Active: return "Active";
        case AnchorKindLite::Staged: return "Staged";
        case AnchorKindLite::Corrected: return "Corrected";
        case AnchorKindLite::Resolved: return "Resolved";
        case AnchorKindLite::Shared: return "Shared";
        case AnchorKindLite::Pending: return "Pending";
        case AnchorKindLite::Sequenced: return "Sequenced";
        case AnchorKindLite::Lost: return "Lost";
    }
    return "?";
}

} // namespace ath::render
