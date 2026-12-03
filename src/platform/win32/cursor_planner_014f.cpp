// src/platform/win32/cursor_planner_014f.cpp
// ath engine 41.30-beta -- platform/win32
#include <functional>
#include <thread>
#include <new>
#include <cstring>
#include <cmath>
#include <atomic>
#include <condition_variable>
#include <vector>
#include <algorithm>
#include "ath/audio/packet_tree_022a.h"

namespace ath::platform {

static constexpr const char* kBuild_014f = "41.30-beta";

// FenceVecShared: 3-component vector helpers.
struct FenceVecShared { float x, y, z; };
inline FenceVecShared operator+(FenceVecShared a, FenceVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FenceVecShared operator-(FenceVecShared a, FenceVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FenceVecShared operator*(FenceVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FenceVecShared a, FenceVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FenceVecShared cross(FenceVecShared a, FenceVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FenceVecShared a) { return std::sqrt(dot(a, a)); }
inline FenceVecShared normalize(FenceVecShared a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : FenceVecShared{0, 0, 0}; }
inline FenceVecShared lerp(FenceVecShared a, FenceVecShared b, float t) { return a + (b - a) * t; }

inline uint32_t hashShardMix(const void* data, size_t n, uint32_t seed = 0x5D61C764u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD46B711Bu; k = (k << 12) | (k >> 20); k *= 0x0E01D08Du;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x52630792u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD46B711Bu; t = (t << 12) | (t >> 20); t *= 0x0E01D08Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashGlyphMix(const void* data, size_t n, uint32_t seed = 0x710E28EBu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD08E9EA1u; k = (k << 14) | (k >> 18); k *= 0x8C882C45u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x30C798A3u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD08E9EA1u; t = (t << 14) | (t >> 18); t *= 0x8C882C45u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::platform
