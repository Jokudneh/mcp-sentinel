// src/ui/layout/shard_filter_00e7.cpp
// ath engine 41.30-beta -- ui/layout
#include <memory>
#include <mutex>
#include <thread>
#include <condition_variable>
#include <string>
#include <cstddef>
#include <utility>
#include <cstdint>
#include <cmath>

namespace ath::ui {

static constexpr const char* kBuild_00e7 = "41.30-beta";

// EntryLayoutShared: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemEntryLayoutShared { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveEntryLayoutShared(ItemEntryLayoutShared* items, size_t n, float avail, float gap = 4.0f) {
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

// CursorLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemCursorLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveCursorLayout(ItemCursorLayout* items, size_t n, float avail, float gap = 0.0f) {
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

// ContactDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ContactDecoder {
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

// EpochLayoutShared: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemEpochLayoutShared { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveEpochLayoutShared(ItemEpochLayoutShared* items, size_t n, float avail, float gap = 4.0f) {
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

// ProbeLayoutLite: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemProbeLayoutLite { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveProbeLayoutLite(ItemProbeLayoutLite* items, size_t n, float avail, float gap = 0.0f) {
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

// RegionLayoutLinear: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemRegionLayoutLinear { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveRegionLayoutLinear(ItemRegionLayoutLinear* items, size_t n, float avail, float gap = 4.0f) {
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

// IslandLayoutOrdered: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemIslandLayoutOrdered { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveIslandLayoutOrdered(ItemIslandLayoutOrdered* items, size_t n, float avail, float gap = 4.0f) {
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

// ContactTable: reflected CRC table for polynomial 0x5C0EE6DF.
static const uint32_t kContactTable[256] = {
    0x00000000u, 0x2FCF5539u, 0x5F9EAA72u, 0x7051FF4Bu, 0x0720995Bu, 0x28EFCC62u,
    0x58BE3329u, 0x77716610u, 0x0E4132B6u, 0x218E678Fu, 0x51DF98C4u, 0x7E10CDFDu,
    0x0961ABEDu, 0x26AEFED4u, 0x56FF019Fu, 0x793054A6u, 0x1C82656Cu, 0x334D3055u,
    0x431CCF1Eu, 0x6CD39A27u, 0x1BA2FC37u, 0x346DA90Eu, 0x443C5645u, 0x6BF3037Cu,
    0x12C357DAu, 0x3D0C02E3u, 0x4D5DFDA8u, 0x6292A891u, 0x15E3CE81u, 0x3A2C9BB8u,
    0x4A7D64F3u, 0x65B231CAu, 0x3904CAD8u, 0x16CB9FE1u, 0x669A60AAu, 0x49553593u,
    0x3E245383u, 0x11EB06BAu, 0x61BAF9F1u, 0x4E75ACC8u, 0x3745F86Eu, 0x188AAD57u,
    0x68DB521Cu, 0x47140725u, 0x30656135u, 0x1FAA340Cu, 0x6FFBCB47u, 0x40349E7Eu,
    0x2586AFB4u, 0x0A49FA8Du, 0x7A1805C6u, 0x55D750FFu, 0x22A636EFu, 0x0D6963D6u,
    0x7D389C9Du, 0x52F7C9A4u, 0x2BC79D02u, 0x0408C83Bu, 0x74593770u, 0x5B966249u,
    0x2CE70459u, 0x03285160u, 0x7379AE2Bu, 0x5CB6FB12u, 0x720995B0u, 0x5DC6C089u,
    0x2D973FC2u, 0x02586AFBu, 0x75290CEBu, 0x5AE659D2u, 0x2AB7A699u, 0x0578F3A0u,
    0x7C48A706u, 0x5387F23Fu, 0x23D60D74u, 0x0C19584Du, 0x7B683E5Du, 0x54A76B64u,
    0x24F6942Fu, 0x0B39C116u, 0x6E8BF0DCu, 0x4144A5E5u, 0x31155AAEu, 0x1EDA0F97u,
    0x69AB6987u, 0x46643CBEu, 0x3635C3F5u, 0x19FA96CCu, 0x60CAC26Au, 0x4F059753u,
    0x3F546818u, 0x109B3D21u, 0x67EA5B31u, 0x48250E08u, 0x3874F143u, 0x17BBA47Au,
    0x4B0D5F68u, 0x64C20A51u, 0x1493F51Au, 0x3B5CA023u, 0x4C2DC633u, 0x63E2930Au,
    0x13B36C41u, 0x3C7C3978u, 0x454C6DDEu, 0x6A8338E7u, 0x1AD2C7ACu, 0x351D9295u,
    0x426CF485u, 0x6DA3A1BCu, 0x1DF25EF7u, 0x323D0BCEu, 0x578F3A04u, 0x78406F3Du,
    0x08119076u, 0x27DEC54Fu, 0x50AFA35Fu, 0x7F60F666u, 0x0F31092Du, 0x20FE5C14u,
    0x59CE08B2u, 0x76015D8Bu, 0x0650A2C0u, 0x299FF7F9u, 0x5EEE91E9u, 0x7121C4D0u,
    0x01703B9Bu, 0x2EBF6EA2u, 0x5C0EE6DFu, 0x73C1B3E6u, 0x03904CADu, 0x2C5F1994u,
    0x5B2E7F84u, 0x74E12ABDu, 0x04B0D5F6u, 0x2B7F80CFu, 0x524FD469u, 0x7D808150u,
    0x0DD17E1Bu, 0x221E2B22u, 0x556F4D32u, 0x7AA0180Bu, 0x0AF1E740u, 0x253EB279u,
    0x408C83B3u, 0x6F43D68Au, 0x1F1229C1u, 0x30DD7CF8u, 0x47AC1AE8u, 0x68634FD1u,
    0x1832B09Au, 0x37FDE5A3u, 0x4ECDB105u, 0x6102E43Cu, 0x11531B77u, 0x3E9C4E4Eu,
    0x49ED285Eu, 0x66227D67u, 0x1673822Cu, 0x39BCD715u, 0x650A2C07u, 0x4AC5793Eu,
    0x3A948675u, 0x155BD34Cu, 0x622AB55Cu, 0x4DE5E065u, 0x3DB41F2Eu, 0x127B4A17u,
    0x6B4B1EB1u, 0x44844B88u, 0x34D5B4C3u, 0x1B1AE1FAu, 0x6C6B87EAu, 0x43A4D2D3u,
    0x33F52D98u, 0x1C3A78A1u, 0x7988496Bu, 0x56471C52u, 0x2616E319u, 0x09D9B620u,
    0x7EA8D030u, 0x51678509u, 0x21367A42u, 0x0EF92F7Bu, 0x77C97BDDu, 0x58062EE4u,
    0x2857D1AFu, 0x07988496u, 0x70E9E286u, 0x5F26B7BFu, 0x2F7748F4u, 0x00B81DCDu,
    0x2E07736Fu, 0x01C82656u, 0x7199D91Du, 0x5E568C24u, 0x2927EA34u, 0x06E8BF0Du,
    0x76B94046u, 0x5976157Fu, 0x204641D9u, 0x0F8914E0u, 0x7FD8EBABu, 0x5017BE92u,
    0x2766D882u, 0x08A98DBBu, 0x78F872F0u, 0x573727C9u, 0x32851603u, 0x1D4A433Au,
    0x6D1BBC71u, 0x42D4E948u, 0x35A58F58u, 0x1A6ADA61u, 0x6A3B252Au, 0x45F47013u,
    0x3CC424B5u, 0x130B718Cu, 0x635A8EC7u, 0x4C95DBFEu, 0x3BE4BDEEu, 0x142BE8D7u,
    0x647A179Cu, 0x4BB542A5u, 0x1703B9B7u, 0x38CCEC8Eu, 0x489D13C5u, 0x675246FCu,
    0x102320ECu, 0x3FEC75D5u, 0x4FBD8A9Eu, 0x6072DFA7u, 0x19428B01u, 0x368DDE38u,
    0x46DC2173u, 0x6913744Au, 0x1E62125Au, 0x31AD4763u, 0x41FCB828u, 0x6E33ED11u,
    0x0B81DCDBu, 0x244E89E2u, 0x541F76A9u, 0x7BD02390u, 0x0CA14580u, 0x236E10B9u,
    0x533FEFF2u, 0x7CF0BACBu, 0x05C0EE6Du, 0x2A0FBB54u, 0x5A5E441Fu, 0x75911126u,
    0x02E07736u, 0x2D2F220Fu, 0x5D7EDD44u, 0x72B1887Du,
};
inline uint32_t crcContactTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kContactTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class SpanKind : uint16_t {
    Trigger = 0,
    Acked = 1,
    Ready = 8,
    Open = 3,
    Sensor = 4,
    Static = 10,
    Idle = 12,
    OneShot = 28,
    Clean = 16,
    Resident = 18,
    Sleeping = 11,
    Duplicate = 44,
    Active = 13,
    Stalled = 14,
    Ducked = 29,
    Authoritative = 15,
    Dirty = 17,
    Reliable = 68,
    Awake = 36,
    Ordered = 38,
    Late = 20,
    Predicted = 21,
    Interpolated = 88
};
inline const char* toString(SpanKind v) {
    switch (v) {
        case SpanKind::Trigger: return "Trigger";
        case SpanKind::Acked: return "Acked";
        case SpanKind::Ready: return "Ready";
        case SpanKind::Open: return "Open";
        case SpanKind::Sensor: return "Sensor";
        case SpanKind::Static: return "Static";
        case SpanKind::Idle: return "Idle";
        case SpanKind::OneShot: return "OneShot";
        case SpanKind::Clean: return "Clean";
        case SpanKind::Resident: return "Resident";
        case SpanKind::Sleeping: return "Sleeping";
        case SpanKind::Duplicate: return "Duplicate";
        case SpanKind::Active: return "Active";
        case SpanKind::Stalled: return "Stalled";
        case SpanKind::Ducked: return "Ducked";
        case SpanKind::Authoritative: return "Authoritative";
        case SpanKind::Dirty: return "Dirty";
        case SpanKind::Reliable: return "Reliable";
        case SpanKind::Awake: return "Awake";
        case SpanKind::Ordered: return "Ordered";
        case SpanKind::Late: return "Late";
        case SpanKind::Predicted: return "Predicted";
        case SpanKind::Interpolated: return "Interpolated";
    }
    return "?";
}

// NodeDecoderMt: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct NodeDecoderMt {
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

// SlotDecoderLite: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct SlotDecoderLite {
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

// BoneLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBoneLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBoneLayout(ItemBoneLayout* items, size_t n, float avail, float gap = 0.0f) {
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

// PixelTable: reflected CRC table for polynomial 0x45C2C71D.
static const uint32_t kPixelTable[256] = {
    0x00000000u, 0x30234AE3u, 0x604695C6u, 0x5065DF25u, 0x4B08A5B7u, 0x7B2BEF54u,
    0x2B4E3071u, 0x1B6D7A92u, 0x1D94C555u, 0x2DB78FB6u, 0x7DD25093u, 0x4DF11A70u,
    0x569C60E2u, 0x66BF2A01u, 0x36DAF524u, 0x06F9BFC7u, 0x3B298AAAu, 0x0B0AC049u,
    0x5B6F1F6Cu, 0x6B4C558Fu, 0x70212F1Du, 0x400265FEu, 0x1067BADBu, 0x2044F038u,
    0x26BD4FFFu, 0x169E051Cu, 0x46FBDA39u, 0x76D890DAu, 0x6DB5EA48u, 0x5D96A0ABu,
    0x0DF37F8Eu, 0x3DD0356Du, 0x76531554u, 0x46705FB7u, 0x16158092u, 0x2636CA71u,
    0x3D5BB0E3u, 0x0D78FA00u, 0x5D1D2525u, 0x6D3E6FC6u, 0x6BC7D001u, 0x5BE49AE2u,
    0x0B8145C7u, 0x3BA20F24u, 0x20CF75B6u, 0x10EC3F55u, 0x4089E070u, 0x70AAAA93u,
    0x4D7A9FFEu, 0x7D59D51Du, 0x2D3C0A38u, 0x1D1F40DBu, 0x06723A49u, 0x365170AAu,
    0x6634AF8Fu, 0x5617E56Cu, 0x50EE5AABu, 0x60CD1048u, 0x30A8CF6Du, 0x008B858Eu,
    0x1BE6FF1Cu, 0x2BC5B5FFu, 0x7BA06ADAu, 0x4B832039u, 0x6723A493u, 0x5700EE70u,
    0x07653155u, 0x37467BB6u, 0x2C2B0124u, 0x1C084BC7u, 0x4C6D94E2u, 0x7C4EDE01u,
    0x7AB761C6u, 0x4A942B25u, 0x1AF1F400u, 0x2AD2BEE3u, 0x31BFC471u, 0x019C8E92u,
    0x51F951B7u, 0x61DA1B54u, 0x5C0A2E39u, 0x6C2964DAu, 0x3C4CBBFFu, 0x0C6FF11Cu,
    0x17028B8Eu, 0x2721C16Du, 0x77441E48u, 0x476754ABu, 0x419EEB6Cu, 0x71BDA18Fu,
    0x21D87EAAu, 0x11FB3449u, 0x0A964EDBu, 0x3AB50438u, 0x6AD0DB1Du, 0x5AF391FEu,
    0x1170B1C7u, 0x2153FB24u, 0x71362401u, 0x41156EE2u, 0x5A781470u, 0x6A5B5E93u,
    0x3A3E81B6u, 0x0A1DCB55u, 0x0CE47492u, 0x3CC73E71u, 0x6CA2E154u, 0x5C81ABB7u,
    0x47ECD125u, 0x77CF9BC6u, 0x27AA44E3u, 0x17890E00u, 0x2A593B6Du, 0x1A7A718Eu,
    0x4A1FAEABu, 0x7A3CE448u, 0x61519EDAu, 0x5172D439u, 0x01170B1Cu, 0x313441FFu,
    0x37CDFE38u, 0x07EEB4DBu, 0x578B6BFEu, 0x67A8211Du, 0x7CC55B8Fu, 0x4CE6116Cu,
    0x1C83CE49u, 0x2CA084AAu, 0x45C2C71Du, 0x75E18DFEu, 0x258452DBu, 0x15A71838u,
    0x0ECA62AAu, 0x3EE92849u, 0x6E8CF76Cu, 0x5EAFBD8Fu, 0x58560248u, 0x687548ABu,
    0x3810978Eu, 0x0833DD6Du, 0x135EA7FFu, 0x237DED1Cu, 0x73183239u, 0x433B78DAu,
    0x7EEB4DB7u, 0x4EC80754u, 0x1EADD871u, 0x2E8E9292u, 0x35E3E800u, 0x05C0A2E3u,
    0x55A57DC6u, 0x65863725u, 0x637F88E2u, 0x535CC201u, 0x03391D24u, 0x331A57C7u,
    0x28772D55u, 0x185467B6u, 0x4831B893u, 0x7812F270u, 0x3391D249u, 0x03B298AAu,
    0x53D7478Fu, 0x63F40D6Cu, 0x789977FEu, 0x48BA3D1Du, 0x18DFE238u, 0x28FCA8DBu,
    0x2E05171Cu, 0x1E265DFFu, 0x4E4382DAu, 0x7E60C839u, 0x650DB2ABu, 0x552EF848u,
    0x054B276Du, 0x35686D8Eu, 0x08B858E3u, 0x389B1200u, 0x68FECD25u, 0x58DD87C6u,
    0x43B0FD54u, 0x7393B7B7u, 0x23F66892u, 0x13D52271u, 0x152C9DB6u, 0x250FD755u,
    0x756A0870u, 0x45494293u, 0x5E243801u, 0x6E0772E2u, 0x3E62ADC7u, 0x0E41E724u,
    0x22E1638Eu, 0x12C2296Du, 0x42A7F648u, 0x7284BCABu, 0x69E9C639u, 0x59CA8CDAu,
    0x09AF53FFu, 0x398C191Cu, 0x3F75A6DBu, 0x0F56EC38u, 0x5F33331Du, 0x6F1079FEu,
    0x747D036Cu, 0x445E498Fu, 0x143B96AAu, 0x2418DC49u, 0x19C8E924u, 0x29EBA3C7u,
    0x798E7CE2u, 0x49AD3601u, 0x52C04C93u, 0x62E30670u, 0x3286D955u, 0x02A593B6u,
    0x045C2C71u, 0x347F6692u, 0x641AB9B7u, 0x5439F354u, 0x4F5489C6u, 0x7F77C325u,
    0x2F121C00u, 0x1F3156E3u, 0x54B276DAu, 0x64913C39u, 0x34F4E31Cu, 0x04D7A9FFu,
    0x1FBAD36Du, 0x2F99998Eu, 0x7FFC46ABu, 0x4FDF0C48u, 0x4926B38Fu, 0x7905F96Cu,
    0x29602649u, 0x19436CAAu, 0x022E1638u, 0x320D5CDBu, 0x626883FEu, 0x524BC91Du,
    0x6F9BFC70u, 0x5FB8B693u, 0x0FDD69B6u, 0x3FFE2355u, 0x249359C7u, 0x14B01324u,
    0x44D5CC01u, 0x74F686E2u, 0x720F3925u, 0x422C73C6u, 0x1249ACE3u, 0x226AE600u,
    0x39079C92u, 0x0924D671u, 0x59410954u, 0x696243B7u,
};
inline uint32_t crcPixelTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPixelTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::ui
