// include/ath/ui/bucket_tree_033b.h
// ath engine 41.30-beta -- ui/ui
#pragma once
#include <cstddef>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <atomic>
#include <array>
#include <memory>
#include <new>
#include <condition_variable>
#include <cstdint>
#include "ath/core/entry_index_0270.h"
#include "ath/render/shard_filter_0a93.h"

namespace ath::ui {

static constexpr const char* kBuild_033b = "41.30-beta";

// AnchorTable: reflected CRC table for polynomial 0x0B71BC51.
static const uint32_t kAnchorTable[256] = {
    0x00000000u, 0x0F70E65Du, 0x0802B419u, 0x07725244u, 0x06E61091u, 0x0996F6CCu,
    0x0EE4A488u, 0x019442D5u, 0x0DCC2122u, 0x02BCC77Fu, 0x05CE953Bu, 0x0ABE7366u,
    0x0B2A31B3u, 0x045AD7EEu, 0x032885AAu, 0x0C5863F7u, 0x0D7B3AE7u, 0x020BDCBAu,
    0x05798EFEu, 0x0A0968A3u, 0x0B9D2A76u, 0x04EDCC2Bu, 0x039F9E6Fu, 0x0CEF7832u,
    0x00B71BC5u, 0x0FC7FD98u, 0x08B5AFDCu, 0x07C54981u, 0x06510B54u, 0x0921ED09u,
    0x0E53BF4Du, 0x01235910u, 0x0C150D6Du, 0x0365EB30u, 0x0417B974u, 0x0B675F29u,
    0x0AF31DFCu, 0x0583FBA1u, 0x02F1A9E5u, 0x0D814FB8u, 0x01D92C4Fu, 0x0EA9CA12u,
    0x09DB9856u, 0x06AB7E0Bu, 0x073F3CDEu, 0x084FDA83u, 0x0F3D88C7u, 0x004D6E9Au,
    0x016E378Au, 0x0E1ED1D7u, 0x096C8393u, 0x061C65CEu, 0x0788271Bu, 0x08F8C146u,
    0x0F8A9302u, 0x00FA755Fu, 0x0CA216A8u, 0x03D2F0F5u, 0x04A0A2B1u, 0x0BD044ECu,
    0x0A440639u, 0x0534E064u, 0x0246B220u, 0x0D36547Du, 0x0EC96279u, 0x01B98424u,
    0x06CBD660u, 0x09BB303Du, 0x082F72E8u, 0x075F94B5u, 0x002DC6F1u, 0x0F5D20ACu,
    0x0305435Bu, 0x0C75A506u, 0x0B07F742u, 0x0477111Fu, 0x05E353CAu, 0x0A93B597u,
    0x0DE1E7D3u, 0x0291018Eu, 0x03B2589Eu, 0x0CC2BEC3u, 0x0BB0EC87u, 0x04C00ADAu,
    0x0554480Fu, 0x0A24AE52u, 0x0D56FC16u, 0x02261A4Bu, 0x0E7E79BCu, 0x010E9FE1u,
    0x067CCDA5u, 0x090C2BF8u, 0x0898692Du, 0x07E88F70u, 0x009ADD34u, 0x0FEA3B69u,
    0x02DC6F14u, 0x0DAC8949u, 0x0ADEDB0Du, 0x05AE3D50u, 0x043A7F85u, 0x0B4A99D8u,
    0x0C38CB9Cu, 0x03482DC1u, 0x0F104E36u, 0x0060A86Bu, 0x0712FA2Fu, 0x08621C72u,
    0x09F65EA7u, 0x0686B8FAu, 0x01F4EABEu, 0x0E840CE3u, 0x0FA755F3u, 0x00D7B3AEu,
    0x07A5E1EAu, 0x08D507B7u, 0x09414562u, 0x0631A33Fu, 0x0143F17Bu, 0x0E331726u,
    0x026B74D1u, 0x0D1B928Cu, 0x0A69C0C8u, 0x05192695u, 0x048D6440u, 0x0BFD821Du,
    0x0C8FD059u, 0x03FF3604u, 0x0B71BC51u, 0x04015A0Cu, 0x03730848u, 0x0C03EE15u,
    0x0D97ACC0u, 0x02E74A9Du, 0x059518D9u, 0x0AE5FE84u, 0x06BD9D73u, 0x09CD7B2Eu,
    0x0EBF296Au, 0x01CFCF37u, 0x005B8DE2u, 0x0F2B6BBFu, 0x085939FBu, 0x0729DFA6u,
    0x060A86B6u, 0x097A60EBu, 0x0E0832AFu, 0x0178D4F2u, 0x00EC9627u, 0x0F9C707Au,
    0x08EE223Eu, 0x079EC463u, 0x0BC6A794u, 0x04B641C9u, 0x03C4138Du, 0x0CB4F5D0u,
    0x0D20B705u, 0x02505158u, 0x0522031Cu, 0x0A52E541u, 0x0764B13Cu, 0x08145761u,
    0x0F660525u, 0x0016E378u, 0x0182A1ADu, 0x0EF247F0u, 0x098015B4u, 0x06F0F3E9u,
    0x0AA8901Eu, 0x05D87643u, 0x02AA2407u, 0x0DDAC25Au, 0x0C4E808Fu, 0x033E66D2u,
    0x044C3496u, 0x0B3CD2CBu, 0x0A1F8BDBu, 0x056F6D86u, 0x021D3FC2u, 0x0D6DD99Fu,
    0x0CF99B4Au, 0x03897D17u, 0x04FB2F53u, 0x0B8BC90Eu, 0x07D3AAF9u, 0x08A34CA4u,
    0x0FD11EE0u, 0x00A1F8BDu, 0x0135BA68u, 0x0E455C35u, 0x09370E71u, 0x0647E82Cu,
    0x05B8DE28u, 0x0AC83875u, 0x0DBA6A31u, 0x02CA8C6Cu, 0x035ECEB9u, 0x0C2E28E4u,
    0x0B5C7AA0u, 0x042C9CFDu, 0x0874FF0Au, 0x07041957u, 0x00764B13u, 0x0F06AD4Eu,
    0x0E92EF9Bu, 0x01E209C6u, 0x06905B82u, 0x09E0BDDFu, 0x08C3E4CFu, 0x07B30292u,
    0x00C150D6u, 0x0FB1B68Bu, 0x0E25F45Eu, 0x01551203u, 0x06274047u, 0x0957A61Au,
    0x050FC5EDu, 0x0A7F23B0u, 0x0D0D71F4u, 0x027D97A9u, 0x03E9D57Cu, 0x0C993321u,
    0x0BEB6165u, 0x049B8738u, 0x09ADD345u, 0x06DD3518u, 0x01AF675Cu, 0x0EDF8101u,
    0x0F4BC3D4u, 0x003B2589u, 0x074977CDu, 0x08399190u, 0x0461F267u, 0x0B11143Au,
    0x0C63467Eu, 0x0313A023u, 0x0287E2F6u, 0x0DF704ABu, 0x0A8556EFu, 0x05F5B0B2u,
    0x04D6E9A2u, 0x0BA60FFFu, 0x0CD45DBBu, 0x03A4BBE6u, 0x0230F933u, 0x0D401F6Eu,
    0x0A324D2Au, 0x0542AB77u, 0x091AC880u, 0x066A2EDDu, 0x01187C99u, 0x0E689AC4u,
    0x0FFCD811u, 0x008C3E4Cu, 0x07FE6C08u, 0x088E8A55u,
};
inline uint32_t crcAnchorTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kAnchorTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SpanDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct SpanDecoder {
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

inline uint32_t hashHandleMixPacked(const void* data, size_t n, uint32_t seed = 0xDAEEC300u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x95DE1E19u; k = (k << 12) | (k >> 20); k *= 0x5B7E8F37u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xA8EA481Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x95DE1E19u; t = (t << 12) | (t >> 20); t *= 0x5B7E8F37u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// HandleLayoutPacked: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemHandleLayoutPacked { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveHandleLayoutPacked(ItemHandleLayoutPacked* items, size_t n, float avail, float gap = 0.0f) {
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

// IslandLayoutSparse: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemIslandLayoutSparse { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveIslandLayoutSparse(ItemIslandLayoutSparse* items, size_t n, float avail, float gap = 8.0f) {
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

// ContactLayoutStable: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemContactLayoutStable { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveContactLayoutStable(ItemContactLayoutStable* items, size_t n, float avail, float gap = 8.0f) {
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

// SocketSink: ring of formatted log records; oldest overwritten when full.
class SocketSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// CursorDecoderStable: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct CursorDecoderStable {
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

// NodeLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemNodeLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveNodeLayout(ItemNodeLayout* items, size_t n, float avail, float gap = 8.0f) {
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

// IslandVec: 3-component vector helpers.
struct IslandVec { float x, y, z; };
inline IslandVec operator+(IslandVec a, IslandVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVec operator-(IslandVec a, IslandVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVec operator*(IslandVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVec a, IslandVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVec cross(IslandVec a, IslandVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVec a) { return std::sqrt(dot(a, a)); }
inline IslandVec normalize(IslandVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : IslandVec{0, 0, 0}; }
inline IslandVec lerp(IslandVec a, IslandVec b, float t) { return a + (b - a) * t; }

// ContactLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemContactLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveContactLayout(ItemContactLayout* items, size_t n, float avail, float gap = 8.0f) {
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

// VoiceLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemVoiceLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveVoiceLayout(ItemVoiceLayout* items, size_t n, float avail, float gap = 2.0f) {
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

// FrameLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemFrameLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveFrameLayout(ItemFrameLayout* items, size_t n, float avail, float gap = 8.0f) {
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

// ProbeDecoderSparse: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ProbeDecoderSparse {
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

// FenceDecoderFast: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct FenceDecoderFast {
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

inline uint32_t hashBucketMixLinear(const void* data, size_t n, uint32_t seed = 0x42647B23u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x28730557u; k = (k << 15) | (k >> 17); k *= 0xAB031BE1u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x7CAC3FD7u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x28730557u; t = (t << 15) | (t >> 17); t *= 0xAB031BE1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LaneSinkLocal: ring of formatted log records; oldest overwritten when full.
class LaneSinkLocal {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ReplicaTable: reflected CRC table for polynomial 0x333DE09D.
static const uint32_t kReplicaTable[256] = {
    0x00000000u, 0x1462EB2Eu, 0x28C5D65Cu, 0x3CA73D72u, 0x37F06D83u, 0x239286ADu,
    0x1F35BBDFu, 0x0B5750F1u, 0x099B1A3Du, 0x1DF9F113u, 0x215ECC61u, 0x353C274Fu,
    0x3E6B77BEu, 0x2A099C90u, 0x16AEA1E2u, 0x02CC4ACCu, 0x1336347Au, 0x0754DF54u,
    0x3BF3E226u, 0x2F910908u, 0x24C659F9u, 0x30A4B2D7u, 0x0C038FA5u, 0x1861648Bu,
    0x1AAD2E47u, 0x0ECFC569u, 0x3268F81Bu, 0x260A1335u, 0x2D5D43C4u, 0x393FA8EAu,
    0x05989598u, 0x11FA7EB6u, 0x266C68F4u, 0x320E83DAu, 0x0EA9BEA8u, 0x1ACB5586u,
    0x119C0577u, 0x05FEEE59u, 0x3959D32Bu, 0x2D3B3805u, 0x2FF772C9u, 0x3B9599E7u,
    0x0732A495u, 0x13504FBBu, 0x18071F4Au, 0x0C65F464u, 0x30C2C916u, 0x24A02238u,
    0x355A5C8Eu, 0x2138B7A0u, 0x1D9F8AD2u, 0x09FD61FCu, 0x02AA310Du, 0x16C8DA23u,
    0x2A6FE751u, 0x3E0D0C7Fu, 0x3CC146B3u, 0x28A3AD9Du, 0x140490EFu, 0x00667BC1u,
    0x0B312B30u, 0x1F53C01Eu, 0x23F4FD6Cu, 0x37961642u, 0x2AA310D3u, 0x3EC1FBFDu,
    0x0266C68Fu, 0x16042DA1u, 0x1D537D50u, 0x0931967Eu, 0x3596AB0Cu, 0x21F44022u,
    0x23380AEEu, 0x375AE1C0u, 0x0BFDDCB2u, 0x1F9F379Cu, 0x14C8676Du, 0x00AA8C43u,
    0x3C0DB131u, 0x286F5A1Fu, 0x399524A9u, 0x2DF7CF87u, 0x1150F2F5u, 0x053219DBu,
    0x0E65492Au, 0x1A07A204u, 0x26A09F76u, 0x32C27458u, 0x300E3E94u, 0x246CD5BAu,
    0x18CBE8C8u, 0x0CA903E6u, 0x07FE5317u, 0x139CB839u, 0x2F3B854Bu, 0x3B596E65u,
    0x0CCF7827u, 0x18AD9309u, 0x240AAE7Bu, 0x30684555u, 0x3B3F15A4u, 0x2F5DFE8Au,
    0x13FAC3F8u, 0x079828D6u, 0x0554621Au, 0x11368934u, 0x2D91B446u, 0x39F35F68u,
    0x32A40F99u, 0x26C6E4B7u, 0x1A61D9C5u, 0x0E0332EBu, 0x1FF94C5Du, 0x0B9BA773u,
    0x373C9A01u, 0x235E712Fu, 0x280921DEu, 0x3C6BCAF0u, 0x00CCF782u, 0x14AE1CACu,
    0x16625660u, 0x0200BD4Eu, 0x3EA7803Cu, 0x2AC56B12u, 0x21923BE3u, 0x35F0D0CDu,
    0x0957EDBFu, 0x1D350691u, 0x333DE09Du, 0x275F0BB3u, 0x1BF836C1u, 0x0F9ADDEFu,
    0x04CD8D1Eu, 0x10AF6630u, 0x2C085B42u, 0x386AB06Cu, 0x3AA6FAA0u, 0x2EC4118Eu,
    0x12632CFCu, 0x0601C7D2u, 0x0D569723u, 0x19347C0Du, 0x2593417Fu, 0x31F1AA51u,
    0x200BD4E7u, 0x34693FC9u, 0x08CE02BBu, 0x1CACE995u, 0x17FBB964u, 0x0399524Au,
    0x3F3E6F38u, 0x2B5C8416u, 0x2990CEDAu, 0x3DF225F4u, 0x01551886u, 0x1537F3A8u,
    0x1E60A359u, 0x0A024877u, 0x36A57505u, 0x22C79E2Bu, 0x15518869u, 0x01336347u,
    0x3D945E35u, 0x29F6B51Bu, 0x22A1E5EAu, 0x36C30EC4u, 0x0A6433B6u, 0x1E06D898u,
    0x1CCA9254u, 0x08A8797Au, 0x340F4408u, 0x206DAF26u, 0x2B3AFFD7u, 0x3F5814F9u,
    0x03FF298Bu, 0x179DC2A5u, 0x0667BC13u, 0x1205573Du, 0x2EA26A4Fu, 0x3AC08161u,
    0x3197D190u, 0x25F53ABEu, 0x195207CCu, 0x0D30ECE2u, 0x0FFCA62Eu, 0x1B9E4D00u,
    0x27397072u, 0x335B9B5Cu, 0x380CCBADu, 0x2C6E2083u, 0x10C91DF1u, 0x04ABF6DFu,
    0x199EF04Eu, 0x0DFC1B60u, 0x315B2612u, 0x2539CD3Cu, 0x2E6E9DCDu, 0x3A0C76E3u,
    0x06AB4B91u, 0x12C9A0BFu, 0x1005EA73u, 0x0467015Du, 0x38C03C2Fu, 0x2CA2D701u,
    0x27F587F0u, 0x33976CDEu, 0x0F3051ACu, 0x1B52BA82u, 0x0AA8C434u, 0x1ECA2F1Au,
    0x226D1268u, 0x360FF946u, 0x3D58A9B7u, 0x293A4299u, 0x159D7FEBu, 0x01FF94C5u,
    0x0333DE09u, 0x17513527u, 0x2BF60855u, 0x3F94E37Bu, 0x34C3B38Au, 0x20A158A4u,
    0x1C0665D6u, 0x08648EF8u, 0x3FF298BAu, 0x2B907394u, 0x17374EE6u, 0x0355A5C8u,
    0x0802F539u, 0x1C601E17u, 0x20C72365u, 0x34A5C84Bu, 0x36698287u, 0x220B69A9u,
    0x1EAC54DBu, 0x0ACEBFF5u, 0x0199EF04u, 0x15FB042Au, 0x295C3958u, 0x3D3ED276u,
    0x2CC4ACC0u, 0x38A647EEu, 0x04017A9Cu, 0x106391B2u, 0x1B34C143u, 0x0F562A6Du,
    0x33F1171Fu, 0x2793FC31u, 0x255FB6FDu, 0x313D5DD3u, 0x0D9A60A1u, 0x19F88B8Fu,
    0x12AFDB7Eu, 0x06CD3050u, 0x3A6A0D22u, 0x2E08E60Cu,
};
inline uint32_t crcReplicaTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kReplicaTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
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

// PacketTable: reflected CRC table for polynomial 0x7DFCE55B.
static const uint32_t kPacketTable[256] = {
    0x00000000u, 0x64501807u, 0x3359FAB9u, 0x5709E2BEu, 0x66B3F572u, 0x02E3ED75u,
    0x55EA0FCBu, 0x31BA17CCu, 0x369E2053u, 0x52CE3854u, 0x05C7DAEAu, 0x6197C2EDu,
    0x502DD521u, 0x347DCD26u, 0x63742F98u, 0x0724379Fu, 0x6D3C40A6u, 0x096C58A1u,
    0x5E65BA1Fu, 0x3A35A218u, 0x0B8FB5D4u, 0x6FDFADD3u, 0x38D64F6Du, 0x5C86576Au,
    0x5BA260F5u, 0x3FF278F2u, 0x68FB9A4Cu, 0x0CAB824Bu, 0x3D119587u, 0x59418D80u,
    0x0E486F3Eu, 0x6A187739u, 0x21814BFBu, 0x45D153FCu, 0x12D8B142u, 0x7688A945u,
    0x4732BE89u, 0x2362A68Eu, 0x746B4430u, 0x103B5C37u, 0x171F6BA8u, 0x734F73AFu,
    0x24469111u, 0x40168916u, 0x71AC9EDAu, 0x15FC86DDu, 0x42F56463u, 0x26A57C64u,
    0x4CBD0B5Du, 0x28ED135Au, 0x7FE4F1E4u, 0x1BB4E9E3u, 0x2A0EFE2Fu, 0x4E5EE628u,
    0x19570496u, 0x7D071C91u, 0x7A232B0Eu, 0x1E733309u, 0x497AD1B7u, 0x2D2AC9B0u,
    0x1C90DE7Cu, 0x78C0C67Bu, 0x2FC924C5u, 0x4B993CC2u, 0x430297F6u, 0x27528FF1u,
    0x705B6D4Fu, 0x140B7548u, 0x25B16284u, 0x41E17A83u, 0x16E8983Du, 0x72B8803Au,
    0x759CB7A5u, 0x11CCAFA2u, 0x46C54D1Cu, 0x2295551Bu, 0x132F42D7u, 0x777F5AD0u,
    0x2076B86Eu, 0x4426A069u, 0x2E3ED750u, 0x4A6ECF57u, 0x1D672DE9u, 0x793735EEu,
    0x488D2222u, 0x2CDD3A25u, 0x7BD4D89Bu, 0x1F84C09Cu, 0x18A0F703u, 0x7CF0EF04u,
    0x2BF90DBAu, 0x4FA915BDu, 0x7E130271u, 0x1A431A76u, 0x4D4AF8C8u, 0x291AE0CFu,
    0x6283DC0Du, 0x06D3C40Au, 0x51DA26B4u, 0x358A3EB3u, 0x0430297Fu, 0x60603178u,
    0x3769D3C6u, 0x5339CBC1u, 0x541DFC5Eu, 0x304DE459u, 0x674406E7u, 0x03141EE0u,
    0x32AE092Cu, 0x56FE112Bu, 0x01F7F395u, 0x65A7EB92u, 0x0FBF9CABu, 0x6BEF84ACu,
    0x3CE66612u, 0x58B67E15u, 0x690C69D9u, 0x0D5C71DEu, 0x5A559360u, 0x3E058B67u,
    0x3921BCF8u, 0x5D71A4FFu, 0x0A784641u, 0x6E285E46u, 0x5F92498Au, 0x3BC2518Du,
    0x6CCBB333u, 0x089BAB34u, 0x7DFCE55Bu, 0x19ACFD5Cu, 0x4EA51FE2u, 0x2AF507E5u,
    0x1B4F1029u, 0x7F1F082Eu, 0x2816EA90u, 0x4C46F297u, 0x4B62C508u, 0x2F32DD0Fu,
    0x783B3FB1u, 0x1C6B27B6u, 0x2DD1307Au, 0x4981287Du, 0x1E88CAC3u, 0x7AD8D2C4u,
    0x10C0A5FDu, 0x7490BDFAu, 0x23995F44u, 0x47C94743u, 0x7673508Fu, 0x12234888u,
    0x452AAA36u, 0x217AB231u, 0x265E85AEu, 0x420E9DA9u, 0x15077F17u, 0x71576710u,
    0x40ED70DCu, 0x24BD68DBu, 0x73B48A65u, 0x17E49262u, 0x5C7DAEA0u, 0x382DB6A7u,
    0x6F245419u, 0x0B744C1Eu, 0x3ACE5BD2u, 0x5E9E43D5u, 0x0997A16Bu, 0x6DC7B96Cu,
    0x6AE38EF3u, 0x0EB396F4u, 0x59BA744Au, 0x3DEA6C4Du, 0x0C507B81u, 0x68006386u,
    0x3F098138u, 0x5B59993Fu, 0x3141EE06u, 0x5511F601u, 0x021814BFu, 0x66480CB8u,
    0x57F21B74u, 0x33A20373u, 0x64ABE1CDu, 0x00FBF9CAu, 0x07DFCE55u, 0x638FD652u,
    0x348634ECu, 0x50D62CEBu, 0x616C3B27u, 0x053C2320u, 0x5235C19Eu, 0x3665D999u,
    0x3EFE72ADu, 0x5AAE6AAAu, 0x0DA78814u, 0x69F79013u, 0x584D87DFu, 0x3C1D9FD8u,
    0x6B147D66u, 0x0F446561u, 0x086052FEu, 0x6C304AF9u, 0x3B39A847u, 0x5F69B040u,
    0x6ED3A78Cu, 0x0A83BF8Bu, 0x5D8A5D35u, 0x39DA4532u, 0x53C2320Bu, 0x37922A0Cu,
    0x609BC8B2u, 0x04CBD0B5u, 0x3571C779u, 0x5121DF7Eu, 0x06283DC0u, 0x627825C7u,
    0x655C1258u, 0x010C0A5Fu, 0x5605E8E1u, 0x3255F0E6u, 0x03EFE72Au, 0x67BFFF2Du,
    0x30B61D93u, 0x54E60594u, 0x1F7F3956u, 0x7B2F2151u, 0x2C26C3EFu, 0x4876DBE8u,
    0x79CCCC24u, 0x1D9CD423u, 0x4A95369Du, 0x2EC52E9Au, 0x29E11905u, 0x4DB10102u,
    0x1AB8E3BCu, 0x7EE8FBBBu, 0x4F52EC77u, 0x2B02F470u, 0x7C0B16CEu, 0x185B0EC9u,
    0x724379F0u, 0x161361F7u, 0x411A8349u, 0x254A9B4Eu, 0x14F08C82u, 0x70A09485u,
    0x27A9763Bu, 0x43F96E3Cu, 0x44DD59A3u, 0x208D41A4u, 0x7784A31Au, 0x13D4BB1Du,
    0x226EACD1u, 0x463EB4D6u, 0x11375668u, 0x75674E6Fu,
};
inline uint32_t crcPacketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPacketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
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

// ChunkDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ChunkDecoder {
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

// FenceLayoutEx: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemFenceLayoutEx { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveFenceLayoutEx(ItemFenceLayoutEx* items, size_t n, float avail, float gap = 8.0f) {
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

// EntryLayoutLite: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemEntryLayoutLite { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveEntryLayoutLite(ItemEntryLayoutLite* items, size_t n, float avail, float gap = 8.0f) {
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

// ChannelLayoutMt: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemChannelLayoutMt { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveChannelLayoutMt(ItemChannelLayoutMt* items, size_t n, float avail, float gap = 4.0f) {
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

// LaneDecoderLocal: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct LaneDecoderLocal {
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

// ReplicaDecoderStable: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ReplicaDecoderStable {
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

// SlotDecoderEx: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct SlotDecoderEx {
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

// RegionVecLite: 3-component vector helpers.
struct RegionVecLite { float x, y, z; };
inline RegionVecLite operator+(RegionVecLite a, RegionVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVecLite operator-(RegionVecLite a, RegionVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVecLite operator*(RegionVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVecLite a, RegionVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVecLite cross(RegionVecLite a, RegionVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVecLite a) { return std::sqrt(dot(a, a)); }
inline RegionVecLite normalize(RegionVecLite a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : RegionVecLite{0, 0, 0}; }
inline RegionVecLite lerp(RegionVecLite a, RegionVecLite b, float t) { return a + (b - a) * t; }

// BatchTableLinear: reflected CRC table for polynomial 0x7C39B5E9.
static const uint32_t kBatchTableLinear[256] = {
    0x00000000u, 0x243874C3u, 0x4870E986u, 0x6C489D45u, 0x6892B8DFu, 0x4CAACC1Cu,
    0x20E25159u, 0x04DA259Au, 0x29561A6Du, 0x0D6E6EAEu, 0x6126F3EBu, 0x451E8728u,
    0x41C4A2B2u, 0x65FCD671u, 0x09B44B34u, 0x2D8C3FF7u, 0x52AC34DAu, 0x76944019u,
    0x1ADCDD5Cu, 0x3EE4A99Fu, 0x3A3E8C05u, 0x1E06F8C6u, 0x724E6583u, 0x56761140u,
    0x7BFA2EB7u, 0x5FC25A74u, 0x338AC731u, 0x17B2B3F2u, 0x13689668u, 0x3750E2ABu,
    0x5B187FEEu, 0x7F200B2Du, 0x5D2B0267u, 0x791376A4u, 0x155BEBE1u, 0x31639F22u,
    0x35B9BAB8u, 0x1181CE7Bu, 0x7DC9533Eu, 0x59F127FDu, 0x747D180Au, 0x50456CC9u,
    0x3C0DF18Cu, 0x1835854Fu, 0x1CEFA0D5u, 0x38D7D416u, 0x549F4953u, 0x70A73D90u,
    0x0F8736BDu, 0x2BBF427Eu, 0x47F7DF3Bu, 0x63CFABF8u, 0x67158E62u, 0x432DFAA1u,
    0x2F6567E4u, 0x0B5D1327u, 0x26D12CD0u, 0x02E95813u, 0x6EA1C556u, 0x4A99B195u,
    0x4E43940Fu, 0x6A7BE0CCu, 0x06337D89u, 0x220B094Au, 0x42256F1Du, 0x661D1BDEu,
    0x0A55869Bu, 0x2E6DF258u, 0x2AB7D7C2u, 0x0E8FA301u, 0x62C73E44u, 0x46FF4A87u,
    0x6B737570u, 0x4F4B01B3u, 0x23039CF6u, 0x073BE835u, 0x03E1CDAFu, 0x27D9B96Cu,
    0x4B912429u, 0x6FA950EAu, 0x10895BC7u, 0x34B12F04u, 0x58F9B241u, 0x7CC1C682u,
    0x781BE318u, 0x5C2397DBu, 0x306B0A9Eu, 0x14537E5Du, 0x39DF41AAu, 0x1DE73569u,
    0x71AFA82Cu, 0x5597DCEFu, 0x514DF975u, 0x75758DB6u, 0x193D10F3u, 0x3D056430u,
    0x1F0E6D7Au, 0x3B3619B9u, 0x577E84FCu, 0x7346F03Fu, 0x779CD5A5u, 0x53A4A166u,
    0x3FEC3C23u, 0x1BD448E0u, 0x36587717u, 0x126003D4u, 0x7E289E91u, 0x5A10EA52u,
    0x5ECACFC8u, 0x7AF2BB0Bu, 0x16BA264Eu, 0x3282528Du, 0x4DA259A0u, 0x699A2D63u,
    0x05D2B026u, 0x21EAC4E5u, 0x2530E17Fu, 0x010895BCu, 0x6D4008F9u, 0x49787C3Au,
    0x64F443CDu, 0x40CC370Eu, 0x2C84AA4Bu, 0x08BCDE88u, 0x0C66FB12u, 0x285E8FD1u,
    0x44161294u, 0x602E6657u, 0x7C39B5E9u, 0x5801C12Au, 0x34495C6Fu, 0x107128ACu,
    0x14AB0D36u, 0x309379F5u, 0x5CDBE4B0u, 0x78E39073u, 0x556FAF84u, 0x7157DB47u,
    0x1D1F4602u, 0x392732C1u, 0x3DFD175Bu, 0x19C56398u, 0x758DFEDDu, 0x51B58A1Eu,
    0x2E958133u, 0x0AADF5F0u, 0x66E568B5u, 0x42DD1C76u, 0x460739ECu, 0x623F4D2Fu,
    0x0E77D06Au, 0x2A4FA4A9u, 0x07C39B5Eu, 0x23FBEF9Du, 0x4FB372D8u, 0x6B8B061Bu,
    0x6F512381u, 0x4B695742u, 0x2721CA07u, 0x0319BEC4u, 0x2112B78Eu, 0x052AC34Du,
    0x69625E08u, 0x4D5A2ACBu, 0x49800F51u, 0x6DB87B92u, 0x01F0E6D7u, 0x25C89214u,
    0x0844ADE3u, 0x2C7CD920u, 0x40344465u, 0x640C30A6u, 0x60D6153Cu, 0x44EE61FFu,
    0x28A6FCBAu, 0x0C9E8879u, 0x73BE8354u, 0x5786F797u, 0x3BCE6AD2u, 0x1FF61E11u,
    0x1B2C3B8Bu, 0x3F144F48u, 0x535CD20Du, 0x7764A6CEu, 0x5AE89939u, 0x7ED0EDFAu,
    0x129870BFu, 0x36A0047Cu, 0x327A21E6u, 0x16425525u, 0x7A0AC860u, 0x5E32BCA3u,
    0x3E1CDAF4u, 0x1A24AE37u, 0x766C3372u, 0x525447B1u, 0x568E622Bu, 0x72B616E8u,
    0x1EFE8BADu, 0x3AC6FF6Eu, 0x174AC099u, 0x3372B45Au, 0x5F3A291Fu, 0x7B025DDCu,
    0x7FD87846u, 0x5BE00C85u, 0x37A891C0u, 0x1390E503u, 0x6CB0EE2Eu, 0x48889AEDu,
    0x24C007A8u, 0x00F8736Bu, 0x042256F1u, 0x201A2232u, 0x4C52BF77u, 0x686ACBB4u,
    0x45E6F443u, 0x61DE8080u, 0x0D961DC5u, 0x29AE6906u, 0x2D744C9Cu, 0x094C385Fu,
    0x6504A51Au, 0x413CD1D9u, 0x6337D893u, 0x470FAC50u, 0x2B473115u, 0x0F7F45D6u,
    0x0BA5604Cu, 0x2F9D148Fu, 0x43D589CAu, 0x67EDFD09u, 0x4A61C2FEu, 0x6E59B63Du,
    0x02112B78u, 0x26295FBBu, 0x22F37A21u, 0x06CB0EE2u, 0x6A8393A7u, 0x4EBBE764u,
    0x319BEC49u, 0x15A3988Au, 0x79EB05CFu, 0x5DD3710Cu, 0x59095496u, 0x7D312055u,
    0x1179BD10u, 0x3541C9D3u, 0x18CDF624u, 0x3CF582E7u, 0x50BD1FA2u, 0x74856B61u,
    0x705F4EFBu, 0x54673A38u, 0x382FA77Du, 0x1C17D3BEu,
};
inline uint32_t crcBatchTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBatchTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::ui
