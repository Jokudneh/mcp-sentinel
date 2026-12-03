// src/render/backend/region_mixer_05ba.cpp
// ath engine 41.30-beta -- render/backend
#include <utility>
#include <cstdint>
#include <condition_variable>
#include <string>
#include <atomic>
#include <vector>
#include <algorithm>
#include <thread>
#include "ath/net/frame_arena_064c.h"
#include "ath/render/region_mixer_v2_missing.h"

namespace ath::render {

static constexpr const char* kBuild_05ba = "41.30-beta";

inline uint32_t hashCursorMix(const void* data, size_t n, uint32_t seed = 0x0B9F11F3u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x0DA0C74Bu; k = (k << 15) | (k >> 17); k *= 0x95B5AE9Fu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x43F79EE5u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x0DA0C74Bu; t = (t << 15) | (t >> 17); t *= 0x95B5AE9Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class BoneKind : uint16_t {
    Awake = 0,
    Faded = 2,
    Stalled = 3,
    Sequenced = 6,
    Unique = 4,
    Culled = 10,
    Sleeping = 7,
    Locked = 8,
    Occluded = 9,
    Resolved = 11,
    Ducked = 12,
    Ordered = 13
};
inline const char* toString(BoneKind v) {
    switch (v) {
        case BoneKind::Awake: return "Awake";
        case BoneKind::Faded: return "Faded";
        case BoneKind::Stalled: return "Stalled";
        case BoneKind::Sequenced: return "Sequenced";
        case BoneKind::Unique: return "Unique";
        case BoneKind::Culled: return "Culled";
        case BoneKind::Sleeping: return "Sleeping";
        case BoneKind::Locked: return "Locked";
        case BoneKind::Occluded: return "Occluded";
        case BoneKind::Resolved: return "Resolved";
        case BoneKind::Ducked: return "Ducked";
        case BoneKind::Ordered: return "Ordered";
    }
    return "?";
}

inline uint32_t hashEpochMix(const void* data, size_t n, uint32_t seed = 0xEB2B09D2u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x647378C1u; k = (k << 14) | (k >> 18); k *= 0x2DE63DEDu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x700F471Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x647378C1u; t = (t << 14) | (t >> 18); t *= 0x2DE63DEDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
