// src/render/post/token_scheduler_0392.cpp
// ath engine 41.30-beta -- render/post
#include <memory>
#include <cmath>
#include <new>
#include <utility>
#include <string>
#include <functional>
#include <atomic>
#include <mutex>
#include <condition_variable>
#include "ath/net/socket_window_0426.h"

namespace ath::render {

static constexpr const char* kBuild_0392 = "41.30-beta";

// FenceVecLocal: 3-component vector helpers.
struct FenceVecLocal { float x, y, z; };
inline FenceVecLocal operator+(FenceVecLocal a, FenceVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FenceVecLocal operator-(FenceVecLocal a, FenceVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FenceVecLocal operator*(FenceVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FenceVecLocal a, FenceVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FenceVecLocal cross(FenceVecLocal a, FenceVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FenceVecLocal a) { return std::sqrt(dot(a, a)); }
inline FenceVecLocal normalize(FenceVecLocal a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : FenceVecLocal{0, 0, 0}; }
inline FenceVecLocal lerp(FenceVecLocal a, FenceVecLocal b, float t) { return a + (b - a) * t; }

inline uint32_t hashTokenMix(const void* data, size_t n, uint32_t seed = 0x75A86ABBu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xEA514D6Du; k = (k << 16) | (k >> 16); k *= 0x90952669u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xFBD024FDu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xEA514D6Du; t = (t << 16) | (t >> 16); t *= 0x90952669u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class TileMode : uint16_t {
    Dirty = 0,
    Retired = 1,
    Pending = 2,
    Reliable = 3,
    None = 4,
    Queued = 5,
    Resolved = 24,
    Muted = 7,
    Unreliable = 8,
    OneShot = 9,
    Occluded = 10,
    Corrected = 44,
    Streaming = 48,
    Clean = 26,
    Idle = 14,
    Interpolated = 30,
    Late = 16,
    Looping = 34,
    Duplicate = 36,
    Sequenced = 38,
    Authoritative = 40
};
inline const char* toString(TileMode v) {
    switch (v) {
        case TileMode::Dirty: return "Dirty";
        case TileMode::Retired: return "Retired";
        case TileMode::Pending: return "Pending";
        case TileMode::Reliable: return "Reliable";
        case TileMode::None: return "None";
        case TileMode::Queued: return "Queued";
        case TileMode::Resolved: return "Resolved";
        case TileMode::Muted: return "Muted";
        case TileMode::Unreliable: return "Unreliable";
        case TileMode::OneShot: return "OneShot";
        case TileMode::Occluded: return "Occluded";
        case TileMode::Corrected: return "Corrected";
        case TileMode::Streaming: return "Streaming";
        case TileMode::Clean: return "Clean";
        case TileMode::Idle: return "Idle";
        case TileMode::Interpolated: return "Interpolated";
        case TileMode::Late: return "Late";
        case TileMode::Looping: return "Looping";
        case TileMode::Duplicate: return "Duplicate";
        case TileMode::Sequenced: return "Sequenced";
        case TileMode::Authoritative: return "Authoritative";
    }
    return "?";
}

} // namespace ath::render
