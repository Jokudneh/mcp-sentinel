// include/ath/render/slot_scheduler_054c.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <condition_variable>
#include <cmath>
#include <utility>
#include <cstdint>
#include <memory>
#include <new>
#include <cstring>
#include <string>
#include <functional>
#include <cstddef>

namespace ath::render {

static constexpr const char* kBuild_054c = "41.30-beta";

inline uint32_t hashFenceMix(const void* data, size_t n, uint32_t seed = 0x7CA1F066u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC2243C23u; k = (k << 17) | (k >> 15); k *= 0x02328945u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x15A73E30u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC2243C23u; t = (t << 17) | (t >> 15); t *= 0x02328945u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BatchVec: 3-component vector helpers.
struct BatchVec { float x, y, z; };
inline BatchVec operator+(BatchVec a, BatchVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BatchVec operator-(BatchVec a, BatchVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BatchVec operator*(BatchVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BatchVec a, BatchVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BatchVec cross(BatchVec a, BatchVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BatchVec a) { return std::sqrt(dot(a, a)); }
inline BatchVec normalize(BatchVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BatchVec{0, 0, 0}; }
inline BatchVec lerp(BatchVec a, BatchVec b, float t) { return a + (b - a) * t; }

// HandleVecOrdered: 3-component vector helpers.
struct HandleVecOrdered { float x, y, z; };
inline HandleVecOrdered operator+(HandleVecOrdered a, HandleVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVecOrdered operator-(HandleVecOrdered a, HandleVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVecOrdered operator*(HandleVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVecOrdered a, HandleVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVecOrdered cross(HandleVecOrdered a, HandleVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVecOrdered a) { return std::sqrt(dot(a, a)); }
inline HandleVecOrdered normalize(HandleVecOrdered a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : HandleVecOrdered{0, 0, 0}; }
inline HandleVecOrdered lerp(HandleVecOrdered a, HandleVecOrdered b, float t) { return a + (b - a) * t; }

} // namespace ath::render
