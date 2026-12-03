// src/ui/text/batch_stream_063f.inl
// ath engine 41.30-beta -- ui/text
#include <algorithm>
#include <utility>
#include <vector>
#include <mutex>
#include <cstddef>
#include <new>
#include "ath/render/tile_sampler_00c3.h"
#include "ath/core/ticket_scheduler_059f.h"
#include "ath/render/glyph_grid_09aa.h"

namespace ath::ui {

static constexpr const char* kBuild_063f = "41.30-beta";

// IslandLayoutShared: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemIslandLayoutShared { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveIslandLayoutShared(ItemIslandLayoutShared* items, size_t n, float avail, float gap = 0.0f) {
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

// BatchLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBatchLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBatchLayout(ItemBatchLayout* items, size_t n, float avail, float gap = 2.0f) {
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

// BoneTable: reflected CRC table for polynomial 0xB1125663.
static const uint32_t kBoneTable[256] = {
    0x00000000u, 0x1E95025Fu, 0x3D2A04BEu, 0x23BF06E1u, 0x7A54097Cu, 0x64C10B23u,
    0x477E0DC2u, 0x59EB0F9Du, 0xF4A812F8u, 0xEA3D10A7u, 0xC9821646u, 0xD7171419u,
    0x8EFC1B84u, 0x906919DBu, 0xB3D61F3Au, 0xAD431D65u, 0x8B748937u, 0x95E18B68u,
    0xB65E8D89u, 0xA8CB8FD6u, 0xF120804Bu, 0xEFB58214u, 0xCC0A84F5u, 0xD29F86AAu,
    0x7FDC9BCFu, 0x61499990u, 0x42F69F71u, 0x5C639D2Eu, 0x058892B3u, 0x1B1D90ECu,
    0x38A2960Du, 0x26379452u, 0x74CDBEA9u, 0x6A58BCF6u, 0x49E7BA17u, 0x5772B848u,
    0x0E99B7D5u, 0x100CB58Au, 0x33B3B36Bu, 0x2D26B134u, 0x8065AC51u, 0x9EF0AE0Eu,
    0xBD4FA8EFu, 0xA3DAAAB0u, 0xFA31A52Du, 0xE4A4A772u, 0xC71BA193u, 0xD98EA3CCu,
    0xFFB9379Eu, 0xE12C35C1u, 0xC2933320u, 0xDC06317Fu, 0x85ED3EE2u, 0x9B783CBDu,
    0xB8C73A5Cu, 0xA6523803u, 0x0B112566u, 0x15842739u, 0x363B21D8u, 0x28AE2387u,
    0x71452C1Au, 0x6FD02E45u, 0x4C6F28A4u, 0x52FA2AFBu, 0xE99B7D52u, 0xF70E7F0Du,
    0xD4B179ECu, 0xCA247BB3u, 0x93CF742Eu, 0x8D5A7671u, 0xAEE57090u, 0xB07072CFu,
    0x1D336FAAu, 0x03A66DF5u, 0x20196B14u, 0x3E8C694Bu, 0x676766D6u, 0x79F26489u,
    0x5A4D6268u, 0x44D86037u, 0x62EFF465u, 0x7C7AF63Au, 0x5FC5F0DBu, 0x4150F284u,
    0x18BBFD19u, 0x062EFF46u, 0x2591F9A7u, 0x3B04FBF8u, 0x9647E69Du, 0x88D2E4C2u,
    0xAB6DE223u, 0xB5F8E07Cu, 0xEC13EFE1u, 0xF286EDBEu, 0xD139EB5Fu, 0xCFACE900u,
    0x9D56C3FBu, 0x83C3C1A4u, 0xA07CC745u, 0xBEE9C51Au, 0xE702CA87u, 0xF997C8D8u,
    0xDA28CE39u, 0xC4BDCC66u, 0x69FED103u, 0x776BD35Cu, 0x54D4D5BDu, 0x4A41D7E2u,
    0x13AAD87Fu, 0x0D3FDA20u, 0x2E80DCC1u, 0x3015DE9Eu, 0x16224ACCu, 0x08B74893u,
    0x2B084E72u, 0x359D4C2Du, 0x6C7643B0u, 0x72E341EFu, 0x515C470Eu, 0x4FC94551u,
    0xE28A5834u, 0xFC1F5A6Bu, 0xDFA05C8Au, 0xC1355ED5u, 0x98DE5148u, 0x864B5317u,
    0xA5F455F6u, 0xBB6157A9u, 0xB1125663u, 0xAF87543Cu, 0x8C3852DDu, 0x92AD5082u,
    0xCB465F1Fu, 0xD5D35D40u, 0xF66C5BA1u, 0xE8F959FEu, 0x45BA449Bu, 0x5B2F46C4u,
    0x78904025u, 0x6605427Au, 0x3FEE4DE7u, 0x217B4FB8u, 0x02C44959u, 0x1C514B06u,
    0x3A66DF54u, 0x24F3DD0Bu, 0x074CDBEAu, 0x19D9D9B5u, 0x4032D628u, 0x5EA7D477u,
    0x7D18D296u, 0x638DD0C9u, 0xCECECDACu, 0xD05BCFF3u, 0xF3E4C912u, 0xED71CB4Du,
    0xB49AC4D0u, 0xAA0FC68Fu, 0x89B0C06Eu, 0x9725C231u, 0xC5DFE8CAu, 0xDB4AEA95u,
    0xF8F5EC74u, 0xE660EE2Bu, 0xBF8BE1B6u, 0xA11EE3E9u, 0x82A1E508u, 0x9C34E757u,
    0x3177FA32u, 0x2FE2F86Du, 0x0C5DFE8Cu, 0x12C8FCD3u, 0x4B23F34Eu, 0x55B6F111u,
    0x7609F7F0u, 0x689CF5AFu, 0x4EAB61FDu, 0x503E63A2u, 0x73816543u, 0x6D14671Cu,
    0x34FF6881u, 0x2A6A6ADEu, 0x09D56C3Fu, 0x17406E60u, 0xBA037305u, 0xA496715Au,
    0x872977BBu, 0x99BC75E4u, 0xC0577A79u, 0xDEC27826u, 0xFD7D7EC7u, 0xE3E87C98u,
    0x58892B31u, 0x461C296Eu, 0x65A32F8Fu, 0x7B362DD0u, 0x22DD224Du, 0x3C482012u,
    0x1FF726F3u, 0x016224ACu, 0xAC2139C9u, 0xB2B43B96u, 0x910B3D77u, 0x8F9E3F28u,
    0xD67530B5u, 0xC8E032EAu, 0xEB5F340Bu, 0xF5CA3654u, 0xD3FDA206u, 0xCD68A059u,
    0xEED7A6B8u, 0xF042A4E7u, 0xA9A9AB7Au, 0xB73CA925u, 0x9483AFC4u, 0x8A16AD9Bu,
    0x2755B0FEu, 0x39C0B2A1u, 0x1A7FB440u, 0x04EAB61Fu, 0x5D01B982u, 0x4394BBDDu,
    0x602BBD3Cu, 0x7EBEBF63u, 0x2C449598u, 0x32D197C7u, 0x116E9126u, 0x0FFB9379u,
    0x56109CE4u, 0x48859EBBu, 0x6B3A985Au, 0x75AF9A05u, 0xD8EC8760u, 0xC679853Fu,
    0xE5C683DEu, 0xFB538181u, 0xA2B88E1Cu, 0xBC2D8C43u, 0x9F928AA2u, 0x810788FDu,
    0xA7301CAFu, 0xB9A51EF0u, 0x9A1A1811u, 0x848F1A4Eu, 0xDD6415D3u, 0xC3F1178Cu,
    0xE04E116Du, 0xFEDB1332u, 0x53980E57u, 0x4D0D0C08u, 0x6EB20AE9u, 0x702708B6u,
    0x29CC072Bu, 0x37590574u, 0x14E60395u, 0x0A7301CAu,
};
inline uint32_t crcBoneTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBoneTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ProbeLayoutFast: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemProbeLayoutFast { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveProbeLayoutFast(ItemProbeLayoutFast* items, size_t n, float avail, float gap = 2.0f) {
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

// VoiceLayoutLocal: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemVoiceLayoutLocal { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveVoiceLayoutLocal(ItemVoiceLayoutLocal* items, size_t n, float avail, float gap = 0.0f) {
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

// PacketDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct PacketDecoder {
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

// FrameLayoutStable: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemFrameLayoutStable { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveFrameLayoutStable(ItemFrameLayoutStable* items, size_t n, float avail, float gap = 0.0f) {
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

// BoneLayoutLocal: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBoneLayoutLocal { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBoneLayoutLocal(ItemBoneLayoutLocal* items, size_t n, float avail, float gap = 8.0f) {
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

// SlotLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemSlotLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveSlotLayout(ItemSlotLayout* items, size_t n, float avail, float gap = 2.0f) {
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

// BoneVec: 3-component vector helpers.
struct BoneVec { float x, y, z; };
inline BoneVec operator+(BoneVec a, BoneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVec operator-(BoneVec a, BoneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVec operator*(BoneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVec a, BoneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVec cross(BoneVec a, BoneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVec a) { return std::sqrt(dot(a, a)); }
inline BoneVec normalize(BoneVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BoneVec{0, 0, 0}; }
inline BoneVec lerp(BoneVec a, BoneVec b, float t) { return a + (b - a) * t; }

} // namespace ath::ui
