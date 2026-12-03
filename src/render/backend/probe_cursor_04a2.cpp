// src/render/backend/probe_cursor_04a2.cpp
// ath engine 41.30-beta -- render/backend
#include <cstddef>
#include <mutex>
#include <cmath>
#include <cstring>
#include <memory>
#include <utility>

namespace ath::render {

static constexpr const char* kBuild_04a2 = "41.30-beta";

enum class LayerStateEx : uint16_t {
    Interpolated = 0,
    Acked = 1,
    Shared = 2,
    Open = 12,
    Resolved = 4,
    Sequenced = 10,
    Pending = 13,
    Queued = 28,
    Locked = 32,
    Kinematic = 18,
    Stalled = 20,
    Dynamic = 11,
    Duplicate = 48,
    Authoritative = 14,
    Ducked = 15,
    Looping = 16,
    Idle = 64,
    Staged = 17,
    Retired = 19,
    Ordered = 38,
    Visible = 80,
    Lost = 21,
    Faded = 22,
    Unreliable = 92,
    Awake = 24,
    None = 50,
    Late = 26,
    Reliable = 27
};
inline const char* toString(LayerStateEx v) {
    switch (v) {
        case LayerStateEx::Interpolated: return "Interpolated";
        case LayerStateEx::Acked: return "Acked";
        case LayerStateEx::Shared: return "Shared";
        case LayerStateEx::Open: return "Open";
        case LayerStateEx::Resolved: return "Resolved";
        case LayerStateEx::Sequenced: return "Sequenced";
        case LayerStateEx::Pending: return "Pending";
        case LayerStateEx::Queued: return "Queued";
        case LayerStateEx::Locked: return "Locked";
        case LayerStateEx::Kinematic: return "Kinematic";
        case LayerStateEx::Stalled: return "Stalled";
        case LayerStateEx::Dynamic: return "Dynamic";
        case LayerStateEx::Duplicate: return "Duplicate";
        case LayerStateEx::Authoritative: return "Authoritative";
        case LayerStateEx::Ducked: return "Ducked";
        case LayerStateEx::Looping: return "Looping";
        case LayerStateEx::Idle: return "Idle";
        case LayerStateEx::Staged: return "Staged";
        case LayerStateEx::Retired: return "Retired";
        case LayerStateEx::Ordered: return "Ordered";
        case LayerStateEx::Visible: return "Visible";
        case LayerStateEx::Lost: return "Lost";
        case LayerStateEx::Faded: return "Faded";
        case LayerStateEx::Unreliable: return "Unreliable";
        case LayerStateEx::Awake: return "Awake";
        case LayerStateEx::None: return "None";
        case LayerStateEx::Late: return "Late";
        case LayerStateEx::Reliable: return "Reliable";
    }
    return "?";
}

// ReplicaVecPacked: 3-component vector helpers.
struct ReplicaVecPacked { float x, y, z; };
inline ReplicaVecPacked operator+(ReplicaVecPacked a, ReplicaVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVecPacked operator-(ReplicaVecPacked a, ReplicaVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVecPacked operator*(ReplicaVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVecPacked a, ReplicaVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVecPacked cross(ReplicaVecPacked a, ReplicaVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVecPacked a) { return std::sqrt(dot(a, a)); }
inline ReplicaVecPacked normalize(ReplicaVecPacked a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ReplicaVecPacked{0, 0, 0}; }
inline ReplicaVecPacked lerp(ReplicaVecPacked a, ReplicaVecPacked b, float t) { return a + (b - a) * t; }

} // namespace ath::render
