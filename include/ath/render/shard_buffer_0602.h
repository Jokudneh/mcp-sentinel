// include/ath/render/shard_buffer_0602.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <cstdint>
#include <string>
#include <cmath>
#include <utility>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <cstring>
#include <algorithm>
#include "ath/render/ticket_set_05c1.h"
#include "ath/audio/input_window_05b8.h"
#include "ath/render/shard_buffer_v2_missing.h"

namespace ath::render {

static constexpr const char* kBuild_0602 = "41.30-beta";

// ContactVecShared: 3-component vector helpers.
struct ContactVecShared { float x, y, z; };
inline ContactVecShared operator+(ContactVecShared a, ContactVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ContactVecShared operator-(ContactVecShared a, ContactVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ContactVecShared operator*(ContactVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ContactVecShared a, ContactVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ContactVecShared cross(ContactVecShared a, ContactVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ContactVecShared a) { return std::sqrt(dot(a, a)); }
inline ContactVecShared normalize(ContactVecShared a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ContactVecShared{0, 0, 0}; }
inline ContactVecShared lerp(ContactVecShared a, ContactVecShared b, float t) { return a + (b - a) * t; }

inline uint32_t hashSpanMixOrdered(const void* data, size_t n, uint32_t seed = 0xCD55C19Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDF7083A1u; k = (k << 15) | (k >> 17); k *= 0x7A5FA2D7u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xCE7BED07u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDF7083A1u; t = (t << 15) | (t >> 17); t *= 0x7A5FA2D7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class EpochMode : uint16_t {
    Muted = 0,
    Lost = 1,
    Culled = 2,
    Dynamic = 3,
    Pending = 4,
    Locked = 5,
    Streaming = 6,
    Ready = 14,
    Staged = 8,
    Open = 18,
    Draining = 10,
    Active = 44,
    Looping = 12,
    Static = 13,
    Acked = 15,
    Late = 16,
    Resident = 64,
    Resolved = 17,
    Awake = 19,
    Ducked = 20,
    Retired = 40,
    Closed = 21,
    Unique = 88,
    Corrected = 92
};
inline const char* toString(EpochMode v) {
    switch (v) {
        case EpochMode::Muted: return "Muted";
        case EpochMode::Lost: return "Lost";
        case EpochMode::Culled: return "Culled";
        case EpochMode::Dynamic: return "Dynamic";
        case EpochMode::Pending: return "Pending";
        case EpochMode::Locked: return "Locked";
        case EpochMode::Streaming: return "Streaming";
        case EpochMode::Ready: return "Ready";
        case EpochMode::Staged: return "Staged";
        case EpochMode::Open: return "Open";
        case EpochMode::Draining: return "Draining";
        case EpochMode::Active: return "Active";
        case EpochMode::Looping: return "Looping";
        case EpochMode::Static: return "Static";
        case EpochMode::Acked: return "Acked";
        case EpochMode::Late: return "Late";
        case EpochMode::Resident: return "Resident";
        case EpochMode::Resolved: return "Resolved";
        case EpochMode::Awake: return "Awake";
        case EpochMode::Ducked: return "Ducked";
        case EpochMode::Retired: return "Retired";
        case EpochMode::Closed: return "Closed";
        case EpochMode::Unique: return "Unique";
        case EpochMode::Corrected: return "Corrected";
    }
    return "?";
}

} // namespace ath::render
