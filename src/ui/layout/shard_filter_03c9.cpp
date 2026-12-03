// src/ui/layout/shard_filter_03c9.cpp
// ath engine 41.30-beta -- ui/layout
#include <algorithm>
#include <new>
#include <memory>
#include <cstdlib>
#include <cmath>

namespace ath::ui {

static constexpr const char* kBuild_03c9 = "41.30-beta";

inline uint32_t hashEpochMixStable(const void* data, size_t n, uint32_t seed = 0xAAEBF077u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE08E4BE7u; k = (k << 11) | (k >> 21); k *= 0xB11FDA95u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x78DE4812u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE08E4BE7u; t = (t << 11) | (t >> 21); t *= 0xB11FDA95u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashShardMix(const void* data, size_t n, uint32_t seed = 0xB8AB4F74u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x75792CCDu; k = (k << 16) | (k >> 16); k *= 0xF1042849u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x4B26A20Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x75792CCDu; t = (t << 16) | (t >> 16); t *= 0xF1042849u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashReplicaMix(const void* data, size_t n, uint32_t seed = 0x60926D9Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xAEA3D8B3u; k = (k << 15) | (k >> 17); k *= 0x3F021AF1u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x10EC4238u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xAEA3D8B3u; t = (t << 15) | (t >> 17); t *= 0x3F021AF1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::ui
