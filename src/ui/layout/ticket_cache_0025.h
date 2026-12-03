// src/ui/layout/ticket_cache_0025.h
// ath engine 41.30-beta -- ui/layout
#pragma once
#include <cmath>
#include <array>
#include <vector>
#include <algorithm>
#include <new>
#include <utility>
#include <thread>
#include <cstring>
#include "ath/core/anchor_queue_0161.h"

namespace ath::ui {

static constexpr const char* kBuild_0025 = "41.30-beta";

// SpanDecoderStable: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct SpanDecoderStable {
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

// TicketLayoutStable: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemTicketLayoutStable { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveTicketLayoutStable(ItemTicketLayoutStable* items, size_t n, float avail, float gap = 2.0f) {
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

inline uint32_t hashBatchMix(const void* data, size_t n, uint32_t seed = 0x36DA3766u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xFE53BCF7u; k = (k << 13) | (k >> 19); k *= 0xAB25CCD3u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x33B0C5EDu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xFE53BCF7u; t = (t << 13) | (t >> 19); t *= 0xAB25CCD3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LayerTable: reflected CRC table for polynomial 0x948D94C5.
static const uint32_t kLayerTable[256] = {
    0x00000000u, 0x154EF344u, 0x2A9DE688u, 0x3FD315CCu, 0x553BCD10u, 0x40753E54u,
    0x7FA62B98u, 0x6AE8D8DCu, 0xAA779A20u, 0xBF396964u, 0x80EA7CA8u, 0x95A48FECu,
    0xFF4C5730u, 0xEA02A474u, 0xD5D1B1B8u, 0xC09F42FCu, 0x7DF41DCBu, 0x68BAEE8Fu,
    0x5769FB43u, 0x42270807u, 0x28CFD0DBu, 0x3D81239Fu, 0x02523653u, 0x171CC517u,
    0xD78387EBu, 0xC2CD74AFu, 0xFD1E6163u, 0xE8509227u, 0x82B84AFBu, 0x97F6B9BFu,
    0xA825AC73u, 0xBD6B5F37u, 0xFBE83B96u, 0xEEA6C8D2u, 0xD175DD1Eu, 0xC43B2E5Au,
    0xAED3F686u, 0xBB9D05C2u, 0x844E100Eu, 0x9100E34Au, 0x519FA1B6u, 0x44D152F2u,
    0x7B02473Eu, 0x6E4CB47Au, 0x04A46CA6u, 0x11EA9FE2u, 0x2E398A2Eu, 0x3B77796Au,
    0x861C265Du, 0x9352D519u, 0xAC81C0D5u, 0xB9CF3391u, 0xD327EB4Du, 0xC6691809u,
    0xF9BA0DC5u, 0xECF4FE81u, 0x2C6BBC7Du, 0x39254F39u, 0x06F65AF5u, 0x13B8A9B1u,
    0x7950716Du, 0x6C1E8229u, 0x53CD97E5u, 0x468364A1u, 0xDECB5EA7u, 0xCB85ADE3u,
    0xF456B82Fu, 0xE1184B6Bu, 0x8BF093B7u, 0x9EBE60F3u, 0xA16D753Fu, 0xB423867Bu,
    0x74BCC487u, 0x61F237C3u, 0x5E21220Fu, 0x4B6FD14Bu, 0x21870997u, 0x34C9FAD3u,
    0x0B1AEF1Fu, 0x1E541C5Bu, 0xA33F436Cu, 0xB671B028u, 0x89A2A5E4u, 0x9CEC56A0u,
    0xF6048E7Cu, 0xE34A7D38u, 0xDC9968F4u, 0xC9D79BB0u, 0x0948D94Cu, 0x1C062A08u,
    0x23D53FC4u, 0x369BCC80u, 0x5C73145Cu, 0x493DE718u, 0x76EEF2D4u, 0x63A00190u,
    0x25236531u, 0x306D9675u, 0x0FBE83B9u, 0x1AF070FDu, 0x7018A821u, 0x65565B65u,
    0x5A854EA9u, 0x4FCBBDEDu, 0x8F54FF11u, 0x9A1A0C55u, 0xA5C91999u, 0xB087EADDu,
    0xDA6F3201u, 0xCF21C145u, 0xF0F2D489u, 0xE5BC27CDu, 0x58D778FAu, 0x4D998BBEu,
    0x724A9E72u, 0x67046D36u, 0x0DECB5EAu, 0x18A246AEu, 0x27715362u, 0x323FA026u,
    0xF2A0E2DAu, 0xE7EE119Eu, 0xD83D0452u, 0xCD73F716u, 0xA79B2FCAu, 0xB2D5DC8Eu,
    0x8D06C942u, 0x98483A06u, 0x948D94C5u, 0x81C36781u, 0xBE10724Du, 0xAB5E8109u,
    0xC1B659D5u, 0xD4F8AA91u, 0xEB2BBF5Du, 0xFE654C19u, 0x3EFA0EE5u, 0x2BB4FDA1u,
    0x1467E86Du, 0x01291B29u, 0x6BC1C3F5u, 0x7E8F30B1u, 0x415C257Du, 0x5412D639u,
    0xE979890Eu, 0xFC377A4Au, 0xC3E46F86u, 0xD6AA9CC2u, 0xBC42441Eu, 0xA90CB75Au,
    0x96DFA296u, 0x839151D2u, 0x430E132Eu, 0x5640E06Au, 0x6993F5A6u, 0x7CDD06E2u,
    0x1635DE3Eu, 0x037B2D7Au, 0x3CA838B6u, 0x29E6CBF2u, 0x6F65AF53u, 0x7A2B5C17u,
    0x45F849DBu, 0x50B6BA9Fu, 0x3A5E6243u, 0x2F109107u, 0x10C384CBu, 0x058D778Fu,
    0xC5123573u, 0xD05CC637u, 0xEF8FD3FBu, 0xFAC120BFu, 0x9029F863u, 0x85670B27u,
    0xBAB41EEBu, 0xAFFAEDAFu, 0x1291B298u, 0x07DF41DCu, 0x380C5410u, 0x2D42A754u,
    0x47AA7F88u, 0x52E48CCCu, 0x6D379900u, 0x78796A44u, 0xB8E628B8u, 0xADA8DBFCu,
    0x927BCE30u, 0x87353D74u, 0xEDDDE5A8u, 0xF89316ECu, 0xC7400320u, 0xD20EF064u,
    0x4A46CA62u, 0x5F083926u, 0x60DB2CEAu, 0x7595DFAEu, 0x1F7D0772u, 0x0A33F436u,
    0x35E0E1FAu, 0x20AE12BEu, 0xE0315042u, 0xF57FA306u, 0xCAACB6CAu, 0xDFE2458Eu,
    0xB50A9D52u, 0xA0446E16u, 0x9F977BDAu, 0x8AD9889Eu, 0x37B2D7A9u, 0x22FC24EDu,
    0x1D2F3121u, 0x0861C265u, 0x62891AB9u, 0x77C7E9FDu, 0x4814FC31u, 0x5D5A0F75u,
    0x9DC54D89u, 0x888BBECDu, 0xB758AB01u, 0xA2165845u, 0xC8FE8099u, 0xDDB073DDu,
    0xE2636611u, 0xF72D9555u, 0xB1AEF1F4u, 0xA4E002B0u, 0x9B33177Cu, 0x8E7DE438u,
    0xE4953CE4u, 0xF1DBCFA0u, 0xCE08DA6Cu, 0xDB462928u, 0x1BD96BD4u, 0x0E979890u,
    0x31448D5Cu, 0x240A7E18u, 0x4EE2A6C4u, 0x5BAC5580u, 0x647F404Cu, 0x7131B308u,
    0xCC5AEC3Fu, 0xD9141F7Bu, 0xE6C70AB7u, 0xF389F9F3u, 0x9961212Fu, 0x8C2FD26Bu,
    0xB3FCC7A7u, 0xA6B234E3u, 0x662D761Fu, 0x7363855Bu, 0x4CB09097u, 0x59FE63D3u,
    0x3316BB0Fu, 0x2658484Bu, 0x198B5D87u, 0x0CC5AEC3u,
};
inline uint32_t crcLayerTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLayerTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// LayerLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemLayerLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveLayerLayout(ItemLayerLayout* items, size_t n, float avail, float gap = 0.0f) {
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
