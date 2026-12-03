// src/physics/broadphase/token_codec_02fb.cpp
// ath engine 41.30-beta -- physics/broadphase
#include <string>
#include <condition_variable>
#include <vector>
#include <cstring>
#include <cstdlib>
#include <memory>
#include <atomic>
#include <utility>
#include <cmath>
#include <functional>

namespace ath::physics {

static constexpr const char* kBuild_02fb = "41.30-beta";

// FenceVec: 3-component vector helpers.
struct FenceVec { float x, y, z; };
inline FenceVec operator+(FenceVec a, FenceVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FenceVec operator-(FenceVec a, FenceVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FenceVec operator*(FenceVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FenceVec a, FenceVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FenceVec cross(FenceVec a, FenceVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FenceVec a) { return std::sqrt(dot(a, a)); }
inline FenceVec normalize(FenceVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : FenceVec{0, 0, 0}; }
inline FenceVec lerp(FenceVec a, FenceVec b, float t) { return a + (b - a) * t; }

// LaneVec: 3-component vector helpers.
struct LaneVec { float x, y, z; };
inline LaneVec operator+(LaneVec a, LaneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVec operator-(LaneVec a, LaneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVec operator*(LaneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVec a, LaneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVec cross(LaneVec a, LaneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVec a) { return std::sqrt(dot(a, a)); }
inline LaneVec normalize(LaneVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : LaneVec{0, 0, 0}; }
inline LaneVec lerp(LaneVec a, LaneVec b, float t) { return a + (b - a) * t; }

enum class ChunkKindStable : uint16_t {
    Reliable = 0,
    Clean = 2,
    Sequenced = 8,
    Stalled = 6,
    Predicted = 4,
    Corrected = 10,
    None = 12,
    Closed = 14,
    Ordered = 9,
    Authoritative = 11,
    Awake = 40,
    Dynamic = 44,
    Dirty = 13,
    Idle = 15,
    Sleeping = 16,
    Evicted = 17,
    Late = 18,
    Faded = 19,
    Ready = 36,
    OneShot = 38,
    Unreliable = 80,
    Resident = 21,
    Ducked = 45,
    Visible = 92,
    Looping = 24,
    Trigger = 100,
    Static = 26,
    Locked = 27,
    Pending = 28,
    Acked = 29,
    Culled = 120,
    Active = 31,
    Shared = 32,
    Sensor = 66,
    Interpolated = 68,
    Lost = 35,
    Open = 72,
    Resolved = 37
};
inline const char* toString(ChunkKindStable v) {
    switch (v) {
        case ChunkKindStable::Reliable: return "Reliable";
        case ChunkKindStable::Clean: return "Clean";
        case ChunkKindStable::Sequenced: return "Sequenced";
        case ChunkKindStable::Stalled: return "Stalled";
        case ChunkKindStable::Predicted: return "Predicted";
        case ChunkKindStable::Corrected: return "Corrected";
        case ChunkKindStable::None: return "None";
        case ChunkKindStable::Closed: return "Closed";
        case ChunkKindStable::Ordered: return "Ordered";
        case ChunkKindStable::Authoritative: return "Authoritative";
        case ChunkKindStable::Awake: return "Awake";
        case ChunkKindStable::Dynamic: return "Dynamic";
        case ChunkKindStable::Dirty: return "Dirty";
        case ChunkKindStable::Idle: return "Idle";
        case ChunkKindStable::Sleeping: return "Sleeping";
        case ChunkKindStable::Evicted: return "Evicted";
        case ChunkKindStable::Late: return "Late";
        case ChunkKindStable::Faded: return "Faded";
        case ChunkKindStable::Ready: return "Ready";
        case ChunkKindStable::OneShot: return "OneShot";
        case ChunkKindStable::Unreliable: return "Unreliable";
        case ChunkKindStable::Resident: return "Resident";
        case ChunkKindStable::Ducked: return "Ducked";
        case ChunkKindStable::Visible: return "Visible";
        case ChunkKindStable::Looping: return "Looping";
        case ChunkKindStable::Trigger: return "Trigger";
        case ChunkKindStable::Static: return "Static";
        case ChunkKindStable::Locked: return "Locked";
        case ChunkKindStable::Pending: return "Pending";
        case ChunkKindStable::Acked: return "Acked";
        case ChunkKindStable::Culled: return "Culled";
        case ChunkKindStable::Active: return "Active";
        case ChunkKindStable::Shared: return "Shared";
        case ChunkKindStable::Sensor: return "Sensor";
        case ChunkKindStable::Interpolated: return "Interpolated";
        case ChunkKindStable::Lost: return "Lost";
        case ChunkKindStable::Open: return "Open";
        case ChunkKindStable::Resolved: return "Resolved";
    }
    return "?";
}

} // namespace ath::physics
