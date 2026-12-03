// include/ath/ui/entry_grid_0606.h
// ath engine 41.30-beta -- ui/ui
#pragma once
#include <new>
#include <thread>
#include <condition_variable>
#include <algorithm>
#include <functional>
#include <utility>
#include <vector>
#include "ath/core/node_filter_027d.h"
#include "ath/audio/cursor_tracker_04a5.h"

namespace ath::ui {

static constexpr const char* kBuild_0606 = "41.30-beta";

// PixelLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemPixelLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solvePixelLayout(ItemPixelLayout* items, size_t n, float avail, float gap = 4.0f) {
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

// ChunkDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ChunkDecoder {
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

// TokenTable: reflected CRC table for polynomial 0x4B0DC55F.
static const uint32_t kTokenTable[256] = {
    0x00000000u, 0x243CCE30u, 0x48799C60u, 0x6C455250u, 0x06E8B27Fu, 0x22D47C4Fu,
    0x4E912E1Fu, 0x6AADE02Fu, 0x0DD164FEu, 0x29EDAACEu, 0x45A8F89Eu, 0x619436AEu,
    0x0B39D681u, 0x2F0518B1u, 0x43404AE1u, 0x677C84D1u, 0x1BA2C9FCu, 0x3F9E07CCu,
    0x53DB559Cu, 0x77E79BACu, 0x1D4A7B83u, 0x3976B5B3u, 0x5533E7E3u, 0x710F29D3u,
    0x1673AD02u, 0x324F6332u, 0x5E0A3162u, 0x7A36FF52u, 0x109B1F7Du, 0x34A7D14Du,
    0x58E2831Du, 0x7CDE4D2Du, 0x374593F8u, 0x13795DC8u, 0x7F3C0F98u, 0x5B00C1A8u,
    0x31AD2187u, 0x1591EFB7u, 0x79D4BDE7u, 0x5DE873D7u, 0x3A94F706u, 0x1EA83936u,
    0x72ED6B66u, 0x56D1A556u, 0x3C7C4579u, 0x18408B49u, 0x7405D919u, 0x50391729u,
    0x2CE75A04u, 0x08DB9434u, 0x649EC664u, 0x40A20854u, 0x2A0FE87Bu, 0x0E33264Bu,
    0x6276741Bu, 0x464ABA2Bu, 0x21363EFAu, 0x050AF0CAu, 0x694FA29Au, 0x4D736CAAu,
    0x27DE8C85u, 0x03E242B5u, 0x6FA710E5u, 0x4B9BDED5u, 0x6E8B27F0u, 0x4AB7E9C0u,
    0x26F2BB90u, 0x02CE75A0u, 0x6863958Fu, 0x4C5F5BBFu, 0x201A09EFu, 0x0426C7DFu,
    0x635A430Eu, 0x47668D3Eu, 0x2B23DF6Eu, 0x0F1F115Eu, 0x65B2F171u, 0x418E3F41u,
    0x2DCB6D11u, 0x09F7A321u, 0x7529EE0Cu, 0x5115203Cu, 0x3D50726Cu, 0x196CBC5Cu,
    0x73C15C73u, 0x57FD9243u, 0x3BB8C013u, 0x1F840E23u, 0x78F88AF2u, 0x5CC444C2u,
    0x30811692u, 0x14BDD8A2u, 0x7E10388Du, 0x5A2CF6BDu, 0x3669A4EDu, 0x12556ADDu,
    0x59CEB408u, 0x7DF27A38u, 0x11B72868u, 0x358BE658u, 0x5F260677u, 0x7B1AC847u,
    0x175F9A17u, 0x33635427u, 0x541FD0F6u, 0x70231EC6u, 0x1C664C96u, 0x385A82A6u,
    0x52F76289u, 0x76CBACB9u, 0x1A8EFEE9u, 0x3EB230D9u, 0x426C7DF4u, 0x6650B3C4u,
    0x0A15E194u, 0x2E292FA4u, 0x4484CF8Bu, 0x60B801BBu, 0x0CFD53EBu, 0x28C19DDBu,
    0x4FBD190Au, 0x6B81D73Au, 0x07C4856Au, 0x23F84B5Au, 0x4955AB75u, 0x6D696545u,
    0x012C3715u, 0x2510F925u, 0x4B0DC55Fu, 0x6F310B6Fu, 0x0374593Fu, 0x2748970Fu,
    0x4DE57720u, 0x69D9B910u, 0x059CEB40u, 0x21A02570u, 0x46DCA1A1u, 0x62E06F91u,
    0x0EA53DC1u, 0x2A99F3F1u, 0x403413DEu, 0x6408DDEEu, 0x084D8FBEu, 0x2C71418Eu,
    0x50AF0CA3u, 0x7493C293u, 0x18D690C3u, 0x3CEA5EF3u, 0x5647BEDCu, 0x727B70ECu,
    0x1E3E22BCu, 0x3A02EC8Cu, 0x5D7E685Du, 0x7942A66Du, 0x1507F43Du, 0x313B3A0Du,
    0x5B96DA22u, 0x7FAA1412u, 0x13EF4642u, 0x37D38872u, 0x7C4856A7u, 0x58749897u,
    0x3431CAC7u, 0x100D04F7u, 0x7AA0E4D8u, 0x5E9C2AE8u, 0x32D978B8u, 0x16E5B688u,
    0x71993259u, 0x55A5FC69u, 0x39E0AE39u, 0x1DDC6009u, 0x77718026u, 0x534D4E16u,
    0x3F081C46u, 0x1B34D276u, 0x67EA9F5Bu, 0x43D6516Bu, 0x2F93033Bu, 0x0BAFCD0Bu,
    0x61022D24u, 0x453EE314u, 0x297BB144u, 0x0D477F74u, 0x6A3BFBA5u, 0x4E073595u,
    0x224267C5u, 0x067EA9F5u, 0x6CD349DAu, 0x48EF87EAu, 0x24AAD5BAu, 0x00961B8Au,
    0x2586E2AFu, 0x01BA2C9Fu, 0x6DFF7ECFu, 0x49C3B0FFu, 0x236E50D0u, 0x07529EE0u,
    0x6B17CCB0u, 0x4F2B0280u, 0x28578651u, 0x0C6B4861u, 0x602E1A31u, 0x4412D401u,
    0x2EBF342Eu, 0x0A83FA1Eu, 0x66C6A84Eu, 0x42FA667Eu, 0x3E242B53u, 0x1A18E563u,
    0x765DB733u, 0x52617903u, 0x38CC992Cu, 0x1CF0571Cu, 0x70B5054Cu, 0x5489CB7Cu,
    0x33F54FADu, 0x17C9819Du, 0x7B8CD3CDu, 0x5FB01DFDu, 0x351DFDD2u, 0x112133E2u,
    0x7D6461B2u, 0x5958AF82u, 0x12C37157u, 0x36FFBF67u, 0x5ABAED37u, 0x7E862307u,
    0x142BC328u, 0x30170D18u, 0x5C525F48u, 0x786E9178u, 0x1F1215A9u, 0x3B2EDB99u,
    0x576B89C9u, 0x735747F9u, 0x19FAA7D6u, 0x3DC669E6u, 0x51833BB6u, 0x75BFF586u,
    0x0961B8ABu, 0x2D5D769Bu, 0x411824CBu, 0x6524EAFBu, 0x0F890AD4u, 0x2BB5C4E4u,
    0x47F096B4u, 0x63CC5884u, 0x04B0DC55u, 0x208C1265u, 0x4CC94035u, 0x68F58E05u,
    0x02586E2Au, 0x2664A01Au, 0x4A21F24Au, 0x6E1D3C7Au,
};
inline uint32_t crcTokenTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTokenTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TicketLayoutFast: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemTicketLayoutFast { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveTicketLayoutFast(ItemTicketLayoutFast* items, size_t n, float avail, float gap = 8.0f) {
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
