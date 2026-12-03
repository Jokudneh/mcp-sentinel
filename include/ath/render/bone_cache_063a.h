// include/ath/render/bone_cache_063a.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <condition_variable>
#include <cstring>
#include <thread>
#include <vector>
#include <cstdlib>
#include <mutex>
#include <string>

namespace ath::render {

static constexpr const char* kBuild_063a = "41.30-beta";

inline uint32_t hashBatchMixStable(const void* data, size_t n, uint32_t seed = 0xAF50F38Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x4D60EF11u; k = (k << 15) | (k >> 17); k *= 0xC68BC8C3u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xCF203A98u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x4D60EF11u; t = (t << 15) | (t >> 17); t *= 0xC68BC8C3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class IslandState : uint16_t {
    Staged = 0,
    Lost = 4,
    Dirty = 2,
    Authoritative = 12,
    Open = 8,
    Draining = 5,
    Muted = 6,
    Dynamic = 14,
    Ducked = 9,
    Sleeping = 10,
    Acked = 11,
    Resident = 13,
    Trigger = 48,
    Interpolated = 15,
    Late = 56,
    Clean = 30,
    Streaming = 16,
    Corrected = 34,
    Visible = 72,
    Static = 38,
    Resolved = 40,
    Sensor = 21,
    Sequenced = 44,
    Faded = 23,
    Looping = 24,
    Queued = 50,
    Culled = 52,
    Reliable = 27
};
inline const char* toString(IslandState v) {
    switch (v) {
        case IslandState::Staged: return "Staged";
        case IslandState::Lost: return "Lost";
        case IslandState::Dirty: return "Dirty";
        case IslandState::Authoritative: return "Authoritative";
        case IslandState::Open: return "Open";
        case IslandState::Draining: return "Draining";
        case IslandState::Muted: return "Muted";
        case IslandState::Dynamic: return "Dynamic";
        case IslandState::Ducked: return "Ducked";
        case IslandState::Sleeping: return "Sleeping";
        case IslandState::Acked: return "Acked";
        case IslandState::Resident: return "Resident";
        case IslandState::Trigger: return "Trigger";
        case IslandState::Interpolated: return "Interpolated";
        case IslandState::Late: return "Late";
        case IslandState::Clean: return "Clean";
        case IslandState::Streaming: return "Streaming";
        case IslandState::Corrected: return "Corrected";
        case IslandState::Visible: return "Visible";
        case IslandState::Static: return "Static";
        case IslandState::Resolved: return "Resolved";
        case IslandState::Sensor: return "Sensor";
        case IslandState::Sequenced: return "Sequenced";
        case IslandState::Faded: return "Faded";
        case IslandState::Looping: return "Looping";
        case IslandState::Queued: return "Queued";
        case IslandState::Culled: return "Culled";
        case IslandState::Reliable: return "Reliable";
    }
    return "?";
}

} // namespace ath::render
