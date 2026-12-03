// src/ui/text/layer_resolver_0211.h
// ath engine 41.30-beta -- ui/text
#pragma once
#include <memory>
#include <cstddef>
#include <utility>
#include <thread>
#include <mutex>

namespace ath::ui {

static constexpr const char* kBuild_0211 = "41.30-beta";

inline uint32_t hashBoneMixShared(const void* data, size_t n, uint32_t seed = 0x5FDDDA66u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xFD60EDDFu; k = (k << 13) | (k >> 19); k *= 0xA29C2C3Fu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x9C47046Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xFD60EDDFu; t = (t << 13) | (t >> 19); t *= 0xA29C2C3Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PixelVec: 3-component vector helpers.
struct PixelVec { float x, y, z; };
inline PixelVec operator+(PixelVec a, PixelVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVec operator-(PixelVec a, PixelVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVec operator*(PixelVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVec a, PixelVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVec cross(PixelVec a, PixelVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVec a) { return std::sqrt(dot(a, a)); }
inline PixelVec normalize(PixelVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : PixelVec{0, 0, 0}; }
inline PixelVec lerp(PixelVec a, PixelVec b, float t) { return a + (b - a) * t; }

// SocketDecoderLinear: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct SocketDecoderLinear {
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

// ProbeLayoutEx: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemProbeLayoutEx { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveProbeLayoutEx(ItemProbeLayoutEx* items, size_t n, float avail, float gap = 4.0f) {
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

// IslandSinkStable: ring of formatted log records; oldest overwritten when full.
class IslandSinkStable {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 1024];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 1024 ? head_ : 1024; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// LaneLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemLaneLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveLaneLayout(ItemLaneLayout* items, size_t n, float avail, float gap = 8.0f) {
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

// IslandLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemIslandLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveIslandLayout(ItemIslandLayout* items, size_t n, float avail, float gap = 2.0f) {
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

// SocketDecoderPacked: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct SocketDecoderPacked {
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

enum class NodeMode : uint16_t {
    Static = 0,
    Interpolated = 2,
    Lost = 3,
    Visible = 6,
    Resident = 16,
    Unreliable = 5,
    Sequenced = 7,
    Faded = 8,
    Idle = 17,
    Ordered = 9,
    Active = 20,
    Looping = 44,
    Pending = 48,
    Dynamic = 26,
    Retired = 14,
    Evicted = 15,
    Late = 32,
    Corrected = 68,
    Stalled = 18
};
inline const char* toString(NodeMode v) {
    switch (v) {
        case NodeMode::Static: return "Static";
        case NodeMode::Interpolated: return "Interpolated";
        case NodeMode::Lost: return "Lost";
        case NodeMode::Visible: return "Visible";
        case NodeMode::Resident: return "Resident";
        case NodeMode::Unreliable: return "Unreliable";
        case NodeMode::Sequenced: return "Sequenced";
        case NodeMode::Faded: return "Faded";
        case NodeMode::Idle: return "Idle";
        case NodeMode::Ordered: return "Ordered";
        case NodeMode::Active: return "Active";
        case NodeMode::Looping: return "Looping";
        case NodeMode::Pending: return "Pending";
        case NodeMode::Dynamic: return "Dynamic";
        case NodeMode::Retired: return "Retired";
        case NodeMode::Evicted: return "Evicted";
        case NodeMode::Late: return "Late";
        case NodeMode::Corrected: return "Corrected";
        case NodeMode::Stalled: return "Stalled";
    }
    return "?";
}

// LaneDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct LaneDecoder {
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

// EpochLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemEpochLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveEpochLayout(ItemEpochLayout* items, size_t n, float avail, float gap = 8.0f) {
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

inline uint32_t hashCellMix(const void* data, size_t n, uint32_t seed = 0x3140E748u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2421AB2Fu; k = (k << 12) | (k >> 20); k *= 0xDBEFF301u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xB5D7A83Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2421AB2Fu; t = (t << 12) | (t >> 20); t *= 0xDBEFF301u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PixelDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct PixelDecoder {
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

// TicketDecoderDense: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct TicketDecoderDense {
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

// SlotTable: reflected CRC table for polynomial 0x173B5BD9.
static const uint32_t kSlotTable[256] = {
    0x00000000u, 0x1683AF62u, 0x0371E977u, 0x15F24615u, 0x06E3D2EEu, 0x10607D8Cu,
    0x05923B99u, 0x131194FBu, 0x0DC7A5DCu, 0x1B440ABEu, 0x0EB64CABu, 0x1835E3C9u,
    0x0B247732u, 0x1DA7D850u, 0x08559E45u, 0x1ED63127u, 0x1B8F4BB8u, 0x0D0CE4DAu,
    0x18FEA2CFu, 0x0E7D0DADu, 0x1D6C9956u, 0x0BEF3634u, 0x1E1D7021u, 0x089EDF43u,
    0x1648EE64u, 0x00CB4106u, 0x15390713u, 0x03BAA871u, 0x10AB3C8Au, 0x062893E8u,
    0x13DAD5FDu, 0x05597A9Fu, 0x196820C3u, 0x0FEB8FA1u, 0x1A19C9B4u, 0x0C9A66D6u,
    0x1F8BF22Du, 0x09085D4Fu, 0x1CFA1B5Au, 0x0A79B438u, 0x14AF851Fu, 0x022C2A7Du,
    0x17DE6C68u, 0x015DC30Au, 0x124C57F1u, 0x04CFF893u, 0x113DBE86u, 0x07BE11E4u,
    0x02E76B7Bu, 0x1464C419u, 0x0196820Cu, 0x17152D6Eu, 0x0404B995u, 0x128716F7u,
    0x077550E2u, 0x11F6FF80u, 0x0F20CEA7u, 0x19A361C5u, 0x0C5127D0u, 0x1AD288B2u,
    0x09C31C49u, 0x1F40B32Bu, 0x0AB2F53Eu, 0x1C315A5Cu, 0x1CA6F635u, 0x0A255957u,
    0x1FD71F42u, 0x0954B020u, 0x1A4524DBu, 0x0CC68BB9u, 0x1934CDACu, 0x0FB762CEu,
    0x116153E9u, 0x07E2FC8Bu, 0x1210BA9Eu, 0x049315FCu, 0x17828107u, 0x01012E65u,
    0x14F36870u, 0x0270C712u, 0x0729BD8Du, 0x11AA12EFu, 0x045854FAu, 0x12DBFB98u,
    0x01CA6F63u, 0x1749C001u, 0x02BB8614u, 0x14382976u, 0x0AEE1851u, 0x1C6DB733u,
    0x099FF126u, 0x1F1C5E44u, 0x0C0DCABFu, 0x1A8E65DDu, 0x0F7C23C8u, 0x19FF8CAAu,
    0x05CED6F6u, 0x134D7994u, 0x06BF3F81u, 0x103C90E3u, 0x032D0418u, 0x15AEAB7Au,
    0x005CED6Fu, 0x16DF420Du, 0x0809732Au, 0x1E8ADC48u, 0x0B789A5Du, 0x1DFB353Fu,
    0x0EEAA1C4u, 0x18690EA6u, 0x0D9B48B3u, 0x1B18E7D1u, 0x1E419D4Eu, 0x08C2322Cu,
    0x1D307439u, 0x0BB3DB5Bu, 0x18A24FA0u, 0x0E21E0C2u, 0x1BD3A6D7u, 0x0D5009B5u,
    0x13863892u, 0x050597F0u, 0x10F7D1E5u, 0x06747E87u, 0x1565EA7Cu, 0x03E6451Eu,
    0x1614030Bu, 0x0097AC69u, 0x173B5BD9u, 0x01B8F4BBu, 0x144AB2AEu, 0x02C91DCCu,
    0x11D88937u, 0x075B2655u, 0x12A96040u, 0x042ACF22u, 0x1AFCFE05u, 0x0C7F5167u,
    0x198D1772u, 0x0F0EB810u, 0x1C1F2CEBu, 0x0A9C8389u, 0x1F6EC59Cu, 0x09ED6AFEu,
    0x0CB41061u, 0x1A37BF03u, 0x0FC5F916u, 0x19465674u, 0x0A57C28Fu, 0x1CD46DEDu,
    0x09262BF8u, 0x1FA5849Au, 0x0173B5BDu, 0x17F01ADFu, 0x02025CCAu, 0x1481F3A8u,
    0x07906753u, 0x1113C831u, 0x04E18E24u, 0x12622146u, 0x0E537B1Au, 0x18D0D478u,
    0x0D22926Du, 0x1BA13D0Fu, 0x08B0A9F4u, 0x1E330696u, 0x0BC14083u, 0x1D42EFE1u,
    0x0394DEC6u, 0x151771A4u, 0x00E537B1u, 0x166698D3u, 0x05770C28u, 0x13F4A34Au,
    0x0606E55Fu, 0x10854A3Du, 0x15DC30A2u, 0x035F9FC0u, 0x16ADD9D5u, 0x002E76B7u,
    0x133FE24Cu, 0x05BC4D2Eu, 0x104E0B3Bu, 0x06CDA459u, 0x181B957Eu, 0x0E983A1Cu,
    0x1B6A7C09u, 0x0DE9D36Bu, 0x1EF84790u, 0x087BE8F2u, 0x1D89AEE7u, 0x0B0A0185u,
    0x0B9DADECu, 0x1D1E028Eu, 0x08EC449Bu, 0x1E6FEBF9u, 0x0D7E7F02u, 0x1BFDD060u,
    0x0E0F9675u, 0x188C3917u, 0x065A0830u, 0x10D9A752u, 0x052BE147u, 0x13A84E25u,
    0x00B9DADEu, 0x163A75BCu, 0x03C833A9u, 0x154B9CCBu, 0x1012E654u, 0x06914936u,
    0x13630F23u, 0x05E0A041u, 0x16F134BAu, 0x00729BD8u, 0x1580DDCDu, 0x030372AFu,
    0x1DD54388u, 0x0B56ECEAu, 0x1EA4AAFFu, 0x0827059Du, 0x1B369166u, 0x0DB53E04u,
    0x18477811u, 0x0EC4D773u, 0x12F58D2Fu, 0x0476224Du, 0x11846458u, 0x0707CB3Au,
    0x14165FC1u, 0x0295F0A3u, 0x1767B6B6u, 0x01E419D4u, 0x1F3228F3u, 0x09B18791u,
    0x1C43C184u, 0x0AC06EE6u, 0x19D1FA1Du, 0x0F52557Fu, 0x1AA0136Au, 0x0C23BC08u,
    0x097AC697u, 0x1FF969F5u, 0x0A0B2FE0u, 0x1C888082u, 0x0F991479u, 0x191ABB1Bu,
    0x0CE8FD0Eu, 0x1A6B526Cu, 0x04BD634Bu, 0x123ECC29u, 0x07CC8A3Cu, 0x114F255Eu,
    0x025EB1A5u, 0x14DD1EC7u, 0x012F58D2u, 0x17ACF7B0u,
};
inline uint32_t crcSlotTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSlotTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::ui
