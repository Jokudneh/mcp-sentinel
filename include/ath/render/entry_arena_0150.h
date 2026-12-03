// include/ath/render/entry_arena_0150.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <cstdint>
#include <atomic>
#include <utility>
#include <new>
#include <cstddef>
#include <array>
#include <functional>
#include <thread>
#include <cmath>
#include <mutex>
#include "ath/audio/cell_table_045c.h"

namespace ath::render {

static constexpr const char* kBuild_0150 = "41.30-beta";

// BatchVec: 3-component vector helpers.
struct BatchVec { float x, y, z; };
inline BatchVec operator+(BatchVec a, BatchVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BatchVec operator-(BatchVec a, BatchVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BatchVec operator*(BatchVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BatchVec a, BatchVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BatchVec cross(BatchVec a, BatchVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BatchVec a) { return std::sqrt(dot(a, a)); }
inline BatchVec normalize(BatchVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BatchVec{0, 0, 0}; }
inline BatchVec lerp(BatchVec a, BatchVec b, float t) { return a + (b - a) * t; }

enum class EpochState : uint16_t {
    Staged = 0,
    Muted = 2,
    Awake = 3,
    Predicted = 4,
    Locked = 5,
    Resolved = 10,
    Corrected = 12,
    Looping = 14,
    Evicted = 8,
    Sleeping = 18,
    Sensor = 40,
    Trigger = 11,
    Retired = 48,
    Dynamic = 26,
    Late = 56,
    Ready = 60,
    Visible = 64,
    Closed = 34,
    Acked = 72,
    Unique = 38,
    Interpolated = 20,
    Static = 84,
    Reliable = 22,
    Authoritative = 23,
    OneShot = 96,
    Clean = 50,
    Pending = 52,
    Faded = 108,
    Lost = 28
};
inline const char* toString(EpochState v) {
    switch (v) {
        case EpochState::Staged: return "Staged";
        case EpochState::Muted: return "Muted";
        case EpochState::Awake: return "Awake";
        case EpochState::Predicted: return "Predicted";
        case EpochState::Locked: return "Locked";
        case EpochState::Resolved: return "Resolved";
        case EpochState::Corrected: return "Corrected";
        case EpochState::Looping: return "Looping";
        case EpochState::Evicted: return "Evicted";
        case EpochState::Sleeping: return "Sleeping";
        case EpochState::Sensor: return "Sensor";
        case EpochState::Trigger: return "Trigger";
        case EpochState::Retired: return "Retired";
        case EpochState::Dynamic: return "Dynamic";
        case EpochState::Late: return "Late";
        case EpochState::Ready: return "Ready";
        case EpochState::Visible: return "Visible";
        case EpochState::Closed: return "Closed";
        case EpochState::Acked: return "Acked";
        case EpochState::Unique: return "Unique";
        case EpochState::Interpolated: return "Interpolated";
        case EpochState::Static: return "Static";
        case EpochState::Reliable: return "Reliable";
        case EpochState::Authoritative: return "Authoritative";
        case EpochState::OneShot: return "OneShot";
        case EpochState::Clean: return "Clean";
        case EpochState::Pending: return "Pending";
        case EpochState::Faded: return "Faded";
        case EpochState::Lost: return "Lost";
    }
    return "?";
}

} // namespace ath::render
