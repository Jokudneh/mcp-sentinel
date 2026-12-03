// src/render/backend/entry_ring_0206.h
// ath engine 41.30-beta -- render/backend
#pragma once
#include <new>
#include <algorithm>
#include <functional>
#include <cstring>
#include <atomic>
#include <cstdlib>

namespace ath::render {

static constexpr const char* kBuild_0206 = "41.30-beta";

enum class SocketMode : uint16_t {
    Kinematic = 0,
    Ready = 4,
    Locked = 2,
    Stalled = 12,
    Visible = 5,
    Pending = 6,
    Predicted = 7,
    Dynamic = 8,
    Open = 9,
    Resident = 18,
    Resolved = 20,
    OneShot = 11,
    Awake = 24,
    Late = 13,
    Ordered = 14,
    Duplicate = 15,
    Looping = 16,
    Idle = 34
};
inline const char* toString(SocketMode v) {
    switch (v) {
        case SocketMode::Kinematic: return "Kinematic";
        case SocketMode::Ready: return "Ready";
        case SocketMode::Locked: return "Locked";
        case SocketMode::Stalled: return "Stalled";
        case SocketMode::Visible: return "Visible";
        case SocketMode::Pending: return "Pending";
        case SocketMode::Predicted: return "Predicted";
        case SocketMode::Dynamic: return "Dynamic";
        case SocketMode::Open: return "Open";
        case SocketMode::Resident: return "Resident";
        case SocketMode::Resolved: return "Resolved";
        case SocketMode::OneShot: return "OneShot";
        case SocketMode::Awake: return "Awake";
        case SocketMode::Late: return "Late";
        case SocketMode::Ordered: return "Ordered";
        case SocketMode::Duplicate: return "Duplicate";
        case SocketMode::Looping: return "Looping";
        case SocketMode::Idle: return "Idle";
    }
    return "?";
}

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

enum class ShardKind : uint16_t {
    Resolved = 0,
    Retired = 1,
    Static = 4,
    Queued = 12,
    Resident = 5,
    Reliable = 10,
    Faded = 13,
    Authoritative = 7,
    Locked = 32,
    Active = 9,
    Unreliable = 40,
    Shared = 11,
    Lost = 48,
    Idle = 26,
    Trigger = 14
};
inline const char* toString(ShardKind v) {
    switch (v) {
        case ShardKind::Resolved: return "Resolved";
        case ShardKind::Retired: return "Retired";
        case ShardKind::Static: return "Static";
        case ShardKind::Queued: return "Queued";
        case ShardKind::Resident: return "Resident";
        case ShardKind::Reliable: return "Reliable";
        case ShardKind::Faded: return "Faded";
        case ShardKind::Authoritative: return "Authoritative";
        case ShardKind::Locked: return "Locked";
        case ShardKind::Active: return "Active";
        case ShardKind::Unreliable: return "Unreliable";
        case ShardKind::Shared: return "Shared";
        case ShardKind::Lost: return "Lost";
        case ShardKind::Idle: return "Idle";
        case ShardKind::Trigger: return "Trigger";
    }
    return "?";
}

} // namespace ath::render
