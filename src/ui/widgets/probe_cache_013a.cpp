// src/ui/widgets/probe_cache_013a.cpp
// ath engine 41.30-beta -- ui/widgets
#include <mutex>
#include <cstdlib>
#include <memory>
#include <thread>
#include <array>

namespace ath::ui {

static constexpr const char* kBuild_013a = "41.30-beta";

// BucketLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBucketLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBucketLayout(ItemBucketLayout* items, size_t n, float avail, float gap = 4.0f) {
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

// PixelDecoderLocal: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct PixelDecoderLocal {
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

// RegionLayoutLite: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemRegionLayoutLite { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveRegionLayoutLite(ItemRegionLayoutLite* items, size_t n, float avail, float gap = 0.0f) {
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

// IslandDecoderSparse: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct IslandDecoderSparse {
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

// EpochVec: 3-component vector helpers.
struct EpochVec { float x, y, z; };
inline EpochVec operator+(EpochVec a, EpochVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EpochVec operator-(EpochVec a, EpochVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EpochVec operator*(EpochVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EpochVec a, EpochVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EpochVec cross(EpochVec a, EpochVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EpochVec a) { return std::sqrt(dot(a, a)); }
inline EpochVec normalize(EpochVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : EpochVec{0, 0, 0}; }
inline EpochVec lerp(EpochVec a, EpochVec b, float t) { return a + (b - a) * t; }

// FrameVec: 3-component vector helpers.
struct FrameVec { float x, y, z; };
inline FrameVec operator+(FrameVec a, FrameVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVec operator-(FrameVec a, FrameVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVec operator*(FrameVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVec a, FrameVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVec cross(FrameVec a, FrameVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVec a) { return std::sqrt(dot(a, a)); }
inline FrameVec normalize(FrameVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : FrameVec{0, 0, 0}; }
inline FrameVec lerp(FrameVec a, FrameVec b, float t) { return a + (b - a) * t; }

// IslandDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct IslandDecoder {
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

// CursorLayoutMt: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemCursorLayoutMt { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveCursorLayoutMt(ItemCursorLayoutMt* items, size_t n, float avail, float gap = 2.0f) {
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

// LaneSinkOrdered: ring of formatted log records; oldest overwritten when full.
class LaneSinkOrdered {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ReplicaDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ReplicaDecoder {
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

// SlotLayoutLite: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemSlotLayoutLite { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveSlotLayoutLite(ItemSlotLayoutLite* items, size_t n, float avail, float gap = 8.0f) {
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

// IslandLayoutLinear: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemIslandLayoutLinear { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveIslandLayoutLinear(ItemIslandLayoutLinear* items, size_t n, float avail, float gap = 2.0f) {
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

// IslandDecoderDense: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct IslandDecoderDense {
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

// LaneTableSparse: reflected CRC table for polynomial 0x511549AB.
static const uint32_t kLaneTableSparse[256] = {
    0x00000000u, 0x7D68C651u, 0x58FB1FF5u, 0x2593D9A4u, 0x13DCACBDu, 0x6EB46AECu,
    0x4B27B348u, 0x364F7519u, 0x27B9597Au, 0x5AD19F2Bu, 0x7F42468Fu, 0x022A80DEu,
    0x3465F5C7u, 0x490D3396u, 0x6C9EEA32u, 0x11F62C63u, 0x4F72B2F4u, 0x321A74A5u,
    0x1789AD01u, 0x6AE16B50u, 0x5CAE1E49u, 0x21C6D818u, 0x045501BCu, 0x793DC7EDu,
    0x68CBEB8Eu, 0x15A32DDFu, 0x3030F47Bu, 0x4D58322Au, 0x7B174733u, 0x067F8162u,
    0x23EC58C6u, 0x5E849E97u, 0x3CCFF6BFu, 0x41A730EEu, 0x6434E94Au, 0x195C2F1Bu,
    0x2F135A02u, 0x527B9C53u, 0x77E845F7u, 0x0A8083A6u, 0x1B76AFC5u, 0x661E6994u,
    0x438DB030u, 0x3EE57661u, 0x08AA0378u, 0x75C2C529u, 0x50511C8Du, 0x2D39DADCu,
    0x73BD444Bu, 0x0ED5821Au, 0x2B465BBEu, 0x562E9DEFu, 0x6061E8F6u, 0x1D092EA7u,
    0x389AF703u, 0x45F23152u, 0x54041D31u, 0x296CDB60u, 0x0CFF02C4u, 0x7197C495u,
    0x47D8B18Cu, 0x3AB077DDu, 0x1F23AE79u, 0x624B6828u, 0x799FED7Eu, 0x04F72B2Fu,
    0x2164F28Bu, 0x5C0C34DAu, 0x6A4341C3u, 0x172B8792u, 0x32B85E36u, 0x4FD09867u,
    0x5E26B404u, 0x234E7255u, 0x06DDABF1u, 0x7BB56DA0u, 0x4DFA18B9u, 0x3092DEE8u,
    0x1501074Cu, 0x6869C11Du, 0x36ED5F8Au, 0x4B8599DBu, 0x6E16407Fu, 0x137E862Eu,
    0x2531F337u, 0x58593566u, 0x7DCAECC2u, 0x00A22A93u, 0x115406F0u, 0x6C3CC0A1u,
    0x49AF1905u, 0x34C7DF54u, 0x0288AA4Du, 0x7FE06C1Cu, 0x5A73B5B8u, 0x271B73E9u,
    0x45501BC1u, 0x3838DD90u, 0x1DAB0434u, 0x60C3C265u, 0x568CB77Cu, 0x2BE4712Du,
    0x0E77A889u, 0x731F6ED8u, 0x62E942BBu, 0x1F8184EAu, 0x3A125D4Eu, 0x477A9B1Fu,
    0x7135EE06u, 0x0C5D2857u, 0x29CEF1F3u, 0x54A637A2u, 0x0A22A935u, 0x774A6F64u,
    0x52D9B6C0u, 0x2FB17091u, 0x19FE0588u, 0x6496C3D9u, 0x41051A7Du, 0x3C6DDC2Cu,
    0x2D9BF04Fu, 0x50F3361Eu, 0x7560EFBAu, 0x080829EBu, 0x3E475CF2u, 0x432F9AA3u,
    0x66BC4307u, 0x1BD48556u, 0x511549ABu, 0x2C7D8FFAu, 0x09EE565Eu, 0x7486900Fu,
    0x42C9E516u, 0x3FA12347u, 0x1A32FAE3u, 0x675A3CB2u, 0x76AC10D1u, 0x0BC4D680u,
    0x2E570F24u, 0x533FC975u, 0x6570BC6Cu, 0x18187A3Du, 0x3D8BA399u, 0x40E365C8u,
    0x1E67FB5Fu, 0x630F3D0Eu, 0x469CE4AAu, 0x3BF422FBu, 0x0DBB57E2u, 0x70D391B3u,
    0x55404817u, 0x28288E46u, 0x39DEA225u, 0x44B66474u, 0x6125BDD0u, 0x1C4D7B81u,
    0x2A020E98u, 0x576AC8C9u, 0x72F9116Du, 0x0F91D73Cu, 0x6DDABF14u, 0x10B27945u,
    0x3521A0E1u, 0x484966B0u, 0x7E0613A9u, 0x036ED5F8u, 0x26FD0C5Cu, 0x5B95CA0Du,
    0x4A63E66Eu, 0x370B203Fu, 0x1298F99Bu, 0x6FF03FCAu, 0x59BF4AD3u, 0x24D78C82u,
    0x01445526u, 0x7C2C9377u, 0x22A80DE0u, 0x5FC0CBB1u, 0x7A531215u, 0x073BD444u,
    0x3174A15Du, 0x4C1C670Cu, 0x698FBEA8u, 0x14E778F9u, 0x0511549Au, 0x787992CBu,
    0x5DEA4B6Fu, 0x20828D3Eu, 0x16CDF827u, 0x6BA53E76u, 0x4E36E7D2u, 0x335E2183u,
    0x288AA4D5u, 0x55E26284u, 0x7071BB20u, 0x0D197D71u, 0x3B560868u, 0x463ECE39u,
    0x63AD179Du, 0x1EC5D1CCu, 0x0F33FDAFu, 0x725B3BFEu, 0x57C8E25Au, 0x2AA0240Bu,
    0x1CEF5112u, 0x61879743u, 0x44144EE7u, 0x397C88B6u, 0x67F81621u, 0x1A90D070u,
    0x3F0309D4u, 0x426BCF85u, 0x7424BA9Cu, 0x094C7CCDu, 0x2CDFA569u, 0x51B76338u,
    0x40414F5Bu, 0x3D29890Au, 0x18BA50AEu, 0x65D296FFu, 0x539DE3E6u, 0x2EF525B7u,
    0x0B66FC13u, 0x760E3A42u, 0x1445526Au, 0x692D943Bu, 0x4CBE4D9Fu, 0x31D68BCEu,
    0x0799FED7u, 0x7AF13886u, 0x5F62E122u, 0x220A2773u, 0x33FC0B10u, 0x4E94CD41u,
    0x6B0714E5u, 0x166FD2B4u, 0x2020A7ADu, 0x5D4861FCu, 0x78DBB858u, 0x05B37E09u,
    0x5B37E09Eu, 0x265F26CFu, 0x03CCFF6Bu, 0x7EA4393Au, 0x48EB4C23u, 0x35838A72u,
    0x101053D6u, 0x6D789587u, 0x7C8EB9E4u, 0x01E67FB5u, 0x2475A611u, 0x591D6040u,
    0x6F521559u, 0x123AD308u, 0x37A90AACu, 0x4AC1CCFDu,
};
inline uint32_t crcLaneTableSparse(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLaneTableSparse[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::ui
