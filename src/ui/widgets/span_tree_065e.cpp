// src/ui/widgets/span_tree_065e.cpp
// ath engine 41.30-beta -- ui/widgets
#include <cstdlib>
#include <thread>
#include <new>
#include <cmath>
#include <memory>

namespace ath::ui {

static constexpr const char* kBuild_065e = "41.30-beta";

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

// BatchTable: reflected CRC table for polynomial 0xCB20051D.
static const uint32_t kBatchTable[256] = {
    0x00000000u, 0x53BBC3FFu, 0xA77787FEu, 0xF4CC4401u, 0xD8AF05C7u, 0x8B14C638u,
    0x7FD88239u, 0x2C6341C6u, 0x271E01B5u, 0x74A5C24Au, 0x8069864Bu, 0xD3D245B4u,
    0xFFB10472u, 0xAC0AC78Du, 0x58C6838Cu, 0x0B7D4073u, 0x4E3C036Au, 0x1D87C095u,
    0xE94B8494u, 0xBAF0476Bu, 0x969306ADu, 0xC528C552u, 0x31E48153u, 0x625F42ACu,
    0x692202DFu, 0x3A99C120u, 0xCE558521u, 0x9DEE46DEu, 0xB18D0718u, 0xE236C4E7u,
    0x16FA80E6u, 0x45414319u, 0x9C7806D4u, 0xCFC3C52Bu, 0x3B0F812Au, 0x68B442D5u,
    0x44D70313u, 0x176CC0ECu, 0xE3A084EDu, 0xB01B4712u, 0xBB660761u, 0xE8DDC49Eu,
    0x1C11809Fu, 0x4FAA4360u, 0x63C902A6u, 0x3072C159u, 0xC4BE8558u, 0x970546A7u,
    0xD24405BEu, 0x81FFC641u, 0x75338240u, 0x268841BFu, 0x0AEB0079u, 0x5950C386u,
    0xAD9C8787u, 0xFE274478u, 0xF55A040Bu, 0xA6E1C7F4u, 0x522D83F5u, 0x0196400Au,
    0x2DF501CCu, 0x7E4EC233u, 0x8A828632u, 0xD93945CDu, 0xAEB00793u, 0xFD0BC46Cu,
    0x09C7806Du, 0x5A7C4392u, 0x761F0254u, 0x25A4C1ABu, 0xD16885AAu, 0x82D34655u,
    0x89AE0626u, 0xDA15C5D9u, 0x2ED981D8u, 0x7D624227u, 0x510103E1u, 0x02BAC01Eu,
    0xF676841Fu, 0xA5CD47E0u, 0xE08C04F9u, 0xB337C706u, 0x47FB8307u, 0x144040F8u,
    0x3823013Eu, 0x6B98C2C1u, 0x9F5486C0u, 0xCCEF453Fu, 0xC792054Cu, 0x9429C6B3u,
    0x60E582B2u, 0x335E414Du, 0x1F3D008Bu, 0x4C86C374u, 0xB84A8775u, 0xEBF1448Au,
    0x32C80147u, 0x6173C2B8u, 0x95BF86B9u, 0xC6044546u, 0xEA670480u, 0xB9DCC77Fu,
    0x4D10837Eu, 0x1EAB4081u, 0x15D600F2u, 0x466DC30Du, 0xB2A1870Cu, 0xE11A44F3u,
    0xCD790535u, 0x9EC2C6CAu, 0x6A0E82CBu, 0x39B54134u, 0x7CF4022Du, 0x2F4FC1D2u,
    0xDB8385D3u, 0x8838462Cu, 0xA45B07EAu, 0xF7E0C415u, 0x032C8014u, 0x509743EBu,
    0x5BEA0398u, 0x0851C067u, 0xFC9D8466u, 0xAF264799u, 0x8345065Fu, 0xD0FEC5A0u,
    0x243281A1u, 0x7789425Eu, 0xCB20051Du, 0x989BC6E2u, 0x6C5782E3u, 0x3FEC411Cu,
    0x138F00DAu, 0x4034C325u, 0xB4F88724u, 0xE74344DBu, 0xEC3E04A8u, 0xBF85C757u,
    0x4B498356u, 0x18F240A9u, 0x3491016Fu, 0x672AC290u, 0x93E68691u, 0xC05D456Eu,
    0x851C0677u, 0xD6A7C588u, 0x226B8189u, 0x71D04276u, 0x5DB303B0u, 0x0E08C04Fu,
    0xFAC4844Eu, 0xA97F47B1u, 0xA20207C2u, 0xF1B9C43Du, 0x0575803Cu, 0x56CE43C3u,
    0x7AAD0205u, 0x2916C1FAu, 0xDDDA85FBu, 0x8E614604u, 0x575803C9u, 0x04E3C036u,
    0xF02F8437u, 0xA39447C8u, 0x8FF7060Eu, 0xDC4CC5F1u, 0x288081F0u, 0x7B3B420Fu,
    0x7046027Cu, 0x23FDC183u, 0xD7318582u, 0x848A467Du, 0xA8E907BBu, 0xFB52C444u,
    0x0F9E8045u, 0x5C2543BAu, 0x196400A3u, 0x4ADFC35Cu, 0xBE13875Du, 0xEDA844A2u,
    0xC1CB0564u, 0x9270C69Bu, 0x66BC829Au, 0x35074165u, 0x3E7A0116u, 0x6DC1C2E9u,
    0x990D86E8u, 0xCAB64517u, 0xE6D504D1u, 0xB56EC72Eu, 0x41A2832Fu, 0x121940D0u,
    0x6590028Eu, 0x362BC171u, 0xC2E78570u, 0x915C468Fu, 0xBD3F0749u, 0xEE84C4B6u,
    0x1A4880B7u, 0x49F34348u, 0x428E033Bu, 0x1135C0C4u, 0xE5F984C5u, 0xB642473Au,
    0x9A2106FCu, 0xC99AC503u, 0x3D568102u, 0x6EED42FDu, 0x2BAC01E4u, 0x7817C21Bu,
    0x8CDB861Au, 0xDF6045E5u, 0xF3030423u, 0xA0B8C7DCu, 0x547483DDu, 0x07CF4022u,
    0x0CB20051u, 0x5F09C3AEu, 0xABC587AFu, 0xF87E4450u, 0xD41D0596u, 0x87A6C669u,
    0x736A8268u, 0x20D14197u, 0xF9E8045Au, 0xAA53C7A5u, 0x5E9F83A4u, 0x0D24405Bu,
    0x2147019Du, 0x72FCC262u, 0x86308663u, 0xD58B459Cu, 0xDEF605EFu, 0x8D4DC610u,
    0x79818211u, 0x2A3A41EEu, 0x06590028u, 0x55E2C3D7u, 0xA12E87D6u, 0xF2954429u,
    0xB7D40730u, 0xE46FC4CFu, 0x10A380CEu, 0x43184331u, 0x6F7B02F7u, 0x3CC0C108u,
    0xC80C8509u, 0x9BB746F6u, 0x90CA0685u, 0xC371C57Au, 0x37BD817Bu, 0x64064284u,
    0x48650342u, 0x1BDEC0BDu, 0xEF1284BCu, 0xBCA94743u,
};
inline uint32_t crcBatchTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBatchTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// PacketLayoutSparse: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemPacketLayoutSparse { float basis, grow, shrink, minSize, maxSize, out; };
inline float solvePacketLayoutSparse(ItemPacketLayoutSparse* items, size_t n, float avail, float gap = 2.0f) {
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

// TicketSink: ring of formatted log records; oldest overwritten when full.
class TicketSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 512];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 512 ? head_ : 512; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// AnchorDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct AnchorDecoder {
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

// ShardVecLocal: 3-component vector helpers.
struct ShardVecLocal { float x, y, z; };
inline ShardVecLocal operator+(ShardVecLocal a, ShardVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVecLocal operator-(ShardVecLocal a, ShardVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVecLocal operator*(ShardVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVecLocal a, ShardVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVecLocal cross(ShardVecLocal a, ShardVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVecLocal a) { return std::sqrt(dot(a, a)); }
inline ShardVecLocal normalize(ShardVecLocal a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ShardVecLocal{0, 0, 0}; }
inline ShardVecLocal lerp(ShardVecLocal a, ShardVecLocal b, float t) { return a + (b - a) * t; }

inline uint32_t hashIslandMixEx(const void* data, size_t n, uint32_t seed = 0xEF09050Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x5898B457u; k = (k << 11) | (k >> 21); k *= 0x561A9C61u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x2495A249u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x5898B457u; t = (t << 11) | (t >> 21); t *= 0x561A9C61u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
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

// ProbeDecoderEx: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ProbeDecoderEx {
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

// BoneDecoderMt: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct BoneDecoderMt {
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

inline uint32_t hashBoneMixEx(const void* data, size_t n, uint32_t seed = 0x5C4C6A9Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xFBB7918Bu; k = (k << 15) | (k >> 17); k *= 0xBE79C7F9u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x4FDB9829u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xFBB7918Bu; t = (t << 15) | (t >> 17); t *= 0xBE79C7F9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PixelVecShared: 3-component vector helpers.
struct PixelVecShared { float x, y, z; };
inline PixelVecShared operator+(PixelVecShared a, PixelVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVecShared operator-(PixelVecShared a, PixelVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVecShared operator*(PixelVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVecShared a, PixelVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVecShared cross(PixelVecShared a, PixelVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVecShared a) { return std::sqrt(dot(a, a)); }
inline PixelVecShared normalize(PixelVecShared a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : PixelVecShared{0, 0, 0}; }
inline PixelVecShared lerp(PixelVecShared a, PixelVecShared b, float t) { return a + (b - a) * t; }

// ShardDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ShardDecoder {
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

// SpanLayoutLite: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemSpanLayoutLite { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveSpanLayoutLite(ItemSpanLayoutLite* items, size_t n, float avail, float gap = 0.0f) {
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

// CursorDecoderLinear: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct CursorDecoderLinear {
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

// SocketDecoderSparse: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct SocketDecoderSparse {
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

// FrameLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemFrameLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveFrameLayout(ItemFrameLayout* items, size_t n, float avail, float gap = 4.0f) {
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

// BucketLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBucketLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBucketLayout(ItemBucketLayout* items, size_t n, float avail, float gap = 0.0f) {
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

// InputLayoutFast: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemInputLayoutFast { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveInputLayoutFast(ItemInputLayoutFast* items, size_t n, float avail, float gap = 8.0f) {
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

// BatchDecoderStable: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct BatchDecoderStable {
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

// ShardLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemShardLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveShardLayout(ItemShardLayout* items, size_t n, float avail, float gap = 0.0f) {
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

// PixelDecoderPacked: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct PixelDecoderPacked {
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

// LayerVec: 3-component vector helpers.
struct LayerVec { float x, y, z; };
inline LayerVec operator+(LayerVec a, LayerVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVec operator-(LayerVec a, LayerVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVec operator*(LayerVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVec a, LayerVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVec cross(LayerVec a, LayerVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVec a) { return std::sqrt(dot(a, a)); }
inline LayerVec normalize(LayerVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : LayerVec{0, 0, 0}; }
inline LayerVec lerp(LayerVec a, LayerVec b, float t) { return a + (b - a) * t; }

// BoneTable: reflected CRC table for polynomial 0xC6209D9F.
static const uint32_t kBoneTable[256] = {
    0x00000000u, 0xA7A4101Du, 0xC3091B05u, 0x64AD0B18u, 0x0A530D35u, 0xADF71D28u,
    0xC95A1630u, 0x6EFE062Du, 0x14A61A6Au, 0xB3020A77u, 0xD7AF016Fu, 0x700B1172u,
    0x1EF5175Fu, 0xB9510742u, 0xDDFC0C5Au, 0x7A581C47u, 0x294C34D4u, 0x8EE824C9u,
    0xEA452FD1u, 0x4DE13FCCu, 0x231F39E1u, 0x84BB29FCu, 0xE01622E4u, 0x47B232F9u,
    0x3DEA2EBEu, 0x9A4E3EA3u, 0xFEE335BBu, 0x594725A6u, 0x37B9238Bu, 0x901D3396u,
    0xF4B0388Eu, 0x53142893u, 0x529869A8u, 0xF53C79B5u, 0x919172ADu, 0x363562B0u,
    0x58CB649Du, 0xFF6F7480u, 0x9BC27F98u, 0x3C666F85u, 0x463E73C2u, 0xE19A63DFu,
    0x853768C7u, 0x229378DAu, 0x4C6D7EF7u, 0xEBC96EEAu, 0x8F6465F2u, 0x28C075EFu,
    0x7BD45D7Cu, 0xDC704D61u, 0xB8DD4679u, 0x1F795664u, 0x71875049u, 0xD6234054u,
    0xB28E4B4Cu, 0x152A5B51u, 0x6F724716u, 0xC8D6570Bu, 0xAC7B5C13u, 0x0BDF4C0Eu,
    0x65214A23u, 0xC2855A3Eu, 0xA6285126u, 0x018C413Bu, 0xA530D350u, 0x0294C34Du,
    0x6639C855u, 0xC19DD848u, 0xAF63DE65u, 0x08C7CE78u, 0x6C6AC560u, 0xCBCED57Du,
    0xB196C93Au, 0x1632D927u, 0x729FD23Fu, 0xD53BC222u, 0xBBC5C40Fu, 0x1C61D412u,
    0x78CCDF0Au, 0xDF68CF17u, 0x8C7CE784u, 0x2BD8F799u, 0x4F75FC81u, 0xE8D1EC9Cu,
    0x862FEAB1u, 0x218BFAACu, 0x4526F1B4u, 0xE282E1A9u, 0x98DAFDEEu, 0x3F7EEDF3u,
    0x5BD3E6EBu, 0xFC77F6F6u, 0x9289F0DBu, 0x352DE0C6u, 0x5180EBDEu, 0xF624FBC3u,
    0xF7A8BAF8u, 0x500CAAE5u, 0x34A1A1FDu, 0x9305B1E0u, 0xFDFBB7CDu, 0x5A5FA7D0u,
    0x3EF2ACC8u, 0x9956BCD5u, 0xE30EA092u, 0x44AAB08Fu, 0x2007BB97u, 0x87A3AB8Au,
    0xE95DADA7u, 0x4EF9BDBAu, 0x2A54B6A2u, 0x8DF0A6BFu, 0xDEE48E2Cu, 0x79409E31u,
    0x1DED9529u, 0xBA498534u, 0xD4B78319u, 0x73139304u, 0x17BE981Cu, 0xB01A8801u,
    0xCA429446u, 0x6DE6845Bu, 0x094B8F43u, 0xAEEF9F5Eu, 0xC0119973u, 0x67B5896Eu,
    0x03188276u, 0xA4BC926Bu, 0xC6209D9Fu, 0x61848D82u, 0x0529869Au, 0xA28D9687u,
    0xCC7390AAu, 0x6BD780B7u, 0x0F7A8BAFu, 0xA8DE9BB2u, 0xD28687F5u, 0x752297E8u,
    0x118F9CF0u, 0xB62B8CEDu, 0xD8D58AC0u, 0x7F719ADDu, 0x1BDC91C5u, 0xBC7881D8u,
    0xEF6CA94Bu, 0x48C8B956u, 0x2C65B24Eu, 0x8BC1A253u, 0xE53FA47Eu, 0x429BB463u,
    0x2636BF7Bu, 0x8192AF66u, 0xFBCAB321u, 0x5C6EA33Cu, 0x38C3A824u, 0x9F67B839u,
    0xF199BE14u, 0x563DAE09u, 0x3290A511u, 0x9534B50Cu, 0x94B8F437u, 0x331CE42Au,
    0x57B1EF32u, 0xF015FF2Fu, 0x9EEBF902u, 0x394FE91Fu, 0x5DE2E207u, 0xFA46F21Au,
    0x801EEE5Du, 0x27BAFE40u, 0x4317F558u, 0xE4B3E545u, 0x8A4DE368u, 0x2DE9F375u,
    0x4944F86Du, 0xEEE0E870u, 0xBDF4C0E3u, 0x1A50D0FEu, 0x7EFDDBE6u, 0xD959CBFBu,
    0xB7A7CDD6u, 0x1003DDCBu, 0x74AED6D3u, 0xD30AC6CEu, 0xA952DA89u, 0x0EF6CA94u,
    0x6A5BC18Cu, 0xCDFFD191u, 0xA301D7BCu, 0x04A5C7A1u, 0x6008CCB9u, 0xC7ACDCA4u,
    0x63104ECFu, 0xC4B45ED2u, 0xA01955CAu, 0x07BD45D7u, 0x694343FAu, 0xCEE753E7u,
    0xAA4A58FFu, 0x0DEE48E2u, 0x77B654A5u, 0xD01244B8u, 0xB4BF4FA0u, 0x131B5FBDu,
    0x7DE55990u, 0xDA41498Du, 0xBEEC4295u, 0x19485288u, 0x4A5C7A1Bu, 0xEDF86A06u,
    0x8955611Eu, 0x2EF17103u, 0x400F772Eu, 0xE7AB6733u, 0x83066C2Bu, 0x24A27C36u,
    0x5EFA6071u, 0xF95E706Cu, 0x9DF37B74u, 0x3A576B69u, 0x54A96D44u, 0xF30D7D59u,
    0x97A07641u, 0x3004665Cu, 0x31882767u, 0x962C377Au, 0xF2813C62u, 0x55252C7Fu,
    0x3BDB2A52u, 0x9C7F3A4Fu, 0xF8D23157u, 0x5F76214Au, 0x252E3D0Du, 0x828A2D10u,
    0xE6272608u, 0x41833615u, 0x2F7D3038u, 0x88D92025u, 0xEC742B3Du, 0x4BD03B20u,
    0x18C413B3u, 0xBF6003AEu, 0xDBCD08B6u, 0x7C6918ABu, 0x12971E86u, 0xB5330E9Bu,
    0xD19E0583u, 0x763A159Eu, 0x0C6209D9u, 0xABC619C4u, 0xCF6B12DCu, 0x68CF02C1u,
    0x063104ECu, 0xA19514F1u, 0xC5381FE9u, 0x629C0FF4u,
};
inline uint32_t crcBoneTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBoneTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// BatchLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBatchLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBatchLayout(ItemBatchLayout* items, size_t n, float avail, float gap = 0.0f) {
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

// PacketDecoderLinear: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct PacketDecoderLinear {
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

// BoneDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct BoneDecoder {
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

// FrameTable: reflected CRC table for polynomial 0x5B9045D9.
static const uint32_t kFrameTable[256] = {
    0x00000000u, 0x5D2CA236u, 0x0D79CFDFu, 0x50556DE9u, 0x1AF39FBEu, 0x47DF3D88u,
    0x178A5061u, 0x4AA6F257u, 0x35E73F7Cu, 0x68CB9D4Au, 0x389EF0A3u, 0x65B25295u,
    0x2F14A0C2u, 0x723802F4u, 0x226D6F1Du, 0x7F41CD2Bu, 0x6BCE7EF8u, 0x36E2DCCEu,
    0x66B7B127u, 0x3B9B1311u, 0x713DE146u, 0x2C114370u, 0x7C442E99u, 0x21688CAFu,
    0x5E294184u, 0x0305E3B2u, 0x53508E5Bu, 0x0E7C2C6Du, 0x44DADE3Au, 0x19F67C0Cu,
    0x49A311E5u, 0x148FB3D3u, 0x60BC7643u, 0x3D90D475u, 0x6DC5B99Cu, 0x30E91BAAu,
    0x7A4FE9FDu, 0x27634BCBu, 0x77362622u, 0x2A1A8414u, 0x555B493Fu, 0x0877EB09u,
    0x582286E0u, 0x050E24D6u, 0x4FA8D681u, 0x128474B7u, 0x42D1195Eu, 0x1FFDBB68u,
    0x0B7208BBu, 0x565EAA8Du, 0x060BC764u, 0x5B276552u, 0x11819705u, 0x4CAD3533u,
    0x1CF858DAu, 0x41D4FAECu, 0x3E9537C7u, 0x63B995F1u, 0x33ECF818u, 0x6EC05A2Eu,
    0x2466A879u, 0x794A0A4Fu, 0x291F67A6u, 0x7433C590u, 0x76586735u, 0x2B74C503u,
    0x7B21A8EAu, 0x260D0ADCu, 0x6CABF88Bu, 0x31875ABDu, 0x61D23754u, 0x3CFE9562u,
    0x43BF5849u, 0x1E93FA7Fu, 0x4EC69796u, 0x13EA35A0u, 0x594CC7F7u, 0x046065C1u,
    0x54350828u, 0x0919AA1Eu, 0x1D9619CDu, 0x40BABBFBu, 0x10EFD612u, 0x4DC37424u,
    0x07658673u, 0x5A492445u, 0x0A1C49ACu, 0x5730EB9Au, 0x287126B1u, 0x755D8487u,
    0x2508E96Eu, 0x78244B58u, 0x3282B90Fu, 0x6FAE1B39u, 0x3FFB76D0u, 0x62D7D4E6u,
    0x16E41176u, 0x4BC8B340u, 0x1B9DDEA9u, 0x46B17C9Fu, 0x0C178EC8u, 0x513B2CFEu,
    0x016E4117u, 0x5C42E321u, 0x23032E0Au, 0x7E2F8C3Cu, 0x2E7AE1D5u, 0x735643E3u,
    0x39F0B1B4u, 0x64DC1382u, 0x34897E6Bu, 0x69A5DC5Du, 0x7D2A6F8Eu, 0x2006CDB8u,
    0x7053A051u, 0x2D7F0267u, 0x67D9F030u, 0x3AF55206u, 0x6AA03FEFu, 0x378C9DD9u,
    0x48CD50F2u, 0x15E1F2C4u, 0x45B49F2Du, 0x18983D1Bu, 0x523ECF4Cu, 0x0F126D7Au,
    0x5F470093u, 0x026BA2A5u, 0x5B9045D9u, 0x06BCE7EFu, 0x56E98A06u, 0x0BC52830u,
    0x4163DA67u, 0x1C4F7851u, 0x4C1A15B8u, 0x1136B78Eu, 0x6E777AA5u, 0x335BD893u,
    0x630EB57Au, 0x3E22174Cu, 0x7484E51Bu, 0x29A8472Du, 0x79FD2AC4u, 0x24D188F2u,
    0x305E3B21u, 0x6D729917u, 0x3D27F4FEu, 0x600B56C8u, 0x2AADA49Fu, 0x778106A9u,
    0x27D46B40u, 0x7AF8C976u, 0x05B9045Du, 0x5895A66Bu, 0x08C0CB82u, 0x55EC69B4u,
    0x1F4A9BE3u, 0x426639D5u, 0x1233543Cu, 0x4F1FF60Au, 0x3B2C339Au, 0x660091ACu,
    0x3655FC45u, 0x6B795E73u, 0x21DFAC24u, 0x7CF30E12u, 0x2CA663FBu, 0x718AC1CDu,
    0x0ECB0CE6u, 0x53E7AED0u, 0x03B2C339u, 0x5E9E610Fu, 0x14389358u, 0x4914316Eu,
    0x19415C87u, 0x446DFEB1u, 0x50E24D62u, 0x0DCEEF54u, 0x5D9B82BDu, 0x00B7208Bu,
    0x4A11D2DCu, 0x173D70EAu, 0x47681D03u, 0x1A44BF35u, 0x6505721Eu, 0x3829D028u,
    0x687CBDC1u, 0x35501FF7u, 0x7FF6EDA0u, 0x22DA4F96u, 0x728F227Fu, 0x2FA38049u,
    0x2DC822ECu, 0x70E480DAu, 0x20B1ED33u, 0x7D9D4F05u, 0x373BBD52u, 0x6A171F64u,
    0x3A42728Du, 0x676ED0BBu, 0x182F1D90u, 0x4503BFA6u, 0x1556D24Fu, 0x487A7079u,
    0x02DC822Eu, 0x5FF02018u, 0x0FA54DF1u, 0x5289EFC7u, 0x46065C14u, 0x1B2AFE22u,
    0x4B7F93CBu, 0x165331FDu, 0x5CF5C3AAu, 0x01D9619Cu, 0x518C0C75u, 0x0CA0AE43u,
    0x73E16368u, 0x2ECDC15Eu, 0x7E98ACB7u, 0x23B40E81u, 0x6912FCD6u, 0x343E5EE0u,
    0x646B3309u, 0x3947913Fu, 0x4D7454AFu, 0x1058F699u, 0x400D9B70u, 0x1D213946u,
    0x5787CB11u, 0x0AAB6927u, 0x5AFE04CEu, 0x07D2A6F8u, 0x78936BD3u, 0x25BFC9E5u,
    0x75EAA40Cu, 0x28C6063Au, 0x6260F46Du, 0x3F4C565Bu, 0x6F193BB2u, 0x32359984u,
    0x26BA2A57u, 0x7B968861u, 0x2BC3E588u, 0x76EF47BEu, 0x3C49B5E9u, 0x616517DFu,
    0x31307A36u, 0x6C1CD800u, 0x135D152Bu, 0x4E71B71Du, 0x1E24DAF4u, 0x430878C2u,
    0x09AE8A95u, 0x548228A3u, 0x04D7454Au, 0x59FBE77Cu,
};
inline uint32_t crcFrameTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFrameTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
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

// FenceLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemFenceLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveFenceLayout(ItemFenceLayout* items, size_t n, float avail, float gap = 8.0f) {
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
