// include/ath/ui/node_sampler_0148.h
// ath engine 41.30-beta -- ui/ui
#pragma once
#include <thread>
#include <cstdint>
#include <utility>
#include <algorithm>
#include <atomic>
#include <cstddef>
#include <new>
#include <cmath>
#include "ath/render/handle_store_0119.h"

namespace ath::ui {

static constexpr const char* kBuild_0148 = "41.30-beta";

// ReplicaDecoderLinear: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ReplicaDecoderLinear {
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

inline uint32_t hashFrameMix(const void* data, size_t n, uint32_t seed = 0x8D024E1Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2389AC3Bu; k = (k << 17) | (k >> 15); k *= 0x36D300ADu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xFCE7F5C0u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2389AC3Bu; t = (t << 17) | (t >> 15); t *= 0x36D300ADu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EntryDecoderLinear: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct EntryDecoderLinear {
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

// HandleTableShared: reflected CRC table for polynomial 0x32C9D5DF.
static const uint32_t kHandleTableShared[256] = {
    0x00000000u, 0x19CA5E13u, 0x3394BC26u, 0x2A5EE235u, 0x02BAD3F3u, 0x1B708DE0u,
    0x312E6FD5u, 0x28E431C6u, 0x0575A7E6u, 0x1CBFF9F5u, 0x36E11BC0u, 0x2F2B45D3u,
    0x07CF7415u, 0x1E052A06u, 0x345BC833u, 0x2D919620u, 0x0AEB4FCCu, 0x132111DFu,
    0x397FF3EAu, 0x20B5ADF9u, 0x08519C3Fu, 0x119BC22Cu, 0x3BC52019u, 0x220F7E0Au,
    0x0F9EE82Au, 0x1654B639u, 0x3C0A540Cu, 0x25C00A1Fu, 0x0D243BD9u, 0x14EE65CAu,
    0x3EB087FFu, 0x277AD9ECu, 0x15D69F98u, 0x0C1CC18Bu, 0x264223BEu, 0x3F887DADu,
    0x176C4C6Bu, 0x0EA61278u, 0x24F8F04Du, 0x3D32AE5Eu, 0x10A3387Eu, 0x0969666Du,
    0x23378458u, 0x3AFDDA4Bu, 0x1219EB8Du, 0x0BD3B59Eu, 0x218D57ABu, 0x384709B8u,
    0x1F3DD054u, 0x06F78E47u, 0x2CA96C72u, 0x35633261u, 0x1D8703A7u, 0x044D5DB4u,
    0x2E13BF81u, 0x37D9E192u, 0x1A4877B2u, 0x038229A1u, 0x29DCCB94u, 0x30169587u,
    0x18F2A441u, 0x0138FA52u, 0x2B661867u, 0x32AC4674u, 0x2BAD3F30u, 0x32676123u,
    0x18398316u, 0x01F3DD05u, 0x2917ECC3u, 0x30DDB2D0u, 0x1A8350E5u, 0x03490EF6u,
    0x2ED898D6u, 0x3712C6C5u, 0x1D4C24F0u, 0x04867AE3u, 0x2C624B25u, 0x35A81536u,
    0x1FF6F703u, 0x063CA910u, 0x214670FCu, 0x388C2EEFu, 0x12D2CCDAu, 0x0B1892C9u,
    0x23FCA30Fu, 0x3A36FD1Cu, 0x10681F29u, 0x09A2413Au, 0x2433D71Au, 0x3DF98909u,
    0x17A76B3Cu, 0x0E6D352Fu, 0x268904E9u, 0x3F435AFAu, 0x151DB8CFu, 0x0CD7E6DCu,
    0x3E7BA0A8u, 0x27B1FEBBu, 0x0DEF1C8Eu, 0x1425429Du, 0x3CC1735Bu, 0x250B2D48u,
    0x0F55CF7Du, 0x169F916Eu, 0x3B0E074Eu, 0x22C4595Du, 0x089ABB68u, 0x1150E57Bu,
    0x39B4D4BDu, 0x207E8AAEu, 0x0A20689Bu, 0x13EA3688u, 0x3490EF64u, 0x2D5AB177u,
    0x07045342u, 0x1ECE0D51u, 0x362A3C97u, 0x2FE06284u, 0x05BE80B1u, 0x1C74DEA2u,
    0x31E54882u, 0x282F1691u, 0x0271F4A4u, 0x1BBBAAB7u, 0x335F9B71u, 0x2A95C562u,
    0x00CB2757u, 0x19017944u, 0x32C9D5DFu, 0x2B038BCCu, 0x015D69F9u, 0x189737EAu,
    0x3073062Cu, 0x29B9583Fu, 0x03E7BA0Au, 0x1A2DE419u, 0x37BC7239u, 0x2E762C2Au,
    0x0428CE1Fu, 0x1DE2900Cu, 0x3506A1CAu, 0x2CCCFFD9u, 0x06921DECu, 0x1F5843FFu,
    0x38229A13u, 0x21E8C400u, 0x0BB62635u, 0x127C7826u, 0x3A9849E0u, 0x235217F3u,
    0x090CF5C6u, 0x10C6ABD5u, 0x3D573DF5u, 0x249D63E6u, 0x0EC381D3u, 0x1709DFC0u,
    0x3FEDEE06u, 0x2627B015u, 0x0C795220u, 0x15B30C33u, 0x271F4A47u, 0x3ED51454u,
    0x148BF661u, 0x0D41A872u, 0x25A599B4u, 0x3C6FC7A7u, 0x16312592u, 0x0FFB7B81u,
    0x226AEDA1u, 0x3BA0B3B2u, 0x11FE5187u, 0x08340F94u, 0x20D03E52u, 0x391A6041u,
    0x13448274u, 0x0A8EDC67u, 0x2DF4058Bu, 0x343E5B98u, 0x1E60B9ADu, 0x07AAE7BEu,
    0x2F4ED678u, 0x3684886Bu, 0x1CDA6A5Eu, 0x0510344Du, 0x2881A26Du, 0x314BFC7Eu,
    0x1B151E4Bu, 0x02DF4058u, 0x2A3B719Eu, 0x33F12F8Du, 0x19AFCDB8u, 0x006593ABu,
    0x1964EAEFu, 0x00AEB4FCu, 0x2AF056C9u, 0x333A08DAu, 0x1BDE391Cu, 0x0214670Fu,
    0x284A853Au, 0x3180DB29u, 0x1C114D09u, 0x05DB131Au, 0x2F85F12Fu, 0x364FAF3Cu,
    0x1EAB9EFAu, 0x0761C0E9u, 0x2D3F22DCu, 0x34F57CCFu, 0x138FA523u, 0x0A45FB30u,
    0x201B1905u, 0x39D14716u, 0x113576D0u, 0x08FF28C3u, 0x22A1CAF6u, 0x3B6B94E5u,
    0x16FA02C5u, 0x0F305CD6u, 0x256EBEE3u, 0x3CA4E0F0u, 0x1440D136u, 0x0D8A8F25u,
    0x27D46D10u, 0x3E1E3303u, 0x0CB27577u, 0x15782B64u, 0x3F26C951u, 0x26EC9742u,
    0x0E08A684u, 0x17C2F897u, 0x3D9C1AA2u, 0x245644B1u, 0x09C7D291u, 0x100D8C82u,
    0x3A536EB7u, 0x239930A4u, 0x0B7D0162u, 0x12B75F71u, 0x38E9BD44u, 0x2123E357u,
    0x06593ABBu, 0x1F9364A8u, 0x35CD869Du, 0x2C07D88Eu, 0x04E3E948u, 0x1D29B75Bu,
    0x3777556Eu, 0x2EBD0B7Du, 0x032C9D5Du, 0x1AE6C34Eu, 0x30B8217Bu, 0x29727F68u,
    0x01964EAEu, 0x185C10BDu, 0x3202F288u, 0x2BC8AC9Bu,
};
inline uint32_t crcHandleTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kHandleTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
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

inline uint32_t hashSpanMix(const void* data, size_t n, uint32_t seed = 0xD85F6977u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7BDAC785u; k = (k << 15) | (k >> 17); k *= 0x873811B7u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xB61DA83Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7BDAC785u; t = (t << 15) | (t >> 17); t *= 0x873811B7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LaneDecoderPacked: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct LaneDecoderPacked {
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

// ChannelLayoutMt: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemChannelLayoutMt { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveChannelLayoutMt(ItemChannelLayoutMt* items, size_t n, float avail, float gap = 4.0f) {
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

// BoneDecoderStable: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct BoneDecoderStable {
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
