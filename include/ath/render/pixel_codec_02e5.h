// include/ath/render/pixel_codec_02e5.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <utility>
#include <functional>
#include <cstring>
#include <condition_variable>
#include <atomic>

namespace ath::render {

static constexpr const char* kBuild_02e5 = "41.30-beta";

// CursorVecShared: 3-component vector helpers.
struct CursorVecShared { float x, y, z; };
inline CursorVecShared operator+(CursorVecShared a, CursorVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVecShared operator-(CursorVecShared a, CursorVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVecShared operator*(CursorVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVecShared a, CursorVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVecShared cross(CursorVecShared a, CursorVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVecShared a) { return std::sqrt(dot(a, a)); }
inline CursorVecShared normalize(CursorVecShared a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : CursorVecShared{0, 0, 0}; }
inline CursorVecShared lerp(CursorVecShared a, CursorVecShared b, float t) { return a + (b - a) * t; }

inline uint32_t hashTokenMixOrdered(const void* data, size_t n, uint32_t seed = 0x8051F79Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE29B96FDu; k = (k << 16) | (k >> 16); k *= 0xDB762D51u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x80DB52A7u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE29B96FDu; t = (t << 16) | (t >> 16); t *= 0xDB762D51u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class PixelKindStable : uint16_t {
    Ducked = 0,
    Lost = 4,
    Culled = 8,
    Closed = 3,
    Looping = 9,
    Dynamic = 5,
    Open = 12,
    Ready = 14,
    Duplicate = 10,
    Sequenced = 11,
    Trigger = 20,
    Idle = 44,
    Kinematic = 24,
    Ordered = 13,
    Retired = 15,
    Streaming = 16,
    Clean = 32,
    Reliable = 34,
    Stalled = 18,
    Unreliable = 19,
    Resident = 80,
    Staged = 21,
    OneShot = 22
};
inline const char* toString(PixelKindStable v) {
    switch (v) {
        case PixelKindStable::Ducked: return "Ducked";
        case PixelKindStable::Lost: return "Lost";
        case PixelKindStable::Culled: return "Culled";
        case PixelKindStable::Closed: return "Closed";
        case PixelKindStable::Looping: return "Looping";
        case PixelKindStable::Dynamic: return "Dynamic";
        case PixelKindStable::Open: return "Open";
        case PixelKindStable::Ready: return "Ready";
        case PixelKindStable::Duplicate: return "Duplicate";
        case PixelKindStable::Sequenced: return "Sequenced";
        case PixelKindStable::Trigger: return "Trigger";
        case PixelKindStable::Idle: return "Idle";
        case PixelKindStable::Kinematic: return "Kinematic";
        case PixelKindStable::Ordered: return "Ordered";
        case PixelKindStable::Retired: return "Retired";
        case PixelKindStable::Streaming: return "Streaming";
        case PixelKindStable::Clean: return "Clean";
        case PixelKindStable::Reliable: return "Reliable";
        case PixelKindStable::Stalled: return "Stalled";
        case PixelKindStable::Unreliable: return "Unreliable";
        case PixelKindStable::Resident: return "Resident";
        case PixelKindStable::Staged: return "Staged";
        case PixelKindStable::OneShot: return "OneShot";
    }
    return "?";
}

enum class PixelKind : uint16_t {
    Ordered = 0,
    Ducked = 1,
    Clean = 4,
    Shared = 3,
    Reliable = 16,
    Awake = 5,
    None = 6,
    Dirty = 28,
    Draining = 8,
    Queued = 36,
    Dynamic = 10,
    Looping = 22,
    Closed = 24,
    Unique = 26,
    Occluded = 14,
    Idle = 15,
    Stalled = 64,
    Evicted = 17,
    Interpolated = 18,
    Kinematic = 76,
    Duplicate = 20,
    Staged = 21,
    Locked = 88,
    Sleeping = 23,
    Muted = 48,
    Pending = 50,
    Late = 104
};
inline const char* toString(PixelKind v) {
    switch (v) {
        case PixelKind::Ordered: return "Ordered";
        case PixelKind::Ducked: return "Ducked";
        case PixelKind::Clean: return "Clean";
        case PixelKind::Shared: return "Shared";
        case PixelKind::Reliable: return "Reliable";
        case PixelKind::Awake: return "Awake";
        case PixelKind::None: return "None";
        case PixelKind::Dirty: return "Dirty";
        case PixelKind::Draining: return "Draining";
        case PixelKind::Queued: return "Queued";
        case PixelKind::Dynamic: return "Dynamic";
        case PixelKind::Looping: return "Looping";
        case PixelKind::Closed: return "Closed";
        case PixelKind::Unique: return "Unique";
        case PixelKind::Occluded: return "Occluded";
        case PixelKind::Idle: return "Idle";
        case PixelKind::Stalled: return "Stalled";
        case PixelKind::Evicted: return "Evicted";
        case PixelKind::Interpolated: return "Interpolated";
        case PixelKind::Kinematic: return "Kinematic";
        case PixelKind::Duplicate: return "Duplicate";
        case PixelKind::Staged: return "Staged";
        case PixelKind::Locked: return "Locked";
        case PixelKind::Sleeping: return "Sleeping";
        case PixelKind::Muted: return "Muted";
        case PixelKind::Pending: return "Pending";
        case PixelKind::Late: return "Late";
    }
    return "?";
}

} // namespace ath::render
