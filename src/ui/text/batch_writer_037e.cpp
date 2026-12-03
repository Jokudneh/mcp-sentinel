// src/ui/text/batch_writer_037e.cpp
// ath engine 41.30-beta -- ui/text
#include <utility>
#include <array>
#include <cstring>
#include <string>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <new>
#include <memory>
#include <mutex>
#include "ath/ui/token_codec_09a4.h"
#include "ath/render/fence_ring_0b2c.h"
#include "ath/ui/bucket_tree_033b.h"

namespace ath::ui {

static constexpr const char* kBuild_037e = "41.30-beta";

inline uint32_t hashIslandMix(const void* data, size_t n, uint32_t seed = 0x891133CDu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2436FB19u; k = (k << 15) | (k >> 17); k *= 0xA4E41F15u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x40381396u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2436FB19u; t = (t << 15) | (t >> 17); t *= 0xA4E41F15u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EpochDecoderOrdered: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct EpochDecoderOrdered {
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

// LaneVec: 3-component vector helpers.
struct LaneVec { float x, y, z; };
inline LaneVec operator+(LaneVec a, LaneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVec operator-(LaneVec a, LaneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVec operator*(LaneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVec a, LaneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVec cross(LaneVec a, LaneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVec a) { return std::sqrt(dot(a, a)); }
inline LaneVec normalize(LaneVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : LaneVec{0, 0, 0}; }
inline LaneVec lerp(LaneVec a, LaneVec b, float t) { return a + (b - a) * t; }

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

// ChunkLayoutShared: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemChunkLayoutShared { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveChunkLayoutShared(ItemChunkLayoutShared* items, size_t n, float avail, float gap = 8.0f) {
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

// GlyphLayoutLocal: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemGlyphLayoutLocal { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveGlyphLayoutLocal(ItemGlyphLayoutLocal* items, size_t n, float avail, float gap = 8.0f) {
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
inline float solveBoneLayout(ItemBoneLayout* items, size_t n, float avail, float gap = 8.0f) {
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

enum class EpochModeEx : uint16_t {
    Idle = 0,
    Locked = 4,
    Unique = 2,
    Culled = 3,
    Static = 5,
    Corrected = 6,
    Dirty = 7,
    Staged = 8,
    Resident = 9,
    Looping = 36,
    Unreliable = 10,
    Kinematic = 22,
    Shared = 12,
    Ordered = 13,
    Ready = 28,
    Closed = 60,
    Stalled = 64,
    Retired = 17,
    Streaming = 18,
    Faded = 19,
    Resolved = 80,
    Duplicate = 42,
    Visible = 88,
    Trigger = 92
};
inline const char* toString(EpochModeEx v) {
    switch (v) {
        case EpochModeEx::Idle: return "Idle";
        case EpochModeEx::Locked: return "Locked";
        case EpochModeEx::Unique: return "Unique";
        case EpochModeEx::Culled: return "Culled";
        case EpochModeEx::Static: return "Static";
        case EpochModeEx::Corrected: return "Corrected";
        case EpochModeEx::Dirty: return "Dirty";
        case EpochModeEx::Staged: return "Staged";
        case EpochModeEx::Resident: return "Resident";
        case EpochModeEx::Looping: return "Looping";
        case EpochModeEx::Unreliable: return "Unreliable";
        case EpochModeEx::Kinematic: return "Kinematic";
        case EpochModeEx::Shared: return "Shared";
        case EpochModeEx::Ordered: return "Ordered";
        case EpochModeEx::Ready: return "Ready";
        case EpochModeEx::Closed: return "Closed";
        case EpochModeEx::Stalled: return "Stalled";
        case EpochModeEx::Retired: return "Retired";
        case EpochModeEx::Streaming: return "Streaming";
        case EpochModeEx::Faded: return "Faded";
        case EpochModeEx::Resolved: return "Resolved";
        case EpochModeEx::Duplicate: return "Duplicate";
        case EpochModeEx::Visible: return "Visible";
        case EpochModeEx::Trigger: return "Trigger";
    }
    return "?";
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

// TileLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemTileLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveTileLayout(ItemTileLayout* items, size_t n, float avail, float gap = 4.0f) {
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

// TicketSinkEx: ring of formatted log records; oldest overwritten when full.
class TicketSinkEx {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// IslandTableLocal: reflected CRC table for polynomial 0x510C9201.
static const uint32_t kIslandTableLocal[256] = {
    0x00000000u, 0x6196EB1Du, 0x6134F239u, 0x00A21924u, 0x6070C071u, 0x01E62B6Cu,
    0x01443248u, 0x60D2D955u, 0x62F8A4E1u, 0x036E4FFCu, 0x03CC56D8u, 0x625ABDC5u,
    0x02886490u, 0x631E8F8Du, 0x63BC96A9u, 0x022A7DB4u, 0x67E86DC1u, 0x067E86DCu,
    0x06DC9FF8u, 0x674A74E5u, 0x0798ADB0u, 0x660E46ADu, 0x66AC5F89u, 0x073AB494u,
    0x0510C920u, 0x6486223Du, 0x64243B19u, 0x05B2D004u, 0x65600951u, 0x04F6E24Cu,
    0x0454FB68u, 0x65C21075u, 0x6DC9FF81u, 0x0C5F149Cu, 0x0CFD0DB8u, 0x6D6BE6A5u,
    0x0DB93FF0u, 0x6C2FD4EDu, 0x6C8DCDC9u, 0x0D1B26D4u, 0x0F315B60u, 0x6EA7B07Du,
    0x6E05A959u, 0x0F934244u, 0x6F419B11u, 0x0ED7700Cu, 0x0E756928u, 0x6FE38235u,
    0x0A219240u, 0x6BB7795Du, 0x6B156079u, 0x0A838B64u, 0x6A515231u, 0x0BC7B92Cu,
    0x0B65A008u, 0x6AF34B15u, 0x68D936A1u, 0x094FDDBCu, 0x09EDC498u, 0x687B2F85u,
    0x08A9F6D0u, 0x693F1DCDu, 0x699D04E9u, 0x080BEFF4u, 0x798ADB01u, 0x181C301Cu,
    0x18BE2938u, 0x7928C225u, 0x19FA1B70u, 0x786CF06Du, 0x78CEE949u, 0x19580254u,
    0x1B727FE0u, 0x7AE494FDu, 0x7A468DD9u, 0x1BD066C4u, 0x7B02BF91u, 0x1A94548Cu,
    0x1A364DA8u, 0x7BA0A6B5u, 0x1E62B6C0u, 0x7FF45DDDu, 0x7F5644F9u, 0x1EC0AFE4u,
    0x7E1276B1u, 0x1F849DACu, 0x1F268488u, 0x7EB06F95u, 0x7C9A1221u, 0x1D0CF93Cu,
    0x1DAEE018u, 0x7C380B05u, 0x1CEAD250u, 0x7D7C394Du, 0x7DDE2069u, 0x1C48CB74u,
    0x14432480u, 0x75D5CF9Du, 0x7577D6B9u, 0x14E13DA4u, 0x7433E4F1u, 0x15A50FECu,
    0x150716C8u, 0x7491FDD5u, 0x76BB8061u, 0x172D6B7Cu, 0x178F7258u, 0x76199945u,
    0x16CB4010u, 0x775DAB0Du, 0x77FFB229u, 0x16695934u, 0x73AB4941u, 0x123DA25Cu,
    0x129FBB78u, 0x73095065u, 0x13DB8930u, 0x724D622Du, 0x72EF7B09u, 0x13799014u,
    0x1153EDA0u, 0x70C506BDu, 0x70671F99u, 0x11F1F484u, 0x71232DD1u, 0x10B5C6CCu,
    0x1017DFE8u, 0x718134F5u, 0x510C9201u, 0x309A791Cu, 0x30386038u, 0x51AE8B25u,
    0x317C5270u, 0x50EAB96Du, 0x5048A049u, 0x31DE4B54u, 0x33F436E0u, 0x5262DDFDu,
    0x52C0C4D9u, 0x33562FC4u, 0x5384F691u, 0x32121D8Cu, 0x32B004A8u, 0x5326EFB5u,
    0x36E4FFC0u, 0x577214DDu, 0x57D00DF9u, 0x3646E6E4u, 0x56943FB1u, 0x3702D4ACu,
    0x37A0CD88u, 0x56362695u, 0x541C5B21u, 0x358AB03Cu, 0x3528A918u, 0x54BE4205u,
    0x346C9B50u, 0x55FA704Du, 0x55586969u, 0x34CE8274u, 0x3CC56D80u, 0x5D53869Du,
    0x5DF19FB9u, 0x3C6774A4u, 0x5CB5ADF1u, 0x3D2346ECu, 0x3D815FC8u, 0x5C17B4D5u,
    0x5E3DC961u, 0x3FAB227Cu, 0x3F093B58u, 0x5E9FD045u, 0x3E4D0910u, 0x5FDBE20Du,
    0x5F79FB29u, 0x3EEF1034u, 0x5B2D0041u, 0x3ABBEB5Cu, 0x3A19F278u, 0x5B8F1965u,
    0x3B5DC030u, 0x5ACB2B2Du, 0x5A693209u, 0x3BFFD914u, 0x39D5A4A0u, 0x58434FBDu,
    0x58E15699u, 0x3977BD84u, 0x59A564D1u, 0x38338FCCu, 0x389196E8u, 0x59077DF5u,
    0x28864900u, 0x4910A21Du, 0x49B2BB39u, 0x28245024u, 0x48F68971u, 0x2960626Cu,
    0x29C27B48u, 0x48549055u, 0x4A7EEDE1u, 0x2BE806FCu, 0x2B4A1FD8u, 0x4ADCF4C5u,
    0x2A0E2D90u, 0x4B98C68Du, 0x4B3ADFA9u, 0x2AAC34B4u, 0x4F6E24C1u, 0x2EF8CFDCu,
    0x2E5AD6F8u, 0x4FCC3DE5u, 0x2F1EE4B0u, 0x4E880FADu, 0x4E2A1689u, 0x2FBCFD94u,
    0x2D968020u, 0x4C006B3Du, 0x4CA27219u, 0x2D349904u, 0x4DE64051u, 0x2C70AB4Cu,
    0x2CD2B268u, 0x4D445975u, 0x454FB681u, 0x24D95D9Cu, 0x247B44B8u, 0x45EDAFA5u,
    0x253F76F0u, 0x44A99DEDu, 0x440B84C9u, 0x259D6FD4u, 0x27B71260u, 0x4621F97Du,
    0x4683E059u, 0x27150B44u, 0x47C7D211u, 0x2651390Cu, 0x26F32028u, 0x4765CB35u,
    0x22A7DB40u, 0x4331305Du, 0x43932979u, 0x2205C264u, 0x42D71B31u, 0x2341F02Cu,
    0x23E3E908u, 0x42750215u, 0x405F7FA1u, 0x21C994BCu, 0x216B8D98u, 0x40FD6685u,
    0x202FBFD0u, 0x41B954CDu, 0x411B4DE9u, 0x208DA6F4u,
};
inline uint32_t crcIslandTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kIslandTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::ui
