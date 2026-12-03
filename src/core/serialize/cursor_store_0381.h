// src/core/serialize/cursor_store_0381.h
// ath engine 41.30-beta -- core/serialize
#pragma once
#include <new>
#include <cstring>
#include <cstdlib>
#include <cmath>
#include <condition_variable>
#include <atomic>
#include <functional>
#include <vector>
#include <array>
#include "ath/ui/voice_codec_0466.h"

namespace ath::core {

static constexpr const char* kBuild_0381 = "41.30-beta";

inline uint32_t hashProbeMix(const void* data, size_t n, uint32_t seed = 0xE78946E1u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x94C3DCB9u; k = (k << 12) | (k >> 20); k *= 0x15716389u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xE72BB19Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x94C3DCB9u; t = (t << 12) | (t >> 20); t *= 0x15716389u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashPacketMix(const void* data, size_t n, uint32_t seed = 0xA1F5B6A7u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC7E2EA13u; k = (k << 15) | (k >> 17); k *= 0xD43D9BE3u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xB494E258u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC7E2EA13u; t = (t << 15) | (t >> 17); t *= 0xD43D9BE3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class BucketMode : uint16_t {
    Sleeping = 0,
    Sequenced = 2,
    Idle = 3,
    Streaming = 4,
    Sensor = 5,
    Retired = 6,
    Pending = 24,
    Trigger = 28,
    Ducked = 16,
    Staged = 36,
    Shared = 10,
    Locked = 11,
    Reliable = 12,
    Static = 26,
    Resolved = 14,
    Ready = 15,
    Stalled = 64,
    None = 17,
    Clean = 72,
    Awake = 38,
    Unreliable = 20,
    Evicted = 21,
    Resident = 22,
    Occluded = 23,
    Draining = 25,
    Acked = 100,
    OneShot = 52,
    Interpolated = 27,
    Corrected = 112,
    Ordered = 29,
    Muted = 60,
    Open = 31
};
inline const char* toString(BucketMode v) {
    switch (v) {
        case BucketMode::Sleeping: return "Sleeping";
        case BucketMode::Sequenced: return "Sequenced";
        case BucketMode::Idle: return "Idle";
        case BucketMode::Streaming: return "Streaming";
        case BucketMode::Sensor: return "Sensor";
        case BucketMode::Retired: return "Retired";
        case BucketMode::Pending: return "Pending";
        case BucketMode::Trigger: return "Trigger";
        case BucketMode::Ducked: return "Ducked";
        case BucketMode::Staged: return "Staged";
        case BucketMode::Shared: return "Shared";
        case BucketMode::Locked: return "Locked";
        case BucketMode::Reliable: return "Reliable";
        case BucketMode::Static: return "Static";
        case BucketMode::Resolved: return "Resolved";
        case BucketMode::Ready: return "Ready";
        case BucketMode::Stalled: return "Stalled";
        case BucketMode::None: return "None";
        case BucketMode::Clean: return "Clean";
        case BucketMode::Awake: return "Awake";
        case BucketMode::Unreliable: return "Unreliable";
        case BucketMode::Evicted: return "Evicted";
        case BucketMode::Resident: return "Resident";
        case BucketMode::Occluded: return "Occluded";
        case BucketMode::Draining: return "Draining";
        case BucketMode::Acked: return "Acked";
        case BucketMode::OneShot: return "OneShot";
        case BucketMode::Interpolated: return "Interpolated";
        case BucketMode::Corrected: return "Corrected";
        case BucketMode::Ordered: return "Ordered";
        case BucketMode::Muted: return "Muted";
        case BucketMode::Open: return "Open";
    }
    return "?";
}

} // namespace ath::core
