// src/ui/text/frame_index_0630.cpp
// ath engine 41.30-beta -- ui/text
#include <thread>
#include <cstddef>
#include <vector>
#include <cmath>
#include <cstring>
#include <condition_variable>
#include <utility>

namespace ath::ui {

static constexpr const char* kBuild_0630 = "41.30-beta";

// PixelSinkLocal: ring of formatted log records; oldest overwritten when full.
class PixelSinkLocal {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashTokenMixPacked(const void* data, size_t n, uint32_t seed = 0x8AFAB2BEu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x341DE34Fu; k = (k << 11) | (k >> 21); k *= 0xFDB6895Bu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x588A80F2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x341DE34Fu; t = (t << 11) | (t >> 21); t *= 0xFDB6895Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LayerDecoderPacked: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct LayerDecoderPacked {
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

// HandleLayoutEx: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemHandleLayoutEx { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveHandleLayoutEx(ItemHandleLayoutEx* items, size_t n, float avail, float gap = 4.0f) {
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

// BoneLayoutLocal: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBoneLayoutLocal { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBoneLayoutLocal(ItemBoneLayoutLocal* items, size_t n, float avail, float gap = 2.0f) {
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

// TokenTable: reflected CRC table for polynomial 0x138DA16B.
static const uint32_t kTokenTable[256] = {
    0x00000000u, 0x08972764u, 0x112E4EC8u, 0x19B969ACu, 0x0547DF47u, 0x0DD0F823u,
    0x1469918Fu, 0x1CFEB6EBu, 0x0A8FBE8Eu, 0x021899EAu, 0x1BA1F046u, 0x1336D722u,
    0x0FC861C9u, 0x075F46ADu, 0x1EE62F01u, 0x16710865u, 0x151F7D1Cu, 0x1D885A78u,
    0x043133D4u, 0x0CA614B0u, 0x1058A25Bu, 0x18CF853Fu, 0x0176EC93u, 0x09E1CBF7u,
    0x1F90C392u, 0x1707E4F6u, 0x0EBE8D5Au, 0x0629AA3Eu, 0x1AD71CD5u, 0x12403BB1u,
    0x0BF9521Du, 0x036E7579u, 0x0D25B8EFu, 0x05B29F8Bu, 0x1C0BF627u, 0x149CD143u,
    0x086267A8u, 0x00F540CCu, 0x194C2960u, 0x11DB0E04u, 0x07AA0661u, 0x0F3D2105u,
    0x168448A9u, 0x1E136FCDu, 0x02EDD926u, 0x0A7AFE42u, 0x13C397EEu, 0x1B54B08Au,
    0x183AC5F3u, 0x10ADE297u, 0x09148B3Bu, 0x0183AC5Fu, 0x1D7D1AB4u, 0x15EA3DD0u,
    0x0C53547Cu, 0x04C47318u, 0x12B57B7Du, 0x1A225C19u, 0x039B35B5u, 0x0B0C12D1u,
    0x17F2A43Au, 0x1F65835Eu, 0x06DCEAF2u, 0x0E4BCD96u, 0x1A4B71DEu, 0x12DC56BAu,
    0x0B653F16u, 0x03F21872u, 0x1F0CAE99u, 0x179B89FDu, 0x0E22E051u, 0x06B5C735u,
    0x10C4CF50u, 0x1853E834u, 0x01EA8198u, 0x097DA6FCu, 0x15831017u, 0x1D143773u,
    0x04AD5EDFu, 0x0C3A79BBu, 0x0F540CC2u, 0x07C32BA6u, 0x1E7A420Au, 0x16ED656Eu,
    0x0A13D385u, 0x0284F4E1u, 0x1B3D9D4Du, 0x13AABA29u, 0x05DBB24Cu, 0x0D4C9528u,
    0x14F5FC84u, 0x1C62DBE0u, 0x009C6D0Bu, 0x080B4A6Fu, 0x11B223C3u, 0x192504A7u,
    0x176EC931u, 0x1FF9EE55u, 0x064087F9u, 0x0ED7A09Du, 0x12291676u, 0x1ABE3112u,
    0x030758BEu, 0x0B907FDAu, 0x1DE177BFu, 0x157650DBu, 0x0CCF3977u, 0x04581E13u,
    0x18A6A8F8u, 0x10318F9Cu, 0x0988E630u, 0x011FC154u, 0x0271B42Du, 0x0AE69349u,
    0x135FFAE5u, 0x1BC8DD81u, 0x07366B6Au, 0x0FA14C0Eu, 0x161825A2u, 0x1E8F02C6u,
    0x08FE0AA3u, 0x00692DC7u, 0x19D0446Bu, 0x1147630Fu, 0x0DB9D5E4u, 0x052EF280u,
    0x1C979B2Cu, 0x1400BC48u, 0x138DA16Bu, 0x1B1A860Fu, 0x02A3EFA3u, 0x0A34C8C7u,
    0x16CA7E2Cu, 0x1E5D5948u, 0x07E430E4u, 0x0F731780u, 0x19021FE5u, 0x11953881u,
    0x082C512Du, 0x00BB7649u, 0x1C45C0A2u, 0x14D2E7C6u, 0x0D6B8E6Au, 0x05FCA90Eu,
    0x0692DC77u, 0x0E05FB13u, 0x17BC92BFu, 0x1F2BB5DBu, 0x03D50330u, 0x0B422454u,
    0x12FB4DF8u, 0x1A6C6A9Cu, 0x0C1D62F9u, 0x048A459Du, 0x1D332C31u, 0x15A40B55u,
    0x095ABDBEu, 0x01CD9ADAu, 0x1874F376u, 0x10E3D412u, 0x1EA81984u, 0x163F3EE0u,
    0x0F86574Cu, 0x07117028u, 0x1BEFC6C3u, 0x1378E1A7u, 0x0AC1880Bu, 0x0256AF6Fu,
    0x1427A70Au, 0x1CB0806Eu, 0x0509E9C2u, 0x0D9ECEA6u, 0x1160784Du, 0x19F75F29u,
    0x004E3685u, 0x08D911E1u, 0x0BB76498u, 0x032043FCu, 0x1A992A50u, 0x120E0D34u,
    0x0EF0BBDFu, 0x06679CBBu, 0x1FDEF517u, 0x1749D273u, 0x0138DA16u, 0x09AFFD72u,
    0x101694DEu, 0x1881B3BAu, 0x047F0551u, 0x0CE82235u, 0x15514B99u, 0x1DC66CFDu,
    0x09C6D0B5u, 0x0151F7D1u, 0x18E89E7Du, 0x107FB919u, 0x0C810FF2u, 0x04162896u,
    0x1DAF413Au, 0x1538665Eu, 0x03496E3Bu, 0x0BDE495Fu, 0x126720F3u, 0x1AF00797u,
    0x060EB17Cu, 0x0E999618u, 0x1720FFB4u, 0x1FB7D8D0u, 0x1CD9ADA9u, 0x144E8ACDu,
    0x0DF7E361u, 0x0560C405u, 0x199E72EEu, 0x1109558Au, 0x08B03C26u, 0x00271B42u,
    0x16561327u, 0x1EC13443u, 0x07785DEFu, 0x0FEF7A8Bu, 0x1311CC60u, 0x1B86EB04u,
    0x023F82A8u, 0x0AA8A5CCu, 0x04E3685Au, 0x0C744F3Eu, 0x15CD2692u, 0x1D5A01F6u,
    0x01A4B71Du, 0x09339079u, 0x108AF9D5u, 0x181DDEB1u, 0x0E6CD6D4u, 0x06FBF1B0u,
    0x1F42981Cu, 0x17D5BF78u, 0x0B2B0993u, 0x03BC2EF7u, 0x1A05475Bu, 0x1292603Fu,
    0x11FC1546u, 0x196B3222u, 0x00D25B8Eu, 0x08457CEAu, 0x14BBCA01u, 0x1C2CED65u,
    0x059584C9u, 0x0D02A3ADu, 0x1B73ABC8u, 0x13E48CACu, 0x0A5DE500u, 0x02CAC264u,
    0x1E34748Fu, 0x16A353EBu, 0x0F1A3A47u, 0x078D1D23u,
};
inline uint32_t crcTokenTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTokenTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::ui
