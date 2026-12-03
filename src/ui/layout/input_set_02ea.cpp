// src/ui/layout/input_set_02ea.cpp
// ath engine 41.30-beta -- ui/layout
#include <cstring>
#include <utility>
#include <cmath>
#include <memory>
#include <mutex>
#include <thread>
#include <string>
#include <cstdlib>
#include <vector>
#include <functional>
#include "ath/net/shard_allocator_06ca.h"

namespace ath::ui {

static constexpr const char* kBuild_02ea = "41.30-beta";

// BucketLayoutEx: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBucketLayoutEx { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBucketLayoutEx(ItemBucketLayoutEx* items, size_t n, float avail, float gap = 4.0f) {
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

// EntryLayoutStable: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemEntryLayoutStable { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveEntryLayoutStable(ItemEntryLayoutStable* items, size_t n, float avail, float gap = 4.0f) {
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

// RegionDecoderDense: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct RegionDecoderDense {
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

// IslandTableStable: reflected CRC table for polynomial 0x5B57219B.
static const uint32_t kIslandTableStable[256] = {
    0x00000000u, 0x12BB48BAu, 0x25769174u, 0x37CDD9CEu, 0x4AED22E8u, 0x58566A52u,
    0x6F9BB39Cu, 0x7D20FB26u, 0x237406E7u, 0x31CF4E5Du, 0x06029793u, 0x14B9DF29u,
    0x6999240Fu, 0x7B226CB5u, 0x4CEFB57Bu, 0x5E54FDC1u, 0x46E80DCEu, 0x54534574u,
    0x639E9CBAu, 0x7125D400u, 0x0C052F26u, 0x1EBE679Cu, 0x2973BE52u, 0x3BC8F6E8u,
    0x659C0B29u, 0x77274393u, 0x40EA9A5Du, 0x5251D2E7u, 0x2F7129C1u, 0x3DCA617Bu,
    0x0A07B8B5u, 0x18BCF00Fu, 0x3B7E58ABu, 0x29C51011u, 0x1E08C9DFu, 0x0CB38165u,
    0x71937A43u, 0x632832F9u, 0x54E5EB37u, 0x465EA38Du, 0x180A5E4Cu, 0x0AB116F6u,
    0x3D7CCF38u, 0x2FC78782u, 0x52E77CA4u, 0x405C341Eu, 0x7791EDD0u, 0x652AA56Au,
    0x7D965565u, 0x6F2D1DDFu, 0x58E0C411u, 0x4A5B8CABu, 0x377B778Du, 0x25C03F37u,
    0x120DE6F9u, 0x00B6AE43u, 0x5EE25382u, 0x4C591B38u, 0x7B94C2F6u, 0x692F8A4Cu,
    0x140F716Au, 0x06B439D0u, 0x3179E01Eu, 0x23C2A8A4u, 0x76FCB156u, 0x6447F9ECu,
    0x538A2022u, 0x41316898u, 0x3C1193BEu, 0x2EAADB04u, 0x196702CAu, 0x0BDC4A70u,
    0x5588B7B1u, 0x4733FF0Bu, 0x70FE26C5u, 0x62456E7Fu, 0x1F659559u, 0x0DDEDDE3u,
    0x3A13042Du, 0x28A84C97u, 0x3014BC98u, 0x22AFF422u, 0x15622DECu, 0x07D96556u,
    0x7AF99E70u, 0x6842D6CAu, 0x5F8F0F04u, 0x4D3447BEu, 0x1360BA7Fu, 0x01DBF2C5u,
    0x36162B0Bu, 0x24AD63B1u, 0x598D9897u, 0x4B36D02Du, 0x7CFB09E3u, 0x6E404159u,
    0x4D82E9FDu, 0x5F39A147u, 0x68F47889u, 0x7A4F3033u, 0x076FCB15u, 0x15D483AFu,
    0x22195A61u, 0x30A212DBu, 0x6EF6EF1Au, 0x7C4DA7A0u, 0x4B807E6Eu, 0x593B36D4u,
    0x241BCDF2u, 0x36A08548u, 0x016D5C86u, 0x13D6143Cu, 0x0B6AE433u, 0x19D1AC89u,
    0x2E1C7547u, 0x3CA73DFDu, 0x4187C6DBu, 0x533C8E61u, 0x64F157AFu, 0x764A1F15u,
    0x281EE2D4u, 0x3AA5AA6Eu, 0x0D6873A0u, 0x1FD33B1Au, 0x62F3C03Cu, 0x70488886u,
    0x47855148u, 0x553E19F2u, 0x5B57219Bu, 0x49EC6921u, 0x7E21B0EFu, 0x6C9AF855u,
    0x11BA0373u, 0x03014BC9u, 0x34CC9207u, 0x2677DABDu, 0x7823277Cu, 0x6A986FC6u,
    0x5D55B608u, 0x4FEEFEB2u, 0x32CE0594u, 0x20754D2Eu, 0x17B894E0u, 0x0503DC5Au,
    0x1DBF2C55u, 0x0F0464EFu, 0x38C9BD21u, 0x2A72F59Bu, 0x57520EBDu, 0x45E94607u,
    0x72249FC9u, 0x609FD773u, 0x3ECB2AB2u, 0x2C706208u, 0x1BBDBBC6u, 0x0906F37Cu,
    0x7426085Au, 0x669D40E0u, 0x5150992Eu, 0x43EBD194u, 0x60297930u, 0x7292318Au,
    0x455FE844u, 0x57E4A0FEu, 0x2AC45BD8u, 0x387F1362u, 0x0FB2CAACu, 0x1D098216u,
    0x435D7FD7u, 0x51E6376Du, 0x662BEEA3u, 0x7490A619u, 0x09B05D3Fu, 0x1B0B1585u,
    0x2CC6CC4Bu, 0x3E7D84F1u, 0x26C174FEu, 0x347A3C44u, 0x03B7E58Au, 0x110CAD30u,
    0x6C2C5616u, 0x7E971EACu, 0x495AC762u, 0x5BE18FD8u, 0x05B57219u, 0x170E3AA3u,
    0x20C3E36Du, 0x3278ABD7u, 0x4F5850F1u, 0x5DE3184Bu, 0x6A2EC185u, 0x7895893Fu,
    0x2DAB90CDu, 0x3F10D877u, 0x08DD01B9u, 0x1A664903u, 0x6746B225u, 0x75FDFA9Fu,
    0x42302351u, 0x508B6BEBu, 0x0EDF962Au, 0x1C64DE90u, 0x2BA9075Eu, 0x39124FE4u,
    0x4432B4C2u, 0x5689FC78u, 0x614425B6u, 0x73FF6D0Cu, 0x6B439D03u, 0x79F8D5B9u,
    0x4E350C77u, 0x5C8E44CDu, 0x21AEBFEBu, 0x3315F751u, 0x04D82E9Fu, 0x16636625u,
    0x48379BE4u, 0x5A8CD35Eu, 0x6D410A90u, 0x7FFA422Au, 0x02DAB90Cu, 0x1061F1B6u,
    0x27AC2878u, 0x351760C2u, 0x16D5C866u, 0x046E80DCu, 0x33A35912u, 0x211811A8u,
    0x5C38EA8Eu, 0x4E83A234u, 0x794E7BFAu, 0x6BF53340u, 0x35A1CE81u, 0x271A863Bu,
    0x10D75FF5u, 0x026C174Fu, 0x7F4CEC69u, 0x6DF7A4D3u, 0x5A3A7D1Du, 0x488135A7u,
    0x503DC5A8u, 0x42868D12u, 0x754B54DCu, 0x67F01C66u, 0x1AD0E740u, 0x086BAFFAu,
    0x3FA67634u, 0x2D1D3E8Eu, 0x7349C34Fu, 0x61F28BF5u, 0x563F523Bu, 0x44841A81u,
    0x39A4E1A7u, 0x2B1FA91Du, 0x1CD270D3u, 0x0E693869u,
};
inline uint32_t crcIslandTableStable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kIslandTableStable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// FenceLayoutDense: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemFenceLayoutDense { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveFenceLayoutDense(ItemFenceLayoutDense* items, size_t n, float avail, float gap = 0.0f) {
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

inline uint32_t hashLaneMix(const void* data, size_t n, uint32_t seed = 0x91A26CF9u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2A8E7A63u; k = (k << 12) | (k >> 20); k *= 0x8F9675B9u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x238E1057u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2A8E7A63u; t = (t << 12) | (t >> 20); t *= 0x8F9675B9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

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
