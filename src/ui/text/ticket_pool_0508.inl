// src/ui/text/ticket_pool_0508.inl
// ath engine 41.30-beta -- ui/text
#include <memory>
#include <string>
#include <utility>
#include <new>
#include <atomic>
#include <algorithm>
#include "ath/core/tile_cache_0747.h"

namespace ath::ui {

static constexpr const char* kBuild_0508 = "41.30-beta";

// SlotSink: ring of formatted log records; oldest overwritten when full.
class SlotSink {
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

// BoneDecoderDense: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct BoneDecoderDense {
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

// HandleLayoutOrdered: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemHandleLayoutOrdered { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveHandleLayoutOrdered(ItemHandleLayoutOrdered* items, size_t n, float avail, float gap = 0.0f) {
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

// SocketLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemSocketLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveSocketLayout(ItemSocketLayout* items, size_t n, float avail, float gap = 0.0f) {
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

// LayerTable: reflected CRC table for polynomial 0xF7A824CF.
static const uint32_t kLayerTable[256] = {
    0x00000000u, 0xB3A7CF41u, 0x881FD71Du, 0x3BB8185Cu, 0xFF6FE7A5u, 0x4CC828E4u,
    0x777030B8u, 0xC4D7FFF9u, 0x118F86D5u, 0xA2284994u, 0x999051C8u, 0x2A379E89u,
    0xEEE06170u, 0x5D47AE31u, 0x66FFB66Du, 0xD558792Cu, 0x231F0DAAu, 0x90B8C2EBu,
    0xAB00DAB7u, 0x18A715F6u, 0xDC70EA0Fu, 0x6FD7254Eu, 0x546F3D12u, 0xE7C8F253u,
    0x32908B7Fu, 0x8137443Eu, 0xBA8F5C62u, 0x09289323u, 0xCDFF6CDAu, 0x7E58A39Bu,
    0x45E0BBC7u, 0xF6477486u, 0x463E1B54u, 0xF599D415u, 0xCE21CC49u, 0x7D860308u,
    0xB951FCF1u, 0x0AF633B0u, 0x314E2BECu, 0x82E9E4ADu, 0x57B19D81u, 0xE41652C0u,
    0xDFAE4A9Cu, 0x6C0985DDu, 0xA8DE7A24u, 0x1B79B565u, 0x20C1AD39u, 0x93666278u,
    0x652116FEu, 0xD686D9BFu, 0xED3EC1E3u, 0x5E990EA2u, 0x9A4EF15Bu, 0x29E93E1Au,
    0x12512646u, 0xA1F6E907u, 0x74AE902Bu, 0xC7095F6Au, 0xFCB14736u, 0x4F168877u,
    0x8BC1778Eu, 0x3866B8CFu, 0x03DEA093u, 0xB0796FD2u, 0x8C7C36A8u, 0x3FDBF9E9u,
    0x0463E1B5u, 0xB7C42EF4u, 0x7313D10Du, 0xC0B41E4Cu, 0xFB0C0610u, 0x48ABC951u,
    0x9DF3B07Du, 0x2E547F3Cu, 0x15EC6760u, 0xA64BA821u, 0x629C57D8u, 0xD13B9899u,
    0xEA8380C5u, 0x59244F84u, 0xAF633B02u, 0x1CC4F443u, 0x277CEC1Fu, 0x94DB235Eu,
    0x500CDCA7u, 0xE3AB13E6u, 0xD8130BBAu, 0x6BB4C4FBu, 0xBEECBDD7u, 0x0D4B7296u,
    0x36F36ACAu, 0x8554A58Bu, 0x41835A72u, 0xF2249533u, 0xC99C8D6Fu, 0x7A3B422Eu,
    0xCA422DFCu, 0x79E5E2BDu, 0x425DFAE1u, 0xF1FA35A0u, 0x352DCA59u, 0x868A0518u,
    0xBD321D44u, 0x0E95D205u, 0xDBCDAB29u, 0x686A6468u, 0x53D27C34u, 0xE075B375u,
    0x24A24C8Cu, 0x970583CDu, 0xACBD9B91u, 0x1F1A54D0u, 0xE95D2056u, 0x5AFAEF17u,
    0x6142F74Bu, 0xD2E5380Au, 0x1632C7F3u, 0xA59508B2u, 0x9E2D10EEu, 0x2D8ADFAFu,
    0xF8D2A683u, 0x4B7569C2u, 0x70CD719Eu, 0xC36ABEDFu, 0x07BD4126u, 0xB41A8E67u,
    0x8FA2963Bu, 0x3C05597Au, 0xF7A824CFu, 0x440FEB8Eu, 0x7FB7F3D2u, 0xCC103C93u,
    0x08C7C36Au, 0xBB600C2Bu, 0x80D81477u, 0x337FDB36u, 0xE627A21Au, 0x55806D5Bu,
    0x6E387507u, 0xDD9FBA46u, 0x194845BFu, 0xAAEF8AFEu, 0x915792A2u, 0x22F05DE3u,
    0xD4B72965u, 0x6710E624u, 0x5CA8FE78u, 0xEF0F3139u, 0x2BD8CEC0u, 0x987F0181u,
    0xA3C719DDu, 0x1060D69Cu, 0xC538AFB0u, 0x769F60F1u, 0x4D2778ADu, 0xFE80B7ECu,
    0x3A574815u, 0x89F08754u, 0xB2489F08u, 0x01EF5049u, 0xB1963F9Bu, 0x0231F0DAu,
    0x3989E886u, 0x8A2E27C7u, 0x4EF9D83Eu, 0xFD5E177Fu, 0xC6E60F23u, 0x7541C062u,
    0xA019B94Eu, 0x13BE760Fu, 0x28066E53u, 0x9BA1A112u, 0x5F765EEBu, 0xECD191AAu,
    0xD76989F6u, 0x64CE46B7u, 0x92893231u, 0x212EFD70u, 0x1A96E52Cu, 0xA9312A6Du,
    0x6DE6D594u, 0xDE411AD5u, 0xE5F90289u, 0x565ECDC8u, 0x8306B4E4u, 0x30A17BA5u,
    0x0B1963F9u, 0xB8BEACB8u, 0x7C695341u, 0xCFCE9C00u, 0xF476845Cu, 0x47D14B1Du,
    0x7BD41267u, 0xC873DD26u, 0xF3CBC57Au, 0x406C0A3Bu, 0x84BBF5C2u, 0x371C3A83u,
    0x0CA422DFu, 0xBF03ED9Eu, 0x6A5B94B2u, 0xD9FC5BF3u, 0xE24443AFu, 0x51E38CEEu,
    0x95347317u, 0x2693BC56u, 0x1D2BA40Au, 0xAE8C6B4Bu, 0x58CB1FCDu, 0xEB6CD08Cu,
    0xD0D4C8D0u, 0x63730791u, 0xA7A4F868u, 0x14033729u, 0x2FBB2F75u, 0x9C1CE034u,
    0x49449918u, 0xFAE35659u, 0xC15B4E05u, 0x72FC8144u, 0xB62B7EBDu, 0x058CB1FCu,
    0x3E34A9A0u, 0x8D9366E1u, 0x3DEA0933u, 0x8E4DC672u, 0xB5F5DE2Eu, 0x0652116Fu,
    0xC285EE96u, 0x712221D7u, 0x4A9A398Bu, 0xF93DF6CAu, 0x2C658FE6u, 0x9FC240A7u,
    0xA47A58FBu, 0x17DD97BAu, 0xD30A6843u, 0x60ADA702u, 0x5B15BF5Eu, 0xE8B2701Fu,
    0x1EF50499u, 0xAD52CBD8u, 0x96EAD384u, 0x254D1CC5u, 0xE19AE33Cu, 0x523D2C7Du,
    0x69853421u, 0xDA22FB60u, 0x0F7A824Cu, 0xBCDD4D0Du, 0x87655551u, 0x34C29A10u,
    0xF01565E9u, 0x43B2AAA8u, 0x780AB2F4u, 0xCBAD7DB5u,
};
inline uint32_t crcLayerTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLayerTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// FrameLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemFrameLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveFrameLayout(ItemFrameLayout* items, size_t n, float avail, float gap = 0.0f) {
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

inline uint32_t hashFrameMixEx(const void* data, size_t n, uint32_t seed = 0xFDD0BA19u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3A4634F7u; k = (k << 12) | (k >> 20); k *= 0x39CE245Fu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x44B670EAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3A4634F7u; t = (t << 12) | (t >> 20); t *= 0x39CE245Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CursorLayoutDense: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemCursorLayoutDense { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveCursorLayoutDense(ItemCursorLayoutDense* items, size_t n, float avail, float gap = 0.0f) {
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

// TileSink: ring of formatted log records; oldest overwritten when full.
class TileSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashBoneMix(const void* data, size_t n, uint32_t seed = 0x26358113u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xECFF6BE3u; k = (k << 11) | (k >> 21); k *= 0x011A1F1Du;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xA8BB2B48u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xECFF6BE3u; t = (t << 11) | (t >> 21); t *= 0x011A1F1Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// GlyphSinkFast: ring of formatted log records; oldest overwritten when full.
class GlyphSinkFast {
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

// IslandLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemIslandLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveIslandLayout(ItemIslandLayout* items, size_t n, float avail, float gap = 4.0f) {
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

// HandleTable: reflected CRC table for polynomial 0x6CF40ABF.
static const uint32_t kHandleTable[256] = {
    0x00000000u, 0x6D9E3280u, 0x02D4707Fu, 0x6F4A42FFu, 0x05A8E0FEu, 0x6836D27Eu,
    0x077C9081u, 0x6AE2A201u, 0x0B51C1FCu, 0x66CFF37Cu, 0x0985B183u, 0x641B8303u,
    0x0EF92102u, 0x63671382u, 0x0C2D517Du, 0x61B363FDu, 0x16A383F8u, 0x7B3DB178u,
    0x1477F387u, 0x79E9C107u, 0x130B6306u, 0x7E955186u, 0x11DF1379u, 0x7C4121F9u,
    0x1DF24204u, 0x706C7084u, 0x1F26327Bu, 0x72B800FBu, 0x185AA2FAu, 0x75C4907Au,
    0x1A8ED285u, 0x7710E005u, 0x2D4707F0u, 0x40D93570u, 0x2F93778Fu, 0x420D450Fu,
    0x28EFE70Eu, 0x4571D58Eu, 0x2A3B9771u, 0x47A5A5F1u, 0x2616C60Cu, 0x4B88F48Cu,
    0x24C2B673u, 0x495C84F3u, 0x23BE26F2u, 0x4E201472u, 0x216A568Du, 0x4CF4640Du,
    0x3BE48408u, 0x567AB688u, 0x3930F477u, 0x54AEC6F7u, 0x3E4C64F6u, 0x53D25676u,
    0x3C981489u, 0x51062609u, 0x30B545F4u, 0x5D2B7774u, 0x3261358Bu, 0x5FFF070Bu,
    0x351DA50Au, 0x5883978Au, 0x37C9D575u, 0x5A57E7F5u, 0x5A8E0FE0u, 0x37103D60u,
    0x585A7F9Fu, 0x35C44D1Fu, 0x5F26EF1Eu, 0x32B8DD9Eu, 0x5DF29F61u, 0x306CADE1u,
    0x51DFCE1Cu, 0x3C41FC9Cu, 0x530BBE63u, 0x3E958CE3u, 0x54772EE2u, 0x39E91C62u,
    0x56A35E9Du, 0x3B3D6C1Du, 0x4C2D8C18u, 0x21B3BE98u, 0x4EF9FC67u, 0x2367CEE7u,
    0x49856CE6u, 0x241B5E66u, 0x4B511C99u, 0x26CF2E19u, 0x477C4DE4u, 0x2AE27F64u,
    0x45A83D9Bu, 0x28360F1Bu, 0x42D4AD1Au, 0x2F4A9F9Au, 0x4000DD65u, 0x2D9EEFE5u,
    0x77C90810u, 0x1A573A90u, 0x751D786Fu, 0x18834AEFu, 0x7261E8EEu, 0x1FFFDA6Eu,
    0x70B59891u, 0x1D2BAA11u, 0x7C98C9ECu, 0x1106FB6Cu, 0x7E4CB993u, 0x13D28B13u,
    0x79302912u, 0x14AE1B92u, 0x7BE4596Du, 0x167A6BEDu, 0x616A8BE8u, 0x0CF4B968u,
    0x63BEFB97u, 0x0E20C917u, 0x64C26B16u, 0x095C5996u, 0x66161B69u, 0x0B8829E9u,
    0x6A3B4A14u, 0x07A57894u, 0x68EF3A6Bu, 0x057108EBu, 0x6F93AAEAu, 0x020D986Au,
    0x6D47DA95u, 0x00D9E815u, 0x6CF40ABFu, 0x016A383Fu, 0x6E207AC0u, 0x03BE4840u,
    0x695CEA41u, 0x04C2D8C1u, 0x6B889A3Eu, 0x0616A8BEu, 0x67A5CB43u, 0x0A3BF9C3u,
    0x6571BB3Cu, 0x08EF89BCu, 0x620D2BBDu, 0x0F93193Du, 0x60D95BC2u, 0x0D476942u,
    0x7A578947u, 0x17C9BBC7u, 0x7883F938u, 0x151DCBB8u, 0x7FFF69B9u, 0x12615B39u,
    0x7D2B19C6u, 0x10B52B46u, 0x710648BBu, 0x1C987A3Bu, 0x73D238C4u, 0x1E4C0A44u,
    0x74AEA845u, 0x19309AC5u, 0x767AD83Au, 0x1BE4EABAu, 0x41B30D4Fu, 0x2C2D3FCFu,
    0x43677D30u, 0x2EF94FB0u, 0x441BEDB1u, 0x2985DF31u, 0x46CF9DCEu, 0x2B51AF4Eu,
    0x4AE2CCB3u, 0x277CFE33u, 0x4836BCCCu, 0x25A88E4Cu, 0x4F4A2C4Du, 0x22D41ECDu,
    0x4D9E5C32u, 0x20006EB2u, 0x57108EB7u, 0x3A8EBC37u, 0x55C4FEC8u, 0x385ACC48u,
    0x52B86E49u, 0x3F265CC9u, 0x506C1E36u, 0x3DF22CB6u, 0x5C414F4Bu, 0x31DF7DCBu,
    0x5E953F34u, 0x330B0DB4u, 0x59E9AFB5u, 0x34779D35u, 0x5B3DDFCAu, 0x36A3ED4Au,
    0x367A055Fu, 0x5BE437DFu, 0x34AE7520u, 0x593047A0u, 0x33D2E5A1u, 0x5E4CD721u,
    0x310695DEu, 0x5C98A75Eu, 0x3D2BC4A3u, 0x50B5F623u, 0x3FFFB4DCu, 0x5261865Cu,
    0x3883245Du, 0x551D16DDu, 0x3A575422u, 0x57C966A2u, 0x20D986A7u, 0x4D47B427u,
    0x220DF6D8u, 0x4F93C458u, 0x25716659u, 0x48EF54D9u, 0x27A51626u, 0x4A3B24A6u,
    0x2B88475Bu, 0x461675DBu, 0x295C3724u, 0x44C205A4u, 0x2E20A7A5u, 0x43BE9525u,
    0x2CF4D7DAu, 0x416AE55Au, 0x1B3D02AFu, 0x76A3302Fu, 0x19E972D0u, 0x74774050u,
    0x1E95E251u, 0x730BD0D1u, 0x1C41922Eu, 0x71DFA0AEu, 0x106CC353u, 0x7DF2F1D3u,
    0x12B8B32Cu, 0x7F2681ACu, 0x15C423ADu, 0x785A112Du, 0x171053D2u, 0x7A8E6152u,
    0x0D9E8157u, 0x6000B3D7u, 0x0F4AF128u, 0x62D4C3A8u, 0x083661A9u, 0x65A85329u,
    0x0AE211D6u, 0x677C2356u, 0x06CF40ABu, 0x6B51722Bu, 0x041B30D4u, 0x69850254u,
    0x0367A055u, 0x6EF992D5u, 0x01B3D02Au, 0x6C2DE2AAu,
};
inline uint32_t crcHandleTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kHandleTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// HandleDecoderLinear: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct HandleDecoderLinear {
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

} // namespace ath::ui
