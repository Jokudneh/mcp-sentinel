// src/ui/text/packet_table_0231.inl
// ath engine 41.30-beta -- ui/text
#include <utility>
#include <new>
#include <thread>
#include <functional>
#include <cstdlib>
#include <atomic>
#include <algorithm>

namespace ath::ui {

static constexpr const char* kBuild_0231 = "41.30-beta";

// ChunkLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemChunkLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveChunkLayout(ItemChunkLayout* items, size_t n, float avail, float gap = 4.0f) {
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

// ChannelTableShared: reflected CRC table for polynomial 0x10ACBB83.
static const uint32_t kChannelTableShared[256] = {
    0x00000000u, 0x1B865113u, 0x1655D521u, 0x0DD38432u, 0x0DF2DD45u, 0x16748C56u,
    0x1BA70864u, 0x00215977u, 0x1BE5BA8Au, 0x0063EB99u, 0x0DB06FABu, 0x16363EB8u,
    0x161767CFu, 0x0D9136DCu, 0x0042B2EEu, 0x1BC4E3FDu, 0x16920213u, 0x0D145300u,
    0x00C7D732u, 0x1B418621u, 0x1B60DF56u, 0x00E68E45u, 0x0D350A77u, 0x16B35B64u,
    0x0D77B899u, 0x16F1E98Au, 0x1B226DB8u, 0x00A43CABu, 0x008565DCu, 0x1B0334CFu,
    0x16D0B0FDu, 0x0D56E1EEu, 0x0C7D7321u, 0x17FB2232u, 0x1A28A600u, 0x01AEF713u,
    0x018FAE64u, 0x1A09FF77u, 0x17DA7B45u, 0x0C5C2A56u, 0x1798C9ABu, 0x0C1E98B8u,
    0x01CD1C8Au, 0x1A4B4D99u, 0x1A6A14EEu, 0x01EC45FDu, 0x0C3FC1CFu, 0x17B990DCu,
    0x1AEF7132u, 0x01692021u, 0x0CBAA413u, 0x173CF500u, 0x171DAC77u, 0x0C9BFD64u,
    0x01487956u, 0x1ACE2845u, 0x010ACBB8u, 0x1A8C9AABu, 0x175F1E99u, 0x0CD94F8Au,
    0x0CF816FDu, 0x177E47EEu, 0x1AADC3DCu, 0x012B92CFu, 0x18FAE642u, 0x037CB751u,
    0x0EAF3363u, 0x15296270u, 0x15083B07u, 0x0E8E6A14u, 0x035DEE26u, 0x18DBBF35u,
    0x031F5CC8u, 0x18990DDBu, 0x154A89E9u, 0x0ECCD8FAu, 0x0EED818Du, 0x156BD09Eu,
    0x18B854ACu, 0x033E05BFu, 0x0E68E451u, 0x15EEB542u, 0x183D3170u, 0x03BB6063u,
    0x039A3914u, 0x181C6807u, 0x15CFEC35u, 0x0E49BD26u, 0x158D5EDBu, 0x0E0B0FC8u,
    0x03D88BFAu, 0x185EDAE9u, 0x187F839Eu, 0x03F9D28Du, 0x0E2A56BFu, 0x15AC07ACu,
    0x14879563u, 0x0F01C470u, 0x02D24042u, 0x19541151u, 0x19754826u, 0x02F31935u,
    0x0F209D07u, 0x14A6CC14u, 0x0F622FE9u, 0x14E47EFAu, 0x1937FAC8u, 0x02B1ABDBu,
    0x0290F2ACu, 0x1916A3BFu, 0x14C5278Du, 0x0F43769Eu, 0x02159770u, 0x1993C663u,
    0x14404251u, 0x0FC61342u, 0x0FE74A35u, 0x14611B26u, 0x19B29F14u, 0x0234CE07u,
    0x19F02DFAu, 0x02767CE9u, 0x0FA5F8DBu, 0x1423A9C8u, 0x1402F0BFu, 0x0F84A1ACu,
    0x0257259Eu, 0x19D1748Du, 0x10ACBB83u, 0x0B2AEA90u, 0x06F96EA2u, 0x1D7F3FB1u,
    0x1D5E66C6u, 0x06D837D5u, 0x0B0BB3E7u, 0x108DE2F4u, 0x0B490109u, 0x10CF501Au,
    0x1D1CD428u, 0x069A853Bu, 0x06BBDC4Cu, 0x1D3D8D5Fu, 0x10EE096Du, 0x0B68587Eu,
    0x063EB990u, 0x1DB8E883u, 0x106B6CB1u, 0x0BED3DA2u, 0x0BCC64D5u, 0x104A35C6u,
    0x1D99B1F4u, 0x061FE0E7u, 0x1DDB031Au, 0x065D5209u, 0x0B8ED63Bu, 0x10088728u,
    0x1029DE5Fu, 0x0BAF8F4Cu, 0x067C0B7Eu, 0x1DFA5A6Du, 0x1CD1C8A2u, 0x075799B1u,
    0x0A841D83u, 0x11024C90u, 0x112315E7u, 0x0AA544F4u, 0x0776C0C6u, 0x1CF091D5u,
    0x07347228u, 0x1CB2233Bu, 0x1161A709u, 0x0AE7F61Au, 0x0AC6AF6Du, 0x1140FE7Eu,
    0x1C937A4Cu, 0x07152B5Fu, 0x0A43CAB1u, 0x11C59BA2u, 0x1C161F90u, 0x07904E83u,
    0x07B117F4u, 0x1C3746E7u, 0x11E4C2D5u, 0x0A6293C6u, 0x11A6703Bu, 0x0A202128u,
    0x07F3A51Au, 0x1C75F409u, 0x1C54AD7Eu, 0x07D2FC6Du, 0x0A01785Fu, 0x1187294Cu,
    0x08565DC1u, 0x13D00CD2u, 0x1E0388E0u, 0x0585D9F3u, 0x05A48084u, 0x1E22D197u,
    0x13F155A5u, 0x087704B6u, 0x13B3E74Bu, 0x0835B658u, 0x05E6326Au, 0x1E606379u,
    0x1E413A0Eu, 0x05C76B1Du, 0x0814EF2Fu, 0x1392BE3Cu, 0x1EC45FD2u, 0x05420EC1u,
    0x08918AF3u, 0x1317DBE0u, 0x13368297u, 0x08B0D384u, 0x056357B6u, 0x1EE506A5u,
    0x0521E558u, 0x1EA7B44Bu, 0x13743079u, 0x08F2616Au, 0x08D3381Du, 0x1355690Eu,
    0x1E86ED3Cu, 0x0500BC2Fu, 0x042B2EE0u, 0x1FAD7FF3u, 0x127EFBC1u, 0x09F8AAD2u,
    0x09D9F3A5u, 0x125FA2B6u, 0x1F8C2684u, 0x040A7797u, 0x1FCE946Au, 0x0448C579u,
    0x099B414Bu, 0x121D1058u, 0x123C492Fu, 0x09BA183Cu, 0x04699C0Eu, 0x1FEFCD1Du,
    0x12B92CF3u, 0x093F7DE0u, 0x04ECF9D2u, 0x1F6AA8C1u, 0x1F4BF1B6u, 0x04CDA0A5u,
    0x091E2497u, 0x12987584u, 0x095C9679u, 0x12DAC76Au, 0x1F094358u, 0x048F124Bu,
    0x04AE4B3Cu, 0x1F281A2Fu, 0x12FB9E1Du, 0x097DCF0Eu,
};
inline uint32_t crcChannelTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChannelTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// GlyphLayoutFast: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemGlyphLayoutFast { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveGlyphLayoutFast(ItemGlyphLayoutFast* items, size_t n, float avail, float gap = 8.0f) {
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

// SpanLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemSpanLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveSpanLayout(ItemSpanLayout* items, size_t n, float avail, float gap = 4.0f) {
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

// TokenLayoutLinear: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemTokenLayoutLinear { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveTokenLayoutLinear(ItemTokenLayoutLinear* items, size_t n, float avail, float gap = 2.0f) {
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

// TokenDecoderMt: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct TokenDecoderMt {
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

// EntryLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemEntryLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveEntryLayout(ItemEntryLayout* items, size_t n, float avail, float gap = 8.0f) {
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

// RegionDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct RegionDecoder {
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

inline uint32_t hashProbeMixDense(const void* data, size_t n, uint32_t seed = 0x80CB70D5u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6276CFB3u; k = (k << 13) | (k >> 19); k *= 0xC8198295u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xB79CDB76u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6276CFB3u; t = (t << 13) | (t >> 19); t *= 0xC8198295u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SlotLayoutStable: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemSlotLayoutStable { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveSlotLayoutStable(ItemSlotLayoutStable* items, size_t n, float avail, float gap = 8.0f) {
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

// PacketDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct PacketDecoder {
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

// PacketLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemPacketLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solvePacketLayout(ItemPacketLayout* items, size_t n, float avail, float gap = 0.0f) {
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

// IslandVec: 3-component vector helpers.
struct IslandVec { float x, y, z; };
inline IslandVec operator+(IslandVec a, IslandVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVec operator-(IslandVec a, IslandVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVec operator*(IslandVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVec a, IslandVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVec cross(IslandVec a, IslandVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVec a) { return std::sqrt(dot(a, a)); }
inline IslandVec normalize(IslandVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : IslandVec{0, 0, 0}; }
inline IslandVec lerp(IslandVec a, IslandVec b, float t) { return a + (b - a) * t; }

// BucketLayoutFast: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBucketLayoutFast { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBucketLayoutFast(ItemBucketLayoutFast* items, size_t n, float avail, float gap = 8.0f) {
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

inline uint32_t hashNodeMixDense(const void* data, size_t n, uint32_t seed = 0x399C11ACu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA44288D3u; k = (k << 17) | (k >> 15); k *= 0xA7FC73B1u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xB1A607D5u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA44288D3u; t = (t << 17) | (t >> 15); t *= 0xA7FC73B1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BoneVecSparse: 3-component vector helpers.
struct BoneVecSparse { float x, y, z; };
inline BoneVecSparse operator+(BoneVecSparse a, BoneVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVecSparse operator-(BoneVecSparse a, BoneVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVecSparse operator*(BoneVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVecSparse a, BoneVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVecSparse cross(BoneVecSparse a, BoneVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVecSparse a) { return std::sqrt(dot(a, a)); }
inline BoneVecSparse normalize(BoneVecSparse a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : BoneVecSparse{0, 0, 0}; }
inline BoneVecSparse lerp(BoneVecSparse a, BoneVecSparse b, float t) { return a + (b - a) * t; }

// BatchDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct BatchDecoder {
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

// ChannelDecoderSparse: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ChannelDecoderSparse {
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

enum class EpochKind : uint16_t {
    Dynamic = 0,
    Occluded = 1,
    Draining = 8,
    Acked = 3,
    Sleeping = 16,
    Predicted = 5,
    Trigger = 24,
    Closed = 14,
    Clean = 9,
    OneShot = 10,
    Retired = 11,
    Stalled = 12,
    Interpolated = 13,
    Idle = 26,
    Looping = 15,
    Sensor = 30,
    Ready = 32,
    Visible = 34,
    Locked = 72,
    Faded = 19,
    Ordered = 80,
    Sequenced = 84,
    Evicted = 22,
    Authoritative = 23,
    Muted = 25,
    Kinematic = 27,
    Ducked = 104,
    Late = 54,
    Lost = 28,
    Resolved = 29,
    None = 60,
    Duplicate = 124,
    Shared = 33,
    Static = 35,
    Dirty = 136
};
inline const char* toString(EpochKind v) {
    switch (v) {
        case EpochKind::Dynamic: return "Dynamic";
        case EpochKind::Occluded: return "Occluded";
        case EpochKind::Draining: return "Draining";
        case EpochKind::Acked: return "Acked";
        case EpochKind::Sleeping: return "Sleeping";
        case EpochKind::Predicted: return "Predicted";
        case EpochKind::Trigger: return "Trigger";
        case EpochKind::Closed: return "Closed";
        case EpochKind::Clean: return "Clean";
        case EpochKind::OneShot: return "OneShot";
        case EpochKind::Retired: return "Retired";
        case EpochKind::Stalled: return "Stalled";
        case EpochKind::Interpolated: return "Interpolated";
        case EpochKind::Idle: return "Idle";
        case EpochKind::Looping: return "Looping";
        case EpochKind::Sensor: return "Sensor";
        case EpochKind::Ready: return "Ready";
        case EpochKind::Visible: return "Visible";
        case EpochKind::Locked: return "Locked";
        case EpochKind::Faded: return "Faded";
        case EpochKind::Ordered: return "Ordered";
        case EpochKind::Sequenced: return "Sequenced";
        case EpochKind::Evicted: return "Evicted";
        case EpochKind::Authoritative: return "Authoritative";
        case EpochKind::Muted: return "Muted";
        case EpochKind::Kinematic: return "Kinematic";
        case EpochKind::Ducked: return "Ducked";
        case EpochKind::Late: return "Late";
        case EpochKind::Lost: return "Lost";
        case EpochKind::Resolved: return "Resolved";
        case EpochKind::None: return "None";
        case EpochKind::Duplicate: return "Duplicate";
        case EpochKind::Shared: return "Shared";
        case EpochKind::Static: return "Static";
        case EpochKind::Dirty: return "Dirty";
    }
    return "?";
}

enum class ReplicaModeSparse : uint16_t {
    Locked = 0,
    Kinematic = 1,
    Open = 2,
    Dirty = 6,
    Static = 4,
    Closed = 5,
    Visible = 24,
    Sensor = 7,
    Clean = 16,
    Interpolated = 18,
    Awake = 10,
    Lost = 11,
    Duplicate = 25,
    Sleeping = 26,
    Corrected = 28,
    Pending = 15,
    Evicted = 64,
    Queued = 34,
    Unique = 36,
    Draining = 76,
    Active = 20,
    Shared = 21,
    Stalled = 22,
    Unreliable = 23,
    Idle = 27,
    Trigger = 100,
    Ordered = 29,
    Acked = 30,
    Culled = 31,
    Faded = 32,
    Late = 60,
    Occluded = 124,
    Predicted = 33,
    Resolved = 66,
    Muted = 136,
    Retired = 140,
    Authoritative = 37,
    Ducked = 38,
    Dynamic = 77
};
inline const char* toString(ReplicaModeSparse v) {
    switch (v) {
        case ReplicaModeSparse::Locked: return "Locked";
        case ReplicaModeSparse::Kinematic: return "Kinematic";
        case ReplicaModeSparse::Open: return "Open";
        case ReplicaModeSparse::Dirty: return "Dirty";
        case ReplicaModeSparse::Static: return "Static";
        case ReplicaModeSparse::Closed: return "Closed";
        case ReplicaModeSparse::Visible: return "Visible";
        case ReplicaModeSparse::Sensor: return "Sensor";
        case ReplicaModeSparse::Clean: return "Clean";
        case ReplicaModeSparse::Interpolated: return "Interpolated";
        case ReplicaModeSparse::Awake: return "Awake";
        case ReplicaModeSparse::Lost: return "Lost";
        case ReplicaModeSparse::Duplicate: return "Duplicate";
        case ReplicaModeSparse::Sleeping: return "Sleeping";
        case ReplicaModeSparse::Corrected: return "Corrected";
        case ReplicaModeSparse::Pending: return "Pending";
        case ReplicaModeSparse::Evicted: return "Evicted";
        case ReplicaModeSparse::Queued: return "Queued";
        case ReplicaModeSparse::Unique: return "Unique";
        case ReplicaModeSparse::Draining: return "Draining";
        case ReplicaModeSparse::Active: return "Active";
        case ReplicaModeSparse::Shared: return "Shared";
        case ReplicaModeSparse::Stalled: return "Stalled";
        case ReplicaModeSparse::Unreliable: return "Unreliable";
        case ReplicaModeSparse::Idle: return "Idle";
        case ReplicaModeSparse::Trigger: return "Trigger";
        case ReplicaModeSparse::Ordered: return "Ordered";
        case ReplicaModeSparse::Acked: return "Acked";
        case ReplicaModeSparse::Culled: return "Culled";
        case ReplicaModeSparse::Faded: return "Faded";
        case ReplicaModeSparse::Late: return "Late";
        case ReplicaModeSparse::Occluded: return "Occluded";
        case ReplicaModeSparse::Predicted: return "Predicted";
        case ReplicaModeSparse::Resolved: return "Resolved";
        case ReplicaModeSparse::Muted: return "Muted";
        case ReplicaModeSparse::Retired: return "Retired";
        case ReplicaModeSparse::Authoritative: return "Authoritative";
        case ReplicaModeSparse::Ducked: return "Ducked";
        case ReplicaModeSparse::Dynamic: return "Dynamic";
    }
    return "?";
}

// HandleLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemHandleLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveHandleLayout(ItemHandleLayout* items, size_t n, float avail, float gap = 2.0f) {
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

// SlotLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemSlotLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveSlotLayout(ItemSlotLayout* items, size_t n, float avail, float gap = 4.0f) {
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

// EpochVecPacked: 3-component vector helpers.
struct EpochVecPacked { float x, y, z; };
inline EpochVecPacked operator+(EpochVecPacked a, EpochVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EpochVecPacked operator-(EpochVecPacked a, EpochVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EpochVecPacked operator*(EpochVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EpochVecPacked a, EpochVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EpochVecPacked cross(EpochVecPacked a, EpochVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EpochVecPacked a) { return std::sqrt(dot(a, a)); }
inline EpochVecPacked normalize(EpochVecPacked a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : EpochVecPacked{0, 0, 0}; }
inline EpochVecPacked lerp(EpochVecPacked a, EpochVecPacked b, float t) { return a + (b - a) * t; }

// TokenLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemTokenLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveTokenLayout(ItemTokenLayout* items, size_t n, float avail, float gap = 2.0f) {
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

// EntryLayoutShared: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemEntryLayoutShared { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveEntryLayoutShared(ItemEntryLayoutShared* items, size_t n, float avail, float gap = 8.0f) {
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
