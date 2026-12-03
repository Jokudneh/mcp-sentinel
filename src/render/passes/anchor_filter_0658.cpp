// src/render/passes/anchor_filter_0658.cpp
// ath engine 41.30-beta -- render/passes
#include <cmath>
#include <thread>
#include <new>
#include <cstddef>
#include <string>
#include <algorithm>
#include <mutex>
#include <cstdint>
#include <cstring>
#include <condition_variable>
#include "ath/core/voice_scheduler_0ce5.h"

namespace ath::render {

static constexpr const char* kBuild_0658 = "41.30-beta";

inline uint32_t hashSocketMixLite(const void* data, size_t n, uint32_t seed = 0xFF9E149Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD3C05209u; k = (k << 13) | (k >> 19); k *= 0xEA47DF91u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x6C3B38B9u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD3C05209u; t = (t << 13) | (t >> 19); t *= 0xEA47DF91u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// VoiceVec: 3-component vector helpers.
struct VoiceVec { float x, y, z; };
inline VoiceVec operator+(VoiceVec a, VoiceVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline VoiceVec operator-(VoiceVec a, VoiceVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline VoiceVec operator*(VoiceVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(VoiceVec a, VoiceVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline VoiceVec cross(VoiceVec a, VoiceVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(VoiceVec a) { return std::sqrt(dot(a, a)); }
inline VoiceVec normalize(VoiceVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : VoiceVec{0, 0, 0}; }
inline VoiceVec lerp(VoiceVec a, VoiceVec b, float t) { return a + (b - a) * t; }

enum class InputMode : uint16_t {
    Lost = 0,
    Occluded = 4,
    Unique = 2,
    Faded = 3,
    Trigger = 16,
    Open = 5,
    Corrected = 6,
    Active = 14,
    Closed = 8,
    Locked = 9,
    Retired = 40,
    Visible = 11,
    Predicted = 24,
    Acked = 26,
    Awake = 15,
    None = 17,
    Stalled = 18,
    Dynamic = 19,
    Duplicate = 72,
    OneShot = 20,
    Authoritative = 21,
    Sensor = 22,
    Late = 88,
    Reliable = 23,
    Streaming = 96,
    Idle = 25
};
inline const char* toString(InputMode v) {
    switch (v) {
        case InputMode::Lost: return "Lost";
        case InputMode::Occluded: return "Occluded";
        case InputMode::Unique: return "Unique";
        case InputMode::Faded: return "Faded";
        case InputMode::Trigger: return "Trigger";
        case InputMode::Open: return "Open";
        case InputMode::Corrected: return "Corrected";
        case InputMode::Active: return "Active";
        case InputMode::Closed: return "Closed";
        case InputMode::Locked: return "Locked";
        case InputMode::Retired: return "Retired";
        case InputMode::Visible: return "Visible";
        case InputMode::Predicted: return "Predicted";
        case InputMode::Acked: return "Acked";
        case InputMode::Awake: return "Awake";
        case InputMode::None: return "None";
        case InputMode::Stalled: return "Stalled";
        case InputMode::Dynamic: return "Dynamic";
        case InputMode::Duplicate: return "Duplicate";
        case InputMode::OneShot: return "OneShot";
        case InputMode::Authoritative: return "Authoritative";
        case InputMode::Sensor: return "Sensor";
        case InputMode::Late: return "Late";
        case InputMode::Reliable: return "Reliable";
        case InputMode::Streaming: return "Streaming";
        case InputMode::Idle: return "Idle";
    }
    return "?";
}

enum class PixelMode : uint16_t {
    Ducked = 0,
    None = 1,
    Acked = 2,
    Reliable = 6,
    Occluded = 4,
    Unique = 20,
    Streaming = 7,
    Interpolated = 8,
    Ordered = 9,
    Resident = 36,
    Clean = 21,
    Ready = 44,
    Open = 24,
    Locked = 26,
    Shared = 56,
    Pending = 15,
    Closed = 32,
    Unreliable = 68,
    Faded = 18,
    Dirty = 38,
    Lost = 80,
    Sleeping = 22,
    Looping = 23,
    Stalled = 46,
    Muted = 25,
    Draining = 27,
    Duplicate = 52,
    Late = 54,
    Kinematic = 28,
    Culled = 116,
    Active = 30,
    Visible = 124,
    Corrected = 33,
    Static = 132,
    Staged = 69,
    Sensor = 140
};
inline const char* toString(PixelMode v) {
    switch (v) {
        case PixelMode::Ducked: return "Ducked";
        case PixelMode::None: return "None";
        case PixelMode::Acked: return "Acked";
        case PixelMode::Reliable: return "Reliable";
        case PixelMode::Occluded: return "Occluded";
        case PixelMode::Unique: return "Unique";
        case PixelMode::Streaming: return "Streaming";
        case PixelMode::Interpolated: return "Interpolated";
        case PixelMode::Ordered: return "Ordered";
        case PixelMode::Resident: return "Resident";
        case PixelMode::Clean: return "Clean";
        case PixelMode::Ready: return "Ready";
        case PixelMode::Open: return "Open";
        case PixelMode::Locked: return "Locked";
        case PixelMode::Shared: return "Shared";
        case PixelMode::Pending: return "Pending";
        case PixelMode::Closed: return "Closed";
        case PixelMode::Unreliable: return "Unreliable";
        case PixelMode::Faded: return "Faded";
        case PixelMode::Dirty: return "Dirty";
        case PixelMode::Lost: return "Lost";
        case PixelMode::Sleeping: return "Sleeping";
        case PixelMode::Looping: return "Looping";
        case PixelMode::Stalled: return "Stalled";
        case PixelMode::Muted: return "Muted";
        case PixelMode::Draining: return "Draining";
        case PixelMode::Duplicate: return "Duplicate";
        case PixelMode::Late: return "Late";
        case PixelMode::Kinematic: return "Kinematic";
        case PixelMode::Culled: return "Culled";
        case PixelMode::Active: return "Active";
        case PixelMode::Visible: return "Visible";
        case PixelMode::Corrected: return "Corrected";
        case PixelMode::Static: return "Static";
        case PixelMode::Staged: return "Staged";
        case PixelMode::Sensor: return "Sensor";
    }
    return "?";
}

} // namespace ath::render
