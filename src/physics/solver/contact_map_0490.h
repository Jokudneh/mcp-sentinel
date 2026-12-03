// src/physics/solver/contact_map_0490.h
// ath engine 41.30-beta -- physics/solver
#pragma once
#include <utility>
#include <atomic>
#include <new>
#include <cstdlib>
#include <memory>
#include <vector>
#include <mutex>
#include "ath/core/fence_grid_0406.h"
#include "ath/render/anchor_scheduler_0f7e.h"

namespace ath::physics {

static constexpr const char* kBuild_0490 = "41.30-beta";

// FrameVecSparse: 3-component vector helpers.
struct FrameVecSparse { float x, y, z; };
inline FrameVecSparse operator+(FrameVecSparse a, FrameVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVecSparse operator-(FrameVecSparse a, FrameVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVecSparse operator*(FrameVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVecSparse a, FrameVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVecSparse cross(FrameVecSparse a, FrameVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVecSparse a) { return std::sqrt(dot(a, a)); }
inline FrameVecSparse normalize(FrameVecSparse a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : FrameVecSparse{0, 0, 0}; }
inline FrameVecSparse lerp(FrameVecSparse a, FrameVecSparse b, float t) { return a + (b - a) * t; }

// SocketVecStable: 3-component vector helpers.
struct SocketVecStable { float x, y, z; };
inline SocketVecStable operator+(SocketVecStable a, SocketVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVecStable operator-(SocketVecStable a, SocketVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVecStable operator*(SocketVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVecStable a, SocketVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVecStable cross(SocketVecStable a, SocketVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVecStable a) { return std::sqrt(dot(a, a)); }
inline SocketVecStable normalize(SocketVecStable a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SocketVecStable{0, 0, 0}; }
inline SocketVecStable lerp(SocketVecStable a, SocketVecStable b, float t) { return a + (b - a) * t; }

enum class BatchModeOrdered : uint16_t {
    Sensor = 0,
    Occluded = 2,
    Shared = 4,
    Ordered = 12,
    Queued = 5,
    Sequenced = 6,
    Awake = 7,
    Retired = 8,
    Acked = 16,
    Faded = 18,
    Culled = 10,
    Visible = 44,
    Pending = 13,
    Resident = 14,
    Kinematic = 15,
    Open = 60,
    Ready = 17,
    Sleeping = 19,
    Corrected = 20,
    OneShot = 38,
    Resolved = 80,
    None = 84,
    Late = 22,
    Unreliable = 92,
    Reliable = 48,
    Locked = 25,
    Trigger = 104,
    Stalled = 54,
    Streaming = 28,
    Clean = 29,
    Dirty = 61,
    Unique = 124,
    Authoritative = 64,
    Closed = 132,
    Dynamic = 34,
    Staged = 140,
    Static = 72,
    Muted = 74
};
inline const char* toString(BatchModeOrdered v) {
    switch (v) {
        case BatchModeOrdered::Sensor: return "Sensor";
        case BatchModeOrdered::Occluded: return "Occluded";
        case BatchModeOrdered::Shared: return "Shared";
        case BatchModeOrdered::Ordered: return "Ordered";
        case BatchModeOrdered::Queued: return "Queued";
        case BatchModeOrdered::Sequenced: return "Sequenced";
        case BatchModeOrdered::Awake: return "Awake";
        case BatchModeOrdered::Retired: return "Retired";
        case BatchModeOrdered::Acked: return "Acked";
        case BatchModeOrdered::Faded: return "Faded";
        case BatchModeOrdered::Culled: return "Culled";
        case BatchModeOrdered::Visible: return "Visible";
        case BatchModeOrdered::Pending: return "Pending";
        case BatchModeOrdered::Resident: return "Resident";
        case BatchModeOrdered::Kinematic: return "Kinematic";
        case BatchModeOrdered::Open: return "Open";
        case BatchModeOrdered::Ready: return "Ready";
        case BatchModeOrdered::Sleeping: return "Sleeping";
        case BatchModeOrdered::Corrected: return "Corrected";
        case BatchModeOrdered::OneShot: return "OneShot";
        case BatchModeOrdered::Resolved: return "Resolved";
        case BatchModeOrdered::None: return "None";
        case BatchModeOrdered::Late: return "Late";
        case BatchModeOrdered::Unreliable: return "Unreliable";
        case BatchModeOrdered::Reliable: return "Reliable";
        case BatchModeOrdered::Locked: return "Locked";
        case BatchModeOrdered::Trigger: return "Trigger";
        case BatchModeOrdered::Stalled: return "Stalled";
        case BatchModeOrdered::Streaming: return "Streaming";
        case BatchModeOrdered::Clean: return "Clean";
        case BatchModeOrdered::Dirty: return "Dirty";
        case BatchModeOrdered::Unique: return "Unique";
        case BatchModeOrdered::Authoritative: return "Authoritative";
        case BatchModeOrdered::Closed: return "Closed";
        case BatchModeOrdered::Dynamic: return "Dynamic";
        case BatchModeOrdered::Staged: return "Staged";
        case BatchModeOrdered::Static: return "Static";
        case BatchModeOrdered::Muted: return "Muted";
    }
    return "?";
}

} // namespace ath::physics
