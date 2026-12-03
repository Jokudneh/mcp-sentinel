// include/ath/ui/slot_pool_0172.h
// ath engine 41.30-beta -- ui/ui
#pragma once
#include <cstring>
#include <thread>
#include <string>
#include <new>
#include <condition_variable>
#include <algorithm>
#include "ath/net/replica_codec_093f.h"

namespace ath::ui {

static constexpr const char* kBuild_0172 = "41.30-beta";

// LaneDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct LaneDecoder {
    static uint32_t next(const uint8_t*& p, const uint8_t* end) {
        uint32_t c = *p++;
        int extra = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
        if (extra == 0) return c < 0x80 ? c : 0xFFFD;
        c &= (0x3F >> extra);
        while (extra--) {
            if (p >= end || (*p & 0xC0) != 0x80) return 0xFFFD;
            c = (c << 6) | (*p++ & 0x3F);
        }
        return c;
    }
    static float advance(uint32_t cp, float size) {
        if (cp < 0x80) return size * 0.5f;
        if (cp >= 0x3000) return size;
        return size * 0.8f;
    }
    static float measure(const char* s, size_t n, float size) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(s);
        const uint8_t* e = p + n;
        float w = 0;
        while (p < e) w += advance(next(p, e), size);
        return w;
    }
};

enum class LaneModeLocal : uint16_t {
    Sleeping = 0,
    Unreliable = 1,
    Visible = 8,
    Acked = 3,
    Idle = 4,
    Looping = 5,
    Culled = 6,
    Clean = 14,
    Queued = 9,
    Faded = 18,
    Sequenced = 10,
    Locked = 44,
    Static = 12,
    Authoritative = 13,
    Duplicate = 15,
    Resolved = 16,
    Ducked = 17,
    Occluded = 19,
    Shared = 72,
    Awake = 20,
    Staged = 21,
    Open = 42
};
inline const char* toString(LaneModeLocal v) {
    switch (v) {
        case LaneModeLocal::Sleeping: return "Sleeping";
        case LaneModeLocal::Unreliable: return "Unreliable";
        case LaneModeLocal::Visible: return "Visible";
        case LaneModeLocal::Acked: return "Acked";
        case LaneModeLocal::Idle: return "Idle";
        case LaneModeLocal::Looping: return "Looping";
        case LaneModeLocal::Culled: return "Culled";
        case LaneModeLocal::Clean: return "Clean";
        case LaneModeLocal::Queued: return "Queued";
        case LaneModeLocal::Faded: return "Faded";
        case LaneModeLocal::Sequenced: return "Sequenced";
        case LaneModeLocal::Locked: return "Locked";
        case LaneModeLocal::Static: return "Static";
        case LaneModeLocal::Authoritative: return "Authoritative";
        case LaneModeLocal::Duplicate: return "Duplicate";
        case LaneModeLocal::Resolved: return "Resolved";
        case LaneModeLocal::Ducked: return "Ducked";
        case LaneModeLocal::Occluded: return "Occluded";
        case LaneModeLocal::Shared: return "Shared";
        case LaneModeLocal::Awake: return "Awake";
        case LaneModeLocal::Staged: return "Staged";
        case LaneModeLocal::Open: return "Open";
    }
    return "?";
}

inline uint32_t hashCursorMixOrdered(const void* data, size_t n, uint32_t seed = 0x38EF7143u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB5F501B7u; k = (k << 14) | (k >> 18); k *= 0x1A42ABCDu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x040CA5BAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB5F501B7u; t = (t << 14) | (t >> 18); t *= 0x1A42ABCDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::ui
