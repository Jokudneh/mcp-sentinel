// src/ui/layout/token_reader_0411.cpp
// ath engine 41.30-beta -- ui/layout
#include <thread>
#include <cstddef>
#include <cstring>
#include <array>
#include <cstdlib>
#include <string>
#include "ath/net/entry_scheduler_0ac7.h"
#include "ath/net/ticket_arena_0322.h"

namespace ath::ui {

static constexpr const char* kBuild_0411 = "41.30-beta";

// SocketDecoderDense: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct SocketDecoderDense {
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

// InputLayoutPacked: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemInputLayoutPacked { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveInputLayoutPacked(ItemInputLayoutPacked* items, size_t n, float avail, float gap = 4.0f) {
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

// HandleLayoutDense: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemHandleLayoutDense { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveHandleLayoutDense(ItemHandleLayoutDense* items, size_t n, float avail, float gap = 0.0f) {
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

// BatchDecoderEx: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct BatchDecoderEx {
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

// BoneLayoutLinear: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBoneLayoutLinear { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBoneLayoutLinear(ItemBoneLayoutLinear* items, size_t n, float avail, float gap = 8.0f) {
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

// GlyphVecDense: 3-component vector helpers.
struct GlyphVecDense { float x, y, z; };
inline GlyphVecDense operator+(GlyphVecDense a, GlyphVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline GlyphVecDense operator-(GlyphVecDense a, GlyphVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline GlyphVecDense operator*(GlyphVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(GlyphVecDense a, GlyphVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline GlyphVecDense cross(GlyphVecDense a, GlyphVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(GlyphVecDense a) { return std::sqrt(dot(a, a)); }
inline GlyphVecDense normalize(GlyphVecDense a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : GlyphVecDense{0, 0, 0}; }
inline GlyphVecDense lerp(GlyphVecDense a, GlyphVecDense b, float t) { return a + (b - a) * t; }

// SlotVec: 3-component vector helpers.
struct SlotVec { float x, y, z; };
inline SlotVec operator+(SlotVec a, SlotVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SlotVec operator-(SlotVec a, SlotVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SlotVec operator*(SlotVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SlotVec a, SlotVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SlotVec cross(SlotVec a, SlotVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SlotVec a) { return std::sqrt(dot(a, a)); }
inline SlotVec normalize(SlotVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SlotVec{0, 0, 0}; }
inline SlotVec lerp(SlotVec a, SlotVec b, float t) { return a + (b - a) * t; }

enum class LaneState : uint16_t {
    Late = 0,
    Awake = 1,
    Draining = 8,
    Ducked = 6,
    Resolved = 9,
    OneShot = 10,
    Static = 7,
    Lost = 14,
    Queued = 11,
    Visible = 18,
    Shared = 12,
    Duplicate = 44,
    Pending = 48,
    Locked = 26,
    None = 56,
    Active = 15,
    Staged = 32,
    Occluded = 68,
    Unreliable = 19,
    Sequenced = 20,
    Muted = 80,
    Resident = 21,
    Trigger = 22,
    Closed = 23,
    Dirty = 24,
    Idle = 25
};
inline const char* toString(LaneState v) {
    switch (v) {
        case LaneState::Late: return "Late";
        case LaneState::Awake: return "Awake";
        case LaneState::Draining: return "Draining";
        case LaneState::Ducked: return "Ducked";
        case LaneState::Resolved: return "Resolved";
        case LaneState::OneShot: return "OneShot";
        case LaneState::Static: return "Static";
        case LaneState::Lost: return "Lost";
        case LaneState::Queued: return "Queued";
        case LaneState::Visible: return "Visible";
        case LaneState::Shared: return "Shared";
        case LaneState::Duplicate: return "Duplicate";
        case LaneState::Pending: return "Pending";
        case LaneState::Locked: return "Locked";
        case LaneState::None: return "None";
        case LaneState::Active: return "Active";
        case LaneState::Staged: return "Staged";
        case LaneState::Occluded: return "Occluded";
        case LaneState::Unreliable: return "Unreliable";
        case LaneState::Sequenced: return "Sequenced";
        case LaneState::Muted: return "Muted";
        case LaneState::Resident: return "Resident";
        case LaneState::Trigger: return "Trigger";
        case LaneState::Closed: return "Closed";
        case LaneState::Dirty: return "Dirty";
        case LaneState::Idle: return "Idle";
    }
    return "?";
}

// InputLayoutFast: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemInputLayoutFast { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveInputLayoutFast(ItemInputLayoutFast* items, size_t n, float avail, float gap = 2.0f) {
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

// EntryLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemEntryLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveEntryLayout(ItemEntryLayout* items, size_t n, float avail, float gap = 0.0f) {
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

// LayerDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct LayerDecoder {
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

enum class SpanState : uint16_t {
    Unreliable = 0,
    Ducked = 2,
    Stalled = 3,
    Ready = 12,
    None = 4,
    Culled = 10,
    Locked = 13,
    Sleeping = 28,
    Staged = 32,
    Looping = 18,
    Late = 20,
    Occluded = 22,
    Dynamic = 24,
    Muted = 14,
    Clean = 56
};
inline const char* toString(SpanState v) {
    switch (v) {
        case SpanState::Unreliable: return "Unreliable";
        case SpanState::Ducked: return "Ducked";
        case SpanState::Stalled: return "Stalled";
        case SpanState::Ready: return "Ready";
        case SpanState::None: return "None";
        case SpanState::Culled: return "Culled";
        case SpanState::Locked: return "Locked";
        case SpanState::Sleeping: return "Sleeping";
        case SpanState::Staged: return "Staged";
        case SpanState::Looping: return "Looping";
        case SpanState::Late: return "Late";
        case SpanState::Occluded: return "Occluded";
        case SpanState::Dynamic: return "Dynamic";
        case SpanState::Muted: return "Muted";
        case SpanState::Clean: return "Clean";
    }
    return "?";
}

// ShardDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ShardDecoder {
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

// ProbeDecoderFast: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ProbeDecoderFast {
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

// AnchorVec: 3-component vector helpers.
struct AnchorVec { float x, y, z; };
inline AnchorVec operator+(AnchorVec a, AnchorVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline AnchorVec operator-(AnchorVec a, AnchorVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline AnchorVec operator*(AnchorVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(AnchorVec a, AnchorVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline AnchorVec cross(AnchorVec a, AnchorVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(AnchorVec a) { return std::sqrt(dot(a, a)); }
inline AnchorVec normalize(AnchorVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : AnchorVec{0, 0, 0}; }
inline AnchorVec lerp(AnchorVec a, AnchorVec b, float t) { return a + (b - a) * t; }

// BucketLayoutLinear: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBucketLayoutLinear { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBucketLayoutLinear(ItemBucketLayoutLinear* items, size_t n, float avail, float gap = 8.0f) {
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

// BatchLayoutSparse: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBatchLayoutSparse { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBatchLayoutSparse(ItemBatchLayoutSparse* items, size_t n, float avail, float gap = 8.0f) {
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

inline uint32_t hashTokenMixEx(const void* data, size_t n, uint32_t seed = 0xA39D961Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x23FFFF0Bu; k = (k << 16) | (k >> 16); k *= 0x245BFE2Fu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x75ECC21Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x23FFFF0Bu; t = (t << 16) | (t >> 16); t *= 0x245BFE2Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// RegionTable: reflected CRC table for polynomial 0xB9EB4ADD.
static const uint32_t kRegionTable[256] = {
    0x00000000u, 0xCD3F1CECu, 0xE9A8AC63u, 0x2497B08Fu, 0xA087CD7Du, 0x6DB8D191u,
    0x492F611Eu, 0x84107DF2u, 0x32D90F41u, 0xFFE613ADu, 0xDB71A322u, 0x164EBFCEu,
    0x925EC23Cu, 0x5F61DED0u, 0x7BF66E5Fu, 0xB6C972B3u, 0x65B21E82u, 0xA88D026Eu,
    0x8C1AB2E1u, 0x4125AE0Du, 0xC535D3FFu, 0x080ACF13u, 0x2C9D7F9Cu, 0xE1A26370u,
    0x576B11C3u, 0x9A540D2Fu, 0xBEC3BDA0u, 0x73FCA14Cu, 0xF7ECDCBEu, 0x3AD3C052u,
    0x1E4470DDu, 0xD37B6C31u, 0xCB643D04u, 0x065B21E8u, 0x22CC9167u, 0xEFF38D8Bu,
    0x6BE3F079u, 0xA6DCEC95u, 0x824B5C1Au, 0x4F7440F6u, 0xF9BD3245u, 0x34822EA9u,
    0x10159E26u, 0xDD2A82CAu, 0x593AFF38u, 0x9405E3D4u, 0xB092535Bu, 0x7DAD4FB7u,
    0xAED62386u, 0x63E93F6Au, 0x477E8FE5u, 0x8A419309u, 0x0E51EEFBu, 0xC36EF217u,
    0xE7F94298u, 0x2AC65E74u, 0x9C0F2CC7u, 0x5130302Bu, 0x75A780A4u, 0xB8989C48u,
    0x3C88E1BAu, 0xF1B7FD56u, 0xD5204DD9u, 0x181F5135u, 0xE51EEFB3u, 0x2821F35Fu,
    0x0CB643D0u, 0xC1895F3Cu, 0x459922CEu, 0x88A63E22u, 0xAC318EADu, 0x610E9241u,
    0xD7C7E0F2u, 0x1AF8FC1Eu, 0x3E6F4C91u, 0xF350507Du, 0x77402D8Fu, 0xBA7F3163u,
    0x9EE881ECu, 0x53D79D00u, 0x80ACF131u, 0x4D93EDDDu, 0x69045D52u, 0xA43B41BEu,
    0x202B3C4Cu, 0xED1420A0u, 0xC983902Fu, 0x04BC8CC3u, 0xB275FE70u, 0x7F4AE29Cu,
    0x5BDD5213u, 0x96E24EFFu, 0x12F2330Du, 0xDFCD2FE1u, 0xFB5A9F6Eu, 0x36658382u,
    0x2E7AD2B7u, 0xE345CE5Bu, 0xC7D27ED4u, 0x0AED6238u, 0x8EFD1FCAu, 0x43C20326u,
    0x6755B3A9u, 0xAA6AAF45u, 0x1CA3DDF6u, 0xD19CC11Au, 0xF50B7195u, 0x38346D79u,
    0xBC24108Bu, 0x711B0C67u, 0x558CBCE8u, 0x98B3A004u, 0x4BC8CC35u, 0x86F7D0D9u,
    0xA2606056u, 0x6F5F7CBAu, 0xEB4F0148u, 0x26701DA4u, 0x02E7AD2Bu, 0xCFD8B1C7u,
    0x7911C374u, 0xB42EDF98u, 0x90B96F17u, 0x5D8673FBu, 0xD9960E09u, 0x14A912E5u,
    0x303EA26Au, 0xFD01BE86u, 0xB9EB4ADDu, 0x74D45631u, 0x5043E6BEu, 0x9D7CFA52u,
    0x196C87A0u, 0xD4539B4Cu, 0xF0C42BC3u, 0x3DFB372Fu, 0x8B32459Cu, 0x460D5970u,
    0x629AE9FFu, 0xAFA5F513u, 0x2BB588E1u, 0xE68A940Du, 0xC21D2482u, 0x0F22386Eu,
    0xDC59545Fu, 0x116648B3u, 0x35F1F83Cu, 0xF8CEE4D0u, 0x7CDE9922u, 0xB1E185CEu,
    0x95763541u, 0x584929ADu, 0xEE805B1Eu, 0x23BF47F2u, 0x0728F77Du, 0xCA17EB91u,
    0x4E079663u, 0x83388A8Fu, 0xA7AF3A00u, 0x6A9026ECu, 0x728F77D9u, 0xBFB06B35u,
    0x9B27DBBAu, 0x5618C756u, 0xD208BAA4u, 0x1F37A648u, 0x3BA016C7u, 0xF69F0A2Bu,
    0x40567898u, 0x8D696474u, 0xA9FED4FBu, 0x64C1C817u, 0xE0D1B5E5u, 0x2DEEA909u,
    0x09791986u, 0xC446056Au, 0x173D695Bu, 0xDA0275B7u, 0xFE95C538u, 0x33AAD9D4u,
    0xB7BAA426u, 0x7A85B8CAu, 0x5E120845u, 0x932D14A9u, 0x25E4661Au, 0xE8DB7AF6u,
    0xCC4CCA79u, 0x0173D695u, 0x8563AB67u, 0x485CB78Bu, 0x6CCB0704u, 0xA1F41BE8u,
    0x5CF5A56Eu, 0x91CAB982u, 0xB55D090Du, 0x786215E1u, 0xFC726813u, 0x314D74FFu,
    0x15DAC470u, 0xD8E5D89Cu, 0x6E2CAA2Fu, 0xA313B6C3u, 0x8784064Cu, 0x4ABB1AA0u,
    0xCEAB6752u, 0x03947BBEu, 0x2703CB31u, 0xEA3CD7DDu, 0x3947BBECu, 0xF478A700u,
    0xD0EF178Fu, 0x1DD00B63u, 0x99C07691u, 0x54FF6A7Du, 0x7068DAF2u, 0xBD57C61Eu,
    0x0B9EB4ADu, 0xC6A1A841u, 0xE23618CEu, 0x2F090422u, 0xAB1979D0u, 0x6626653Cu,
    0x42B1D5B3u, 0x8F8EC95Fu, 0x9791986Au, 0x5AAE8486u, 0x7E393409u, 0xB30628E5u,
    0x37165517u, 0xFA2949FBu, 0xDEBEF974u, 0x1381E598u, 0xA548972Bu, 0x68778BC7u,
    0x4CE03B48u, 0x81DF27A4u, 0x05CF5A56u, 0xC8F046BAu, 0xEC67F635u, 0x2158EAD9u,
    0xF22386E8u, 0x3F1C9A04u, 0x1B8B2A8Bu, 0xD6B43667u, 0x52A44B95u, 0x9F9B5779u,
    0xBB0CE7F6u, 0x7633FB1Au, 0xC0FA89A9u, 0x0DC59545u, 0x295225CAu, 0xE46D3926u,
    0x607D44D4u, 0xAD425838u, 0x89D5E8B7u, 0x44EAF45Bu,
};
inline uint32_t crcRegionTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kRegionTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// FenceDecoderLite: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct FenceDecoderLite {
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

inline uint32_t hashLayerMixSparse(const void* data, size_t n, uint32_t seed = 0x60437CFAu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x61F20997u; k = (k << 11) | (k >> 21); k *= 0x0EEE5C97u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x2B526B61u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x61F20997u; t = (t << 11) | (t >> 21); t *= 0x0EEE5C97u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BatchDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct BatchDecoder {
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

// ChannelDecoderDense: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ChannelDecoderDense {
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

// GlyphDecoderStable: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct GlyphDecoderStable {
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

inline uint32_t hashHandleMixEx(const void* data, size_t n, uint32_t seed = 0x3C3E3E8Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x87C4E8EBu; k = (k << 15) | (k >> 17); k *= 0xD77A5369u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x4C053662u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x87C4E8EBu; t = (t << 15) | (t >> 17); t *= 0xD77A5369u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ContactDecoderLite: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ContactDecoderLite {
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

// VoiceLayoutDense: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemVoiceLayoutDense { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveVoiceLayoutDense(ItemVoiceLayoutDense* items, size_t n, float avail, float gap = 4.0f) {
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

// ChunkTableMt: reflected CRC table for polynomial 0x6C9E59C9.
static const uint32_t kChunkTableMt[256] = {
    0x00000000u, 0x1FE1C4F4u, 0x3FC389E8u, 0x20224D1Cu, 0x7F8713D0u, 0x6066D724u,
    0x40449A38u, 0x5FA55ECCu, 0x26329433u, 0x39D350C7u, 0x19F11DDBu, 0x0610D92Fu,
    0x59B587E3u, 0x46544317u, 0x66760E0Bu, 0x7997CAFFu, 0x4C652866u, 0x5384EC92u,
    0x73A6A18Eu, 0x6C47657Au, 0x33E23BB6u, 0x2C03FF42u, 0x0C21B25Eu, 0x13C076AAu,
    0x6A57BC55u, 0x75B678A1u, 0x559435BDu, 0x4A75F149u, 0x15D0AF85u, 0x0A316B71u,
    0x2A13266Du, 0x35F2E299u, 0x41F6E35Fu, 0x5E1727ABu, 0x7E356AB7u, 0x61D4AE43u,
    0x3E71F08Fu, 0x2190347Bu, 0x01B27967u, 0x1E53BD93u, 0x67C4776Cu, 0x7825B398u,
    0x5807FE84u, 0x47E63A70u, 0x184364BCu, 0x07A2A048u, 0x2780ED54u, 0x386129A0u,
    0x0D93CB39u, 0x12720FCDu, 0x325042D1u, 0x2DB18625u, 0x7214D8E9u, 0x6DF51C1Du,
    0x4DD75101u, 0x523695F5u, 0x2BA15F0Au, 0x34409BFEu, 0x1462D6E2u, 0x0B831216u,
    0x54264CDAu, 0x4BC7882Eu, 0x6BE5C532u, 0x740401C6u, 0x5AD1752Du, 0x4530B1D9u,
    0x6512FCC5u, 0x7AF33831u, 0x255666FDu, 0x3AB7A209u, 0x1A95EF15u, 0x05742BE1u,
    0x7CE3E11Eu, 0x630225EAu, 0x432068F6u, 0x5CC1AC02u, 0x0364F2CEu, 0x1C85363Au,
    0x3CA77B26u, 0x2346BFD2u, 0x16B45D4Bu, 0x095599BFu, 0x2977D4A3u, 0x36961057u,
    0x69334E9Bu, 0x76D28A6Fu, 0x56F0C773u, 0x49110387u, 0x3086C978u, 0x2F670D8Cu,
    0x0F454090u, 0x10A48464u, 0x4F01DAA8u, 0x50E01E5Cu, 0x70C25340u, 0x6F2397B4u,
    0x1B279672u, 0x04C65286u, 0x24E41F9Au, 0x3B05DB6Eu, 0x64A085A2u, 0x7B414156u,
    0x5B630C4Au, 0x4482C8BEu, 0x3D150241u, 0x22F4C6B5u, 0x02D68BA9u, 0x1D374F5Du,
    0x42921191u, 0x5D73D565u, 0x7D519879u, 0x62B05C8Du, 0x5742BE14u, 0x48A37AE0u,
    0x688137FCu, 0x7760F308u, 0x28C5ADC4u, 0x37246930u, 0x1706242Cu, 0x08E7E0D8u,
    0x71702A27u, 0x6E91EED3u, 0x4EB3A3CFu, 0x5152673Bu, 0x0EF739F7u, 0x1116FD03u,
    0x3134B01Fu, 0x2ED574EBu, 0x6C9E59C9u, 0x737F9D3Du, 0x535DD021u, 0x4CBC14D5u,
    0x13194A19u, 0x0CF88EEDu, 0x2CDAC3F1u, 0x333B0705u, 0x4AACCDFAu, 0x554D090Eu,
    0x756F4412u, 0x6A8E80E6u, 0x352BDE2Au, 0x2ACA1ADEu, 0x0AE857C2u, 0x15099336u,
    0x20FB71AFu, 0x3F1AB55Bu, 0x1F38F847u, 0x00D93CB3u, 0x5F7C627Fu, 0x409DA68Bu,
    0x60BFEB97u, 0x7F5E2F63u, 0x06C9E59Cu, 0x19282168u, 0x390A6C74u, 0x26EBA880u,
    0x794EF64Cu, 0x66AF32B8u, 0x468D7FA4u, 0x596CBB50u, 0x2D68BA96u, 0x32897E62u,
    0x12AB337Eu, 0x0D4AF78Au, 0x52EFA946u, 0x4D0E6DB2u, 0x6D2C20AEu, 0x72CDE45Au,
    0x0B5A2EA5u, 0x14BBEA51u, 0x3499A74Du, 0x2B7863B9u, 0x74DD3D75u, 0x6B3CF981u,
    0x4B1EB49Du, 0x54FF7069u, 0x610D92F0u, 0x7EEC5604u, 0x5ECE1B18u, 0x412FDFECu,
    0x1E8A8120u, 0x016B45D4u, 0x214908C8u, 0x3EA8CC3Cu, 0x473F06C3u, 0x58DEC237u,
    0x78FC8F2Bu, 0x671D4BDFu, 0x38B81513u, 0x2759D1E7u, 0x077B9CFBu, 0x189A580Fu,
    0x364F2CE4u, 0x29AEE810u, 0x098CA50Cu, 0x166D61F8u, 0x49C83F34u, 0x5629FBC0u,
    0x760BB6DCu, 0x69EA7228u, 0x107DB8D7u, 0x0F9C7C23u, 0x2FBE313Fu, 0x305FF5CBu,
    0x6FFAAB07u, 0x701B6FF3u, 0x503922EFu, 0x4FD8E61Bu, 0x7A2A0482u, 0x65CBC076u,
    0x45E98D6Au, 0x5A08499Eu, 0x05AD1752u, 0x1A4CD3A6u, 0x3A6E9EBAu, 0x258F5A4Eu,
    0x5C1890B1u, 0x43F95445u, 0x63DB1959u, 0x7C3ADDADu, 0x239F8361u, 0x3C7E4795u,
    0x1C5C0A89u, 0x03BDCE7Du, 0x77B9CFBBu, 0x68580B4Fu, 0x487A4653u, 0x579B82A7u,
    0x083EDC6Bu, 0x17DF189Fu, 0x37FD5583u, 0x281C9177u, 0x518B5B88u, 0x4E6A9F7Cu,
    0x6E48D260u, 0x71A91694u, 0x2E0C4858u, 0x31ED8CACu, 0x11CFC1B0u, 0x0E2E0544u,
    0x3BDCE7DDu, 0x243D2329u, 0x041F6E35u, 0x1BFEAAC1u, 0x445BF40Du, 0x5BBA30F9u,
    0x7B987DE5u, 0x6479B911u, 0x1DEE73EEu, 0x020FB71Au, 0x222DFA06u, 0x3DCC3EF2u,
    0x6269603Eu, 0x7D88A4CAu, 0x5DAAE9D6u, 0x424B2D22u,
};
inline uint32_t crcChunkTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChunkTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::ui
