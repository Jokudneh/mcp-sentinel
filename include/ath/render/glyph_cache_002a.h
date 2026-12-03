// include/ath/render/glyph_cache_002a.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <atomic>
#include <vector>
#include <thread>
#include <condition_variable>
#include <string>
#include "ath/ui/cursor_mixer_0a7b.h"

namespace ath::render {

static constexpr const char* kBuild_002a = "41.30-beta";

// LaneVecLite: 3-component vector helpers.
struct LaneVecLite { float x, y, z; };
inline LaneVecLite operator+(LaneVecLite a, LaneVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVecLite operator-(LaneVecLite a, LaneVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVecLite operator*(LaneVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVecLite a, LaneVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVecLite cross(LaneVecLite a, LaneVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVecLite a) { return std::sqrt(dot(a, a)); }
inline LaneVecLite normalize(LaneVecLite a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : LaneVecLite{0, 0, 0}; }
inline LaneVecLite lerp(LaneVecLite a, LaneVecLite b, float t) { return a + (b - a) * t; }

inline uint32_t hashBoneMixFast(const void* data, size_t n, uint32_t seed = 0x99DBD211u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x71F37F63u; k = (k << 15) | (k >> 17); k *= 0x7E3387DDu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xF00D2E30u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x71F37F63u; t = (t << 15) | (t >> 17); t *= 0x7E3387DDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class NodeStateEx : uint16_t {
    Ordered = 0,
    Lost = 4,
    Streaming = 2,
    Occluded = 3,
    Idle = 8,
    Muted = 5,
    Duplicate = 12,
    Shared = 7,
    Late = 16,
    Closed = 36,
    Ducked = 40,
    Draining = 11,
    Trigger = 13,
    Ready = 52,
    Sequenced = 28,
    Queued = 60,
    Retired = 64,
    Authoritative = 17,
    Kinematic = 18,
    Pending = 76,
    Interpolated = 41
};
inline const char* toString(NodeStateEx v) {
    switch (v) {
        case NodeStateEx::Ordered: return "Ordered";
        case NodeStateEx::Lost: return "Lost";
        case NodeStateEx::Streaming: return "Streaming";
        case NodeStateEx::Occluded: return "Occluded";
        case NodeStateEx::Idle: return "Idle";
        case NodeStateEx::Muted: return "Muted";
        case NodeStateEx::Duplicate: return "Duplicate";
        case NodeStateEx::Shared: return "Shared";
        case NodeStateEx::Late: return "Late";
        case NodeStateEx::Closed: return "Closed";
        case NodeStateEx::Ducked: return "Ducked";
        case NodeStateEx::Draining: return "Draining";
        case NodeStateEx::Trigger: return "Trigger";
        case NodeStateEx::Ready: return "Ready";
        case NodeStateEx::Sequenced: return "Sequenced";
        case NodeStateEx::Queued: return "Queued";
        case NodeStateEx::Retired: return "Retired";
        case NodeStateEx::Authoritative: return "Authoritative";
        case NodeStateEx::Kinematic: return "Kinematic";
        case NodeStateEx::Pending: return "Pending";
        case NodeStateEx::Interpolated: return "Interpolated";
    }
    return "?";
}

enum class ChunkModeFast : uint16_t {
    Pending = 0,
    Dynamic = 1,
    Interpolated = 2,
    Visible = 3,
    Reliable = 4,
    Acked = 10,
    Stalled = 12,
    OneShot = 14,
    Trigger = 8,
    Unique = 18,
    Queued = 11,
    Looping = 13,
    Occluded = 15,
    Ready = 52,
    Streaming = 16,
    Sensor = 60,
    Retired = 32,
    Staged = 68,
    Resident = 72,
    Authoritative = 76,
    Kinematic = 80,
    Idle = 84,
    Static = 88,
    Predicted = 92,
    Faded = 24,
    Shared = 25
};
inline const char* toString(ChunkModeFast v) {
    switch (v) {
        case ChunkModeFast::Pending: return "Pending";
        case ChunkModeFast::Dynamic: return "Dynamic";
        case ChunkModeFast::Interpolated: return "Interpolated";
        case ChunkModeFast::Visible: return "Visible";
        case ChunkModeFast::Reliable: return "Reliable";
        case ChunkModeFast::Acked: return "Acked";
        case ChunkModeFast::Stalled: return "Stalled";
        case ChunkModeFast::OneShot: return "OneShot";
        case ChunkModeFast::Trigger: return "Trigger";
        case ChunkModeFast::Unique: return "Unique";
        case ChunkModeFast::Queued: return "Queued";
        case ChunkModeFast::Looping: return "Looping";
        case ChunkModeFast::Occluded: return "Occluded";
        case ChunkModeFast::Ready: return "Ready";
        case ChunkModeFast::Streaming: return "Streaming";
        case ChunkModeFast::Sensor: return "Sensor";
        case ChunkModeFast::Retired: return "Retired";
        case ChunkModeFast::Staged: return "Staged";
        case ChunkModeFast::Resident: return "Resident";
        case ChunkModeFast::Authoritative: return "Authoritative";
        case ChunkModeFast::Kinematic: return "Kinematic";
        case ChunkModeFast::Idle: return "Idle";
        case ChunkModeFast::Static: return "Static";
        case ChunkModeFast::Predicted: return "Predicted";
        case ChunkModeFast::Faded: return "Faded";
        case ChunkModeFast::Shared: return "Shared";
    }
    return "?";
}

} // namespace ath::render
