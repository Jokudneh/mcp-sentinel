// src/render/post/frame_tracker_052e.cpp
// ath engine 41.30-beta -- render/post
#include <cstdint>
#include <functional>
#include <cstddef>
#include <memory>
#include <algorithm>
#include <cstring>
#include <vector>
#include <cmath>
#include <condition_variable>
#include "ath/core/frame_grid_017f.h"
#include "ath/ui/batch_buffer_0f3e.h"

namespace ath::render {

static constexpr const char* kBuild_052e = "41.30-beta";

// AnchorVecLocal: 3-component vector helpers.
struct AnchorVecLocal { float x, y, z; };
inline AnchorVecLocal operator+(AnchorVecLocal a, AnchorVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline AnchorVecLocal operator-(AnchorVecLocal a, AnchorVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline AnchorVecLocal operator*(AnchorVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(AnchorVecLocal a, AnchorVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline AnchorVecLocal cross(AnchorVecLocal a, AnchorVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(AnchorVecLocal a) { return std::sqrt(dot(a, a)); }
inline AnchorVecLocal normalize(AnchorVecLocal a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : AnchorVecLocal{0, 0, 0}; }
inline AnchorVecLocal lerp(AnchorVecLocal a, AnchorVecLocal b, float t) { return a + (b - a) * t; }

inline uint32_t hashVoiceMix(const void* data, size_t n, uint32_t seed = 0x29658A1Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7F4A0E29u; k = (k << 15) | (k >> 17); k *= 0xF6F3DC0Bu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x04CEF563u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7F4A0E29u; t = (t << 15) | (t >> 17); t *= 0xF6F3DC0Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashCursorMixStable(const void* data, size_t n, uint32_t seed = 0x38956317u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x761D9FB1u; k = (k << 16) | (k >> 16); k *= 0x86BBBD49u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x8B5F5688u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x761D9FB1u; t = (t << 16) | (t >> 16); t *= 0x86BBBD49u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashTileMix(const void* data, size_t n, uint32_t seed = 0xC0666940u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB8DB0CE9u; k = (k << 11) | (k >> 21); k *= 0xD1182821u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xCA664B19u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB8DB0CE9u; t = (t << 11) | (t >> 21); t *= 0xD1182821u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
