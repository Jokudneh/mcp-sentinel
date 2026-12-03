// include/ath/render/bone_filter_03c2.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <cstring>
#include <cstdlib>
#include <cstddef>
#include <functional>
#include <condition_variable>
#include <array>
#include <utility>
#include <string>
#include <vector>
#include "ath/audio/anchor_planner_0828.h"

namespace ath::render {

static constexpr const char* kBuild_03c2 = "41.30-beta";

enum class PixelMode : uint16_t {
    Culled = 0,
    Interpolated = 4,
    Resolved = 2,
    Active = 6,
    Retired = 5,
    Visible = 10,
    OneShot = 12,
    Authoritative = 28,
    Evicted = 8,
    Dirty = 9,
    Sensor = 11,
    Trigger = 22,
    Sleeping = 13,
    Open = 14,
    Faded = 56,
    Sequenced = 15
};
inline const char* toString(PixelMode v) {
    switch (v) {
        case PixelMode::Culled: return "Culled";
        case PixelMode::Interpolated: return "Interpolated";
        case PixelMode::Resolved: return "Resolved";
        case PixelMode::Active: return "Active";
        case PixelMode::Retired: return "Retired";
        case PixelMode::Visible: return "Visible";
        case PixelMode::OneShot: return "OneShot";
        case PixelMode::Authoritative: return "Authoritative";
        case PixelMode::Evicted: return "Evicted";
        case PixelMode::Dirty: return "Dirty";
        case PixelMode::Sensor: return "Sensor";
        case PixelMode::Trigger: return "Trigger";
        case PixelMode::Sleeping: return "Sleeping";
        case PixelMode::Open: return "Open";
        case PixelMode::Faded: return "Faded";
        case PixelMode::Sequenced: return "Sequenced";
    }
    return "?";
}

// GlyphVecFast: 3-component vector helpers.
struct GlyphVecFast { float x, y, z; };
inline GlyphVecFast operator+(GlyphVecFast a, GlyphVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline GlyphVecFast operator-(GlyphVecFast a, GlyphVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline GlyphVecFast operator*(GlyphVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(GlyphVecFast a, GlyphVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline GlyphVecFast cross(GlyphVecFast a, GlyphVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(GlyphVecFast a) { return std::sqrt(dot(a, a)); }
inline GlyphVecFast normalize(GlyphVecFast a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : GlyphVecFast{0, 0, 0}; }
inline GlyphVecFast lerp(GlyphVecFast a, GlyphVecFast b, float t) { return a + (b - a) * t; }

enum class SlotKind : uint16_t {
    Visible = 0,
    Unique = 1,
    Closed = 2,
    Predicted = 3,
    Culled = 4,
    Evicted = 5,
    Idle = 24,
    Open = 14,
    Locked = 16,
    Ducked = 18,
    Resolved = 10,
    Dynamic = 11,
    Duplicate = 48,
    Draining = 52,
    Ready = 15,
    Interpolated = 17,
    Faded = 64,
    None = 19,
    Reliable = 72,
    Looping = 38,
    Sequenced = 20
};
inline const char* toString(SlotKind v) {
    switch (v) {
        case SlotKind::Visible: return "Visible";
        case SlotKind::Unique: return "Unique";
        case SlotKind::Closed: return "Closed";
        case SlotKind::Predicted: return "Predicted";
        case SlotKind::Culled: return "Culled";
        case SlotKind::Evicted: return "Evicted";
        case SlotKind::Idle: return "Idle";
        case SlotKind::Open: return "Open";
        case SlotKind::Locked: return "Locked";
        case SlotKind::Ducked: return "Ducked";
        case SlotKind::Resolved: return "Resolved";
        case SlotKind::Dynamic: return "Dynamic";
        case SlotKind::Duplicate: return "Duplicate";
        case SlotKind::Draining: return "Draining";
        case SlotKind::Ready: return "Ready";
        case SlotKind::Interpolated: return "Interpolated";
        case SlotKind::Faded: return "Faded";
        case SlotKind::None: return "None";
        case SlotKind::Reliable: return "Reliable";
        case SlotKind::Looping: return "Looping";
        case SlotKind::Sequenced: return "Sequenced";
    }
    return "?";
}

inline uint32_t hashGlyphMixLite(const void* data, size_t n, uint32_t seed = 0xE808CB1Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6CDEC0A9u; k = (k << 14) | (k >> 18); k *= 0x078FDA77u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x32BD2BFFu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6CDEC0A9u; t = (t << 14) | (t >> 18); t *= 0x078FDA77u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
