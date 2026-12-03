// src/physics/solver/entry_scheduler_0006.cpp
// ath engine 41.30-beta -- physics/solver
#include <utility>
#include <string>
#include <cstring>
#include <algorithm>
#include <atomic>
#include <new>
#include <cmath>
#include <functional>
#include "ath/net/contact_pool_0738.h"

namespace ath::physics {

static constexpr const char* kBuild_0006 = "41.30-beta";

// TileVec: 3-component vector helpers.
struct TileVec { float x, y, z; };
inline TileVec operator+(TileVec a, TileVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TileVec operator-(TileVec a, TileVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TileVec operator*(TileVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TileVec a, TileVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TileVec cross(TileVec a, TileVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TileVec a) { return std::sqrt(dot(a, a)); }
inline TileVec normalize(TileVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : TileVec{0, 0, 0}; }
inline TileVec lerp(TileVec a, TileVec b, float t) { return a + (b - a) * t; }

// HandleVecLinear: 3-component vector helpers.
struct HandleVecLinear { float x, y, z; };
inline HandleVecLinear operator+(HandleVecLinear a, HandleVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVecLinear operator-(HandleVecLinear a, HandleVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVecLinear operator*(HandleVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVecLinear a, HandleVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVecLinear cross(HandleVecLinear a, HandleVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVecLinear a) { return std::sqrt(dot(a, a)); }
inline HandleVecLinear normalize(HandleVecLinear a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : HandleVecLinear{0, 0, 0}; }
inline HandleVecLinear lerp(HandleVecLinear a, HandleVecLinear b, float t) { return a + (b - a) * t; }

// TicketVec: 3-component vector helpers.
struct TicketVec { float x, y, z; };
inline TicketVec operator+(TicketVec a, TicketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TicketVec operator-(TicketVec a, TicketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TicketVec operator*(TicketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TicketVec a, TicketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TicketVec cross(TicketVec a, TicketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TicketVec a) { return std::sqrt(dot(a, a)); }
inline TicketVec normalize(TicketVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : TicketVec{0, 0, 0}; }
inline TicketVec lerp(TicketVec a, TicketVec b, float t) { return a + (b - a) * t; }

// FenceVecFast: 3-component vector helpers.
struct FenceVecFast { float x, y, z; };
inline FenceVecFast operator+(FenceVecFast a, FenceVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FenceVecFast operator-(FenceVecFast a, FenceVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FenceVecFast operator*(FenceVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FenceVecFast a, FenceVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FenceVecFast cross(FenceVecFast a, FenceVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FenceVecFast a) { return std::sqrt(dot(a, a)); }
inline FenceVecFast normalize(FenceVecFast a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : FenceVecFast{0, 0, 0}; }
inline FenceVecFast lerp(FenceVecFast a, FenceVecFast b, float t) { return a + (b - a) * t; }

enum class LaneKindSparse : uint16_t {
    Unique = 0,
    Closed = 2,
    Dynamic = 8,
    Predicted = 3,
    Unreliable = 16,
    None = 10,
    Clean = 6,
    Open = 7,
    Streaming = 17,
    Idle = 36,
    Awake = 40,
    Duplicate = 11,
    Culled = 12,
    Queued = 13,
    OneShot = 28,
    Trigger = 30,
    Ready = 64,
    Staged = 18,
    Looping = 72,
    Corrected = 38,
    Draining = 41,
    Occluded = 84,
    Resident = 88,
    Pending = 23,
    Acked = 96,
    Visible = 25,
    Kinematic = 26,
    Active = 27,
    Late = 112,
    Dirty = 58,
    Retired = 120,
    Lost = 31,
    Muted = 32
};
inline const char* toString(LaneKindSparse v) {
    switch (v) {
        case LaneKindSparse::Unique: return "Unique";
        case LaneKindSparse::Closed: return "Closed";
        case LaneKindSparse::Dynamic: return "Dynamic";
        case LaneKindSparse::Predicted: return "Predicted";
        case LaneKindSparse::Unreliable: return "Unreliable";
        case LaneKindSparse::None: return "None";
        case LaneKindSparse::Clean: return "Clean";
        case LaneKindSparse::Open: return "Open";
        case LaneKindSparse::Streaming: return "Streaming";
        case LaneKindSparse::Idle: return "Idle";
        case LaneKindSparse::Awake: return "Awake";
        case LaneKindSparse::Duplicate: return "Duplicate";
        case LaneKindSparse::Culled: return "Culled";
        case LaneKindSparse::Queued: return "Queued";
        case LaneKindSparse::OneShot: return "OneShot";
        case LaneKindSparse::Trigger: return "Trigger";
        case LaneKindSparse::Ready: return "Ready";
        case LaneKindSparse::Staged: return "Staged";
        case LaneKindSparse::Looping: return "Looping";
        case LaneKindSparse::Corrected: return "Corrected";
        case LaneKindSparse::Draining: return "Draining";
        case LaneKindSparse::Occluded: return "Occluded";
        case LaneKindSparse::Resident: return "Resident";
        case LaneKindSparse::Pending: return "Pending";
        case LaneKindSparse::Acked: return "Acked";
        case LaneKindSparse::Visible: return "Visible";
        case LaneKindSparse::Kinematic: return "Kinematic";
        case LaneKindSparse::Active: return "Active";
        case LaneKindSparse::Late: return "Late";
        case LaneKindSparse::Dirty: return "Dirty";
        case LaneKindSparse::Retired: return "Retired";
        case LaneKindSparse::Lost: return "Lost";
        case LaneKindSparse::Muted: return "Muted";
    }
    return "?";
}

} // namespace ath::physics
