// src/ui/layout/token_grid_0655.inl
// ath engine 41.30-beta -- ui/layout
#include <vector>
#include <algorithm>
#include <new>
#include <thread>
#include <memory>
#include <mutex>
#include <cstddef>
#include <utility>

namespace ath::ui {

static constexpr const char* kBuild_0655 = "41.30-beta";

inline uint32_t hashSocketMix(const void* data, size_t n, uint32_t seed = 0xE611A788u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x5ECBFF33u; k = (k << 14) | (k >> 18); k *= 0x119F59B9u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x4A6BE60Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x5ECBFF33u; t = (t << 14) | (t >> 18); t *= 0x119F59B9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ProbeLayoutDense: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemProbeLayoutDense { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveProbeLayoutDense(ItemProbeLayoutDense* items, size_t n, float avail, float gap = 0.0f) {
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

// HandleDecoderLite: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct HandleDecoderLite {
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

// ContactDecoderMt: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ContactDecoderMt {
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

// TileLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemTileLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveTileLayout(ItemTileLayout* items, size_t n, float avail, float gap = 0.0f) {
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

// SpanTable: reflected CRC table for polynomial 0x214526BF.
static const uint32_t kSpanTable[256] = {
    0x00000000u, 0x2182B868u, 0x018F3DAFu, 0x200D85C7u, 0x031E7B5Eu, 0x229CC336u,
    0x029146F1u, 0x2313FE99u, 0x063CF6BCu, 0x27BE4ED4u, 0x07B3CB13u, 0x2631737Bu,
    0x05228DE2u, 0x24A0358Au, 0x04ADB04Du, 0x252F0825u, 0x0C79ED78u, 0x2DFB5510u,
    0x0DF6D0D7u, 0x2C7468BFu, 0x0F679626u, 0x2EE52E4Eu, 0x0EE8AB89u, 0x2F6A13E1u,
    0x0A451BC4u, 0x2BC7A3ACu, 0x0BCA266Bu, 0x2A489E03u, 0x095B609Au, 0x28D9D8F2u,
    0x08D45D35u, 0x2956E55Du, 0x18F3DAF0u, 0x39716298u, 0x197CE75Fu, 0x38FE5F37u,
    0x1BEDA1AEu, 0x3A6F19C6u, 0x1A629C01u, 0x3BE02469u, 0x1ECF2C4Cu, 0x3F4D9424u,
    0x1F4011E3u, 0x3EC2A98Bu, 0x1DD15712u, 0x3C53EF7Au, 0x1C5E6ABDu, 0x3DDCD2D5u,
    0x148A3788u, 0x35088FE0u, 0x15050A27u, 0x3487B24Fu, 0x17944CD6u, 0x3616F4BEu,
    0x161B7179u, 0x3799C911u, 0x12B6C134u, 0x3334795Cu, 0x1339FC9Bu, 0x32BB44F3u,
    0x11A8BA6Au, 0x302A0202u, 0x102787C5u, 0x31A53FADu, 0x31E7B5E0u, 0x10650D88u,
    0x3068884Fu, 0x11EA3027u, 0x32F9CEBEu, 0x137B76D6u, 0x3376F311u, 0x12F44B79u,
    0x37DB435Cu, 0x1659FB34u, 0x36547EF3u, 0x17D6C69Bu, 0x34C53802u, 0x1547806Au,
    0x354A05ADu, 0x14C8BDC5u, 0x3D9E5898u, 0x1C1CE0F0u, 0x3C116537u, 0x1D93DD5Fu,
    0x3E8023C6u, 0x1F029BAEu, 0x3F0F1E69u, 0x1E8DA601u, 0x3BA2AE24u, 0x1A20164Cu,
    0x3A2D938Bu, 0x1BAF2BE3u, 0x38BCD57Au, 0x193E6D12u, 0x3933E8D5u, 0x18B150BDu,
    0x29146F10u, 0x0896D778u, 0x289B52BFu, 0x0919EAD7u, 0x2A0A144Eu, 0x0B88AC26u,
    0x2B8529E1u, 0x0A079189u, 0x2F2899ACu, 0x0EAA21C4u, 0x2EA7A403u, 0x0F251C6Bu,
    0x2C36E2F2u, 0x0DB45A9Au, 0x2DB9DF5Du, 0x0C3B6735u, 0x256D8268u, 0x04EF3A00u,
    0x24E2BFC7u, 0x056007AFu, 0x2673F936u, 0x07F1415Eu, 0x27FCC499u, 0x067E7CF1u,
    0x235174D4u, 0x02D3CCBCu, 0x22DE497Bu, 0x035CF113u, 0x204F0F8Au, 0x01CDB7E2u,
    0x21C03225u, 0x00428A4Du, 0x214526BFu, 0x00C79ED7u, 0x20CA1B10u, 0x0148A378u,
    0x225B5DE1u, 0x03D9E589u, 0x23D4604Eu, 0x0256D826u, 0x2779D003u, 0x06FB686Bu,
    0x26F6EDACu, 0x077455C4u, 0x2467AB5Du, 0x05E51335u, 0x25E896F2u, 0x046A2E9Au,
    0x2D3CCBC7u, 0x0CBE73AFu, 0x2CB3F668u, 0x0D314E00u, 0x2E22B099u, 0x0FA008F1u,
    0x2FAD8D36u, 0x0E2F355Eu, 0x2B003D7Bu, 0x0A828513u, 0x2A8F00D4u, 0x0B0DB8BCu,
    0x281E4625u, 0x099CFE4Du, 0x29917B8Au, 0x0813C3E2u, 0x39B6FC4Fu, 0x18344427u,
    0x3839C1E0u, 0x19BB7988u, 0x3AA88711u, 0x1B2A3F79u, 0x3B27BABEu, 0x1AA502D6u,
    0x3F8A0AF3u, 0x1E08B29Bu, 0x3E05375Cu, 0x1F878F34u, 0x3C9471ADu, 0x1D16C9C5u,
    0x3D1B4C02u, 0x1C99F46Au, 0x35CF1137u, 0x144DA95Fu, 0x34402C98u, 0x15C294F0u,
    0x36D16A69u, 0x1753D201u, 0x375E57C6u, 0x16DCEFAEu, 0x33F3E78Bu, 0x12715FE3u,
    0x327CDA24u, 0x13FE624Cu, 0x30ED9CD5u, 0x116F24BDu, 0x3162A17Au, 0x10E01912u,
    0x10A2935Fu, 0x31202B37u, 0x112DAEF0u, 0x30AF1698u, 0x13BCE801u, 0x323E5069u,
    0x1233D5AEu, 0x33B16DC6u, 0x169E65E3u, 0x371CDD8Bu, 0x1711584Cu, 0x3693E024u,
    0x15801EBDu, 0x3402A6D5u, 0x140F2312u, 0x358D9B7Au, 0x1CDB7E27u, 0x3D59C64Fu,
    0x1D544388u, 0x3CD6FBE0u, 0x1FC50579u, 0x3E47BD11u, 0x1E4A38D6u, 0x3FC880BEu,
    0x1AE7889Bu, 0x3B6530F3u, 0x1B68B534u, 0x3AEA0D5Cu, 0x19F9F3C5u, 0x387B4BADu,
    0x1876CE6Au, 0x39F47602u, 0x085149AFu, 0x29D3F1C7u, 0x09DE7400u, 0x285CCC68u,
    0x0B4F32F1u, 0x2ACD8A99u, 0x0AC00F5Eu, 0x2B42B736u, 0x0E6DBF13u, 0x2FEF077Bu,
    0x0FE282BCu, 0x2E603AD4u, 0x0D73C44Du, 0x2CF17C25u, 0x0CFCF9E2u, 0x2D7E418Au,
    0x0428A4D7u, 0x25AA1CBFu, 0x05A79978u, 0x24252110u, 0x0736DF89u, 0x26B467E1u,
    0x06B9E226u, 0x273B5A4Eu, 0x0214526Bu, 0x2396EA03u, 0x039B6FC4u, 0x2219D7ACu,
    0x010A2935u, 0x2088915Du, 0x0085149Au, 0x2107ACF2u,
};
inline uint32_t crcSpanTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::ui
