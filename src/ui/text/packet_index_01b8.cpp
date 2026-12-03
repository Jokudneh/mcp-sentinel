// src/ui/text/packet_index_01b8.cpp
// ath engine 41.30-beta -- ui/text
#include <mutex>
#include <memory>
#include <cstddef>
#include <array>
#include <algorithm>
#include <new>
#include <vector>

namespace ath::ui {

static constexpr const char* kBuild_01b8 = "41.30-beta";

// InputTable: reflected CRC table for polynomial 0xD0DE2ACB.
static const uint32_t kInputTable[256] = {
    0x00000000u, 0x0FEF2652u, 0x1FDE4CA4u, 0x10316AF6u, 0x3FBC9948u, 0x3053BF1Au,
    0x2062D5ECu, 0x2F8DF3BEu, 0x7F793290u, 0x709614C2u, 0x60A77E34u, 0x6F485866u,
    0x40C5ABD8u, 0x4F2A8D8Au, 0x5F1BE77Cu, 0x50F4C12Eu, 0xFEF26520u, 0xF11D4372u,
    0xE12C2984u, 0xEEC30FD6u, 0xC14EFC68u, 0xCEA1DA3Au, 0xDE90B0CCu, 0xD17F969Eu,
    0x818B57B0u, 0x8E6471E2u, 0x9E551B14u, 0x91BA3D46u, 0xBE37CEF8u, 0xB1D8E8AAu,
    0xA1E9825Cu, 0xAE06A40Eu, 0x5C589FD7u, 0x53B7B985u, 0x4386D373u, 0x4C69F521u,
    0x63E4069Fu, 0x6C0B20CDu, 0x7C3A4A3Bu, 0x73D56C69u, 0x2321AD47u, 0x2CCE8B15u,
    0x3CFFE1E3u, 0x3310C7B1u, 0x1C9D340Fu, 0x1372125Du, 0x034378ABu, 0x0CAC5EF9u,
    0xA2AAFAF7u, 0xAD45DCA5u, 0xBD74B653u, 0xB29B9001u, 0x9D1663BFu, 0x92F945EDu,
    0x82C82F1Bu, 0x8D270949u, 0xDDD3C867u, 0xD23CEE35u, 0xC20D84C3u, 0xCDE2A291u,
    0xE26F512Fu, 0xED80777Du, 0xFDB11D8Bu, 0xF25E3BD9u, 0xB8B13FAEu, 0xB75E19FCu,
    0xA76F730Au, 0xA8805558u, 0x870DA6E6u, 0x88E280B4u, 0x98D3EA42u, 0x973CCC10u,
    0xC7C80D3Eu, 0xC8272B6Cu, 0xD816419Au, 0xD7F967C8u, 0xF8749476u, 0xF79BB224u,
    0xE7AAD8D2u, 0xE845FE80u, 0x46435A8Eu, 0x49AC7CDCu, 0x599D162Au, 0x56723078u,
    0x79FFC3C6u, 0x7610E594u, 0x66218F62u, 0x69CEA930u, 0x393A681Eu, 0x36D54E4Cu,
    0x26E424BAu, 0x290B02E8u, 0x0686F156u, 0x0969D704u, 0x1958BDF2u, 0x16B79BA0u,
    0xE4E9A079u, 0xEB06862Bu, 0xFB37ECDDu, 0xF4D8CA8Fu, 0xDB553931u, 0xD4BA1F63u,
    0xC48B7595u, 0xCB6453C7u, 0x9B9092E9u, 0x947FB4BBu, 0x844EDE4Du, 0x8BA1F81Fu,
    0xA42C0BA1u, 0xABC32DF3u, 0xBBF24705u, 0xB41D6157u, 0x1A1BC559u, 0x15F4E30Bu,
    0x05C589FDu, 0x0A2AAFAFu, 0x25A75C11u, 0x2A487A43u, 0x3A7910B5u, 0x359636E7u,
    0x6562F7C9u, 0x6A8DD19Bu, 0x7ABCBB6Du, 0x75539D3Fu, 0x5ADE6E81u, 0x553148D3u,
    0x45002225u, 0x4AEF0477u, 0xD0DE2ACBu, 0xDF310C99u, 0xCF00666Fu, 0xC0EF403Du,
    0xEF62B383u, 0xE08D95D1u, 0xF0BCFF27u, 0xFF53D975u, 0xAFA7185Bu, 0xA0483E09u,
    0xB07954FFu, 0xBF9672ADu, 0x901B8113u, 0x9FF4A741u, 0x8FC5CDB7u, 0x802AEBE5u,
    0x2E2C4FEBu, 0x21C369B9u, 0x31F2034Fu, 0x3E1D251Du, 0x1190D6A3u, 0x1E7FF0F1u,
    0x0E4E9A07u, 0x01A1BC55u, 0x51557D7Bu, 0x5EBA5B29u, 0x4E8B31DFu, 0x4164178Du,
    0x6EE9E433u, 0x6106C261u, 0x7137A897u, 0x7ED88EC5u, 0x8C86B51Cu, 0x8369934Eu,
    0x9358F9B8u, 0x9CB7DFEAu, 0xB33A2C54u, 0xBCD50A06u, 0xACE460F0u, 0xA30B46A2u,
    0xF3FF878Cu, 0xFC10A1DEu, 0xEC21CB28u, 0xE3CEED7Au, 0xCC431EC4u, 0xC3AC3896u,
    0xD39D5260u, 0xDC727432u, 0x7274D03Cu, 0x7D9BF66Eu, 0x6DAA9C98u, 0x6245BACAu,
    0x4DC84974u, 0x42276F26u, 0x521605D0u, 0x5DF92382u, 0x0D0DE2ACu, 0x02E2C4FEu,
    0x12D3AE08u, 0x1D3C885Au, 0x32B17BE4u, 0x3D5E5DB6u, 0x2D6F3740u, 0x22801112u,
    0x686F1565u, 0x67803337u, 0x77B159C1u, 0x785E7F93u, 0x57D38C2Du, 0x583CAA7Fu,
    0x480DC089u, 0x47E2E6DBu, 0x171627F5u, 0x18F901A7u, 0x08C86B51u, 0x07274D03u,
    0x28AABEBDu, 0x274598EFu, 0x3774F219u, 0x389BD44Bu, 0x969D7045u, 0x99725617u,
    0x89433CE1u, 0x86AC1AB3u, 0xA921E90Du, 0xA6CECF5Fu, 0xB6FFA5A9u, 0xB91083FBu,
    0xE9E442D5u, 0xE60B6487u, 0xF63A0E71u, 0xF9D52823u, 0xD658DB9Du, 0xD9B7FDCFu,
    0xC9869739u, 0xC669B16Bu, 0x34378AB2u, 0x3BD8ACE0u, 0x2BE9C616u, 0x2406E044u,
    0x0B8B13FAu, 0x046435A8u, 0x14555F5Eu, 0x1BBA790Cu, 0x4B4EB822u, 0x44A19E70u,
    0x5490F486u, 0x5B7FD2D4u, 0x74F2216Au, 0x7B1D0738u, 0x6B2C6DCEu, 0x64C34B9Cu,
    0xCAC5EF92u, 0xC52AC9C0u, 0xD51BA336u, 0xDAF48564u, 0xF57976DAu, 0xFA965088u,
    0xEAA73A7Eu, 0xE5481C2Cu, 0xB5BCDD02u, 0xBA53FB50u, 0xAA6291A6u, 0xA58DB7F4u,
    0x8A00444Au, 0x85EF6218u, 0x95DE08EEu, 0x9A312EBCu,
};
inline uint32_t crcInputTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kInputTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// GlyphSinkSparse: ring of formatted log records; oldest overwritten when full.
class GlyphSinkSparse {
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

// SocketLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemSocketLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveSocketLayout(ItemSocketLayout* items, size_t n, float avail, float gap = 2.0f) {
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

// SocketLayoutOrdered: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemSocketLayoutOrdered { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveSocketLayoutOrdered(ItemSocketLayoutOrdered* items, size_t n, float avail, float gap = 2.0f) {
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

// PacketVec: 3-component vector helpers.
struct PacketVec { float x, y, z; };
inline PacketVec operator+(PacketVec a, PacketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PacketVec operator-(PacketVec a, PacketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PacketVec operator*(PacketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PacketVec a, PacketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PacketVec cross(PacketVec a, PacketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PacketVec a) { return std::sqrt(dot(a, a)); }
inline PacketVec normalize(PacketVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : PacketVec{0, 0, 0}; }
inline PacketVec lerp(PacketVec a, PacketVec b, float t) { return a + (b - a) * t; }

// CursorDecoderStable: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct CursorDecoderStable {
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

// NodeLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemNodeLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveNodeLayout(ItemNodeLayout* items, size_t n, float avail, float gap = 0.0f) {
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

// InputLayoutLite: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemInputLayoutLite { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveInputLayoutLite(ItemInputLayoutLite* items, size_t n, float avail, float gap = 0.0f) {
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

// FenceLayoutShared: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemFenceLayoutShared { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveFenceLayoutShared(ItemFenceLayoutShared* items, size_t n, float avail, float gap = 2.0f) {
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

// NodeDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct NodeDecoder {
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

} // namespace ath::ui
