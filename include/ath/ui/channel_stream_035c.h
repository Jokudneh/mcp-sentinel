// include/ath/ui/channel_stream_035c.h
// ath engine 41.30-beta -- ui/ui
#pragma once
#include <atomic>
#include <condition_variable>
#include <vector>
#include <cstdint>
#include <string>
#include <memory>
#include "ath/render/chunk_reader_014d.h"

namespace ath::ui {

static constexpr const char* kBuild_035c = "41.30-beta";

inline uint32_t hashFrameMixPacked(const void* data, size_t n, uint32_t seed = 0xC362EA31u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE9C7E733u; k = (k << 12) | (k >> 20); k *= 0x469508B5u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x9DEC000Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE9C7E733u; t = (t << 12) | (t >> 20); t *= 0x469508B5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// VoiceLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemVoiceLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveVoiceLayout(ItemVoiceLayout* items, size_t n, float avail, float gap = 4.0f) {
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

// GlyphDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct GlyphDecoder {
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
inline float solveTokenLayout(ItemTokenLayout* items, size_t n, float avail, float gap = 8.0f) {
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

// TicketLayoutLinear: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemTicketLayoutLinear { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveTicketLayoutLinear(ItemTicketLayoutLinear* items, size_t n, float avail, float gap = 8.0f) {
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

// SpanDecoderSparse: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct SpanDecoderSparse {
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

// LayerTableLinear: reflected CRC table for polynomial 0x9596E371.
static const uint32_t kLayerTableLinear[256] = {
    0x00000000u, 0x89AC9078u, 0x3874E613u, 0xB1D8766Bu, 0x70E9CC26u, 0xF9455C5Eu,
    0x489D2A35u, 0xC131BA4Du, 0xE1D3984Cu, 0x687F0834u, 0xD9A77E5Fu, 0x500BEE27u,
    0x913A546Au, 0x1896C412u, 0xA94EB279u, 0x20E22201u, 0xE88AF67Bu, 0x61266603u,
    0xD0FE1068u, 0x59528010u, 0x98633A5Du, 0x11CFAA25u, 0xA017DC4Eu, 0x29BB4C36u,
    0x09596E37u, 0x80F5FE4Fu, 0x312D8824u, 0xB881185Cu, 0x79B0A211u, 0xF01C3269u,
    0x41C44402u, 0xC868D47Au, 0xFA382A15u, 0x7394BA6Du, 0xC24CCC06u, 0x4BE05C7Eu,
    0x8AD1E633u, 0x037D764Bu, 0xB2A50020u, 0x3B099058u, 0x1BEBB259u, 0x92472221u,
    0x239F544Au, 0xAA33C432u, 0x6B027E7Fu, 0xE2AEEE07u, 0x5376986Cu, 0xDADA0814u,
    0x12B2DC6Eu, 0x9B1E4C16u, 0x2AC63A7Du, 0xA36AAA05u, 0x625B1048u, 0xEBF78030u,
    0x5A2FF65Bu, 0xD3836623u, 0xF3614422u, 0x7ACDD45Au, 0xCB15A231u, 0x42B93249u,
    0x83888804u, 0x0A24187Cu, 0xBBFC6E17u, 0x3250FE6Fu, 0xDF5D92C9u, 0x56F102B1u,
    0xE72974DAu, 0x6E85E4A2u, 0xAFB45EEFu, 0x2618CE97u, 0x97C0B8FCu, 0x1E6C2884u,
    0x3E8E0A85u, 0xB7229AFDu, 0x06FAEC96u, 0x8F567CEEu, 0x4E67C6A3u, 0xC7CB56DBu,
    0x761320B0u, 0xFFBFB0C8u, 0x37D764B2u, 0xBE7BF4CAu, 0x0FA382A1u, 0x860F12D9u,
    0x473EA894u, 0xCE9238ECu, 0x7F4A4E87u, 0xF6E6DEFFu, 0xD604FCFEu, 0x5FA86C86u,
    0xEE701AEDu, 0x67DC8A95u, 0xA6ED30D8u, 0x2F41A0A0u, 0x9E99D6CBu, 0x173546B3u,
    0x2565B8DCu, 0xACC928A4u, 0x1D115ECFu, 0x94BDCEB7u, 0x558C74FAu, 0xDC20E482u,
    0x6DF892E9u, 0xE4540291u, 0xC4B62090u, 0x4D1AB0E8u, 0xFCC2C683u, 0x756E56FBu,
    0xB45FECB6u, 0x3DF37CCEu, 0x8C2B0AA5u, 0x05879ADDu, 0xCDEF4EA7u, 0x4443DEDFu,
    0xF59BA8B4u, 0x7C3738CCu, 0xBD068281u, 0x34AA12F9u, 0x85726492u, 0x0CDEF4EAu,
    0x2C3CD6EBu, 0xA5904693u, 0x144830F8u, 0x9DE4A080u, 0x5CD51ACDu, 0xD5798AB5u,
    0x64A1FCDEu, 0xED0D6CA6u, 0x9596E371u, 0x1C3A7309u, 0xADE20562u, 0x244E951Au,
    0xE57F2F57u, 0x6CD3BF2Fu, 0xDD0BC944u, 0x54A7593Cu, 0x74457B3Du, 0xFDE9EB45u,
    0x4C319D2Eu, 0xC59D0D56u, 0x04ACB71Bu, 0x8D002763u, 0x3CD85108u, 0xB574C170u,
    0x7D1C150Au, 0xF4B08572u, 0x4568F319u, 0xCCC46361u, 0x0DF5D92Cu, 0x84594954u,
    0x35813F3Fu, 0xBC2DAF47u, 0x9CCF8D46u, 0x15631D3Eu, 0xA4BB6B55u, 0x2D17FB2Du,
    0xEC264160u, 0x658AD118u, 0xD452A773u, 0x5DFE370Bu, 0x6FAEC964u, 0xE602591Cu,
    0x57DA2F77u, 0xDE76BF0Fu, 0x1F470542u, 0x96EB953Au, 0x2733E351u, 0xAE9F7329u,
    0x8E7D5128u, 0x07D1C150u, 0xB609B73Bu, 0x3FA52743u, 0xFE949D0Eu, 0x77380D76u,
    0xC6E07B1Du, 0x4F4CEB65u, 0x87243F1Fu, 0x0E88AF67u, 0xBF50D90Cu, 0x36FC4974u,
    0xF7CDF339u, 0x7E616341u, 0xCFB9152Au, 0x46158552u, 0x66F7A753u, 0xEF5B372Bu,
    0x5E834140u, 0xD72FD138u, 0x161E6B75u, 0x9FB2FB0Du, 0x2E6A8D66u, 0xA7C61D1Eu,
    0x4ACB71B8u, 0xC367E1C0u, 0x72BF97ABu, 0xFB1307D3u, 0x3A22BD9Eu, 0xB38E2DE6u,
    0x02565B8Du, 0x8BFACBF5u, 0xAB18E9F4u, 0x22B4798Cu, 0x936C0FE7u, 0x1AC09F9Fu,
    0xDBF125D2u, 0x525DB5AAu, 0xE385C3C1u, 0x6A2953B9u, 0xA24187C3u, 0x2BED17BBu,
    0x9A3561D0u, 0x1399F1A8u, 0xD2A84BE5u, 0x5B04DB9Du, 0xEADCADF6u, 0x63703D8Eu,
    0x43921F8Fu, 0xCA3E8FF7u, 0x7BE6F99Cu, 0xF24A69E4u, 0x337BD3A9u, 0xBAD743D1u,
    0x0B0F35BAu, 0x82A3A5C2u, 0xB0F35BADu, 0x395FCBD5u, 0x8887BDBEu, 0x012B2DC6u,
    0xC01A978Bu, 0x49B607F3u, 0xF86E7198u, 0x71C2E1E0u, 0x5120C3E1u, 0xD88C5399u,
    0x695425F2u, 0xE0F8B58Au, 0x21C90FC7u, 0xA8659FBFu, 0x19BDE9D4u, 0x901179ACu,
    0x5879ADD6u, 0xD1D53DAEu, 0x600D4BC5u, 0xE9A1DBBDu, 0x289061F0u, 0xA13CF188u,
    0x10E487E3u, 0x9948179Bu, 0xB9AA359Au, 0x3006A5E2u, 0x81DED389u, 0x087243F1u,
    0xC943F9BCu, 0x40EF69C4u, 0xF1371FAFu, 0x789B8FD7u,
};
inline uint32_t crcLayerTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLayerTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ChannelDecoderLocal: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ChannelDecoderLocal {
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

// PacketDecoderFast: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct PacketDecoderFast {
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

// BucketDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct BucketDecoder {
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

// BoneLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBoneLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBoneLayout(ItemBoneLayout* items, size_t n, float avail, float gap = 4.0f) {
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

// FrameDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct FrameDecoder {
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

// ReplicaLayoutLite: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemReplicaLayoutLite { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveReplicaLayoutLite(ItemReplicaLayoutLite* items, size_t n, float avail, float gap = 4.0f) {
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

// AnchorDecoderFast: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct AnchorDecoderFast {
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

// BucketTable: reflected CRC table for polynomial 0x7356220F.
static const uint32_t kBucketTable[256] = {
    0x00000000u, 0x24556D48u, 0x48AADA90u, 0x6CFFB7D8u, 0x77F9F13Fu, 0x53AC9C77u,
    0x3F532BAFu, 0x1B0646E7u, 0x095FA661u, 0x2D0ACB29u, 0x41F57CF1u, 0x65A011B9u,
    0x7EA6575Eu, 0x5AF33A16u, 0x360C8DCEu, 0x1259E086u, 0x12BF4CC2u, 0x36EA218Au,
    0x5A159652u, 0x7E40FB1Au, 0x6546BDFDu, 0x4113D0B5u, 0x2DEC676Du, 0x09B90A25u,
    0x1BE0EAA3u, 0x3FB587EBu, 0x534A3033u, 0x771F5D7Bu, 0x6C191B9Cu, 0x484C76D4u,
    0x24B3C10Cu, 0x00E6AC44u, 0x257E9984u, 0x012BF4CCu, 0x6DD44314u, 0x49812E5Cu,
    0x528768BBu, 0x76D205F3u, 0x1A2DB22Bu, 0x3E78DF63u, 0x2C213FE5u, 0x087452ADu,
    0x648BE575u, 0x40DE883Du, 0x5BD8CEDAu, 0x7F8DA392u, 0x1372144Au, 0x37277902u,
    0x37C1D546u, 0x1394B80Eu, 0x7F6B0FD6u, 0x5B3E629Eu, 0x40382479u, 0x646D4931u,
    0x0892FEE9u, 0x2CC793A1u, 0x3E9E7327u, 0x1ACB1E6Fu, 0x7634A9B7u, 0x5261C4FFu,
    0x49678218u, 0x6D32EF50u, 0x01CD5888u, 0x259835C0u, 0x4AFD3308u, 0x6EA85E40u,
    0x0257E998u, 0x260284D0u, 0x3D04C237u, 0x1951AF7Fu, 0x75AE18A7u, 0x51FB75EFu,
    0x43A29569u, 0x67F7F821u, 0x0B084FF9u, 0x2F5D22B1u, 0x345B6456u, 0x100E091Eu,
    0x7CF1BEC6u, 0x58A4D38Eu, 0x58427FCAu, 0x7C171282u, 0x10E8A55Au, 0x34BDC812u,
    0x2FBB8EF5u, 0x0BEEE3BDu, 0x67115465u, 0x4344392Du, 0x511DD9ABu, 0x7548B4E3u,
    0x19B7033Bu, 0x3DE26E73u, 0x26E42894u, 0x02B145DCu, 0x6E4EF204u, 0x4A1B9F4Cu,
    0x6F83AA8Cu, 0x4BD6C7C4u, 0x2729701Cu, 0x037C1D54u, 0x187A5BB3u, 0x3C2F36FBu,
    0x50D08123u, 0x7485EC6Bu, 0x66DC0CEDu, 0x428961A5u, 0x2E76D67Du, 0x0A23BB35u,
    0x1125FDD2u, 0x3570909Au, 0x598F2742u, 0x7DDA4A0Au, 0x7D3CE64Eu, 0x59698B06u,
    0x35963CDEu, 0x11C35196u, 0x0AC51771u, 0x2E907A39u, 0x426FCDE1u, 0x663AA0A9u,
    0x7463402Fu, 0x50362D67u, 0x3CC99ABFu, 0x189CF7F7u, 0x039AB110u, 0x27CFDC58u,
    0x4B306B80u, 0x6F6506C8u, 0x7356220Fu, 0x57034F47u, 0x3BFCF89Fu, 0x1FA995D7u,
    0x04AFD330u, 0x20FABE78u, 0x4C0509A0u, 0x685064E8u, 0x7A09846Eu, 0x5E5CE926u,
    0x32A35EFEu, 0x16F633B6u, 0x0DF07551u, 0x29A51819u, 0x455AAFC1u, 0x610FC289u,
    0x61E96ECDu, 0x45BC0385u, 0x2943B45Du, 0x0D16D915u, 0x16109FF2u, 0x3245F2BAu,
    0x5EBA4562u, 0x7AEF282Au, 0x68B6C8ACu, 0x4CE3A5E4u, 0x201C123Cu, 0x04497F74u,
    0x1F4F3993u, 0x3B1A54DBu, 0x57E5E303u, 0x73B08E4Bu, 0x5628BB8Bu, 0x727DD6C3u,
    0x1E82611Bu, 0x3AD70C53u, 0x21D14AB4u, 0x058427FCu, 0x697B9024u, 0x4D2EFD6Cu,
    0x5F771DEAu, 0x7B2270A2u, 0x17DDC77Au, 0x3388AA32u, 0x288EECD5u, 0x0CDB819Du,
    0x60243645u, 0x44715B0Du, 0x4497F749u, 0x60C29A01u, 0x0C3D2DD9u, 0x28684091u,
    0x336E0676u, 0x173B6B3Eu, 0x7BC4DCE6u, 0x5F91B1AEu, 0x4DC85128u, 0x699D3C60u,
    0x05628BB8u, 0x2137E6F0u, 0x3A31A017u, 0x1E64CD5Fu, 0x729B7A87u, 0x56CE17CFu,
    0x39AB1107u, 0x1DFE7C4Fu, 0x7101CB97u, 0x5554A6DFu, 0x4E52E038u, 0x6A078D70u,
    0x06F83AA8u, 0x22AD57E0u, 0x30F4B766u, 0x14A1DA2Eu, 0x785E6DF6u, 0x5C0B00BEu,
    0x470D4659u, 0x63582B11u, 0x0FA79CC9u, 0x2BF2F181u, 0x2B145DC5u, 0x0F41308Du,
    0x63BE8755u, 0x47EBEA1Du, 0x5CEDACFAu, 0x78B8C1B2u, 0x1447766Au, 0x30121B22u,
    0x224BFBA4u, 0x061E96ECu, 0x6AE12134u, 0x4EB44C7Cu, 0x55B20A9Bu, 0x71E767D3u,
    0x1D18D00Bu, 0x394DBD43u, 0x1CD58883u, 0x3880E5CBu, 0x547F5213u, 0x702A3F5Bu,
    0x6B2C79BCu, 0x4F7914F4u, 0x2386A32Cu, 0x07D3CE64u, 0x158A2EE2u, 0x31DF43AAu,
    0x5D20F472u, 0x7975993Au, 0x6273DFDDu, 0x4626B295u, 0x2AD9054Du, 0x0E8C6805u,
    0x0E6AC441u, 0x2A3FA909u, 0x46C01ED1u, 0x62957399u, 0x7993357Eu, 0x5DC65836u,
    0x3139EFEEu, 0x156C82A6u, 0x07356220u, 0x23600F68u, 0x4F9FB8B0u, 0x6BCAD5F8u,
    0x70CC931Fu, 0x5499FE57u, 0x3866498Fu, 0x1C3324C7u,
};
inline uint32_t crcBucketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBucketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TicketDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct TicketDecoder {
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

} // namespace ath::ui
