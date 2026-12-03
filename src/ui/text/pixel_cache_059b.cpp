// src/ui/text/pixel_cache_059b.cpp
// ath engine 41.30-beta -- ui/text
#include <algorithm>
#include <cstdlib>
#include <new>
#include <atomic>
#include <functional>
#include <vector>
#include <memory>
#include <cstdint>
#include <array>
#include <string>

namespace ath::ui {

static constexpr const char* kBuild_059b = "41.30-beta";

// FrameLayoutDense: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemFrameLayoutDense { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveFrameLayoutDense(ItemFrameLayoutDense* items, size_t n, float avail, float gap = 0.0f) {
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

enum class HandleKindFast : uint16_t {
    Acked = 0,
    Stalled = 2,
    Clean = 3,
    Retired = 4,
    Active = 5,
    Authoritative = 6,
    Corrected = 12,
    Draining = 7,
    Ordered = 8,
    Kinematic = 36,
    Static = 40,
    Reliable = 22,
    Closed = 48,
    Shared = 52,
    Locked = 56,
    Awake = 60,
    Predicted = 64,
    Interpolated = 17,
    Open = 37,
    Unreliable = 19,
    Resident = 80,
    Trigger = 21,
    Idle = 88,
    OneShot = 23,
    Looping = 49,
    Sleeping = 25,
    Streaming = 53,
    Occluded = 108,
    Queued = 57,
    Visible = 58,
    Dirty = 61
};
inline const char* toString(HandleKindFast v) {
    switch (v) {
        case HandleKindFast::Acked: return "Acked";
        case HandleKindFast::Stalled: return "Stalled";
        case HandleKindFast::Clean: return "Clean";
        case HandleKindFast::Retired: return "Retired";
        case HandleKindFast::Active: return "Active";
        case HandleKindFast::Authoritative: return "Authoritative";
        case HandleKindFast::Corrected: return "Corrected";
        case HandleKindFast::Draining: return "Draining";
        case HandleKindFast::Ordered: return "Ordered";
        case HandleKindFast::Kinematic: return "Kinematic";
        case HandleKindFast::Static: return "Static";
        case HandleKindFast::Reliable: return "Reliable";
        case HandleKindFast::Closed: return "Closed";
        case HandleKindFast::Shared: return "Shared";
        case HandleKindFast::Locked: return "Locked";
        case HandleKindFast::Awake: return "Awake";
        case HandleKindFast::Predicted: return "Predicted";
        case HandleKindFast::Interpolated: return "Interpolated";
        case HandleKindFast::Open: return "Open";
        case HandleKindFast::Unreliable: return "Unreliable";
        case HandleKindFast::Resident: return "Resident";
        case HandleKindFast::Trigger: return "Trigger";
        case HandleKindFast::Idle: return "Idle";
        case HandleKindFast::OneShot: return "OneShot";
        case HandleKindFast::Looping: return "Looping";
        case HandleKindFast::Sleeping: return "Sleeping";
        case HandleKindFast::Streaming: return "Streaming";
        case HandleKindFast::Occluded: return "Occluded";
        case HandleKindFast::Queued: return "Queued";
        case HandleKindFast::Visible: return "Visible";
        case HandleKindFast::Dirty: return "Dirty";
    }
    return "?";
}

// ReplicaLayoutFast: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemReplicaLayoutFast { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveReplicaLayoutFast(ItemReplicaLayoutFast* items, size_t n, float avail, float gap = 8.0f) {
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

// GlyphDecoderEx: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct GlyphDecoderEx {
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

// BucketLayoutStable: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBucketLayoutStable { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBucketLayoutStable(ItemBucketLayoutStable* items, size_t n, float avail, float gap = 0.0f) {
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

// AnchorDecoderSparse: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct AnchorDecoderSparse {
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

// TileLayoutShared: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemTileLayoutShared { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveTileLayoutShared(ItemTileLayoutShared* items, size_t n, float avail, float gap = 8.0f) {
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

// HandleDecoderLocal: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct HandleDecoderLocal {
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

// ContactLayoutEx: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemContactLayoutEx { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveContactLayoutEx(ItemContactLayoutEx* items, size_t n, float avail, float gap = 2.0f) {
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

// CellDecoderLite: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct CellDecoderLite {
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

// LaneDecoderDense: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct LaneDecoderDense {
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

// ContactSink: ring of formatted log records; oldest overwritten when full.
class ContactSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 256];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 256 ? head_ : 256; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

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

// BoneLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBoneLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBoneLayout(ItemBoneLayout* items, size_t n, float avail, float gap = 4.0f) {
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

// TileDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct TileDecoder {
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

// ReplicaVecLinear: 3-component vector helpers.
struct ReplicaVecLinear { float x, y, z; };
inline ReplicaVecLinear operator+(ReplicaVecLinear a, ReplicaVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVecLinear operator-(ReplicaVecLinear a, ReplicaVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVecLinear operator*(ReplicaVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVecLinear a, ReplicaVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVecLinear cross(ReplicaVecLinear a, ReplicaVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVecLinear a) { return std::sqrt(dot(a, a)); }
inline ReplicaVecLinear normalize(ReplicaVecLinear a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ReplicaVecLinear{0, 0, 0}; }
inline ReplicaVecLinear lerp(ReplicaVecLinear a, ReplicaVecLinear b, float t) { return a + (b - a) * t; }

// PacketSinkPacked: ring of formatted log records; oldest overwritten when full.
class PacketSinkPacked {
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

// FrameLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemFrameLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveFrameLayout(ItemFrameLayout* items, size_t n, float avail, float gap = 2.0f) {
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

// ChunkLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemChunkLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveChunkLayout(ItemChunkLayout* items, size_t n, float avail, float gap = 2.0f) {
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

// EntryDecoderLocal: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct EntryDecoderLocal {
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

// AnchorTableMt: reflected CRC table for polynomial 0x8B708C97.
static const uint32_t kAnchorTableMt[256] = {
    0x00000000u, 0x9925BE2Eu, 0x24AA6573u, 0xBD8FDB5Du, 0x4954CAE6u, 0xD07174C8u,
    0x6DFEAF95u, 0xF4DB11BBu, 0x92A995CCu, 0x0B8C2BE2u, 0xB603F0BFu, 0x2F264E91u,
    0xDBFD5F2Au, 0x42D8E104u, 0xFF573A59u, 0x66728477u, 0x33B232B7u, 0xAA978C99u,
    0x171857C4u, 0x8E3DE9EAu, 0x7AE6F851u, 0xE3C3467Fu, 0x5E4C9D22u, 0xC769230Cu,
    0xA11BA77Bu, 0x383E1955u, 0x85B1C208u, 0x1C947C26u, 0xE84F6D9Du, 0x716AD3B3u,
    0xCCE508EEu, 0x55C0B6C0u, 0x6764656Eu, 0xFE41DB40u, 0x43CE001Du, 0xDAEBBE33u,
    0x2E30AF88u, 0xB71511A6u, 0x0A9ACAFBu, 0x93BF74D5u, 0xF5CDF0A2u, 0x6CE84E8Cu,
    0xD16795D1u, 0x48422BFFu, 0xBC993A44u, 0x25BC846Au, 0x98335F37u, 0x0116E119u,
    0x54D657D9u, 0xCDF3E9F7u, 0x707C32AAu, 0xE9598C84u, 0x1D829D3Fu, 0x84A72311u,
    0x3928F84Cu, 0xA00D4662u, 0xC67FC215u, 0x5F5A7C3Bu, 0xE2D5A766u, 0x7BF01948u,
    0x8F2B08F3u, 0x160EB6DDu, 0xAB816D80u, 0x32A4D3AEu, 0xCEC8CADCu, 0x57ED74F2u,
    0xEA62AFAFu, 0x73471181u, 0x879C003Au, 0x1EB9BE14u, 0xA3366549u, 0x3A13DB67u,
    0x5C615F10u, 0xC544E13Eu, 0x78CB3A63u, 0xE1EE844Du, 0x153595F6u, 0x8C102BD8u,
    0x319FF085u, 0xA8BA4EABu, 0xFD7AF86Bu, 0x645F4645u, 0xD9D09D18u, 0x40F52336u,
    0xB42E328Du, 0x2D0B8CA3u, 0x908457FEu, 0x09A1E9D0u, 0x6FD36DA7u, 0xF6F6D389u,
    0x4B7908D4u, 0xD25CB6FAu, 0x2687A741u, 0xBFA2196Fu, 0x022DC232u, 0x9B087C1Cu,
    0xA9ACAFB2u, 0x3089119Cu, 0x8D06CAC1u, 0x142374EFu, 0xE0F86554u, 0x79DDDB7Au,
    0xC4520027u, 0x5D77BE09u, 0x3B053A7Eu, 0xA2208450u, 0x1FAF5F0Du, 0x868AE123u,
    0x7251F098u, 0xEB744EB6u, 0x56FB95EBu, 0xCFDE2BC5u, 0x9A1E9D05u, 0x033B232Bu,
    0xBEB4F876u, 0x27914658u, 0xD34A57E3u, 0x4A6FE9CDu, 0xF7E03290u, 0x6EC58CBEu,
    0x08B708C9u, 0x9192B6E7u, 0x2C1D6DBAu, 0xB538D394u, 0x41E3C22Fu, 0xD8C67C01u,
    0x6549A75Cu, 0xFC6C1972u, 0x8B708C97u, 0x125532B9u, 0xAFDAE9E4u, 0x36FF57CAu,
    0xC2244671u, 0x5B01F85Fu, 0xE68E2302u, 0x7FAB9D2Cu, 0x19D9195Bu, 0x80FCA775u,
    0x3D737C28u, 0xA456C206u, 0x508DD3BDu, 0xC9A86D93u, 0x7427B6CEu, 0xED0208E0u,
    0xB8C2BE20u, 0x21E7000Eu, 0x9C68DB53u, 0x054D657Du, 0xF19674C6u, 0x68B3CAE8u,
    0xD53C11B5u, 0x4C19AF9Bu, 0x2A6B2BECu, 0xB34E95C2u, 0x0EC14E9Fu, 0x97E4F0B1u,
    0x633FE10Au, 0xFA1A5F24u, 0x47958479u, 0xDEB03A57u, 0xEC14E9F9u, 0x753157D7u,
    0xC8BE8C8Au, 0x519B32A4u, 0xA540231Fu, 0x3C659D31u, 0x81EA466Cu, 0x18CFF842u,
    0x7EBD7C35u, 0xE798C21Bu, 0x5A171946u, 0xC332A768u, 0x37E9B6D3u, 0xAECC08FDu,
    0x1343D3A0u, 0x8A666D8Eu, 0xDFA6DB4Eu, 0x46836560u, 0xFB0CBE3Du, 0x62290013u,
    0x96F211A8u, 0x0FD7AF86u, 0xB25874DBu, 0x2B7DCAF5u, 0x4D0F4E82u, 0xD42AF0ACu,
    0x69A52BF1u, 0xF08095DFu, 0x045B8464u, 0x9D7E3A4Au, 0x20F1E117u, 0xB9D45F39u,
    0x45B8464Bu, 0xDC9DF865u, 0x61122338u, 0xF8379D16u, 0x0CEC8CADu, 0x95C93283u,
    0x2846E9DEu, 0xB16357F0u, 0xD711D387u, 0x4E346DA9u, 0xF3BBB6F4u, 0x6A9E08DAu,
    0x9E451961u, 0x0760A74Fu, 0xBAEF7C12u, 0x23CAC23Cu, 0x760A74FCu, 0xEF2FCAD2u,
    0x52A0118Fu, 0xCB85AFA1u, 0x3F5EBE1Au, 0xA67B0034u, 0x1BF4DB69u, 0x82D16547u,
    0xE4A3E130u, 0x7D865F1Eu, 0xC0098443u, 0x592C3A6Du, 0xADF72BD6u, 0x34D295F8u,
    0x895D4EA5u, 0x1078F08Bu, 0x22DC2325u, 0xBBF99D0Bu, 0x06764656u, 0x9F53F878u,
    0x6B88E9C3u, 0xF2AD57EDu, 0x4F228CB0u, 0xD607329Eu, 0xB075B6E9u, 0x295008C7u,
    0x94DFD39Au, 0x0DFA6DB4u, 0xF9217C0Fu, 0x6004C221u, 0xDD8B197Cu, 0x44AEA752u,
    0x116E1192u, 0x884BAFBCu, 0x35C474E1u, 0xACE1CACFu, 0x583ADB74u, 0xC11F655Au,
    0x7C90BE07u, 0xE5B50029u, 0x83C7845Eu, 0x1AE23A70u, 0xA76DE12Du, 0x3E485F03u,
    0xCA934EB8u, 0x53B6F096u, 0xEE392BCBu, 0x771C95E5u,
};
inline uint32_t crcAnchorTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kAnchorTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// CursorLayoutMt: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemCursorLayoutMt { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveCursorLayoutMt(ItemCursorLayoutMt* items, size_t n, float avail, float gap = 4.0f) {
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

// NodeLayoutLite: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemNodeLayoutLite { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveNodeLayoutLite(ItemNodeLayoutLite* items, size_t n, float avail, float gap = 4.0f) {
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

// PacketSink: ring of formatted log records; oldest overwritten when full.
class PacketSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 256];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 256 ? head_ : 256; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// LaneSink: ring of formatted log records; oldest overwritten when full.
class LaneSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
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

} // namespace ath::ui
