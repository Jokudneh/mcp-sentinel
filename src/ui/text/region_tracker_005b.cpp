// src/ui/text/region_tracker_005b.cpp
// ath engine 41.30-beta -- ui/text
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <array>
#include <condition_variable>
#include <functional>

namespace ath::ui {

static constexpr const char* kBuild_005b = "41.30-beta";

// ProbeTableEx: reflected CRC table for polynomial 0x931B4AAF.
static const uint32_t kProbeTableEx[256] = {
    0x00000000u, 0x27AC8914u, 0x4F591228u, 0x68F59B3Cu, 0x9EB22450u, 0xB91EAD44u,
    0xD1EB3678u, 0xF647BF6Cu, 0x1B52DDFFu, 0x3CFE54EBu, 0x540BCFD7u, 0x73A746C3u,
    0x85E0F9AFu, 0xA24C70BBu, 0xCAB9EB87u, 0xED156293u, 0x36A5BBFEu, 0x110932EAu,
    0x79FCA9D6u, 0x5E5020C2u, 0xA8179FAEu, 0x8FBB16BAu, 0xE74E8D86u, 0xC0E20492u,
    0x2DF76601u, 0x0A5BEF15u, 0x62AE7429u, 0x4502FD3Du, 0xB3454251u, 0x94E9CB45u,
    0xFC1C5079u, 0xDBB0D96Du, 0x6D4B77FCu, 0x4AE7FEE8u, 0x221265D4u, 0x05BEECC0u,
    0xF3F953ACu, 0xD455DAB8u, 0xBCA04184u, 0x9B0CC890u, 0x7619AA03u, 0x51B52317u,
    0x3940B82Bu, 0x1EEC313Fu, 0xE8AB8E53u, 0xCF070747u, 0xA7F29C7Bu, 0x805E156Fu,
    0x5BEECC02u, 0x7C424516u, 0x14B7DE2Au, 0x331B573Eu, 0xC55CE852u, 0xE2F06146u,
    0x8A05FA7Au, 0xADA9736Eu, 0x40BC11FDu, 0x671098E9u, 0x0FE503D5u, 0x28498AC1u,
    0xDE0E35ADu, 0xF9A2BCB9u, 0x91572785u, 0xB6FBAE91u, 0xDA96EFF8u, 0xFD3A66ECu,
    0x95CFFDD0u, 0xB26374C4u, 0x4424CBA8u, 0x638842BCu, 0x0B7DD980u, 0x2CD15094u,
    0xC1C43207u, 0xE668BB13u, 0x8E9D202Fu, 0xA931A93Bu, 0x5F761657u, 0x78DA9F43u,
    0x102F047Fu, 0x37838D6Bu, 0xEC335406u, 0xCB9FDD12u, 0xA36A462Eu, 0x84C6CF3Au,
    0x72817056u, 0x552DF942u, 0x3DD8627Eu, 0x1A74EB6Au, 0xF76189F9u, 0xD0CD00EDu,
    0xB8389BD1u, 0x9F9412C5u, 0x69D3ADA9u, 0x4E7F24BDu, 0x268ABF81u, 0x01263695u,
    0xB7DD9804u, 0x90711110u, 0xF8848A2Cu, 0xDF280338u, 0x296FBC54u, 0x0EC33540u,
    0x6636AE7Cu, 0x419A2768u, 0xAC8F45FBu, 0x8B23CCEFu, 0xE3D657D3u, 0xC47ADEC7u,
    0x323D61ABu, 0x1591E8BFu, 0x7D647383u, 0x5AC8FA97u, 0x817823FAu, 0xA6D4AAEEu,
    0xCE2131D2u, 0xE98DB8C6u, 0x1FCA07AAu, 0x38668EBEu, 0x50931582u, 0x773F9C96u,
    0x9A2AFE05u, 0xBD867711u, 0xD573EC2Du, 0xF2DF6539u, 0x0498DA55u, 0x23345341u,
    0x4BC1C87Du, 0x6C6D4169u, 0x931B4AAFu, 0xB4B7C3BBu, 0xDC425887u, 0xFBEED193u,
    0x0DA96EFFu, 0x2A05E7EBu, 0x42F07CD7u, 0x655CF5C3u, 0x88499750u, 0xAFE51E44u,
    0xC7108578u, 0xE0BC0C6Cu, 0x16FBB300u, 0x31573A14u, 0x59A2A128u, 0x7E0E283Cu,
    0xA5BEF151u, 0x82127845u, 0xEAE7E379u, 0xCD4B6A6Du, 0x3B0CD501u, 0x1CA05C15u,
    0x7455C729u, 0x53F94E3Du, 0xBEEC2CAEu, 0x9940A5BAu, 0xF1B53E86u, 0xD619B792u,
    0x205E08FEu, 0x07F281EAu, 0x6F071AD6u, 0x48AB93C2u, 0xFE503D53u, 0xD9FCB447u,
    0xB1092F7Bu, 0x96A5A66Fu, 0x60E21903u, 0x474E9017u, 0x2FBB0B2Bu, 0x0817823Fu,
    0xE502E0ACu, 0xC2AE69B8u, 0xAA5BF284u, 0x8DF77B90u, 0x7BB0C4FCu, 0x5C1C4DE8u,
    0x34E9D6D4u, 0x13455FC0u, 0xC8F586ADu, 0xEF590FB9u, 0x87AC9485u, 0xA0001D91u,
    0x5647A2FDu, 0x71EB2BE9u, 0x191EB0D5u, 0x3EB239C1u, 0xD3A75B52u, 0xF40BD246u,
    0x9CFE497Au, 0xBB52C06Eu, 0x4D157F02u, 0x6AB9F616u, 0x024C6D2Au, 0x25E0E43Eu,
    0x498DA557u, 0x6E212C43u, 0x06D4B77Fu, 0x21783E6Bu, 0xD73F8107u, 0xF0930813u,
    0x9866932Fu, 0xBFCA1A3Bu, 0x52DF78A8u, 0x7573F1BCu, 0x1D866A80u, 0x3A2AE394u,
    0xCC6D5CF8u, 0xEBC1D5ECu, 0x83344ED0u, 0xA498C7C4u, 0x7F281EA9u, 0x588497BDu,
    0x30710C81u, 0x17DD8595u, 0xE19A3AF9u, 0xC636B3EDu, 0xAEC328D1u, 0x896FA1C5u,
    0x647AC356u, 0x43D64A42u, 0x2B23D17Eu, 0x0C8F586Au, 0xFAC8E706u, 0xDD646E12u,
    0xB591F52Eu, 0x923D7C3Au, 0x24C6D2ABu, 0x036A5BBFu, 0x6B9FC083u, 0x4C334997u,
    0xBA74F6FBu, 0x9DD87FEFu, 0xF52DE4D3u, 0xD2816DC7u, 0x3F940F54u, 0x18388640u,
    0x70CD1D7Cu, 0x57619468u, 0xA1262B04u, 0x868AA210u, 0xEE7F392Cu, 0xC9D3B038u,
    0x12636955u, 0x35CFE041u, 0x5D3A7B7Du, 0x7A96F269u, 0x8CD14D05u, 0xAB7DC411u,
    0xC3885F2Du, 0xE424D639u, 0x0931B4AAu, 0x2E9D3DBEu, 0x4668A682u, 0x61C42F96u,
    0x978390FAu, 0xB02F19EEu, 0xD8DA82D2u, 0xFF760BC6u,
};
inline uint32_t crcProbeTableEx(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kProbeTableEx[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// LaneDecoderLocal: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct LaneDecoderLocal {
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

// GlyphLayoutLinear: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemGlyphLayoutLinear { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveGlyphLayoutLinear(ItemGlyphLayoutLinear* items, size_t n, float avail, float gap = 4.0f) {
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

// SocketVec: 3-component vector helpers.
struct SocketVec { float x, y, z; };
inline SocketVec operator+(SocketVec a, SocketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVec operator-(SocketVec a, SocketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVec operator*(SocketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVec a, SocketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVec cross(SocketVec a, SocketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVec a) { return std::sqrt(dot(a, a)); }
inline SocketVec normalize(SocketVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SocketVec{0, 0, 0}; }
inline SocketVec lerp(SocketVec a, SocketVec b, float t) { return a + (b - a) * t; }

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

// CellDecoderLite: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct CellDecoderLite {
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

// ContactDecoderShared: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ContactDecoderShared {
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

// ProbeLayoutMt: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemProbeLayoutMt { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveProbeLayoutMt(ItemProbeLayoutMt* items, size_t n, float avail, float gap = 4.0f) {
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

// BatchTableLinear: reflected CRC table for polynomial 0xDF6C455F.
static const uint32_t kBatchTableLinear[256] = {
    0x00000000u, 0x6D754B30u, 0xDAEA9660u, 0xB79FDD50u, 0x0B0DA67Fu, 0x6678ED4Fu,
    0xD1E7301Fu, 0xBC927B2Fu, 0x161B4CFEu, 0x7B6E07CEu, 0xCCF1DA9Eu, 0xA18491AEu,
    0x1D16EA81u, 0x7063A1B1u, 0xC7FC7CE1u, 0xAA8937D1u, 0x2C3699FCu, 0x4143D2CCu,
    0xF6DC0F9Cu, 0x9BA944ACu, 0x273B3F83u, 0x4A4E74B3u, 0xFDD1A9E3u, 0x90A4E2D3u,
    0x3A2DD502u, 0x57589E32u, 0xE0C74362u, 0x8DB20852u, 0x3120737Du, 0x5C55384Du,
    0xEBCAE51Du, 0x86BFAE2Du, 0x586D33F8u, 0x351878C8u, 0x8287A598u, 0xEFF2EEA8u,
    0x53609587u, 0x3E15DEB7u, 0x898A03E7u, 0xE4FF48D7u, 0x4E767F06u, 0x23033436u,
    0x949CE966u, 0xF9E9A256u, 0x457BD979u, 0x280E9249u, 0x9F914F19u, 0xF2E40429u,
    0x745BAA04u, 0x192EE134u, 0xAEB13C64u, 0xC3C47754u, 0x7F560C7Bu, 0x1223474Bu,
    0xA5BC9A1Bu, 0xC8C9D12Bu, 0x6240E6FAu, 0x0F35ADCAu, 0xB8AA709Au, 0xD5DF3BAAu,
    0x694D4085u, 0x04380BB5u, 0xB3A7D6E5u, 0xDED29DD5u, 0xB0DA67F0u, 0xDDAF2CC0u,
    0x6A30F190u, 0x0745BAA0u, 0xBBD7C18Fu, 0xD6A28ABFu, 0x613D57EFu, 0x0C481CDFu,
    0xA6C12B0Eu, 0xCBB4603Eu, 0x7C2BBD6Eu, 0x115EF65Eu, 0xADCC8D71u, 0xC0B9C641u,
    0x77261B11u, 0x1A535021u, 0x9CECFE0Cu, 0xF199B53Cu, 0x4606686Cu, 0x2B73235Cu,
    0x97E15873u, 0xFA941343u, 0x4D0BCE13u, 0x207E8523u, 0x8AF7B2F2u, 0xE782F9C2u,
    0x501D2492u, 0x3D686FA2u, 0x81FA148Du, 0xEC8F5FBDu, 0x5B1082EDu, 0x3665C9DDu,
    0xE8B75408u, 0x85C21F38u, 0x325DC268u, 0x5F288958u, 0xE3BAF277u, 0x8ECFB947u,
    0x39506417u, 0x54252F27u, 0xFEAC18F6u, 0x93D953C6u, 0x24468E96u, 0x4933C5A6u,
    0xF5A1BE89u, 0x98D4F5B9u, 0x2F4B28E9u, 0x423E63D9u, 0xC481CDF4u, 0xA9F486C4u,
    0x1E6B5B94u, 0x731E10A4u, 0xCF8C6B8Bu, 0xA2F920BBu, 0x1566FDEBu, 0x7813B6DBu,
    0xD29A810Au, 0xBFEFCA3Au, 0x0870176Au, 0x65055C5Au, 0xD9972775u, 0xB4E26C45u,
    0x037DB115u, 0x6E08FA25u, 0xDF6C455Fu, 0xB2190E6Fu, 0x0586D33Fu, 0x68F3980Fu,
    0xD461E320u, 0xB914A810u, 0x0E8B7540u, 0x63FE3E70u, 0xC97709A1u, 0xA4024291u,
    0x139D9FC1u, 0x7EE8D4F1u, 0xC27AAFDEu, 0xAF0FE4EEu, 0x189039BEu, 0x75E5728Eu,
    0xF35ADCA3u, 0x9E2F9793u, 0x29B04AC3u, 0x44C501F3u, 0xF8577ADCu, 0x952231ECu,
    0x22BDECBCu, 0x4FC8A78Cu, 0xE541905Du, 0x8834DB6Du, 0x3FAB063Du, 0x52DE4D0Du,
    0xEE4C3622u, 0x83397D12u, 0x34A6A042u, 0x59D3EB72u, 0x870176A7u, 0xEA743D97u,
    0x5DEBE0C7u, 0x309EABF7u, 0x8C0CD0D8u, 0xE1799BE8u, 0x56E646B8u, 0x3B930D88u,
    0x911A3A59u, 0xFC6F7169u, 0x4BF0AC39u, 0x2685E709u, 0x9A179C26u, 0xF762D716u,
    0x40FD0A46u, 0x2D884176u, 0xAB37EF5Bu, 0xC642A46Bu, 0x71DD793Bu, 0x1CA8320Bu,
    0xA03A4924u, 0xCD4F0214u, 0x7AD0DF44u, 0x17A59474u, 0xBD2CA3A5u, 0xD059E895u,
    0x67C635C5u, 0x0AB37EF5u, 0xB62105DAu, 0xDB544EEAu, 0x6CCB93BAu, 0x01BED88Au,
    0x6FB622AFu, 0x02C3699Fu, 0xB55CB4CFu, 0xD829FFFFu, 0x64BB84D0u, 0x09CECFE0u,
    0xBE5112B0u, 0xD3245980u, 0x79AD6E51u, 0x14D82561u, 0xA347F831u, 0xCE32B301u,
    0x72A0C82Eu, 0x1FD5831Eu, 0xA84A5E4Eu, 0xC53F157Eu, 0x4380BB53u, 0x2EF5F063u,
    0x996A2D33u, 0xF41F6603u, 0x488D1D2Cu, 0x25F8561Cu, 0x92678B4Cu, 0xFF12C07Cu,
    0x559BF7ADu, 0x38EEBC9Du, 0x8F7161CDu, 0xE2042AFDu, 0x5E9651D2u, 0x33E31AE2u,
    0x847CC7B2u, 0xE9098C82u, 0x37DB1157u, 0x5AAE5A67u, 0xED318737u, 0x8044CC07u,
    0x3CD6B728u, 0x51A3FC18u, 0xE63C2148u, 0x8B496A78u, 0x21C05DA9u, 0x4CB51699u,
    0xFB2ACBC9u, 0x965F80F9u, 0x2ACDFBD6u, 0x47B8B0E6u, 0xF0276DB6u, 0x9D522686u,
    0x1BED88ABu, 0x7698C39Bu, 0xC1071ECBu, 0xAC7255FBu, 0x10E02ED4u, 0x7D9565E4u,
    0xCA0AB8B4u, 0xA77FF384u, 0x0DF6C455u, 0x60838F65u, 0xD71C5235u, 0xBA691905u,
    0x06FB622Au, 0x6B8E291Au, 0xDC11F44Au, 0xB164BF7Au,
};
inline uint32_t crcBatchTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBatchTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// FenceLayoutOrdered: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemFenceLayoutOrdered { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveFenceLayoutOrdered(ItemFenceLayoutOrdered* items, size_t n, float avail, float gap = 2.0f) {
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

// LayerDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct LayerDecoder {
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

// ShardDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ShardDecoder {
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

} // namespace ath::ui
