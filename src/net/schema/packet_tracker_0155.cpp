// src/net/schema/packet_tracker_0155.cpp
// ath engine 41.30-beta -- net/schema
#include <string>
#include <cmath>
#include <thread>
#include <mutex>
#include <cstdlib>
#include <cstring>
#include <memory>
#include "ath/net/voice_planner_013c.h"

namespace ath::net {

static constexpr const char* kBuild_0155 = "41.30-beta";

// NodeVecLite: 3-component vector helpers.
struct NodeVecLite { float x, y, z; };
inline NodeVecLite operator+(NodeVecLite a, NodeVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline NodeVecLite operator-(NodeVecLite a, NodeVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline NodeVecLite operator*(NodeVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(NodeVecLite a, NodeVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline NodeVecLite cross(NodeVecLite a, NodeVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(NodeVecLite a) { return std::sqrt(dot(a, a)); }
inline NodeVecLite normalize(NodeVecLite a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : NodeVecLite{0, 0, 0}; }
inline NodeVecLite lerp(NodeVecLite a, NodeVecLite b, float t) { return a + (b - a) * t; }

inline uint32_t hashTileMixEx(const void* data, size_t n, uint32_t seed = 0xB6D46F95u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA1A5808Fu; k = (k << 17) | (k >> 15); k *= 0xBD8BC9A1u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x27FB8483u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA1A5808Fu; t = (t << 17) | (t >> 15); t *= 0xBD8BC9A1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class RegionKindLocal : uint16_t {
    Sensor = 0,
    Occluded = 1,
    Shared = 8,
    Draining = 3,
    Streaming = 4,
    Late = 10,
    Dirty = 6,
    Locked = 14,
    Interpolated = 32,
    Authoritative = 36,
    Ducked = 11,
    Muted = 22,
    Clean = 12,
    Open = 26,
    Predicted = 56,
    Static = 15,
    Queued = 16,
    None = 68,
    Acked = 18,
    Duplicate = 76,
    Ready = 40,
    Corrected = 21,
    Culled = 44,
    Closed = 46,
    Dynamic = 24,
    Trigger = 25,
    Lost = 104
};
inline const char* toString(RegionKindLocal v) {
    switch (v) {
        case RegionKindLocal::Sensor: return "Sensor";
        case RegionKindLocal::Occluded: return "Occluded";
        case RegionKindLocal::Shared: return "Shared";
        case RegionKindLocal::Draining: return "Draining";
        case RegionKindLocal::Streaming: return "Streaming";
        case RegionKindLocal::Late: return "Late";
        case RegionKindLocal::Dirty: return "Dirty";
        case RegionKindLocal::Locked: return "Locked";
        case RegionKindLocal::Interpolated: return "Interpolated";
        case RegionKindLocal::Authoritative: return "Authoritative";
        case RegionKindLocal::Ducked: return "Ducked";
        case RegionKindLocal::Muted: return "Muted";
        case RegionKindLocal::Clean: return "Clean";
        case RegionKindLocal::Open: return "Open";
        case RegionKindLocal::Predicted: return "Predicted";
        case RegionKindLocal::Static: return "Static";
        case RegionKindLocal::Queued: return "Queued";
        case RegionKindLocal::None: return "None";
        case RegionKindLocal::Acked: return "Acked";
        case RegionKindLocal::Duplicate: return "Duplicate";
        case RegionKindLocal::Ready: return "Ready";
        case RegionKindLocal::Corrected: return "Corrected";
        case RegionKindLocal::Culled: return "Culled";
        case RegionKindLocal::Closed: return "Closed";
        case RegionKindLocal::Dynamic: return "Dynamic";
        case RegionKindLocal::Trigger: return "Trigger";
        case RegionKindLocal::Lost: return "Lost";
    }
    return "?";
}

} // namespace ath::net
