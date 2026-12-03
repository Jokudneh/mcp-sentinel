// src/ui/layout/slot_grid_051a.h
// ath engine 41.30-beta -- ui/layout
#pragma once
#include <new>
#include <vector>
#include <thread>
#include <atomic>
#include <cstddef>
#include <cstring>
#include "ath/ui/handle_queue_09d0.h"

namespace ath::ui {

static constexpr const char* kBuild_051a = "41.30-beta";

// RegionVec: 3-component vector helpers.
struct RegionVec { float x, y, z; };
inline RegionVec operator+(RegionVec a, RegionVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVec operator-(RegionVec a, RegionVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVec operator*(RegionVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVec a, RegionVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVec cross(RegionVec a, RegionVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVec a) { return std::sqrt(dot(a, a)); }
inline RegionVec normalize(RegionVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : RegionVec{0, 0, 0}; }
inline RegionVec lerp(RegionVec a, RegionVec b, float t) { return a + (b - a) * t; }

enum class InputMode : uint16_t {
    Locked = 0,
    Acked = 2,
    Streaming = 3,
    Clean = 12,
    Occluded = 4,
    Sleeping = 20,
    Reliable = 6,
    Culled = 14,
    Draining = 8,
    Staged = 9,
    Awake = 10,
    None = 44,
    Muted = 13,
    Stalled = 52,
    Ready = 28,
    Resolved = 30,
    Closed = 16,
    Trigger = 17
};
inline const char* toString(InputMode v) {
    switch (v) {
        case InputMode::Locked: return "Locked";
        case InputMode::Acked: return "Acked";
        case InputMode::Streaming: return "Streaming";
        case InputMode::Clean: return "Clean";
        case InputMode::Occluded: return "Occluded";
        case InputMode::Sleeping: return "Sleeping";
        case InputMode::Reliable: return "Reliable";
        case InputMode::Culled: return "Culled";
        case InputMode::Draining: return "Draining";
        case InputMode::Staged: return "Staged";
        case InputMode::Awake: return "Awake";
        case InputMode::None: return "None";
        case InputMode::Muted: return "Muted";
        case InputMode::Stalled: return "Stalled";
        case InputMode::Ready: return "Ready";
        case InputMode::Resolved: return "Resolved";
        case InputMode::Closed: return "Closed";
        case InputMode::Trigger: return "Trigger";
    }
    return "?";
}

// GlyphDecoderLinear: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct GlyphDecoderLinear {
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

// BucketDecoderLinear: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct BucketDecoderLinear {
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

// FrameTableMt: reflected CRC table for polynomial 0xF98795C5.
static const uint32_t kFrameTableMt[256] = {
    0x00000000u, 0x1AE9DF6Au, 0x35D3BED4u, 0x2F3A61BEu, 0x6BA77DA8u, 0x714EA2C2u,
    0x5E74C37Cu, 0x449D1C16u, 0xD74EFB50u, 0xCDA7243Au, 0xE29D4584u, 0xF8749AEEu,
    0xBCE986F8u, 0xA6005992u, 0x893A382Cu, 0x93D3E746u, 0x5D92DD2Bu, 0x477B0241u,
    0x684163FFu, 0x72A8BC95u, 0x3635A083u, 0x2CDC7FE9u, 0x03E61E57u, 0x190FC13Du,
    0x8ADC267Bu, 0x9035F911u, 0xBF0F98AFu, 0xA5E647C5u, 0xE17B5BD3u, 0xFB9284B9u,
    0xD4A8E507u, 0xCE413A6Du, 0xBB25BA56u, 0xA1CC653Cu, 0x8EF60482u, 0x941FDBE8u,
    0xD082C7FEu, 0xCA6B1894u, 0xE551792Au, 0xFFB8A640u, 0x6C6B4106u, 0x76829E6Cu,
    0x59B8FFD2u, 0x435120B8u, 0x07CC3CAEu, 0x1D25E3C4u, 0x321F827Au, 0x28F65D10u,
    0xE6B7677Du, 0xFC5EB817u, 0xD364D9A9u, 0xC98D06C3u, 0x8D101AD5u, 0x97F9C5BFu,
    0xB8C3A401u, 0xA22A7B6Bu, 0x31F99C2Du, 0x2B104347u, 0x042A22F9u, 0x1EC3FD93u,
    0x5A5EE185u, 0x40B73EEFu, 0x6F8D5F51u, 0x7564803Bu, 0x85445F27u, 0x9FAD804Du,
    0xB097E1F3u, 0xAA7E3E99u, 0xEEE3228Fu, 0xF40AFDE5u, 0xDB309C5Bu, 0xC1D94331u,
    0x520AA477u, 0x48E37B1Du, 0x67D91AA3u, 0x7D30C5C9u, 0x39ADD9DFu, 0x234406B5u,
    0x0C7E670Bu, 0x1697B861u, 0xD8D6820Cu, 0xC23F5D66u, 0xED053CD8u, 0xF7ECE3B2u,
    0xB371FFA4u, 0xA99820CEu, 0x86A24170u, 0x9C4B9E1Au, 0x0F98795Cu, 0x1571A636u,
    0x3A4BC788u, 0x20A218E2u, 0x643F04F4u, 0x7ED6DB9Eu, 0x51ECBA20u, 0x4B05654Au,
    0x3E61E571u, 0x24883A1Bu, 0x0BB25BA5u, 0x115B84CFu, 0x55C698D9u, 0x4F2F47B3u,
    0x6015260Du, 0x7AFCF967u, 0xE92F1E21u, 0xF3C6C14Bu, 0xDCFCA0F5u, 0xC6157F9Fu,
    0x82886389u, 0x9861BCE3u, 0xB75BDD5Du, 0xADB20237u, 0x63F3385Au, 0x791AE730u,
    0x5620868Eu, 0x4CC959E4u, 0x085445F2u, 0x12BD9A98u, 0x3D87FB26u, 0x276E244Cu,
    0xB4BDC30Au, 0xAE541C60u, 0x816E7DDEu, 0x9B87A2B4u, 0xDF1ABEA2u, 0xC5F361C8u,
    0xEAC90076u, 0xF020DF1Cu, 0xF98795C5u, 0xE36E4AAFu, 0xCC542B11u, 0xD6BDF47Bu,
    0x9220E86Du, 0x88C93707u, 0xA7F356B9u, 0xBD1A89D3u, 0x2EC96E95u, 0x3420B1FFu,
    0x1B1AD041u, 0x01F30F2Bu, 0x456E133Du, 0x5F87CC57u, 0x70BDADE9u, 0x6A547283u,
    0xA41548EEu, 0xBEFC9784u, 0x91C6F63Au, 0x8B2F2950u, 0xCFB23546u, 0xD55BEA2Cu,
    0xFA618B92u, 0xE08854F8u, 0x735BB3BEu, 0x69B26CD4u, 0x46880D6Au, 0x5C61D200u,
    0x18FCCE16u, 0x0215117Cu, 0x2D2F70C2u, 0x37C6AFA8u, 0x42A22F93u, 0x584BF0F9u,
    0x77719147u, 0x6D984E2Du, 0x2905523Bu, 0x33EC8D51u, 0x1CD6ECEFu, 0x063F3385u,
    0x95ECD4C3u, 0x8F050BA9u, 0xA03F6A17u, 0xBAD6B57Du, 0xFE4BA96Bu, 0xE4A27601u,
    0xCB9817BFu, 0xD171C8D5u, 0x1F30F2B8u, 0x05D92DD2u, 0x2AE34C6Cu, 0x300A9306u,
    0x74978F10u, 0x6E7E507Au, 0x414431C4u, 0x5BADEEAEu, 0xC87E09E8u, 0xD297D682u,
    0xFDADB73Cu, 0xE7446856u, 0xA3D97440u, 0xB930AB2Au, 0x960ACA94u, 0x8CE315FEu,
    0x7CC3CAE2u, 0x662A1588u, 0x49107436u, 0x53F9AB5Cu, 0x1764B74Au, 0x0D8D6820u,
    0x22B7099Eu, 0x385ED6F4u, 0xAB8D31B2u, 0xB164EED8u, 0x9E5E8F66u, 0x84B7500Cu,
    0xC02A4C1Au, 0xDAC39370u, 0xF5F9F2CEu, 0xEF102DA4u, 0x215117C9u, 0x3BB8C8A3u,
    0x1482A91Du, 0x0E6B7677u, 0x4AF66A61u, 0x501FB50Bu, 0x7F25D4B5u, 0x65CC0BDFu,
    0xF61FEC99u, 0xECF633F3u, 0xC3CC524Du, 0xD9258D27u, 0x9DB89131u, 0x87514E5Bu,
    0xA86B2FE5u, 0xB282F08Fu, 0xC7E670B4u, 0xDD0FAFDEu, 0xF235CE60u, 0xE8DC110Au,
    0xAC410D1Cu, 0xB6A8D276u, 0x9992B3C8u, 0x837B6CA2u, 0x10A88BE4u, 0x0A41548Eu,
    0x257B3530u, 0x3F92EA5Au, 0x7B0FF64Cu, 0x61E62926u, 0x4EDC4898u, 0x543597F2u,
    0x9A74AD9Fu, 0x809D72F5u, 0xAFA7134Bu, 0xB54ECC21u, 0xF1D3D037u, 0xEB3A0F5Du,
    0xC4006EE3u, 0xDEE9B189u, 0x4D3A56CFu, 0x57D389A5u, 0x78E9E81Bu, 0x62003771u,
    0x269D2B67u, 0x3C74F40Du, 0x134E95B3u, 0x09A74AD9u,
};
inline uint32_t crcFrameTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFrameTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ShardDecoderFast: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ShardDecoderFast {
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

} // namespace ath::ui
