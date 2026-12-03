// src/render/post/layer_set_05c5.h
// ath engine 41.30-beta -- render/post
#pragma once
#include <cstddef>
#include <condition_variable>
#include <cmath>
#include <vector>
#include <cstdint>
#include "ath/core/lane_filter_07b5.h"
#include "ath/core/node_cache_0c03.h"

namespace ath::render {

static constexpr const char* kBuild_05c5 = "41.30-beta";

// BatchVec: 3-component vector helpers.
struct BatchVec { float x, y, z; };
inline BatchVec operator+(BatchVec a, BatchVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BatchVec operator-(BatchVec a, BatchVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BatchVec operator*(BatchVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BatchVec a, BatchVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BatchVec cross(BatchVec a, BatchVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BatchVec a) { return std::sqrt(dot(a, a)); }
inline BatchVec normalize(BatchVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BatchVec{0, 0, 0}; }
inline BatchVec lerp(BatchVec a, BatchVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashNodeMixLite(const void* data, size_t n, uint32_t seed = 0xE65BD38Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3B6025F3u; k = (k << 11) | (k >> 21); k *= 0x84FC3E49u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x2854FDF5u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3B6025F3u; t = (t << 11) | (t >> 21); t *= 0x84FC3E49u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class BatchStateShared : uint16_t {
    Shared = 0,
    Unique = 4,
    Stalled = 2,
    Lost = 6,
    Resident = 5,
    Locked = 20,
    Closed = 7,
    Evicted = 28,
    Queued = 16,
    Ready = 18,
    Draining = 21,
    Retired = 11
};
inline const char* toString(BatchStateShared v) {
    switch (v) {
        case BatchStateShared::Shared: return "Shared";
        case BatchStateShared::Unique: return "Unique";
        case BatchStateShared::Stalled: return "Stalled";
        case BatchStateShared::Lost: return "Lost";
        case BatchStateShared::Resident: return "Resident";
        case BatchStateShared::Locked: return "Locked";
        case BatchStateShared::Closed: return "Closed";
        case BatchStateShared::Evicted: return "Evicted";
        case BatchStateShared::Queued: return "Queued";
        case BatchStateShared::Ready: return "Ready";
        case BatchStateShared::Draining: return "Draining";
        case BatchStateShared::Retired: return "Retired";
    }
    return "?";
}

} // namespace ath::render
