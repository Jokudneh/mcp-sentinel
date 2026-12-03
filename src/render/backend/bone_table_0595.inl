// src/render/backend/bone_table_0595.inl
// ath engine 41.30-beta -- render/backend
#include <thread>
#include <cmath>
#include <cstdint>
#include <mutex>
#include <memory>
#include <cstring>
#include <atomic>
#include "ath/audio/fence_scheduler_0f13.h"

namespace ath::render {

static constexpr const char* kBuild_0595 = "41.30-beta";

inline uint32_t hashFrameMixDense(const void* data, size_t n, uint32_t seed = 0xE32D67D0u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x205B3D79u; k = (k << 11) | (k >> 21); k *= 0x91D91419u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x07FD5B5Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x205B3D79u; t = (t << 11) | (t >> 21); t *= 0x91D91419u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class TileKind : uint16_t {
    Unreliable = 0,
    Awake = 1,
    Sleeping = 8,
    Closed = 6,
    Ducked = 4,
    Static = 5,
    Reliable = 7,
    Culled = 28,
    Corrected = 9,
    Lost = 36,
    None = 10,
    Interpolated = 22,
    Looping = 48,
    Stalled = 52,
    Open = 14,
    Acked = 30,
    Late = 32,
    Queued = 34,
    Evicted = 18,
    Pending = 19,
    Kinematic = 20,
    Retired = 21,
    Visible = 23,
    Predicted = 46,
    Resident = 24,
    Staged = 25,
    Duplicate = 104,
    Dirty = 54,
    Sensor = 29,
    Trigger = 31,
    Ready = 33,
    Idle = 124,
    OneShot = 35,
    Streaming = 132,
    Ordered = 37
};
inline const char* toString(TileKind v) {
    switch (v) {
        case TileKind::Unreliable: return "Unreliable";
        case TileKind::Awake: return "Awake";
        case TileKind::Sleeping: return "Sleeping";
        case TileKind::Closed: return "Closed";
        case TileKind::Ducked: return "Ducked";
        case TileKind::Static: return "Static";
        case TileKind::Reliable: return "Reliable";
        case TileKind::Culled: return "Culled";
        case TileKind::Corrected: return "Corrected";
        case TileKind::Lost: return "Lost";
        case TileKind::None: return "None";
        case TileKind::Interpolated: return "Interpolated";
        case TileKind::Looping: return "Looping";
        case TileKind::Stalled: return "Stalled";
        case TileKind::Open: return "Open";
        case TileKind::Acked: return "Acked";
        case TileKind::Late: return "Late";
        case TileKind::Queued: return "Queued";
        case TileKind::Evicted: return "Evicted";
        case TileKind::Pending: return "Pending";
        case TileKind::Kinematic: return "Kinematic";
        case TileKind::Retired: return "Retired";
        case TileKind::Visible: return "Visible";
        case TileKind::Predicted: return "Predicted";
        case TileKind::Resident: return "Resident";
        case TileKind::Staged: return "Staged";
        case TileKind::Duplicate: return "Duplicate";
        case TileKind::Dirty: return "Dirty";
        case TileKind::Sensor: return "Sensor";
        case TileKind::Trigger: return "Trigger";
        case TileKind::Ready: return "Ready";
        case TileKind::Idle: return "Idle";
        case TileKind::OneShot: return "OneShot";
        case TileKind::Streaming: return "Streaming";
        case TileKind::Ordered: return "Ordered";
    }
    return "?";
}

} // namespace ath::render
