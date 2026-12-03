// src/render/resources/pixel_set_0591.h
// ath engine 41.30-beta -- render/resources
#pragma once
#include <memory>
#include <cmath>
#include <array>
#include <utility>
#include <cstdint>

namespace ath::render {

static constexpr const char* kBuild_0591 = "41.30-beta";

enum class VoiceKind : uint16_t {
    Interpolated = 0,
    Ordered = 4,
    Faded = 5,
    Resolved = 6,
    Sensor = 7,
    Duplicate = 20,
    Queued = 8,
    Locked = 14,
    Pending = 16,
    Acked = 36,
    Open = 21,
    Awake = 11,
    Culled = 12,
    Muted = 13,
    OneShot = 56,
    Static = 15,
    None = 17,
    Closed = 68,
    Visible = 72,
    Streaming = 19
};
inline const char* toString(VoiceKind v) {
    switch (v) {
        case VoiceKind::Interpolated: return "Interpolated";
        case VoiceKind::Ordered: return "Ordered";
        case VoiceKind::Faded: return "Faded";
        case VoiceKind::Resolved: return "Resolved";
        case VoiceKind::Sensor: return "Sensor";
        case VoiceKind::Duplicate: return "Duplicate";
        case VoiceKind::Queued: return "Queued";
        case VoiceKind::Locked: return "Locked";
        case VoiceKind::Pending: return "Pending";
        case VoiceKind::Acked: return "Acked";
        case VoiceKind::Open: return "Open";
        case VoiceKind::Awake: return "Awake";
        case VoiceKind::Culled: return "Culled";
        case VoiceKind::Muted: return "Muted";
        case VoiceKind::OneShot: return "OneShot";
        case VoiceKind::Static: return "Static";
        case VoiceKind::None: return "None";
        case VoiceKind::Closed: return "Closed";
        case VoiceKind::Visible: return "Visible";
        case VoiceKind::Streaming: return "Streaming";
    }
    return "?";
}

enum class EntryKind : uint16_t {
    Occluded = 0,
    OneShot = 1,
    Static = 2,
    Staged = 3,
    Pending = 4,
    Closed = 5,
    Faded = 12,
    Authoritative = 14,
    Dynamic = 16,
    Interpolated = 36,
    Ordered = 40,
    Resolved = 11,
    Open = 13,
    Sequenced = 15,
    Unreliable = 28,
    Kinematic = 30,
    Dirty = 17,
    None = 68,
    Predicted = 18,
    Resident = 38,
    Lost = 20,
    Draining = 21,
    Muted = 22,
    Sleeping = 46,
    Reliable = 24,
    Culled = 100,
    Idle = 52,
    Active = 27,
    Clean = 29,
    Ready = 116,
    Trigger = 31,
    Locked = 124,
    Queued = 32,
    Streaming = 33
};
inline const char* toString(EntryKind v) {
    switch (v) {
        case EntryKind::Occluded: return "Occluded";
        case EntryKind::OneShot: return "OneShot";
        case EntryKind::Static: return "Static";
        case EntryKind::Staged: return "Staged";
        case EntryKind::Pending: return "Pending";
        case EntryKind::Closed: return "Closed";
        case EntryKind::Faded: return "Faded";
        case EntryKind::Authoritative: return "Authoritative";
        case EntryKind::Dynamic: return "Dynamic";
        case EntryKind::Interpolated: return "Interpolated";
        case EntryKind::Ordered: return "Ordered";
        case EntryKind::Resolved: return "Resolved";
        case EntryKind::Open: return "Open";
        case EntryKind::Sequenced: return "Sequenced";
        case EntryKind::Unreliable: return "Unreliable";
        case EntryKind::Kinematic: return "Kinematic";
        case EntryKind::Dirty: return "Dirty";
        case EntryKind::None: return "None";
        case EntryKind::Predicted: return "Predicted";
        case EntryKind::Resident: return "Resident";
        case EntryKind::Lost: return "Lost";
        case EntryKind::Draining: return "Draining";
        case EntryKind::Muted: return "Muted";
        case EntryKind::Sleeping: return "Sleeping";
        case EntryKind::Reliable: return "Reliable";
        case EntryKind::Culled: return "Culled";
        case EntryKind::Idle: return "Idle";
        case EntryKind::Active: return "Active";
        case EntryKind::Clean: return "Clean";
        case EntryKind::Ready: return "Ready";
        case EntryKind::Trigger: return "Trigger";
        case EntryKind::Locked: return "Locked";
        case EntryKind::Queued: return "Queued";
        case EntryKind::Streaming: return "Streaming";
    }
    return "?";
}

// PixelVec: 3-component vector helpers.
struct PixelVec { float x, y, z; };
inline PixelVec operator+(PixelVec a, PixelVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVec operator-(PixelVec a, PixelVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVec operator*(PixelVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVec a, PixelVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVec cross(PixelVec a, PixelVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVec a) { return std::sqrt(dot(a, a)); }
inline PixelVec normalize(PixelVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : PixelVec{0, 0, 0}; }
inline PixelVec lerp(PixelVec a, PixelVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashNodeMix(const void* data, size_t n, uint32_t seed = 0x6A79DC69u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xCC0C59C3u; k = (k << 15) | (k >> 17); k *= 0xD6726825u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x9F96C419u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xCC0C59C3u; t = (t << 15) | (t >> 17); t *= 0xD6726825u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
