// src/ui/text/region_arena_055d.cpp
// ath engine 41.30-beta -- ui/text
#include <vector>
#include <string>
#include <atomic>
#include <utility>
#include <thread>
#include <mutex>
#include <algorithm>
#include <cmath>
#include "ath/audio/channel_queue_04e2.h"

namespace ath::ui {

static constexpr const char* kBuild_055d = "41.30-beta";

// SocketTable: reflected CRC table for polynomial 0xFD517EF7.
static const uint32_t kSocketTable[256] = {
    0x00000000u, 0x630D77A3u, 0xC61AEF46u, 0xA51798E5u, 0x76972363u, 0x159A54C0u,
    0xB08DCC25u, 0xD380BB86u, 0xED2E46C6u, 0x8E233165u, 0x2B34A980u, 0x4839DE23u,
    0x9BB965A5u, 0xF8B41206u, 0x5DA38AE3u, 0x3EAEFD40u, 0x20FE7063u, 0x43F307C0u,
    0xE6E49F25u, 0x85E9E886u, 0x56695300u, 0x356424A3u, 0x9073BC46u, 0xF37ECBE5u,
    0xCDD036A5u, 0xAEDD4106u, 0x0BCAD9E3u, 0x68C7AE40u, 0xBB4715C6u, 0xD84A6265u,
    0x7D5DFA80u, 0x1E508D23u, 0x41FCE0C6u, 0x22F19765u, 0x87E60F80u, 0xE4EB7823u,
    0x376BC3A5u, 0x5466B406u, 0xF1712CE3u, 0x927C5B40u, 0xACD2A600u, 0xCFDFD1A3u,
    0x6AC84946u, 0x09C53EE5u, 0xDA458563u, 0xB948F2C0u, 0x1C5F6A25u, 0x7F521D86u,
    0x610290A5u, 0x020FE706u, 0xA7187FE3u, 0xC4150840u, 0x1795B3C6u, 0x7498C465u,
    0xD18F5C80u, 0xB2822B23u, 0x8C2CD663u, 0xEF21A1C0u, 0x4A363925u, 0x293B4E86u,
    0xFABBF500u, 0x99B682A3u, 0x3CA11A46u, 0x5FAC6DE5u, 0x83F9C18Cu, 0xE0F4B62Fu,
    0x45E32ECAu, 0x26EE5969u, 0xF56EE2EFu, 0x9663954Cu, 0x33740DA9u, 0x50797A0Au,
    0x6ED7874Au, 0x0DDAF0E9u, 0xA8CD680Cu, 0xCBC01FAFu, 0x1840A429u, 0x7B4DD38Au,
    0xDE5A4B6Fu, 0xBD573CCCu, 0xA307B1EFu, 0xC00AC64Cu, 0x651D5EA9u, 0x0610290Au,
    0xD590928Cu, 0xB69DE52Fu, 0x138A7DCAu, 0x70870A69u, 0x4E29F729u, 0x2D24808Au,
    0x8833186Fu, 0xEB3E6FCCu, 0x38BED44Au, 0x5BB3A3E9u, 0xFEA43B0Cu, 0x9DA94CAFu,
    0xC205214Au, 0xA10856E9u, 0x041FCE0Cu, 0x6712B9AFu, 0xB4920229u, 0xD79F758Au,
    0x7288ED6Fu, 0x11859ACCu, 0x2F2B678Cu, 0x4C26102Fu, 0xE93188CAu, 0x8A3CFF69u,
    0x59BC44EFu, 0x3AB1334Cu, 0x9FA6ABA9u, 0xFCABDC0Au, 0xE2FB5129u, 0x81F6268Au,
    0x24E1BE6Fu, 0x47ECC9CCu, 0x946C724Au, 0xF76105E9u, 0x52769D0Cu, 0x317BEAAFu,
    0x0FD517EFu, 0x6CD8604Cu, 0xC9CFF8A9u, 0xAAC28F0Au, 0x7942348Cu, 0x1A4F432Fu,
    0xBF58DBCAu, 0xDC55AC69u, 0xFD517EF7u, 0x9E5C0954u, 0x3B4B91B1u, 0x5846E612u,
    0x8BC65D94u, 0xE8CB2A37u, 0x4DDCB2D2u, 0x2ED1C571u, 0x107F3831u, 0x73724F92u,
    0xD665D777u, 0xB568A0D4u, 0x66E81B52u, 0x05E56CF1u, 0xA0F2F414u, 0xC3FF83B7u,
    0xDDAF0E94u, 0xBEA27937u, 0x1BB5E1D2u, 0x78B89671u, 0xAB382DF7u, 0xC8355A54u,
    0x6D22C2B1u, 0x0E2FB512u, 0x30814852u, 0x538C3FF1u, 0xF69BA714u, 0x9596D0B7u,
    0x46166B31u, 0x251B1C92u, 0x800C8477u, 0xE301F3D4u, 0xBCAD9E31u, 0xDFA0E992u,
    0x7AB77177u, 0x19BA06D4u, 0xCA3ABD52u, 0xA937CAF1u, 0x0C205214u, 0x6F2D25B7u,
    0x5183D8F7u, 0x328EAF54u, 0x979937B1u, 0xF4944012u, 0x2714FB94u, 0x44198C37u,
    0xE10E14D2u, 0x82036371u, 0x9C53EE52u, 0xFF5E99F1u, 0x5A490114u, 0x394476B7u,
    0xEAC4CD31u, 0x89C9BA92u, 0x2CDE2277u, 0x4FD355D4u, 0x717DA894u, 0x1270DF37u,
    0xB76747D2u, 0xD46A3071u, 0x07EA8BF7u, 0x64E7FC54u, 0xC1F064B1u, 0xA2FD1312u,
    0x7EA8BF7Bu, 0x1DA5C8D8u, 0xB8B2503Du, 0xDBBF279Eu, 0x083F9C18u, 0x6B32EBBBu,
    0xCE25735Eu, 0xAD2804FDu, 0x9386F9BDu, 0xF08B8E1Eu, 0x559C16FBu, 0x36916158u,
    0xE511DADEu, 0x861CAD7Du, 0x230B3598u, 0x4006423Bu, 0x5E56CF18u, 0x3D5BB8BBu,
    0x984C205Eu, 0xFB4157FDu, 0x28C1EC7Bu, 0x4BCC9BD8u, 0xEEDB033Du, 0x8DD6749Eu,
    0xB37889DEu, 0xD075FE7Du, 0x75626698u, 0x166F113Bu, 0xC5EFAABDu, 0xA6E2DD1Eu,
    0x03F545FBu, 0x60F83258u, 0x3F545FBDu, 0x5C59281Eu, 0xF94EB0FBu, 0x9A43C758u,
    0x49C37CDEu, 0x2ACE0B7Du, 0x8FD99398u, 0xECD4E43Bu, 0xD27A197Bu, 0xB1776ED8u,
    0x1460F63Du, 0x776D819Eu, 0xA4ED3A18u, 0xC7E04DBBu, 0x62F7D55Eu, 0x01FAA2FDu,
    0x1FAA2FDEu, 0x7CA7587Du, 0xD9B0C098u, 0xBABDB73Bu, 0x693D0CBDu, 0x0A307B1Eu,
    0xAF27E3FBu, 0xCC2A9458u, 0xF2846918u, 0x91891EBBu, 0x349E865Eu, 0x5793F1FDu,
    0x84134A7Bu, 0xE71E3DD8u, 0x4209A53Du, 0x2104D29Eu,
};
inline uint32_t crcSocketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSocketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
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

// BatchDecoderDense: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct BatchDecoderDense {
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

// EpochLayoutLinear: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemEpochLayoutLinear { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveEpochLayoutLinear(ItemEpochLayoutLinear* items, size_t n, float avail, float gap = 4.0f) {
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

inline uint32_t hashAnchorMix(const void* data, size_t n, uint32_t seed = 0xAD9BD6DFu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x52431351u; k = (k << 15) | (k >> 17); k *= 0xB5E94BE3u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x24C80E73u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x52431351u; t = (t << 15) | (t >> 17); t *= 0xB5E94BE3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SlotDecoderPacked: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct SlotDecoderPacked {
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

// BucketTableLinear: reflected CRC table for polynomial 0x51BC8ADD.
static const uint32_t kBucketTableLinear[256] = {
    0x00000000u, 0x6E65826Cu, 0x7FB21163u, 0x11D7930Fu, 0x5C1D377Du, 0x3278B511u,
    0x23AF261Eu, 0x4DCAA472u, 0x1B437B41u, 0x7526F92Du, 0x64F16A22u, 0x0A94E84Eu,
    0x475E4C3Cu, 0x293BCE50u, 0x38EC5D5Fu, 0x5689DF33u, 0x3686F682u, 0x58E374EEu,
    0x4934E7E1u, 0x2751658Du, 0x6A9BC1FFu, 0x04FE4393u, 0x1529D09Cu, 0x7B4C52F0u,
    0x2DC58DC3u, 0x43A00FAFu, 0x52779CA0u, 0x3C121ECCu, 0x71D8BABEu, 0x1FBD38D2u,
    0x0E6AABDDu, 0x600F29B1u, 0x6D0DED04u, 0x03686F68u, 0x12BFFC67u, 0x7CDA7E0Bu,
    0x3110DA79u, 0x5F755815u, 0x4EA2CB1Au, 0x20C74976u, 0x764E9645u, 0x182B1429u,
    0x09FC8726u, 0x6799054Au, 0x2A53A138u, 0x44362354u, 0x55E1B05Bu, 0x3B843237u,
    0x5B8B1B86u, 0x35EE99EAu, 0x24390AE5u, 0x4A5C8889u, 0x07962CFBu, 0x69F3AE97u,
    0x78243D98u, 0x1641BFF4u, 0x40C860C7u, 0x2EADE2ABu, 0x3F7A71A4u, 0x511FF3C8u,
    0x1CD557BAu, 0x72B0D5D6u, 0x636746D9u, 0x0D02C4B5u, 0x7962CFB3u, 0x17074DDFu,
    0x06D0DED0u, 0x68B55CBCu, 0x257FF8CEu, 0x4B1A7AA2u, 0x5ACDE9ADu, 0x34A86BC1u,
    0x6221B4F2u, 0x0C44369Eu, 0x1D93A591u, 0x73F627FDu, 0x3E3C838Fu, 0x505901E3u,
    0x418E92ECu, 0x2FEB1080u, 0x4FE43931u, 0x2181BB5Du, 0x30562852u, 0x5E33AA3Eu,
    0x13F90E4Cu, 0x7D9C8C20u, 0x6C4B1F2Fu, 0x022E9D43u, 0x54A74270u, 0x3AC2C01Cu,
    0x2B155313u, 0x4570D17Fu, 0x08BA750Du, 0x66DFF761u, 0x7708646Eu, 0x196DE602u,
    0x146F22B7u, 0x7A0AA0DBu, 0x6BDD33D4u, 0x05B8B1B8u, 0x487215CAu, 0x261797A6u,
    0x37C004A9u, 0x59A586C5u, 0x0F2C59F6u, 0x6149DB9Au, 0x709E4895u, 0x1EFBCAF9u,
    0x53316E8Bu, 0x3D54ECE7u, 0x2C837FE8u, 0x42E6FD84u, 0x22E9D435u, 0x4C8C5659u,
    0x5D5BC556u, 0x333E473Au, 0x7EF4E348u, 0x10916124u, 0x0146F22Bu, 0x6F237047u,
    0x39AAAF74u, 0x57CF2D18u, 0x4618BE17u, 0x287D3C7Bu, 0x65B79809u, 0x0BD21A65u,
    0x1A05896Au, 0x74600B06u, 0x51BC8ADDu, 0x3FD908B1u, 0x2E0E9BBEu, 0x406B19D2u,
    0x0DA1BDA0u, 0x63C43FCCu, 0x7213ACC3u, 0x1C762EAFu, 0x4AFFF19Cu, 0x249A73F0u,
    0x354DE0FFu, 0x5B286293u, 0x16E2C6E1u, 0x7887448Du, 0x6950D782u, 0x073555EEu,
    0x673A7C5Fu, 0x095FFE33u, 0x18886D3Cu, 0x76EDEF50u, 0x3B274B22u, 0x5542C94Eu,
    0x44955A41u, 0x2AF0D82Du, 0x7C79071Eu, 0x121C8572u, 0x03CB167Du, 0x6DAE9411u,
    0x20643063u, 0x4E01B20Fu, 0x5FD62100u, 0x31B3A36Cu, 0x3CB167D9u, 0x52D4E5B5u,
    0x430376BAu, 0x2D66F4D6u, 0x60AC50A4u, 0x0EC9D2C8u, 0x1F1E41C7u, 0x717BC3ABu,
    0x27F21C98u, 0x49979EF4u, 0x58400DFBu, 0x36258F97u, 0x7BEF2BE5u, 0x158AA989u,
    0x045D3A86u, 0x6A38B8EAu, 0x0A37915Bu, 0x64521337u, 0x75858038u, 0x1BE00254u,
    0x562AA626u, 0x384F244Au, 0x2998B745u, 0x47FD3529u, 0x1174EA1Au, 0x7F116876u,
    0x6EC6FB79u, 0x00A37915u, 0x4D69DD67u, 0x230C5F0Bu, 0x32DBCC04u, 0x5CBE4E68u,
    0x28DE456Eu, 0x46BBC702u, 0x576C540Du, 0x3909D661u, 0x74C37213u, 0x1AA6F07Fu,
    0x0B716370u, 0x6514E11Cu, 0x339D3E2Fu, 0x5DF8BC43u, 0x4C2F2F4Cu, 0x224AAD20u,
    0x6F800952u, 0x01E58B3Eu, 0x10321831u, 0x7E579A5Du, 0x1E58B3ECu, 0x703D3180u,
    0x61EAA28Fu, 0x0F8F20E3u, 0x42458491u, 0x2C2006FDu, 0x3DF795F2u, 0x5392179Eu,
    0x051BC8ADu, 0x6B7E4AC1u, 0x7AA9D9CEu, 0x14CC5BA2u, 0x5906FFD0u, 0x37637DBCu,
    0x26B4EEB3u, 0x48D16CDFu, 0x45D3A86Au, 0x2BB62A06u, 0x3A61B909u, 0x54043B65u,
    0x19CE9F17u, 0x77AB1D7Bu, 0x667C8E74u, 0x08190C18u, 0x5E90D32Bu, 0x30F55147u,
    0x2122C248u, 0x4F474024u, 0x028DE456u, 0x6CE8663Au, 0x7D3FF535u, 0x135A7759u,
    0x73555EE8u, 0x1D30DC84u, 0x0CE74F8Bu, 0x6282CDE7u, 0x2F486995u, 0x412DEBF9u,
    0x50FA78F6u, 0x3E9FFA9Au, 0x681625A9u, 0x0673A7C5u, 0x17A434CAu, 0x79C1B6A6u,
    0x340B12D4u, 0x5A6E90B8u, 0x4BB903B7u, 0x25DC81DBu,
};
inline uint32_t crcBucketTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBucketTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashCellMixStable(const void* data, size_t n, uint32_t seed = 0x6733D40Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE4EBA3A9u; k = (k << 12) | (k >> 20); k *= 0xA9A7D30Bu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xF5069DE1u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE4EBA3A9u; t = (t << 12) | (t >> 20); t *= 0xA9A7D30Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FrameTable: reflected CRC table for polynomial 0x9854D6B3.
static const uint32_t kFrameTable[256] = {
    0x00000000u, 0x3FCB18E6u, 0x7F9631CCu, 0x405D292Au, 0xFF2C6398u, 0xC0E77B7Eu,
    0x80BA5254u, 0xBF714AB2u, 0xCEF16A57u, 0xF13A72B1u, 0xB1675B9Bu, 0x8EAC437Du,
    0x31DD09CFu, 0x0E161129u, 0x4E4B3803u, 0x718020E5u, 0xAD4B79C9u, 0x9280612Fu,
    0xD2DD4805u, 0xED1650E3u, 0x52671A51u, 0x6DAC02B7u, 0x2DF12B9Du, 0x123A337Bu,
    0x63BA139Eu, 0x5C710B78u, 0x1C2C2252u, 0x23E73AB4u, 0x9C967006u, 0xA35D68E0u,
    0xE30041CAu, 0xDCCB592Cu, 0x6A3F5EF5u, 0x55F44613u, 0x15A96F39u, 0x2A6277DFu,
    0x95133D6Du, 0xAAD8258Bu, 0xEA850CA1u, 0xD54E1447u, 0xA4CE34A2u, 0x9B052C44u,
    0xDB58056Eu, 0xE4931D88u, 0x5BE2573Au, 0x64294FDCu, 0x247466F6u, 0x1BBF7E10u,
    0xC774273Cu, 0xF8BF3FDAu, 0xB8E216F0u, 0x87290E16u, 0x385844A4u, 0x07935C42u,
    0x47CE7568u, 0x78056D8Eu, 0x09854D6Bu, 0x364E558Du, 0x76137CA7u, 0x49D86441u,
    0xF6A92EF3u, 0xC9623615u, 0x893F1F3Fu, 0xB6F407D9u, 0xD47EBDEAu, 0xEBB5A50Cu,
    0xABE88C26u, 0x942394C0u, 0x2B52DE72u, 0x1499C694u, 0x54C4EFBEu, 0x6B0FF758u,
    0x1A8FD7BDu, 0x2544CF5Bu, 0x6519E671u, 0x5AD2FE97u, 0xE5A3B425u, 0xDA68ACC3u,
    0x9A3585E9u, 0xA5FE9D0Fu, 0x7935C423u, 0x46FEDCC5u, 0x06A3F5EFu, 0x3968ED09u,
    0x8619A7BBu, 0xB9D2BF5Du, 0xF98F9677u, 0xC6448E91u, 0xB7C4AE74u, 0x880FB692u,
    0xC8529FB8u, 0xF799875Eu, 0x48E8CDECu, 0x7723D50Au, 0x377EFC20u, 0x08B5E4C6u,
    0xBE41E31Fu, 0x818AFBF9u, 0xC1D7D2D3u, 0xFE1CCA35u, 0x416D8087u, 0x7EA69861u,
    0x3EFBB14Bu, 0x0130A9ADu, 0x70B08948u, 0x4F7B91AEu, 0x0F26B884u, 0x30EDA062u,
    0x8F9CEAD0u, 0xB057F236u, 0xF00ADB1Cu, 0xCFC1C3FAu, 0x130A9AD6u, 0x2CC18230u,
    0x6C9CAB1Au, 0x5357B3FCu, 0xEC26F94Eu, 0xD3EDE1A8u, 0x93B0C882u, 0xAC7BD064u,
    0xDDFBF081u, 0xE230E867u, 0xA26DC14Du, 0x9DA6D9ABu, 0x22D79319u, 0x1D1C8BFFu,
    0x5D41A2D5u, 0x628ABA33u, 0x9854D6B3u, 0xA79FCE55u, 0xE7C2E77Fu, 0xD809FF99u,
    0x6778B52Bu, 0x58B3ADCDu, 0x18EE84E7u, 0x27259C01u, 0x56A5BCE4u, 0x696EA402u,
    0x29338D28u, 0x16F895CEu, 0xA989DF7Cu, 0x9642C79Au, 0xD61FEEB0u, 0xE9D4F656u,
    0x351FAF7Au, 0x0AD4B79Cu, 0x4A899EB6u, 0x75428650u, 0xCA33CCE2u, 0xF5F8D404u,
    0xB5A5FD2Eu, 0x8A6EE5C8u, 0xFBEEC52Du, 0xC425DDCBu, 0x8478F4E1u, 0xBBB3EC07u,
    0x04C2A6B5u, 0x3B09BE53u, 0x7B549779u, 0x449F8F9Fu, 0xF26B8846u, 0xCDA090A0u,
    0x8DFDB98Au, 0xB236A16Cu, 0x0D47EBDEu, 0x328CF338u, 0x72D1DA12u, 0x4D1AC2F4u,
    0x3C9AE211u, 0x0351FAF7u, 0x430CD3DDu, 0x7CC7CB3Bu, 0xC3B68189u, 0xFC7D996Fu,
    0xBC20B045u, 0x83EBA8A3u, 0x5F20F18Fu, 0x60EBE969u, 0x20B6C043u, 0x1F7DD8A5u,
    0xA00C9217u, 0x9FC78AF1u, 0xDF9AA3DBu, 0xE051BB3Du, 0x91D19BD8u, 0xAE1A833Eu,
    0xEE47AA14u, 0xD18CB2F2u, 0x6EFDF840u, 0x5136E0A6u, 0x116BC98Cu, 0x2EA0D16Au,
    0x4C2A6B59u, 0x73E173BFu, 0x33BC5A95u, 0x0C774273u, 0xB30608C1u, 0x8CCD1027u,
    0xCC90390Du, 0xF35B21EBu, 0x82DB010Eu, 0xBD1019E8u, 0xFD4D30C2u, 0xC2862824u,
    0x7DF76296u, 0x423C7A70u, 0x0261535Au, 0x3DAA4BBCu, 0xE1611290u, 0xDEAA0A76u,
    0x9EF7235Cu, 0xA13C3BBAu, 0x1E4D7108u, 0x218669EEu, 0x61DB40C4u, 0x5E105822u,
    0x2F9078C7u, 0x105B6021u, 0x5006490Bu, 0x6FCD51EDu, 0xD0BC1B5Fu, 0xEF7703B9u,
    0xAF2A2A93u, 0x90E13275u, 0x261535ACu, 0x19DE2D4Au, 0x59830460u, 0x66481C86u,
    0xD9395634u, 0xE6F24ED2u, 0xA6AF67F8u, 0x99647F1Eu, 0xE8E45FFBu, 0xD72F471Du,
    0x97726E37u, 0xA8B976D1u, 0x17C83C63u, 0x28032485u, 0x685E0DAFu, 0x57951549u,
    0x8B5E4C65u, 0xB4955483u, 0xF4C87DA9u, 0xCB03654Fu, 0x74722FFDu, 0x4BB9371Bu,
    0x0BE41E31u, 0x342F06D7u, 0x45AF2632u, 0x7A643ED4u, 0x3A3917FEu, 0x05F20F18u,
    0xBA8345AAu, 0x85485D4Cu, 0xC5157466u, 0xFADE6C80u,
};
inline uint32_t crcFrameTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFrameTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::ui
