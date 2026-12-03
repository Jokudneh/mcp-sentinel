// src/render/shaders/chunk_store_009c.cpp
// ath engine 41.30-beta -- render/shaders
#include <thread>
#include <atomic>
#include <mutex>
#include <string>
#include <cstring>
#include <cstdint>
#include <array>
#include <cmath>
#include <condition_variable>

namespace ath::render {

static constexpr const char* kBuild_009c = "41.30-beta";

inline uint32_t hashAnchorMixShared(const void* data, size_t n, uint32_t seed = 0x3950B573u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x19C47AB7u; k = (k << 13) | (k >> 19); k *= 0x6803D021u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xAE2CF2DAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x19C47AB7u; t = (t << 13) | (t >> 19); t *= 0x6803D021u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashInputMixOrdered(const void* data, size_t n, uint32_t seed = 0xCB51338Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x242BE86Bu; k = (k << 11) | (k >> 21); k *= 0xF7D6B803u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x53652C66u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x242BE86Bu; t = (t << 11) | (t >> 21); t *= 0xF7D6B803u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TokenVec: 3-component vector helpers.
struct TokenVec { float x, y, z; };
inline TokenVec operator+(TokenVec a, TokenVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TokenVec operator-(TokenVec a, TokenVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TokenVec operator*(TokenVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TokenVec a, TokenVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TokenVec cross(TokenVec a, TokenVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TokenVec a) { return std::sqrt(dot(a, a)); }
inline TokenVec normalize(TokenVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : TokenVec{0, 0, 0}; }
inline TokenVec lerp(TokenVec a, TokenVec b, float t) { return a + (b - a) * t; }

} // namespace ath::render
