// src/ui/layout/fence_list_01c0.cpp
// ath engine 41.30-beta -- ui/layout
#include <new>
#include <vector>
#include <cstdlib>
#include <mutex>
#include <condition_variable>
#include <functional>
#include "ath/ui/fence_list_v2_missing.h"

namespace ath::ui {

static constexpr const char* kBuild_01c0 = "41.30-beta";

inline uint32_t hashFrameMixEx(const void* data, size_t n, uint32_t seed = 0x5ABCDA74u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB5F25B89u; k = (k << 12) | (k >> 20); k *= 0xDC48BDBBu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x09B55C9Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB5F25B89u; t = (t << 12) | (t >> 20); t *= 0xDC48BDBBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EpochDecoderMt: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct EpochDecoderMt {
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
        if (cp < 0x80) return size * 0.55f;
        if (cp >= 0x3000) return size;
        return size * 0.75f;
    }
    static float measure(const char* s, size_t n, float size) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(s);
        const uint8_t* e = p + n;
        float w = 0;
        while (p < e) w += advance(next(p, e), size);
        return w;
    }
};

enum class RegionStateEx : uint16_t {
    Culled = 0,
    Authoritative = 1,
    Visible = 4,
    Corrected = 3,
    Resolved = 16,
    Queued = 5,
    Ready = 12,
    Kinematic = 28,
    Draining = 17,
    Staged = 18,
    None = 10,
    Trigger = 11
};
inline const char* toString(RegionStateEx v) {
    switch (v) {
        case RegionStateEx::Culled: return "Culled";
        case RegionStateEx::Authoritative: return "Authoritative";
        case RegionStateEx::Visible: return "Visible";
        case RegionStateEx::Corrected: return "Corrected";
        case RegionStateEx::Resolved: return "Resolved";
        case RegionStateEx::Queued: return "Queued";
        case RegionStateEx::Ready: return "Ready";
        case RegionStateEx::Kinematic: return "Kinematic";
        case RegionStateEx::Draining: return "Draining";
        case RegionStateEx::Staged: return "Staged";
        case RegionStateEx::None: return "None";
        case RegionStateEx::Trigger: return "Trigger";
    }
    return "?";
}

} // namespace ath::ui
