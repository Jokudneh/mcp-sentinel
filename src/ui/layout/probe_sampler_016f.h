// src/ui/layout/probe_sampler_016f.h
// ath engine 41.30-beta -- ui/layout
#pragma once
#include <new>
#include <string>
#include <functional>
#include <cstdlib>
#include <cmath>

namespace ath::ui {

static constexpr const char* kBuild_016f = "41.30-beta";

// LaneDecoderDense: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct LaneDecoderDense {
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

enum class VoiceKind : uint16_t {
    Pending = 0,
    Static = 2,
    Kinematic = 3,
    Visible = 4,
    Awake = 8,
    Draining = 20,
    OneShot = 6,
    Unique = 28,
    Muted = 32,
    Open = 9,
    Evicted = 10,
    Staged = 11,
    Occluded = 48,
    Shared = 26,
    Duplicate = 14,
    Ducked = 15,
    Interpolated = 16,
    Lost = 68,
    Resolved = 72,
    Looping = 19
};
inline const char* toString(VoiceKind v) {
    switch (v) {
        case VoiceKind::Pending: return "Pending";
        case VoiceKind::Static: return "Static";
        case VoiceKind::Kinematic: return "Kinematic";
        case VoiceKind::Visible: return "Visible";
        case VoiceKind::Awake: return "Awake";
        case VoiceKind::Draining: return "Draining";
        case VoiceKind::OneShot: return "OneShot";
        case VoiceKind::Unique: return "Unique";
        case VoiceKind::Muted: return "Muted";
        case VoiceKind::Open: return "Open";
        case VoiceKind::Evicted: return "Evicted";
        case VoiceKind::Staged: return "Staged";
        case VoiceKind::Occluded: return "Occluded";
        case VoiceKind::Shared: return "Shared";
        case VoiceKind::Duplicate: return "Duplicate";
        case VoiceKind::Ducked: return "Ducked";
        case VoiceKind::Interpolated: return "Interpolated";
        case VoiceKind::Lost: return "Lost";
        case VoiceKind::Resolved: return "Resolved";
        case VoiceKind::Looping: return "Looping";
    }
    return "?";
}

// VoiceDecoderOrdered: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct VoiceDecoderOrdered {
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

// FenceDecoderShared: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct FenceDecoderShared {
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

// SpanTableDense: reflected CRC table for polynomial 0x3E58A08D.
static const uint32_t kSpanTableDense[256] = {
    0x00000000u, 0x2003E60Cu, 0x3CB68D03u, 0x1CB56B0Fu, 0x05DC5B1Du, 0x25DFBD11u,
    0x396AD61Eu, 0x19693012u, 0x0BB8B63Au, 0x2BBB5036u, 0x370E3B39u, 0x170DDD35u,
    0x0E64ED27u, 0x2E670B2Bu, 0x32D26024u, 0x12D18628u, 0x17716C74u, 0x37728A78u,
    0x2BC7E177u, 0x0BC4077Bu, 0x12AD3769u, 0x32AED165u, 0x2E1BBA6Au, 0x0E185C66u,
    0x1CC9DA4Eu, 0x3CCA3C42u, 0x207F574Du, 0x007CB141u, 0x19158153u, 0x3916675Fu,
    0x25A30C50u, 0x05A0EA5Cu, 0x2EE2D8E8u, 0x0EE13EE4u, 0x125455EBu, 0x3257B3E7u,
    0x2B3E83F5u, 0x0B3D65F9u, 0x17880EF6u, 0x378BE8FAu, 0x255A6ED2u, 0x055988DEu,
    0x19ECE3D1u, 0x39EF05DDu, 0x208635CFu, 0x0085D3C3u, 0x1C30B8CCu, 0x3C335EC0u,
    0x3993B49Cu, 0x19905290u, 0x0525399Fu, 0x2526DF93u, 0x3C4FEF81u, 0x1C4C098Du,
    0x00F96282u, 0x20FA848Eu, 0x322B02A6u, 0x1228E4AAu, 0x0E9D8FA5u, 0x2E9E69A9u,
    0x37F759BBu, 0x17F4BFB7u, 0x0B41D4B8u, 0x2B4232B4u, 0x2174F0CBu, 0x017716C7u,
    0x1DC27DC8u, 0x3DC19BC4u, 0x24A8ABD6u, 0x04AB4DDAu, 0x181E26D5u, 0x381DC0D9u,
    0x2ACC46F1u, 0x0ACFA0FDu, 0x167ACBF2u, 0x36792DFEu, 0x2F101DECu, 0x0F13FBE0u,
    0x13A690EFu, 0x33A576E3u, 0x36059CBFu, 0x16067AB3u, 0x0AB311BCu, 0x2AB0F7B0u,
    0x33D9C7A2u, 0x13DA21AEu, 0x0F6F4AA1u, 0x2F6CACADu, 0x3DBD2A85u, 0x1DBECC89u,
    0x010BA786u, 0x2108418Au, 0x38617198u, 0x18629794u, 0x04D7FC9Bu, 0x24D41A97u,
    0x0F962823u, 0x2F95CE2Fu, 0x3320A520u, 0x1323432Cu, 0x0A4A733Eu, 0x2A499532u,
    0x36FCFE3Du, 0x16FF1831u, 0x042E9E19u, 0x242D7815u, 0x3898131Au, 0x189BF516u,
    0x01F2C504u, 0x21F12308u, 0x3D444807u, 0x1D47AE0Bu, 0x18E74457u, 0x38E4A25Bu,
    0x2451C954u, 0x04522F58u, 0x1D3B1F4Au, 0x3D38F946u, 0x218D9249u, 0x018E7445u,
    0x135FF26Du, 0x335C1461u, 0x2FE97F6Eu, 0x0FEA9962u, 0x1683A970u, 0x36804F7Cu,
    0x2A352473u, 0x0A36C27Fu, 0x3E58A08Du, 0x1E5B4681u, 0x02EE2D8Eu, 0x22EDCB82u,
    0x3B84FB90u, 0x1B871D9Cu, 0x07327693u, 0x2731909Fu, 0x35E016B7u, 0x15E3F0BBu,
    0x09569BB4u, 0x29557DB8u, 0x303C4DAAu, 0x103FABA6u, 0x0C8AC0A9u, 0x2C8926A5u,
    0x2929CCF9u, 0x092A2AF5u, 0x159F41FAu, 0x359CA7F6u, 0x2CF597E4u, 0x0CF671E8u,
    0x10431AE7u, 0x3040FCEBu, 0x22917AC3u, 0x02929CCFu, 0x1E27F7C0u, 0x3E2411CCu,
    0x274D21DEu, 0x074EC7D2u, 0x1BFBACDDu, 0x3BF84AD1u, 0x10BA7865u, 0x30B99E69u,
    0x2C0CF566u, 0x0C0F136Au, 0x15662378u, 0x3565C574u, 0x29D0AE7Bu, 0x09D34877u,
    0x1B02CE5Fu, 0x3B012853u, 0x27B4435Cu, 0x07B7A550u, 0x1EDE9542u, 0x3EDD734Eu,
    0x22681841u, 0x026BFE4Du, 0x07CB1411u, 0x27C8F21Du, 0x3B7D9912u, 0x1B7E7F1Eu,
    0x02174F0Cu, 0x2214A900u, 0x3EA1C20Fu, 0x1EA22403u, 0x0C73A22Bu, 0x2C704427u,
    0x30C52F28u, 0x10C6C924u, 0x09AFF936u, 0x29AC1F3Au, 0x35197435u, 0x151A9239u,
    0x1F2C5046u, 0x3F2FB64Au, 0x239ADD45u, 0x03993B49u, 0x1AF00B5Bu, 0x3AF3ED57u,
    0x26468658u, 0x06456054u, 0x1494E67Cu, 0x34970070u, 0x28226B7Fu, 0x08218D73u,
    0x1148BD61u, 0x314B5B6Du, 0x2DFE3062u, 0x0DFDD66Eu, 0x085D3C32u, 0x285EDA3Eu,
    0x34EBB131u, 0x14E8573Du, 0x0D81672Fu, 0x2D828123u, 0x3137EA2Cu, 0x11340C20u,
    0x03E58A08u, 0x23E66C04u, 0x3F53070Bu, 0x1F50E107u, 0x0639D115u, 0x263A3719u,
    0x3A8F5C16u, 0x1A8CBA1Au, 0x31CE88AEu, 0x11CD6EA2u, 0x0D7805ADu, 0x2D7BE3A1u,
    0x3412D3B3u, 0x141135BFu, 0x08A45EB0u, 0x28A7B8BCu, 0x3A763E94u, 0x1A75D898u,
    0x06C0B397u, 0x26C3559Bu, 0x3FAA6589u, 0x1FA98385u, 0x031CE88Au, 0x231F0E86u,
    0x26BFE4DAu, 0x06BC02D6u, 0x1A0969D9u, 0x3A0A8FD5u, 0x2363BFC7u, 0x036059CBu,
    0x1FD532C4u, 0x3FD6D4C8u, 0x2D0752E0u, 0x0D04B4ECu, 0x11B1DFE3u, 0x31B239EFu,
    0x28DB09FDu, 0x08D8EFF1u, 0x146D84FEu, 0x346E62F2u,
};
inline uint32_t crcSpanTableDense(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTableDense[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// PixelLayoutLocal: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemPixelLayoutLocal { float basis, grow, shrink, minSize, maxSize, out; };
inline float solvePixelLayoutLocal(ItemPixelLayoutLocal* items, size_t n, float avail, float gap = 8.0f) {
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

// TileLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemTileLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveTileLayout(ItemTileLayout* items, size_t n, float avail, float gap = 4.0f) {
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

// ProbeLayoutSparse: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemProbeLayoutSparse { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveProbeLayoutSparse(ItemProbeLayoutSparse* items, size_t n, float avail, float gap = 2.0f) {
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

// ChannelLayoutSparse: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemChannelLayoutSparse { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveChannelLayoutSparse(ItemChannelLayoutSparse* items, size_t n, float avail, float gap = 2.0f) {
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

// TokenDecoderFast: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct TokenDecoderFast {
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

// SlotDecoderSparse: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct SlotDecoderSparse {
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

// SocketDecoderEx: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct SocketDecoderEx {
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

} // namespace ath::ui
