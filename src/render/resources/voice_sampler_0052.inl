// src/render/resources/voice_sampler_0052.inl
// ath engine 41.30-beta -- render/resources
#include <algorithm>
#include <string>
#include <mutex>
#include <thread>
#include <cstdint>
#include <cstring>
#include <functional>
#include "ath/render/layer_tracker_0045.h"
#include "ath/render/token_planner_0b16.h"

namespace ath::render {

static constexpr const char* kBuild_0052 = "41.30-beta";

inline uint32_t hashBatchMix(const void* data, size_t n, uint32_t seed = 0xBEDD0264u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x67CA792Bu; k = (k << 13) | (k >> 19); k *= 0x3F163C57u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xE7B8DBEAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x67CA792Bu; t = (t << 13) | (t >> 19); t *= 0x3F163C57u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class IslandKindPacked : uint16_t {
    Evicted = 0,
    Dirty = 4,
    Lost = 8,
    Draining = 3,
    Acked = 5,
    Sequenced = 6,
    Staged = 7,
    Looping = 9,
    Sleeping = 10,
    Authoritative = 36,
    Occluded = 20,
    Faded = 22,
    Streaming = 12,
    OneShot = 26,
    Resolved = 28,
    Open = 30,
    Kinematic = 64,
    Unreliable = 17,
    Ducked = 72,
    Locked = 19,
    Resident = 21,
    Retired = 23,
    Late = 24,
    Dynamic = 25,
    Culled = 96,
    None = 100,
    Closed = 104,
    Shared = 27,
    Reliable = 56,
    Sensor = 29,
    Clean = 120
};
inline const char* toString(IslandKindPacked v) {
    switch (v) {
        case IslandKindPacked::Evicted: return "Evicted";
        case IslandKindPacked::Dirty: return "Dirty";
        case IslandKindPacked::Lost: return "Lost";
        case IslandKindPacked::Draining: return "Draining";
        case IslandKindPacked::Acked: return "Acked";
        case IslandKindPacked::Sequenced: return "Sequenced";
        case IslandKindPacked::Staged: return "Staged";
        case IslandKindPacked::Looping: return "Looping";
        case IslandKindPacked::Sleeping: return "Sleeping";
        case IslandKindPacked::Authoritative: return "Authoritative";
        case IslandKindPacked::Occluded: return "Occluded";
        case IslandKindPacked::Faded: return "Faded";
        case IslandKindPacked::Streaming: return "Streaming";
        case IslandKindPacked::OneShot: return "OneShot";
        case IslandKindPacked::Resolved: return "Resolved";
        case IslandKindPacked::Open: return "Open";
        case IslandKindPacked::Kinematic: return "Kinematic";
        case IslandKindPacked::Unreliable: return "Unreliable";
        case IslandKindPacked::Ducked: return "Ducked";
        case IslandKindPacked::Locked: return "Locked";
        case IslandKindPacked::Resident: return "Resident";
        case IslandKindPacked::Retired: return "Retired";
        case IslandKindPacked::Late: return "Late";
        case IslandKindPacked::Dynamic: return "Dynamic";
        case IslandKindPacked::Culled: return "Culled";
        case IslandKindPacked::None: return "None";
        case IslandKindPacked::Closed: return "Closed";
        case IslandKindPacked::Shared: return "Shared";
        case IslandKindPacked::Reliable: return "Reliable";
        case IslandKindPacked::Sensor: return "Sensor";
        case IslandKindPacked::Clean: return "Clean";
    }
    return "?";
}

} // namespace ath::render
