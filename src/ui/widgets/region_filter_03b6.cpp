// src/ui/widgets/region_filter_03b6.cpp
// ath engine 41.30-beta -- ui/widgets
#include <string>
#include <cstdint>
#include <functional>
#include <array>
#include <new>

namespace ath::ui {

static constexpr const char* kBuild_03b6 = "41.30-beta";

// TicketLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemTicketLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveTicketLayout(ItemTicketLayout* items, size_t n, float avail, float gap = 4.0f) {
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

// InputDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct InputDecoder {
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

// TileDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct TileDecoder {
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

inline uint32_t hashSlotMix(const void* data, size_t n, uint32_t seed = 0x8A4DFED9u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x65ECFAD3u; k = (k << 16) | (k >> 16); k *= 0x1739D615u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x23F0FF77u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x65ECFAD3u; t = (t << 16) | (t >> 16); t *= 0x1739D615u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// InputTableLocal: reflected CRC table for polynomial 0x27CEFC07.
static const uint32_t kInputTableLocal[256] = {
    0x00000000u, 0x0DDAC689u, 0x1BB58D12u, 0x166F4B9Bu, 0x376B1A24u, 0x3AB1DCADu,
    0x2CDE9736u, 0x210451BFu, 0x214BCC47u, 0x2C910ACEu, 0x3AFE4155u, 0x372487DCu,
    0x1620D663u, 0x1BFA10EAu, 0x0D955B71u, 0x004F9DF8u, 0x0D0A6081u, 0x00D0A608u,
    0x16BFED93u, 0x1B652B1Au, 0x3A617AA5u, 0x37BBBC2Cu, 0x21D4F7B7u, 0x2C0E313Eu,
    0x2C41ACC6u, 0x219B6A4Fu, 0x37F421D4u, 0x3A2EE75Du, 0x1B2AB6E2u, 0x16F0706Bu,
    0x009F3BF0u, 0x0D45FD79u, 0x1A14C102u, 0x17CE078Bu, 0x01A14C10u, 0x0C7B8A99u,
    0x2D7FDB26u, 0x20A51DAFu, 0x36CA5634u, 0x3B1090BDu, 0x3B5F0D45u, 0x3685CBCCu,
    0x20EA8057u, 0x2D3046DEu, 0x0C341761u, 0x01EED1E8u, 0x17819A73u, 0x1A5B5CFAu,
    0x171EA183u, 0x1AC4670Au, 0x0CAB2C91u, 0x0171EA18u, 0x2075BBA7u, 0x2DAF7D2Eu,
    0x3BC036B5u, 0x361AF03Cu, 0x36556DC4u, 0x3B8FAB4Du, 0x2DE0E0D6u, 0x203A265Fu,
    0x013E77E0u, 0x0CE4B169u, 0x1A8BFAF2u, 0x17513C7Bu, 0x34298204u, 0x39F3448Du,
    0x2F9C0F16u, 0x2246C99Fu, 0x03429820u, 0x0E985EA9u, 0x18F71532u, 0x152DD3BBu,
    0x15624E43u, 0x18B888CAu, 0x0ED7C351u, 0x030D05D8u, 0x22095467u, 0x2FD392EEu,
    0x39BCD975u, 0x34661FFCu, 0x3923E285u, 0x34F9240Cu, 0x22966F97u, 0x2F4CA91Eu,
    0x0E48F8A1u, 0x03923E28u, 0x15FD75B3u, 0x1827B33Au, 0x18682EC2u, 0x15B2E84Bu,
    0x03DDA3D0u, 0x0E076559u, 0x2F0334E6u, 0x22D9F26Fu, 0x34B6B9F4u, 0x396C7F7Du,
    0x2E3D4306u, 0x23E7858Fu, 0x3588CE14u, 0x3852089Du, 0x19565922u, 0x148C9FABu,
    0x02E3D430u, 0x0F3912B9u, 0x0F768F41u, 0x02AC49C8u, 0x14C30253u, 0x1919C4DAu,
    0x381D9565u, 0x35C753ECu, 0x23A81877u, 0x2E72DEFEu, 0x23372387u, 0x2EEDE50Eu,
    0x3882AE95u, 0x3558681Cu, 0x145C39A3u, 0x1986FF2Au, 0x0FE9B4B1u, 0x02337238u,
    0x027CEFC0u, 0x0FA62949u, 0x19C962D2u, 0x1413A45Bu, 0x3517F5E4u, 0x38CD336Du,
    0x2EA278F6u, 0x2378BE7Fu, 0x27CEFC07u, 0x2A143A8Eu, 0x3C7B7115u, 0x31A1B79Cu,
    0x10A5E623u, 0x1D7F20AAu, 0x0B106B31u, 0x06CAADB8u, 0x06853040u, 0x0B5FF6C9u,
    0x1D30BD52u, 0x10EA7BDBu, 0x31EE2A64u, 0x3C34ECEDu, 0x2A5BA776u, 0x278161FFu,
    0x2AC49C86u, 0x271E5A0Fu, 0x31711194u, 0x3CABD71Du, 0x1DAF86A2u, 0x1075402Bu,
    0x061A0BB0u, 0x0BC0CD39u, 0x0B8F50C1u, 0x06559648u, 0x103ADDD3u, 0x1DE01B5Au,
    0x3CE44AE5u, 0x313E8C6Cu, 0x2751C7F7u, 0x2A8B017Eu, 0x3DDA3D05u, 0x3000FB8Cu,
    0x266FB017u, 0x2BB5769Eu, 0x0AB12721u, 0x076BE1A8u, 0x1104AA33u, 0x1CDE6CBAu,
    0x1C91F142u, 0x114B37CBu, 0x07247C50u, 0x0AFEBAD9u, 0x2BFAEB66u, 0x26202DEFu,
    0x304F6674u, 0x3D95A0FDu, 0x30D05D84u, 0x3D0A9B0Du, 0x2B65D096u, 0x26BF161Fu,
    0x07BB47A0u, 0x0A618129u, 0x1C0ECAB2u, 0x11D40C3Bu, 0x119B91C3u, 0x1C41574Au,
    0x0A2E1CD1u, 0x07F4DA58u, 0x26F08BE7u, 0x2B2A4D6Eu, 0x3D4506F5u, 0x309FC07Cu,
    0x13E77E03u, 0x1E3DB88Au, 0x0852F311u, 0x05883598u, 0x248C6427u, 0x2956A2AEu,
    0x3F39E935u, 0x32E32FBCu, 0x32ACB244u, 0x3F7674CDu, 0x29193F56u, 0x24C3F9DFu,
    0x05C7A860u, 0x081D6EE9u, 0x1E722572u, 0x13A8E3FBu, 0x1EED1E82u, 0x1337D80Bu,
    0x05589390u, 0x08825519u, 0x298604A6u, 0x245CC22Fu, 0x323389B4u, 0x3FE94F3Du,
    0x3FA6D2C5u, 0x327C144Cu, 0x24135FD7u, 0x29C9995Eu, 0x08CDC8E1u, 0x05170E68u,
    0x137845F3u, 0x1EA2837Au, 0x09F3BF01u, 0x04297988u, 0x12463213u, 0x1F9CF49Au,
    0x3E98A525u, 0x334263ACu, 0x252D2837u, 0x28F7EEBEu, 0x28B87346u, 0x2562B5CFu,
    0x330DFE54u, 0x3ED738DDu, 0x1FD36962u, 0x1209AFEBu, 0x0466E470u, 0x09BC22F9u,
    0x04F9DF80u, 0x09231909u, 0x1F4C5292u, 0x1296941Bu, 0x3392C5A4u, 0x3E48032Du,
    0x282748B6u, 0x25FD8E3Fu, 0x25B213C7u, 0x2868D54Eu, 0x3E079ED5u, 0x33DD585Cu,
    0x12D909E3u, 0x1F03CF6Au, 0x096C84F1u, 0x04B64278u,
};
inline uint32_t crcInputTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kInputTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::ui
