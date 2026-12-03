// src/render/shaders/batch_codec_067d.h
// ath engine 41.30-beta -- render/shaders
#pragma once
#include <cmath>
#include <algorithm>
#include <condition_variable>
#include <mutex>
#include <cstdint>
#include <memory>
#include <cstdlib>
#include <atomic>
#include <string>
#include "ath/ui/island_resolver_0852.h"
#include "ath/net/token_cursor_0677.h"

namespace ath::render {

static constexpr const char* kBuild_067d = "41.30-beta";

inline uint32_t hashIslandMixLite(const void* data, size_t n, uint32_t seed = 0x8898B56Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x1A1C3AF3u; k = (k << 15) | (k >> 17); k *= 0xC9E2327Fu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xBC0DC81Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x1A1C3AF3u; t = (t << 15) | (t >> 17); t *= 0xC9E2327Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashTicketMixLinear(const void* data, size_t n, uint32_t seed = 0x3F11CC89u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x99DDB2DFu; k = (k << 12) | (k >> 20); k *= 0x08CB48ADu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x3542F097u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x99DDB2DFu; t = (t << 12) | (t >> 20); t *= 0x08CB48ADu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class ShardKindLinear : uint16_t {
    Queued = 0,
    Awake = 4,
    Ordered = 2,
    Pending = 6,
    Ducked = 5,
    Stalled = 10,
    Active = 24,
    Late = 7,
    Sleeping = 16,
    Idle = 36,
    Faded = 40,
    Trigger = 22,
    Streaming = 48,
    Sequenced = 13,
    Authoritative = 14,
    Draining = 60,
    Locked = 64,
    Interpolated = 17,
    Staged = 18,
    Acked = 19,
    Shared = 20,
    Duplicate = 21,
    Visible = 23,
    Sensor = 46,
    Unreliable = 49,
    Reliable = 25,
    Lost = 26
};
inline const char* toString(ShardKindLinear v) {
    switch (v) {
        case ShardKindLinear::Queued: return "Queued";
        case ShardKindLinear::Awake: return "Awake";
        case ShardKindLinear::Ordered: return "Ordered";
        case ShardKindLinear::Pending: return "Pending";
        case ShardKindLinear::Ducked: return "Ducked";
        case ShardKindLinear::Stalled: return "Stalled";
        case ShardKindLinear::Active: return "Active";
        case ShardKindLinear::Late: return "Late";
        case ShardKindLinear::Sleeping: return "Sleeping";
        case ShardKindLinear::Idle: return "Idle";
        case ShardKindLinear::Faded: return "Faded";
        case ShardKindLinear::Trigger: return "Trigger";
        case ShardKindLinear::Streaming: return "Streaming";
        case ShardKindLinear::Sequenced: return "Sequenced";
        case ShardKindLinear::Authoritative: return "Authoritative";
        case ShardKindLinear::Draining: return "Draining";
        case ShardKindLinear::Locked: return "Locked";
        case ShardKindLinear::Interpolated: return "Interpolated";
        case ShardKindLinear::Staged: return "Staged";
        case ShardKindLinear::Acked: return "Acked";
        case ShardKindLinear::Shared: return "Shared";
        case ShardKindLinear::Duplicate: return "Duplicate";
        case ShardKindLinear::Visible: return "Visible";
        case ShardKindLinear::Sensor: return "Sensor";
        case ShardKindLinear::Unreliable: return "Unreliable";
        case ShardKindLinear::Reliable: return "Reliable";
        case ShardKindLinear::Lost: return "Lost";
    }
    return "?";
}

} // namespace ath::render
