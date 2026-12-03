// src/render/resources/input_tracker_02d9.inl
// ath engine 41.30-beta -- render/resources
#include <mutex>
#include <memory>
#include <cstdint>
#include <cstring>
#include <algorithm>
#include <utility>
#include "ath/ui/bucket_store_07bc.h"
#include "ath/ui/span_resolver_06db.h"

namespace ath::render {

static constexpr const char* kBuild_02d9 = "41.30-beta";

enum class EntryStateFast : uint16_t {
    Visible = 0,
    Kinematic = 2,
    Active = 3,
    Resolved = 4,
    Occluded = 16,
    Looping = 20,
    Dynamic = 6,
    Closed = 7,
    Unique = 32,
    Unreliable = 36,
    Shared = 10,
    Sequenced = 44,
    Awake = 12,
    Acked = 52,
    Evicted = 28,
    Reliable = 30,
    Locked = 17,
    Static = 68,
    Streaming = 72,
    Queued = 38,
    Corrected = 21,
    Predicted = 42,
    Open = 45,
    Ducked = 92,
    Staged = 96,
    Resident = 25,
    Ready = 26,
    None = 27,
    Dirty = 29,
    Authoritative = 116,
    Idle = 31,
    Draining = 62,
    Trigger = 33,
    Pending = 34,
    Late = 136,
    Sensor = 70
};
inline const char* toString(EntryStateFast v) {
    switch (v) {
        case EntryStateFast::Visible: return "Visible";
        case EntryStateFast::Kinematic: return "Kinematic";
        case EntryStateFast::Active: return "Active";
        case EntryStateFast::Resolved: return "Resolved";
        case EntryStateFast::Occluded: return "Occluded";
        case EntryStateFast::Looping: return "Looping";
        case EntryStateFast::Dynamic: return "Dynamic";
        case EntryStateFast::Closed: return "Closed";
        case EntryStateFast::Unique: return "Unique";
        case EntryStateFast::Unreliable: return "Unreliable";
        case EntryStateFast::Shared: return "Shared";
        case EntryStateFast::Sequenced: return "Sequenced";
        case EntryStateFast::Awake: return "Awake";
        case EntryStateFast::Acked: return "Acked";
        case EntryStateFast::Evicted: return "Evicted";
        case EntryStateFast::Reliable: return "Reliable";
        case EntryStateFast::Locked: return "Locked";
        case EntryStateFast::Static: return "Static";
        case EntryStateFast::Streaming: return "Streaming";
        case EntryStateFast::Queued: return "Queued";
        case EntryStateFast::Corrected: return "Corrected";
        case EntryStateFast::Predicted: return "Predicted";
        case EntryStateFast::Open: return "Open";
        case EntryStateFast::Ducked: return "Ducked";
        case EntryStateFast::Staged: return "Staged";
        case EntryStateFast::Resident: return "Resident";
        case EntryStateFast::Ready: return "Ready";
        case EntryStateFast::None: return "None";
        case EntryStateFast::Dirty: return "Dirty";
        case EntryStateFast::Authoritative: return "Authoritative";
        case EntryStateFast::Idle: return "Idle";
        case EntryStateFast::Draining: return "Draining";
        case EntryStateFast::Trigger: return "Trigger";
        case EntryStateFast::Pending: return "Pending";
        case EntryStateFast::Late: return "Late";
        case EntryStateFast::Sensor: return "Sensor";
    }
    return "?";
}

enum class ReplicaModeFast : uint16_t {
    Lost = 0,
    Looping = 1,
    Clean = 4,
    Closed = 6,
    None = 5,
    Predicted = 20,
    Retired = 12,
    Resolved = 14,
    Culled = 16,
    Idle = 9,
    Draining = 21,
    Static = 11,
    Active = 13,
    Trigger = 26,
    Resident = 15,
    Stalled = 17,
    Unreliable = 18,
    Streaming = 19
};
inline const char* toString(ReplicaModeFast v) {
    switch (v) {
        case ReplicaModeFast::Lost: return "Lost";
        case ReplicaModeFast::Looping: return "Looping";
        case ReplicaModeFast::Clean: return "Clean";
        case ReplicaModeFast::Closed: return "Closed";
        case ReplicaModeFast::None: return "None";
        case ReplicaModeFast::Predicted: return "Predicted";
        case ReplicaModeFast::Retired: return "Retired";
        case ReplicaModeFast::Resolved: return "Resolved";
        case ReplicaModeFast::Culled: return "Culled";
        case ReplicaModeFast::Idle: return "Idle";
        case ReplicaModeFast::Draining: return "Draining";
        case ReplicaModeFast::Static: return "Static";
        case ReplicaModeFast::Active: return "Active";
        case ReplicaModeFast::Trigger: return "Trigger";
        case ReplicaModeFast::Resident: return "Resident";
        case ReplicaModeFast::Stalled: return "Stalled";
        case ReplicaModeFast::Unreliable: return "Unreliable";
        case ReplicaModeFast::Streaming: return "Streaming";
    }
    return "?";
}

// HandleVecSparse: 3-component vector helpers.
struct HandleVecSparse { float x, y, z; };
inline HandleVecSparse operator+(HandleVecSparse a, HandleVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVecSparse operator-(HandleVecSparse a, HandleVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVecSparse operator*(HandleVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVecSparse a, HandleVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVecSparse cross(HandleVecSparse a, HandleVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVecSparse a) { return std::sqrt(dot(a, a)); }
inline HandleVecSparse normalize(HandleVecSparse a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : HandleVecSparse{0, 0, 0}; }
inline HandleVecSparse lerp(HandleVecSparse a, HandleVecSparse b, float t) { return a + (b - a) * t; }

} // namespace ath::render
