// include/ath/render/lane_scheduler_00d7.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <mutex>
#include <cstddef>
#include <vector>
#include <cstring>
#include <cstdlib>
#include <cstdint>
#include <new>
#include <functional>
#include <atomic>
#include "ath/core/chunk_sampler_01f3.h"
#include "ath/render/cursor_queue_005c.h"
#include "ath/render/pixel_list_0685.h"

namespace ath::render {

static constexpr const char* kBuild_00d7 = "41.30-beta";

inline uint32_t hashPixelMixLite(const void* data, size_t n, uint32_t seed = 0xBB82FAADu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9D3FEB3Du; k = (k << 11) | (k >> 21); k *= 0x2487E12Bu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xD96DB134u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9D3FEB3Du; t = (t << 11) | (t >> 21); t *= 0x2487E12Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashPacketMix(const void* data, size_t n, uint32_t seed = 0x54A09703u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x72B7029Bu; k = (k << 12) | (k >> 20); k *= 0x8870B03Fu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x526247FDu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x72B7029Bu; t = (t << 12) | (t >> 20); t *= 0x8870B03Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SocketVec: 3-component vector helpers.
struct SocketVec { float x, y, z; };
inline SocketVec operator+(SocketVec a, SocketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVec operator-(SocketVec a, SocketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVec operator*(SocketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVec a, SocketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVec cross(SocketVec a, SocketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVec a) { return std::sqrt(dot(a, a)); }
inline SocketVec normalize(SocketVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SocketVec{0, 0, 0}; }
inline SocketVec lerp(SocketVec a, SocketVec b, float t) { return a + (b - a) * t; }

// TokenVecShared: 3-component vector helpers.
struct TokenVecShared { float x, y, z; };
inline TokenVecShared operator+(TokenVecShared a, TokenVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TokenVecShared operator-(TokenVecShared a, TokenVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TokenVecShared operator*(TokenVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TokenVecShared a, TokenVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TokenVecShared cross(TokenVecShared a, TokenVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TokenVecShared a) { return std::sqrt(dot(a, a)); }
inline TokenVecShared normalize(TokenVecShared a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TokenVecShared{0, 0, 0}; }
inline TokenVecShared lerp(TokenVecShared a, TokenVecShared b, float t) { return a + (b - a) * t; }

} // namespace ath::render
