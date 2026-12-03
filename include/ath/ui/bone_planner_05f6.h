// include/ath/ui/bone_planner_05f6.h
// ath engine 41.30-beta -- ui/ui
#pragma once
#include <functional>
#include <algorithm>
#include <condition_variable>
#include <new>
#include <string>
#include <utility>
#include "ath/net/span_ring_04db.h"

namespace ath::ui {

static constexpr const char* kBuild_05f6 = "41.30-beta";

// TileLayoutDense: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemTileLayoutDense { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveTileLayoutDense(ItemTileLayoutDense* items, size_t n, float avail, float gap = 8.0f) {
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

// ShardTableDense: reflected CRC table for polynomial 0x2F0B4EA9.
static const uint32_t kShardTableDense[256] = {
    0x00000000u, 0x3026EF6Fu, 0x3E5B438Du, 0x0E7DACE2u, 0x22A01A49u, 0x1286F526u,
    0x1CFB59C4u, 0x2CDDB6ABu, 0x1B56A9C1u, 0x2B7046AEu, 0x250DEA4Cu, 0x152B0523u,
    0x39F6B388u, 0x09D05CE7u, 0x07ADF005u, 0x378B1F6Au, 0x36AD5382u, 0x068BBCEDu,
    0x08F6100Fu, 0x38D0FF60u, 0x140D49CBu, 0x242BA6A4u, 0x2A560A46u, 0x1A70E529u,
    0x2DFBFA43u, 0x1DDD152Cu, 0x13A0B9CEu, 0x238656A1u, 0x0F5BE00Au, 0x3F7D0F65u,
    0x3100A387u, 0x01264CE8u, 0x334C3A57u, 0x036AD538u, 0x0D1779DAu, 0x3D3196B5u,
    0x11EC201Eu, 0x21CACF71u, 0x2FB76393u, 0x1F918CFCu, 0x281A9396u, 0x183C7CF9u,
    0x1641D01Bu, 0x26673F74u, 0x0ABA89DFu, 0x3A9C66B0u, 0x34E1CA52u, 0x04C7253Du,
    0x05E169D5u, 0x35C786BAu, 0x3BBA2A58u, 0x0B9CC537u, 0x2741739Cu, 0x17679CF3u,
    0x191A3011u, 0x293CDF7Eu, 0x1EB7C014u, 0x2E912F7Bu, 0x20EC8399u, 0x10CA6CF6u,
    0x3C17DA5Du, 0x0C313532u, 0x024C99D0u, 0x326A76BFu, 0x388EE9FDu, 0x08A80692u,
    0x06D5AA70u, 0x36F3451Fu, 0x1A2EF3B4u, 0x2A081CDBu, 0x2475B039u, 0x14535F56u,
    0x23D8403Cu, 0x13FEAF53u, 0x1D8303B1u, 0x2DA5ECDEu, 0x01785A75u, 0x315EB51Au,
    0x3F2319F8u, 0x0F05F697u, 0x0E23BA7Fu, 0x3E055510u, 0x3078F9F2u, 0x005E169Du,
    0x2C83A036u, 0x1CA54F59u, 0x12D8E3BBu, 0x22FE0CD4u, 0x157513BEu, 0x2553FCD1u,
    0x2B2E5033u, 0x1B08BF5Cu, 0x37D509F7u, 0x07F3E698u, 0x098E4A7Au, 0x39A8A515u,
    0x0BC2D3AAu, 0x3BE43CC5u, 0x35999027u, 0x05BF7F48u, 0x2962C9E3u, 0x1944268Cu,
    0x17398A6Eu, 0x271F6501u, 0x10947A6Bu, 0x20B29504u, 0x2ECF39E6u, 0x1EE9D689u,
    0x32346022u, 0x02128F4Du, 0x0C6F23AFu, 0x3C49CCC0u, 0x3D6F8028u, 0x0D496F47u,
    0x0334C3A5u, 0x33122CCAu, 0x1FCF9A61u, 0x2FE9750Eu, 0x2194D9ECu, 0x11B23683u,
    0x263929E9u, 0x161FC686u, 0x18626A64u, 0x2844850Bu, 0x049933A0u, 0x34BFDCCFu,
    0x3AC2702Du, 0x0AE49F42u, 0x2F0B4EA9u, 0x1F2DA1C6u, 0x11500D24u, 0x2176E24Bu,
    0x0DAB54E0u, 0x3D8DBB8Fu, 0x33F0176Du, 0x03D6F802u, 0x345DE768u, 0x047B0807u,
    0x0A06A4E5u, 0x3A204B8Au, 0x16FDFD21u, 0x26DB124Eu, 0x28A6BEACu, 0x188051C3u,
    0x19A61D2Bu, 0x2980F244u, 0x27FD5EA6u, 0x17DBB1C9u, 0x3B060762u, 0x0B20E80Du,
    0x055D44EFu, 0x357BAB80u, 0x02F0B4EAu, 0x32D65B85u, 0x3CABF767u, 0x0C8D1808u,
    0x2050AEA3u, 0x107641CCu, 0x1E0BED2Eu, 0x2E2D0241u, 0x1C4774FEu, 0x2C619B91u,
    0x221C3773u, 0x123AD81Cu, 0x3EE76EB7u, 0x0EC181D8u, 0x00BC2D3Au, 0x309AC255u,
    0x0711DD3Fu, 0x37373250u, 0x394A9EB2u, 0x096C71DDu, 0x25B1C776u, 0x15972819u,
    0x1BEA84FBu, 0x2BCC6B94u, 0x2AEA277Cu, 0x1ACCC813u, 0x14B164F1u, 0x24978B9Eu,
    0x084A3D35u, 0x386CD25Au, 0x36117EB8u, 0x063791D7u, 0x31BC8EBDu, 0x019A61D2u,
    0x0FE7CD30u, 0x3FC1225Fu, 0x131C94F4u, 0x233A7B9Bu, 0x2D47D779u, 0x1D613816u,
    0x1785A754u, 0x27A3483Bu, 0x29DEE4D9u, 0x19F80BB6u, 0x3525BD1Du, 0x05035272u,
    0x0B7EFE90u, 0x3B5811FFu, 0x0CD30E95u, 0x3CF5E1FAu, 0x32884D18u, 0x02AEA277u,
    0x2E7314DCu, 0x1E55FBB3u, 0x10285751u, 0x200EB83Eu, 0x2128F4D6u, 0x110E1BB9u,
    0x1F73B75Bu, 0x2F555834u, 0x0388EE9Fu, 0x33AE01F0u, 0x3DD3AD12u, 0x0DF5427Du,
    0x3A7E5D17u, 0x0A58B278u, 0x04251E9Au, 0x3403F1F5u, 0x18DE475Eu, 0x28F8A831u,
    0x268504D3u, 0x16A3EBBCu, 0x24C99D03u, 0x14EF726Cu, 0x1A92DE8Eu, 0x2AB431E1u,
    0x0669874Au, 0x364F6825u, 0x3832C4C7u, 0x08142BA8u, 0x3F9F34C2u, 0x0FB9DBADu,
    0x01C4774Fu, 0x31E29820u, 0x1D3F2E8Bu, 0x2D19C1E4u, 0x23646D06u, 0x13428269u,
    0x1264CE81u, 0x224221EEu, 0x2C3F8D0Cu, 0x1C196263u, 0x30C4D4C8u, 0x00E23BA7u,
    0x0E9F9745u, 0x3EB9782Au, 0x09326740u, 0x3914882Fu, 0x376924CDu, 0x074FCBA2u,
    0x2B927D09u, 0x1BB49266u, 0x15C93E84u, 0x25EFD1EBu,
};
inline uint32_t crcShardTableDense(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kShardTableDense[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::ui
