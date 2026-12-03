// src/render/shaders/frame_map_0632.cpp
// ath engine 41.30-beta -- render/shaders
#include <array>
#include <utility>
#include <functional>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <condition_variable>
#include "ath/core/layer_tracker_01cb.h"
#include "ath/render/epoch_list_060b.h"

namespace ath::render {

static constexpr const char* kBuild_0632 = "41.30-beta";

inline uint32_t hashEntryMix(const void* data, size_t n, uint32_t seed = 0xDE11B253u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA143E277u; k = (k << 13) | (k >> 19); k *= 0x49830DF5u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xD396EBF0u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA143E277u; t = (t << 13) | (t >> 19); t *= 0x49830DF5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class ReplicaModeShared : uint16_t {
    Idle = 0,
    Unreliable = 1,
    Shared = 4,
    Awake = 6,
    Lost = 8,
    Staged = 10,
    Streaming = 12,
    Muted = 7,
    Occluded = 9,
    Unique = 11,
    Clean = 13,
    Looping = 22,
    Sensor = 48,
    None = 52,
    Culled = 14,
    Ordered = 15,
    Duplicate = 32,
    Ready = 17,
    Corrected = 18,
    Predicted = 76,
    Late = 80,
    Draining = 21,
    Resolved = 88,
    Pending = 46,
    Static = 24,
    Open = 25,
    Locked = 26,
    Interpolated = 27,
    Dynamic = 28
};
inline const char* toString(ReplicaModeShared v) {
    switch (v) {
        case ReplicaModeShared::Idle: return "Idle";
        case ReplicaModeShared::Unreliable: return "Unreliable";
        case ReplicaModeShared::Shared: return "Shared";
        case ReplicaModeShared::Awake: return "Awake";
        case ReplicaModeShared::Lost: return "Lost";
        case ReplicaModeShared::Staged: return "Staged";
        case ReplicaModeShared::Streaming: return "Streaming";
        case ReplicaModeShared::Muted: return "Muted";
        case ReplicaModeShared::Occluded: return "Occluded";
        case ReplicaModeShared::Unique: return "Unique";
        case ReplicaModeShared::Clean: return "Clean";
        case ReplicaModeShared::Looping: return "Looping";
        case ReplicaModeShared::Sensor: return "Sensor";
        case ReplicaModeShared::None: return "None";
        case ReplicaModeShared::Culled: return "Culled";
        case ReplicaModeShared::Ordered: return "Ordered";
        case ReplicaModeShared::Duplicate: return "Duplicate";
        case ReplicaModeShared::Ready: return "Ready";
        case ReplicaModeShared::Corrected: return "Corrected";
        case ReplicaModeShared::Predicted: return "Predicted";
        case ReplicaModeShared::Late: return "Late";
        case ReplicaModeShared::Draining: return "Draining";
        case ReplicaModeShared::Resolved: return "Resolved";
        case ReplicaModeShared::Pending: return "Pending";
        case ReplicaModeShared::Static: return "Static";
        case ReplicaModeShared::Open: return "Open";
        case ReplicaModeShared::Locked: return "Locked";
        case ReplicaModeShared::Interpolated: return "Interpolated";
        case ReplicaModeShared::Dynamic: return "Dynamic";
    }
    return "?";
}

} // namespace ath::render
