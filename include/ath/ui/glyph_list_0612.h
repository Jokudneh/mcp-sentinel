// include/ath/ui/glyph_list_0612.h
// ath engine 41.30-beta -- ui/ui
#pragma once
#include <algorithm>
#include <string>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <condition_variable>

namespace ath::ui {

static constexpr const char* kBuild_0612 = "41.30-beta";

// AnchorDecoderStable: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct AnchorDecoderStable {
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

// InputTableLinear: reflected CRC table for polynomial 0x2055B3CB.
static const uint32_t kInputTableLinear[256] = {
    0x00000000u, 0x02C4A694u, 0x05894D28u, 0x074DEBBCu, 0x0B129A50u, 0x09D63CC4u,
    0x0E9BD778u, 0x0C5F71ECu, 0x162534A0u, 0x14E19234u, 0x13AC7988u, 0x1168DF1Cu,
    0x1D37AEF0u, 0x1FF30864u, 0x18BEE3D8u, 0x1A7A454Cu, 0x2C4A6940u, 0x2E8ECFD4u,
    0x29C32468u, 0x2B0782FCu, 0x2758F310u, 0x259C5584u, 0x22D1BE38u, 0x201518ACu,
    0x3A6F5DE0u, 0x38ABFB74u, 0x3FE610C8u, 0x3D22B65Cu, 0x317DC7B0u, 0x33B96124u,
    0x34F48A98u, 0x36302C0Cu, 0x183FB517u, 0x1AFB1383u, 0x1DB6F83Fu, 0x1F725EABu,
    0x132D2F47u, 0x11E989D3u, 0x16A4626Fu, 0x1460C4FBu, 0x0E1A81B7u, 0x0CDE2723u,
    0x0B93CC9Fu, 0x09576A0Bu, 0x05081BE7u, 0x07CCBD73u, 0x008156CFu, 0x0245F05Bu,
    0x3475DC57u, 0x36B17AC3u, 0x31FC917Fu, 0x333837EBu, 0x3F674607u, 0x3DA3E093u,
    0x3AEE0B2Fu, 0x382AADBBu, 0x2250E8F7u, 0x20944E63u, 0x27D9A5DFu, 0x251D034Bu,
    0x294272A7u, 0x2B86D433u, 0x2CCB3F8Fu, 0x2E0F991Bu, 0x307F6A2Eu, 0x32BBCCBAu,
    0x35F62706u, 0x37328192u, 0x3B6DF07Eu, 0x39A956EAu, 0x3EE4BD56u, 0x3C201BC2u,
    0x265A5E8Eu, 0x249EF81Au, 0x23D313A6u, 0x2117B532u, 0x2D48C4DEu, 0x2F8C624Au,
    0x28C189F6u, 0x2A052F62u, 0x1C35036Eu, 0x1EF1A5FAu, 0x19BC4E46u, 0x1B78E8D2u,
    0x1727993Eu, 0x15E33FAAu, 0x12AED416u, 0x106A7282u, 0x0A1037CEu, 0x08D4915Au,
    0x0F997AE6u, 0x0D5DDC72u, 0x0102AD9Eu, 0x03C60B0Au, 0x048BE0B6u, 0x064F4622u,
    0x2840DF39u, 0x2A8479ADu, 0x2DC99211u, 0x2F0D3485u, 0x23524569u, 0x2196E3FDu,
    0x26DB0841u, 0x241FAED5u, 0x3E65EB99u, 0x3CA14D0Du, 0x3BECA6B1u, 0x39280025u,
    0x357771C9u, 0x37B3D75Du, 0x30FE3CE1u, 0x323A9A75u, 0x040AB679u, 0x06CE10EDu,
    0x0183FB51u, 0x03475DC5u, 0x0F182C29u, 0x0DDC8ABDu, 0x0A916101u, 0x0855C795u,
    0x122F82D9u, 0x10EB244Du, 0x17A6CFF1u, 0x15626965u, 0x193D1889u, 0x1BF9BE1Du,
    0x1CB455A1u, 0x1E70F335u, 0x2055B3CBu, 0x2291155Fu, 0x25DCFEE3u, 0x27185877u,
    0x2B47299Bu, 0x29838F0Fu, 0x2ECE64B3u, 0x2C0AC227u, 0x3670876Bu, 0x34B421FFu,
    0x33F9CA43u, 0x313D6CD7u, 0x3D621D3Bu, 0x3FA6BBAFu, 0x38EB5013u, 0x3A2FF687u,
    0x0C1FDA8Bu, 0x0EDB7C1Fu, 0x099697A3u, 0x0B523137u, 0x070D40DBu, 0x05C9E64Fu,
    0x02840DF3u, 0x0040AB67u, 0x1A3AEE2Bu, 0x18FE48BFu, 0x1FB3A303u, 0x1D770597u,
    0x1128747Bu, 0x13ECD2EFu, 0x14A13953u, 0x16659FC7u, 0x386A06DCu, 0x3AAEA048u,
    0x3DE34BF4u, 0x3F27ED60u, 0x33789C8Cu, 0x31BC3A18u, 0x36F1D1A4u, 0x34357730u,
    0x2E4F327Cu, 0x2C8B94E8u, 0x2BC67F54u, 0x2902D9C0u, 0x255DA82Cu, 0x27990EB8u,
    0x20D4E504u, 0x22104390u, 0x14206F9Cu, 0x16E4C908u, 0x11A922B4u, 0x136D8420u,
    0x1F32F5CCu, 0x1DF65358u, 0x1ABBB8E4u, 0x187F1E70u, 0x02055B3Cu, 0x00C1FDA8u,
    0x078C1614u, 0x0548B080u, 0x0917C16Cu, 0x0BD367F8u, 0x0C9E8C44u, 0x0E5A2AD0u,
    0x102AD9E5u, 0x12EE7F71u, 0x15A394CDu, 0x17673259u, 0x1B3843B5u, 0x19FCE521u,
    0x1EB10E9Du, 0x1C75A809u, 0x060FED45u, 0x04CB4BD1u, 0x0386A06Du, 0x014206F9u,
    0x0D1D7715u, 0x0FD9D181u, 0x08943A3Du, 0x0A509CA9u, 0x3C60B0A5u, 0x3EA41631u,
    0x39E9FD8Du, 0x3B2D5B19u, 0x37722AF5u, 0x35B68C61u, 0x32FB67DDu, 0x303FC149u,
    0x2A458405u, 0x28812291u, 0x2FCCC92Du, 0x2D086FB9u, 0x21571E55u, 0x2393B8C1u,
    0x24DE537Du, 0x261AF5E9u, 0x08156CF2u, 0x0AD1CA66u, 0x0D9C21DAu, 0x0F58874Eu,
    0x0307F6A2u, 0x01C35036u, 0x068EBB8Au, 0x044A1D1Eu, 0x1E305852u, 0x1CF4FEC6u,
    0x1BB9157Au, 0x197DB3EEu, 0x1522C202u, 0x17E66496u, 0x10AB8F2Au, 0x126F29BEu,
    0x245F05B2u, 0x269BA326u, 0x21D6489Au, 0x2312EE0Eu, 0x2F4D9FE2u, 0x2D893976u,
    0x2AC4D2CAu, 0x2800745Eu, 0x327A3112u, 0x30BE9786u, 0x37F37C3Au, 0x3537DAAEu,
    0x3968AB42u, 0x3BAC0DD6u, 0x3CE1E66Au, 0x3E2540FEu,
};
inline uint32_t crcInputTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kInputTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// GlyphDecoderStable: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct GlyphDecoderStable {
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

// TokenTable: reflected CRC table for polynomial 0xEBFDE647.
static const uint32_t kTokenTable[256] = {
    0x00000000u, 0xCE052F4Bu, 0x4BF19219u, 0x85F4BD52u, 0x97E32432u, 0x59E60B79u,
    0xDC12B62Bu, 0x12179960u, 0xF83D84EBu, 0x3638ABA0u, 0xB3CC16F2u, 0x7DC939B9u,
    0x6FDEA0D9u, 0xA1DB8F92u, 0x242F32C0u, 0xEA2A1D8Bu, 0x2780C559u, 0xE985EA12u,
    0x6C715740u, 0xA274780Bu, 0xB063E16Bu, 0x7E66CE20u, 0xFB927372u, 0x35975C39u,
    0xDFBD41B2u, 0x11B86EF9u, 0x944CD3ABu, 0x5A49FCE0u, 0x485E6580u, 0x865B4ACBu,
    0x03AFF799u, 0xCDAAD8D2u, 0x4F018AB2u, 0x8104A5F9u, 0x04F018ABu, 0xCAF537E0u,
    0xD8E2AE80u, 0x16E781CBu, 0x93133C99u, 0x5D1613D2u, 0xB73C0E59u, 0x79392112u,
    0xFCCD9C40u, 0x32C8B30Bu, 0x20DF2A6Bu, 0xEEDA0520u, 0x6B2EB872u, 0xA52B9739u,
    0x68814FEBu, 0xA68460A0u, 0x2370DDF2u, 0xED75F2B9u, 0xFF626BD9u, 0x31674492u,
    0xB493F9C0u, 0x7A96D68Bu, 0x90BCCB00u, 0x5EB9E44Bu, 0xDB4D5919u, 0x15487652u,
    0x075FEF32u, 0xC95AC079u, 0x4CAE7D2Bu, 0x82AB5260u, 0x9E031564u, 0x50063A2Fu,
    0xD5F2877Du, 0x1BF7A836u, 0x09E03156u, 0xC7E51E1Du, 0x4211A34Fu, 0x8C148C04u,
    0x663E918Fu, 0xA83BBEC4u, 0x2DCF0396u, 0xE3CA2CDDu, 0xF1DDB5BDu, 0x3FD89AF6u,
    0xBA2C27A4u, 0x742908EFu, 0xB983D03Du, 0x7786FF76u, 0xF2724224u, 0x3C776D6Fu,
    0x2E60F40Fu, 0xE065DB44u, 0x65916616u, 0xAB94495Du, 0x41BE54D6u, 0x8FBB7B9Du,
    0x0A4FC6CFu, 0xC44AE984u, 0xD65D70E4u, 0x18585FAFu, 0x9DACE2FDu, 0x53A9CDB6u,
    0xD1029FD6u, 0x1F07B09Du, 0x9AF30DCFu, 0x54F62284u, 0x46E1BBE4u, 0x88E494AFu,
    0x0D1029FDu, 0xC31506B6u, 0x293F1B3Du, 0xE73A3476u, 0x62CE8924u, 0xACCBA66Fu,
    0xBEDC3F0Fu, 0x70D91044u, 0xF52DAD16u, 0x3B28825Du, 0xF6825A8Fu, 0x388775C4u,
    0xBD73C896u, 0x7376E7DDu, 0x61617EBDu, 0xAF6451F6u, 0x2A90ECA4u, 0xE495C3EFu,
    0x0EBFDE64u, 0xC0BAF12Fu, 0x454E4C7Du, 0x8B4B6336u, 0x995CFA56u, 0x5759D51Du,
    0xD2AD684Fu, 0x1CA84704u, 0xEBFDE647u, 0x25F8C90Cu, 0xA00C745Eu, 0x6E095B15u,
    0x7C1EC275u, 0xB21BED3Eu, 0x37EF506Cu, 0xF9EA7F27u, 0x13C062ACu, 0xDDC54DE7u,
    0x5831F0B5u, 0x9634DFFEu, 0x8423469Eu, 0x4A2669D5u, 0xCFD2D487u, 0x01D7FBCCu,
    0xCC7D231Eu, 0x02780C55u, 0x878CB107u, 0x49899E4Cu, 0x5B9E072Cu, 0x959B2867u,
    0x106F9535u, 0xDE6ABA7Eu, 0x3440A7F5u, 0xFA4588BEu, 0x7FB135ECu, 0xB1B41AA7u,
    0xA3A383C7u, 0x6DA6AC8Cu, 0xE85211DEu, 0x26573E95u, 0xA4FC6CF5u, 0x6AF943BEu,
    0xEF0DFEECu, 0x2108D1A7u, 0x331F48C7u, 0xFD1A678Cu, 0x78EEDADEu, 0xB6EBF595u,
    0x5CC1E81Eu, 0x92C4C755u, 0x17307A07u, 0xD935554Cu, 0xCB22CC2Cu, 0x0527E367u,
    0x80D35E35u, 0x4ED6717Eu, 0x837CA9ACu, 0x4D7986E7u, 0xC88D3BB5u, 0x068814FEu,
    0x149F8D9Eu, 0xDA9AA2D5u, 0x5F6E1F87u, 0x916B30CCu, 0x7B412D47u, 0xB544020Cu,
    0x30B0BF5Eu, 0xFEB59015u, 0xECA20975u, 0x22A7263Eu, 0xA7539B6Cu, 0x6956B427u,
    0x75FEF323u, 0xBBFBDC68u, 0x3E0F613Au, 0xF00A4E71u, 0xE21DD711u, 0x2C18F85Au,
    0xA9EC4508u, 0x67E96A43u, 0x8DC377C8u, 0x43C65883u, 0xC632E5D1u, 0x0837CA9Au,
    0x1A2053FAu, 0xD4257CB1u, 0x51D1C1E3u, 0x9FD4EEA8u, 0x527E367Au, 0x9C7B1931u,
    0x198FA463u, 0xD78A8B28u, 0xC59D1248u, 0x0B983D03u, 0x8E6C8051u, 0x4069AF1Au,
    0xAA43B291u, 0x64469DDAu, 0xE1B22088u, 0x2FB70FC3u, 0x3DA096A3u, 0xF3A5B9E8u,
    0x765104BAu, 0xB8542BF1u, 0x3AFF7991u, 0xF4FA56DAu, 0x710EEB88u, 0xBF0BC4C3u,
    0xAD1C5DA3u, 0x631972E8u, 0xE6EDCFBAu, 0x28E8E0F1u, 0xC2C2FD7Au, 0x0CC7D231u,
    0x89336F63u, 0x47364028u, 0x5521D948u, 0x9B24F603u, 0x1ED04B51u, 0xD0D5641Au,
    0x1D7FBCC8u, 0xD37A9383u, 0x568E2ED1u, 0x988B019Au, 0x8A9C98FAu, 0x4499B7B1u,
    0xC16D0AE3u, 0x0F6825A8u, 0xE5423823u, 0x2B471768u, 0xAEB3AA3Au, 0x60B68571u,
    0x72A11C11u, 0xBCA4335Au, 0x39508E08u, 0xF755A143u,
};
inline uint32_t crcTokenTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTokenTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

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

// ChannelDecoderStable: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ChannelDecoderStable {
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

inline uint32_t hashHandleMixStable(const void* data, size_t n, uint32_t seed = 0x4B80068Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6D5D378Du; k = (k << 15) | (k >> 17); k *= 0xC51196B3u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xDFC6BEB5u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6D5D378Du; t = (t << 15) | (t >> 17); t *= 0xC51196B3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// AnchorDecoderLinear: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct AnchorDecoderLinear {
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

// AnchorLayoutLinear: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemAnchorLayoutLinear { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveAnchorLayoutLinear(ItemAnchorLayoutLinear* items, size_t n, float avail, float gap = 0.0f) {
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

// PixelTableStable: reflected CRC table for polynomial 0x331B0901.
static const uint32_t kPixelTableStable[256] = {
    0x00000000u, 0x22301C0Fu, 0x22562A1Du, 0x00663612u, 0x229A4639u, 0x00AA5A36u,
    0x00CC6C24u, 0x22FC702Bu, 0x23029E71u, 0x0132827Eu, 0x0154B46Cu, 0x2364A863u,
    0x0198D848u, 0x23A8C447u, 0x23CEF255u, 0x01FEEE5Au, 0x20332EE1u, 0x020332EEu,
    0x026504FCu, 0x205518F3u, 0x02A968D8u, 0x209974D7u, 0x20FF42C5u, 0x02CF5ECAu,
    0x0331B090u, 0x2101AC9Fu, 0x21679A8Du, 0x03578682u, 0x21ABF6A9u, 0x039BEAA6u,
    0x03FDDCB4u, 0x21CDC0BBu, 0x26504FC1u, 0x046053CEu, 0x040665DCu, 0x263679D3u,
    0x04CA09F8u, 0x26FA15F7u, 0x269C23E5u, 0x04AC3FEAu, 0x0552D1B0u, 0x2762CDBFu,
    0x2704FBADu, 0x0534E7A2u, 0x27C89789u, 0x05F88B86u, 0x059EBD94u, 0x27AEA19Bu,
    0x06636120u, 0x24537D2Fu, 0x24354B3Du, 0x06055732u, 0x24F92719u, 0x06C93B16u,
    0x06AF0D04u, 0x249F110Bu, 0x2561FF51u, 0x0751E35Eu, 0x0737D54Cu, 0x2507C943u,
    0x07FBB968u, 0x25CBA567u, 0x25AD9375u, 0x079D8F7Au, 0x2A968D81u, 0x08A6918Eu,
    0x08C0A79Cu, 0x2AF0BB93u, 0x080CCBB8u, 0x2A3CD7B7u, 0x2A5AE1A5u, 0x086AFDAAu,
    0x099413F0u, 0x2BA40FFFu, 0x2BC239EDu, 0x09F225E2u, 0x2B0E55C9u, 0x093E49C6u,
    0x09587FD4u, 0x2B6863DBu, 0x0AA5A360u, 0x2895BF6Fu, 0x28F3897Du, 0x0AC39572u,
    0x283FE559u, 0x0A0FF956u, 0x0A69CF44u, 0x2859D34Bu, 0x29A73D11u, 0x0B97211Eu,
    0x0BF1170Cu, 0x29C10B03u, 0x0B3D7B28u, 0x290D6727u, 0x296B5135u, 0x0B5B4D3Au,
    0x0CC6C240u, 0x2EF6DE4Fu, 0x2E90E85Du, 0x0CA0F452u, 0x2E5C8479u, 0x0C6C9876u,
    0x0C0AAE64u, 0x2E3AB26Bu, 0x2FC45C31u, 0x0DF4403Eu, 0x0D92762Cu, 0x2FA26A23u,
    0x0D5E1A08u, 0x2F6E0607u, 0x2F083015u, 0x0D382C1Au, 0x2CF5ECA1u, 0x0EC5F0AEu,
    0x0EA3C6BCu, 0x2C93DAB3u, 0x0E6FAA98u, 0x2C5FB697u, 0x2C398085u, 0x0E099C8Au,
    0x0FF772D0u, 0x2DC76EDFu, 0x2DA158CDu, 0x0F9144C2u, 0x2D6D34E9u, 0x0F5D28E6u,
    0x0F3B1EF4u, 0x2D0B02FBu, 0x331B0901u, 0x112B150Eu, 0x114D231Cu, 0x337D3F13u,
    0x11814F38u, 0x33B15337u, 0x33D76525u, 0x11E7792Au, 0x10199770u, 0x32298B7Fu,
    0x324FBD6Du, 0x107FA162u, 0x3283D149u, 0x10B3CD46u, 0x10D5FB54u, 0x32E5E75Bu,
    0x132827E0u, 0x31183BEFu, 0x317E0DFDu, 0x134E11F2u, 0x31B261D9u, 0x13827DD6u,
    0x13E44BC4u, 0x31D457CBu, 0x302AB991u, 0x121AA59Eu, 0x127C938Cu, 0x304C8F83u,
    0x12B0FFA8u, 0x3080E3A7u, 0x30E6D5B5u, 0x12D6C9BAu, 0x154B46C0u, 0x377B5ACFu,
    0x371D6CDDu, 0x152D70D2u, 0x37D100F9u, 0x15E11CF6u, 0x15872AE4u, 0x37B736EBu,
    0x3649D8B1u, 0x1479C4BEu, 0x141FF2ACu, 0x362FEEA3u, 0x14D39E88u, 0x36E38287u,
    0x3685B495u, 0x14B5A89Au, 0x35786821u, 0x1748742Eu, 0x172E423Cu, 0x351E5E33u,
    0x17E22E18u, 0x35D23217u, 0x35B40405u, 0x1784180Au, 0x167AF650u, 0x344AEA5Fu,
    0x342CDC4Du, 0x161CC042u, 0x34E0B069u, 0x16D0AC66u, 0x16B69A74u, 0x3486867Bu,
    0x198D8480u, 0x3BBD988Fu, 0x3BDBAE9Du, 0x19EBB292u, 0x3B17C2B9u, 0x1927DEB6u,
    0x1941E8A4u, 0x3B71F4ABu, 0x3A8F1AF1u, 0x18BF06FEu, 0x18D930ECu, 0x3AE92CE3u,
    0x18155CC8u, 0x3A2540C7u, 0x3A4376D5u, 0x18736ADAu, 0x39BEAA61u, 0x1B8EB66Eu,
    0x1BE8807Cu, 0x39D89C73u, 0x1B24EC58u, 0x3914F057u, 0x3972C645u, 0x1B42DA4Au,
    0x1ABC3410u, 0x388C281Fu, 0x38EA1E0Du, 0x1ADA0202u, 0x38267229u, 0x1A166E26u,
    0x1A705834u, 0x3840443Bu, 0x3FDDCB41u, 0x1DEDD74Eu, 0x1D8BE15Cu, 0x3FBBFD53u,
    0x1D478D78u, 0x3F779177u, 0x3F11A765u, 0x1D21BB6Au, 0x1CDF5530u, 0x3EEF493Fu,
    0x3E897F2Du, 0x1CB96322u, 0x3E451309u, 0x1C750F06u, 0x1C133914u, 0x3E23251Bu,
    0x1FEEE5A0u, 0x3DDEF9AFu, 0x3DB8CFBDu, 0x1F88D3B2u, 0x3D74A399u, 0x1F44BF96u,
    0x1F228984u, 0x3D12958Bu, 0x3CEC7BD1u, 0x1EDC67DEu, 0x1EBA51CCu, 0x3C8A4DC3u,
    0x1E763DE8u, 0x3C4621E7u, 0x3C2017F5u, 0x1E100BFAu,
};
inline uint32_t crcPixelTableStable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPixelTableStable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SpanDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct SpanDecoder {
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

// TokenLayoutOrdered: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemTokenLayoutOrdered { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveTokenLayoutOrdered(ItemTokenLayoutOrdered* items, size_t n, float avail, float gap = 8.0f) {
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

// ContactLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemContactLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveContactLayout(ItemContactLayout* items, size_t n, float avail, float gap = 8.0f) {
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

// FenceLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemFenceLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveFenceLayout(ItemFenceLayout* items, size_t n, float avail, float gap = 2.0f) {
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

// TicketLayoutDense: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemTicketLayoutDense { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveTicketLayoutDense(ItemTicketLayoutDense* items, size_t n, float avail, float gap = 2.0f) {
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

// CellDecoderDense: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct CellDecoderDense {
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

// EpochLayoutMt: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemEpochLayoutMt { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveEpochLayoutMt(ItemEpochLayoutMt* items, size_t n, float avail, float gap = 2.0f) {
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

// PixelLayoutDense: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemPixelLayoutDense { float basis, grow, shrink, minSize, maxSize, out; };
inline float solvePixelLayoutDense(ItemPixelLayoutDense* items, size_t n, float avail, float gap = 8.0f) {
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

// CellDecoderPacked: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct CellDecoderPacked {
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

// BoneLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBoneLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBoneLayout(ItemBoneLayout* items, size_t n, float avail, float gap = 2.0f) {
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

// AnchorLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemAnchorLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveAnchorLayout(ItemAnchorLayout* items, size_t n, float avail, float gap = 4.0f) {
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

// LayerTableStable: reflected CRC table for polynomial 0x6F6DE9C5.
static const uint32_t kLayerTableStable[256] = {
    0x00000000u, 0x0FF5BE02u, 0x1FEB7C04u, 0x101EC206u, 0x3FD6F808u, 0x3023460Au,
    0x203D840Cu, 0x2FC83A0Eu, 0x7FADF010u, 0x70584E12u, 0x60468C14u, 0x6FB33216u,
    0x407B0818u, 0x4F8EB61Au, 0x5F90741Cu, 0x5065CA1Eu, 0x218033ABu, 0x2E758DA9u,
    0x3E6B4FAFu, 0x319EF1ADu, 0x1E56CBA3u, 0x11A375A1u, 0x01BDB7A7u, 0x0E4809A5u,
    0x5E2DC3BBu, 0x51D87DB9u, 0x41C6BFBFu, 0x4E3301BDu, 0x61FB3BB3u, 0x6E0E85B1u,
    0x7E1047B7u, 0x71E5F9B5u, 0x43006756u, 0x4CF5D954u, 0x5CEB1B52u, 0x531EA550u,
    0x7CD69F5Eu, 0x7323215Cu, 0x633DE35Au, 0x6CC85D58u, 0x3CAD9746u, 0x33582944u,
    0x2346EB42u, 0x2CB35540u, 0x037B6F4Eu, 0x0C8ED14Cu, 0x1C90134Au, 0x1365AD48u,
    0x628054FDu, 0x6D75EAFFu, 0x7D6B28F9u, 0x729E96FBu, 0x5D56ACF5u, 0x52A312F7u,
    0x42BDD0F1u, 0x4D486EF3u, 0x1D2DA4EDu, 0x12D81AEFu, 0x02C6D8E9u, 0x0D3366EBu,
    0x22FB5CE5u, 0x2D0EE2E7u, 0x3D1020E1u, 0x32E59EE3u, 0x58DB1D27u, 0x572EA325u,
    0x47306123u, 0x48C5DF21u, 0x670DE52Fu, 0x68F85B2Du, 0x78E6992Bu, 0x77132729u,
    0x2776ED37u, 0x28835335u, 0x389D9133u, 0x37682F31u, 0x18A0153Fu, 0x1755AB3Du,
    0x074B693Bu, 0x08BED739u, 0x795B2E8Cu, 0x76AE908Eu, 0x66B05288u, 0x6945EC8Au,
    0x468DD684u, 0x49786886u, 0x5966AA80u, 0x56931482u, 0x06F6DE9Cu, 0x0903609Eu,
    0x191DA298u, 0x16E81C9Au, 0x39202694u, 0x36D59896u, 0x26CB5A90u, 0x293EE492u,
    0x1BDB7A71u, 0x142EC473u, 0x04300675u, 0x0BC5B877u, 0x240D8279u, 0x2BF83C7Bu,
    0x3BE6FE7Du, 0x3413407Fu, 0x64768A61u, 0x6B833463u, 0x7B9DF665u, 0x74684867u,
    0x5BA07269u, 0x5455CC6Bu, 0x444B0E6Du, 0x4BBEB06Fu, 0x3A5B49DAu, 0x35AEF7D8u,
    0x25B035DEu, 0x2A458BDCu, 0x058DB1D2u, 0x0A780FD0u, 0x1A66CDD6u, 0x159373D4u,
    0x45F6B9CAu, 0x4A0307C8u, 0x5A1DC5CEu, 0x55E87BCCu, 0x7A2041C2u, 0x75D5FFC0u,
    0x65CB3DC6u, 0x6A3E83C4u, 0x6F6DE9C5u, 0x609857C7u, 0x708695C1u, 0x7F732BC3u,
    0x50BB11CDu, 0x5F4EAFCFu, 0x4F506DC9u, 0x40A5D3CBu, 0x10C019D5u, 0x1F35A7D7u,
    0x0F2B65D1u, 0x00DEDBD3u, 0x2F16E1DDu, 0x20E35FDFu, 0x30FD9DD9u, 0x3F0823DBu,
    0x4EEDDA6Eu, 0x4118646Cu, 0x5106A66Au, 0x5EF31868u, 0x713B2266u, 0x7ECE9C64u,
    0x6ED05E62u, 0x6125E060u, 0x31402A7Eu, 0x3EB5947Cu, 0x2EAB567Au, 0x215EE878u,
    0x0E96D276u, 0x01636C74u, 0x117DAE72u, 0x1E881070u, 0x2C6D8E93u, 0x23983091u,
    0x3386F297u, 0x3C734C95u, 0x13BB769Bu, 0x1C4EC899u, 0x0C500A9Fu, 0x03A5B49Du,
    0x53C07E83u, 0x5C35C081u, 0x4C2B0287u, 0x43DEBC85u, 0x6C16868Bu, 0x63E33889u,
    0x73FDFA8Fu, 0x7C08448Du, 0x0DEDBD38u, 0x0218033Au, 0x1206C13Cu, 0x1DF37F3Eu,
    0x323B4530u, 0x3DCEFB32u, 0x2DD03934u, 0x22258736u, 0x72404D28u, 0x7DB5F32Au,
    0x6DAB312Cu, 0x625E8F2Eu, 0x4D96B520u, 0x42630B22u, 0x527DC924u, 0x5D887726u,
    0x37B6F4E2u, 0x38434AE0u, 0x285D88E6u, 0x27A836E4u, 0x08600CEAu, 0x0795B2E8u,
    0x178B70EEu, 0x187ECEECu, 0x481B04F2u, 0x47EEBAF0u, 0x57F078F6u, 0x5805C6F4u,
    0x77CDFCFAu, 0x783842F8u, 0x682680FEu, 0x67D33EFCu, 0x1636C749u, 0x19C3794Bu,
    0x09DDBB4Du, 0x0628054Fu, 0x29E03F41u, 0x26158143u, 0x360B4345u, 0x39FEFD47u,
    0x699B3759u, 0x666E895Bu, 0x76704B5Du, 0x7985F55Fu, 0x564DCF51u, 0x59B87153u,
    0x49A6B355u, 0x46530D57u, 0x74B693B4u, 0x7B432DB6u, 0x6B5DEFB0u, 0x64A851B2u,
    0x4B606BBCu, 0x4495D5BEu, 0x548B17B8u, 0x5B7EA9BAu, 0x0B1B63A4u, 0x04EEDDA6u,
    0x14F01FA0u, 0x1B05A1A2u, 0x34CD9BACu, 0x3B3825AEu, 0x2B26E7A8u, 0x24D359AAu,
    0x5536A01Fu, 0x5AC31E1Du, 0x4ADDDC1Bu, 0x45286219u, 0x6AE05817u, 0x6515E615u,
    0x750B2413u, 0x7AFE9A11u, 0x2A9B500Fu, 0x256EEE0Du, 0x35702C0Bu, 0x3A859209u,
    0x154DA807u, 0x1AB81605u, 0x0AA6D403u, 0x05536A01u,
};
inline uint32_t crcLayerTableStable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLayerTableStable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// PixelLayoutFast: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemPixelLayoutFast { float basis, grow, shrink, minSize, maxSize, out; };
inline float solvePixelLayoutFast(ItemPixelLayoutFast* items, size_t n, float avail, float gap = 0.0f) {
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
