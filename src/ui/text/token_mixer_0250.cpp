// src/ui/text/token_mixer_0250.cpp
// ath engine 41.30-beta -- ui/text
#include <string>
#include <cstdlib>
#include <cmath>
#include <cstring>
#include <memory>
#include <atomic>

namespace ath::ui {

static constexpr const char* kBuild_0250 = "41.30-beta";

// SocketDecoderMt: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct SocketDecoderMt {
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

// CursorLayoutLinear: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemCursorLayoutLinear { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveCursorLayoutLinear(ItemCursorLayoutLinear* items, size_t n, float avail, float gap = 8.0f) {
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

inline uint32_t hashCellMixMt(const void* data, size_t n, uint32_t seed = 0x3987839Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xCE903819u; k = (k << 15) | (k >> 17); k *= 0x1353035Bu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x1E9F8CC7u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xCE903819u; t = (t << 15) | (t >> 17); t *= 0x1353035Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TicketLayoutEx: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemTicketLayoutEx { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveTicketLayoutEx(ItemTicketLayoutEx* items, size_t n, float avail, float gap = 0.0f) {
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

// BatchVec: 3-component vector helpers.
struct BatchVec { float x, y, z; };
inline BatchVec operator+(BatchVec a, BatchVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BatchVec operator-(BatchVec a, BatchVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BatchVec operator*(BatchVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BatchVec a, BatchVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BatchVec cross(BatchVec a, BatchVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BatchVec a) { return std::sqrt(dot(a, a)); }
inline BatchVec normalize(BatchVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BatchVec{0, 0, 0}; }
inline BatchVec lerp(BatchVec a, BatchVec b, float t) { return a + (b - a) * t; }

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

// ContactDecoderLite: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ContactDecoderLite {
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

// IslandDecoderEx: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct IslandDecoderEx {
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

// ProbeLayoutLite: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemProbeLayoutLite { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveProbeLayoutLite(ItemProbeLayoutLite* items, size_t n, float avail, float gap = 4.0f) {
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

// PacketLayoutEx: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemPacketLayoutEx { float basis, grow, shrink, minSize, maxSize, out; };
inline float solvePacketLayoutEx(ItemPacketLayoutEx* items, size_t n, float avail, float gap = 2.0f) {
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

// ChunkTable: reflected CRC table for polynomial 0xB5CA55F3.
static const uint32_t kChunkTable[256] = {
    0x00000000u, 0x86E19292u, 0x66578EC3u, 0xE0B61C51u, 0xCCAF1D86u, 0x4A4E8F14u,
    0xAAF89345u, 0x2C1901D7u, 0xF2CA90EBu, 0x742B0279u, 0x949D1E28u, 0x127C8CBAu,
    0x3E658D6Du, 0xB8841FFFu, 0x583203AEu, 0xDED3913Cu, 0x8E018A31u, 0x08E018A3u,
    0xE85604F2u, 0x6EB79660u, 0x42AE97B7u, 0xC44F0525u, 0x24F91974u, 0xA2188BE6u,
    0x7CCB1ADAu, 0xFA2A8848u, 0x1A9C9419u, 0x9C7D068Bu, 0xB064075Cu, 0x368595CEu,
    0xD633899Fu, 0x50D21B0Du, 0x7797BF85u, 0xF1762D17u, 0x11C03146u, 0x9721A3D4u,
    0xBB38A203u, 0x3DD93091u, 0xDD6F2CC0u, 0x5B8EBE52u, 0x855D2F6Eu, 0x03BCBDFCu,
    0xE30AA1ADu, 0x65EB333Fu, 0x49F232E8u, 0xCF13A07Au, 0x2FA5BC2Bu, 0xA9442EB9u,
    0xF99635B4u, 0x7F77A726u, 0x9FC1BB77u, 0x192029E5u, 0x35392832u, 0xB3D8BAA0u,
    0x536EA6F1u, 0xD58F3463u, 0x0B5CA55Fu, 0x8DBD37CDu, 0x6D0B2B9Cu, 0xEBEAB90Eu,
    0xC7F3B8D9u, 0x41122A4Bu, 0xA1A4361Au, 0x2745A488u, 0xEF2F7F0Au, 0x69CEED98u,
    0x8978F1C9u, 0x0F99635Bu, 0x2380628Cu, 0xA561F01Eu, 0x45D7EC4Fu, 0xC3367EDDu,
    0x1DE5EFE1u, 0x9B047D73u, 0x7BB26122u, 0xFD53F3B0u, 0xD14AF267u, 0x57AB60F5u,
    0xB71D7CA4u, 0x31FCEE36u, 0x612EF53Bu, 0xE7CF67A9u, 0x07797BF8u, 0x8198E96Au,
    0xAD81E8BDu, 0x2B607A2Fu, 0xCBD6667Eu, 0x4D37F4ECu, 0x93E465D0u, 0x1505F742u,
    0xF5B3EB13u, 0x73527981u, 0x5F4B7856u, 0xD9AAEAC4u, 0x391CF695u, 0xBFFD6407u,
    0x98B8C08Fu, 0x1E59521Du, 0xFEEF4E4Cu, 0x780EDCDEu, 0x5417DD09u, 0xD2F64F9Bu,
    0x324053CAu, 0xB4A1C158u, 0x6A725064u, 0xEC93C2F6u, 0x0C25DEA7u, 0x8AC44C35u,
    0xA6DD4DE2u, 0x203CDF70u, 0xC08AC321u, 0x466B51B3u, 0x16B94ABEu, 0x9058D82Cu,
    0x70EEC47Du, 0xF60F56EFu, 0xDA165738u, 0x5CF7C5AAu, 0xBC41D9FBu, 0x3AA04B69u,
    0xE473DA55u, 0x629248C7u, 0x82245496u, 0x04C5C604u, 0x28DCC7D3u, 0xAE3D5541u,
    0x4E8B4910u, 0xC86ADB82u, 0xB5CA55F3u, 0x332BC761u, 0xD39DDB30u, 0x557C49A2u,
    0x79654875u, 0xFF84DAE7u, 0x1F32C6B6u, 0x99D35424u, 0x4700C518u, 0xC1E1578Au,
    0x21574BDBu, 0xA7B6D949u, 0x8BAFD89Eu, 0x0D4E4A0Cu, 0xEDF8565Du, 0x6B19C4CFu,
    0x3BCBDFC2u, 0xBD2A4D50u, 0x5D9C5101u, 0xDB7DC393u, 0xF764C244u, 0x718550D6u,
    0x91334C87u, 0x17D2DE15u, 0xC9014F29u, 0x4FE0DDBBu, 0xAF56C1EAu, 0x29B75378u,
    0x05AE52AFu, 0x834FC03Du, 0x63F9DC6Cu, 0xE5184EFEu, 0xC25DEA76u, 0x44BC78E4u,
    0xA40A64B5u, 0x22EBF627u, 0x0EF2F7F0u, 0x88136562u, 0x68A57933u, 0xEE44EBA1u,
    0x30977A9Du, 0xB676E80Fu, 0x56C0F45Eu, 0xD02166CCu, 0xFC38671Bu, 0x7AD9F589u,
    0x9A6FE9D8u, 0x1C8E7B4Au, 0x4C5C6047u, 0xCABDF2D5u, 0x2A0BEE84u, 0xACEA7C16u,
    0x80F37DC1u, 0x0612EF53u, 0xE6A4F302u, 0x60456190u, 0xBE96F0ACu, 0x3877623Eu,
    0xD8C17E6Fu, 0x5E20ECFDu, 0x7239ED2Au, 0xF4D87FB8u, 0x146E63E9u, 0x928FF17Bu,
    0x5AE52AF9u, 0xDC04B86Bu, 0x3CB2A43Au, 0xBA5336A8u, 0x964A377Fu, 0x10ABA5EDu,
    0xF01DB9BCu, 0x76FC2B2Eu, 0xA82FBA12u, 0x2ECE2880u, 0xCE7834D1u, 0x4899A643u,
    0x6480A794u, 0xE2613506u, 0x02D72957u, 0x8436BBC5u, 0xD4E4A0C8u, 0x5205325Au,
    0xB2B32E0Bu, 0x3452BC99u, 0x184BBD4Eu, 0x9EAA2FDCu, 0x7E1C338Du, 0xF8FDA11Fu,
    0x262E3023u, 0xA0CFA2B1u, 0x4079BEE0u, 0xC6982C72u, 0xEA812DA5u, 0x6C60BF37u,
    0x8CD6A366u, 0x0A3731F4u, 0x2D72957Cu, 0xAB9307EEu, 0x4B251BBFu, 0xCDC4892Du,
    0xE1DD88FAu, 0x673C1A68u, 0x878A0639u, 0x016B94ABu, 0xDFB80597u, 0x59599705u,
    0xB9EF8B54u, 0x3F0E19C6u, 0x13171811u, 0x95F68A83u, 0x754096D2u, 0xF3A10440u,
    0xA3731F4Du, 0x25928DDFu, 0xC524918Eu, 0x43C5031Cu, 0x6FDC02CBu, 0xE93D9059u,
    0x098B8C08u, 0x8F6A1E9Au, 0x51B98FA6u, 0xD7581D34u, 0x37EE0165u, 0xB10F93F7u,
    0x9D169220u, 0x1BF700B2u, 0xFB411CE3u, 0x7DA08E71u,
};
inline uint32_t crcChunkTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChunkTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::ui
