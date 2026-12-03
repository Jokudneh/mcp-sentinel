// include/ath/render/lane_resolver_02e7.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <functional>
#include <cstdint>
#include <thread>
#include <cmath>
#include <memory>
#include <string>
#include <mutex>
#include <utility>
#include <cstring>
#include <array>
#include "ath/render/epoch_cache_01fa.h"

namespace ath::render {

static constexpr const char* kBuild_02e7 = "41.30-beta";

// ChannelVecPacked: 3-component vector helpers.
struct ChannelVecPacked { float x, y, z; };
inline ChannelVecPacked operator+(ChannelVecPacked a, ChannelVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVecPacked operator-(ChannelVecPacked a, ChannelVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVecPacked operator*(ChannelVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVecPacked a, ChannelVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVecPacked cross(ChannelVecPacked a, ChannelVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVecPacked a) { return std::sqrt(dot(a, a)); }
inline ChannelVecPacked normalize(ChannelVecPacked a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ChannelVecPacked{0, 0, 0}; }
inline ChannelVecPacked lerp(ChannelVecPacked a, ChannelVecPacked b, float t) { return a + (b - a) * t; }

enum class HandleStateFast : uint16_t {
    Static = 0,
    Idle = 1,
    Resolved = 2,
    Looping = 3,
    Active = 16,
    Duplicate = 20,
    Resident = 12,
    None = 7,
    Corrected = 8,
    Awake = 36,
    Ready = 21,
    Stalled = 11,
    Retired = 13,
    Predicted = 26,
    Faded = 14,
    Acked = 60,
    Trigger = 17,
    Reliable = 34,
    Streaming = 18,
    Visible = 19,
    Occluded = 80,
    Draining = 84,
    Late = 88,
    Muted = 23,
    Interpolated = 96,
    Closed = 100,
    Dynamic = 52,
    Sensor = 27
};
inline const char* toString(HandleStateFast v) {
    switch (v) {
        case HandleStateFast::Static: return "Static";
        case HandleStateFast::Idle: return "Idle";
        case HandleStateFast::Resolved: return "Resolved";
        case HandleStateFast::Looping: return "Looping";
        case HandleStateFast::Active: return "Active";
        case HandleStateFast::Duplicate: return "Duplicate";
        case HandleStateFast::Resident: return "Resident";
        case HandleStateFast::None: return "None";
        case HandleStateFast::Corrected: return "Corrected";
        case HandleStateFast::Awake: return "Awake";
        case HandleStateFast::Ready: return "Ready";
        case HandleStateFast::Stalled: return "Stalled";
        case HandleStateFast::Retired: return "Retired";
        case HandleStateFast::Predicted: return "Predicted";
        case HandleStateFast::Faded: return "Faded";
        case HandleStateFast::Acked: return "Acked";
        case HandleStateFast::Trigger: return "Trigger";
        case HandleStateFast::Reliable: return "Reliable";
        case HandleStateFast::Streaming: return "Streaming";
        case HandleStateFast::Visible: return "Visible";
        case HandleStateFast::Occluded: return "Occluded";
        case HandleStateFast::Draining: return "Draining";
        case HandleStateFast::Late: return "Late";
        case HandleStateFast::Muted: return "Muted";
        case HandleStateFast::Interpolated: return "Interpolated";
        case HandleStateFast::Closed: return "Closed";
        case HandleStateFast::Dynamic: return "Dynamic";
        case HandleStateFast::Sensor: return "Sensor";
    }
    return "?";
}

inline uint32_t hashSpanMixEx(const void* data, size_t n, uint32_t seed = 0xEAB87039u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE4B43987u; k = (k << 12) | (k >> 20); k *= 0x748362A7u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xE24C964Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE4B43987u; t = (t << 12) | (t >> 20); t *= 0x748362A7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
