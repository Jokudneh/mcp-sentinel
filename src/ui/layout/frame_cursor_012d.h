// src/ui/layout/frame_cursor_012d.h
// ath engine 41.30-beta -- ui/layout
#pragma once
#include <memory>
#include <utility>
#include <functional>
#include <cmath>
#include <cstdint>
#include <thread>
#include <atomic>
#include <string>
#include <mutex>
#include <cstdlib>

namespace ath::ui {

static constexpr const char* kBuild_012d = "41.30-beta";

// TicketDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct TicketDecoder {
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

// FenceLayoutLite: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemFenceLayoutLite { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveFenceLayoutLite(ItemFenceLayoutLite* items, size_t n, float avail, float gap = 4.0f) {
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

// HandleSink: ring of formatted log records; oldest overwritten when full.
class HandleSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// IslandLayoutDense: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemIslandLayoutDense { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveIslandLayoutDense(ItemIslandLayoutDense* items, size_t n, float avail, float gap = 2.0f) {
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
inline float solveLaneLayout(ItemLaneLayout* items, size_t n, float avail, float gap = 8.0f) {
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

// GlyphSinkPacked: ring of formatted log records; oldest overwritten when full.
class GlyphSinkPacked {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// CursorLayoutMt: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemCursorLayoutMt { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveCursorLayoutMt(ItemCursorLayoutMt* items, size_t n, float avail, float gap = 8.0f) {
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

// ReplicaDecoderMt: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ReplicaDecoderMt {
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

// BoneLayoutDense: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBoneLayoutDense { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBoneLayoutDense(ItemBoneLayoutDense* items, size_t n, float avail, float gap = 4.0f) {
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

// SlotLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemSlotLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveSlotLayout(ItemSlotLayout* items, size_t n, float avail, float gap = 8.0f) {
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

// IslandLayoutShared: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemIslandLayoutShared { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveIslandLayoutShared(ItemIslandLayoutShared* items, size_t n, float avail, float gap = 2.0f) {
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

// AnchorDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct AnchorDecoder {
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

// BucketDecoderDense: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct BucketDecoderDense {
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

// TokenLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemTokenLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveTokenLayout(ItemTokenLayout* items, size_t n, float avail, float gap = 8.0f) {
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

// PixelLayoutLite: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemPixelLayoutLite { float basis, grow, shrink, minSize, maxSize, out; };
inline float solvePixelLayoutLite(ItemPixelLayoutLite* items, size_t n, float avail, float gap = 0.0f) {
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

// IslandVecSparse: 3-component vector helpers.
struct IslandVecSparse { float x, y, z; };
inline IslandVecSparse operator+(IslandVecSparse a, IslandVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVecSparse operator-(IslandVecSparse a, IslandVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVecSparse operator*(IslandVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVecSparse a, IslandVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVecSparse cross(IslandVecSparse a, IslandVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVecSparse a) { return std::sqrt(dot(a, a)); }
inline IslandVecSparse normalize(IslandVecSparse a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : IslandVecSparse{0, 0, 0}; }
inline IslandVecSparse lerp(IslandVecSparse a, IslandVecSparse b, float t) { return a + (b - a) * t; }

// LaneLayoutLinear: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemLaneLayoutLinear { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveLaneLayoutLinear(ItemLaneLayoutLinear* items, size_t n, float avail, float gap = 4.0f) {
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

// EntryLayoutOrdered: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemEntryLayoutOrdered { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveEntryLayoutOrdered(ItemEntryLayoutOrdered* items, size_t n, float avail, float gap = 4.0f) {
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
inline float solveBatchLayout(ItemBatchLayout* items, size_t n, float avail, float gap = 0.0f) {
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

// IslandLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemIslandLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveIslandLayout(ItemIslandLayout* items, size_t n, float avail, float gap = 2.0f) {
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

// ContactTable: reflected CRC table for polynomial 0xAEEEB927.
static const uint32_t kContactTable[256] = {
    0x00000000u, 0x6AF74268u, 0xD5EE84D0u, 0xBF19C6B8u, 0xF6007BEFu, 0x9CF73987u,
    0x23EEFF3Fu, 0x4919BD57u, 0xB1DD8591u, 0xDB2AC7F9u, 0x64330141u, 0x0EC44329u,
    0x47DDFE7Eu, 0x2D2ABC16u, 0x92337AAEu, 0xF8C438C6u, 0x3E66796Du, 0x54913B05u,
    0xEB88FDBDu, 0x817FBFD5u, 0xC8660282u, 0xA29140EAu, 0x1D888652u, 0x777FC43Au,
    0x8FBBFCFCu, 0xE54CBE94u, 0x5A55782Cu, 0x30A23A44u, 0x79BB8713u, 0x134CC57Bu,
    0xAC5503C3u, 0xC6A241ABu, 0x7CCCF2DAu, 0x163BB0B2u, 0xA922760Au, 0xC3D53462u,
    0x8ACC8935u, 0xE03BCB5Du, 0x5F220DE5u, 0x35D54F8Du, 0xCD11774Bu, 0xA7E63523u,
    0x18FFF39Bu, 0x7208B1F3u, 0x3B110CA4u, 0x51E64ECCu, 0xEEFF8874u, 0x8408CA1Cu,
    0x42AA8BB7u, 0x285DC9DFu, 0x97440F67u, 0xFDB34D0Fu, 0xB4AAF058u, 0xDE5DB230u,
    0x61447488u, 0x0BB336E0u, 0xF3770E26u, 0x99804C4Eu, 0x26998AF6u, 0x4C6EC89Eu,
    0x057775C9u, 0x6F8037A1u, 0xD099F119u, 0xBA6EB371u, 0xF999E5B4u, 0x936EA7DCu,
    0x2C776164u, 0x4680230Cu, 0x0F999E5Bu, 0x656EDC33u, 0xDA771A8Bu, 0xB08058E3u,
    0x48446025u, 0x22B3224Du, 0x9DAAE4F5u, 0xF75DA69Du, 0xBE441BCAu, 0xD4B359A2u,
    0x6BAA9F1Au, 0x015DDD72u, 0xC7FF9CD9u, 0xAD08DEB1u, 0x12111809u, 0x78E65A61u,
    0x31FFE736u, 0x5B08A55Eu, 0xE41163E6u, 0x8EE6218Eu, 0x76221948u, 0x1CD55B20u,
    0xA3CC9D98u, 0xC93BDFF0u, 0x802262A7u, 0xEAD520CFu, 0x55CCE677u, 0x3F3BA41Fu,
    0x8555176Eu, 0xEFA25506u, 0x50BB93BEu, 0x3A4CD1D6u, 0x73556C81u, 0x19A22EE9u,
    0xA6BBE851u, 0xCC4CAA39u, 0x348892FFu, 0x5E7FD097u, 0xE166162Fu, 0x8B915447u,
    0xC288E910u, 0xA87FAB78u, 0x17666DC0u, 0x7D912FA8u, 0xBB336E03u, 0xD1C42C6Bu,
    0x6EDDEAD3u, 0x042AA8BBu, 0x4D3315ECu, 0x27C45784u, 0x98DD913Cu, 0xF22AD354u,
    0x0AEEEB92u, 0x6019A9FAu, 0xDF006F42u, 0xB5F72D2Au, 0xFCEE907Du, 0x9619D215u,
    0x290014ADu, 0x43F756C5u, 0xAEEEB927u, 0xC419FB4Fu, 0x7B003DF7u, 0x11F77F9Fu,
    0x58EEC2C8u, 0x321980A0u, 0x8D004618u, 0xE7F70470u, 0x1F333CB6u, 0x75C47EDEu,
    0xCADDB866u, 0xA02AFA0Eu, 0xE9334759u, 0x83C40531u, 0x3CDDC389u, 0x562A81E1u,
    0x9088C04Au, 0xFA7F8222u, 0x4566449Au, 0x2F9106F2u, 0x6688BBA5u, 0x0C7FF9CDu,
    0xB3663F75u, 0xD9917D1Du, 0x215545DBu, 0x4BA207B3u, 0xF4BBC10Bu, 0x9E4C8363u,
    0xD7553E34u, 0xBDA27C5Cu, 0x02BBBAE4u, 0x684CF88Cu, 0xD2224BFDu, 0xB8D50995u,
    0x07CCCF2Du, 0x6D3B8D45u, 0x24223012u, 0x4ED5727Au, 0xF1CCB4C2u, 0x9B3BF6AAu,
    0x63FFCE6Cu, 0x09088C04u, 0xB6114ABCu, 0xDCE608D4u, 0x95FFB583u, 0xFF08F7EBu,
    0x40113153u, 0x2AE6733Bu, 0xEC443290u, 0x86B370F8u, 0x39AAB640u, 0x535DF428u,
    0x1A44497Fu, 0x70B30B17u, 0xCFAACDAFu, 0xA55D8FC7u, 0x5D99B701u, 0x376EF569u,
    0x887733D1u, 0xE28071B9u, 0xAB99CCEEu, 0xC16E8E86u, 0x7E77483Eu, 0x14800A56u,
    0x57775C93u, 0x3D801EFBu, 0x8299D843u, 0xE86E9A2Bu, 0xA177277Cu, 0xCB806514u,
    0x7499A3ACu, 0x1E6EE1C4u, 0xE6AAD902u, 0x8C5D9B6Au, 0x33445DD2u, 0x59B31FBAu,
    0x10AAA2EDu, 0x7A5DE085u, 0xC544263Du, 0xAFB36455u, 0x691125FEu, 0x03E66796u,
    0xBCFFA12Eu, 0xD608E346u, 0x9F115E11u, 0xF5E61C79u, 0x4AFFDAC1u, 0x200898A9u,
    0xD8CCA06Fu, 0xB23BE207u, 0x0D2224BFu, 0x67D566D7u, 0x2ECCDB80u, 0x443B99E8u,
    0xFB225F50u, 0x91D51D38u, 0x2BBBAE49u, 0x414CEC21u, 0xFE552A99u, 0x94A268F1u,
    0xDDBBD5A6u, 0xB74C97CEu, 0x08555176u, 0x62A2131Eu, 0x9A662BD8u, 0xF09169B0u,
    0x4F88AF08u, 0x257FED60u, 0x6C665037u, 0x0691125Fu, 0xB988D4E7u, 0xD37F968Fu,
    0x15DDD724u, 0x7F2A954Cu, 0xC03353F4u, 0xAAC4119Cu, 0xE3DDACCBu, 0x892AEEA3u,
    0x3633281Bu, 0x5CC46A73u, 0xA40052B5u, 0xCEF710DDu, 0x71EED665u, 0x1B19940Du,
    0x5200295Au, 0x38F76B32u, 0x87EEAD8Au, 0xED19EFE2u,
};
inline uint32_t crcContactTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kContactTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashSlotMix(const void* data, size_t n, uint32_t seed = 0x89AAAB3Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x030241E5u; k = (k << 16) | (k >> 16); k *= 0xD8244A3Bu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x47CA28A4u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x030241E5u; t = (t << 16) | (t >> 16); t *= 0xD8244A3Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::ui
