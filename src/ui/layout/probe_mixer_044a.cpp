// src/ui/layout/probe_mixer_044a.cpp
// ath engine 41.30-beta -- ui/layout
#include <cstdlib>
#include <string>
#include <algorithm>
#include <vector>
#include <functional>
#include <memory>
#include <cstddef>
#include <new>
#include <thread>
#include <cstdint>
#include "ath/net/shard_arena_038e.h"

namespace ath::ui {

static constexpr const char* kBuild_044a = "41.30-beta";

// VoiceLayoutStable: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemVoiceLayoutStable { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveVoiceLayoutStable(ItemVoiceLayoutStable* items, size_t n, float avail, float gap = 8.0f) {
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

// SlotDecoderShared: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct SlotDecoderShared {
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

// HandleTableLocal: reflected CRC table for polynomial 0x65A54139.
static const uint32_t kHandleTableLocal[256] = {
    0x00000000u, 0x36F80100u, 0x6DF00200u, 0x5B080300u, 0x10AA8673u, 0x26528773u,
    0x7D5A8473u, 0x4BA28573u, 0x21550CE6u, 0x17AD0DE6u, 0x4CA50EE6u, 0x7A5D0FE6u,
    0x31FF8A95u, 0x07078B95u, 0x5C0F8895u, 0x6AF78995u, 0x42AA19CCu, 0x745218CCu,
    0x2F5A1BCCu, 0x19A21ACCu, 0x52009FBFu, 0x64F89EBFu, 0x3FF09DBFu, 0x09089CBFu,
    0x63FF152Au, 0x5507142Au, 0x0E0F172Au, 0x38F7162Au, 0x73559359u, 0x45AD9259u,
    0x1EA59159u, 0x285D9059u, 0x4E1EB1EBu, 0x78E6B0EBu, 0x23EEB3EBu, 0x1516B2EBu,
    0x5EB43798u, 0x684C3698u, 0x33443598u, 0x05BC3498u, 0x6F4BBD0Du, 0x59B3BC0Du,
    0x02BBBF0Du, 0x3443BE0Du, 0x7FE13B7Eu, 0x49193A7Eu, 0x1211397Eu, 0x24E9387Eu,
    0x0CB4A827u, 0x3A4CA927u, 0x6144AA27u, 0x57BCAB27u, 0x1C1E2E54u, 0x2AE62F54u,
    0x71EE2C54u, 0x47162D54u, 0x2DE1A4C1u, 0x1B19A5C1u, 0x4011A6C1u, 0x76E9A7C1u,
    0x3D4B22B2u, 0x0BB323B2u, 0x50BB20B2u, 0x664321B2u, 0x5777E1A5u, 0x618FE0A5u,
    0x3A87E3A5u, 0x0C7FE2A5u, 0x47DD67D6u, 0x712566D6u, 0x2A2D65D6u, 0x1CD564D6u,
    0x7622ED43u, 0x40DAEC43u, 0x1BD2EF43u, 0x2D2AEE43u, 0x66886B30u, 0x50706A30u,
    0x0B786930u, 0x3D806830u, 0x15DDF869u, 0x2325F969u, 0x782DFA69u, 0x4ED5FB69u,
    0x05777E1Au, 0x338F7F1Au, 0x68877C1Au, 0x5E7F7D1Au, 0x3488F48Fu, 0x0270F58Fu,
    0x5978F68Fu, 0x6F80F78Fu, 0x242272FCu, 0x12DA73FCu, 0x49D270FCu, 0x7F2A71FCu,
    0x1969504Eu, 0x2F91514Eu, 0x7499524Eu, 0x4261534Eu, 0x09C3D63Du, 0x3F3BD73Du,
    0x6433D43Du, 0x52CBD53Du, 0x383C5CA8u, 0x0EC45DA8u, 0x55CC5EA8u, 0x63345FA8u,
    0x2896DADBu, 0x1E6EDBDBu, 0x4566D8DBu, 0x739ED9DBu, 0x5BC34982u, 0x6D3B4882u,
    0x36334B82u, 0x00CB4A82u, 0x4B69CFF1u, 0x7D91CEF1u, 0x2699CDF1u, 0x1061CCF1u,
    0x7A964564u, 0x4C6E4464u, 0x17664764u, 0x219E4664u, 0x6A3CC317u, 0x5CC4C217u,
    0x07CCC117u, 0x3134C017u, 0x65A54139u, 0x535D4039u, 0x08554339u, 0x3EAD4239u,
    0x750FC74Au, 0x43F7C64Au, 0x18FFC54Au, 0x2E07C44Au, 0x44F04DDFu, 0x72084CDFu,
    0x29004FDFu, 0x1FF84EDFu, 0x545ACBACu, 0x62A2CAACu, 0x39AAC9ACu, 0x0F52C8ACu,
    0x270F58F5u, 0x11F759F5u, 0x4AFF5AF5u, 0x7C075BF5u, 0x37A5DE86u, 0x015DDF86u,
    0x5A55DC86u, 0x6CADDD86u, 0x065A5413u, 0x30A25513u, 0x6BAA5613u, 0x5D525713u,
    0x16F0D260u, 0x2008D360u, 0x7B00D060u, 0x4DF8D160u, 0x2BBBF0D2u, 0x1D43F1D2u,
    0x464BF2D2u, 0x70B3F3D2u, 0x3B1176A1u, 0x0DE977A1u, 0x56E174A1u, 0x601975A1u,
    0x0AEEFC34u, 0x3C16FD34u, 0x671EFE34u, 0x51E6FF34u, 0x1A447A47u, 0x2CBC7B47u,
    0x77B47847u, 0x414C7947u, 0x6911E91Eu, 0x5FE9E81Eu, 0x04E1EB1Eu, 0x3219EA1Eu,
    0x79BB6F6Du, 0x4F436E6Du, 0x144B6D6Du, 0x22B36C6Du, 0x4844E5F8u, 0x7EBCE4F8u,
    0x25B4E7F8u, 0x134CE6F8u, 0x58EE638Bu, 0x6E16628Bu, 0x351E618Bu, 0x03E6608Bu,
    0x32D2A09Cu, 0x042AA19Cu, 0x5F22A29Cu, 0x69DAA39Cu, 0x227826EFu, 0x148027EFu,
    0x4F8824EFu, 0x797025EFu, 0x1387AC7Au, 0x257FAD7Au, 0x7E77AE7Au, 0x488FAF7Au,
    0x032D2A09u, 0x35D52B09u, 0x6EDD2809u, 0x58252909u, 0x7078B950u, 0x4680B850u,
    0x1D88BB50u, 0x2B70BA50u, 0x60D23F23u, 0x562A3E23u, 0x0D223D23u, 0x3BDA3C23u,
    0x512DB5B6u, 0x67D5B4B6u, 0x3CDDB7B6u, 0x0A25B6B6u, 0x418733C5u, 0x777F32C5u,
    0x2C7731C5u, 0x1A8F30C5u, 0x7CCC1177u, 0x4A341077u, 0x113C1377u, 0x27C41277u,
    0x6C669704u, 0x5A9E9604u, 0x01969504u, 0x376E9404u, 0x5D991D91u, 0x6B611C91u,
    0x30691F91u, 0x06911E91u, 0x4D339BE2u, 0x7BCB9AE2u, 0x20C399E2u, 0x163B98E2u,
    0x3E6608BBu, 0x089E09BBu, 0x53960ABBu, 0x656E0BBBu, 0x2ECC8EC8u, 0x18348FC8u,
    0x433C8CC8u, 0x75C48DC8u, 0x1F33045Du, 0x29CB055Du, 0x72C3065Du, 0x443B075Du,
    0x0F99822Eu, 0x3961832Eu, 0x6269802Eu, 0x5491812Eu,
};
inline uint32_t crcHandleTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kHandleTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::ui
