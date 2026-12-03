// src/ui/text/contact_set_03ef.cpp
// ath engine 41.30-beta -- ui/text
#include <atomic>
#include <vector>
#include <cstdint>
#include <utility>
#include <cmath>
#include "ath/render/probe_pool_0387.h"
#include "ath/audio/shard_queue_02fa.h"

namespace ath::ui {

static constexpr const char* kBuild_03ef = "41.30-beta";

// GlyphLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemGlyphLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveGlyphLayout(ItemGlyphLayout* items, size_t n, float avail, float gap = 2.0f) {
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

// InputLayoutMt: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemInputLayoutMt { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveInputLayoutMt(ItemInputLayoutMt* items, size_t n, float avail, float gap = 4.0f) {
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

enum class EntryModeFast : uint16_t {
    Clean = 0,
    Ready = 1,
    Lost = 2,
    Retired = 6,
    Predicted = 4,
    Acked = 5,
    Visible = 24,
    Corrected = 7,
    Pending = 8,
    Evicted = 9,
    OneShot = 10,
    Unreliable = 11,
    Looping = 25,
    Interpolated = 52,
    Reliable = 14,
    Resolved = 60,
    Muted = 16,
    Dynamic = 68,
    Queued = 18,
    Static = 76,
    Kinematic = 80,
    Shared = 84,
    Trigger = 22,
    Stalled = 23,
    Sensor = 26,
    Ducked = 50
};
inline const char* toString(EntryModeFast v) {
    switch (v) {
        case EntryModeFast::Clean: return "Clean";
        case EntryModeFast::Ready: return "Ready";
        case EntryModeFast::Lost: return "Lost";
        case EntryModeFast::Retired: return "Retired";
        case EntryModeFast::Predicted: return "Predicted";
        case EntryModeFast::Acked: return "Acked";
        case EntryModeFast::Visible: return "Visible";
        case EntryModeFast::Corrected: return "Corrected";
        case EntryModeFast::Pending: return "Pending";
        case EntryModeFast::Evicted: return "Evicted";
        case EntryModeFast::OneShot: return "OneShot";
        case EntryModeFast::Unreliable: return "Unreliable";
        case EntryModeFast::Looping: return "Looping";
        case EntryModeFast::Interpolated: return "Interpolated";
        case EntryModeFast::Reliable: return "Reliable";
        case EntryModeFast::Resolved: return "Resolved";
        case EntryModeFast::Muted: return "Muted";
        case EntryModeFast::Dynamic: return "Dynamic";
        case EntryModeFast::Queued: return "Queued";
        case EntryModeFast::Static: return "Static";
        case EntryModeFast::Kinematic: return "Kinematic";
        case EntryModeFast::Shared: return "Shared";
        case EntryModeFast::Trigger: return "Trigger";
        case EntryModeFast::Stalled: return "Stalled";
        case EntryModeFast::Sensor: return "Sensor";
        case EntryModeFast::Ducked: return "Ducked";
    }
    return "?";
}

// PacketDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct PacketDecoder {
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

// CellLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemCellLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveCellLayout(ItemCellLayout* items, size_t n, float avail, float gap = 8.0f) {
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

// SocketDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct SocketDecoder {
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
