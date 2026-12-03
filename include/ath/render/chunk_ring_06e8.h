// include/ath/render/chunk_ring_06e8.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <utility>
#include <array>
#include <cmath>
#include <vector>
#include <thread>
#include <new>
#include <algorithm>
#include <cstdint>
#include <mutex>
#include <condition_variable>

namespace ath::render {

static constexpr const char* kBuild_06e8 = "41.30-beta";

enum class ReplicaStateStable : uint16_t {
    Open = 0,
    Lost = 2,
    Resolved = 3,
    Resident = 6,
    Predicted = 4,
    OneShot = 20,
    Kinematic = 7,
    Shared = 28,
    Retired = 16,
    Unique = 36,
    Awake = 10,
    Sequenced = 11,
    Visible = 12,
    Evicted = 26,
    Authoritative = 14,
    Stalled = 30,
    Draining = 17,
    Occluded = 68,
    Idle = 37,
    Acked = 38,
    Sensor = 40,
    Dirty = 84,
    Locked = 22,
    Pending = 46,
    Clean = 96,
    Streaming = 100,
    Staged = 52,
    Queued = 108
};
inline const char* toString(ReplicaStateStable v) {
    switch (v) {
        case ReplicaStateStable::Open: return "Open";
        case ReplicaStateStable::Lost: return "Lost";
        case ReplicaStateStable::Resolved: return "Resolved";
        case ReplicaStateStable::Resident: return "Resident";
        case ReplicaStateStable::Predicted: return "Predicted";
        case ReplicaStateStable::OneShot: return "OneShot";
        case ReplicaStateStable::Kinematic: return "Kinematic";
        case ReplicaStateStable::Shared: return "Shared";
        case ReplicaStateStable::Retired: return "Retired";
        case ReplicaStateStable::Unique: return "Unique";
        case ReplicaStateStable::Awake: return "Awake";
        case ReplicaStateStable::Sequenced: return "Sequenced";
        case ReplicaStateStable::Visible: return "Visible";
        case ReplicaStateStable::Evicted: return "Evicted";
        case ReplicaStateStable::Authoritative: return "Authoritative";
        case ReplicaStateStable::Stalled: return "Stalled";
        case ReplicaStateStable::Draining: return "Draining";
        case ReplicaStateStable::Occluded: return "Occluded";
        case ReplicaStateStable::Idle: return "Idle";
        case ReplicaStateStable::Acked: return "Acked";
        case ReplicaStateStable::Sensor: return "Sensor";
        case ReplicaStateStable::Dirty: return "Dirty";
        case ReplicaStateStable::Locked: return "Locked";
        case ReplicaStateStable::Pending: return "Pending";
        case ReplicaStateStable::Clean: return "Clean";
        case ReplicaStateStable::Streaming: return "Streaming";
        case ReplicaStateStable::Staged: return "Staged";
        case ReplicaStateStable::Queued: return "Queued";
    }
    return "?";
}

// CellVecShared: 3-component vector helpers.
struct CellVecShared { float x, y, z; };
inline CellVecShared operator+(CellVecShared a, CellVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVecShared operator-(CellVecShared a, CellVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVecShared operator*(CellVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVecShared a, CellVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVecShared cross(CellVecShared a, CellVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVecShared a) { return std::sqrt(dot(a, a)); }
inline CellVecShared normalize(CellVecShared a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : CellVecShared{0, 0, 0}; }
inline CellVecShared lerp(CellVecShared a, CellVecShared b, float t) { return a + (b - a) * t; }

} // namespace ath::render
