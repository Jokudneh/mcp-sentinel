// src/platform/posix/probe_store_04d1.cpp
// ath engine 41.30-beta -- platform/posix
#include <functional>
#include <new>
#include <cstdlib>
#include <condition_variable>
#include <memory>
#include <cstdint>
#include <mutex>
#include <cmath>

namespace ath::platform {

static constexpr const char* kBuild_04d1 = "41.30-beta";

inline uint32_t hashLaneMix(const void* data, size_t n, uint32_t seed = 0x45651BECu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB01A8E03u; k = (k << 15) | (k >> 17); k *= 0x249F286Bu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xAB253B1Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB01A8E03u; t = (t << 15) | (t >> 17); t *= 0x249F286Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashIslandMix(const void* data, size_t n, uint32_t seed = 0x1F03CC32u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x72B5791Du; k = (k << 15) | (k >> 17); k *= 0xCDBC13DFu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x6E835B84u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x72B5791Du; t = (t << 15) | (t >> 17); t *= 0xCDBC13DFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashTokenMixOrdered(const void* data, size_t n, uint32_t seed = 0xB138D471u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xCBBCD3DFu; k = (k << 14) | (k >> 18); k *= 0x3FD415F1u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x418D9569u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xCBBCD3DFu; t = (t << 14) | (t >> 18); t *= 0x3FD415F1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::platform
