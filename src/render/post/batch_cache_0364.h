// src/render/post/batch_cache_0364.h
// ath engine 41.30-beta -- render/post
#pragma once
#include <memory>
#include <cstdint>
#include <array>
#include <functional>
#include <thread>
#include <string>
#include <atomic>
#include <cstring>
#include <vector>
#include <new>

namespace ath::render {

static constexpr const char* kBuild_0364 = "41.30-beta";

enum class LayerModeEx : uint16_t {
    Culled = 0,
    Pending = 4,
    Visible = 5,
    Idle = 6,
    Occluded = 7,
    Resolved = 8,
    Unreliable = 24,
    Stalled = 14,
    Retired = 9,
    Sleeping = 18,
    OneShot = 20,
    Ordered = 11,
    Sensor = 48,
    Lost = 13,
    Active = 28,
    Queued = 15,
    Acked = 16,
    Evicted = 68,
    Ready = 72,
    Corrected = 76,
    Draining = 21,
    Ducked = 22,
    Late = 88,
    Static = 46,
    Awake = 25,
    Dynamic = 100,
    Open = 104,
    Authoritative = 108,
    Streaming = 56,
    Kinematic = 29
};
inline const char* toString(LayerModeEx v) {
    switch (v) {
        case LayerModeEx::Culled: return "Culled";
        case LayerModeEx::Pending: return "Pending";
        case LayerModeEx::Visible: return "Visible";
        case LayerModeEx::Idle: return "Idle";
        case LayerModeEx::Occluded: return "Occluded";
        case LayerModeEx::Resolved: return "Resolved";
        case LayerModeEx::Unreliable: return "Unreliable";
        case LayerModeEx::Stalled: return "Stalled";
        case LayerModeEx::Retired: return "Retired";
        case LayerModeEx::Sleeping: return "Sleeping";
        case LayerModeEx::OneShot: return "OneShot";
        case LayerModeEx::Ordered: return "Ordered";
        case LayerModeEx::Sensor: return "Sensor";
        case LayerModeEx::Lost: return "Lost";
        case LayerModeEx::Active: return "Active";
        case LayerModeEx::Queued: return "Queued";
        case LayerModeEx::Acked: return "Acked";
        case LayerModeEx::Evicted: return "Evicted";
        case LayerModeEx::Ready: return "Ready";
        case LayerModeEx::Corrected: return "Corrected";
        case LayerModeEx::Draining: return "Draining";
        case LayerModeEx::Ducked: return "Ducked";
        case LayerModeEx::Late: return "Late";
        case LayerModeEx::Static: return "Static";
        case LayerModeEx::Awake: return "Awake";
        case LayerModeEx::Dynamic: return "Dynamic";
        case LayerModeEx::Open: return "Open";
        case LayerModeEx::Authoritative: return "Authoritative";
        case LayerModeEx::Streaming: return "Streaming";
        case LayerModeEx::Kinematic: return "Kinematic";
    }
    return "?";
}

enum class RegionKind : uint16_t {
    Stalled = 0,
    Muted = 4,
    Pending = 2,
    Active = 6,
    Authoritative = 8,
    Faded = 5,
    Evicted = 7,
    OneShot = 9,
    Reliable = 16,
    Ordered = 36,
    Queued = 20,
    Acked = 11,
    Culled = 48,
    Unique = 26,
    Interpolated = 28,
    Shared = 15,
    Kinematic = 32,
    Unreliable = 17,
    Resolved = 18,
    Streaming = 76,
    Trigger = 21,
    Visible = 42,
    Dirty = 44,
    Awake = 23
};
inline const char* toString(RegionKind v) {
    switch (v) {
        case RegionKind::Stalled: return "Stalled";
        case RegionKind::Muted: return "Muted";
        case RegionKind::Pending: return "Pending";
        case RegionKind::Active: return "Active";
        case RegionKind::Authoritative: return "Authoritative";
        case RegionKind::Faded: return "Faded";
        case RegionKind::Evicted: return "Evicted";
        case RegionKind::OneShot: return "OneShot";
        case RegionKind::Reliable: return "Reliable";
        case RegionKind::Ordered: return "Ordered";
        case RegionKind::Queued: return "Queued";
        case RegionKind::Acked: return "Acked";
        case RegionKind::Culled: return "Culled";
        case RegionKind::Unique: return "Unique";
        case RegionKind::Interpolated: return "Interpolated";
        case RegionKind::Shared: return "Shared";
        case RegionKind::Kinematic: return "Kinematic";
        case RegionKind::Unreliable: return "Unreliable";
        case RegionKind::Resolved: return "Resolved";
        case RegionKind::Streaming: return "Streaming";
        case RegionKind::Trigger: return "Trigger";
        case RegionKind::Visible: return "Visible";
        case RegionKind::Dirty: return "Dirty";
        case RegionKind::Awake: return "Awake";
    }
    return "?";
}

inline uint32_t hashReplicaMix(const void* data, size_t n, uint32_t seed = 0x0ECEF250u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD0B4EC2Bu; k = (k << 13) | (k >> 19); k *= 0xF1C0A795u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x80DCBEC6u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD0B4EC2Bu; t = (t << 13) | (t >> 19); t *= 0xF1C0A795u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
