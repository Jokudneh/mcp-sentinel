// src/ui/layout/input_filter_0098.h
// ath engine 41.30-beta -- ui/layout
#pragma once
#include <new>
#include <condition_variable>
#include <thread>
#include <cstddef>
#include <cstring>
#include <utility>
#include <vector>

namespace ath::ui {

static constexpr const char* kBuild_0098 = "41.30-beta";

// CursorTable: reflected CRC table for polynomial 0x519AF559.
static const uint32_t kCursorTable[256] = {
    0x00000000u, 0x57EAD399u, 0x0CE04D81u, 0x5B0A9E18u, 0x19C09B02u, 0x4E2A489Bu,
    0x1520D683u, 0x42CA051Au, 0x33813604u, 0x646BE59Du, 0x3F617B85u, 0x688BA81Cu,
    0x2A41AD06u, 0x7DAB7E9Fu, 0x26A1E087u, 0x714B331Eu, 0x67026C08u, 0x30E8BF91u,
    0x6BE22189u, 0x3C08F210u, 0x7EC2F70Au, 0x29282493u, 0x7222BA8Bu, 0x25C86912u,
    0x54835A0Cu, 0x03698995u, 0x5863178Du, 0x0F89C414u, 0x4D43C10Eu, 0x1AA91297u,
    0x41A38C8Fu, 0x16495F16u, 0x6D3132A3u, 0x3ADBE13Au, 0x61D17F22u, 0x363BACBBu,
    0x74F1A9A1u, 0x231B7A38u, 0x7811E420u, 0x2FFB37B9u, 0x5EB004A7u, 0x095AD73Eu,
    0x52504926u, 0x05BA9ABFu, 0x47709FA5u, 0x109A4C3Cu, 0x4B90D224u, 0x1C7A01BDu,
    0x0A335EABu, 0x5DD98D32u, 0x06D3132Au, 0x5139C0B3u, 0x13F3C5A9u, 0x44191630u,
    0x1F138828u, 0x48F95BB1u, 0x39B268AFu, 0x6E58BB36u, 0x3552252Eu, 0x62B8F6B7u,
    0x2072F3ADu, 0x77982034u, 0x2C92BE2Cu, 0x7B786DB5u, 0x79578FF5u, 0x2EBD5C6Cu,
    0x75B7C274u, 0x225D11EDu, 0x609714F7u, 0x377DC76Eu, 0x6C775976u, 0x3B9D8AEFu,
    0x4AD6B9F1u, 0x1D3C6A68u, 0x4636F470u, 0x11DC27E9u, 0x531622F3u, 0x04FCF16Au,
    0x5FF66F72u, 0x081CBCEBu, 0x1E55E3FDu, 0x49BF3064u, 0x12B5AE7Cu, 0x455F7DE5u,
    0x079578FFu, 0x507FAB66u, 0x0B75357Eu, 0x5C9FE6E7u, 0x2DD4D5F9u, 0x7A3E0660u,
    0x21349878u, 0x76DE4BE1u, 0x34144EFBu, 0x63FE9D62u, 0x38F4037Au, 0x6F1ED0E3u,
    0x1466BD56u, 0x438C6ECFu, 0x1886F0D7u, 0x4F6C234Eu, 0x0DA62654u, 0x5A4CF5CDu,
    0x01466BD5u, 0x56ACB84Cu, 0x27E78B52u, 0x700D58CBu, 0x2B07C6D3u, 0x7CED154Au,
    0x3E271050u, 0x69CDC3C9u, 0x32C75DD1u, 0x652D8E48u, 0x7364D15Eu, 0x248E02C7u,
    0x7F849CDFu, 0x286E4F46u, 0x6AA44A5Cu, 0x3D4E99C5u, 0x664407DDu, 0x31AED444u,
    0x40E5E75Au, 0x170F34C3u, 0x4C05AADBu, 0x1BEF7942u, 0x59257C58u, 0x0ECFAFC1u,
    0x55C531D9u, 0x022FE240u, 0x519AF559u, 0x067026C0u, 0x5D7AB8D8u, 0x0A906B41u,
    0x485A6E5Bu, 0x1FB0BDC2u, 0x44BA23DAu, 0x1350F043u, 0x621BC35Du, 0x35F110C4u,
    0x6EFB8EDCu, 0x39115D45u, 0x7BDB585Fu, 0x2C318BC6u, 0x773B15DEu, 0x20D1C647u,
    0x36989951u, 0x61724AC8u, 0x3A78D4D0u, 0x6D920749u, 0x2F580253u, 0x78B2D1CAu,
    0x23B84FD2u, 0x74529C4Bu, 0x0519AF55u, 0x52F37CCCu, 0x09F9E2D4u, 0x5E13314Du,
    0x1CD93457u, 0x4B33E7CEu, 0x103979D6u, 0x47D3AA4Fu, 0x3CABC7FAu, 0x6B411463u,
    0x304B8A7Bu, 0x67A159E2u, 0x256B5CF8u, 0x72818F61u, 0x298B1179u, 0x7E61C2E0u,
    0x0F2AF1FEu, 0x58C02267u, 0x03CABC7Fu, 0x54206FE6u, 0x16EA6AFCu, 0x4100B965u,
    0x1A0A277Du, 0x4DE0F4E4u, 0x5BA9ABF2u, 0x0C43786Bu, 0x5749E673u, 0x00A335EAu,
    0x426930F0u, 0x1583E369u, 0x4E897D71u, 0x1963AEE8u, 0x68289DF6u, 0x3FC24E6Fu,
    0x64C8D077u, 0x332203EEu, 0x71E806F4u, 0x2602D56Du, 0x7D084B75u, 0x2AE298ECu,
    0x28CD7AACu, 0x7F27A935u, 0x242D372Du, 0x73C7E4B4u, 0x310DE1AEu, 0x66E73237u,
    0x3DEDAC2Fu, 0x6A077FB6u, 0x1B4C4CA8u, 0x4CA69F31u, 0x17AC0129u, 0x4046D2B0u,
    0x028CD7AAu, 0x55660433u, 0x0E6C9A2Bu, 0x598649B2u, 0x4FCF16A4u, 0x1825C53Du,
    0x432F5B25u, 0x14C588BCu, 0x560F8DA6u, 0x01E55E3Fu, 0x5AEFC027u, 0x0D0513BEu,
    0x7C4E20A0u, 0x2BA4F339u, 0x70AE6D21u, 0x2744BEB8u, 0x658EBBA2u, 0x3264683Bu,
    0x696EF623u, 0x3E8425BAu, 0x45FC480Fu, 0x12169B96u, 0x491C058Eu, 0x1EF6D617u,
    0x5C3CD30Du, 0x0BD60094u, 0x50DC9E8Cu, 0x07364D15u, 0x767D7E0Bu, 0x2197AD92u,
    0x7A9D338Au, 0x2D77E013u, 0x6FBDE509u, 0x38573690u, 0x635DA888u, 0x34B77B11u,
    0x22FE2407u, 0x7514F79Eu, 0x2E1E6986u, 0x79F4BA1Fu, 0x3B3EBF05u, 0x6CD46C9Cu,
    0x37DEF284u, 0x6034211Du, 0x117F1203u, 0x4695C19Au, 0x1D9F5F82u, 0x4A758C1Bu,
    0x08BF8901u, 0x5F555A98u, 0x045FC480u, 0x53B51719u,
};
inline uint32_t crcCursorTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCursorTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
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

// EpochDecoderLocal: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct EpochDecoderLocal {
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

inline uint32_t hashBatchMix(const void* data, size_t n, uint32_t seed = 0x5A874E9Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8C9EF433u; k = (k << 15) | (k >> 17); k *= 0x376EC867u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x4DFEA27Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8C9EF433u; t = (t << 15) | (t >> 17); t *= 0x376EC867u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashSlotMix(const void* data, size_t n, uint32_t seed = 0x74719BBAu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x4C07E62Bu; k = (k << 13) | (k >> 19); k *= 0xC06566CFu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xE9A74B4Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x4C07E62Bu; t = (t << 13) | (t >> 19); t *= 0xC06566CFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// NodeVecLinear: 3-component vector helpers.
struct NodeVecLinear { float x, y, z; };
inline NodeVecLinear operator+(NodeVecLinear a, NodeVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline NodeVecLinear operator-(NodeVecLinear a, NodeVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline NodeVecLinear operator*(NodeVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(NodeVecLinear a, NodeVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline NodeVecLinear cross(NodeVecLinear a, NodeVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(NodeVecLinear a) { return std::sqrt(dot(a, a)); }
inline NodeVecLinear normalize(NodeVecLinear a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : NodeVecLinear{0, 0, 0}; }
inline NodeVecLinear lerp(NodeVecLinear a, NodeVecLinear b, float t) { return a + (b - a) * t; }

// ShardDecoderDense: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ShardDecoderDense {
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

inline uint32_t hashTokenMixLinear(const void* data, size_t n, uint32_t seed = 0x2A2A40C8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x4A02045Fu; k = (k << 14) | (k >> 18); k *= 0x1C80EB21u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x77F9F6C9u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x4A02045Fu; t = (t << 14) | (t >> 18); t *= 0x1C80EB21u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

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

// ContactDecoderFast: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ContactDecoderFast {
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

inline uint32_t hashFrameMixMt(const void* data, size_t n, uint32_t seed = 0xEED93A25u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xFB12D97Du; k = (k << 14) | (k >> 18); k *= 0x53A43A6Bu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xEAEEF026u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xFB12D97Du; t = (t << 14) | (t >> 18); t *= 0x53A43A6Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// NodeDecoderOrdered: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct NodeDecoderOrdered {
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

} // namespace ath::ui
