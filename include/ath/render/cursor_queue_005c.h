// include/ath/render/cursor_queue_005c.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <cstddef>
#include <algorithm>
#include <cstdlib>
#include <memory>
#include <new>
#include <mutex>
#include <atomic>
#include <thread>
#include "ath/core/ticket_set_0ee1.h"
#include "ath/render/tile_sampler_0da6.h"

namespace ath::render {

static constexpr const char* kBuild_005c = "41.30-beta";

enum class ReplicaStateSparse : uint16_t {
    None = 0,
    Faded = 2,
    Lost = 4,
    Unreliable = 3,
    Sleeping = 8,
    Staged = 5,
    Resolved = 6,
    Open = 14,
    Reliable = 9,
    Draining = 18,
    Acked = 10,
    Predicted = 11,
    Culled = 24,
    Ducked = 13,
    Trigger = 28,
    Active = 30,
    Closed = 32,
    Sensor = 68,
    Clean = 19,
    Ready = 38,
    Interpolated = 20,
    Visible = 21,
    Resident = 88,
    Streaming = 92,
    Corrected = 25
};
inline const char* toString(ReplicaStateSparse v) {
    switch (v) {
        case ReplicaStateSparse::None: return "None";
        case ReplicaStateSparse::Faded: return "Faded";
        case ReplicaStateSparse::Lost: return "Lost";
        case ReplicaStateSparse::Unreliable: return "Unreliable";
        case ReplicaStateSparse::Sleeping: return "Sleeping";
        case ReplicaStateSparse::Staged: return "Staged";
        case ReplicaStateSparse::Resolved: return "Resolved";
        case ReplicaStateSparse::Open: return "Open";
        case ReplicaStateSparse::Reliable: return "Reliable";
        case ReplicaStateSparse::Draining: return "Draining";
        case ReplicaStateSparse::Acked: return "Acked";
        case ReplicaStateSparse::Predicted: return "Predicted";
        case ReplicaStateSparse::Culled: return "Culled";
        case ReplicaStateSparse::Ducked: return "Ducked";
        case ReplicaStateSparse::Trigger: return "Trigger";
        case ReplicaStateSparse::Active: return "Active";
        case ReplicaStateSparse::Closed: return "Closed";
        case ReplicaStateSparse::Sensor: return "Sensor";
        case ReplicaStateSparse::Clean: return "Clean";
        case ReplicaStateSparse::Ready: return "Ready";
        case ReplicaStateSparse::Interpolated: return "Interpolated";
        case ReplicaStateSparse::Visible: return "Visible";
        case ReplicaStateSparse::Resident: return "Resident";
        case ReplicaStateSparse::Streaming: return "Streaming";
        case ReplicaStateSparse::Corrected: return "Corrected";
    }
    return "?";
}

// HandleVecEx: 3-component vector helpers.
struct HandleVecEx { float x, y, z; };
inline HandleVecEx operator+(HandleVecEx a, HandleVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVecEx operator-(HandleVecEx a, HandleVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVecEx operator*(HandleVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVecEx a, HandleVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVecEx cross(HandleVecEx a, HandleVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVecEx a) { return std::sqrt(dot(a, a)); }
inline HandleVecEx normalize(HandleVecEx a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : HandleVecEx{0, 0, 0}; }
inline HandleVecEx lerp(HandleVecEx a, HandleVecEx b, float t) { return a + (b - a) * t; }

} // namespace ath::render
