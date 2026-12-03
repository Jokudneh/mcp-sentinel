// src/ui/text/bucket_stream_00c4.cpp
// ath engine 41.30-beta -- ui/text
#include <string>
#include <vector>
#include <new>
#include <cstddef>
#include <cstdlib>
#include <cstdint>
#include <utility>
#include <mutex>
#include <functional>
#include "ath/render/anchor_window_01a7.h"
#include "ath/core/frame_list_0164.h"

namespace ath::ui {

static constexpr const char* kBuild_00c4 = "41.30-beta";

// HandleLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemHandleLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveHandleLayout(ItemHandleLayout* items, size_t n, float avail, float gap = 2.0f) {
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

// ShardDecoderSparse: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ShardDecoderSparse {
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

// ShardLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemShardLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveShardLayout(ItemShardLayout* items, size_t n, float avail, float gap = 4.0f) {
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

// InputDecoderMt: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct InputDecoderMt {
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

// ChunkLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemChunkLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveChunkLayout(ItemChunkLayout* items, size_t n, float avail, float gap = 4.0f) {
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

// ProbeDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ProbeDecoder {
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

// FrameLayoutDense: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemFrameLayoutDense { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveFrameLayoutDense(ItemFrameLayoutDense* items, size_t n, float avail, float gap = 2.0f) {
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

// BatchDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct BatchDecoder {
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

// FenceTable: reflected CRC table for polynomial 0x7D779173.
static const uint32_t kFenceTable[256] = {
    0x00000000u, 0x6B5CCF71u, 0x2C56BC05u, 0x470A7374u, 0x58AD780Au, 0x33F1B77Bu,
    0x74FBC40Fu, 0x1FA70B7Eu, 0x4BB5D2F3u, 0x20E91D82u, 0x67E36EF6u, 0x0CBFA187u,
    0x1318AAF9u, 0x78446588u, 0x3F4E16FCu, 0x5412D98Du, 0x6D848701u, 0x06D84870u,
    0x41D23B04u, 0x2A8EF475u, 0x3529FF0Bu, 0x5E75307Au, 0x197F430Eu, 0x72238C7Fu,
    0x263155F2u, 0x4D6D9A83u, 0x0A67E9F7u, 0x613B2686u, 0x7E9C2DF8u, 0x15C0E289u,
    0x52CA91FDu, 0x39965E8Cu, 0x21E62CE5u, 0x4ABAE394u, 0x0DB090E0u, 0x66EC5F91u,
    0x794B54EFu, 0x12179B9Eu, 0x551DE8EAu, 0x3E41279Bu, 0x6A53FE16u, 0x010F3167u,
    0x46054213u, 0x2D598D62u, 0x32FE861Cu, 0x59A2496Du, 0x1EA83A19u, 0x75F4F568u,
    0x4C62ABE4u, 0x273E6495u, 0x603417E1u, 0x0B68D890u, 0x14CFD3EEu, 0x7F931C9Fu,
    0x38996FEBu, 0x53C5A09Au, 0x07D77917u, 0x6C8BB666u, 0x2B81C512u, 0x40DD0A63u,
    0x5F7A011Du, 0x3426CE6Cu, 0x732CBD18u, 0x18707269u, 0x43CC59CAu, 0x289096BBu,
    0x6F9AE5CFu, 0x04C62ABEu, 0x1B6121C0u, 0x703DEEB1u, 0x37379DC5u, 0x5C6B52B4u,
    0x08798B39u, 0x63254448u, 0x242F373Cu, 0x4F73F84Du, 0x50D4F333u, 0x3B883C42u,
    0x7C824F36u, 0x17DE8047u, 0x2E48DECBu, 0x451411BAu, 0x021E62CEu, 0x6942ADBFu,
    0x76E5A6C1u, 0x1DB969B0u, 0x5AB31AC4u, 0x31EFD5B5u, 0x65FD0C38u, 0x0EA1C349u,
    0x49ABB03Du, 0x22F77F4Cu, 0x3D507432u, 0x560CBB43u, 0x1106C837u, 0x7A5A0746u,
    0x622A752Fu, 0x0976BA5Eu, 0x4E7CC92Au, 0x2520065Bu, 0x3A870D25u, 0x51DBC254u,
    0x16D1B120u, 0x7D8D7E51u, 0x299FA7DCu, 0x42C368ADu, 0x05C91BD9u, 0x6E95D4A8u,
    0x7132DFD6u, 0x1A6E10A7u, 0x5D6463D3u, 0x3638ACA2u, 0x0FAEF22Eu, 0x64F23D5Fu,
    0x23F84E2Bu, 0x48A4815Au, 0x57038A24u, 0x3C5F4555u, 0x7B553621u, 0x1009F950u,
    0x441B20DDu, 0x2F47EFACu, 0x684D9CD8u, 0x031153A9u, 0x1CB658D7u, 0x77EA97A6u,
    0x30E0E4D2u, 0x5BBC2BA3u, 0x7D779173u, 0x162B5E02u, 0x51212D76u, 0x3A7DE207u,
    0x25DAE979u, 0x4E862608u, 0x098C557Cu, 0x62D09A0Du, 0x36C24380u, 0x5D9E8CF1u,
    0x1A94FF85u, 0x71C830F4u, 0x6E6F3B8Au, 0x0533F4FBu, 0x4239878Fu, 0x296548FEu,
    0x10F31672u, 0x7BAFD903u, 0x3CA5AA77u, 0x57F96506u, 0x485E6E78u, 0x2302A109u,
    0x6408D27Du, 0x0F541D0Cu, 0x5B46C481u, 0x301A0BF0u, 0x77107884u, 0x1C4CB7F5u,
    0x03EBBC8Bu, 0x68B773FAu, 0x2FBD008Eu, 0x44E1CFFFu, 0x5C91BD96u, 0x37CD72E7u,
    0x70C70193u, 0x1B9BCEE2u, 0x043CC59Cu, 0x6F600AEDu, 0x286A7999u, 0x4336B6E8u,
    0x17246F65u, 0x7C78A014u, 0x3B72D360u, 0x502E1C11u, 0x4F89176Fu, 0x24D5D81Eu,
    0x63DFAB6Au, 0x0883641Bu, 0x31153A97u, 0x5A49F5E6u, 0x1D438692u, 0x761F49E3u,
    0x69B8429Du, 0x02E48DECu, 0x45EEFE98u, 0x2EB231E9u, 0x7AA0E864u, 0x11FC2715u,
    0x56F65461u, 0x3DAA9B10u, 0x220D906Eu, 0x49515F1Fu, 0x0E5B2C6Bu, 0x6507E31Au,
    0x3EBBC8B9u, 0x55E707C8u, 0x12ED74BCu, 0x79B1BBCDu, 0x6616B0B3u, 0x0D4A7FC2u,
    0x4A400CB6u, 0x211CC3C7u, 0x750E1A4Au, 0x1E52D53Bu, 0x5958A64Fu, 0x3204693Eu,
    0x2DA36240u, 0x46FFAD31u, 0x01F5DE45u, 0x6AA91134u, 0x533F4FB8u, 0x386380C9u,
    0x7F69F3BDu, 0x14353CCCu, 0x0B9237B2u, 0x60CEF8C3u, 0x27C48BB7u, 0x4C9844C6u,
    0x188A9D4Bu, 0x73D6523Au, 0x34DC214Eu, 0x5F80EE3Fu, 0x4027E541u, 0x2B7B2A30u,
    0x6C715944u, 0x072D9635u, 0x1F5DE45Cu, 0x74012B2Du, 0x330B5859u, 0x58579728u,
    0x47F09C56u, 0x2CAC5327u, 0x6BA62053u, 0x00FAEF22u, 0x54E836AFu, 0x3FB4F9DEu,
    0x78BE8AAAu, 0x13E245DBu, 0x0C454EA5u, 0x671981D4u, 0x2013F2A0u, 0x4B4F3DD1u,
    0x72D9635Du, 0x1985AC2Cu, 0x5E8FDF58u, 0x35D31029u, 0x2A741B57u, 0x4128D426u,
    0x0622A752u, 0x6D7E6823u, 0x396CB1AEu, 0x52307EDFu, 0x153A0DABu, 0x7E66C2DAu,
    0x61C1C9A4u, 0x0A9D06D5u, 0x4D9775A1u, 0x26CBBAD0u,
};
inline uint32_t crcFenceTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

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

// FenceDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct FenceDecoder {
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

enum class EpochModeStable : uint16_t {
    Open = 0,
    Active = 1,
    Shared = 4,
    Draining = 12,
    Locked = 16,
    Sensor = 20,
    Sequenced = 24,
    Staged = 7,
    Occluded = 8,
    Culled = 18,
    Closed = 10,
    Streaming = 11,
    Dirty = 13,
    Unique = 26,
    Authoritative = 14,
    Ordered = 30,
    Resolved = 17,
    Static = 19,
    None = 36
};
inline const char* toString(EpochModeStable v) {
    switch (v) {
        case EpochModeStable::Open: return "Open";
        case EpochModeStable::Active: return "Active";
        case EpochModeStable::Shared: return "Shared";
        case EpochModeStable::Draining: return "Draining";
        case EpochModeStable::Locked: return "Locked";
        case EpochModeStable::Sensor: return "Sensor";
        case EpochModeStable::Sequenced: return "Sequenced";
        case EpochModeStable::Staged: return "Staged";
        case EpochModeStable::Occluded: return "Occluded";
        case EpochModeStable::Culled: return "Culled";
        case EpochModeStable::Closed: return "Closed";
        case EpochModeStable::Streaming: return "Streaming";
        case EpochModeStable::Dirty: return "Dirty";
        case EpochModeStable::Unique: return "Unique";
        case EpochModeStable::Authoritative: return "Authoritative";
        case EpochModeStable::Ordered: return "Ordered";
        case EpochModeStable::Resolved: return "Resolved";
        case EpochModeStable::Static: return "Static";
        case EpochModeStable::None: return "None";
    }
    return "?";
}

// InputDecoderSparse: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct InputDecoderSparse {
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

// AnchorLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemAnchorLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveAnchorLayout(ItemAnchorLayout* items, size_t n, float avail, float gap = 2.0f) {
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

enum class NodeStateSparse : uint16_t {
    Ready = 0,
    Shared = 1,
    Staged = 4,
    Authoritative = 3,
    Acked = 5,
    Late = 10,
    Reliable = 6,
    Dirty = 28,
    Duplicate = 8,
    Culled = 9,
    Pending = 11,
    Predicted = 44,
    Faded = 24,
    Unreliable = 52,
    Ordered = 29,
    Resolved = 15,
    Closed = 16,
    Sequenced = 68
};
inline const char* toString(NodeStateSparse v) {
    switch (v) {
        case NodeStateSparse::Ready: return "Ready";
        case NodeStateSparse::Shared: return "Shared";
        case NodeStateSparse::Staged: return "Staged";
        case NodeStateSparse::Authoritative: return "Authoritative";
        case NodeStateSparse::Acked: return "Acked";
        case NodeStateSparse::Late: return "Late";
        case NodeStateSparse::Reliable: return "Reliable";
        case NodeStateSparse::Dirty: return "Dirty";
        case NodeStateSparse::Duplicate: return "Duplicate";
        case NodeStateSparse::Culled: return "Culled";
        case NodeStateSparse::Pending: return "Pending";
        case NodeStateSparse::Predicted: return "Predicted";
        case NodeStateSparse::Faded: return "Faded";
        case NodeStateSparse::Unreliable: return "Unreliable";
        case NodeStateSparse::Ordered: return "Ordered";
        case NodeStateSparse::Resolved: return "Resolved";
        case NodeStateSparse::Closed: return "Closed";
        case NodeStateSparse::Sequenced: return "Sequenced";
    }
    return "?";
}

// EntryLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemEntryLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveEntryLayout(ItemEntryLayout* items, size_t n, float avail, float gap = 8.0f) {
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

// AnchorVec: 3-component vector helpers.
struct AnchorVec { float x, y, z; };
inline AnchorVec operator+(AnchorVec a, AnchorVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline AnchorVec operator-(AnchorVec a, AnchorVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline AnchorVec operator*(AnchorVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(AnchorVec a, AnchorVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline AnchorVec cross(AnchorVec a, AnchorVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(AnchorVec a) { return std::sqrt(dot(a, a)); }
inline AnchorVec normalize(AnchorVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : AnchorVec{0, 0, 0}; }
inline AnchorVec lerp(AnchorVec a, AnchorVec b, float t) { return a + (b - a) * t; }

enum class FenceKind : uint16_t {
    Staged = 0,
    Awake = 1,
    Retired = 4,
    Kinematic = 6,
    Open = 16,
    Duplicate = 5,
    Shared = 7,
    Culled = 8,
    Sensor = 17,
    Looping = 36,
    Unreliable = 10,
    Closed = 11,
    None = 48,
    Resident = 52,
    Faded = 14,
    Authoritative = 30,
    Lost = 18,
    Unique = 19,
    Ordered = 20,
    Sleeping = 76,
    Resolved = 40,
    Locked = 42,
    Streaming = 22,
    Idle = 23,
    Corrected = 24
};
inline const char* toString(FenceKind v) {
    switch (v) {
        case FenceKind::Staged: return "Staged";
        case FenceKind::Awake: return "Awake";
        case FenceKind::Retired: return "Retired";
        case FenceKind::Kinematic: return "Kinematic";
        case FenceKind::Open: return "Open";
        case FenceKind::Duplicate: return "Duplicate";
        case FenceKind::Shared: return "Shared";
        case FenceKind::Culled: return "Culled";
        case FenceKind::Sensor: return "Sensor";
        case FenceKind::Looping: return "Looping";
        case FenceKind::Unreliable: return "Unreliable";
        case FenceKind::Closed: return "Closed";
        case FenceKind::None: return "None";
        case FenceKind::Resident: return "Resident";
        case FenceKind::Faded: return "Faded";
        case FenceKind::Authoritative: return "Authoritative";
        case FenceKind::Lost: return "Lost";
        case FenceKind::Unique: return "Unique";
        case FenceKind::Ordered: return "Ordered";
        case FenceKind::Sleeping: return "Sleeping";
        case FenceKind::Resolved: return "Resolved";
        case FenceKind::Locked: return "Locked";
        case FenceKind::Streaming: return "Streaming";
        case FenceKind::Idle: return "Idle";
        case FenceKind::Corrected: return "Corrected";
    }
    return "?";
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

// EpochLayoutEx: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemEpochLayoutEx { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveEpochLayoutEx(ItemEpochLayoutEx* items, size_t n, float avail, float gap = 2.0f) {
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

// SpanSinkFast: ring of formatted log records; oldest overwritten when full.
class SpanSinkFast {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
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

// ReplicaLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemReplicaLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveReplicaLayout(ItemReplicaLayout* items, size_t n, float avail, float gap = 8.0f) {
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
