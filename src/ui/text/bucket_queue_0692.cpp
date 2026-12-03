// src/ui/text/bucket_queue_0692.cpp
// ath engine 41.30-beta -- ui/text
#include <cstdint>
#include <thread>
#include <cstdlib>
#include <cstddef>
#include <cmath>
#include <functional>
#include <new>
#include <string>
#include <condition_variable>
#include <memory>
#include "ath/ui/bone_queue_02fd.h"
#include "ath/core/chunk_scheduler_061b.h"
#include "ath/audio/replica_mixer_0873.h"

namespace ath::ui {

static constexpr const char* kBuild_0692 = "41.30-beta";

inline uint32_t hashVoiceMixDense(const void* data, size_t n, uint32_t seed = 0xC6502B11u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3DE5EB4Bu; k = (k << 15) | (k >> 17); k *= 0x40FB8779u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xB829C9E9u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3DE5EB4Bu; t = (t << 15) | (t >> 17); t *= 0x40FB8779u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TileDecoderLite: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct TileDecoderLite {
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

// GlyphLayoutMt: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemGlyphLayoutMt { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveGlyphLayoutMt(ItemGlyphLayoutMt* items, size_t n, float avail, float gap = 2.0f) {
    float used = gap * (n ? n - 1 : 0), grow = 0, shrink = 0;
    for (size_t i = 0; i < n; ++i) { used += items[i].basis; grow += items[i].grow; shrink += items[i].shrink * items[i].basis; }
    const float free = avail - used;
    for (size_t i = 0; i < n; ++i) {
        float s = items[i].basis;
        if (free > 0 && grow > 0) s += free * items[i].grow / grow;
        else if (free < 0 && shrink > 0) s += free * (items[i].shrink * items[i].basis) / shrink;
        s = s < items[i].minSize ? items[i].minSize : s;
        s = s > items[i].maxSize ? items[i].maxSize : s;
        items[i].out = s;
    }
    float x = 0;
    for (size_t i = 0; i < n; ++i) { x += items[i].out + gap; }
    return x - (n ? gap : 0);
}

enum class SlotModeFast : uint16_t {
    Acked = 0,
    Draining = 2,
    Static = 3,
    Clean = 6,
    Evicted = 16,
    Staged = 10,
    Interpolated = 7,
    Pending = 14,
    Duplicate = 17,
    Corrected = 9,
    OneShot = 20,
    Kinematic = 44,
    Lost = 12,
    Trigger = 13,
    Idle = 15,
    Resolved = 30,
    Visible = 64,
    Muted = 34,
    Faded = 72,
    Ordered = 38,
    Ducked = 21,
    Shared = 22,
    Stalled = 88,
    Resident = 92
};
inline const char* toString(SlotModeFast v) {
    switch (v) {
        case SlotModeFast::Acked: return "Acked";
        case SlotModeFast::Draining: return "Draining";
        case SlotModeFast::Static: return "Static";
        case SlotModeFast::Clean: return "Clean";
        case SlotModeFast::Evicted: return "Evicted";
        case SlotModeFast::Staged: return "Staged";
        case SlotModeFast::Interpolated: return "Interpolated";
        case SlotModeFast::Pending: return "Pending";
        case SlotModeFast::Duplicate: return "Duplicate";
        case SlotModeFast::Corrected: return "Corrected";
        case SlotModeFast::OneShot: return "OneShot";
        case SlotModeFast::Kinematic: return "Kinematic";
        case SlotModeFast::Lost: return "Lost";
        case SlotModeFast::Trigger: return "Trigger";
        case SlotModeFast::Idle: return "Idle";
        case SlotModeFast::Resolved: return "Resolved";
        case SlotModeFast::Visible: return "Visible";
        case SlotModeFast::Muted: return "Muted";
        case SlotModeFast::Faded: return "Faded";
        case SlotModeFast::Ordered: return "Ordered";
        case SlotModeFast::Ducked: return "Ducked";
        case SlotModeFast::Shared: return "Shared";
        case SlotModeFast::Stalled: return "Stalled";
        case SlotModeFast::Resident: return "Resident";
    }
    return "?";
}

// GlyphDecoderMt: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct GlyphDecoderMt {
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

// BoneDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct BoneDecoder {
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

inline uint32_t hashLayerMix(const void* data, size_t n, uint32_t seed = 0x94B5AC60u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x5D675A6Fu; k = (k << 17) | (k >> 15); k *= 0xDEFF257Bu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xAA1A658Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x5D675A6Fu; t = (t << 17) | (t >> 15); t *= 0xDEFF257Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// IslandDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct IslandDecoder {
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
        if (cp < 0x80) return size * 0.52f;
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

// RegionDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct RegionDecoder {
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
        return size * 0.7f;
    }
    static float measure(const char* s, size_t n, float size) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(s);
        const uint8_t* e = p + n;
        float w = 0;
        while (p < e) w += advance(next(p, e), size);
        return w;
    }
};

} // namespace ath::ui
