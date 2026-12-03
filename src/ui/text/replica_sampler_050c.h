// src/ui/text/replica_sampler_050c.h
// ath engine 41.30-beta -- ui/text
#pragma once
#include <functional>
#include <cstdint>
#include <cstring>
#include <vector>
#include <thread>
#include <utility>
#include <condition_variable>
#include <cstddef>
#include <memory>
#include <mutex>

namespace ath::ui {

static constexpr const char* kBuild_050c = "41.30-beta";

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

// TokenDecoderEx: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct TokenDecoderEx {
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

enum class RegionKindLocal : uint16_t {
    Culled = 0,
    Ordered = 1,
    Queued = 2,
    Clean = 6,
    Awake = 4,
    Duplicate = 20,
    Shared = 7,
    OneShot = 28,
    Ready = 8,
    Resident = 9,
    Draining = 40,
    None = 11,
    Predicted = 12,
    Interpolated = 13,
    Resolved = 29,
    Looping = 30,
    Kinematic = 32,
    Staged = 17,
    Reliable = 36,
    Trigger = 19,
    Dirty = 80,
    Muted = 21,
    Idle = 22,
    Streaming = 23
};
inline const char* toString(RegionKindLocal v) {
    switch (v) {
        case RegionKindLocal::Culled: return "Culled";
        case RegionKindLocal::Ordered: return "Ordered";
        case RegionKindLocal::Queued: return "Queued";
        case RegionKindLocal::Clean: return "Clean";
        case RegionKindLocal::Awake: return "Awake";
        case RegionKindLocal::Duplicate: return "Duplicate";
        case RegionKindLocal::Shared: return "Shared";
        case RegionKindLocal::OneShot: return "OneShot";
        case RegionKindLocal::Ready: return "Ready";
        case RegionKindLocal::Resident: return "Resident";
        case RegionKindLocal::Draining: return "Draining";
        case RegionKindLocal::None: return "None";
        case RegionKindLocal::Predicted: return "Predicted";
        case RegionKindLocal::Interpolated: return "Interpolated";
        case RegionKindLocal::Resolved: return "Resolved";
        case RegionKindLocal::Looping: return "Looping";
        case RegionKindLocal::Kinematic: return "Kinematic";
        case RegionKindLocal::Staged: return "Staged";
        case RegionKindLocal::Reliable: return "Reliable";
        case RegionKindLocal::Trigger: return "Trigger";
        case RegionKindLocal::Dirty: return "Dirty";
        case RegionKindLocal::Muted: return "Muted";
        case RegionKindLocal::Idle: return "Idle";
        case RegionKindLocal::Streaming: return "Streaming";
    }
    return "?";
}

// PixelLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemPixelLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solvePixelLayout(ItemPixelLayout* items, size_t n, float avail, float gap = 2.0f) {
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

// ContactVecSparse: 3-component vector helpers.
struct ContactVecSparse { float x, y, z; };
inline ContactVecSparse operator+(ContactVecSparse a, ContactVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ContactVecSparse operator-(ContactVecSparse a, ContactVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ContactVecSparse operator*(ContactVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ContactVecSparse a, ContactVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ContactVecSparse cross(ContactVecSparse a, ContactVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ContactVecSparse a) { return std::sqrt(dot(a, a)); }
inline ContactVecSparse normalize(ContactVecSparse a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ContactVecSparse{0, 0, 0}; }
inline ContactVecSparse lerp(ContactVecSparse a, ContactVecSparse b, float t) { return a + (b - a) * t; }

// HandleLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemHandleLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveHandleLayout(ItemHandleLayout* items, size_t n, float avail, float gap = 8.0f) {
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

// TicketTableSparse: reflected CRC table for polynomial 0xE49675DF.
static const uint32_t kTicketTableSparse[256] = {
    0x00000000u, 0x70104FD3u, 0xE0209FA6u, 0x9030D075u, 0x096DD4F3u, 0x797D9B20u,
    0xE94D4B55u, 0x995D0486u, 0x12DBA9E6u, 0x62CBE635u, 0xF2FB3640u, 0x82EB7993u,
    0x1BB67D15u, 0x6BA632C6u, 0xFB96E2B3u, 0x8B86AD60u, 0x25B753CCu, 0x55A71C1Fu,
    0xC597CC6Au, 0xB58783B9u, 0x2CDA873Fu, 0x5CCAC8ECu, 0xCCFA1899u, 0xBCEA574Au,
    0x376CFA2Au, 0x477CB5F9u, 0xD74C658Cu, 0xA75C2A5Fu, 0x3E012ED9u, 0x4E11610Au,
    0xDE21B17Fu, 0xAE31FEACu, 0x4B6EA798u, 0x3B7EE84Bu, 0xAB4E383Eu, 0xDB5E77EDu,
    0x4203736Bu, 0x32133CB8u, 0xA223ECCDu, 0xD233A31Eu, 0x59B50E7Eu, 0x29A541ADu,
    0xB99591D8u, 0xC985DE0Bu, 0x50D8DA8Du, 0x20C8955Eu, 0xB0F8452Bu, 0xC0E80AF8u,
    0x6ED9F454u, 0x1EC9BB87u, 0x8EF96BF2u, 0xFEE92421u, 0x67B420A7u, 0x17A46F74u,
    0x8794BF01u, 0xF784F0D2u, 0x7C025DB2u, 0x0C121261u, 0x9C22C214u, 0xEC328DC7u,
    0x756F8941u, 0x057FC692u, 0x954F16E7u, 0xE55F5934u, 0x96DD4F30u, 0xE6CD00E3u,
    0x76FDD096u, 0x06ED9F45u, 0x9FB09BC3u, 0xEFA0D410u, 0x7F900465u, 0x0F804BB6u,
    0x8406E6D6u, 0xF416A905u, 0x64267970u, 0x143636A3u, 0x8D6B3225u, 0xFD7B7DF6u,
    0x6D4BAD83u, 0x1D5BE250u, 0xB36A1CFCu, 0xC37A532Fu, 0x534A835Au, 0x235ACC89u,
    0xBA07C80Fu, 0xCA1787DCu, 0x5A2757A9u, 0x2A37187Au, 0xA1B1B51Au, 0xD1A1FAC9u,
    0x41912ABCu, 0x3181656Fu, 0xA8DC61E9u, 0xD8CC2E3Au, 0x48FCFE4Fu, 0x38ECB19Cu,
    0xDDB3E8A8u, 0xADA3A77Bu, 0x3D93770Eu, 0x4D8338DDu, 0xD4DE3C5Bu, 0xA4CE7388u,
    0x34FEA3FDu, 0x44EEEC2Eu, 0xCF68414Eu, 0xBF780E9Du, 0x2F48DEE8u, 0x5F58913Bu,
    0xC60595BDu, 0xB615DA6Eu, 0x26250A1Bu, 0x563545C8u, 0xF804BB64u, 0x8814F4B7u,
    0x182424C2u, 0x68346B11u, 0xF1696F97u, 0x81792044u, 0x1149F031u, 0x6159BFE2u,
    0xEADF1282u, 0x9ACF5D51u, 0x0AFF8D24u, 0x7AEFC2F7u, 0xE3B2C671u, 0x93A289A2u,
    0x039259D7u, 0x73821604u, 0xE49675DFu, 0x94863A0Cu, 0x04B6EA79u, 0x74A6A5AAu,
    0xEDFBA12Cu, 0x9DEBEEFFu, 0x0DDB3E8Au, 0x7DCB7159u, 0xF64DDC39u, 0x865D93EAu,
    0x166D439Fu, 0x667D0C4Cu, 0xFF2008CAu, 0x8F304719u, 0x1F00976Cu, 0x6F10D8BFu,
    0xC1212613u, 0xB13169C0u, 0x2101B9B5u, 0x5111F666u, 0xC84CF2E0u, 0xB85CBD33u,
    0x286C6D46u, 0x587C2295u, 0xD3FA8FF5u, 0xA3EAC026u, 0x33DA1053u, 0x43CA5F80u,
    0xDA975B06u, 0xAA8714D5u, 0x3AB7C4A0u, 0x4AA78B73u, 0xAFF8D247u, 0xDFE89D94u,
    0x4FD84DE1u, 0x3FC80232u, 0xA69506B4u, 0xD6854967u, 0x46B59912u, 0x36A5D6C1u,
    0xBD237BA1u, 0xCD333472u, 0x5D03E407u, 0x2D13ABD4u, 0xB44EAF52u, 0xC45EE081u,
    0x546E30F4u, 0x247E7F27u, 0x8A4F818Bu, 0xFA5FCE58u, 0x6A6F1E2Du, 0x1A7F51FEu,
    0x83225578u, 0xF3321AABu, 0x6302CADEu, 0x1312850Du, 0x9894286Du, 0xE88467BEu,
    0x78B4B7CBu, 0x08A4F818u, 0x91F9FC9Eu, 0xE1E9B34Du, 0x71D96338u, 0x01C92CEBu,
    0x724B3AEFu, 0x025B753Cu, 0x926BA549u, 0xE27BEA9Au, 0x7B26EE1Cu, 0x0B36A1CFu,
    0x9B0671BAu, 0xEB163E69u, 0x60909309u, 0x1080DCDAu, 0x80B00CAFu, 0xF0A0437Cu,
    0x69FD47FAu, 0x19ED0829u, 0x89DDD85Cu, 0xF9CD978Fu, 0x57FC6923u, 0x27EC26F0u,
    0xB7DCF685u, 0xC7CCB956u, 0x5E91BDD0u, 0x2E81F203u, 0xBEB12276u, 0xCEA16DA5u,
    0x4527C0C5u, 0x35378F16u, 0xA5075F63u, 0xD51710B0u, 0x4C4A1436u, 0x3C5A5BE5u,
    0xAC6A8B90u, 0xDC7AC443u, 0x39259D77u, 0x4935D2A4u, 0xD90502D1u, 0xA9154D02u,
    0x30484984u, 0x40580657u, 0xD068D622u, 0xA07899F1u, 0x2BFE3491u, 0x5BEE7B42u,
    0xCBDEAB37u, 0xBBCEE4E4u, 0x2293E062u, 0x5283AFB1u, 0xC2B37FC4u, 0xB2A33017u,
    0x1C92CEBBu, 0x6C828168u, 0xFCB2511Du, 0x8CA21ECEu, 0x15FF1A48u, 0x65EF559Bu,
    0xF5DF85EEu, 0x85CFCA3Du, 0x0E49675Du, 0x7E59288Eu, 0xEE69F8FBu, 0x9E79B728u,
    0x0724B3AEu, 0x7734FC7Du, 0xE7042C08u, 0x971463DBu,
};
inline uint32_t crcTicketTableSparse(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTicketTableSparse[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// EpochDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct EpochDecoder {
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

// NodeDecoderEx: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct NodeDecoderEx {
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

// CellDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct CellDecoder {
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

// NodeTableMt: reflected CRC table for polynomial 0xC28CB7A7.
static const uint32_t kNodeTableMt[256] = {
    0x00000000u, 0x4B3BCB7Fu, 0x967796FEu, 0xDD4C5D81u, 0xA9F642B3u, 0xE2CD89CCu,
    0x3F81D44Du, 0x74BA1F32u, 0xD6F5EA29u, 0x9DCE2156u, 0x40827CD7u, 0x0BB9B7A8u,
    0x7F03A89Au, 0x343863E5u, 0xE9743E64u, 0xA24FF51Bu, 0x28F2BB1Du, 0x63C97062u,
    0xBE852DE3u, 0xF5BEE69Cu, 0x8104F9AEu, 0xCA3F32D1u, 0x17736F50u, 0x5C48A42Fu,
    0xFE075134u, 0xB53C9A4Bu, 0x6870C7CAu, 0x234B0CB5u, 0x57F11387u, 0x1CCAD8F8u,
    0xC1868579u, 0x8ABD4E06u, 0x51E5763Au, 0x1ADEBD45u, 0xC792E0C4u, 0x8CA92BBBu,
    0xF8133489u, 0xB328FFF6u, 0x6E64A277u, 0x255F6908u, 0x87109C13u, 0xCC2B576Cu,
    0x11670AEDu, 0x5A5CC192u, 0x2EE6DEA0u, 0x65DD15DFu, 0xB891485Eu, 0xF3AA8321u,
    0x7917CD27u, 0x322C0658u, 0xEF605BD9u, 0xA45B90A6u, 0xD0E18F94u, 0x9BDA44EBu,
    0x4696196Au, 0x0DADD215u, 0xAFE2270Eu, 0xE4D9EC71u, 0x3995B1F0u, 0x72AE7A8Fu,
    0x061465BDu, 0x4D2FAEC2u, 0x9063F343u, 0xDB58383Cu, 0xA3CAEC74u, 0xE8F1270Bu,
    0x35BD7A8Au, 0x7E86B1F5u, 0x0A3CAEC7u, 0x410765B8u, 0x9C4B3839u, 0xD770F346u,
    0x753F065Du, 0x3E04CD22u, 0xE34890A3u, 0xA8735BDCu, 0xDCC944EEu, 0x97F28F91u,
    0x4ABED210u, 0x0185196Fu, 0x8B385769u, 0xC0039C16u, 0x1D4FC197u, 0x56740AE8u,
    0x22CE15DAu, 0x69F5DEA5u, 0xB4B98324u, 0xFF82485Bu, 0x5DCDBD40u, 0x16F6763Fu,
    0xCBBA2BBEu, 0x8081E0C1u, 0xF43BFFF3u, 0xBF00348Cu, 0x624C690Du, 0x2977A272u,
    0xF22F9A4Eu, 0xB9145131u, 0x64580CB0u, 0x2F63C7CFu, 0x5BD9D8FDu, 0x10E21382u,
    0xCDAE4E03u, 0x8695857Cu, 0x24DA7067u, 0x6FE1BB18u, 0xB2ADE699u, 0xF9962DE6u,
    0x8D2C32D4u, 0xC617F9ABu, 0x1B5BA42Au, 0x50606F55u, 0xDADD2153u, 0x91E6EA2Cu,
    0x4CAAB7ADu, 0x07917CD2u, 0x732B63E0u, 0x3810A89Fu, 0xE55CF51Eu, 0xAE673E61u,
    0x0C28CB7Au, 0x47130005u, 0x9A5F5D84u, 0xD16496FBu, 0xA5DE89C9u, 0xEEE542B6u,
    0x33A91F37u, 0x7892D448u, 0xC28CB7A7u, 0x89B77CD8u, 0x54FB2159u, 0x1FC0EA26u,
    0x6B7AF514u, 0x20413E6Bu, 0xFD0D63EAu, 0xB636A895u, 0x14795D8Eu, 0x5F4296F1u,
    0x820ECB70u, 0xC935000Fu, 0xBD8F1F3Du, 0xF6B4D442u, 0x2BF889C3u, 0x60C342BCu,
    0xEA7E0CBAu, 0xA145C7C5u, 0x7C099A44u, 0x3732513Bu, 0x43884E09u, 0x08B38576u,
    0xD5FFD8F7u, 0x9EC41388u, 0x3C8BE693u, 0x77B02DECu, 0xAAFC706Du, 0xE1C7BB12u,
    0x957DA420u, 0xDE466F5Fu, 0x030A32DEu, 0x4831F9A1u, 0x9369C19Du, 0xD8520AE2u,
    0x051E5763u, 0x4E259C1Cu, 0x3A9F832Eu, 0x71A44851u, 0xACE815D0u, 0xE7D3DEAFu,
    0x459C2BB4u, 0x0EA7E0CBu, 0xD3EBBD4Au, 0x98D07635u, 0xEC6A6907u, 0xA751A278u,
    0x7A1DFFF9u, 0x31263486u, 0xBB9B7A80u, 0xF0A0B1FFu, 0x2DECEC7Eu, 0x66D72701u,
    0x126D3833u, 0x5956F34Cu, 0x841AAECDu, 0xCF2165B2u, 0x6D6E90A9u, 0x26555BD6u,
    0xFB190657u, 0xB022CD28u, 0xC498D21Au, 0x8FA31965u, 0x52EF44E4u, 0x19D48F9Bu,
    0x61465BD3u, 0x2A7D90ACu, 0xF731CD2Du, 0xBC0A0652u, 0xC8B01960u, 0x838BD21Fu,
    0x5EC78F9Eu, 0x15FC44E1u, 0xB7B3B1FAu, 0xFC887A85u, 0x21C42704u, 0x6AFFEC7Bu,
    0x1E45F349u, 0x557E3836u, 0x883265B7u, 0xC309AEC8u, 0x49B4E0CEu, 0x028F2BB1u,
    0xDFC37630u, 0x94F8BD4Fu, 0xE042A27Du, 0xAB796902u, 0x76353483u, 0x3D0EFFFCu,
    0x9F410AE7u, 0xD47AC198u, 0x09369C19u, 0x420D5766u, 0x36B74854u, 0x7D8C832Bu,
    0xA0C0DEAAu, 0xEBFB15D5u, 0x30A32DE9u, 0x7B98E696u, 0xA6D4BB17u, 0xEDEF7068u,
    0x99556F5Au, 0xD26EA425u, 0x0F22F9A4u, 0x441932DBu, 0xE656C7C0u, 0xAD6D0CBFu,
    0x7021513Eu, 0x3B1A9A41u, 0x4FA08573u, 0x049B4E0Cu, 0xD9D7138Du, 0x92ECD8F2u,
    0x185196F4u, 0x536A5D8Bu, 0x8E26000Au, 0xC51DCB75u, 0xB1A7D447u, 0xFA9C1F38u,
    0x27D042B9u, 0x6CEB89C6u, 0xCEA47CDDu, 0x859FB7A2u, 0x58D3EA23u, 0x13E8215Cu,
    0x67523E6Eu, 0x2C69F511u, 0xF125A890u, 0xBA1E63EFu,
};
inline uint32_t crcNodeTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kNodeTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::ui
