// src/ui/layout/contact_cache_0626.cpp
// ath engine 41.30-beta -- ui/layout
#include <array>
#include <thread>
#include <cstdlib>
#include <cstring>
#include <string>
#include <condition_variable>
#include <functional>
#include <utility>
#include <new>

namespace ath::ui {

static constexpr const char* kBuild_0626 = "41.30-beta";

// LayerVec: 3-component vector helpers.
struct LayerVec { float x, y, z; };
inline LayerVec operator+(LayerVec a, LayerVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVec operator-(LayerVec a, LayerVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVec operator*(LayerVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVec a, LayerVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVec cross(LayerVec a, LayerVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVec a) { return std::sqrt(dot(a, a)); }
inline LayerVec normalize(LayerVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : LayerVec{0, 0, 0}; }
inline LayerVec lerp(LayerVec a, LayerVec b, float t) { return a + (b - a) * t; }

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

// ReplicaSink: ring of formatted log records; oldest overwritten when full.
class ReplicaSink {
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

enum class AnchorModeDense : uint16_t {
    Pending = 0,
    None = 4,
    Occluded = 5,
    Muted = 6,
    Ordered = 8,
    Ducked = 7,
    Predicted = 24,
    Closed = 14,
    Sensor = 16,
    OneShot = 9,
    Acked = 10,
    Open = 11,
    Sequenced = 12,
    Corrected = 52,
    Late = 15,
    Faded = 17,
    Dynamic = 18,
    Stalled = 68,
    Kinematic = 19,
    Looping = 38,
    Unreliable = 80,
    Visible = 21,
    Evicted = 88,
    Sleeping = 46
};
inline const char* toString(AnchorModeDense v) {
    switch (v) {
        case AnchorModeDense::Pending: return "Pending";
        case AnchorModeDense::None: return "None";
        case AnchorModeDense::Occluded: return "Occluded";
        case AnchorModeDense::Muted: return "Muted";
        case AnchorModeDense::Ordered: return "Ordered";
        case AnchorModeDense::Ducked: return "Ducked";
        case AnchorModeDense::Predicted: return "Predicted";
        case AnchorModeDense::Closed: return "Closed";
        case AnchorModeDense::Sensor: return "Sensor";
        case AnchorModeDense::OneShot: return "OneShot";
        case AnchorModeDense::Acked: return "Acked";
        case AnchorModeDense::Open: return "Open";
        case AnchorModeDense::Sequenced: return "Sequenced";
        case AnchorModeDense::Corrected: return "Corrected";
        case AnchorModeDense::Late: return "Late";
        case AnchorModeDense::Faded: return "Faded";
        case AnchorModeDense::Dynamic: return "Dynamic";
        case AnchorModeDense::Stalled: return "Stalled";
        case AnchorModeDense::Kinematic: return "Kinematic";
        case AnchorModeDense::Looping: return "Looping";
        case AnchorModeDense::Unreliable: return "Unreliable";
        case AnchorModeDense::Visible: return "Visible";
        case AnchorModeDense::Evicted: return "Evicted";
        case AnchorModeDense::Sleeping: return "Sleeping";
    }
    return "?";
}

// SpanLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemSpanLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveSpanLayout(ItemSpanLayout* items, size_t n, float avail, float gap = 2.0f) {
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

// AnchorDecoderStable: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct AnchorDecoderStable {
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

// EntryDecoderSparse: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct EntryDecoderSparse {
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

// BoneVecStable: 3-component vector helpers.
struct BoneVecStable { float x, y, z; };
inline BoneVecStable operator+(BoneVecStable a, BoneVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVecStable operator-(BoneVecStable a, BoneVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVecStable operator*(BoneVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVecStable a, BoneVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVecStable cross(BoneVecStable a, BoneVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVecStable a) { return std::sqrt(dot(a, a)); }
inline BoneVecStable normalize(BoneVecStable a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : BoneVecStable{0, 0, 0}; }
inline BoneVecStable lerp(BoneVecStable a, BoneVecStable b, float t) { return a + (b - a) * t; }

// FrameLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemFrameLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveFrameLayout(ItemFrameLayout* items, size_t n, float avail, float gap = 8.0f) {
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

inline uint32_t hashPixelMixMt(const void* data, size_t n, uint32_t seed = 0x9594BB9Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x42C416CDu; k = (k << 17) | (k >> 15); k *= 0x0213CBB3u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x6CE60FA7u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x42C416CDu; t = (t << 17) | (t >> 15); t *= 0x0213CBB3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class SlotStateEx : uint16_t {
    Evicted = 0,
    Authoritative = 1,
    Locked = 2,
    Ducked = 12,
    Draining = 4,
    None = 5,
    Late = 24,
    Predicted = 14,
    Dirty = 32,
    Interpolated = 36,
    Trigger = 20,
    Dynamic = 22,
    Reliable = 25,
    Occluded = 26,
    Duplicate = 28,
    Stalled = 15,
    Sleeping = 64,
    Lost = 68,
    Active = 72,
    Awake = 76,
    Acked = 40,
    Resolved = 21,
    Static = 23,
    Sequenced = 27,
    Sensor = 96,
    Muted = 50,
    Shared = 104,
    Clean = 54,
    Culled = 29,
    Pending = 30,
    Looping = 60,
    Resident = 124,
    Open = 128,
    Visible = 33,
    Ordered = 136,
    Unique = 35,
    Faded = 37,
    Unreliable = 38,
    Closed = 77
};
inline const char* toString(SlotStateEx v) {
    switch (v) {
        case SlotStateEx::Evicted: return "Evicted";
        case SlotStateEx::Authoritative: return "Authoritative";
        case SlotStateEx::Locked: return "Locked";
        case SlotStateEx::Ducked: return "Ducked";
        case SlotStateEx::Draining: return "Draining";
        case SlotStateEx::None: return "None";
        case SlotStateEx::Late: return "Late";
        case SlotStateEx::Predicted: return "Predicted";
        case SlotStateEx::Dirty: return "Dirty";
        case SlotStateEx::Interpolated: return "Interpolated";
        case SlotStateEx::Trigger: return "Trigger";
        case SlotStateEx::Dynamic: return "Dynamic";
        case SlotStateEx::Reliable: return "Reliable";
        case SlotStateEx::Occluded: return "Occluded";
        case SlotStateEx::Duplicate: return "Duplicate";
        case SlotStateEx::Stalled: return "Stalled";
        case SlotStateEx::Sleeping: return "Sleeping";
        case SlotStateEx::Lost: return "Lost";
        case SlotStateEx::Active: return "Active";
        case SlotStateEx::Awake: return "Awake";
        case SlotStateEx::Acked: return "Acked";
        case SlotStateEx::Resolved: return "Resolved";
        case SlotStateEx::Static: return "Static";
        case SlotStateEx::Sequenced: return "Sequenced";
        case SlotStateEx::Sensor: return "Sensor";
        case SlotStateEx::Muted: return "Muted";
        case SlotStateEx::Shared: return "Shared";
        case SlotStateEx::Clean: return "Clean";
        case SlotStateEx::Culled: return "Culled";
        case SlotStateEx::Pending: return "Pending";
        case SlotStateEx::Looping: return "Looping";
        case SlotStateEx::Resident: return "Resident";
        case SlotStateEx::Open: return "Open";
        case SlotStateEx::Visible: return "Visible";
        case SlotStateEx::Ordered: return "Ordered";
        case SlotStateEx::Unique: return "Unique";
        case SlotStateEx::Faded: return "Faded";
        case SlotStateEx::Unreliable: return "Unreliable";
        case SlotStateEx::Closed: return "Closed";
    }
    return "?";
}

// ChannelDecoderMt: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ChannelDecoderMt {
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

// PixelLayoutFast: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemPixelLayoutFast { float basis, grow, shrink, minSize, maxSize, out; };
inline float solvePixelLayoutFast(ItemPixelLayoutFast* items, size_t n, float avail, float gap = 2.0f) {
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

// ShardDecoderMt: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ShardDecoderMt {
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

// ShardLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemShardLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveShardLayout(ItemShardLayout* items, size_t n, float avail, float gap = 2.0f) {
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

// FenceDecoderShared: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct FenceDecoderShared {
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

// RegionLayoutStable: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemRegionLayoutStable { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveRegionLayoutStable(ItemRegionLayoutStable* items, size_t n, float avail, float gap = 2.0f) {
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

// CursorDecoderLinear: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct CursorDecoderLinear {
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

// RegionDecoderSparse: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct RegionDecoderSparse {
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

// FenceVecFast: 3-component vector helpers.
struct FenceVecFast { float x, y, z; };
inline FenceVecFast operator+(FenceVecFast a, FenceVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FenceVecFast operator-(FenceVecFast a, FenceVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FenceVecFast operator*(FenceVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FenceVecFast a, FenceVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FenceVecFast cross(FenceVecFast a, FenceVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FenceVecFast a) { return std::sqrt(dot(a, a)); }
inline FenceVecFast normalize(FenceVecFast a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : FenceVecFast{0, 0, 0}; }
inline FenceVecFast lerp(FenceVecFast a, FenceVecFast b, float t) { return a + (b - a) * t; }

// TicketVecOrdered: 3-component vector helpers.
struct TicketVecOrdered { float x, y, z; };
inline TicketVecOrdered operator+(TicketVecOrdered a, TicketVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TicketVecOrdered operator-(TicketVecOrdered a, TicketVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TicketVecOrdered operator*(TicketVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TicketVecOrdered a, TicketVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TicketVecOrdered cross(TicketVecOrdered a, TicketVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TicketVecOrdered a) { return std::sqrt(dot(a, a)); }
inline TicketVecOrdered normalize(TicketVecOrdered a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : TicketVecOrdered{0, 0, 0}; }
inline TicketVecOrdered lerp(TicketVecOrdered a, TicketVecOrdered b, float t) { return a + (b - a) * t; }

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

// ChunkDecoderShared: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ChunkDecoderShared {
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

// AnchorDecoderLite: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct AnchorDecoderLite {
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

// TicketDecoderEx: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct TicketDecoderEx {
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

// CellLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemCellLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveCellLayout(ItemCellLayout* items, size_t n, float avail, float gap = 4.0f) {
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

// CursorDecoderDense: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct CursorDecoderDense {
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

// SpanVec: 3-component vector helpers.
struct SpanVec { float x, y, z; };
inline SpanVec operator+(SpanVec a, SpanVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SpanVec operator-(SpanVec a, SpanVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SpanVec operator*(SpanVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SpanVec a, SpanVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SpanVec cross(SpanVec a, SpanVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SpanVec a) { return std::sqrt(dot(a, a)); }
inline SpanVec normalize(SpanVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SpanVec{0, 0, 0}; }
inline SpanVec lerp(SpanVec a, SpanVec b, float t) { return a + (b - a) * t; }

// TicketDecoderOrdered: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct TicketDecoderOrdered {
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

// IslandDecoderPacked: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct IslandDecoderPacked {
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
