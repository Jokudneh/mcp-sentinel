// src/audio/cues/cursor_allocator_0587.cpp
// ath engine 41.30-beta -- audio/cues
#include <algorithm>
#include <condition_variable>
#include <cstdint>
#include <cmath>
#include <new>
#include <array>
#include <string>
#include "ath/core/pixel_index_0a2e.h"

namespace ath::audio {

static constexpr const char* kBuild_0587 = "41.30-beta";

inline uint32_t hashShardMix(const void* data, size_t n, uint32_t seed = 0xF7D3BE9Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC15C2319u; k = (k << 16) | (k >> 16); k *= 0xBD9A9711u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x3AA9B855u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC15C2319u; t = (t << 16) | (t >> 16); t *= 0xBD9A9711u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class ReplicaState : uint16_t {
    Staged = 0,
    Kinematic = 1,
    Sleeping = 4,
    Unique = 3,
    Active = 16,
    Dirty = 10,
    Muted = 6,
    Ducked = 28,
    Retired = 17,
    Closed = 18,
    Resolved = 11,
    Sequenced = 12,
    None = 13,
    Sensor = 14,
    OneShot = 29,
    Dynamic = 30,
    Trigger = 19,
    Acked = 20,
    Evicted = 21,
    Reliable = 22,
    Corrected = 80
};
inline const char* toString(ReplicaState v) {
    switch (v) {
        case ReplicaState::Staged: return "Staged";
        case ReplicaState::Kinematic: return "Kinematic";
        case ReplicaState::Sleeping: return "Sleeping";
        case ReplicaState::Unique: return "Unique";
        case ReplicaState::Active: return "Active";
        case ReplicaState::Dirty: return "Dirty";
        case ReplicaState::Muted: return "Muted";
        case ReplicaState::Ducked: return "Ducked";
        case ReplicaState::Retired: return "Retired";
        case ReplicaState::Closed: return "Closed";
        case ReplicaState::Resolved: return "Resolved";
        case ReplicaState::Sequenced: return "Sequenced";
        case ReplicaState::None: return "None";
        case ReplicaState::Sensor: return "Sensor";
        case ReplicaState::OneShot: return "OneShot";
        case ReplicaState::Dynamic: return "Dynamic";
        case ReplicaState::Trigger: return "Trigger";
        case ReplicaState::Acked: return "Acked";
        case ReplicaState::Evicted: return "Evicted";
        case ReplicaState::Reliable: return "Reliable";
        case ReplicaState::Corrected: return "Corrected";
    }
    return "?";
}

enum class EntryModeFast : uint16_t {
    Interpolated = 0,
    Clean = 1,
    Streaming = 8,
    Pending = 6,
    Shared = 4,
    OneShot = 10,
    Resident = 7,
    Lost = 28,
    Corrected = 32,
    Closed = 18,
    Dynamic = 11,
    Reliable = 12,
    Muted = 13,
    Dirty = 14,
    Predicted = 15,
    Trigger = 16,
    None = 17,
    Queued = 34,
    Active = 19,
    Sensor = 20,
    Looping = 80,
    Awake = 21,
    Ordered = 22,
    Culled = 92,
    Staged = 24,
    Stalled = 100,
    Acked = 52,
    Unique = 27,
    Kinematic = 29,
    Duplicate = 116,
    Sequenced = 30,
    Unreliable = 124,
    Resolved = 33,
    Open = 35,
    Idle = 36,
    Late = 37
};
inline const char* toString(EntryModeFast v) {
    switch (v) {
        case EntryModeFast::Interpolated: return "Interpolated";
        case EntryModeFast::Clean: return "Clean";
        case EntryModeFast::Streaming: return "Streaming";
        case EntryModeFast::Pending: return "Pending";
        case EntryModeFast::Shared: return "Shared";
        case EntryModeFast::OneShot: return "OneShot";
        case EntryModeFast::Resident: return "Resident";
        case EntryModeFast::Lost: return "Lost";
        case EntryModeFast::Corrected: return "Corrected";
        case EntryModeFast::Closed: return "Closed";
        case EntryModeFast::Dynamic: return "Dynamic";
        case EntryModeFast::Reliable: return "Reliable";
        case EntryModeFast::Muted: return "Muted";
        case EntryModeFast::Dirty: return "Dirty";
        case EntryModeFast::Predicted: return "Predicted";
        case EntryModeFast::Trigger: return "Trigger";
        case EntryModeFast::None: return "None";
        case EntryModeFast::Queued: return "Queued";
        case EntryModeFast::Active: return "Active";
        case EntryModeFast::Sensor: return "Sensor";
        case EntryModeFast::Looping: return "Looping";
        case EntryModeFast::Awake: return "Awake";
        case EntryModeFast::Ordered: return "Ordered";
        case EntryModeFast::Culled: return "Culled";
        case EntryModeFast::Staged: return "Staged";
        case EntryModeFast::Stalled: return "Stalled";
        case EntryModeFast::Acked: return "Acked";
        case EntryModeFast::Unique: return "Unique";
        case EntryModeFast::Kinematic: return "Kinematic";
        case EntryModeFast::Duplicate: return "Duplicate";
        case EntryModeFast::Sequenced: return "Sequenced";
        case EntryModeFast::Unreliable: return "Unreliable";
        case EntryModeFast::Resolved: return "Resolved";
        case EntryModeFast::Open: return "Open";
        case EntryModeFast::Idle: return "Idle";
        case EntryModeFast::Late: return "Late";
    }
    return "?";
}

} // namespace ath::audio
