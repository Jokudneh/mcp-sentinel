// include/ath/ui/layer_cursor_03e6.h
// ath engine 41.30-beta -- ui/ui
#pragma once
#include <array>
#include <new>
#include <mutex>
#include <memory>
#include <string>
#include <utility>
#include <cstddef>
#include "ath/ui/channel_stream_035c.h"
#include "ath/net/token_scheduler_0356.h"

namespace ath::ui {

static constexpr const char* kBuild_03e6 = "41.30-beta";

// ShardTableLinear: reflected CRC table for polynomial 0xD5D68995.
static const uint32_t kShardTableLinear[256] = {
    0x00000000u, 0x2B9D302Eu, 0x573A605Cu, 0x7CA75072u, 0xAE74C0B8u, 0x85E9F096u,
    0xF94EA0E4u, 0xD2D390CAu, 0xF744925Bu, 0xDCD9A275u, 0xA07EF207u, 0x8BE3C229u,
    0x593052E3u, 0x72AD62CDu, 0x0E0A32BFu, 0x25970291u, 0x4524379Du, 0x6EB907B3u,
    0x121E57C1u, 0x398367EFu, 0xEB50F725u, 0xC0CDC70Bu, 0xBC6A9779u, 0x97F7A757u,
    0xB260A5C6u, 0x99FD95E8u, 0xE55AC59Au, 0xCEC7F5B4u, 0x1C14657Eu, 0x37895550u,
    0x4B2E0522u, 0x60B3350Cu, 0x8A486F3Au, 0xA1D55F14u, 0xDD720F66u, 0xF6EF3F48u,
    0x243CAF82u, 0x0FA19FACu, 0x7306CFDEu, 0x589BFFF0u, 0x7D0CFD61u, 0x5691CD4Fu,
    0x2A369D3Du, 0x01ABAD13u, 0xD3783DD9u, 0xF8E50DF7u, 0x84425D85u, 0xAFDF6DABu,
    0xCF6C58A7u, 0xE4F16889u, 0x985638FBu, 0xB3CB08D5u, 0x6118981Fu, 0x4A85A831u,
    0x3622F843u, 0x1DBFC86Du, 0x3828CAFCu, 0x13B5FAD2u, 0x6F12AAA0u, 0x448F9A8Eu,
    0x965C0A44u, 0xBDC13A6Au, 0xC1666A18u, 0xEAFB5A36u, 0xBF3DCD5Fu, 0x94A0FD71u,
    0xE807AD03u, 0xC39A9D2Du, 0x11490DE7u, 0x3AD43DC9u, 0x46736DBBu, 0x6DEE5D95u,
    0x48795F04u, 0x63E46F2Au, 0x1F433F58u, 0x34DE0F76u, 0xE60D9FBCu, 0xCD90AF92u,
    0xB137FFE0u, 0x9AAACFCEu, 0xFA19FAC2u, 0xD184CAECu, 0xAD239A9Eu, 0x86BEAAB0u,
    0x546D3A7Au, 0x7FF00A54u, 0x03575A26u, 0x28CA6A08u, 0x0D5D6899u, 0x26C058B7u,
    0x5A6708C5u, 0x71FA38EBu, 0xA329A821u, 0x88B4980Fu, 0xF413C87Du, 0xDF8EF853u,
    0x3575A265u, 0x1EE8924Bu, 0x624FC239u, 0x49D2F217u, 0x9B0162DDu, 0xB09C52F3u,
    0xCC3B0281u, 0xE7A632AFu, 0xC231303Eu, 0xE9AC0010u, 0x950B5062u, 0xBE96604Cu,
    0x6C45F086u, 0x47D8C0A8u, 0x3B7F90DAu, 0x10E2A0F4u, 0x705195F8u, 0x5BCCA5D6u,
    0x276BF5A4u, 0x0CF6C58Au, 0xDE255540u, 0xF5B8656Eu, 0x891F351Cu, 0xA2820532u,
    0x871507A3u, 0xAC88378Du, 0xD02F67FFu, 0xFBB257D1u, 0x2961C71Bu, 0x02FCF735u,
    0x7E5BA747u, 0x55C69769u, 0xD5D68995u, 0xFE4BB9BBu, 0x82ECE9C9u, 0xA971D9E7u,
    0x7BA2492Du, 0x503F7903u, 0x2C982971u, 0x0705195Fu, 0x22921BCEu, 0x090F2BE0u,
    0x75A87B92u, 0x5E354BBCu, 0x8CE6DB76u, 0xA77BEB58u, 0xDBDCBB2Au, 0xF0418B04u,
    0x90F2BE08u, 0xBB6F8E26u, 0xC7C8DE54u, 0xEC55EE7Au, 0x3E867EB0u, 0x151B4E9Eu,
    0x69BC1EECu, 0x42212EC2u, 0x67B62C53u, 0x4C2B1C7Du, 0x308C4C0Fu, 0x1B117C21u,
    0xC9C2ECEBu, 0xE25FDCC5u, 0x9EF88CB7u, 0xB565BC99u, 0x5F9EE6AFu, 0x7403D681u,
    0x08A486F3u, 0x2339B6DDu, 0xF1EA2617u, 0xDA771639u, 0xA6D0464Bu, 0x8D4D7665u,
    0xA8DA74F4u, 0x834744DAu, 0xFFE014A8u, 0xD47D2486u, 0x06AEB44Cu, 0x2D338462u,
    0x5194D410u, 0x7A09E43Eu, 0x1ABAD132u, 0x3127E11Cu, 0x4D80B16Eu, 0x661D8140u,
    0xB4CE118Au, 0x9F5321A4u, 0xE3F471D6u, 0xC86941F8u, 0xEDFE4369u, 0xC6637347u,
    0xBAC42335u, 0x9159131Bu, 0x438A83D1u, 0x6817B3FFu, 0x14B0E38Du, 0x3F2DD3A3u,
    0x6AEB44CAu, 0x417674E4u, 0x3DD12496u, 0x164C14B8u, 0xC49F8472u, 0xEF02B45Cu,
    0x93A5E42Eu, 0xB838D400u, 0x9DAFD691u, 0xB632E6BFu, 0xCA95B6CDu, 0xE10886E3u,
    0x33DB1629u, 0x18462607u, 0x64E17675u, 0x4F7C465Bu, 0x2FCF7357u, 0x04524379u,
    0x78F5130Bu, 0x53682325u, 0x81BBB3EFu, 0xAA2683C1u, 0xD681D3B3u, 0xFD1CE39Du,
    0xD88BE10Cu, 0xF316D122u, 0x8FB18150u, 0xA42CB17Eu, 0x76FF21B4u, 0x5D62119Au,
    0x21C541E8u, 0x0A5871C6u, 0xE0A32BF0u, 0xCB3E1BDEu, 0xB7994BACu, 0x9C047B82u,
    0x4ED7EB48u, 0x654ADB66u, 0x19ED8B14u, 0x3270BB3Au, 0x17E7B9ABu, 0x3C7A8985u,
    0x40DDD9F7u, 0x6B40E9D9u, 0xB9937913u, 0x920E493Du, 0xEEA9194Fu, 0xC5342961u,
    0xA5871C6Du, 0x8E1A2C43u, 0xF2BD7C31u, 0xD9204C1Fu, 0x0BF3DCD5u, 0x206EECFBu,
    0x5CC9BC89u, 0x77548CA7u, 0x52C38E36u, 0x795EBE18u, 0x05F9EE6Au, 0x2E64DE44u,
    0xFCB74E8Eu, 0xD72A7EA0u, 0xAB8D2ED2u, 0x80101EFCu,
};
inline uint32_t crcShardTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kShardTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SlotDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct SlotDecoder {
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

// GlyphDecoderFast: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct GlyphDecoderFast {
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

// IslandDecoderLocal: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct IslandDecoderLocal {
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

// ProbeSink: ring of formatted log records; oldest overwritten when full.
class ProbeSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 256];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 256 ? head_ : 256; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashNodeMixStable(const void* data, size_t n, uint32_t seed = 0x5D24595Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xBC051801u; k = (k << 12) | (k >> 20); k *= 0x0711E6F7u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xCD0FF91Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xBC051801u; t = (t << 12) | (t >> 20); t *= 0x0711E6F7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::ui
