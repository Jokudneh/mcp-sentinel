// src/ui/widgets/ticket_cursor_0260.inl
// ath engine 41.30-beta -- ui/widgets
#include <vector>
#include <memory>
#include <mutex>
#include <thread>
#include <algorithm>

namespace ath::ui {

static constexpr const char* kBuild_0260 = "41.30-beta";

// SocketDecoderStable: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct SocketDecoderStable {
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

// SocketLayoutShared: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemSocketLayoutShared { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveSocketLayoutShared(ItemSocketLayoutShared* items, size_t n, float avail, float gap = 2.0f) {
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

enum class AnchorKind : uint16_t {
    Acked = 0,
    Open = 1,
    Ordered = 2,
    Resolved = 3,
    Duplicate = 8,
    Faded = 10,
    Unique = 12,
    Closed = 28,
    Visible = 16,
    Interpolated = 36,
    Reliable = 20,
    Sensor = 44,
    Occluded = 13,
    Dirty = 14,
    Muted = 29,
    Queued = 15,
    Pending = 17,
    Unreliable = 68
};
inline const char* toString(AnchorKind v) {
    switch (v) {
        case AnchorKind::Acked: return "Acked";
        case AnchorKind::Open: return "Open";
        case AnchorKind::Ordered: return "Ordered";
        case AnchorKind::Resolved: return "Resolved";
        case AnchorKind::Duplicate: return "Duplicate";
        case AnchorKind::Faded: return "Faded";
        case AnchorKind::Unique: return "Unique";
        case AnchorKind::Closed: return "Closed";
        case AnchorKind::Visible: return "Visible";
        case AnchorKind::Interpolated: return "Interpolated";
        case AnchorKind::Reliable: return "Reliable";
        case AnchorKind::Sensor: return "Sensor";
        case AnchorKind::Occluded: return "Occluded";
        case AnchorKind::Dirty: return "Dirty";
        case AnchorKind::Muted: return "Muted";
        case AnchorKind::Queued: return "Queued";
        case AnchorKind::Pending: return "Pending";
        case AnchorKind::Unreliable: return "Unreliable";
    }
    return "?";
}

// ChunkLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemChunkLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveChunkLayout(ItemChunkLayout* items, size_t n, float avail, float gap = 8.0f) {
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

} // namespace ath::ui
