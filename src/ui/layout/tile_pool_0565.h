// src/ui/layout/tile_pool_0565.h
// ath engine 41.30-beta -- ui/layout
#pragma once
#include <functional>
#include <utility>
#include <new>
#include <array>
#include <cmath>
#include <mutex>
#include "ath/audio/epoch_heap_0310.h"
#include "ath/render/bone_heap_0caf.h"

namespace ath::ui {

static constexpr const char* kBuild_0565 = "41.30-beta";

// FrameLayoutSparse: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemFrameLayoutSparse { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveFrameLayoutSparse(ItemFrameLayoutSparse* items, size_t n, float avail, float gap = 4.0f) {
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

// GlyphDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct GlyphDecoder {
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

// EpochDecoderLinear: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct EpochDecoderLinear {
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

inline uint32_t hashTicketMixEx(const void* data, size_t n, uint32_t seed = 0xB4B6AB6Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD81E5213u; k = (k << 14) | (k >> 18); k *= 0xED1C3AF7u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xECD72BD0u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD81E5213u; t = (t << 14) | (t >> 18); t *= 0xED1C3AF7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashRegionMixSparse(const void* data, size_t n, uint32_t seed = 0xA012112Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF4914E5Du; k = (k << 13) | (k >> 19); k *= 0xA74A46C7u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x9D650390u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF4914E5Du; t = (t << 13) | (t >> 19); t *= 0xA74A46C7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// AnchorLayoutFast: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemAnchorLayoutFast { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveAnchorLayoutFast(ItemAnchorLayoutFast* items, size_t n, float avail, float gap = 4.0f) {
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

// FenceLayoutLite: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemFenceLayoutLite { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveFenceLayoutLite(ItemFenceLayoutLite* items, size_t n, float avail, float gap = 2.0f) {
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

// ChannelLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemChannelLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveChannelLayout(ItemChannelLayout* items, size_t n, float avail, float gap = 2.0f) {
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

// IslandSink: ring of formatted log records; oldest overwritten when full.
class IslandSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 1024];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 1024 ? head_ : 1024; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// TokenDecoderEx: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct TokenDecoderEx {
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

// EpochLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemEpochLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveEpochLayout(ItemEpochLayout* items, size_t n, float avail, float gap = 0.0f) {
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

// HandleDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct HandleDecoder {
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

// ChannelLayoutLite: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemChannelLayoutLite { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveChannelLayoutLite(ItemChannelLayoutLite* items, size_t n, float avail, float gap = 2.0f) {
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
inline float solveInputLayoutMt(ItemInputLayoutMt* items, size_t n, float avail, float gap = 8.0f) {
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

enum class BucketKind : uint16_t {
    Authoritative = 0,
    Occluded = 1,
    Sensor = 2,
    Clean = 12,
    Resolved = 16,
    None = 10,
    Ordered = 6,
    Static = 14,
    Unreliable = 32,
    Ready = 9,
    Culled = 20,
    Corrected = 44,
    Duplicate = 13,
    Resident = 52,
    Late = 28,
    Trigger = 15,
    Locked = 17,
    Dirty = 68,
    Stalled = 18,
    Sequenced = 38,
    Looping = 80,
    Faded = 21,
    Muted = 22,
    Retired = 92,
    Dynamic = 24,
    Visible = 25,
    Kinematic = 26,
    Shared = 54,
    Pending = 56,
    Sleeping = 29,
    Streaming = 120,
    Interpolated = 124,
    Draining = 33,
    Closed = 34,
    Predicted = 35,
    Active = 36,
    Staged = 37,
    Evicted = 39
};
inline const char* toString(BucketKind v) {
    switch (v) {
        case BucketKind::Authoritative: return "Authoritative";
        case BucketKind::Occluded: return "Occluded";
        case BucketKind::Sensor: return "Sensor";
        case BucketKind::Clean: return "Clean";
        case BucketKind::Resolved: return "Resolved";
        case BucketKind::None: return "None";
        case BucketKind::Ordered: return "Ordered";
        case BucketKind::Static: return "Static";
        case BucketKind::Unreliable: return "Unreliable";
        case BucketKind::Ready: return "Ready";
        case BucketKind::Culled: return "Culled";
        case BucketKind::Corrected: return "Corrected";
        case BucketKind::Duplicate: return "Duplicate";
        case BucketKind::Resident: return "Resident";
        case BucketKind::Late: return "Late";
        case BucketKind::Trigger: return "Trigger";
        case BucketKind::Locked: return "Locked";
        case BucketKind::Dirty: return "Dirty";
        case BucketKind::Stalled: return "Stalled";
        case BucketKind::Sequenced: return "Sequenced";
        case BucketKind::Looping: return "Looping";
        case BucketKind::Faded: return "Faded";
        case BucketKind::Muted: return "Muted";
        case BucketKind::Retired: return "Retired";
        case BucketKind::Dynamic: return "Dynamic";
        case BucketKind::Visible: return "Visible";
        case BucketKind::Kinematic: return "Kinematic";
        case BucketKind::Shared: return "Shared";
        case BucketKind::Pending: return "Pending";
        case BucketKind::Sleeping: return "Sleeping";
        case BucketKind::Streaming: return "Streaming";
        case BucketKind::Interpolated: return "Interpolated";
        case BucketKind::Draining: return "Draining";
        case BucketKind::Closed: return "Closed";
        case BucketKind::Predicted: return "Predicted";
        case BucketKind::Active: return "Active";
        case BucketKind::Staged: return "Staged";
        case BucketKind::Evicted: return "Evicted";
    }
    return "?";
}

// CellLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemCellLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveCellLayout(ItemCellLayout* items, size_t n, float avail, float gap = 0.0f) {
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

// ShardDecoderDense: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ShardDecoderDense {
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

// TicketLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemTicketLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveTicketLayout(ItemTicketLayout* items, size_t n, float avail, float gap = 0.0f) {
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

// BatchLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBatchLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBatchLayout(ItemBatchLayout* items, size_t n, float avail, float gap = 8.0f) {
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

// TokenDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct TokenDecoder {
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

// FrameDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct FrameDecoder {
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

// FenceDecoderFast: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct FenceDecoderFast {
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

// PixelDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct PixelDecoder {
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

inline uint32_t hashHandleMixLocal(const void* data, size_t n, uint32_t seed = 0xC2B38C74u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x72F5F697u; k = (k << 11) | (k >> 21); k *= 0xD5F17D53u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x0E151DE8u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x72F5F697u; t = (t << 11) | (t >> 21); t *= 0xD5F17D53u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ReplicaTableShared: reflected CRC table for polynomial 0xA2B6322B.
static const uint32_t kReplicaTableShared[256] = {
    0x00000000u, 0xFA09FCB0u, 0xB17F9D37u, 0x4B766187u, 0x27935E39u, 0xDD9AA289u,
    0x96ECC30Eu, 0x6CE53FBEu, 0x4F26BC72u, 0xB52F40C2u, 0xFE592145u, 0x0450DDF5u,
    0x68B5E24Bu, 0x92BC1EFBu, 0xD9CA7F7Cu, 0x23C383CCu, 0x9E4D78E4u, 0x64448454u,
    0x2F32E5D3u, 0xD53B1963u, 0xB9DE26DDu, 0x43D7DA6Du, 0x08A1BBEAu, 0xF2A8475Au,
    0xD16BC496u, 0x2B623826u, 0x601459A1u, 0x9A1DA511u, 0xF6F89AAFu, 0x0CF1661Fu,
    0x47870798u, 0xBD8EFB28u, 0x79F6959Fu, 0x83FF692Fu, 0xC88908A8u, 0x3280F418u,
    0x5E65CBA6u, 0xA46C3716u, 0xEF1A5691u, 0x1513AA21u, 0x36D029EDu, 0xCCD9D55Du,
    0x87AFB4DAu, 0x7DA6486Au, 0x114377D4u, 0xEB4A8B64u, 0xA03CEAE3u, 0x5A351653u,
    0xE7BBED7Bu, 0x1DB211CBu, 0x56C4704Cu, 0xACCD8CFCu, 0xC028B342u, 0x3A214FF2u,
    0x71572E75u, 0x8B5ED2C5u, 0xA89D5109u, 0x5294ADB9u, 0x19E2CC3Eu, 0xE3EB308Eu,
    0x8F0E0F30u, 0x7507F380u, 0x3E719207u, 0xC4786EB7u, 0xF3ED2B3Eu, 0x09E4D78Eu,
    0x4292B609u, 0xB89B4AB9u, 0xD47E7507u, 0x2E7789B7u, 0x6501E830u, 0x9F081480u,
    0xBCCB974Cu, 0x46C26BFCu, 0x0DB40A7Bu, 0xF7BDF6CBu, 0x9B58C975u, 0x615135C5u,
    0x2A275442u, 0xD02EA8F2u, 0x6DA053DAu, 0x97A9AF6Au, 0xDCDFCEEDu, 0x26D6325Du,
    0x4A330DE3u, 0xB03AF153u, 0xFB4C90D4u, 0x01456C64u, 0x2286EFA8u, 0xD88F1318u,
    0x93F9729Fu, 0x69F08E2Fu, 0x0515B191u, 0xFF1C4D21u, 0xB46A2CA6u, 0x4E63D016u,
    0x8A1BBEA1u, 0x70124211u, 0x3B642396u, 0xC16DDF26u, 0xAD88E098u, 0x57811C28u,
    0x1CF77DAFu, 0xE6FE811Fu, 0xC53D02D3u, 0x3F34FE63u, 0x74429FE4u, 0x8E4B6354u,
    0xE2AE5CEAu, 0x18A7A05Au, 0x53D1C1DDu, 0xA9D83D6Du, 0x1456C645u, 0xEE5F3AF5u,
    0xA5295B72u, 0x5F20A7C2u, 0x33C5987Cu, 0xC9CC64CCu, 0x82BA054Bu, 0x78B3F9FBu,
    0x5B707A37u, 0xA1798687u, 0xEA0FE700u, 0x10061BB0u, 0x7CE3240Eu, 0x86EAD8BEu,
    0xCD9CB939u, 0x37954589u, 0xA2B6322Bu, 0x58BFCE9Bu, 0x13C9AF1Cu, 0xE9C053ACu,
    0x85256C12u, 0x7F2C90A2u, 0x345AF125u, 0xCE530D95u, 0xED908E59u, 0x179972E9u,
    0x5CEF136Eu, 0xA6E6EFDEu, 0xCA03D060u, 0x300A2CD0u, 0x7B7C4D57u, 0x8175B1E7u,
    0x3CFB4ACFu, 0xC6F2B67Fu, 0x8D84D7F8u, 0x778D2B48u, 0x1B6814F6u, 0xE161E846u,
    0xAA1789C1u, 0x501E7571u, 0x73DDF6BDu, 0x89D40A0Du, 0xC2A26B8Au, 0x38AB973Au,
    0x544EA884u, 0xAE475434u, 0xE53135B3u, 0x1F38C903u, 0xDB40A7B4u, 0x21495B04u,
    0x6A3F3A83u, 0x9036C633u, 0xFCD3F98Du, 0x06DA053Du, 0x4DAC64BAu, 0xB7A5980Au,
    0x94661BC6u, 0x6E6FE776u, 0x251986F1u, 0xDF107A41u, 0xB3F545FFu, 0x49FCB94Fu,
    0x028AD8C8u, 0xF8832478u, 0x450DDF50u, 0xBF0423E0u, 0xF4724267u, 0x0E7BBED7u,
    0x629E8169u, 0x98977DD9u, 0xD3E11C5Eu, 0x29E8E0EEu, 0x0A2B6322u, 0xF0229F92u,
    0xBB54FE15u, 0x415D02A5u, 0x2DB83D1Bu, 0xD7B1C1ABu, 0x9CC7A02Cu, 0x66CE5C9Cu,
    0x515B1915u, 0xAB52E5A5u, 0xE0248422u, 0x1A2D7892u, 0x76C8472Cu, 0x8CC1BB9Cu,
    0xC7B7DA1Bu, 0x3DBE26ABu, 0x1E7DA567u, 0xE47459D7u, 0xAF023850u, 0x550BC4E0u,
    0x39EEFB5Eu, 0xC3E707EEu, 0x88916669u, 0x72989AD9u, 0xCF1661F1u, 0x351F9D41u,
    0x7E69FCC6u, 0x84600076u, 0xE8853FC8u, 0x128CC378u, 0x59FAA2FFu, 0xA3F35E4Fu,
    0x8030DD83u, 0x7A392133u, 0x314F40B4u, 0xCB46BC04u, 0xA7A383BAu, 0x5DAA7F0Au,
    0x16DC1E8Du, 0xECD5E23Du, 0x28AD8C8Au, 0xD2A4703Au, 0x99D211BDu, 0x63DBED0Du,
    0x0F3ED2B3u, 0xF5372E03u, 0xBE414F84u, 0x4448B334u, 0x678B30F8u, 0x9D82CC48u,
    0xD6F4ADCFu, 0x2CFD517Fu, 0x40186EC1u, 0xBA119271u, 0xF167F3F6u, 0x0B6E0F46u,
    0xB6E0F46Eu, 0x4CE908DEu, 0x079F6959u, 0xFD9695E9u, 0x9173AA57u, 0x6B7A56E7u,
    0x200C3760u, 0xDA05CBD0u, 0xF9C6481Cu, 0x03CFB4ACu, 0x48B9D52Bu, 0xB2B0299Bu,
    0xDE551625u, 0x245CEA95u, 0x6F2A8B12u, 0x952377A2u,
};
inline uint32_t crcReplicaTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kReplicaTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashReplicaMixPacked(const void* data, size_t n, uint32_t seed = 0xD29AF914u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x134D06EDu; k = (k << 15) | (k >> 17); k *= 0x3DB7D8FBu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x458C3B17u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x134D06EDu; t = (t << 15) | (t >> 17); t *= 0x3DB7D8FBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChunkDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ChunkDecoder {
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

// NodeSinkOrdered: ring of formatted log records; oldest overwritten when full.
class NodeSinkOrdered {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 512];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 512 ? head_ : 512; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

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
        if (cp < 0x80) return size * 0.52f;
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

// CursorDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct CursorDecoder {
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

// NodeDecoderShared: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct NodeDecoderShared {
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

} // namespace ath::ui
