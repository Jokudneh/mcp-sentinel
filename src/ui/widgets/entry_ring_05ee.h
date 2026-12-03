// src/ui/widgets/entry_ring_05ee.h
// ath engine 41.30-beta -- ui/widgets
#pragma once
#include <utility>
#include <functional>
#include <thread>
#include <cmath>
#include <atomic>

namespace ath::ui {

static constexpr const char* kBuild_05ee = "41.30-beta";

inline uint32_t hashSocketMixFast(const void* data, size_t n, uint32_t seed = 0x776B3044u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9AF42A7Fu; k = (k << 11) | (k >> 21); k *= 0xE760597Du;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x28F4D74Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9AF42A7Fu; t = (t << 11) | (t >> 21); t *= 0xE760597Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class PixelMode : uint16_t {
    Reliable = 0,
    Pending = 1,
    Visible = 4,
    Predicted = 12,
    Active = 16,
    Faded = 10,
    Locked = 6,
    Sleeping = 28,
    Sequenced = 17,
    Closed = 36,
    None = 40,
    Dynamic = 22,
    Stalled = 48,
    Queued = 13,
    Late = 29,
    Ready = 15,
    Shared = 64,
    Resident = 34,
    Staged = 18,
    Culled = 19,
    OneShot = 20,
    Retired = 21,
    Duplicate = 23,
    Ordered = 24,
    Lost = 25,
    Resolved = 50,
    Clean = 52,
    Authoritative = 108,
    Corrected = 56,
    Awake = 30,
    Ducked = 60,
    Dirty = 124,
    Unreliable = 32
};
inline const char* toString(PixelMode v) {
    switch (v) {
        case PixelMode::Reliable: return "Reliable";
        case PixelMode::Pending: return "Pending";
        case PixelMode::Visible: return "Visible";
        case PixelMode::Predicted: return "Predicted";
        case PixelMode::Active: return "Active";
        case PixelMode::Faded: return "Faded";
        case PixelMode::Locked: return "Locked";
        case PixelMode::Sleeping: return "Sleeping";
        case PixelMode::Sequenced: return "Sequenced";
        case PixelMode::Closed: return "Closed";
        case PixelMode::None: return "None";
        case PixelMode::Dynamic: return "Dynamic";
        case PixelMode::Stalled: return "Stalled";
        case PixelMode::Queued: return "Queued";
        case PixelMode::Late: return "Late";
        case PixelMode::Ready: return "Ready";
        case PixelMode::Shared: return "Shared";
        case PixelMode::Resident: return "Resident";
        case PixelMode::Staged: return "Staged";
        case PixelMode::Culled: return "Culled";
        case PixelMode::OneShot: return "OneShot";
        case PixelMode::Retired: return "Retired";
        case PixelMode::Duplicate: return "Duplicate";
        case PixelMode::Ordered: return "Ordered";
        case PixelMode::Lost: return "Lost";
        case PixelMode::Resolved: return "Resolved";
        case PixelMode::Clean: return "Clean";
        case PixelMode::Authoritative: return "Authoritative";
        case PixelMode::Corrected: return "Corrected";
        case PixelMode::Awake: return "Awake";
        case PixelMode::Ducked: return "Ducked";
        case PixelMode::Dirty: return "Dirty";
        case PixelMode::Unreliable: return "Unreliable";
    }
    return "?";
}

// GlyphLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemGlyphLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveGlyphLayout(ItemGlyphLayout* items, size_t n, float avail, float gap = 4.0f) {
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

inline uint32_t hashVoiceMixSparse(const void* data, size_t n, uint32_t seed = 0x53F8AAEBu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7EF3E015u; k = (k << 13) | (k >> 19); k *= 0x6427672Du;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x88989F49u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7EF3E015u; t = (t << 13) | (t >> 19); t *= 0x6427672Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SpanLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemSpanLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveSpanLayout(ItemSpanLayout* items, size_t n, float avail, float gap = 0.0f) {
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

// HandleLayoutLinear: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemHandleLayoutLinear { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveHandleLayoutLinear(ItemHandleLayoutLinear* items, size_t n, float avail, float gap = 8.0f) {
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

// ContactLayoutMt: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemContactLayoutMt { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveContactLayoutMt(ItemContactLayoutMt* items, size_t n, float avail, float gap = 8.0f) {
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

enum class PacketKindLite : uint16_t {
    Lost = 0,
    Unique = 4,
    Duplicate = 2,
    Kinematic = 12,
    Looping = 5,
    Stalled = 10,
    OneShot = 13,
    Resolved = 7,
    Visible = 8,
    Static = 9,
    Resident = 11,
    Clean = 14,
    Faded = 15,
    Active = 52,
    Draining = 56,
    Staged = 16,
    Evicted = 32,
    Queued = 17,
    Interpolated = 18,
    Ordered = 19,
    Awake = 80,
    Corrected = 42,
    Sensor = 22,
    Closed = 23
};
inline const char* toString(PacketKindLite v) {
    switch (v) {
        case PacketKindLite::Lost: return "Lost";
        case PacketKindLite::Unique: return "Unique";
        case PacketKindLite::Duplicate: return "Duplicate";
        case PacketKindLite::Kinematic: return "Kinematic";
        case PacketKindLite::Looping: return "Looping";
        case PacketKindLite::Stalled: return "Stalled";
        case PacketKindLite::OneShot: return "OneShot";
        case PacketKindLite::Resolved: return "Resolved";
        case PacketKindLite::Visible: return "Visible";
        case PacketKindLite::Static: return "Static";
        case PacketKindLite::Resident: return "Resident";
        case PacketKindLite::Clean: return "Clean";
        case PacketKindLite::Faded: return "Faded";
        case PacketKindLite::Active: return "Active";
        case PacketKindLite::Draining: return "Draining";
        case PacketKindLite::Staged: return "Staged";
        case PacketKindLite::Evicted: return "Evicted";
        case PacketKindLite::Queued: return "Queued";
        case PacketKindLite::Interpolated: return "Interpolated";
        case PacketKindLite::Ordered: return "Ordered";
        case PacketKindLite::Awake: return "Awake";
        case PacketKindLite::Corrected: return "Corrected";
        case PacketKindLite::Sensor: return "Sensor";
        case PacketKindLite::Closed: return "Closed";
    }
    return "?";
}

// NodeDecoderSparse: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct NodeDecoderSparse {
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

// ChannelLayoutEx: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemChannelLayoutEx { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveChannelLayoutEx(ItemChannelLayoutEx* items, size_t n, float avail, float gap = 4.0f) {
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

// HandleDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct HandleDecoder {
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

// BatchTableSparse: reflected CRC table for polynomial 0xF145E111.
static const uint32_t kBatchTableSparse[256] = {
    0x00000000u, 0x6C33A1F5u, 0xD86743EAu, 0xB454E21Fu, 0x524545F7u, 0x3E76E402u,
    0x8A22061Du, 0xE611A7E8u, 0xA48A8BEEu, 0xC8B92A1Bu, 0x7CEDC804u, 0x10DE69F1u,
    0xF6CFCE19u, 0x9AFC6FECu, 0x2EA88DF3u, 0x429B2C06u, 0xAB9ED5FFu, 0xC7AD740Au,
    0x73F99615u, 0x1FCA37E0u, 0xF9DB9008u, 0x95E831FDu, 0x21BCD3E2u, 0x4D8F7217u,
    0x0F145E11u, 0x6327FFE4u, 0xD7731DFBu, 0xBB40BC0Eu, 0x5D511BE6u, 0x3162BA13u,
    0x8536580Cu, 0xE905F9F9u, 0xB5B669DDu, 0xD985C828u, 0x6DD12A37u, 0x01E28BC2u,
    0xE7F32C2Au, 0x8BC08DDFu, 0x3F946FC0u, 0x53A7CE35u, 0x113CE233u, 0x7D0F43C6u,
    0xC95BA1D9u, 0xA568002Cu, 0x4379A7C4u, 0x2F4A0631u, 0x9B1EE42Eu, 0xF72D45DBu,
    0x1E28BC22u, 0x721B1DD7u, 0xC64FFFC8u, 0xAA7C5E3Du, 0x4C6DF9D5u, 0x205E5820u,
    0x940ABA3Fu, 0xF8391BCAu, 0xBAA237CCu, 0xD6919639u, 0x62C57426u, 0x0EF6D5D3u,
    0xE8E7723Bu, 0x84D4D3CEu, 0x308031D1u, 0x5CB39024u, 0x89E71199u, 0xE5D4B06Cu,
    0x51805273u, 0x3DB3F386u, 0xDBA2546Eu, 0xB791F59Bu, 0x03C51784u, 0x6FF6B671u,
    0x2D6D9A77u, 0x415E3B82u, 0xF50AD99Du, 0x99397868u, 0x7F28DF80u, 0x131B7E75u,
    0xA74F9C6Au, 0xCB7C3D9Fu, 0x2279C466u, 0x4E4A6593u, 0xFA1E878Cu, 0x962D2679u,
    0x703C8191u, 0x1C0F2064u, 0xA85BC27Bu, 0xC468638Eu, 0x86F34F88u, 0xEAC0EE7Du,
    0x5E940C62u, 0x32A7AD97u, 0xD4B60A7Fu, 0xB885AB8Au, 0x0CD14995u, 0x60E2E860u,
    0x3C517844u, 0x5062D9B1u, 0xE4363BAEu, 0x88059A5Bu, 0x6E143DB3u, 0x02279C46u,
    0xB6737E59u, 0xDA40DFACu, 0x98DBF3AAu, 0xF4E8525Fu, 0x40BCB040u, 0x2C8F11B5u,
    0xCA9EB65Du, 0xA6AD17A8u, 0x12F9F5B7u, 0x7ECA5442u, 0x97CFADBBu, 0xFBFC0C4Eu,
    0x4FA8EE51u, 0x239B4FA4u, 0xC58AE84Cu, 0xA9B949B9u, 0x1DEDABA6u, 0x71DE0A53u,
    0x33452655u, 0x5F7687A0u, 0xEB2265BFu, 0x8711C44Au, 0x610063A2u, 0x0D33C257u,
    0xB9672048u, 0xD55481BDu, 0xF145E111u, 0x9D7640E4u, 0x2922A2FBu, 0x4511030Eu,
    0xA300A4E6u, 0xCF330513u, 0x7B67E70Cu, 0x175446F9u, 0x55CF6AFFu, 0x39FCCB0Au,
    0x8DA82915u, 0xE19B88E0u, 0x078A2F08u, 0x6BB98EFDu, 0xDFED6CE2u, 0xB3DECD17u,
    0x5ADB34EEu, 0x36E8951Bu, 0x82BC7704u, 0xEE8FD6F1u, 0x089E7119u, 0x64ADD0ECu,
    0xD0F932F3u, 0xBCCA9306u, 0xFE51BF00u, 0x92621EF5u, 0x2636FCEAu, 0x4A055D1Fu,
    0xAC14FAF7u, 0xC0275B02u, 0x7473B91Du, 0x184018E8u, 0x44F388CCu, 0x28C02939u,
    0x9C94CB26u, 0xF0A76AD3u, 0x16B6CD3Bu, 0x7A856CCEu, 0xCED18ED1u, 0xA2E22F24u,
    0xE0790322u, 0x8C4AA2D7u, 0x381E40C8u, 0x542DE13Du, 0xB23C46D5u, 0xDE0FE720u,
    0x6A5B053Fu, 0x0668A4CAu, 0xEF6D5D33u, 0x835EFCC6u, 0x370A1ED9u, 0x5B39BF2Cu,
    0xBD2818C4u, 0xD11BB931u, 0x654F5B2Eu, 0x097CFADBu, 0x4BE7D6DDu, 0x27D47728u,
    0x93809537u, 0xFFB334C2u, 0x19A2932Au, 0x759132DFu, 0xC1C5D0C0u, 0xADF67135u,
    0x78A2F088u, 0x1491517Du, 0xA0C5B362u, 0xCCF61297u, 0x2AE7B57Fu, 0x46D4148Au,
    0xF280F695u, 0x9EB35760u, 0xDC287B66u, 0xB01BDA93u, 0x044F388Cu, 0x687C9979u,
    0x8E6D3E91u, 0xE25E9F64u, 0x560A7D7Bu, 0x3A39DC8Eu, 0xD33C2577u, 0xBF0F8482u,
    0x0B5B669Du, 0x6768C768u, 0x81796080u, 0xED4AC175u, 0x591E236Au, 0x352D829Fu,
    0x77B6AE99u, 0x1B850F6Cu, 0xAFD1ED73u, 0xC3E24C86u, 0x25F3EB6Eu, 0x49C04A9Bu,
    0xFD94A884u, 0x91A70971u, 0xCD149955u, 0xA12738A0u, 0x1573DABFu, 0x79407B4Au,
    0x9F51DCA2u, 0xF3627D57u, 0x47369F48u, 0x2B053EBDu, 0x699E12BBu, 0x05ADB34Eu,
    0xB1F95151u, 0xDDCAF0A4u, 0x3BDB574Cu, 0x57E8F6B9u, 0xE3BC14A6u, 0x8F8FB553u,
    0x668A4CAAu, 0x0AB9ED5Fu, 0xBEED0F40u, 0xD2DEAEB5u, 0x34CF095Du, 0x58FCA8A8u,
    0xECA84AB7u, 0x809BEB42u, 0xC200C744u, 0xAE3366B1u, 0x1A6784AEu, 0x7654255Bu,
    0x904582B3u, 0xFC762346u, 0x4822C159u, 0x241160ACu,
};
inline uint32_t crcBatchTableSparse(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBatchTableSparse[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashChannelMix(const void* data, size_t n, uint32_t seed = 0x5D5F5C60u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD4B5203Bu; k = (k << 16) | (k >> 16); k *= 0x8BF851D9u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x25F90606u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD4B5203Bu; t = (t << 16) | (t >> 16); t *= 0x8BF851D9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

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

// RegionLayoutEx: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemRegionLayoutEx { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveRegionLayoutEx(ItemRegionLayoutEx* items, size_t n, float avail, float gap = 8.0f) {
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
