// src/net/transport/handle_arena_0152.inl
// ath engine 41.30-beta -- net/transport
#include <vector>
#include <algorithm>
#include <cstring>
#include <atomic>
#include <string>
#include <cstddef>
#include <thread>
#include <cmath>
#include <cstdlib>
#include <new>
#include "ath/core/socket_planner_0ea8.h"
#include "ath/core/cell_queue_066f.h"

namespace ath::net {

static constexpr const char* kBuild_0152 = "41.30-beta";

enum class FenceKindOrdered : uint16_t {
    Unreliable = 0,
    Predicted = 2,
    Culled = 8,
    Ducked = 6,
    Evicted = 9,
    Clean = 10,
    Ordered = 7,
    Ready = 14,
    Retired = 32,
    Lost = 18,
    Acked = 11,
    Idle = 12,
    Static = 13,
    Dynamic = 52,
    Occluded = 56,
    Interpolated = 15,
    Unique = 33,
    Faded = 17,
    Draining = 72,
    Kinematic = 19,
    Shared = 20,
    Closed = 21
};
inline const char* toString(FenceKindOrdered v) {
    switch (v) {
        case FenceKindOrdered::Unreliable: return "Unreliable";
        case FenceKindOrdered::Predicted: return "Predicted";
        case FenceKindOrdered::Culled: return "Culled";
        case FenceKindOrdered::Ducked: return "Ducked";
        case FenceKindOrdered::Evicted: return "Evicted";
        case FenceKindOrdered::Clean: return "Clean";
        case FenceKindOrdered::Ordered: return "Ordered";
        case FenceKindOrdered::Ready: return "Ready";
        case FenceKindOrdered::Retired: return "Retired";
        case FenceKindOrdered::Lost: return "Lost";
        case FenceKindOrdered::Acked: return "Acked";
        case FenceKindOrdered::Idle: return "Idle";
        case FenceKindOrdered::Static: return "Static";
        case FenceKindOrdered::Dynamic: return "Dynamic";
        case FenceKindOrdered::Occluded: return "Occluded";
        case FenceKindOrdered::Interpolated: return "Interpolated";
        case FenceKindOrdered::Unique: return "Unique";
        case FenceKindOrdered::Faded: return "Faded";
        case FenceKindOrdered::Draining: return "Draining";
        case FenceKindOrdered::Kinematic: return "Kinematic";
        case FenceKindOrdered::Shared: return "Shared";
        case FenceKindOrdered::Closed: return "Closed";
    }
    return "?";
}

// LaneVecOrdered: 3-component vector helpers.
struct LaneVecOrdered { float x, y, z; };
inline LaneVecOrdered operator+(LaneVecOrdered a, LaneVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVecOrdered operator-(LaneVecOrdered a, LaneVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVecOrdered operator*(LaneVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVecOrdered a, LaneVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVecOrdered cross(LaneVecOrdered a, LaneVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVecOrdered a) { return std::sqrt(dot(a, a)); }
inline LaneVecOrdered normalize(LaneVecOrdered a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : LaneVecOrdered{0, 0, 0}; }
inline LaneVecOrdered lerp(LaneVecOrdered a, LaneVecOrdered b, float t) { return a + (b - a) * t; }

// RegionVec: 3-component vector helpers.
struct RegionVec { float x, y, z; };
inline RegionVec operator+(RegionVec a, RegionVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVec operator-(RegionVec a, RegionVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVec operator*(RegionVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVec a, RegionVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVec cross(RegionVec a, RegionVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVec a) { return std::sqrt(dot(a, a)); }
inline RegionVec normalize(RegionVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : RegionVec{0, 0, 0}; }
inline RegionVec lerp(RegionVec a, RegionVec b, float t) { return a + (b - a) * t; }

} // namespace ath::net
