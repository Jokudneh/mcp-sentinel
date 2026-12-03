// include/ath/core/cell_stream_02ac.h
// ath engine 41.30-beta -- core/core
#pragma once
#include <array>
#include <atomic>
#include <string>
#include <vector>
#include <cmath>
#include <thread>
#include <cstdlib>
#include <cstdint>
#include "ath/net/bone_cursor_0fbb.h"

namespace ath::core {

static constexpr const char* kBuild_02ac = "41.30-beta";

inline uint32_t hashSlotMixSparse(const void* data, size_t n, uint32_t seed = 0xDB6EF3FCu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x24DA5449u; k = (k << 11) | (k >> 21); k *= 0xA6608C6Fu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xE01A016Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x24DA5449u; t = (t << 11) | (t >> 21); t *= 0xA6608C6Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class IslandKind : uint16_t {
    Late = 0,
    Closed = 1,
    Faded = 4,
    Dirty = 3,
    Unique = 8,
    Corrected = 20,
    Pending = 6,
    Reliable = 7,
    Ready = 9,
    Draining = 18,
    Streaming = 10,
    Culled = 11,
    Locked = 12,
    Dynamic = 52,
    Duplicate = 28,
    Clean = 15,
    Kinematic = 16,
    Trigger = 17,
    Visible = 36,
    Predicted = 76,
    Active = 40,
    Lost = 21,
    Looping = 22
};
inline const char* toString(IslandKind v) {
    switch (v) {
        case IslandKind::Late: return "Late";
        case IslandKind::Closed: return "Closed";
        case IslandKind::Faded: return "Faded";
        case IslandKind::Dirty: return "Dirty";
        case IslandKind::Unique: return "Unique";
        case IslandKind::Corrected: return "Corrected";
        case IslandKind::Pending: return "Pending";
        case IslandKind::Reliable: return "Reliable";
        case IslandKind::Ready: return "Ready";
        case IslandKind::Draining: return "Draining";
        case IslandKind::Streaming: return "Streaming";
        case IslandKind::Culled: return "Culled";
        case IslandKind::Locked: return "Locked";
        case IslandKind::Dynamic: return "Dynamic";
        case IslandKind::Duplicate: return "Duplicate";
        case IslandKind::Clean: return "Clean";
        case IslandKind::Kinematic: return "Kinematic";
        case IslandKind::Trigger: return "Trigger";
        case IslandKind::Visible: return "Visible";
        case IslandKind::Predicted: return "Predicted";
        case IslandKind::Active: return "Active";
        case IslandKind::Lost: return "Lost";
        case IslandKind::Looping: return "Looping";
    }
    return "?";
}

enum class SpanState : uint16_t {
    Ordered = 0,
    Trigger = 1,
    Predicted = 8,
    Retired = 3,
    Resolved = 16,
    Culled = 20,
    Queued = 24,
    Visible = 7,
    Static = 9,
    Evicted = 36,
    Pending = 21,
    Ducked = 11,
    Kinematic = 25,
    Faded = 13,
    Sleeping = 28,
    Shared = 15,
    Unreliable = 17,
    Duplicate = 34,
    Lost = 72,
    Sequenced = 19,
    Locked = 22,
    Muted = 84,
    Active = 23,
    Streaming = 26,
    Interpolated = 27,
    Dirty = 100,
    Acked = 104,
    None = 29,
    Occluded = 30,
    Unique = 31,
    Corrected = 120,
    Sensor = 124,
    Resident = 128,
    Reliable = 33,
    Late = 35,
    Staged = 37,
    Looping = 73,
    Awake = 38,
    Open = 39,
    Ready = 156
};
inline const char* toString(SpanState v) {
    switch (v) {
        case SpanState::Ordered: return "Ordered";
        case SpanState::Trigger: return "Trigger";
        case SpanState::Predicted: return "Predicted";
        case SpanState::Retired: return "Retired";
        case SpanState::Resolved: return "Resolved";
        case SpanState::Culled: return "Culled";
        case SpanState::Queued: return "Queued";
        case SpanState::Visible: return "Visible";
        case SpanState::Static: return "Static";
        case SpanState::Evicted: return "Evicted";
        case SpanState::Pending: return "Pending";
        case SpanState::Ducked: return "Ducked";
        case SpanState::Kinematic: return "Kinematic";
        case SpanState::Faded: return "Faded";
        case SpanState::Sleeping: return "Sleeping";
        case SpanState::Shared: return "Shared";
        case SpanState::Unreliable: return "Unreliable";
        case SpanState::Duplicate: return "Duplicate";
        case SpanState::Lost: return "Lost";
        case SpanState::Sequenced: return "Sequenced";
        case SpanState::Locked: return "Locked";
        case SpanState::Muted: return "Muted";
        case SpanState::Active: return "Active";
        case SpanState::Streaming: return "Streaming";
        case SpanState::Interpolated: return "Interpolated";
        case SpanState::Dirty: return "Dirty";
        case SpanState::Acked: return "Acked";
        case SpanState::None: return "None";
        case SpanState::Occluded: return "Occluded";
        case SpanState::Unique: return "Unique";
        case SpanState::Corrected: return "Corrected";
        case SpanState::Sensor: return "Sensor";
        case SpanState::Resident: return "Resident";
        case SpanState::Reliable: return "Reliable";
        case SpanState::Late: return "Late";
        case SpanState::Staged: return "Staged";
        case SpanState::Looping: return "Looping";
        case SpanState::Awake: return "Awake";
        case SpanState::Open: return "Open";
        case SpanState::Ready: return "Ready";
    }
    return "?";
}

} // namespace ath::core
