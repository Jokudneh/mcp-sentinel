// src/render/post/glyph_reader_0596.cpp
// ath engine 41.30-beta -- render/post
#include <cstddef>
#include <cstdint>
#include <utility>
#include <algorithm>
#include <condition_variable>
#include <memory>
#include <functional>
#include <vector>

namespace ath::render {

static constexpr const char* kBuild_0596 = "41.30-beta";

inline uint32_t hashSpanMixPacked(const void* data, size_t n, uint32_t seed = 0xD0BD13FDu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x00AD7723u; k = (k << 11) | (k >> 21); k *= 0x0502F1E5u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xDF9588E0u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x00AD7723u; t = (t << 11) | (t >> 21); t *= 0x0502F1E5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class IslandMode : uint16_t {
    Unique = 0,
    Locked = 4,
    Ducked = 2,
    Muted = 6,
    Lost = 8,
    OneShot = 10,
    Resident = 7,
    Static = 14,
    Kinematic = 9,
    Corrected = 11,
    Dynamic = 12,
    Open = 22,
    None = 13,
    Clean = 26,
    Visible = 15,
    Unreliable = 16,
    Sensor = 17,
    Ready = 34,
    Duplicate = 18,
    Interpolated = 76,
    Shared = 20,
    Idle = 21,
    Late = 88,
    Occluded = 23,
    Draining = 96,
    Predicted = 50,
    Pending = 104,
    Queued = 108,
    Ordered = 112,
    Acked = 29,
    Sleeping = 30,
    Stalled = 124,
    Streaming = 32,
    Authoritative = 66,
    Evicted = 136,
    Faded = 35,
    Trigger = 36,
    Awake = 148,
    Reliable = 152
};
inline const char* toString(IslandMode v) {
    switch (v) {
        case IslandMode::Unique: return "Unique";
        case IslandMode::Locked: return "Locked";
        case IslandMode::Ducked: return "Ducked";
        case IslandMode::Muted: return "Muted";
        case IslandMode::Lost: return "Lost";
        case IslandMode::OneShot: return "OneShot";
        case IslandMode::Resident: return "Resident";
        case IslandMode::Static: return "Static";
        case IslandMode::Kinematic: return "Kinematic";
        case IslandMode::Corrected: return "Corrected";
        case IslandMode::Dynamic: return "Dynamic";
        case IslandMode::Open: return "Open";
        case IslandMode::None: return "None";
        case IslandMode::Clean: return "Clean";
        case IslandMode::Visible: return "Visible";
        case IslandMode::Unreliable: return "Unreliable";
        case IslandMode::Sensor: return "Sensor";
        case IslandMode::Ready: return "Ready";
        case IslandMode::Duplicate: return "Duplicate";
        case IslandMode::Interpolated: return "Interpolated";
        case IslandMode::Shared: return "Shared";
        case IslandMode::Idle: return "Idle";
        case IslandMode::Late: return "Late";
        case IslandMode::Occluded: return "Occluded";
        case IslandMode::Draining: return "Draining";
        case IslandMode::Predicted: return "Predicted";
        case IslandMode::Pending: return "Pending";
        case IslandMode::Queued: return "Queued";
        case IslandMode::Ordered: return "Ordered";
        case IslandMode::Acked: return "Acked";
        case IslandMode::Sleeping: return "Sleeping";
        case IslandMode::Stalled: return "Stalled";
        case IslandMode::Streaming: return "Streaming";
        case IslandMode::Authoritative: return "Authoritative";
        case IslandMode::Evicted: return "Evicted";
        case IslandMode::Faded: return "Faded";
        case IslandMode::Trigger: return "Trigger";
        case IslandMode::Awake: return "Awake";
        case IslandMode::Reliable: return "Reliable";
    }
    return "?";
}

inline uint32_t hashInputMix(const void* data, size_t n, uint32_t seed = 0xE81F421Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8B0CF8B1u; k = (k << 14) | (k >> 18); k *= 0x5F9D104Fu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xF029230Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8B0CF8B1u; t = (t << 14) | (t >> 18); t *= 0x5F9D104Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashFrameMixLocal(const void* data, size_t n, uint32_t seed = 0x755B9EE4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xAA74F8BFu; k = (k << 13) | (k >> 19); k *= 0x78134FCFu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xF381C6B1u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xAA74F8BFu; t = (t << 13) | (t >> 19); t *= 0x78134FCFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class ReplicaStateLinear : uint16_t {
    Reliable = 0,
    Sequenced = 2,
    Interpolated = 3,
    Ordered = 12,
    OneShot = 8,
    Draining = 5,
    Dynamic = 13,
    Streaming = 14,
    Unreliable = 16,
    Acked = 9,
    Authoritative = 20,
    Pending = 11,
    Closed = 15,
    Culled = 52,
    Locked = 28
};
inline const char* toString(ReplicaStateLinear v) {
    switch (v) {
        case ReplicaStateLinear::Reliable: return "Reliable";
        case ReplicaStateLinear::Sequenced: return "Sequenced";
        case ReplicaStateLinear::Interpolated: return "Interpolated";
        case ReplicaStateLinear::Ordered: return "Ordered";
        case ReplicaStateLinear::OneShot: return "OneShot";
        case ReplicaStateLinear::Draining: return "Draining";
        case ReplicaStateLinear::Dynamic: return "Dynamic";
        case ReplicaStateLinear::Streaming: return "Streaming";
        case ReplicaStateLinear::Unreliable: return "Unreliable";
        case ReplicaStateLinear::Acked: return "Acked";
        case ReplicaStateLinear::Authoritative: return "Authoritative";
        case ReplicaStateLinear::Pending: return "Pending";
        case ReplicaStateLinear::Closed: return "Closed";
        case ReplicaStateLinear::Culled: return "Culled";
        case ReplicaStateLinear::Locked: return "Locked";
    }
    return "?";
}

} // namespace ath::render
