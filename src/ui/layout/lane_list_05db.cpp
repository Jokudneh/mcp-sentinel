// src/ui/layout/lane_list_05db.cpp
// ath engine 41.30-beta -- ui/layout
#include <array>
#include <cstdint>
#include <vector>
#include <atomic>
#include <cmath>
#include <utility>
#include <condition_variable>
#include <new>
#include <string>
#include <memory>
#include "ath/audio/frame_list_0683.h"

namespace ath::ui {

static constexpr const char* kBuild_05db = "41.30-beta";

// InputLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemInputLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveInputLayout(ItemInputLayout* items, size_t n, float avail, float gap = 0.0f) {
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

// NodeDecoderPacked: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct NodeDecoderPacked {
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

// IslandDecoderLite: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct IslandDecoderLite {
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

// NodeDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct NodeDecoder {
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

// ProbeLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemProbeLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveProbeLayout(ItemProbeLayout* items, size_t n, float avail, float gap = 8.0f) {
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

// TokenDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct TokenDecoder {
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

// IslandDecoderPacked: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct IslandDecoderPacked {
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

// CursorLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemCursorLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveCursorLayout(ItemCursorLayout* items, size_t n, float avail, float gap = 2.0f) {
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

// IslandVecPacked: 3-component vector helpers.
struct IslandVecPacked { float x, y, z; };
inline IslandVecPacked operator+(IslandVecPacked a, IslandVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVecPacked operator-(IslandVecPacked a, IslandVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVecPacked operator*(IslandVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVecPacked a, IslandVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVecPacked cross(IslandVecPacked a, IslandVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVecPacked a) { return std::sqrt(dot(a, a)); }
inline IslandVecPacked normalize(IslandVecPacked a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : IslandVecPacked{0, 0, 0}; }
inline IslandVecPacked lerp(IslandVecPacked a, IslandVecPacked b, float t) { return a + (b - a) * t; }

enum class LayerState : uint16_t {
    Shared = 0,
    Acked = 2,
    Trigger = 8,
    Visible = 3,
    Corrected = 4,
    Unreliable = 10,
    Active = 24,
    Stalled = 28,
    Ducked = 9,
    Muted = 36,
    Predicted = 11,
    Looping = 12,
    Duplicate = 48,
    Ordered = 26,
    Unique = 56,
    Sensor = 15,
    Late = 16,
    Static = 34,
    Clean = 18,
    Evicted = 19,
    Locked = 80,
    Streaming = 21,
    Retired = 22
};
inline const char* toString(LayerState v) {
    switch (v) {
        case LayerState::Shared: return "Shared";
        case LayerState::Acked: return "Acked";
        case LayerState::Trigger: return "Trigger";
        case LayerState::Visible: return "Visible";
        case LayerState::Corrected: return "Corrected";
        case LayerState::Unreliable: return "Unreliable";
        case LayerState::Active: return "Active";
        case LayerState::Stalled: return "Stalled";
        case LayerState::Ducked: return "Ducked";
        case LayerState::Muted: return "Muted";
        case LayerState::Predicted: return "Predicted";
        case LayerState::Looping: return "Looping";
        case LayerState::Duplicate: return "Duplicate";
        case LayerState::Ordered: return "Ordered";
        case LayerState::Unique: return "Unique";
        case LayerState::Sensor: return "Sensor";
        case LayerState::Late: return "Late";
        case LayerState::Static: return "Static";
        case LayerState::Clean: return "Clean";
        case LayerState::Evicted: return "Evicted";
        case LayerState::Locked: return "Locked";
        case LayerState::Streaming: return "Streaming";
        case LayerState::Retired: return "Retired";
    }
    return "?";
}

// GlyphDecoderPacked: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct GlyphDecoderPacked {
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

// ChannelDecoderLite: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ChannelDecoderLite {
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

inline uint32_t hashPixelMixStable(const void* data, size_t n, uint32_t seed = 0x2A4C8AA0u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB9412BAFu; k = (k << 11) | (k >> 21); k *= 0xFAABCECDu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x24011139u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB9412BAFu; t = (t << 11) | (t >> 21); t *= 0xFAABCECDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BoneLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBoneLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBoneLayout(ItemBoneLayout* items, size_t n, float avail, float gap = 2.0f) {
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

// SocketDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct SocketDecoder {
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

// FrameTableDense: reflected CRC table for polynomial 0xCE6D7E45.
static const uint32_t kFrameTableDense[256] = {
    0x00000000u, 0x1D1BAB3Fu, 0x3A37567Eu, 0x272CFD41u, 0x746EACFCu, 0x697507C3u,
    0x4E59FA82u, 0x534251BDu, 0xE8DD59F8u, 0xF5C6F2C7u, 0xD2EA0F86u, 0xCFF1A4B9u,
    0x9CB3F504u, 0x81A85E3Bu, 0xA684A37Au, 0xBB9F0845u, 0x4D604F7Bu, 0x507BE444u,
    0x77571905u, 0x6A4CB23Au, 0x390EE387u, 0x241548B8u, 0x0339B5F9u, 0x1E221EC6u,
    0xA5BD1683u, 0xB8A6BDBCu, 0x9F8A40FDu, 0x8291EBC2u, 0xD1D3BA7Fu, 0xCCC81140u,
    0xEBE4EC01u, 0xF6FF473Eu, 0x9AC09EF6u, 0x87DB35C9u, 0xA0F7C888u, 0xBDEC63B7u,
    0xEEAE320Au, 0xF3B59935u, 0xD4996474u, 0xC982CF4Bu, 0x721DC70Eu, 0x6F066C31u,
    0x482A9170u, 0x55313A4Fu, 0x06736BF2u, 0x1B68C0CDu, 0x3C443D8Cu, 0x215F96B3u,
    0xD7A0D18Du, 0xCABB7AB2u, 0xED9787F3u, 0xF08C2CCCu, 0xA3CE7D71u, 0xBED5D64Eu,
    0x99F92B0Fu, 0x84E28030u, 0x3F7D8875u, 0x2266234Au, 0x054ADE0Bu, 0x18517534u,
    0x4B132489u, 0x56088FB6u, 0x712472F7u, 0x6C3FD9C8u, 0xA95BC167u, 0xB4406A58u,
    0x936C9719u, 0x8E773C26u, 0xDD356D9Bu, 0xC02EC6A4u, 0xE7023BE5u, 0xFA1990DAu,
    0x4186989Fu, 0x5C9D33A0u, 0x7BB1CEE1u, 0x66AA65DEu, 0x35E83463u, 0x28F39F5Cu,
    0x0FDF621Du, 0x12C4C922u, 0xE43B8E1Cu, 0xF9202523u, 0xDE0CD862u, 0xC317735Du,
    0x905522E0u, 0x8D4E89DFu, 0xAA62749Eu, 0xB779DFA1u, 0x0CE6D7E4u, 0x11FD7CDBu,
    0x36D1819Au, 0x2BCA2AA5u, 0x78887B18u, 0x6593D027u, 0x42BF2D66u, 0x5FA48659u,
    0x339B5F91u, 0x2E80F4AEu, 0x09AC09EFu, 0x14B7A2D0u, 0x47F5F36Du, 0x5AEE5852u,
    0x7DC2A513u, 0x60D90E2Cu, 0xDB460669u, 0xC65DAD56u, 0xE1715017u, 0xFC6AFB28u,
    0xAF28AA95u, 0xB23301AAu, 0x951FFCEBu, 0x880457D4u, 0x7EFB10EAu, 0x63E0BBD5u,
    0x44CC4694u, 0x59D7EDABu, 0x0A95BC16u, 0x178E1729u, 0x30A2EA68u, 0x2DB94157u,
    0x96264912u, 0x8B3DE22Du, 0xAC111F6Cu, 0xB10AB453u, 0xE248E5EEu, 0xFF534ED1u,
    0xD87FB390u, 0xC56418AFu, 0xCE6D7E45u, 0xD376D57Au, 0xF45A283Bu, 0xE9418304u,
    0xBA03D2B9u, 0xA7187986u, 0x803484C7u, 0x9D2F2FF8u, 0x26B027BDu, 0x3BAB8C82u,
    0x1C8771C3u, 0x019CDAFCu, 0x52DE8B41u, 0x4FC5207Eu, 0x68E9DD3Fu, 0x75F27600u,
    0x830D313Eu, 0x9E169A01u, 0xB93A6740u, 0xA421CC7Fu, 0xF7639DC2u, 0xEA7836FDu,
    0xCD54CBBCu, 0xD04F6083u, 0x6BD068C6u, 0x76CBC3F9u, 0x51E73EB8u, 0x4CFC9587u,
    0x1FBEC43Au, 0x02A56F05u, 0x25899244u, 0x3892397Bu, 0x54ADE0B3u, 0x49B64B8Cu,
    0x6E9AB6CDu, 0x73811DF2u, 0x20C34C4Fu, 0x3DD8E770u, 0x1AF41A31u, 0x07EFB10Eu,
    0xBC70B94Bu, 0xA16B1274u, 0x8647EF35u, 0x9B5C440Au, 0xC81E15B7u, 0xD505BE88u,
    0xF22943C9u, 0xEF32E8F6u, 0x19CDAFC8u, 0x04D604F7u, 0x23FAF9B6u, 0x3EE15289u,
    0x6DA30334u, 0x70B8A80Bu, 0x5794554Au, 0x4A8FFE75u, 0xF110F630u, 0xEC0B5D0Fu,
    0xCB27A04Eu, 0xD63C0B71u, 0x857E5ACCu, 0x9865F1F3u, 0xBF490CB2u, 0xA252A78Du,
    0x6736BF22u, 0x7A2D141Du, 0x5D01E95Cu, 0x401A4263u, 0x135813DEu, 0x0E43B8E1u,
    0x296F45A0u, 0x3474EE9Fu, 0x8FEBE6DAu, 0x92F04DE5u, 0xB5DCB0A4u, 0xA8C71B9Bu,
    0xFB854A26u, 0xE69EE119u, 0xC1B21C58u, 0xDCA9B767u, 0x2A56F059u, 0x374D5B66u,
    0x1061A627u, 0x0D7A0D18u, 0x5E385CA5u, 0x4323F79Au, 0x640F0ADBu, 0x7914A1E4u,
    0xC28BA9A1u, 0xDF90029Eu, 0xF8BCFFDFu, 0xE5A754E0u, 0xB6E5055Du, 0xABFEAE62u,
    0x8CD25323u, 0x91C9F81Cu, 0xFDF621D4u, 0xE0ED8AEBu, 0xC7C177AAu, 0xDADADC95u,
    0x89988D28u, 0x94832617u, 0xB3AFDB56u, 0xAEB47069u, 0x152B782Cu, 0x0830D313u,
    0x2F1C2E52u, 0x3207856Du, 0x6145D4D0u, 0x7C5E7FEFu, 0x5B7282AEu, 0x46692991u,
    0xB0966EAFu, 0xAD8DC590u, 0x8AA138D1u, 0x97BA93EEu, 0xC4F8C253u, 0xD9E3696Cu,
    0xFECF942Du, 0xE3D43F12u, 0x584B3757u, 0x45509C68u, 0x627C6129u, 0x7F67CA16u,
    0x2C259BABu, 0x313E3094u, 0x1612CDD5u, 0x0B0966EAu,
};
inline uint32_t crcFrameTableDense(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFrameTableDense[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// BatchDecoderLinear: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct BatchDecoderLinear {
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

// ChunkDecoderLocal: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ChunkDecoderLocal {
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

// BatchLayoutShared: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBatchLayoutShared { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBatchLayoutShared(ItemBatchLayoutShared* items, size_t n, float avail, float gap = 4.0f) {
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

// RegionLayoutLinear: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemRegionLayoutLinear { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveRegionLayoutLinear(ItemRegionLayoutLinear* items, size_t n, float avail, float gap = 8.0f) {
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

enum class InputMode : uint16_t {
    Streaming = 0,
    Ready = 1,
    Ordered = 8,
    Sleeping = 3,
    Evicted = 16,
    Predicted = 5,
    Reliable = 6,
    Pending = 7,
    Sensor = 32,
    Duplicate = 9,
    Interpolated = 10,
    Resident = 22,
    Stalled = 24,
    Unreliable = 13,
    Authoritative = 14,
    Clean = 15,
    Late = 33,
    Idle = 17,
    Looping = 72,
    Trigger = 19,
    OneShot = 20,
    Awake = 21,
    Faded = 44,
    Acked = 46,
    Closed = 96,
    Kinematic = 25,
    Queued = 26,
    Shared = 54,
    Dirty = 28,
    Retired = 116,
    Occluded = 30,
    Active = 31,
    Staged = 128,
    Corrected = 34,
    Dynamic = 136,
    Muted = 140,
    Visible = 36
};
inline const char* toString(InputMode v) {
    switch (v) {
        case InputMode::Streaming: return "Streaming";
        case InputMode::Ready: return "Ready";
        case InputMode::Ordered: return "Ordered";
        case InputMode::Sleeping: return "Sleeping";
        case InputMode::Evicted: return "Evicted";
        case InputMode::Predicted: return "Predicted";
        case InputMode::Reliable: return "Reliable";
        case InputMode::Pending: return "Pending";
        case InputMode::Sensor: return "Sensor";
        case InputMode::Duplicate: return "Duplicate";
        case InputMode::Interpolated: return "Interpolated";
        case InputMode::Resident: return "Resident";
        case InputMode::Stalled: return "Stalled";
        case InputMode::Unreliable: return "Unreliable";
        case InputMode::Authoritative: return "Authoritative";
        case InputMode::Clean: return "Clean";
        case InputMode::Late: return "Late";
        case InputMode::Idle: return "Idle";
        case InputMode::Looping: return "Looping";
        case InputMode::Trigger: return "Trigger";
        case InputMode::OneShot: return "OneShot";
        case InputMode::Awake: return "Awake";
        case InputMode::Faded: return "Faded";
        case InputMode::Acked: return "Acked";
        case InputMode::Closed: return "Closed";
        case InputMode::Kinematic: return "Kinematic";
        case InputMode::Queued: return "Queued";
        case InputMode::Shared: return "Shared";
        case InputMode::Dirty: return "Dirty";
        case InputMode::Retired: return "Retired";
        case InputMode::Occluded: return "Occluded";
        case InputMode::Active: return "Active";
        case InputMode::Staged: return "Staged";
        case InputMode::Corrected: return "Corrected";
        case InputMode::Dynamic: return "Dynamic";
        case InputMode::Muted: return "Muted";
        case InputMode::Visible: return "Visible";
    }
    return "?";
}

enum class EpochKindShared : uint16_t {
    Predicted = 0,
    Unreliable = 2,
    Active = 3,
    Retired = 4,
    Dynamic = 5,
    Acked = 6,
    Stalled = 24,
    Locked = 7,
    Draining = 16,
    Resolved = 36,
    Ducked = 10,
    Staged = 44,
    Occluded = 25,
    Sensor = 52,
    Dirty = 56,
    Visible = 60,
    Faded = 17,
    Trigger = 18,
    Muted = 37,
    Awake = 38,
    Resident = 80,
    Sequenced = 21,
    Evicted = 22,
    Closed = 92,
    Kinematic = 48,
    Ordered = 26,
    Sleeping = 27,
    Open = 28,
    Pending = 57,
    Duplicate = 29,
    Reliable = 30
};
inline const char* toString(EpochKindShared v) {
    switch (v) {
        case EpochKindShared::Predicted: return "Predicted";
        case EpochKindShared::Unreliable: return "Unreliable";
        case EpochKindShared::Active: return "Active";
        case EpochKindShared::Retired: return "Retired";
        case EpochKindShared::Dynamic: return "Dynamic";
        case EpochKindShared::Acked: return "Acked";
        case EpochKindShared::Stalled: return "Stalled";
        case EpochKindShared::Locked: return "Locked";
        case EpochKindShared::Draining: return "Draining";
        case EpochKindShared::Resolved: return "Resolved";
        case EpochKindShared::Ducked: return "Ducked";
        case EpochKindShared::Staged: return "Staged";
        case EpochKindShared::Occluded: return "Occluded";
        case EpochKindShared::Sensor: return "Sensor";
        case EpochKindShared::Dirty: return "Dirty";
        case EpochKindShared::Visible: return "Visible";
        case EpochKindShared::Faded: return "Faded";
        case EpochKindShared::Trigger: return "Trigger";
        case EpochKindShared::Muted: return "Muted";
        case EpochKindShared::Awake: return "Awake";
        case EpochKindShared::Resident: return "Resident";
        case EpochKindShared::Sequenced: return "Sequenced";
        case EpochKindShared::Evicted: return "Evicted";
        case EpochKindShared::Closed: return "Closed";
        case EpochKindShared::Kinematic: return "Kinematic";
        case EpochKindShared::Ordered: return "Ordered";
        case EpochKindShared::Sleeping: return "Sleeping";
        case EpochKindShared::Open: return "Open";
        case EpochKindShared::Pending: return "Pending";
        case EpochKindShared::Duplicate: return "Duplicate";
        case EpochKindShared::Reliable: return "Reliable";
    }
    return "?";
}

// NodeLayoutEx: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemNodeLayoutEx { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveNodeLayoutEx(ItemNodeLayoutEx* items, size_t n, float avail, float gap = 2.0f) {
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

// EntryLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemEntryLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveEntryLayout(ItemEntryLayout* items, size_t n, float avail, float gap = 0.0f) {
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

enum class ChunkKindSparse : uint16_t {
    Ducked = 0,
    Resolved = 1,
    Locked = 8,
    Stalled = 3,
    Shared = 16,
    Dynamic = 5,
    Evicted = 24,
    Clean = 28,
    Open = 9,
    Predicted = 18,
    Awake = 20,
    Acked = 11,
    Closed = 25,
    Ready = 13,
    Draining = 56,
    Sleeping = 60,
    Queued = 17,
    Dirty = 34,
    Unreliable = 72,
    Duplicate = 19,
    Sequenced = 80,
    Retired = 21,
    None = 22,
    Corrected = 23,
    Ordered = 96,
    Idle = 50,
    Culled = 26,
    Interpolated = 27,
    Static = 112,
    Streaming = 29,
    Pending = 120,
    Active = 31,
    Muted = 128,
    Occluded = 33,
    Looping = 35,
    Faded = 36
};
inline const char* toString(ChunkKindSparse v) {
    switch (v) {
        case ChunkKindSparse::Ducked: return "Ducked";
        case ChunkKindSparse::Resolved: return "Resolved";
        case ChunkKindSparse::Locked: return "Locked";
        case ChunkKindSparse::Stalled: return "Stalled";
        case ChunkKindSparse::Shared: return "Shared";
        case ChunkKindSparse::Dynamic: return "Dynamic";
        case ChunkKindSparse::Evicted: return "Evicted";
        case ChunkKindSparse::Clean: return "Clean";
        case ChunkKindSparse::Open: return "Open";
        case ChunkKindSparse::Predicted: return "Predicted";
        case ChunkKindSparse::Awake: return "Awake";
        case ChunkKindSparse::Acked: return "Acked";
        case ChunkKindSparse::Closed: return "Closed";
        case ChunkKindSparse::Ready: return "Ready";
        case ChunkKindSparse::Draining: return "Draining";
        case ChunkKindSparse::Sleeping: return "Sleeping";
        case ChunkKindSparse::Queued: return "Queued";
        case ChunkKindSparse::Dirty: return "Dirty";
        case ChunkKindSparse::Unreliable: return "Unreliable";
        case ChunkKindSparse::Duplicate: return "Duplicate";
        case ChunkKindSparse::Sequenced: return "Sequenced";
        case ChunkKindSparse::Retired: return "Retired";
        case ChunkKindSparse::None: return "None";
        case ChunkKindSparse::Corrected: return "Corrected";
        case ChunkKindSparse::Ordered: return "Ordered";
        case ChunkKindSparse::Idle: return "Idle";
        case ChunkKindSparse::Culled: return "Culled";
        case ChunkKindSparse::Interpolated: return "Interpolated";
        case ChunkKindSparse::Static: return "Static";
        case ChunkKindSparse::Streaming: return "Streaming";
        case ChunkKindSparse::Pending: return "Pending";
        case ChunkKindSparse::Active: return "Active";
        case ChunkKindSparse::Muted: return "Muted";
        case ChunkKindSparse::Occluded: return "Occluded";
        case ChunkKindSparse::Looping: return "Looping";
        case ChunkKindSparse::Faded: return "Faded";
    }
    return "?";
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

// CellSink: ring of formatted log records; oldest overwritten when full.
class CellSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// SpanVec: 3-component vector helpers.
struct SpanVec { float x, y, z; };
inline SpanVec operator+(SpanVec a, SpanVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SpanVec operator-(SpanVec a, SpanVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SpanVec operator*(SpanVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SpanVec a, SpanVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SpanVec cross(SpanVec a, SpanVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SpanVec a) { return std::sqrt(dot(a, a)); }
inline SpanVec normalize(SpanVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SpanVec{0, 0, 0}; }
inline SpanVec lerp(SpanVec a, SpanVec b, float t) { return a + (b - a) * t; }

} // namespace ath::ui
