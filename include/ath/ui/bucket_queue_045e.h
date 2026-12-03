// include/ath/ui/bucket_queue_045e.h
// ath engine 41.30-beta -- ui/ui
#pragma once
#include <condition_variable>
#include <cmath>
#include <thread>
#include <memory>
#include <mutex>
#include <array>
#include <vector>
#include <new>
#include <atomic>
#include <cstddef>
#include "ath/ui/ticket_index_01aa.h"
#include "ath/audio/packet_heap_0229.h"

namespace ath::ui {

static constexpr const char* kBuild_045e = "41.30-beta";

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

// IslandSink: ring of formatted log records; oldest overwritten when full.
class IslandSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// RegionTable: reflected CRC table for polynomial 0xDEE785D9.
static const uint32_t kRegionTable[256] = {
    0x00000000u, 0xD73890B6u, 0x13BE2ADFu, 0xC486BA69u, 0x277C55BEu, 0xF044C508u,
    0x34C27F61u, 0xE3FAEFD7u, 0x4EF8AB7Cu, 0x99C03BCAu, 0x5D4681A3u, 0x8A7E1115u,
    0x6984FEC2u, 0xBEBC6E74u, 0x7A3AD41Du, 0xAD0244ABu, 0x9DF156F8u, 0x4AC9C64Eu,
    0x8E4F7C27u, 0x5977EC91u, 0xBA8D0346u, 0x6DB593F0u, 0xA9332999u, 0x7E0BB92Fu,
    0xD309FD84u, 0x04316D32u, 0xC0B7D75Bu, 0x178F47EDu, 0xF475A83Au, 0x234D388Cu,
    0xE7CB82E5u, 0x30F31253u, 0x862DA643u, 0x511536F5u, 0x95938C9Cu, 0x42AB1C2Au,
    0xA151F3FDu, 0x7669634Bu, 0xB2EFD922u, 0x65D74994u, 0xC8D50D3Fu, 0x1FED9D89u,
    0xDB6B27E0u, 0x0C53B756u, 0xEFA95881u, 0x3891C837u, 0xFC17725Eu, 0x2B2FE2E8u,
    0x1BDCF0BBu, 0xCCE4600Du, 0x0862DA64u, 0xDF5A4AD2u, 0x3CA0A505u, 0xEB9835B3u,
    0x2F1E8FDAu, 0xF8261F6Cu, 0x55245BC7u, 0x821CCB71u, 0x469A7118u, 0x91A2E1AEu,
    0x72580E79u, 0xA5609ECFu, 0x61E624A6u, 0xB6DEB410u, 0xB1944735u, 0x66ACD783u,
    0xA22A6DEAu, 0x7512FD5Cu, 0x96E8128Bu, 0x41D0823Du, 0x85563854u, 0x526EA8E2u,
    0xFF6CEC49u, 0x28547CFFu, 0xECD2C696u, 0x3BEA5620u, 0xD810B9F7u, 0x0F282941u,
    0xCBAE9328u, 0x1C96039Eu, 0x2C6511CDu, 0xFB5D817Bu, 0x3FDB3B12u, 0xE8E3ABA4u,
    0x0B194473u, 0xDC21D4C5u, 0x18A76EACu, 0xCF9FFE1Au, 0x629DBAB1u, 0xB5A52A07u,
    0x7123906Eu, 0xA61B00D8u, 0x45E1EF0Fu, 0x92D97FB9u, 0x565FC5D0u, 0x81675566u,
    0x37B9E176u, 0xE08171C0u, 0x2407CBA9u, 0xF33F5B1Fu, 0x10C5B4C8u, 0xC7FD247Eu,
    0x037B9E17u, 0xD4430EA1u, 0x79414A0Au, 0xAE79DABCu, 0x6AFF60D5u, 0xBDC7F063u,
    0x5E3D1FB4u, 0x89058F02u, 0x4D83356Bu, 0x9ABBA5DDu, 0xAA48B78Eu, 0x7D702738u,
    0xB9F69D51u, 0x6ECE0DE7u, 0x8D34E230u, 0x5A0C7286u, 0x9E8AC8EFu, 0x49B25859u,
    0xE4B01CF2u, 0x33888C44u, 0xF70E362Du, 0x2036A69Bu, 0xC3CC494Cu, 0x14F4D9FAu,
    0xD0726393u, 0x074AF325u, 0xDEE785D9u, 0x09DF156Fu, 0xCD59AF06u, 0x1A613FB0u,
    0xF99BD067u, 0x2EA340D1u, 0xEA25FAB8u, 0x3D1D6A0Eu, 0x901F2EA5u, 0x4727BE13u,
    0x83A1047Au, 0x549994CCu, 0xB7637B1Bu, 0x605BEBADu, 0xA4DD51C4u, 0x73E5C172u,
    0x4316D321u, 0x942E4397u, 0x50A8F9FEu, 0x87906948u, 0x646A869Fu, 0xB3521629u,
    0x77D4AC40u, 0xA0EC3CF6u, 0x0DEE785Du, 0xDAD6E8EBu, 0x1E505282u, 0xC968C234u,
    0x2A922DE3u, 0xFDAABD55u, 0x392C073Cu, 0xEE14978Au, 0x58CA239Au, 0x8FF2B32Cu,
    0x4B740945u, 0x9C4C99F3u, 0x7FB67624u, 0xA88EE692u, 0x6C085CFBu, 0xBB30CC4Du,
    0x163288E6u, 0xC10A1850u, 0x058CA239u, 0xD2B4328Fu, 0x314EDD58u, 0xE6764DEEu,
    0x22F0F787u, 0xF5C86731u, 0xC53B7562u, 0x1203E5D4u, 0xD6855FBDu, 0x01BDCF0Bu,
    0xE24720DCu, 0x357FB06Au, 0xF1F90A03u, 0x26C19AB5u, 0x8BC3DE1Eu, 0x5CFB4EA8u,
    0x987DF4C1u, 0x4F456477u, 0xACBF8BA0u, 0x7B871B16u, 0xBF01A17Fu, 0x683931C9u,
    0x6F73C2ECu, 0xB84B525Au, 0x7CCDE833u, 0xABF57885u, 0x480F9752u, 0x9F3707E4u,
    0x5BB1BD8Du, 0x8C892D3Bu, 0x218B6990u, 0xF6B3F926u, 0x3235434Fu, 0xE50DD3F9u,
    0x06F73C2Eu, 0xD1CFAC98u, 0x154916F1u, 0xC2718647u, 0xF2829414u, 0x25BA04A2u,
    0xE13CBECBu, 0x36042E7Du, 0xD5FEC1AAu, 0x02C6511Cu, 0xC640EB75u, 0x11787BC3u,
    0xBC7A3F68u, 0x6B42AFDEu, 0xAFC415B7u, 0x78FC8501u, 0x9B066AD6u, 0x4C3EFA60u,
    0x88B84009u, 0x5F80D0BFu, 0xE95E64AFu, 0x3E66F419u, 0xFAE04E70u, 0x2DD8DEC6u,
    0xCE223111u, 0x191AA1A7u, 0xDD9C1BCEu, 0x0AA48B78u, 0xA7A6CFD3u, 0x709E5F65u,
    0xB418E50Cu, 0x632075BAu, 0x80DA9A6Du, 0x57E20ADBu, 0x9364B0B2u, 0x445C2004u,
    0x74AF3257u, 0xA397A2E1u, 0x67111888u, 0xB029883Eu, 0x53D367E9u, 0x84EBF75Fu,
    0x406D4D36u, 0x9755DD80u, 0x3A57992Bu, 0xED6F099Du, 0x29E9B3F4u, 0xFED12342u,
    0x1D2BCC95u, 0xCA135C23u, 0x0E95E64Au, 0xD9AD76FCu,
};
inline uint32_t crcRegionTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kRegionTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// CursorLayoutEx: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemCursorLayoutEx { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveCursorLayoutEx(ItemCursorLayoutEx* items, size_t n, float avail, float gap = 8.0f) {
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

// SlotLayoutStable: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemSlotLayoutStable { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveSlotLayoutStable(ItemSlotLayoutStable* items, size_t n, float avail, float gap = 2.0f) {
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

enum class ReplicaMode : uint16_t {
    Faded = 0,
    Clean = 4,
    Dynamic = 5,
    Idle = 3,
    Resident = 8,
    Retired = 10,
    Awake = 12,
    Late = 14,
    Stalled = 16,
    None = 18,
    Unreliable = 11,
    Active = 44,
    Locked = 13,
    Corrected = 15,
    Sequenced = 17,
    Reliable = 19,
    Pending = 32,
    Muted = 34,
    Sleeping = 72,
    Shared = 76,
    Streaming = 20,
    Interpolated = 21,
    Trigger = 22,
    Sensor = 92,
    Predicted = 24,
    OneShot = 50
};
inline const char* toString(ReplicaMode v) {
    switch (v) {
        case ReplicaMode::Faded: return "Faded";
        case ReplicaMode::Clean: return "Clean";
        case ReplicaMode::Dynamic: return "Dynamic";
        case ReplicaMode::Idle: return "Idle";
        case ReplicaMode::Resident: return "Resident";
        case ReplicaMode::Retired: return "Retired";
        case ReplicaMode::Awake: return "Awake";
        case ReplicaMode::Late: return "Late";
        case ReplicaMode::Stalled: return "Stalled";
        case ReplicaMode::None: return "None";
        case ReplicaMode::Unreliable: return "Unreliable";
        case ReplicaMode::Active: return "Active";
        case ReplicaMode::Locked: return "Locked";
        case ReplicaMode::Corrected: return "Corrected";
        case ReplicaMode::Sequenced: return "Sequenced";
        case ReplicaMode::Reliable: return "Reliable";
        case ReplicaMode::Pending: return "Pending";
        case ReplicaMode::Muted: return "Muted";
        case ReplicaMode::Sleeping: return "Sleeping";
        case ReplicaMode::Shared: return "Shared";
        case ReplicaMode::Streaming: return "Streaming";
        case ReplicaMode::Interpolated: return "Interpolated";
        case ReplicaMode::Trigger: return "Trigger";
        case ReplicaMode::Sensor: return "Sensor";
        case ReplicaMode::Predicted: return "Predicted";
        case ReplicaMode::OneShot: return "OneShot";
    }
    return "?";
}

inline uint32_t hashChunkMixEx(const void* data, size_t n, uint32_t seed = 0xA02747A0u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x56DC5741u; k = (k << 13) | (k >> 19); k *= 0x7497FB85u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x324CFB58u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x56DC5741u; t = (t << 13) | (t >> 19); t *= 0x7497FB85u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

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

// SocketLayoutMt: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemSocketLayoutMt { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveSocketLayoutMt(ItemSocketLayoutMt* items, size_t n, float avail, float gap = 8.0f) {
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

// RegionDecoderLocal: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct RegionDecoderLocal {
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

// LaneTable: reflected CRC table for polynomial 0x6991BAED.
static const uint32_t kLaneTable[256] = {
    0x00000000u, 0x0239E849u, 0x0473D092u, 0x064A38DBu, 0x08E7A124u, 0x0ADE496Du,
    0x0C9471B6u, 0x0EAD99FFu, 0x11CF4248u, 0x13F6AA01u, 0x15BC92DAu, 0x17857A93u,
    0x1928E36Cu, 0x1B110B25u, 0x1D5B33FEu, 0x1F62DBB7u, 0x239E8490u, 0x21A76CD9u,
    0x27ED5402u, 0x25D4BC4Bu, 0x2B7925B4u, 0x2940CDFDu, 0x2F0AF526u, 0x2D331D6Fu,
    0x3251C6D8u, 0x30682E91u, 0x3622164Au, 0x341BFE03u, 0x3AB667FCu, 0x388F8FB5u,
    0x3EC5B76Eu, 0x3CFC5F27u, 0x473D0920u, 0x4504E169u, 0x434ED9B2u, 0x417731FBu,
    0x4FDAA804u, 0x4DE3404Du, 0x4BA97896u, 0x499090DFu, 0x56F24B68u, 0x54CBA321u,
    0x52819BFAu, 0x50B873B3u, 0x5E15EA4Cu, 0x5C2C0205u, 0x5A663ADEu, 0x585FD297u,
    0x64A38DB0u, 0x669A65F9u, 0x60D05D22u, 0x62E9B56Bu, 0x6C442C94u, 0x6E7DC4DDu,
    0x6837FC06u, 0x6A0E144Fu, 0x756CCFF8u, 0x775527B1u, 0x711F1F6Au, 0x7326F723u,
    0x7D8B6EDCu, 0x7FB28695u, 0x79F8BE4Eu, 0x7BC15607u, 0x5D59679Bu, 0x5F608FD2u,
    0x592AB709u, 0x5B135F40u, 0x55BEC6BFu, 0x57872EF6u, 0x51CD162Du, 0x53F4FE64u,
    0x4C9625D3u, 0x4EAFCD9Au, 0x48E5F541u, 0x4ADC1D08u, 0x447184F7u, 0x46486CBEu,
    0x40025465u, 0x423BBC2Cu, 0x7EC7E30Bu, 0x7CFE0B42u, 0x7AB43399u, 0x788DDBD0u,
    0x7620422Fu, 0x7419AA66u, 0x725392BDu, 0x706A7AF4u, 0x6F08A143u, 0x6D31490Au,
    0x6B7B71D1u, 0x69429998u, 0x67EF0067u, 0x65D6E82Eu, 0x639CD0F5u, 0x61A538BCu,
    0x1A646EBBu, 0x185D86F2u, 0x1E17BE29u, 0x1C2E5660u, 0x1283CF9Fu, 0x10BA27D6u,
    0x16F01F0Du, 0x14C9F744u, 0x0BAB2CF3u, 0x0992C4BAu, 0x0FD8FC61u, 0x0DE11428u,
    0x034C8DD7u, 0x0175659Eu, 0x073F5D45u, 0x0506B50Cu, 0x39FAEA2Bu, 0x3BC30262u,
    0x3D893AB9u, 0x3FB0D2F0u, 0x311D4B0Fu, 0x3324A346u, 0x356E9B9Du, 0x375773D4u,
    0x2835A863u, 0x2A0C402Au, 0x2C4678F1u, 0x2E7F90B8u, 0x20D20947u, 0x22EBE10Eu,
    0x24A1D9D5u, 0x2698319Cu, 0x6991BAEDu, 0x6BA852A4u, 0x6DE26A7Fu, 0x6FDB8236u,
    0x61761BC9u, 0x634FF380u, 0x6505CB5Bu, 0x673C2312u, 0x785EF8A5u, 0x7A6710ECu,
    0x7C2D2837u, 0x7E14C07Eu, 0x70B95981u, 0x7280B1C8u, 0x74CA8913u, 0x76F3615Au,
    0x4A0F3E7Du, 0x4836D634u, 0x4E7CEEEFu, 0x4C4506A6u, 0x42E89F59u, 0x40D17710u,
    0x469B4FCBu, 0x44A2A782u, 0x5BC07C35u, 0x59F9947Cu, 0x5FB3ACA7u, 0x5D8A44EEu,
    0x5327DD11u, 0x511E3558u, 0x57540D83u, 0x556DE5CAu, 0x2EACB3CDu, 0x2C955B84u,
    0x2ADF635Fu, 0x28E68B16u, 0x264B12E9u, 0x2472FAA0u, 0x2238C27Bu, 0x20012A32u,
    0x3F63F185u, 0x3D5A19CCu, 0x3B102117u, 0x3929C95Eu, 0x378450A1u, 0x35BDB8E8u,
    0x33F78033u, 0x31CE687Au, 0x0D32375Du, 0x0F0BDF14u, 0x0941E7CFu, 0x0B780F86u,
    0x05D59679u, 0x07EC7E30u, 0x01A646EBu, 0x039FAEA2u, 0x1CFD7515u, 0x1EC49D5Cu,
    0x188EA587u, 0x1AB74DCEu, 0x141AD431u, 0x16233C78u, 0x106904A3u, 0x1250ECEAu,
    0x34C8DD76u, 0x36F1353Fu, 0x30BB0DE4u, 0x3282E5ADu, 0x3C2F7C52u, 0x3E16941Bu,
    0x385CACC0u, 0x3A654489u, 0x25079F3Eu, 0x273E7777u, 0x21744FACu, 0x234DA7E5u,
    0x2DE03E1Au, 0x2FD9D653u, 0x2993EE88u, 0x2BAA06C1u, 0x175659E6u, 0x156FB1AFu,
    0x13258974u, 0x111C613Du, 0x1FB1F8C2u, 0x1D88108Bu, 0x1BC22850u, 0x19FBC019u,
    0x06991BAEu, 0x04A0F3E7u, 0x02EACB3Cu, 0x00D32375u, 0x0E7EBA8Au, 0x0C4752C3u,
    0x0A0D6A18u, 0x08348251u, 0x73F5D456u, 0x71CC3C1Fu, 0x778604C4u, 0x75BFEC8Du,
    0x7B127572u, 0x792B9D3Bu, 0x7F61A5E0u, 0x7D584DA9u, 0x623A961Eu, 0x60037E57u,
    0x6649468Cu, 0x6470AEC5u, 0x6ADD373Au, 0x68E4DF73u, 0x6EAEE7A8u, 0x6C970FE1u,
    0x506B50C6u, 0x5252B88Fu, 0x54188054u, 0x5621681Du, 0x588CF1E2u, 0x5AB519ABu,
    0x5CFF2170u, 0x5EC6C939u, 0x41A4128Eu, 0x439DFAC7u, 0x45D7C21Cu, 0x47EE2A55u,
    0x4943B3AAu, 0x4B7A5BE3u, 0x4D306338u, 0x4F098B71u,
};
inline uint32_t crcLaneTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLaneTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SocketLayoutLinear: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemSocketLayoutLinear { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveSocketLayoutLinear(ItemSocketLayoutLinear* items, size_t n, float avail, float gap = 0.0f) {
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

// TokenLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemTokenLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveTokenLayout(ItemTokenLayout* items, size_t n, float avail, float gap = 0.0f) {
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

// ChannelLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemChannelLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveChannelLayout(ItemChannelLayout* items, size_t n, float avail, float gap = 8.0f) {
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

// BatchLayoutStable: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBatchLayoutStable { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBatchLayoutStable(ItemBatchLayoutStable* items, size_t n, float avail, float gap = 8.0f) {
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

// TicketTableEx: reflected CRC table for polynomial 0x053100DB.
static const uint32_t kTicketTableEx[256] = {
    0x00000000u, 0x0430F6E2u, 0x0203EC73u, 0x06331A91u, 0x0407D8E6u, 0x00372E04u,
    0x06043495u, 0x0234C277u, 0x026DB07Bu, 0x065D4699u, 0x006E5C08u, 0x045EAAEAu,
    0x066A689Du, 0x025A9E7Fu, 0x046984EEu, 0x0059720Cu, 0x04DB60F6u, 0x00EB9614u,
    0x06D88C85u, 0x02E87A67u, 0x00DCB810u, 0x04EC4EF2u, 0x02DF5463u, 0x06EFA281u,
    0x06B6D08Du, 0x0286266Fu, 0x04B53CFEu, 0x0085CA1Cu, 0x02B1086Bu, 0x0681FE89u,
    0x00B2E418u, 0x048212FAu, 0x03D4C05Bu, 0x07E436B9u, 0x01D72C28u, 0x05E7DACAu,
    0x07D318BDu, 0x03E3EE5Fu, 0x05D0F4CEu, 0x01E0022Cu, 0x01B97020u, 0x058986C2u,
    0x03BA9C53u, 0x078A6AB1u, 0x05BEA8C6u, 0x018E5E24u, 0x07BD44B5u, 0x038DB257u,
    0x070FA0ADu, 0x033F564Fu, 0x050C4CDEu, 0x013CBA3Cu, 0x0308784Bu, 0x07388EA9u,
    0x010B9438u, 0x053B62DAu, 0x056210D6u, 0x0152E634u, 0x0761FCA5u, 0x03510A47u,
    0x0165C830u, 0x05553ED2u, 0x03662443u, 0x0756D2A1u, 0x07A980B6u, 0x03997654u,
    0x05AA6CC5u, 0x019A9A27u, 0x03AE5850u, 0x079EAEB2u, 0x01ADB423u, 0x059D42C1u,
    0x05C430CDu, 0x01F4C62Fu, 0x07C7DCBEu, 0x03F72A5Cu, 0x01C3E82Bu, 0x05F31EC9u,
    0x03C00458u, 0x07F0F2BAu, 0x0372E040u, 0x074216A2u, 0x01710C33u, 0x0541FAD1u,
    0x077538A6u, 0x0345CE44u, 0x0576D4D5u, 0x01462237u, 0x011F503Bu, 0x052FA6D9u,
    0x031CBC48u, 0x072C4AAAu, 0x051888DDu, 0x01287E3Fu, 0x071B64AEu, 0x032B924Cu,
    0x047D40EDu, 0x004DB60Fu, 0x067EAC9Eu, 0x024E5A7Cu, 0x007A980Bu, 0x044A6EE9u,
    0x02797478u, 0x0649829Au, 0x0610F096u, 0x02200674u, 0x04131CE5u, 0x0023EA07u,
    0x02172870u, 0x0627DE92u, 0x0014C403u, 0x042432E1u, 0x00A6201Bu, 0x0496D6F9u,
    0x02A5CC68u, 0x06953A8Au, 0x04A1F8FDu, 0x00910E1Fu, 0x06A2148Eu, 0x0292E26Cu,
    0x02CB9060u, 0x06FB6682u, 0x00C87C13u, 0x04F88AF1u, 0x06CC4886u, 0x02FCBE64u,
    0x04CFA4F5u, 0x00FF5217u, 0x053100DBu, 0x0101F639u, 0x0732ECA8u, 0x03021A4Au,
    0x0136D83Du, 0x05062EDFu, 0x0335344Eu, 0x0705C2ACu, 0x075CB0A0u, 0x036C4642u,
    0x055F5CD3u, 0x016FAA31u, 0x035B6846u, 0x076B9EA4u, 0x01588435u, 0x056872D7u,
    0x01EA602Du, 0x05DA96CFu, 0x03E98C5Eu, 0x07D97ABCu, 0x05EDB8CBu, 0x01DD4E29u,
    0x07EE54B8u, 0x03DEA25Au, 0x0387D056u, 0x07B726B4u, 0x01843C25u, 0x05B4CAC7u,
    0x078008B0u, 0x03B0FE52u, 0x0583E4C3u, 0x01B31221u, 0x06E5C080u, 0x02D53662u,
    0x04E62CF3u, 0x00D6DA11u, 0x02E21866u, 0x06D2EE84u, 0x00E1F415u, 0x04D102F7u,
    0x048870FBu, 0x00B88619u, 0x068B9C88u, 0x02BB6A6Au, 0x008FA81Du, 0x04BF5EFFu,
    0x028C446Eu, 0x06BCB28Cu, 0x023EA076u, 0x060E5694u, 0x003D4C05u, 0x040DBAE7u,
    0x06397890u, 0x02098E72u, 0x043A94E3u, 0x000A6201u, 0x0053100Du, 0x0463E6EFu,
    0x0250FC7Eu, 0x06600A9Cu, 0x0454C8EBu, 0x00643E09u, 0x06572498u, 0x0267D27Au,
    0x0298806Du, 0x06A8768Fu, 0x009B6C1Eu, 0x04AB9AFCu, 0x069F588Bu, 0x02AFAE69u,
    0x049CB4F8u, 0x00AC421Au, 0x00F53016u, 0x04C5C6F4u, 0x02F6DC65u, 0x06C62A87u,
    0x04F2E8F0u, 0x00C21E12u, 0x06F10483u, 0x02C1F261u, 0x0643E09Bu, 0x02731679u,
    0x04400CE8u, 0x0070FA0Au, 0x0244387Du, 0x0674CE9Fu, 0x0047D40Eu, 0x047722ECu,
    0x042E50E0u, 0x001EA602u, 0x062DBC93u, 0x021D4A71u, 0x00298806u, 0x04197EE4u,
    0x022A6475u, 0x061A9297u, 0x014C4036u, 0x057CB6D4u, 0x034FAC45u, 0x077F5AA7u,
    0x054B98D0u, 0x017B6E32u, 0x074874A3u, 0x03788241u, 0x0321F04Du, 0x071106AFu,
    0x01221C3Eu, 0x0512EADCu, 0x072628ABu, 0x0316DE49u, 0x0525C4D8u, 0x0115323Au,
    0x059720C0u, 0x01A7D622u, 0x0794CCB3u, 0x03A43A51u, 0x0190F826u, 0x05A00EC4u,
    0x03931455u, 0x07A3E2B7u, 0x07FA90BBu, 0x03CA6659u, 0x05F97CC8u, 0x01C98A2Au,
    0x03FD485Du, 0x07CDBEBFu, 0x01FEA42Eu, 0x05CE52CCu,
};
inline uint32_t crcTicketTableEx(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTicketTableEx[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashNodeMixPacked(const void* data, size_t n, uint32_t seed = 0x498AC1A6u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x0EB7C36Fu; k = (k << 17) | (k >> 15); k *= 0x95232DB1u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x1CF6A425u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x0EB7C36Fu; t = (t << 17) | (t >> 15); t *= 0x95232DB1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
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

// RegionLayoutStable: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemRegionLayoutStable { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveRegionLayoutStable(ItemRegionLayoutStable* items, size_t n, float avail, float gap = 2.0f) {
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

// ChannelDecoderShared: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ChannelDecoderShared {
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

} // namespace ath::ui
