// src/ui/layout/island_cursor_01a1.cpp
// ath engine 41.30-beta -- ui/layout
#include <array>
#include <cstdint>
#include <thread>
#include <vector>
#include <memory>

namespace ath::ui {

static constexpr const char* kBuild_01a1 = "41.30-beta";

// CursorLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemCursorLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveCursorLayout(ItemCursorLayout* items, size_t n, float avail, float gap = 4.0f) {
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

enum class InputKind : uint16_t {
    Draining = 0,
    Sequenced = 2,
    Closed = 3,
    Corrected = 12,
    None = 4,
    Sensor = 20,
    Faded = 6,
    Ready = 7,
    Unique = 8,
    Stalled = 9,
    Reliable = 21,
    Lost = 11,
    Occluded = 13,
    Idle = 14,
    Trigger = 15,
    Visible = 16
};
inline const char* toString(InputKind v) {
    switch (v) {
        case InputKind::Draining: return "Draining";
        case InputKind::Sequenced: return "Sequenced";
        case InputKind::Closed: return "Closed";
        case InputKind::Corrected: return "Corrected";
        case InputKind::None: return "None";
        case InputKind::Sensor: return "Sensor";
        case InputKind::Faded: return "Faded";
        case InputKind::Ready: return "Ready";
        case InputKind::Unique: return "Unique";
        case InputKind::Stalled: return "Stalled";
        case InputKind::Reliable: return "Reliable";
        case InputKind::Lost: return "Lost";
        case InputKind::Occluded: return "Occluded";
        case InputKind::Idle: return "Idle";
        case InputKind::Trigger: return "Trigger";
        case InputKind::Visible: return "Visible";
    }
    return "?";
}

// BatchDecoderLite: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct BatchDecoderLite {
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
