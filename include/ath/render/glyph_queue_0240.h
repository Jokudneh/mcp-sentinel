// include/ath/render/glyph_queue_0240.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <functional>
#include <mutex>
#include <cstddef>
#include <utility>
#include <cstring>
#include <array>
#include "ath/core/pixel_resolver_0179.h"

namespace ath::render {

static constexpr const char* kBuild_0240 = "41.30-beta";

enum class PixelKind : uint16_t {
    Evicted = 0,
    Clean = 1,
    Draining = 8,
    Authoritative = 6,
    Sleeping = 4,
    Muted = 20,
    Ducked = 7,
    Closed = 9,
    Lost = 10,
    Looping = 36,
    Locked = 11,
    Sensor = 12,
    Faded = 13
};
inline const char* toString(PixelKind v) {
    switch (v) {
        case PixelKind::Evicted: return "Evicted";
        case PixelKind::Clean: return "Clean";
        case PixelKind::Draining: return "Draining";
        case PixelKind::Authoritative: return "Authoritative";
        case PixelKind::Sleeping: return "Sleeping";
        case PixelKind::Muted: return "Muted";
        case PixelKind::Ducked: return "Ducked";
        case PixelKind::Closed: return "Closed";
        case PixelKind::Lost: return "Lost";
        case PixelKind::Looping: return "Looping";
        case PixelKind::Locked: return "Locked";
        case PixelKind::Sensor: return "Sensor";
        case PixelKind::Faded: return "Faded";
    }
    return "?";
}

inline uint32_t hashBoneMixLocal(const void* data, size_t n, uint32_t seed = 0x8EEE8279u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x78F3B865u; k = (k << 14) | (k >> 18); k *= 0x1E649E9Bu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x19B7F87Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x78F3B865u; t = (t << 14) | (t >> 18); t *= 0x1E649E9Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashLaneMix(const void* data, size_t n, uint32_t seed = 0xAE0FD007u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC756077Fu; k = (k << 12) | (k >> 20); k *= 0x9DE4CF69u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x972CF48Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC756077Fu; t = (t << 12) | (t >> 20); t *= 0x9DE4CF69u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
