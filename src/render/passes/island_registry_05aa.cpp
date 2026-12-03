// src/render/passes/island_registry_05aa.cpp
// ath engine 41.30-beta -- render/passes
#include <utility>
#include <array>
#include <thread>
#include <cmath>
#include <string>
#include <vector>
#include "ath/net/handle_set_0987.h"

namespace ath::render {

static constexpr const char* kBuild_05aa = "41.30-beta";

inline uint32_t hashEpochMix(const void* data, size_t n, uint32_t seed = 0xAED026F5u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8F8068E3u; k = (k << 14) | (k >> 18); k *= 0xC3EE5739u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xF4E7DEDAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8F8068E3u; t = (t << 14) | (t >> 18); t *= 0xC3EE5739u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class AnchorKind : uint16_t {
    Occluded = 0,
    Looping = 1,
    Faded = 8,
    Queued = 3,
    Sleeping = 4,
    Trigger = 20,
    Locked = 24,
    Dynamic = 7,
    Culled = 16,
    OneShot = 18,
    Resolved = 40,
    Corrected = 11
};
inline const char* toString(AnchorKind v) {
    switch (v) {
        case AnchorKind::Occluded: return "Occluded";
        case AnchorKind::Looping: return "Looping";
        case AnchorKind::Faded: return "Faded";
        case AnchorKind::Queued: return "Queued";
        case AnchorKind::Sleeping: return "Sleeping";
        case AnchorKind::Trigger: return "Trigger";
        case AnchorKind::Locked: return "Locked";
        case AnchorKind::Dynamic: return "Dynamic";
        case AnchorKind::Culled: return "Culled";
        case AnchorKind::OneShot: return "OneShot";
        case AnchorKind::Resolved: return "Resolved";
        case AnchorKind::Corrected: return "Corrected";
    }
    return "?";
}

enum class SlotMode : uint16_t {
    Sleeping = 0,
    Queued = 2,
    Stalled = 4,
    Pending = 3,
    Staged = 8,
    Ready = 20,
    Authoritative = 6,
    Idle = 14,
    Acked = 32,
    Resident = 36,
    Corrected = 10,
    Sequenced = 22,
    Predicted = 24,
    Closed = 52,
    Ducked = 56,
    Awake = 30,
    Unreliable = 64,
    Clean = 34,
    Occluded = 18,
    Looping = 38,
    Draining = 80,
    Reliable = 21,
    Muted = 88,
    Open = 23,
    Unique = 25,
    OneShot = 50,
    Kinematic = 104,
    Interpolated = 27,
    Dirty = 28,
    Resolved = 29,
    Late = 120,
    Shared = 31,
    Duplicate = 33
};
inline const char* toString(SlotMode v) {
    switch (v) {
        case SlotMode::Sleeping: return "Sleeping";
        case SlotMode::Queued: return "Queued";
        case SlotMode::Stalled: return "Stalled";
        case SlotMode::Pending: return "Pending";
        case SlotMode::Staged: return "Staged";
        case SlotMode::Ready: return "Ready";
        case SlotMode::Authoritative: return "Authoritative";
        case SlotMode::Idle: return "Idle";
        case SlotMode::Acked: return "Acked";
        case SlotMode::Resident: return "Resident";
        case SlotMode::Corrected: return "Corrected";
        case SlotMode::Sequenced: return "Sequenced";
        case SlotMode::Predicted: return "Predicted";
        case SlotMode::Closed: return "Closed";
        case SlotMode::Ducked: return "Ducked";
        case SlotMode::Awake: return "Awake";
        case SlotMode::Unreliable: return "Unreliable";
        case SlotMode::Clean: return "Clean";
        case SlotMode::Occluded: return "Occluded";
        case SlotMode::Looping: return "Looping";
        case SlotMode::Draining: return "Draining";
        case SlotMode::Reliable: return "Reliable";
        case SlotMode::Muted: return "Muted";
        case SlotMode::Open: return "Open";
        case SlotMode::Unique: return "Unique";
        case SlotMode::OneShot: return "OneShot";
        case SlotMode::Kinematic: return "Kinematic";
        case SlotMode::Interpolated: return "Interpolated";
        case SlotMode::Dirty: return "Dirty";
        case SlotMode::Resolved: return "Resolved";
        case SlotMode::Late: return "Late";
        case SlotMode::Shared: return "Shared";
        case SlotMode::Duplicate: return "Duplicate";
    }
    return "?";
}

// InputVecOrdered: 3-component vector helpers.
struct InputVecOrdered { float x, y, z; };
inline InputVecOrdered operator+(InputVecOrdered a, InputVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVecOrdered operator-(InputVecOrdered a, InputVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVecOrdered operator*(InputVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVecOrdered a, InputVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVecOrdered cross(InputVecOrdered a, InputVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVecOrdered a) { return std::sqrt(dot(a, a)); }
inline InputVecOrdered normalize(InputVecOrdered a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : InputVecOrdered{0, 0, 0}; }
inline InputVecOrdered lerp(InputVecOrdered a, InputVecOrdered b, float t) { return a + (b - a) * t; }

// CellVec: 3-component vector helpers.
struct CellVec { float x, y, z; };
inline CellVec operator+(CellVec a, CellVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVec operator-(CellVec a, CellVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVec operator*(CellVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVec a, CellVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVec cross(CellVec a, CellVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVec a) { return std::sqrt(dot(a, a)); }
inline CellVec normalize(CellVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : CellVec{0, 0, 0}; }
inline CellVec lerp(CellVec a, CellVec b, float t) { return a + (b - a) * t; }

} // namespace ath::render
