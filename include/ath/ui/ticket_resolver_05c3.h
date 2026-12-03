// include/ath/ui/ticket_resolver_05c3.h
// ath engine 41.30-beta -- ui/ui
#pragma once
#include <cstdlib>
#include <memory>
#include <cstring>
#include <thread>
#include <algorithm>
#include <condition_variable>
#include <mutex>
#include "ath/ui/chunk_registry_09ef.h"
#include "ath/render/batch_grid_0206.h"

namespace ath::ui {

static constexpr const char* kBuild_05c3 = "41.30-beta";

// InputDecoderLite: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct InputDecoderLite {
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

// CellLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemCellLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveCellLayout(ItemCellLayout* items, size_t n, float avail, float gap = 4.0f) {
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

// LayerDecoderOrdered: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct LayerDecoderOrdered {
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

// RegionDecoderOrdered: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct RegionDecoderOrdered {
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

// ProbeLayoutLite: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemProbeLayoutLite { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveProbeLayoutLite(ItemProbeLayoutLite* items, size_t n, float avail, float gap = 8.0f) {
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

// TicketLayoutDense: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemTicketLayoutDense { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveTicketLayoutDense(ItemTicketLayoutDense* items, size_t n, float avail, float gap = 0.0f) {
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

// AnchorDecoderFast: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct AnchorDecoderFast {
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

// TicketLayoutPacked: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemTicketLayoutPacked { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveTicketLayoutPacked(ItemTicketLayoutPacked* items, size_t n, float avail, float gap = 0.0f) {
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

// SlotTableOrdered: reflected CRC table for polynomial 0x26057AB3.
static const uint32_t kSlotTableOrdered[256] = {
    0x00000000u, 0x0FF5B94Eu, 0x1FEB729Cu, 0x101ECBD2u, 0x3FD6E538u, 0x30235C76u,
    0x203D97A4u, 0x2FC82EEAu, 0x33A73F17u, 0x3C528659u, 0x2C4C4D8Bu, 0x23B9F4C5u,
    0x0C71DA2Fu, 0x03846361u, 0x139AA8B3u, 0x1C6F11FDu, 0x2B448B49u, 0x24B13207u,
    0x34AFF9D5u, 0x3B5A409Bu, 0x14926E71u, 0x1B67D73Fu, 0x0B791CEDu, 0x048CA5A3u,
    0x18E3B45Eu, 0x17160D10u, 0x0708C6C2u, 0x08FD7F8Cu, 0x27355166u, 0x28C0E828u,
    0x38DE23FAu, 0x372B9AB4u, 0x1A83E3F5u, 0x15765ABBu, 0x05689169u, 0x0A9D2827u,
    0x255506CDu, 0x2AA0BF83u, 0x3ABE7451u, 0x354BCD1Fu, 0x2924DCE2u, 0x26D165ACu,
    0x36CFAE7Eu, 0x393A1730u, 0x16F239DAu, 0x19078094u, 0x09194B46u, 0x06ECF208u,
    0x31C768BCu, 0x3E32D1F2u, 0x2E2C1A20u, 0x21D9A36Eu, 0x0E118D84u, 0x01E434CAu,
    0x11FAFF18u, 0x1E0F4656u, 0x026057ABu, 0x0D95EEE5u, 0x1D8B2537u, 0x127E9C79u,
    0x3DB6B293u, 0x32430BDDu, 0x225DC00Fu, 0x2DA87941u, 0x3507C7EAu, 0x3AF27EA4u,
    0x2AECB576u, 0x25190C38u, 0x0AD122D2u, 0x05249B9Cu, 0x153A504Eu, 0x1ACFE900u,
    0x06A0F8FDu, 0x095541B3u, 0x194B8A61u, 0x16BE332Fu, 0x39761DC5u, 0x3683A48Bu,
    0x269D6F59u, 0x2968D617u, 0x1E434CA3u, 0x11B6F5EDu, 0x01A83E3Fu, 0x0E5D8771u,
    0x2195A99Bu, 0x2E6010D5u, 0x3E7EDB07u, 0x318B6249u, 0x2DE473B4u, 0x2211CAFAu,
    0x320F0128u, 0x3DFAB866u, 0x1232968Cu, 0x1DC72FC2u, 0x0DD9E410u, 0x022C5D5Eu,
    0x2F84241Fu, 0x20719D51u, 0x306F5683u, 0x3F9AEFCDu, 0x1052C127u, 0x1FA77869u,
    0x0FB9B3BBu, 0x004C0AF5u, 0x1C231B08u, 0x13D6A246u, 0x03C86994u, 0x0C3DD0DAu,
    0x23F5FE30u, 0x2C00477Eu, 0x3C1E8CACu, 0x33EB35E2u, 0x04C0AF56u, 0x0B351618u,
    0x1B2BDDCAu, 0x14DE6484u, 0x3B164A6Eu, 0x34E3F320u, 0x24FD38F2u, 0x2B0881BCu,
    0x37679041u, 0x3892290Fu, 0x288CE2DDu, 0x27795B93u, 0x08B17579u, 0x0744CC37u,
    0x175A07E5u, 0x18AFBEABu, 0x26057AB3u, 0x29F0C3FDu, 0x39EE082Fu, 0x361BB161u,
    0x19D39F8Bu, 0x162626C5u, 0x0638ED17u, 0x09CD5459u, 0x15A245A4u, 0x1A57FCEAu,
    0x0A493738u, 0x05BC8E76u, 0x2A74A09Cu, 0x258119D2u, 0x359FD200u, 0x3A6A6B4Eu,
    0x0D41F1FAu, 0x02B448B4u, 0x12AA8366u, 0x1D5F3A28u, 0x329714C2u, 0x3D62AD8Cu,
    0x2D7C665Eu, 0x2289DF10u, 0x3EE6CEEDu, 0x311377A3u, 0x210DBC71u, 0x2EF8053Fu,
    0x01302BD5u, 0x0EC5929Bu, 0x1EDB5949u, 0x112EE007u, 0x3C869946u, 0x33732008u,
    0x236DEBDAu, 0x2C985294u, 0x03507C7Eu, 0x0CA5C530u, 0x1CBB0EE2u, 0x134EB7ACu,
    0x0F21A651u, 0x00D41F1Fu, 0x10CAD4CDu, 0x1F3F6D83u, 0x30F74369u, 0x3F02FA27u,
    0x2F1C31F5u, 0x20E988BBu, 0x17C2120Fu, 0x1837AB41u, 0x08296093u, 0x07DCD9DDu,
    0x2814F737u, 0x27E14E79u, 0x37FF85ABu, 0x380A3CE5u, 0x24652D18u, 0x2B909456u,
    0x3B8E5F84u, 0x347BE6CAu, 0x1BB3C820u, 0x1446716Eu, 0x0458BABCu, 0x0BAD03F2u,
    0x1302BD59u, 0x1CF70417u, 0x0CE9CFC5u, 0x031C768Bu, 0x2CD45861u, 0x2321E12Fu,
    0x333F2AFDu, 0x3CCA93B3u, 0x20A5824Eu, 0x2F503B00u, 0x3F4EF0D2u, 0x30BB499Cu,
    0x1F736776u, 0x1086DE38u, 0x009815EAu, 0x0F6DACA4u, 0x38463610u, 0x37B38F5Eu,
    0x27AD448Cu, 0x2858FDC2u, 0x0790D328u, 0x08656A66u, 0x187BA1B4u, 0x178E18FAu,
    0x0BE10907u, 0x0414B049u, 0x140A7B9Bu, 0x1BFFC2D5u, 0x3437EC3Fu, 0x3BC25571u,
    0x2BDC9EA3u, 0x242927EDu, 0x09815EACu, 0x0674E7E2u, 0x166A2C30u, 0x199F957Eu,
    0x3657BB94u, 0x39A202DAu, 0x29BCC908u, 0x26497046u, 0x3A2661BBu, 0x35D3D8F5u,
    0x25CD1327u, 0x2A38AA69u, 0x05F08483u, 0x0A053DCDu, 0x1A1BF61Fu, 0x15EE4F51u,
    0x22C5D5E5u, 0x2D306CABu, 0x3D2EA779u, 0x32DB1E37u, 0x1D1330DDu, 0x12E68993u,
    0x02F84241u, 0x0D0DFB0Fu, 0x1162EAF2u, 0x1E9753BCu, 0x0E89986Eu, 0x017C2120u,
    0x2EB40FCAu, 0x2141B684u, 0x315F7D56u, 0x3EAAC418u,
};
inline uint32_t crcSlotTableOrdered(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSlotTableOrdered[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SpanLayoutPacked: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemSpanLayoutPacked { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveSpanLayoutPacked(ItemSpanLayoutPacked* items, size_t n, float avail, float gap = 4.0f) {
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

// BatchLayoutLinear: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBatchLayoutLinear { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBatchLayoutLinear(ItemBatchLayoutLinear* items, size_t n, float avail, float gap = 4.0f) {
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

// ContactLayoutEx: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemContactLayoutEx { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveContactLayoutEx(ItemContactLayoutEx* items, size_t n, float avail, float gap = 8.0f) {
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

// GlyphDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct GlyphDecoder {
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

// CellDecoderOrdered: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct CellDecoderOrdered {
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

} // namespace ath::ui
