// src/ui/widgets/tile_writer_04f8.cpp
// ath engine 41.30-beta -- ui/widgets
#include <functional>
#include <string>
#include <memory>
#include <algorithm>
#include <condition_variable>
#include <utility>

namespace ath::ui {

static constexpr const char* kBuild_04f8 = "41.30-beta";

// CellDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct CellDecoder {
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

// ChannelLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemChannelLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveChannelLayout(ItemChannelLayout* items, size_t n, float avail, float gap = 8.0f) {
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

// GlyphTableLinear: reflected CRC table for polynomial 0xF45006FD.
static const uint32_t kGlyphTableLinear[256] = {
    0x00000000u, 0xCCDF6763u, 0x711EC33Du, 0xBDC1A45Eu, 0xE23D867Au, 0x2EE2E119u,
    0x93234547u, 0x5FFC2224u, 0x2CDB010Fu, 0xE004666Cu, 0x5DC5C232u, 0x911AA551u,
    0xCEE68775u, 0x0239E016u, 0xBFF84448u, 0x7327232Bu, 0x59B6021Eu, 0x9569657Du,
    0x28A8C123u, 0xE477A640u, 0xBB8B8464u, 0x7754E307u, 0xCA954759u, 0x064A203Au,
    0x756D0311u, 0xB9B26472u, 0x0473C02Cu, 0xC8ACA74Fu, 0x9750856Bu, 0x5B8FE208u,
    0xE64E4656u, 0x2A912135u, 0xB36C043Cu, 0x7FB3635Fu, 0xC272C701u, 0x0EADA062u,
    0x51518246u, 0x9D8EE525u, 0x204F417Bu, 0xEC902618u, 0x9FB70533u, 0x53686250u,
    0xEEA9C60Eu, 0x2276A16Du, 0x7D8A8349u, 0xB155E42Au, 0x0C944074u, 0xC04B2717u,
    0xEADA0622u, 0x26056141u, 0x9BC4C51Fu, 0x571BA27Cu, 0x08E78058u, 0xC438E73Bu,
    0x79F94365u, 0xB5262406u, 0xC601072Du, 0x0ADE604Eu, 0xB71FC410u, 0x7BC0A373u,
    0x243C8157u, 0xE8E3E634u, 0x5522426Au, 0x99FD2509u, 0x8E780583u, 0x42A762E0u,
    0xFF66C6BEu, 0x33B9A1DDu, 0x6C4583F9u, 0xA09AE49Au, 0x1D5B40C4u, 0xD18427A7u,
    0xA2A3048Cu, 0x6E7C63EFu, 0xD3BDC7B1u, 0x1F62A0D2u, 0x409E82F6u, 0x8C41E595u,
    0x318041CBu, 0xFD5F26A8u, 0xD7CE079Du, 0x1B1160FEu, 0xA6D0C4A0u, 0x6A0FA3C3u,
    0x35F381E7u, 0xF92CE684u, 0x44ED42DAu, 0x883225B9u, 0xFB150692u, 0x37CA61F1u,
    0x8A0BC5AFu, 0x46D4A2CCu, 0x192880E8u, 0xD5F7E78Bu, 0x683643D5u, 0xA4E924B6u,
    0x3D1401BFu, 0xF1CB66DCu, 0x4C0AC282u, 0x80D5A5E1u, 0xDF2987C5u, 0x13F6E0A6u,
    0xAE3744F8u, 0x62E8239Bu, 0x11CF00B0u, 0xDD1067D3u, 0x60D1C38Du, 0xAC0EA4EEu,
    0xF3F286CAu, 0x3F2DE1A9u, 0x82EC45F7u, 0x4E332294u, 0x64A203A1u, 0xA87D64C2u,
    0x15BCC09Cu, 0xD963A7FFu, 0x869F85DBu, 0x4A40E2B8u, 0xF78146E6u, 0x3B5E2185u,
    0x487902AEu, 0x84A665CDu, 0x3967C193u, 0xF5B8A6F0u, 0xAA4484D4u, 0x669BE3B7u,
    0xDB5A47E9u, 0x1785208Au, 0xF45006FDu, 0x388F619Eu, 0x854EC5C0u, 0x4991A2A3u,
    0x166D8087u, 0xDAB2E7E4u, 0x677343BAu, 0xABAC24D9u, 0xD88B07F2u, 0x14546091u,
    0xA995C4CFu, 0x654AA3ACu, 0x3AB68188u, 0xF669E6EBu, 0x4BA842B5u, 0x877725D6u,
    0xADE604E3u, 0x61396380u, 0xDCF8C7DEu, 0x1027A0BDu, 0x4FDB8299u, 0x8304E5FAu,
    0x3EC541A4u, 0xF21A26C7u, 0x813D05ECu, 0x4DE2628Fu, 0xF023C6D1u, 0x3CFCA1B2u,
    0x63008396u, 0xAFDFE4F5u, 0x121E40ABu, 0xDEC127C8u, 0x473C02C1u, 0x8BE365A2u,
    0x3622C1FCu, 0xFAFDA69Fu, 0xA50184BBu, 0x69DEE3D8u, 0xD41F4786u, 0x18C020E5u,
    0x6BE703CEu, 0xA73864ADu, 0x1AF9C0F3u, 0xD626A790u, 0x89DA85B4u, 0x4505E2D7u,
    0xF8C44689u, 0x341B21EAu, 0x1E8A00DFu, 0xD25567BCu, 0x6F94C3E2u, 0xA34BA481u,
    0xFCB786A5u, 0x3068E1C6u, 0x8DA94598u, 0x417622FBu, 0x325101D0u, 0xFE8E66B3u,
    0x434FC2EDu, 0x8F90A58Eu, 0xD06C87AAu, 0x1CB3E0C9u, 0xA1724497u, 0x6DAD23F4u,
    0x7A28037Eu, 0xB6F7641Du, 0x0B36C043u, 0xC7E9A720u, 0x98158504u, 0x54CAE267u,
    0xE90B4639u, 0x25D4215Au, 0x56F30271u, 0x9A2C6512u, 0x27EDC14Cu, 0xEB32A62Fu,
    0xB4CE840Bu, 0x7811E368u, 0xC5D04736u, 0x090F2055u, 0x239E0160u, 0xEF416603u,
    0x5280C25Du, 0x9E5FA53Eu, 0xC1A3871Au, 0x0D7CE079u, 0xB0BD4427u, 0x7C622344u,
    0x0F45006Fu, 0xC39A670Cu, 0x7E5BC352u, 0xB284A431u, 0xED788615u, 0x21A7E176u,
    0x9C664528u, 0x50B9224Bu, 0xC9440742u, 0x059B6021u, 0xB85AC47Fu, 0x7485A31Cu,
    0x2B798138u, 0xE7A6E65Bu, 0x5A674205u, 0x96B82566u, 0xE59F064Du, 0x2940612Eu,
    0x9481C570u, 0x585EA213u, 0x07A28037u, 0xCB7DE754u, 0x76BC430Au, 0xBA632469u,
    0x90F2055Cu, 0x5C2D623Fu, 0xE1ECC661u, 0x2D33A102u, 0x72CF8326u, 0xBE10E445u,
    0x03D1401Bu, 0xCF0E2778u, 0xBC290453u, 0x70F66330u, 0xCD37C76Eu, 0x01E8A00Du,
    0x5E148229u, 0x92CBE54Au, 0x2F0A4114u, 0xE3D52677u,
};
inline uint32_t crcGlyphTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kGlyphTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::ui
