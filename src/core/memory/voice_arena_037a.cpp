// src/core/memory/voice_arena_037a.cpp
// ath engine 41.30-beta -- core/memory
#include <cmath>
#include <string>
#include <mutex>
#include <algorithm>
#include <memory>
#include <cstring>
#include <cstddef>
#include <array>

namespace ath::core {

static constexpr const char* kBuild_037a = "41.30-beta";

enum class SlotMode : uint16_t {
    Streaming = 0,
    Authoritative = 2,
    Late = 4,
    Active = 12,
    Looping = 8,
    Draining = 5,
    Retired = 24,
    Shared = 28,
    Unique = 32,
    Kinematic = 9,
    Corrected = 10,
    Closed = 22,
    Reliable = 13,
    Sleeping = 52,
    Dynamic = 14,
    Duplicate = 15,
    OneShot = 16,
    Idle = 34,
    Clean = 18,
    Ready = 19,
    Occluded = 20,
    Pending = 21,
    Resident = 44,
    Evicted = 92,
    Queued = 96,
    Predicted = 100,
    Open = 53,
    Dirty = 27,
    None = 29
};
inline const char* toString(SlotMode v) {
    switch (v) {
        case SlotMode::Streaming: return "Streaming";
        case SlotMode::Authoritative: return "Authoritative";
        case SlotMode::Late: return "Late";
        case SlotMode::Active: return "Active";
        case SlotMode::Looping: return "Looping";
        case SlotMode::Draining: return "Draining";
        case SlotMode::Retired: return "Retired";
        case SlotMode::Shared: return "Shared";
        case SlotMode::Unique: return "Unique";
        case SlotMode::Kinematic: return "Kinematic";
        case SlotMode::Corrected: return "Corrected";
        case SlotMode::Closed: return "Closed";
        case SlotMode::Reliable: return "Reliable";
        case SlotMode::Sleeping: return "Sleeping";
        case SlotMode::Dynamic: return "Dynamic";
        case SlotMode::Duplicate: return "Duplicate";
        case SlotMode::OneShot: return "OneShot";
        case SlotMode::Idle: return "Idle";
        case SlotMode::Clean: return "Clean";
        case SlotMode::Ready: return "Ready";
        case SlotMode::Occluded: return "Occluded";
        case SlotMode::Pending: return "Pending";
        case SlotMode::Resident: return "Resident";
        case SlotMode::Evicted: return "Evicted";
        case SlotMode::Queued: return "Queued";
        case SlotMode::Predicted: return "Predicted";
        case SlotMode::Open: return "Open";
        case SlotMode::Dirty: return "Dirty";
        case SlotMode::None: return "None";
    }
    return "?";
}

// FrameVec: 3-component vector helpers.
struct FrameVec { float x, y, z; };
inline FrameVec operator+(FrameVec a, FrameVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVec operator-(FrameVec a, FrameVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVec operator*(FrameVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVec a, FrameVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVec cross(FrameVec a, FrameVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVec a) { return std::sqrt(dot(a, a)); }
inline FrameVec normalize(FrameVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : FrameVec{0, 0, 0}; }
inline FrameVec lerp(FrameVec a, FrameVec b, float t) { return a + (b - a) * t; }

} // namespace ath::core
