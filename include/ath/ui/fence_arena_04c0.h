// include/ath/ui/fence_arena_04c0.h
// ath engine 41.30-beta -- ui/ui
#pragma once
#include <cstdlib>
#include <utility>
#include <mutex>
#include <cstring>
#include <array>
#include "ath/net/bucket_set_055f.h"
#include "ath/ui/handle_pool_0989.h"
#include "ath/net/voice_planner_0373.h"

namespace ath::ui {

static constexpr const char* kBuild_04c0 = "41.30-beta";

inline uint32_t hashCellMixFast(const void* data, size_t n, uint32_t seed = 0x8ACAF196u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x269BCA09u; k = (k << 14) | (k >> 18); k *= 0xB0B3E9FBu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x09C08DF0u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x269BCA09u; t = (t << 14) | (t >> 18); t *= 0xB0B3E9FBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SocketTable: reflected CRC table for polynomial 0x3A2102E1.
static const uint32_t kSocketTable[256] = {
    0x00000000u, 0x0B23BED3u, 0x16477DA6u, 0x1D64C375u, 0x2C8EFB4Cu, 0x27AD459Fu,
    0x3AC986EAu, 0x31EA3839u, 0x2D5FF35Bu, 0x267C4D88u, 0x3B188EFDu, 0x303B302Eu,
    0x01D10817u, 0x0AF2B6C4u, 0x179675B1u, 0x1CB5CB62u, 0x2EFDE375u, 0x25DE5DA6u,
    0x38BA9ED3u, 0x33992000u, 0x02731839u, 0x0950A6EAu, 0x1434659Fu, 0x1F17DB4Cu,
    0x03A2102Eu, 0x0881AEFDu, 0x15E56D88u, 0x1EC6D35Bu, 0x2F2CEB62u, 0x240F55B1u,
    0x396B96C4u, 0x32482817u, 0x29B9C329u, 0x229A7DFAu, 0x3FFEBE8Fu, 0x34DD005Cu,
    0x05373865u, 0x0E1486B6u, 0x137045C3u, 0x1853FB10u, 0x04E63072u, 0x0FC58EA1u,
    0x12A14DD4u, 0x1982F307u, 0x2868CB3Eu, 0x234B75EDu, 0x3E2FB698u, 0x350C084Bu,
    0x0744205Cu, 0x0C679E8Fu, 0x11035DFAu, 0x1A20E329u, 0x2BCADB10u, 0x20E965C3u,
    0x3D8DA6B6u, 0x36AE1865u, 0x2A1BD307u, 0x21386DD4u, 0x3C5CAEA1u, 0x377F1072u,
    0x0695284Bu, 0x0DB69698u, 0x10D255EDu, 0x1BF1EB3Eu, 0x27318391u, 0x2C123D42u,
    0x3176FE37u, 0x3A5540E4u, 0x0BBF78DDu, 0x009CC60Eu, 0x1DF8057Bu, 0x16DBBBA8u,
    0x0A6E70CAu, 0x014DCE19u, 0x1C290D6Cu, 0x170AB3BFu, 0x26E08B86u, 0x2DC33555u,
    0x30A7F620u, 0x3B8448F3u, 0x09CC60E4u, 0x02EFDE37u, 0x1F8B1D42u, 0x14A8A391u,
    0x25429BA8u, 0x2E61257Bu, 0x3305E60Eu, 0x382658DDu, 0x249393BFu, 0x2FB02D6Cu,
    0x32D4EE19u, 0x39F750CAu, 0x081D68F3u, 0x033ED620u, 0x1E5A1555u, 0x1579AB86u,
    0x0E8840B8u, 0x05ABFE6Bu, 0x18CF3D1Eu, 0x13EC83CDu, 0x2206BBF4u, 0x29250527u,
    0x3441C652u, 0x3F627881u, 0x23D7B3E3u, 0x28F40D30u, 0x3590CE45u, 0x3EB37096u,
    0x0F5948AFu, 0x047AF67Cu, 0x191E3509u, 0x123D8BDAu, 0x2075A3CDu, 0x2B561D1Eu,
    0x3632DE6Bu, 0x3D1160B8u, 0x0CFB5881u, 0x07D8E652u, 0x1ABC2527u, 0x119F9BF4u,
    0x0D2A5096u, 0x0609EE45u, 0x1B6D2D30u, 0x104E93E3u, 0x21A4ABDAu, 0x2A871509u,
    0x37E3D67Cu, 0x3CC068AFu, 0x3A2102E1u, 0x3102BC32u, 0x2C667F47u, 0x2745C194u,
    0x16AFF9ADu, 0x1D8C477Eu, 0x00E8840Bu, 0x0BCB3AD8u, 0x177EF1BAu, 0x1C5D4F69u,
    0x01398C1Cu, 0x0A1A32CFu, 0x3BF00AF6u, 0x30D3B425u, 0x2DB77750u, 0x2694C983u,
    0x14DCE194u, 0x1FFF5F47u, 0x029B9C32u, 0x09B822E1u, 0x38521AD8u, 0x3371A40Bu,
    0x2E15677Eu, 0x2536D9ADu, 0x398312CFu, 0x32A0AC1Cu, 0x2FC46F69u, 0x24E7D1BAu,
    0x150DE983u, 0x1E2E5750u, 0x034A9425u, 0x08692AF6u, 0x1398C1C8u, 0x18BB7F1Bu,
    0x05DFBC6Eu, 0x0EFC02BDu, 0x3F163A84u, 0x34358457u, 0x29514722u, 0x2272F9F1u,
    0x3EC73293u, 0x35E48C40u, 0x28804F35u, 0x23A3F1E6u, 0x1249C9DFu, 0x196A770Cu,
    0x040EB479u, 0x0F2D0AAAu, 0x3D6522BDu, 0x36469C6Eu, 0x2B225F1Bu, 0x2001E1C8u,
    0x11EBD9F1u, 0x1AC86722u, 0x07ACA457u, 0x0C8F1A84u, 0x103AD1E6u, 0x1B196F35u,
    0x067DAC40u, 0x0D5E1293u, 0x3CB42AAAu, 0x37979479u, 0x2AF3570Cu, 0x21D0E9DFu,
    0x1D108170u, 0x16333FA3u, 0x0B57FCD6u, 0x00744205u, 0x319E7A3Cu, 0x3ABDC4EFu,
    0x27D9079Au, 0x2CFAB949u, 0x304F722Bu, 0x3B6CCCF8u, 0x26080F8Du, 0x2D2BB15Eu,
    0x1CC18967u, 0x17E237B4u, 0x0A86F4C1u, 0x01A54A12u, 0x33ED6205u, 0x38CEDCD6u,
    0x25AA1FA3u, 0x2E89A170u, 0x1F639949u, 0x1440279Au, 0x0924E4EFu, 0x02075A3Cu,
    0x1EB2915Eu, 0x15912F8Du, 0x08F5ECF8u, 0x03D6522Bu, 0x323C6A12u, 0x391FD4C1u,
    0x247B17B4u, 0x2F58A967u, 0x34A94259u, 0x3F8AFC8Au, 0x22EE3FFFu, 0x29CD812Cu,
    0x1827B915u, 0x130407C6u, 0x0E60C4B3u, 0x05437A60u, 0x19F6B102u, 0x12D50FD1u,
    0x0FB1CCA4u, 0x04927277u, 0x35784A4Eu, 0x3E5BF49Du, 0x233F37E8u, 0x281C893Bu,
    0x1A54A12Cu, 0x11771FFFu, 0x0C13DC8Au, 0x07306259u, 0x36DA5A60u, 0x3DF9E4B3u,
    0x209D27C6u, 0x2BBE9915u, 0x370B5277u, 0x3C28ECA4u, 0x214C2FD1u, 0x2A6F9102u,
    0x1B85A93Bu, 0x10A617E8u, 0x0DC2D49Du, 0x06E16A4Eu,
};
inline uint32_t crcSocketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSocketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// BoneLayoutSparse: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBoneLayoutSparse { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBoneLayoutSparse(ItemBoneLayoutSparse* items, size_t n, float avail, float gap = 8.0f) {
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

// EpochDecoderShared: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct EpochDecoderShared {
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

// ChunkSinkStable: ring of formatted log records; oldest overwritten when full.
class ChunkSinkStable {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[256];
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

// PacketLayoutLite: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemPacketLayoutLite { float basis, grow, shrink, minSize, maxSize, out; };
inline float solvePacketLayoutLite(ItemPacketLayoutLite* items, size_t n, float avail, float gap = 8.0f) {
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

// BatchDecoderLocal: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct BatchDecoderLocal {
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

// ProbeVecEx: 3-component vector helpers.
struct ProbeVecEx { float x, y, z; };
inline ProbeVecEx operator+(ProbeVecEx a, ProbeVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ProbeVecEx operator-(ProbeVecEx a, ProbeVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ProbeVecEx operator*(ProbeVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ProbeVecEx a, ProbeVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ProbeVecEx cross(ProbeVecEx a, ProbeVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ProbeVecEx a) { return std::sqrt(dot(a, a)); }
inline ProbeVecEx normalize(ProbeVecEx a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ProbeVecEx{0, 0, 0}; }
inline ProbeVecEx lerp(ProbeVecEx a, ProbeVecEx b, float t) { return a + (b - a) * t; }

// FrameDecoderFast: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct FrameDecoderFast {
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
