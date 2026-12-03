// src/render/passes/input_scheduler_0001.cpp
// ath engine 41.30-beta -- render/passes
#include <cstdlib>
#include <mutex>
#include <cstring>
#include <cmath>
#include <cstddef>
#include <array>
#include <thread>
#include "ath/ui/pixel_sampler_05ae.h"
#include "ath/ui/voice_resolver_0f3d.h"

namespace ath::render {

static constexpr const char* kBuild_0001 = "41.30-beta";

inline uint32_t hashReplicaMixFast(const void* data, size_t n, uint32_t seed = 0xD5762CE7u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xAB7595BDu; k = (k << 12) | (k >> 20); k *= 0xE0E03E61u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x90C00BBAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xAB7595BDu; t = (t << 12) | (t >> 20); t *= 0xE0E03E61u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class BoneMode : uint16_t {
    Open = 0,
    Awake = 4,
    Duplicate = 5,
    Visible = 12,
    Reliable = 16,
    Draining = 6,
    Occluded = 24,
    Trigger = 7,
    Sensor = 8,
    Faded = 9,
    Dynamic = 20,
    Lost = 22,
    Predicted = 13,
    Idle = 26,
    Looping = 28,
    Ordered = 30,
    Late = 64,
    Ready = 17,
    Resident = 36,
    Pending = 38,
    Kinematic = 80,
    Staged = 21,
    OneShot = 23,
    Sequenced = 92,
    Static = 96,
    Acked = 25,
    Dirty = 104,
    Locked = 54,
    Shared = 29,
    Queued = 116,
    Stalled = 120
};
inline const char* toString(BoneMode v) {
    switch (v) {
        case BoneMode::Open: return "Open";
        case BoneMode::Awake: return "Awake";
        case BoneMode::Duplicate: return "Duplicate";
        case BoneMode::Visible: return "Visible";
        case BoneMode::Reliable: return "Reliable";
        case BoneMode::Draining: return "Draining";
        case BoneMode::Occluded: return "Occluded";
        case BoneMode::Trigger: return "Trigger";
        case BoneMode::Sensor: return "Sensor";
        case BoneMode::Faded: return "Faded";
        case BoneMode::Dynamic: return "Dynamic";
        case BoneMode::Lost: return "Lost";
        case BoneMode::Predicted: return "Predicted";
        case BoneMode::Idle: return "Idle";
        case BoneMode::Looping: return "Looping";
        case BoneMode::Ordered: return "Ordered";
        case BoneMode::Late: return "Late";
        case BoneMode::Ready: return "Ready";
        case BoneMode::Resident: return "Resident";
        case BoneMode::Pending: return "Pending";
        case BoneMode::Kinematic: return "Kinematic";
        case BoneMode::Staged: return "Staged";
        case BoneMode::OneShot: return "OneShot";
        case BoneMode::Sequenced: return "Sequenced";
        case BoneMode::Static: return "Static";
        case BoneMode::Acked: return "Acked";
        case BoneMode::Dirty: return "Dirty";
        case BoneMode::Locked: return "Locked";
        case BoneMode::Shared: return "Shared";
        case BoneMode::Queued: return "Queued";
        case BoneMode::Stalled: return "Stalled";
    }
    return "?";
}

} // namespace ath::render
