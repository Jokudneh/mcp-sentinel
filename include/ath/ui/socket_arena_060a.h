// include/ath/ui/socket_arena_060a.h
// ath engine 41.30-beta -- ui/ui
#pragma once
#include <cstring>
#include <new>
#include <cstdlib>
#include <algorithm>
#include <array>
#include <utility>
#include <vector>
#include <cstdint>

namespace ath::ui {

static constexpr const char* kBuild_060a = "41.30-beta";

// BucketLayoutShared: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBucketLayoutShared { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBucketLayoutShared(ItemBucketLayoutShared* items, size_t n, float avail, float gap = 2.0f) {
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

// ShardTableLocal: reflected CRC table for polynomial 0xFAA29459.
static const uint32_t kShardTableLocal[256] = {
    0x00000000u, 0xF0C266C7u, 0x14C1E53Du, 0xE40383FAu, 0x2983CA7Au, 0xD941ACBDu,
    0x3D422F47u, 0xCD804980u, 0x530794F4u, 0xA3C5F233u, 0x47C671C9u, 0xB704170Eu,
    0x7A845E8Eu, 0x8A463849u, 0x6E45BBB3u, 0x9E87DD74u, 0xA60F29E8u, 0x56CD4F2Fu,
    0xB2CECCD5u, 0x420CAA12u, 0x8F8CE392u, 0x7F4E8555u, 0x9B4D06AFu, 0x6B8F6068u,
    0xF508BD1Cu, 0x05CADBDBu, 0xE1C95821u, 0x110B3EE6u, 0xDC8B7766u, 0x2C4911A1u,
    0xC84A925Bu, 0x3888F49Cu, 0xB95B7B63u, 0x49991DA4u, 0xAD9A9E5Eu, 0x5D58F899u,
    0x90D8B119u, 0x601AD7DEu, 0x84195424u, 0x74DB32E3u, 0xEA5CEF97u, 0x1A9E8950u,
    0xFE9D0AAAu, 0x0E5F6C6Du, 0xC3DF25EDu, 0x331D432Au, 0xD71EC0D0u, 0x27DCA617u,
    0x1F54528Bu, 0xEF96344Cu, 0x0B95B7B6u, 0xFB57D171u, 0x36D798F1u, 0xC615FE36u,
    0x22167DCCu, 0xD2D41B0Bu, 0x4C53C67Fu, 0xBC91A0B8u, 0x58922342u, 0xA8504585u,
    0x65D00C05u, 0x95126AC2u, 0x7111E938u, 0x81D38FFFu, 0x87F3DE75u, 0x7731B8B2u,
    0x93323B48u, 0x63F05D8Fu, 0xAE70140Fu, 0x5EB272C8u, 0xBAB1F132u, 0x4A7397F5u,
    0xD4F44A81u, 0x24362C46u, 0xC035AFBCu, 0x30F7C97Bu, 0xFD7780FBu, 0x0DB5E63Cu,
    0xE9B665C6u, 0x19740301u, 0x21FCF79Du, 0xD13E915Au, 0x353D12A0u, 0xC5FF7467u,
    0x087F3DE7u, 0xF8BD5B20u, 0x1CBED8DAu, 0xEC7CBE1Du, 0x72FB6369u, 0x823905AEu,
    0x663A8654u, 0x96F8E093u, 0x5B78A913u, 0xABBACFD4u, 0x4FB94C2Eu, 0xBF7B2AE9u,
    0x3EA8A516u, 0xCE6AC3D1u, 0x2A69402Bu, 0xDAAB26ECu, 0x172B6F6Cu, 0xE7E909ABu,
    0x03EA8A51u, 0xF328EC96u, 0x6DAF31E2u, 0x9D6D5725u, 0x796ED4DFu, 0x89ACB218u,
    0x442CFB98u, 0xB4EE9D5Fu, 0x50ED1EA5u, 0xA02F7862u, 0x98A78CFEu, 0x6865EA39u,
    0x8C6669C3u, 0x7CA40F04u, 0xB1244684u, 0x41E62043u, 0xA5E5A3B9u, 0x5527C57Eu,
    0xCBA0180Au, 0x3B627ECDu, 0xDF61FD37u, 0x2FA39BF0u, 0xE223D270u, 0x12E1B4B7u,
    0xF6E2374Du, 0x0620518Au, 0xFAA29459u, 0x0A60F29Eu, 0xEE637164u, 0x1EA117A3u,
    0xD3215E23u, 0x23E338E4u, 0xC7E0BB1Eu, 0x3722DDD9u, 0xA9A500ADu, 0x5967666Au,
    0xBD64E590u, 0x4DA68357u, 0x8026CAD7u, 0x70E4AC10u, 0x94E72FEAu, 0x6425492Du,
    0x5CADBDB1u, 0xAC6FDB76u, 0x486C588Cu, 0xB8AE3E4Bu, 0x752E77CBu, 0x85EC110Cu,
    0x61EF92F6u, 0x912DF431u, 0x0FAA2945u, 0xFF684F82u, 0x1B6BCC78u, 0xEBA9AABFu,
    0x2629E33Fu, 0xD6EB85F8u, 0x32E80602u, 0xC22A60C5u, 0x43F9EF3Au, 0xB33B89FDu,
    0x57380A07u, 0xA7FA6CC0u, 0x6A7A2540u, 0x9AB84387u, 0x7EBBC07Du, 0x8E79A6BAu,
    0x10FE7BCEu, 0xE03C1D09u, 0x043F9EF3u, 0xF4FDF834u, 0x397DB1B4u, 0xC9BFD773u,
    0x2DBC5489u, 0xDD7E324Eu, 0xE5F6C6D2u, 0x1534A015u, 0xF13723EFu, 0x01F54528u,
    0xCC750CA8u, 0x3CB76A6Fu, 0xD8B4E995u, 0x28768F52u, 0xB6F15226u, 0x463334E1u,
    0xA230B71Bu, 0x52F2D1DCu, 0x9F72985Cu, 0x6FB0FE9Bu, 0x8BB37D61u, 0x7B711BA6u,
    0x7D514A2Cu, 0x8D932CEBu, 0x6990AF11u, 0x9952C9D6u, 0x54D28056u, 0xA410E691u,
    0x4013656Bu, 0xB0D103ACu, 0x2E56DED8u, 0xDE94B81Fu, 0x3A973BE5u, 0xCA555D22u,
    0x07D514A2u, 0xF7177265u, 0x1314F19Fu, 0xE3D69758u, 0xDB5E63C4u, 0x2B9C0503u,
    0xCF9F86F9u, 0x3F5DE03Eu, 0xF2DDA9BEu, 0x021FCF79u, 0xE61C4C83u, 0x16DE2A44u,
    0x8859F730u, 0x789B91F7u, 0x9C98120Du, 0x6C5A74CAu, 0xA1DA3D4Au, 0x51185B8Du,
    0xB51BD877u, 0x45D9BEB0u, 0xC40A314Fu, 0x34C85788u, 0xD0CBD472u, 0x2009B2B5u,
    0xED89FB35u, 0x1D4B9DF2u, 0xF9481E08u, 0x098A78CFu, 0x970DA5BBu, 0x67CFC37Cu,
    0x83CC4086u, 0x730E2641u, 0xBE8E6FC1u, 0x4E4C0906u, 0xAA4F8AFCu, 0x5A8DEC3Bu,
    0x620518A7u, 0x92C77E60u, 0x76C4FD9Au, 0x86069B5Du, 0x4B86D2DDu, 0xBB44B41Au,
    0x5F4737E0u, 0xAF855127u, 0x31028C53u, 0xC1C0EA94u, 0x25C3696Eu, 0xD5010FA9u,
    0x18814629u, 0xE84320EEu, 0x0C40A314u, 0xFC82C5D3u,
};
inline uint32_t crcShardTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kShardTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// BatchLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBatchLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBatchLayout(ItemBatchLayout* items, size_t n, float avail, float gap = 4.0f) {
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

// LayerLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemLayerLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveLayerLayout(ItemLayerLayout* items, size_t n, float avail, float gap = 4.0f) {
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

// SlotDecoderStable: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct SlotDecoderStable {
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

// TileVecPacked: 3-component vector helpers.
struct TileVecPacked { float x, y, z; };
inline TileVecPacked operator+(TileVecPacked a, TileVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TileVecPacked operator-(TileVecPacked a, TileVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TileVecPacked operator*(TileVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TileVecPacked a, TileVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TileVecPacked cross(TileVecPacked a, TileVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TileVecPacked a) { return std::sqrt(dot(a, a)); }
inline TileVecPacked normalize(TileVecPacked a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : TileVecPacked{0, 0, 0}; }
inline TileVecPacked lerp(TileVecPacked a, TileVecPacked b, float t) { return a + (b - a) * t; }

// FenceDecoderDense: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct FenceDecoderDense {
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

// BoneLayoutShared: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBoneLayoutShared { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBoneLayoutShared(ItemBoneLayoutShared* items, size_t n, float avail, float gap = 8.0f) {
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

// CursorSinkSparse: ring of formatted log records; oldest overwritten when full.
class CursorSinkSparse {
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

// CellLayoutLinear: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemCellLayoutLinear { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveCellLayoutLinear(ItemCellLayoutLinear* items, size_t n, float avail, float gap = 0.0f) {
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

// TileDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct TileDecoder {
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

// ChannelLayoutStable: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemChannelLayoutStable { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveChannelLayoutStable(ItemChannelLayoutStable* items, size_t n, float avail, float gap = 8.0f) {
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

// ChannelDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ChannelDecoder {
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

} // namespace ath::ui
