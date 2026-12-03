// src/ui/widgets/entry_allocator_038c.h
// ath engine 41.30-beta -- ui/widgets
#pragma once
#include <thread>
#include <condition_variable>
#include <vector>
#include <algorithm>
#include <cstring>
#include <cstddef>
#include <memory>
#include <cmath>
#include "ath/render/shard_table_02ff.h"
#include "ath/render/glyph_cursor_00f5.h"

namespace ath::ui {

static constexpr const char* kBuild_038c = "41.30-beta";

// SlotLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemSlotLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveSlotLayout(ItemSlotLayout* items, size_t n, float avail, float gap = 0.0f) {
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

// FenceDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct FenceDecoder {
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

// VoiceLayoutPacked: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemVoiceLayoutPacked { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveVoiceLayoutPacked(ItemVoiceLayoutPacked* items, size_t n, float avail, float gap = 8.0f) {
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

// LayerVec: 3-component vector helpers.
struct LayerVec { float x, y, z; };
inline LayerVec operator+(LayerVec a, LayerVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVec operator-(LayerVec a, LayerVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVec operator*(LayerVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVec a, LayerVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVec cross(LayerVec a, LayerVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVec a) { return std::sqrt(dot(a, a)); }
inline LayerVec normalize(LayerVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : LayerVec{0, 0, 0}; }
inline LayerVec lerp(LayerVec a, LayerVec b, float t) { return a + (b - a) * t; }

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

// CursorDecoderFast: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct CursorDecoderFast {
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

// SpanDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct SpanDecoder {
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

// LayerDecoderShared: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct LayerDecoderShared {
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

// SlotDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct SlotDecoder {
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

// InputDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct InputDecoder {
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

// AnchorDecoderPacked: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct AnchorDecoderPacked {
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

// LayerLayoutFast: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemLayerLayoutFast { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveLayerLayoutFast(ItemLayerLayoutFast* items, size_t n, float avail, float gap = 4.0f) {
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

// CellDecoderOrdered: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct CellDecoderOrdered {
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

// LayerDecoderFast: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct LayerDecoderFast {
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

// PixelLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemPixelLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solvePixelLayout(ItemPixelLayout* items, size_t n, float avail, float gap = 2.0f) {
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

// BoneSinkStable: ring of formatted log records; oldest overwritten when full.
class BoneSinkStable {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// BoneTable: reflected CRC table for polynomial 0x161A0C07.
static const uint32_t kBoneTable[256] = {
    0x00000000u, 0x07319EA9u, 0x0E633D52u, 0x0952A3FBu, 0x1CC67AA4u, 0x1BF7E40Du,
    0x12A547F6u, 0x1594D95Fu, 0x15B8ED47u, 0x128973EEu, 0x1BDBD015u, 0x1CEA4EBCu,
    0x097E97E3u, 0x0E4F094Au, 0x071DAAB1u, 0x002C3418u, 0x0745C281u, 0x00745C28u,
    0x0926FFD3u, 0x0E17617Au, 0x1B83B825u, 0x1CB2268Cu, 0x15E08577u, 0x12D11BDEu,
    0x12FD2FC6u, 0x15CCB16Fu, 0x1C9E1294u, 0x1BAF8C3Du, 0x0E3B5562u, 0x090ACBCBu,
    0x00586830u, 0x0769F699u, 0x0E8B8502u, 0x09BA1BABu, 0x00E8B850u, 0x07D926F9u,
    0x124DFFA6u, 0x157C610Fu, 0x1C2EC2F4u, 0x1B1F5C5Du, 0x1B336845u, 0x1C02F6ECu,
    0x15505517u, 0x1261CBBEu, 0x07F512E1u, 0x00C48C48u, 0x09962FB3u, 0x0EA7B11Au,
    0x09CE4783u, 0x0EFFD92Au, 0x07AD7AD1u, 0x009CE478u, 0x15083D27u, 0x1239A38Eu,
    0x1B6B0075u, 0x1C5A9EDCu, 0x1C76AAC4u, 0x1B47346Du, 0x12159796u, 0x1524093Fu,
    0x00B0D060u, 0x07814EC9u, 0x0ED3ED32u, 0x09E2739Bu, 0x1D170A04u, 0x1A2694ADu,
    0x13743756u, 0x1445A9FFu, 0x01D170A0u, 0x06E0EE09u, 0x0FB24DF2u, 0x0883D35Bu,
    0x08AFE743u, 0x0F9E79EAu, 0x06CCDA11u, 0x01FD44B8u, 0x14699DE7u, 0x1358034Eu,
    0x1A0AA0B5u, 0x1D3B3E1Cu, 0x1A52C885u, 0x1D63562Cu, 0x1431F5D7u, 0x13006B7Eu,
    0x0694B221u, 0x01A52C88u, 0x08F78F73u, 0x0FC611DAu, 0x0FEA25C2u, 0x08DBBB6Bu,
    0x01891890u, 0x06B88639u, 0x132C5F66u, 0x141DC1CFu, 0x1D4F6234u, 0x1A7EFC9Du,
    0x139C8F06u, 0x14AD11AFu, 0x1DFFB254u, 0x1ACE2CFDu, 0x0F5AF5A2u, 0x086B6B0Bu,
    0x0139C8F0u, 0x06085659u, 0x06246241u, 0x0115FCE8u, 0x08475F13u, 0x0F76C1BAu,
    0x1AE218E5u, 0x1DD3864Cu, 0x148125B7u, 0x13B0BB1Eu, 0x14D94D87u, 0x13E8D32Eu,
    0x1ABA70D5u, 0x1D8BEE7Cu, 0x081F3723u, 0x0F2EA98Au, 0x067C0A71u, 0x014D94D8u,
    0x0161A0C0u, 0x06503E69u, 0x0F029D92u, 0x0833033Bu, 0x1DA7DA64u, 0x1A9644CDu,
    0x13C4E736u, 0x14F5799Fu, 0x161A0C07u, 0x112B92AEu, 0x18793155u, 0x1F48AFFCu,
    0x0ADC76A3u, 0x0DEDE80Au, 0x04BF4BF1u, 0x038ED558u, 0x03A2E140u, 0x04937FE9u,
    0x0DC1DC12u, 0x0AF042BBu, 0x1F649BE4u, 0x1855054Du, 0x1107A6B6u, 0x1636381Fu,
    0x115FCE86u, 0x166E502Fu, 0x1F3CF3D4u, 0x180D6D7Du, 0x0D99B422u, 0x0AA82A8Bu,
    0x03FA8970u, 0x04CB17D9u, 0x04E723C1u, 0x03D6BD68u, 0x0A841E93u, 0x0DB5803Au,
    0x18215965u, 0x1F10C7CCu, 0x16426437u, 0x1173FA9Eu, 0x18918905u, 0x1FA017ACu,
    0x16F2B457u, 0x11C32AFEu, 0x0457F3A1u, 0x03666D08u, 0x0A34CEF3u, 0x0D05505Au,
    0x0D296442u, 0x0A18FAEBu, 0x034A5910u, 0x047BC7B9u, 0x11EF1EE6u, 0x16DE804Fu,
    0x1F8C23B4u, 0x18BDBD1Du, 0x1FD44B84u, 0x18E5D52Du, 0x11B776D6u, 0x1686E87Fu,
    0x03123120u, 0x0423AF89u, 0x0D710C72u, 0x0A4092DBu, 0x0A6CA6C3u, 0x0D5D386Au,
    0x040F9B91u, 0x033E0538u, 0x16AADC67u, 0x119B42CEu, 0x18C9E135u, 0x1FF87F9Cu,
    0x0B0D0603u, 0x0C3C98AAu, 0x056E3B51u, 0x025FA5F8u, 0x17CB7CA7u, 0x10FAE20Eu,
    0x19A841F5u, 0x1E99DF5Cu, 0x1EB5EB44u, 0x198475EDu, 0x10D6D616u, 0x17E748BFu,
    0x027391E0u, 0x05420F49u, 0x0C10ACB2u, 0x0B21321Bu, 0x0C48C482u, 0x0B795A2Bu,
    0x022BF9D0u, 0x051A6779u, 0x108EBE26u, 0x17BF208Fu, 0x1EED8374u, 0x19DC1DDDu,
    0x19F029C5u, 0x1EC1B76Cu, 0x17931497u, 0x10A28A3Eu, 0x05365361u, 0x0207CDC8u,
    0x0B556E33u, 0x0C64F09Au, 0x05868301u, 0x02B71DA8u, 0x0BE5BE53u, 0x0CD420FAu,
    0x1940F9A5u, 0x1E71670Cu, 0x1723C4F7u, 0x10125A5Eu, 0x103E6E46u, 0x170FF0EFu,
    0x1E5D5314u, 0x196CCDBDu, 0x0CF814E2u, 0x0BC98A4Bu, 0x029B29B0u, 0x05AAB719u,
    0x02C34180u, 0x05F2DF29u, 0x0CA07CD2u, 0x0B91E27Bu, 0x1E053B24u, 0x1934A58Du,
    0x10660676u, 0x175798DFu, 0x177BACC7u, 0x104A326Eu, 0x19189195u, 0x1E290F3Cu,
    0x0BBDD663u, 0x0C8C48CAu, 0x05DEEB31u, 0x02EF7598u,
};
inline uint32_t crcBoneTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBoneTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::ui
