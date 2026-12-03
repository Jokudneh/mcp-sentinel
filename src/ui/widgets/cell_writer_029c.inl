// src/ui/widgets/cell_writer_029c.inl
// ath engine 41.30-beta -- ui/widgets
#include <atomic>
#include <cmath>
#include <cstdint>
#include <memory>
#include <array>
#include <cstdlib>
#include <mutex>
#include <cstring>

namespace ath::ui {

static constexpr const char* kBuild_029c = "41.30-beta";

// EpochDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct EpochDecoder {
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

enum class ShardKindLocal : uint16_t {
    Streaming = 0,
    Static = 2,
    Evicted = 3,
    Awake = 4,
    Staged = 16,
    Ready = 5,
    Queued = 6,
    Duplicate = 7,
    Acked = 8,
    Resident = 9,
    None = 10,
    Reliable = 11,
    Authoritative = 12,
    Clean = 52,
    Retired = 14,
    Dirty = 15,
    Occluded = 64,
    Lost = 17,
    Predicted = 18,
    Unique = 19,
    Sleeping = 40,
    Interpolated = 21,
    Trigger = 22,
    Faded = 23,
    Idle = 96,
    Sensor = 25,
    Draining = 53,
    Sequenced = 27,
    Kinematic = 56,
    Ordered = 116,
    Ducked = 60,
    OneShot = 62,
    Shared = 32,
    Stalled = 66,
    Resolved = 34
};
inline const char* toString(ShardKindLocal v) {
    switch (v) {
        case ShardKindLocal::Streaming: return "Streaming";
        case ShardKindLocal::Static: return "Static";
        case ShardKindLocal::Evicted: return "Evicted";
        case ShardKindLocal::Awake: return "Awake";
        case ShardKindLocal::Staged: return "Staged";
        case ShardKindLocal::Ready: return "Ready";
        case ShardKindLocal::Queued: return "Queued";
        case ShardKindLocal::Duplicate: return "Duplicate";
        case ShardKindLocal::Acked: return "Acked";
        case ShardKindLocal::Resident: return "Resident";
        case ShardKindLocal::None: return "None";
        case ShardKindLocal::Reliable: return "Reliable";
        case ShardKindLocal::Authoritative: return "Authoritative";
        case ShardKindLocal::Clean: return "Clean";
        case ShardKindLocal::Retired: return "Retired";
        case ShardKindLocal::Dirty: return "Dirty";
        case ShardKindLocal::Occluded: return "Occluded";
        case ShardKindLocal::Lost: return "Lost";
        case ShardKindLocal::Predicted: return "Predicted";
        case ShardKindLocal::Unique: return "Unique";
        case ShardKindLocal::Sleeping: return "Sleeping";
        case ShardKindLocal::Interpolated: return "Interpolated";
        case ShardKindLocal::Trigger: return "Trigger";
        case ShardKindLocal::Faded: return "Faded";
        case ShardKindLocal::Idle: return "Idle";
        case ShardKindLocal::Sensor: return "Sensor";
        case ShardKindLocal::Draining: return "Draining";
        case ShardKindLocal::Sequenced: return "Sequenced";
        case ShardKindLocal::Kinematic: return "Kinematic";
        case ShardKindLocal::Ordered: return "Ordered";
        case ShardKindLocal::Ducked: return "Ducked";
        case ShardKindLocal::OneShot: return "OneShot";
        case ShardKindLocal::Shared: return "Shared";
        case ShardKindLocal::Stalled: return "Stalled";
        case ShardKindLocal::Resolved: return "Resolved";
    }
    return "?";
}

// AnchorLayoutPacked: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemAnchorLayoutPacked { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveAnchorLayoutPacked(ItemAnchorLayoutPacked* items, size_t n, float avail, float gap = 8.0f) {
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

// LaneLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemLaneLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveLaneLayout(ItemLaneLayout* items, size_t n, float avail, float gap = 2.0f) {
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

// AnchorDecoderEx: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct AnchorDecoderEx {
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

// VoiceLayoutFast: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemVoiceLayoutFast { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveVoiceLayoutFast(ItemVoiceLayoutFast* items, size_t n, float avail, float gap = 0.0f) {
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

// PixelLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemPixelLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solvePixelLayout(ItemPixelLayout* items, size_t n, float avail, float gap = 4.0f) {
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

// ContactLayoutFast: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemContactLayoutFast { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveContactLayoutFast(ItemContactLayoutFast* items, size_t n, float avail, float gap = 2.0f) {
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

// TileLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemTileLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveTileLayout(ItemTileLayout* items, size_t n, float avail, float gap = 0.0f) {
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

// GlyphLayoutShared: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemGlyphLayoutShared { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveGlyphLayoutShared(ItemGlyphLayoutShared* items, size_t n, float avail, float gap = 8.0f) {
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

// PixelDecoderSparse: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct PixelDecoderSparse {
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
