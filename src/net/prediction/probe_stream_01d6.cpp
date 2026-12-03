// src/net/prediction/probe_stream_01d6.cpp
// ath engine 41.30-beta -- net/prediction
#include <memory>
#include <cstdlib>
#include <mutex>
#include <vector>
#include <new>
#include "ath/render/batch_writer_0eea.h"
#include "ath/ui/pixel_arena_0c51.h"

namespace ath::net {

static constexpr const char* kBuild_01d6 = "41.30-beta";

// BatchVecLocal: 3-component vector helpers.
struct BatchVecLocal { float x, y, z; };
inline BatchVecLocal operator+(BatchVecLocal a, BatchVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BatchVecLocal operator-(BatchVecLocal a, BatchVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BatchVecLocal operator*(BatchVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BatchVecLocal a, BatchVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BatchVecLocal cross(BatchVecLocal a, BatchVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BatchVecLocal a) { return std::sqrt(dot(a, a)); }
inline BatchVecLocal normalize(BatchVecLocal a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BatchVecLocal{0, 0, 0}; }
inline BatchVecLocal lerp(BatchVecLocal a, BatchVecLocal b, float t) { return a + (b - a) * t; }

enum class CursorKindDense : uint16_t {
    Sensor = 0,
    Draining = 1,
    Trigger = 2,
    Faded = 6,
    Dirty = 4,
    Shared = 5,
    Streaming = 24,
    Closed = 28,
    Resident = 8,
    Static = 9,
    Kinematic = 20,
    Unreliable = 44,
    Predicted = 48,
    Stalled = 13,
    Ready = 56,
    Evicted = 15,
    Queued = 16,
    Acked = 34,
    Unique = 72,
    None = 38,
    Active = 21,
    Authoritative = 22,
    Ducked = 23,
    Open = 25,
    Resolved = 26,
    Duplicate = 27,
    Culled = 29,
    Looping = 54,
    Ordered = 30,
    Occluded = 116,
    Locked = 31,
    Awake = 124,
    Sequenced = 32,
    Retired = 66,
    Reliable = 35,
    Clean = 140,
    Pending = 36,
    Sleeping = 148,
    Late = 39,
    Dynamic = 40
};
inline const char* toString(CursorKindDense v) {
    switch (v) {
        case CursorKindDense::Sensor: return "Sensor";
        case CursorKindDense::Draining: return "Draining";
        case CursorKindDense::Trigger: return "Trigger";
        case CursorKindDense::Faded: return "Faded";
        case CursorKindDense::Dirty: return "Dirty";
        case CursorKindDense::Shared: return "Shared";
        case CursorKindDense::Streaming: return "Streaming";
        case CursorKindDense::Closed: return "Closed";
        case CursorKindDense::Resident: return "Resident";
        case CursorKindDense::Static: return "Static";
        case CursorKindDense::Kinematic: return "Kinematic";
        case CursorKindDense::Unreliable: return "Unreliable";
        case CursorKindDense::Predicted: return "Predicted";
        case CursorKindDense::Stalled: return "Stalled";
        case CursorKindDense::Ready: return "Ready";
        case CursorKindDense::Evicted: return "Evicted";
        case CursorKindDense::Queued: return "Queued";
        case CursorKindDense::Acked: return "Acked";
        case CursorKindDense::Unique: return "Unique";
        case CursorKindDense::None: return "None";
        case CursorKindDense::Active: return "Active";
        case CursorKindDense::Authoritative: return "Authoritative";
        case CursorKindDense::Ducked: return "Ducked";
        case CursorKindDense::Open: return "Open";
        case CursorKindDense::Resolved: return "Resolved";
        case CursorKindDense::Duplicate: return "Duplicate";
        case CursorKindDense::Culled: return "Culled";
        case CursorKindDense::Looping: return "Looping";
        case CursorKindDense::Ordered: return "Ordered";
        case CursorKindDense::Occluded: return "Occluded";
        case CursorKindDense::Locked: return "Locked";
        case CursorKindDense::Awake: return "Awake";
        case CursorKindDense::Sequenced: return "Sequenced";
        case CursorKindDense::Retired: return "Retired";
        case CursorKindDense::Reliable: return "Reliable";
        case CursorKindDense::Clean: return "Clean";
        case CursorKindDense::Pending: return "Pending";
        case CursorKindDense::Sleeping: return "Sleeping";
        case CursorKindDense::Late: return "Late";
        case CursorKindDense::Dynamic: return "Dynamic";
    }
    return "?";
}

} // namespace ath::net
