// src/ui/layout/epoch_ring_06fa.cpp
// ath engine 41.30-beta -- ui/layout
#include <cstdlib>
#include <utility>
#include <functional>
#include <cstdint>
#include <new>
#include <cstring>
#include <array>
#include <memory>
#include <cstddef>
#include <algorithm>

namespace ath::ui {

static constexpr const char* kBuild_06fa = "41.30-beta";

// SocketTable: reflected CRC table for polynomial 0xFE88D3DD.
static const uint32_t kSocketTable[256] = {
    0x00000000u, 0xBB9DFAB2u, 0x8A2A52DFu, 0x31B7A86Du, 0xE9450205u, 0x52D8F8B7u,
    0x636F50DAu, 0xD8F2AA68u, 0x2F9BA3B1u, 0x94065903u, 0xA5B1F16Eu, 0x1E2C0BDCu,
    0xC6DEA1B4u, 0x7D435B06u, 0x4CF4F36Bu, 0xF76909D9u, 0x5F374762u, 0xE4AABDD0u,
    0xD51D15BDu, 0x6E80EF0Fu, 0xB6724567u, 0x0DEFBFD5u, 0x3C5817B8u, 0x87C5ED0Au,
    0x70ACE4D3u, 0xCB311E61u, 0xFA86B60Cu, 0x411B4CBEu, 0x99E9E6D6u, 0x22741C64u,
    0x13C3B409u, 0xA85E4EBBu, 0xBE6E8EC4u, 0x05F37476u, 0x3444DC1Bu, 0x8FD926A9u,
    0x572B8CC1u, 0xECB67673u, 0xDD01DE1Eu, 0x669C24ACu, 0x91F52D75u, 0x2A68D7C7u,
    0x1BDF7FAAu, 0xA0428518u, 0x78B02F70u, 0xC32DD5C2u, 0xF29A7DAFu, 0x4907871Du,
    0xE159C9A6u, 0x5AC43314u, 0x6B739B79u, 0xD0EE61CBu, 0x081CCBA3u, 0xB3813111u,
    0x8236997Cu, 0x39AB63CEu, 0xCEC26A17u, 0x755F90A5u, 0x44E838C8u, 0xFF75C27Au,
    0x27876812u, 0x9C1A92A0u, 0xADAD3ACDu, 0x1630C07Fu, 0x81CCBA33u, 0x3A514081u,
    0x0BE6E8ECu, 0xB07B125Eu, 0x6889B836u, 0xD3144284u, 0xE2A3EAE9u, 0x593E105Bu,
    0xAE571982u, 0x15CAE330u, 0x247D4B5Du, 0x9FE0B1EFu, 0x47121B87u, 0xFC8FE135u,
    0xCD384958u, 0x76A5B3EAu, 0xDEFBFD51u, 0x656607E3u, 0x54D1AF8Eu, 0xEF4C553Cu,
    0x37BEFF54u, 0x8C2305E6u, 0xBD94AD8Bu, 0x06095739u, 0xF1605EE0u, 0x4AFDA452u,
    0x7B4A0C3Fu, 0xC0D7F68Du, 0x18255CE5u, 0xA3B8A657u, 0x920F0E3Au, 0x2992F488u,
    0x3FA234F7u, 0x843FCE45u, 0xB5886628u, 0x0E159C9Au, 0xD6E736F2u, 0x6D7ACC40u,
    0x5CCD642Du, 0xE7509E9Fu, 0x10399746u, 0xABA46DF4u, 0x9A13C599u, 0x218E3F2Bu,
    0xF97C9543u, 0x42E16FF1u, 0x7356C79Cu, 0xC8CB3D2Eu, 0x60957395u, 0xDB088927u,
    0xEABF214Au, 0x5122DBF8u, 0x89D07190u, 0x324D8B22u, 0x03FA234Fu, 0xB867D9FDu,
    0x4F0ED024u, 0xF4932A96u, 0xC52482FBu, 0x7EB97849u, 0xA64BD221u, 0x1DD62893u,
    0x2C6180FEu, 0x97FC7A4Cu, 0xFE88D3DDu, 0x4515296Fu, 0x74A28102u, 0xCF3F7BB0u,
    0x17CDD1D8u, 0xAC502B6Au, 0x9DE78307u, 0x267A79B5u, 0xD113706Cu, 0x6A8E8ADEu,
    0x5B3922B3u, 0xE0A4D801u, 0x38567269u, 0x83CB88DBu, 0xB27C20B6u, 0x09E1DA04u,
    0xA1BF94BFu, 0x1A226E0Du, 0x2B95C660u, 0x90083CD2u, 0x48FA96BAu, 0xF3676C08u,
    0xC2D0C465u, 0x794D3ED7u, 0x8E24370Eu, 0x35B9CDBCu, 0x040E65D1u, 0xBF939F63u,
    0x6761350Bu, 0xDCFCCFB9u, 0xED4B67D4u, 0x56D69D66u, 0x40E65D19u, 0xFB7BA7ABu,
    0xCACC0FC6u, 0x7151F574u, 0xA9A35F1Cu, 0x123EA5AEu, 0x23890DC3u, 0x9814F771u,
    0x6F7DFEA8u, 0xD4E0041Au, 0xE557AC77u, 0x5ECA56C5u, 0x8638FCADu, 0x3DA5061Fu,
    0x0C12AE72u, 0xB78F54C0u, 0x1FD11A7Bu, 0xA44CE0C9u, 0x95FB48A4u, 0x2E66B216u,
    0xF694187Eu, 0x4D09E2CCu, 0x7CBE4AA1u, 0xC723B013u, 0x304AB9CAu, 0x8BD74378u,
    0xBA60EB15u, 0x01FD11A7u, 0xD90FBBCFu, 0x6292417Du, 0x5325E910u, 0xE8B813A2u,
    0x7F4469EEu, 0xC4D9935Cu, 0xF56E3B31u, 0x4EF3C183u, 0x96016BEBu, 0x2D9C9159u,
    0x1C2B3934u, 0xA7B6C386u, 0x50DFCA5Fu, 0xEB4230EDu, 0xDAF59880u, 0x61686232u,
    0xB99AC85Au, 0x020732E8u, 0x33B09A85u, 0x882D6037u, 0x20732E8Cu, 0x9BEED43Eu,
    0xAA597C53u, 0x11C486E1u, 0xC9362C89u, 0x72ABD63Bu, 0x431C7E56u, 0xF88184E4u,
    0x0FE88D3Du, 0xB475778Fu, 0x85C2DFE2u, 0x3E5F2550u, 0xE6AD8F38u, 0x5D30758Au,
    0x6C87DDE7u, 0xD71A2755u, 0xC12AE72Au, 0x7AB71D98u, 0x4B00B5F5u, 0xF09D4F47u,
    0x286FE52Fu, 0x93F21F9Du, 0xA245B7F0u, 0x19D84D42u, 0xEEB1449Bu, 0x552CBE29u,
    0x649B1644u, 0xDF06ECF6u, 0x07F4469Eu, 0xBC69BC2Cu, 0x8DDE1441u, 0x3643EEF3u,
    0x9E1DA048u, 0x25805AFAu, 0x1437F297u, 0xAFAA0825u, 0x7758A24Du, 0xCCC558FFu,
    0xFD72F092u, 0x46EF0A20u, 0xB18603F9u, 0x0A1BF94Bu, 0x3BAC5126u, 0x8031AB94u,
    0x58C301FCu, 0xE35EFB4Eu, 0xD2E95323u, 0x6974A991u,
};
inline uint32_t crcSocketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSocketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ChannelDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ChannelDecoder {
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

// GlyphLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemGlyphLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveGlyphLayout(ItemGlyphLayout* items, size_t n, float avail, float gap = 0.0f) {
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

// InputLayoutLocal: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemInputLayoutLocal { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveInputLayoutLocal(ItemInputLayoutLocal* items, size_t n, float avail, float gap = 4.0f) {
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

// AnchorSinkSparse: ring of formatted log records; oldest overwritten when full.
class AnchorSinkSparse {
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

inline uint32_t hashCellMix(const void* data, size_t n, uint32_t seed = 0xBE93500Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA9556A85u; k = (k << 12) | (k >> 20); k *= 0x04D0278Du;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xE34EA834u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA9556A85u; t = (t << 12) | (t >> 20); t *= 0x04D0278Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CellLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemCellLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveCellLayout(ItemCellLayout* items, size_t n, float avail, float gap = 8.0f) {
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

} // namespace ath::ui
