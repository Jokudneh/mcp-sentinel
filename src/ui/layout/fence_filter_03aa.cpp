// src/ui/layout/fence_filter_03aa.cpp
// ath engine 41.30-beta -- ui/layout
#include <mutex>
#include <cstddef>
#include <atomic>
#include <condition_variable>
#include <string>
#include <memory>
#include <cstring>
#include <new>
#include <vector>
#include "ath/audio/epoch_buffer_0a24.h"

namespace ath::ui {

static constexpr const char* kBuild_03aa = "41.30-beta";

// EpochDecoderDense: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct EpochDecoderDense {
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

// ChunkDecoderStable: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ChunkDecoderStable {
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

// ChannelDecoderShared: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ChannelDecoderShared {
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

// ProbeDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ProbeDecoder {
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

// NodeLayoutDense: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemNodeLayoutDense { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveNodeLayoutDense(ItemNodeLayoutDense* items, size_t n, float avail, float gap = 4.0f) {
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

// NodeDecoderMt: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct NodeDecoderMt {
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

// EntryDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct EntryDecoder {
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

// GlyphDecoderSparse: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct GlyphDecoderSparse {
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

// IslandVec: 3-component vector helpers.
struct IslandVec { float x, y, z; };
inline IslandVec operator+(IslandVec a, IslandVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVec operator-(IslandVec a, IslandVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVec operator*(IslandVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVec a, IslandVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVec cross(IslandVec a, IslandVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVec a) { return std::sqrt(dot(a, a)); }
inline IslandVec normalize(IslandVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : IslandVec{0, 0, 0}; }
inline IslandVec lerp(IslandVec a, IslandVec b, float t) { return a + (b - a) * t; }

// FrameDecoderDense: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct FrameDecoderDense {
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

// NodeLayoutEx: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemNodeLayoutEx { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveNodeLayoutEx(ItemNodeLayoutEx* items, size_t n, float avail, float gap = 2.0f) {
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

// ChannelLayoutStable: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemChannelLayoutStable { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveChannelLayoutStable(ItemChannelLayoutStable* items, size_t n, float avail, float gap = 2.0f) {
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

// RegionLayoutOrdered: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemRegionLayoutOrdered { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveRegionLayoutOrdered(ItemRegionLayoutOrdered* items, size_t n, float avail, float gap = 8.0f) {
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

// ProbeTable: reflected CRC table for polynomial 0x4D4AF25B.
static const uint32_t kProbeTable[256] = {
    0x00000000u, 0x5B635FC5u, 0x2C535B3Du, 0x773004F8u, 0x58A6B67Au, 0x03C5E9BFu,
    0x74F5ED47u, 0x2F96B282u, 0x2BD88843u, 0x70BBD786u, 0x078BD37Eu, 0x5CE88CBBu,
    0x737E3E39u, 0x281D61FCu, 0x5F2D6504u, 0x044E3AC1u, 0x57B11086u, 0x0CD24F43u,
    0x7BE24BBBu, 0x2081147Eu, 0x0F17A6FCu, 0x5474F939u, 0x2344FDC1u, 0x7827A204u,
    0x7C6998C5u, 0x270AC700u, 0x503AC3F8u, 0x0B599C3Du, 0x24CF2EBFu, 0x7FAC717Au,
    0x089C7582u, 0x53FF2A47u, 0x35F7C5BBu, 0x6E949A7Eu, 0x19A49E86u, 0x42C7C143u,
    0x6D5173C1u, 0x36322C04u, 0x410228FCu, 0x1A617739u, 0x1E2F4DF8u, 0x454C123Du,
    0x327C16C5u, 0x691F4900u, 0x4689FB82u, 0x1DEAA447u, 0x6ADAA0BFu, 0x31B9FF7Au,
    0x6246D53Du, 0x39258AF8u, 0x4E158E00u, 0x1576D1C5u, 0x3AE06347u, 0x61833C82u,
    0x16B3387Au, 0x4DD067BFu, 0x499E5D7Eu, 0x12FD02BBu, 0x65CD0643u, 0x3EAE5986u,
    0x1138EB04u, 0x4A5BB4C1u, 0x3D6BB039u, 0x6608EFFCu, 0x6BEF8B76u, 0x308CD4B3u,
    0x47BCD04Bu, 0x1CDF8F8Eu, 0x33493D0Cu, 0x682A62C9u, 0x1F1A6631u, 0x447939F4u,
    0x40370335u, 0x1B545CF0u, 0x6C645808u, 0x370707CDu, 0x1891B54Fu, 0x43F2EA8Au,
    0x34C2EE72u, 0x6FA1B1B7u, 0x3C5E9BF0u, 0x673DC435u, 0x100DC0CDu, 0x4B6E9F08u,
    0x64F82D8Au, 0x3F9B724Fu, 0x48AB76B7u, 0x13C82972u, 0x178613B3u, 0x4CE54C76u,
    0x3BD5488Eu, 0x60B6174Bu, 0x4F20A5C9u, 0x1443FA0Cu, 0x6373FEF4u, 0x3810A131u,
    0x5E184ECDu, 0x057B1108u, 0x724B15F0u, 0x29284A35u, 0x06BEF8B7u, 0x5DDDA772u,
    0x2AEDA38Au, 0x718EFC4Fu, 0x75C0C68Eu, 0x2EA3994Bu, 0x59939DB3u, 0x02F0C276u,
    0x2D6670F4u, 0x76052F31u, 0x01352BC9u, 0x5A56740Cu, 0x09A95E4Bu, 0x52CA018Eu,
    0x25FA0576u, 0x7E995AB3u, 0x510FE831u, 0x0A6CB7F4u, 0x7D5CB30Cu, 0x263FECC9u,
    0x2271D608u, 0x791289CDu, 0x0E228D35u, 0x5541D2F0u, 0x7AD76072u, 0x21B43FB7u,
    0x56843B4Fu, 0x0DE7648Au, 0x4D4AF25Bu, 0x1629AD9Eu, 0x6119A966u, 0x3A7AF6A3u,
    0x15EC4421u, 0x4E8F1BE4u, 0x39BF1F1Cu, 0x62DC40D9u, 0x66927A18u, 0x3DF125DDu,
    0x4AC12125u, 0x11A27EE0u, 0x3E34CC62u, 0x655793A7u, 0x1267975Fu, 0x4904C89Au,
    0x1AFBE2DDu, 0x4198BD18u, 0x36A8B9E0u, 0x6DCBE625u, 0x425D54A7u, 0x193E0B62u,
    0x6E0E0F9Au, 0x356D505Fu, 0x31236A9Eu, 0x6A40355Bu, 0x1D7031A3u, 0x46136E66u,
    0x6985DCE4u, 0x32E68321u, 0x45D687D9u, 0x1EB5D81Cu, 0x78BD37E0u, 0x23DE6825u,
    0x54EE6CDDu, 0x0F8D3318u, 0x201B819Au, 0x7B78DE5Fu, 0x0C48DAA7u, 0x572B8562u,
    0x5365BFA3u, 0x0806E066u, 0x7F36E49Eu, 0x2455BB5Bu, 0x0BC309D9u, 0x50A0561Cu,
    0x279052E4u, 0x7CF30D21u, 0x2F0C2766u, 0x746F78A3u, 0x035F7C5Bu, 0x583C239Eu,
    0x77AA911Cu, 0x2CC9CED9u, 0x5BF9CA21u, 0x009A95E4u, 0x04D4AF25u, 0x5FB7F0E0u,
    0x2887F418u, 0x73E4ABDDu, 0x5C72195Fu, 0x0711469Au, 0x70214262u, 0x2B421DA7u,
    0x26A5792Du, 0x7DC626E8u, 0x0AF62210u, 0x51957DD5u, 0x7E03CF57u, 0x25609092u,
    0x5250946Au, 0x0933CBAFu, 0x0D7DF16Eu, 0x561EAEABu, 0x212EAA53u, 0x7A4DF596u,
    0x55DB4714u, 0x0EB818D1u, 0x79881C29u, 0x22EB43ECu, 0x711469ABu, 0x2A77366Eu,
    0x5D473296u, 0x06246D53u, 0x29B2DFD1u, 0x72D18014u, 0x05E184ECu, 0x5E82DB29u,
    0x5ACCE1E8u, 0x01AFBE2Du, 0x769FBAD5u, 0x2DFCE510u, 0x026A5792u, 0x59090857u,
    0x2E390CAFu, 0x755A536Au, 0x1352BC96u, 0x4831E353u, 0x3F01E7ABu, 0x6462B86Eu,
    0x4BF40AECu, 0x10975529u, 0x67A751D1u, 0x3CC40E14u, 0x388A34D5u, 0x63E96B10u,
    0x14D96FE8u, 0x4FBA302Du, 0x602C82AFu, 0x3B4FDD6Au, 0x4C7FD992u, 0x171C8657u,
    0x44E3AC10u, 0x1F80F3D5u, 0x68B0F72Du, 0x33D3A8E8u, 0x1C451A6Au, 0x472645AFu,
    0x30164157u, 0x6B751E92u, 0x6F3B2453u, 0x34587B96u, 0x43687F6Eu, 0x180B20ABu,
    0x379D9229u, 0x6CFECDECu, 0x1BCEC914u, 0x40AD96D1u,
};
inline uint32_t crcProbeTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kProbeTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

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

// EpochDecoderOrdered: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct EpochDecoderOrdered {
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

// SocketLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemSocketLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveSocketLayout(ItemSocketLayout* items, size_t n, float avail, float gap = 4.0f) {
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

// GlyphLayoutLinear: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemGlyphLayoutLinear { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveGlyphLayoutLinear(ItemGlyphLayoutLinear* items, size_t n, float avail, float gap = 8.0f) {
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

// PacketDecoderFast: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct PacketDecoderFast {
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

// NodeDecoderLocal: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct NodeDecoderLocal {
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

inline uint32_t hashBatchMixLinear(const void* data, size_t n, uint32_t seed = 0x8616E028u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x4F7B0FBFu; k = (k << 15) | (k >> 17); k *= 0xD32E9DDBu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xE336AA6Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x4F7B0FBFu; t = (t << 15) | (t >> 17); t *= 0xD32E9DDBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BucketLayoutEx: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBucketLayoutEx { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBucketLayoutEx(ItemBucketLayoutEx* items, size_t n, float avail, float gap = 0.0f) {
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
