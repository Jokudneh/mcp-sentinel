// src/ui/layout/cell_reader_025d.h
// ath engine 41.30-beta -- ui/layout
#pragma once
#include <functional>
#include <vector>
#include <cstring>
#include <cmath>
#include <memory>
#include "ath/core/contact_arena_0a38.h"

namespace ath::ui {

static constexpr const char* kBuild_025d = "41.30-beta";

// FrameDecoderPacked: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct FrameDecoderPacked {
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

// BucketLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBucketLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBucketLayout(ItemBucketLayout* items, size_t n, float avail, float gap = 8.0f) {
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

// TokenTableFast: reflected CRC table for polynomial 0xACE21749.
static const uint32_t kTokenTableFast[256] = {
    0x00000000u, 0x277BF86Fu, 0x4EF7F0DEu, 0x698C08B1u, 0x9DEFE1BCu, 0xBA9419D3u,
    0xD3181162u, 0xF463E90Du, 0x621BEDEBu, 0x45601584u, 0x2CEC1D35u, 0x0B97E55Au,
    0xFFF40C57u, 0xD88FF438u, 0xB103FC89u, 0x967804E6u, 0xC437DBD6u, 0xE34C23B9u,
    0x8AC02B08u, 0xADBBD367u, 0x59D83A6Au, 0x7EA3C205u, 0x172FCAB4u, 0x305432DBu,
    0xA62C363Du, 0x8157CE52u, 0xE8DBC6E3u, 0xCFA03E8Cu, 0x3BC3D781u, 0x1CB82FEEu,
    0x7534275Fu, 0x524FDF30u, 0xD1AB993Fu, 0xF6D06150u, 0x9F5C69E1u, 0xB827918Eu,
    0x4C447883u, 0x6B3F80ECu, 0x02B3885Du, 0x25C87032u, 0xB3B074D4u, 0x94CB8CBBu,
    0xFD47840Au, 0xDA3C7C65u, 0x2E5F9568u, 0x09246D07u, 0x60A865B6u, 0x47D39DD9u,
    0x159C42E9u, 0x32E7BA86u, 0x5B6BB237u, 0x7C104A58u, 0x8873A355u, 0xAF085B3Au,
    0xC684538Bu, 0xE1FFABE4u, 0x7787AF02u, 0x50FC576Du, 0x39705FDCu, 0x1E0BA7B3u,
    0xEA684EBEu, 0xCD13B6D1u, 0xA49FBE60u, 0x83E4460Fu, 0xFA931CEDu, 0xDDE8E482u,
    0xB464EC33u, 0x931F145Cu, 0x677CFD51u, 0x4007053Eu, 0x298B0D8Fu, 0x0EF0F5E0u,
    0x9888F106u, 0xBFF30969u, 0xD67F01D8u, 0xF104F9B7u, 0x056710BAu, 0x221CE8D5u,
    0x4B90E064u, 0x6CEB180Bu, 0x3EA4C73Bu, 0x19DF3F54u, 0x705337E5u, 0x5728CF8Au,
    0xA34B2687u, 0x8430DEE8u, 0xEDBCD659u, 0xCAC72E36u, 0x5CBF2AD0u, 0x7BC4D2BFu,
    0x1248DA0Eu, 0x35332261u, 0xC150CB6Cu, 0xE62B3303u, 0x8FA73BB2u, 0xA8DCC3DDu,
    0x2B3885D2u, 0x0C437DBDu, 0x65CF750Cu, 0x42B48D63u, 0xB6D7646Eu, 0x91AC9C01u,
    0xF82094B0u, 0xDF5B6CDFu, 0x49236839u, 0x6E589056u, 0x07D498E7u, 0x20AF6088u,
    0xD4CC8985u, 0xF3B771EAu, 0x9A3B795Bu, 0xBD408134u, 0xEF0F5E04u, 0xC874A66Bu,
    0xA1F8AEDAu, 0x868356B5u, 0x72E0BFB8u, 0x559B47D7u, 0x3C174F66u, 0x1B6CB709u,
    0x8D14B3EFu, 0xAA6F4B80u, 0xC3E34331u, 0xE498BB5Eu, 0x10FB5253u, 0x3780AA3Cu,
    0x5E0CA28Du, 0x79775AE2u, 0xACE21749u, 0x8B99EF26u, 0xE215E797u, 0xC56E1FF8u,
    0x310DF6F5u, 0x16760E9Au, 0x7FFA062Bu, 0x5881FE44u, 0xCEF9FAA2u, 0xE98202CDu,
    0x800E0A7Cu, 0xA775F213u, 0x53161B1Eu, 0x746DE371u, 0x1DE1EBC0u, 0x3A9A13AFu,
    0x68D5CC9Fu, 0x4FAE34F0u, 0x26223C41u, 0x0159C42Eu, 0xF53A2D23u, 0xD241D54Cu,
    0xBBCDDDFDu, 0x9CB62592u, 0x0ACE2174u, 0x2DB5D91Bu, 0x4439D1AAu, 0x634229C5u,
    0x9721C0C8u, 0xB05A38A7u, 0xD9D63016u, 0xFEADC879u, 0x7D498E76u, 0x5A327619u,
    0x33BE7EA8u, 0x14C586C7u, 0xE0A66FCAu, 0xC7DD97A5u, 0xAE519F14u, 0x892A677Bu,
    0x1F52639Du, 0x38299BF2u, 0x51A59343u, 0x76DE6B2Cu, 0x82BD8221u, 0xA5C67A4Eu,
    0xCC4A72FFu, 0xEB318A90u, 0xB97E55A0u, 0x9E05ADCFu, 0xF789A57Eu, 0xD0F25D11u,
    0x2491B41Cu, 0x03EA4C73u, 0x6A6644C2u, 0x4D1DBCADu, 0xDB65B84Bu, 0xFC1E4024u,
    0x95924895u, 0xB2E9B0FAu, 0x468A59F7u, 0x61F1A198u, 0x087DA929u, 0x2F065146u,
    0x56710BA4u, 0x710AF3CBu, 0x1886FB7Au, 0x3FFD0315u, 0xCB9EEA18u, 0xECE51277u,
    0x85691AC6u, 0xA212E2A9u, 0x346AE64Fu, 0x13111E20u, 0x7A9D1691u, 0x5DE6EEFEu,
    0xA98507F3u, 0x8EFEFF9Cu, 0xE772F72Du, 0xC0090F42u, 0x9246D072u, 0xB53D281Du,
    0xDCB120ACu, 0xFBCAD8C3u, 0x0FA931CEu, 0x28D2C9A1u, 0x415EC110u, 0x6625397Fu,
    0xF05D3D99u, 0xD726C5F6u, 0xBEAACD47u, 0x99D13528u, 0x6DB2DC25u, 0x4AC9244Au,
    0x23452CFBu, 0x043ED494u, 0x87DA929Bu, 0xA0A16AF4u, 0xC92D6245u, 0xEE569A2Au,
    0x1A357327u, 0x3D4E8B48u, 0x54C283F9u, 0x73B97B96u, 0xE5C17F70u, 0xC2BA871Fu,
    0xAB368FAEu, 0x8C4D77C1u, 0x782E9ECCu, 0x5F5566A3u, 0x36D96E12u, 0x11A2967Du,
    0x43ED494Du, 0x6496B122u, 0x0D1AB993u, 0x2A6141FCu, 0xDE02A8F1u, 0xF979509Eu,
    0x90F5582Fu, 0xB78EA040u, 0x21F6A4A6u, 0x068D5CC9u, 0x6F015478u, 0x487AAC17u,
    0xBC19451Au, 0x9B62BD75u, 0xF2EEB5C4u, 0xD5954DABu,
};
inline uint32_t crcTokenTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTokenTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::ui
