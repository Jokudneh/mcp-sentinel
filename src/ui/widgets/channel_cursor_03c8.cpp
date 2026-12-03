// src/ui/widgets/channel_cursor_03c8.cpp
// ath engine 41.30-beta -- ui/widgets
#include <cstdint>
#include <thread>
#include <cstddef>
#include <cstring>
#include <utility>
#include <vector>
#include <array>
#include <atomic>
#include <string>
#include <new>
#include "ath/render/region_stream_00cc.h"

namespace ath::ui {

static constexpr const char* kBuild_03c8 = "41.30-beta";

inline uint32_t hashRegionMix(const void* data, size_t n, uint32_t seed = 0x153E828Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x96070E37u; k = (k << 17) | (k >> 15); k *= 0x041BC741u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x4E3763ABu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x96070E37u; t = (t << 17) | (t >> 15); t *= 0x041BC741u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ContactLayoutLinear: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemContactLayoutLinear { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveContactLayoutLinear(ItemContactLayoutLinear* items, size_t n, float avail, float gap = 8.0f) {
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

// FenceLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemFenceLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveFenceLayout(ItemFenceLayout* items, size_t n, float avail, float gap = 4.0f) {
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

// InputDecoderPacked: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct InputDecoderPacked {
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

// RegionVecMt: 3-component vector helpers.
struct RegionVecMt { float x, y, z; };
inline RegionVecMt operator+(RegionVecMt a, RegionVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVecMt operator-(RegionVecMt a, RegionVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVecMt operator*(RegionVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVecMt a, RegionVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVecMt cross(RegionVecMt a, RegionVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVecMt a) { return std::sqrt(dot(a, a)); }
inline RegionVecMt normalize(RegionVecMt a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : RegionVecMt{0, 0, 0}; }
inline RegionVecMt lerp(RegionVecMt a, RegionVecMt b, float t) { return a + (b - a) * t; }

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

inline uint32_t hashLaneMix(const void* data, size_t n, uint32_t seed = 0x987E5A0Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x84AA1A19u; k = (k << 12) | (k >> 20); k *= 0x4E3E33C3u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xBBC7DC34u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x84AA1A19u; t = (t << 12) | (t >> 20); t *= 0x4E3E33C3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FrameLayoutFast: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemFrameLayoutFast { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveFrameLayoutFast(ItemFrameLayoutFast* items, size_t n, float avail, float gap = 4.0f) {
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
inline float solveChannelLayout(ItemChannelLayout* items, size_t n, float avail, float gap = 0.0f) {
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

// ChunkLayoutOrdered: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemChunkLayoutOrdered { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveChunkLayoutOrdered(ItemChunkLayoutOrdered* items, size_t n, float avail, float gap = 0.0f) {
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

inline uint32_t hashPixelMixDense(const void* data, size_t n, uint32_t seed = 0xD7A9C009u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x27EF4E2Du; k = (k << 14) | (k >> 18); k *= 0x2D449C7Du;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xE32A3A11u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x27EF4E2Du; t = (t << 14) | (t >> 18); t *= 0x2D449C7Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TicketLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemTicketLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveTicketLayout(ItemTicketLayout* items, size_t n, float avail, float gap = 4.0f) {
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

// CellSinkDense: ring of formatted log records; oldest overwritten when full.
class CellSinkDense {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// FenceSinkShared: ring of formatted log records; oldest overwritten when full.
class FenceSinkShared {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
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

// CellLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemCellLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveCellLayout(ItemCellLayout* items, size_t n, float avail, float gap = 2.0f) {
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

// ChannelLayoutDense: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemChannelLayoutDense { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveChannelLayoutDense(ItemChannelLayoutDense* items, size_t n, float avail, float gap = 8.0f) {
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

// InputLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemInputLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveInputLayout(ItemInputLayout* items, size_t n, float avail, float gap = 8.0f) {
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
inline float solveBatchLayoutSparse(ItemBatchLayoutSparse* items, size_t n, float avail, float gap = 0.0f) {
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

// InputDecoderLinear: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct InputDecoderLinear {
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

// CursorLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemCursorLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveCursorLayout(ItemCursorLayout* items, size_t n, float avail, float gap = 2.0f) {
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

// TileTableMt: reflected CRC table for polynomial 0xCBA1F1A9.
static const uint32_t kTileTableMt[256] = {
    0x00000000u, 0x94C7A1A5u, 0xBECCA019u, 0x2A0B01BCu, 0xEADAA361u, 0x7E1D02C4u,
    0x54160378u, 0xC0D1A2DDu, 0x42F6A591u, 0xD6310434u, 0xFC3A0588u, 0x68FDA42Du,
    0xA82C06F0u, 0x3CEBA755u, 0x16E0A6E9u, 0x8227074Cu, 0x85ED4B22u, 0x112AEA87u,
    0x3B21EB3Bu, 0xAFE64A9Eu, 0x6F37E843u, 0xFBF049E6u, 0xD1FB485Au, 0x453CE9FFu,
    0xC71BEEB3u, 0x53DC4F16u, 0x79D74EAAu, 0xED10EF0Fu, 0x2DC14DD2u, 0xB906EC77u,
    0x930DEDCBu, 0x07CA4C6Eu, 0x9C997517u, 0x085ED4B2u, 0x2255D50Eu, 0xB69274ABu,
    0x7643D676u, 0xE28477D3u, 0xC88F766Fu, 0x5C48D7CAu, 0xDE6FD086u, 0x4AA87123u,
    0x60A3709Fu, 0xF464D13Au, 0x34B573E7u, 0xA072D242u, 0x8A79D3FEu, 0x1EBE725Bu,
    0x19743E35u, 0x8DB39F90u, 0xA7B89E2Cu, 0x337F3F89u, 0xF3AE9D54u, 0x67693CF1u,
    0x4D623D4Du, 0xD9A59CE8u, 0x5B829BA4u, 0xCF453A01u, 0xE54E3BBDu, 0x71899A18u,
    0xB15838C5u, 0x259F9960u, 0x0F9498DCu, 0x9B533979u, 0xAE71097Du, 0x3AB6A8D8u,
    0x10BDA964u, 0x847A08C1u, 0x44ABAA1Cu, 0xD06C0BB9u, 0xFA670A05u, 0x6EA0ABA0u,
    0xEC87ACECu, 0x78400D49u, 0x524B0CF5u, 0xC68CAD50u, 0x065D0F8Du, 0x929AAE28u,
    0xB891AF94u, 0x2C560E31u, 0x2B9C425Fu, 0xBF5BE3FAu, 0x9550E246u, 0x019743E3u,
    0xC146E13Eu, 0x5581409Bu, 0x7F8A4127u, 0xEB4DE082u, 0x696AE7CEu, 0xFDAD466Bu,
    0xD7A647D7u, 0x4361E672u, 0x83B044AFu, 0x1777E50Au, 0x3D7CE4B6u, 0xA9BB4513u,
    0x32E87C6Au, 0xA62FDDCFu, 0x8C24DC73u, 0x18E37DD6u, 0xD832DF0Bu, 0x4CF57EAEu,
    0x66FE7F12u, 0xF239DEB7u, 0x701ED9FBu, 0xE4D9785Eu, 0xCED279E2u, 0x5A15D847u,
    0x9AC47A9Au, 0x0E03DB3Fu, 0x2408DA83u, 0xB0CF7B26u, 0xB7053748u, 0x23C296EDu,
    0x09C99751u, 0x9D0E36F4u, 0x5DDF9429u, 0xC918358Cu, 0xE3133430u, 0x77D49595u,
    0xF5F392D9u, 0x6134337Cu, 0x4B3F32C0u, 0xDFF89365u, 0x1F2931B8u, 0x8BEE901Du,
    0xA1E591A1u, 0x35223004u, 0xCBA1F1A9u, 0x5F66500Cu, 0x756D51B0u, 0xE1AAF015u,
    0x217B52C8u, 0xB5BCF36Du, 0x9FB7F2D1u, 0x0B705374u, 0x89575438u, 0x1D90F59Du,
    0x379BF421u, 0xA35C5584u, 0x638DF759u, 0xF74A56FCu, 0xDD415740u, 0x4986F6E5u,
    0x4E4CBA8Bu, 0xDA8B1B2Eu, 0xF0801A92u, 0x6447BB37u, 0xA49619EAu, 0x3051B84Fu,
    0x1A5AB9F3u, 0x8E9D1856u, 0x0CBA1F1Au, 0x987DBEBFu, 0xB276BF03u, 0x26B11EA6u,
    0xE660BC7Bu, 0x72A71DDEu, 0x58AC1C62u, 0xCC6BBDC7u, 0x573884BEu, 0xC3FF251Bu,
    0xE9F424A7u, 0x7D338502u, 0xBDE227DFu, 0x2925867Au, 0x032E87C6u, 0x97E92663u,
    0x15CE212Fu, 0x8109808Au, 0xAB028136u, 0x3FC52093u, 0xFF14824Eu, 0x6BD323EBu,
    0x41D82257u, 0xD51F83F2u, 0xD2D5CF9Cu, 0x46126E39u, 0x6C196F85u, 0xF8DECE20u,
    0x380F6CFDu, 0xACC8CD58u, 0x86C3CCE4u, 0x12046D41u, 0x90236A0Du, 0x04E4CBA8u,
    0x2EEFCA14u, 0xBA286BB1u, 0x7AF9C96Cu, 0xEE3E68C9u, 0xC4356975u, 0x50F2C8D0u,
    0x65D0F8D4u, 0xF1175971u, 0xDB1C58CDu, 0x4FDBF968u, 0x8F0A5BB5u, 0x1BCDFA10u,
    0x31C6FBACu, 0xA5015A09u, 0x27265D45u, 0xB3E1FCE0u, 0x99EAFD5Cu, 0x0D2D5CF9u,
    0xCDFCFE24u, 0x593B5F81u, 0x73305E3Du, 0xE7F7FF98u, 0xE03DB3F6u, 0x74FA1253u,
    0x5EF113EFu, 0xCA36B24Au, 0x0AE71097u, 0x9E20B132u, 0xB42BB08Eu, 0x20EC112Bu,
    0xA2CB1667u, 0x360CB7C2u, 0x1C07B67Eu, 0x88C017DBu, 0x4811B506u, 0xDCD614A3u,
    0xF6DD151Fu, 0x621AB4BAu, 0xF9498DC3u, 0x6D8E2C66u, 0x47852DDAu, 0xD3428C7Fu,
    0x13932EA2u, 0x87548F07u, 0xAD5F8EBBu, 0x39982F1Eu, 0xBBBF2852u, 0x2F7889F7u,
    0x0573884Bu, 0x91B429EEu, 0x51658B33u, 0xC5A22A96u, 0xEFA92B2Au, 0x7B6E8A8Fu,
    0x7CA4C6E1u, 0xE8636744u, 0xC26866F8u, 0x56AFC75Du, 0x967E6580u, 0x02B9C425u,
    0x28B2C599u, 0xBC75643Cu, 0x3E526370u, 0xAA95C2D5u, 0x809EC369u, 0x145962CCu,
    0xD488C011u, 0x404F61B4u, 0x6A446008u, 0xFE83C1ADu,
};
inline uint32_t crcTileTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTileTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// GlyphLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemGlyphLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveGlyphLayout(ItemGlyphLayout* items, size_t n, float avail, float gap = 4.0f) {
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

// LayerDecoderDense: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct LayerDecoderDense {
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

// ChannelDecoderLite: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ChannelDecoderLite {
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

// ContactDecoderOrdered: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ContactDecoderOrdered {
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

// ReplicaLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemReplicaLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveReplicaLayout(ItemReplicaLayout* items, size_t n, float avail, float gap = 2.0f) {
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

// TokenLayoutDense: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemTokenLayoutDense { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveTokenLayoutDense(ItemTokenLayoutDense* items, size_t n, float avail, float gap = 2.0f) {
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

// NodeLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemNodeLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveNodeLayout(ItemNodeLayout* items, size_t n, float avail, float gap = 2.0f) {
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

// SocketSink: ring of formatted log records; oldest overwritten when full.
class SocketSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// TokenLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemTokenLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveTokenLayout(ItemTokenLayout* items, size_t n, float avail, float gap = 4.0f) {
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

enum class GlyphKind : uint16_t {
    Interpolated = 0,
    Ready = 1,
    Sequenced = 4,
    Dirty = 6,
    Resolved = 5,
    Awake = 7,
    Dynamic = 8,
    Lost = 28,
    Closed = 16,
    Authoritative = 18,
    Streaming = 40,
    Open = 11,
    Locked = 48,
    Muted = 13,
    Static = 56,
    Clean = 30,
    Unreliable = 32,
    Corrected = 17,
    Staged = 19,
    Unique = 20,
    Retired = 21,
    Late = 22,
    Ordered = 23,
    Ducked = 24,
    Reliable = 49,
    Visible = 25,
    Culled = 104,
    Looping = 27,
    Stalled = 112,
    Draining = 58,
    Resident = 120
};
inline const char* toString(GlyphKind v) {
    switch (v) {
        case GlyphKind::Interpolated: return "Interpolated";
        case GlyphKind::Ready: return "Ready";
        case GlyphKind::Sequenced: return "Sequenced";
        case GlyphKind::Dirty: return "Dirty";
        case GlyphKind::Resolved: return "Resolved";
        case GlyphKind::Awake: return "Awake";
        case GlyphKind::Dynamic: return "Dynamic";
        case GlyphKind::Lost: return "Lost";
        case GlyphKind::Closed: return "Closed";
        case GlyphKind::Authoritative: return "Authoritative";
        case GlyphKind::Streaming: return "Streaming";
        case GlyphKind::Open: return "Open";
        case GlyphKind::Locked: return "Locked";
        case GlyphKind::Muted: return "Muted";
        case GlyphKind::Static: return "Static";
        case GlyphKind::Clean: return "Clean";
        case GlyphKind::Unreliable: return "Unreliable";
        case GlyphKind::Corrected: return "Corrected";
        case GlyphKind::Staged: return "Staged";
        case GlyphKind::Unique: return "Unique";
        case GlyphKind::Retired: return "Retired";
        case GlyphKind::Late: return "Late";
        case GlyphKind::Ordered: return "Ordered";
        case GlyphKind::Ducked: return "Ducked";
        case GlyphKind::Reliable: return "Reliable";
        case GlyphKind::Visible: return "Visible";
        case GlyphKind::Culled: return "Culled";
        case GlyphKind::Looping: return "Looping";
        case GlyphKind::Stalled: return "Stalled";
        case GlyphKind::Draining: return "Draining";
        case GlyphKind::Resident: return "Resident";
    }
    return "?";
}

// ProbeTablePacked: reflected CRC table for polynomial 0x5B40DB6F.
static const uint32_t kProbeTablePacked[256] = {
    0x00000000u, 0x4C4B6F6Fu, 0x2E176801u, 0x625C076Eu, 0x5C2ED002u, 0x1065BF6Du,
    0x7239B803u, 0x3E72D76Cu, 0x0EDC16DBu, 0x429779B4u, 0x20CB7EDAu, 0x6C8011B5u,
    0x52F2C6D9u, 0x1EB9A9B6u, 0x7CE5AED8u, 0x30AEC1B7u, 0x1DB82DB6u, 0x51F342D9u,
    0x33AF45B7u, 0x7FE42AD8u, 0x4196FDB4u, 0x0DDD92DBu, 0x6F8195B5u, 0x23CAFADAu,
    0x13643B6Du, 0x5F2F5402u, 0x3D73536Cu, 0x71383C03u, 0x4F4AEB6Fu, 0x03018400u,
    0x615D836Eu, 0x2D16EC01u, 0x3B705B6Cu, 0x773B3403u, 0x1567336Du, 0x592C5C02u,
    0x675E8B6Eu, 0x2B15E401u, 0x4949E36Fu, 0x05028C00u, 0x35AC4DB7u, 0x79E722D8u,
    0x1BBB25B6u, 0x57F04AD9u, 0x69829DB5u, 0x25C9F2DAu, 0x4795F5B4u, 0x0BDE9ADBu,
    0x26C876DAu, 0x6A8319B5u, 0x08DF1EDBu, 0x449471B4u, 0x7AE6A6D8u, 0x36ADC9B7u,
    0x54F1CED9u, 0x18BAA1B6u, 0x28146001u, 0x645F0F6Eu, 0x06030800u, 0x4A48676Fu,
    0x743AB003u, 0x3871DF6Cu, 0x5A2DD802u, 0x1666B76Du, 0x76E0B6D8u, 0x3AABD9B7u,
    0x58F7DED9u, 0x14BCB1B6u, 0x2ACE66DAu, 0x668509B5u, 0x04D90EDBu, 0x489261B4u,
    0x783CA003u, 0x3477CF6Cu, 0x562BC802u, 0x1A60A76Du, 0x24127001u, 0x68591F6Eu,
    0x0A051800u, 0x464E776Fu, 0x6B589B6Eu, 0x2713F401u, 0x454FF36Fu, 0x09049C00u,
    0x37764B6Cu, 0x7B3D2403u, 0x1961236Du, 0x552A4C02u, 0x65848DB5u, 0x29CFE2DAu,
    0x4B93E5B4u, 0x07D88ADBu, 0x39AA5DB7u, 0x75E132D8u, 0x17BD35B6u, 0x5BF65AD9u,
    0x4D90EDB4u, 0x01DB82DBu, 0x638785B5u, 0x2FCCEADAu, 0x11BE3DB6u, 0x5DF552D9u,
    0x3FA955B7u, 0x73E23AD8u, 0x434CFB6Fu, 0x0F079400u, 0x6D5B936Eu, 0x2110FC01u,
    0x1F622B6Du, 0x53294402u, 0x3175436Cu, 0x7D3E2C03u, 0x5028C002u, 0x1C63AF6Du,
    0x7E3FA803u, 0x3274C76Cu, 0x0C061000u, 0x404D7F6Fu, 0x22117801u, 0x6E5A176Eu,
    0x5EF4D6D9u, 0x12BFB9B6u, 0x70E3BED8u, 0x3CA8D1B7u, 0x02DA06DBu, 0x4E9169B4u,
    0x2CCD6EDAu, 0x608601B5u, 0x5B40DB6Fu, 0x170BB400u, 0x7557B36Eu, 0x391CDC01u,
    0x076E0B6Du, 0x4B256402u, 0x2979636Cu, 0x65320C03u, 0x559CCDB4u, 0x19D7A2DBu,
    0x7B8BA5B5u, 0x37C0CADAu, 0x09B21DB6u, 0x45F972D9u, 0x27A575B7u, 0x6BEE1AD8u,
    0x46F8F6D9u, 0x0AB399B6u, 0x68EF9ED8u, 0x24A4F1B7u, 0x1AD626DBu, 0x569D49B4u,
    0x34C14EDAu, 0x788A21B5u, 0x4824E002u, 0x046F8F6Du, 0x66338803u, 0x2A78E76Cu,
    0x140A3000u, 0x58415F6Fu, 0x3A1D5801u, 0x7656376Eu, 0x60308003u, 0x2C7BEF6Cu,
    0x4E27E802u, 0x026C876Du, 0x3C1E5001u, 0x70553F6Eu, 0x12093800u, 0x5E42576Fu,
    0x6EEC96D8u, 0x22A7F9B7u, 0x40FBFED9u, 0x0CB091B6u, 0x32C246DAu, 0x7E8929B5u,
    0x1CD52EDBu, 0x509E41B4u, 0x7D88ADB5u, 0x31C3C2DAu, 0x539FC5B4u, 0x1FD4AADBu,
    0x21A67DB7u, 0x6DED12D8u, 0x0FB115B6u, 0x43FA7AD9u, 0x7354BB6Eu, 0x3F1FD401u,
    0x5D43D36Fu, 0x1108BC00u, 0x2F7A6B6Cu, 0x63310403u, 0x016D036Du, 0x4D266C02u,
    0x2DA06DB7u, 0x61EB02D8u, 0x03B705B6u, 0x4FFC6AD9u, 0x718EBDB5u, 0x3DC5D2DAu,
    0x5F99D5B4u, 0x13D2BADBu, 0x237C7B6Cu, 0x6F371403u, 0x0D6B136Du, 0x41207C02u,
    0x7F52AB6Eu, 0x3319C401u, 0x5145C36Fu, 0x1D0EAC00u, 0x30184001u, 0x7C532F6Eu,
    0x1E0F2800u, 0x5244476Fu, 0x6C369003u, 0x207DFF6Cu, 0x4221F802u, 0x0E6A976Du,
    0x3EC456DAu, 0x728F39B5u, 0x10D33EDBu, 0x5C9851B4u, 0x62EA86D8u, 0x2EA1E9B7u,
    0x4CFDEED9u, 0x00B681B6u, 0x16D036DBu, 0x5A9B59B4u, 0x38C75EDAu, 0x748C31B5u,
    0x4AFEE6D9u, 0x06B589B6u, 0x64E98ED8u, 0x28A2E1B7u, 0x180C2000u, 0x54474F6Fu,
    0x361B4801u, 0x7A50276Eu, 0x4422F002u, 0x08699F6Du, 0x6A359803u, 0x267EF76Cu,
    0x0B681B6Du, 0x47237402u, 0x257F736Cu, 0x69341C03u, 0x5746CB6Fu, 0x1B0DA400u,
    0x7951A36Eu, 0x351ACC01u, 0x05B40DB6u, 0x49FF62D9u, 0x2BA365B7u, 0x67E80AD8u,
    0x599ADDB4u, 0x15D1B2DBu, 0x778DB5B5u, 0x3BC6DADAu,
};
inline uint32_t crcProbeTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kProbeTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::ui
