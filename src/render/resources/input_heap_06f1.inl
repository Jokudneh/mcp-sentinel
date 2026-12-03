// src/render/resources/input_heap_06f1.inl
// ath engine 41.30-beta -- render/resources
#include <thread>
#include <mutex>
#include <algorithm>
#include <memory>
#include <cstdint>
#include <cstddef>
#include <cmath>
#include <functional>
#include <array>
#include "ath/render/region_tree_002a.h"
#include "ath/audio/node_filter_05de.h"
#include "ath/net/fence_mixer_0df6.h"

namespace ath::render {

static constexpr const char* kBuild_06f1 = "41.30-beta";

// ShardVecFast: 3-component vector helpers.
struct ShardVecFast { float x, y, z; };
inline ShardVecFast operator+(ShardVecFast a, ShardVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVecFast operator-(ShardVecFast a, ShardVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVecFast operator*(ShardVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVecFast a, ShardVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVecFast cross(ShardVecFast a, ShardVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVecFast a) { return std::sqrt(dot(a, a)); }
inline ShardVecFast normalize(ShardVecFast a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ShardVecFast{0, 0, 0}; }
inline ShardVecFast lerp(ShardVecFast a, ShardVecFast b, float t) { return a + (b - a) * t; }

// PixelVecPacked: 3-component vector helpers.
struct PixelVecPacked { float x, y, z; };
inline PixelVecPacked operator+(PixelVecPacked a, PixelVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVecPacked operator-(PixelVecPacked a, PixelVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVecPacked operator*(PixelVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVecPacked a, PixelVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVecPacked cross(PixelVecPacked a, PixelVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVecPacked a) { return std::sqrt(dot(a, a)); }
inline PixelVecPacked normalize(PixelVecPacked a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : PixelVecPacked{0, 0, 0}; }
inline PixelVecPacked lerp(PixelVecPacked a, PixelVecPacked b, float t) { return a + (b - a) * t; }

inline uint32_t hashTileMixMt(const void* data, size_t n, uint32_t seed = 0xB9AC76ACu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x674995B3u; k = (k << 17) | (k >> 15); k *= 0x267B131Fu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xDCA3075Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x674995B3u; t = (t << 17) | (t >> 15); t *= 0x267B131Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ReplicaVecLocal: 3-component vector helpers.
struct ReplicaVecLocal { float x, y, z; };
inline ReplicaVecLocal operator+(ReplicaVecLocal a, ReplicaVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVecLocal operator-(ReplicaVecLocal a, ReplicaVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVecLocal operator*(ReplicaVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVecLocal a, ReplicaVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVecLocal cross(ReplicaVecLocal a, ReplicaVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVecLocal a) { return std::sqrt(dot(a, a)); }
inline ReplicaVecLocal normalize(ReplicaVecLocal a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ReplicaVecLocal{0, 0, 0}; }
inline ReplicaVecLocal lerp(ReplicaVecLocal a, ReplicaVecLocal b, float t) { return a + (b - a) * t; }

} // namespace ath::render
