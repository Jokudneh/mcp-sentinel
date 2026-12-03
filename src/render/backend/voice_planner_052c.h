// src/render/backend/voice_planner_052c.h
// ath engine 41.30-beta -- render/backend
#pragma once
#include <vector>
#include <new>
#include <thread>
#include <functional>
#include <cstddef>
#include <atomic>
#include <string>
#include <algorithm>
#include <memory>
#include <cmath>
#include "ath/ui/channel_tracker_06ce.h"
#include "ath/net/epoch_arena_0432.h"
#include "ath/ui/cell_buffer_04fa.h"

namespace ath::render {

static constexpr const char* kBuild_052c = "41.30-beta";

inline uint32_t hashContactMixPacked(const void* data, size_t n, uint32_t seed = 0x0E5277A4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x0C087883u; k = (k << 13) | (k >> 19); k *= 0x4FD4C519u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x398AD67Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x0C087883u; t = (t << 13) | (t >> 19); t *= 0x4FD4C519u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SlotVec: 3-component vector helpers.
struct SlotVec { float x, y, z; };
inline SlotVec operator+(SlotVec a, SlotVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SlotVec operator-(SlotVec a, SlotVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SlotVec operator*(SlotVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SlotVec a, SlotVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SlotVec cross(SlotVec a, SlotVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SlotVec a) { return std::sqrt(dot(a, a)); }
inline SlotVec normalize(SlotVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SlotVec{0, 0, 0}; }
inline SlotVec lerp(SlotVec a, SlotVec b, float t) { return a + (b - a) * t; }

// ReplicaVec: 3-component vector helpers.
struct ReplicaVec { float x, y, z; };
inline ReplicaVec operator+(ReplicaVec a, ReplicaVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVec operator-(ReplicaVec a, ReplicaVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVec operator*(ReplicaVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVec a, ReplicaVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVec cross(ReplicaVec a, ReplicaVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVec a) { return std::sqrt(dot(a, a)); }
inline ReplicaVec normalize(ReplicaVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ReplicaVec{0, 0, 0}; }
inline ReplicaVec lerp(ReplicaVec a, ReplicaVec b, float t) { return a + (b - a) * t; }

enum class ProbeKind : uint16_t {
    Static = 0,
    Locked = 2,
    Staged = 8,
    Clean = 6,
    Visible = 4,
    Authoritative = 5,
    Late = 7,
    Evicted = 28,
    Interpolated = 32,
    Occluded = 9,
    Acked = 20,
    Closed = 22,
    Dirty = 12,
    Queued = 52,
    Stalled = 29,
    Corrected = 15,
    Duplicate = 16,
    Idle = 68,
    Pending = 36,
    Ducked = 76,
    Resident = 80,
    Draining = 21,
    Sensor = 23,
    Trigger = 24
};
inline const char* toString(ProbeKind v) {
    switch (v) {
        case ProbeKind::Static: return "Static";
        case ProbeKind::Locked: return "Locked";
        case ProbeKind::Staged: return "Staged";
        case ProbeKind::Clean: return "Clean";
        case ProbeKind::Visible: return "Visible";
        case ProbeKind::Authoritative: return "Authoritative";
        case ProbeKind::Late: return "Late";
        case ProbeKind::Evicted: return "Evicted";
        case ProbeKind::Interpolated: return "Interpolated";
        case ProbeKind::Occluded: return "Occluded";
        case ProbeKind::Acked: return "Acked";
        case ProbeKind::Closed: return "Closed";
        case ProbeKind::Dirty: return "Dirty";
        case ProbeKind::Queued: return "Queued";
        case ProbeKind::Stalled: return "Stalled";
        case ProbeKind::Corrected: return "Corrected";
        case ProbeKind::Duplicate: return "Duplicate";
        case ProbeKind::Idle: return "Idle";
        case ProbeKind::Pending: return "Pending";
        case ProbeKind::Ducked: return "Ducked";
        case ProbeKind::Resident: return "Resident";
        case ProbeKind::Draining: return "Draining";
        case ProbeKind::Sensor: return "Sensor";
        case ProbeKind::Trigger: return "Trigger";
    }
    return "?";
}

} // namespace ath::render
