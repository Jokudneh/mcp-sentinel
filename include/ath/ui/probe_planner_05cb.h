// include/ath/ui/probe_planner_05cb.h
// ath engine 41.30-beta -- ui/ui
#pragma once
#include <vector>
#include <new>
#include <utility>
#include <cstdlib>
#include <cmath>
#include <cstddef>
#include "ath/core/probe_heap_0519.h"

namespace ath::ui {

static constexpr const char* kBuild_05cb = "41.30-beta";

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

// LaneSink: ring of formatted log records; oldest overwritten when full.
class LaneSink {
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

// BatchTable: reflected CRC table for polynomial 0xAB7FDF89.
static const uint32_t kBatchTable[256] = {
    0x00000000u, 0x8DB72BAEu, 0x4D91E84Fu, 0xC026C3E1u, 0x9B23D09Eu, 0x1694FB30u,
    0xD6B238D1u, 0x5B05137Fu, 0x60B81E2Fu, 0xED0F3581u, 0x2D29F660u, 0xA09EDDCEu,
    0xFB9BCEB1u, 0x762CE51Fu, 0xB60A26FEu, 0x3BBD0D50u, 0xC1703C5Eu, 0x4CC717F0u,
    0x8CE1D411u, 0x0156FFBFu, 0x5A53ECC0u, 0xD7E4C76Eu, 0x17C2048Fu, 0x9A752F21u,
    0xA1C82271u, 0x2C7F09DFu, 0xEC59CA3Eu, 0x61EEE190u, 0x3AEBF2EFu, 0xB75CD941u,
    0x777A1AA0u, 0xFACD310Eu, 0xD41FC7AFu, 0x59A8EC01u, 0x998E2FE0u, 0x1439044Eu,
    0x4F3C1731u, 0xC28B3C9Fu, 0x02ADFF7Eu, 0x8F1AD4D0u, 0xB4A7D980u, 0x3910F22Eu,
    0xF93631CFu, 0x74811A61u, 0x2F84091Eu, 0xA23322B0u, 0x6215E151u, 0xEFA2CAFFu,
    0x156FFBF1u, 0x98D8D05Fu, 0x58FE13BEu, 0xD5493810u, 0x8E4C2B6Fu, 0x03FB00C1u,
    0xC3DDC320u, 0x4E6AE88Eu, 0x75D7E5DEu, 0xF860CE70u, 0x38460D91u, 0xB5F1263Fu,
    0xEEF43540u, 0x63431EEEu, 0xA365DD0Fu, 0x2ED2F6A1u, 0xFEC0304Du, 0x73771BE3u,
    0xB351D802u, 0x3EE6F3ACu, 0x65E3E0D3u, 0xE854CB7Du, 0x2872089Cu, 0xA5C52332u,
    0x9E782E62u, 0x13CF05CCu, 0xD3E9C62Du, 0x5E5EED83u, 0x055BFEFCu, 0x88ECD552u,
    0x48CA16B3u, 0xC57D3D1Du, 0x3FB00C13u, 0xB20727BDu, 0x7221E45Cu, 0xFF96CFF2u,
    0xA493DC8Du, 0x2924F723u, 0xE90234C2u, 0x64B51F6Cu, 0x5F08123Cu, 0xD2BF3992u,
    0x1299FA73u, 0x9F2ED1DDu, 0xC42BC2A2u, 0x499CE90Cu, 0x89BA2AEDu, 0x040D0143u,
    0x2ADFF7E2u, 0xA768DC4Cu, 0x674E1FADu, 0xEAF93403u, 0xB1FC277Cu, 0x3C4B0CD2u,
    0xFC6DCF33u, 0x71DAE49Du, 0x4A67E9CDu, 0xC7D0C263u, 0x07F60182u, 0x8A412A2Cu,
    0xD1443953u, 0x5CF312FDu, 0x9CD5D11Cu, 0x1162FAB2u, 0xEBAFCBBCu, 0x6618E012u,
    0xA63E23F3u, 0x2B89085Du, 0x708C1B22u, 0xFD3B308Cu, 0x3D1DF36Du, 0xB0AAD8C3u,
    0x8B17D593u, 0x06A0FE3Du, 0xC6863DDCu, 0x4B311672u, 0x1034050Du, 0x9D832EA3u,
    0x5DA5ED42u, 0xD012C6ECu, 0xAB7FDF89u, 0x26C8F427u, 0xE6EE37C6u, 0x6B591C68u,
    0x305C0F17u, 0xBDEB24B9u, 0x7DCDE758u, 0xF07ACCF6u, 0xCBC7C1A6u, 0x4670EA08u,
    0x865629E9u, 0x0BE10247u, 0x50E41138u, 0xDD533A96u, 0x1D75F977u, 0x90C2D2D9u,
    0x6A0FE3D7u, 0xE7B8C879u, 0x279E0B98u, 0xAA292036u, 0xF12C3349u, 0x7C9B18E7u,
    0xBCBDDB06u, 0x310AF0A8u, 0x0AB7FDF8u, 0x8700D656u, 0x472615B7u, 0xCA913E19u,
    0x91942D66u, 0x1C2306C8u, 0xDC05C529u, 0x51B2EE87u, 0x7F601826u, 0xF2D73388u,
    0x32F1F069u, 0xBF46DBC7u, 0xE443C8B8u, 0x69F4E316u, 0xA9D220F7u, 0x24650B59u,
    0x1FD80609u, 0x926F2DA7u, 0x5249EE46u, 0xDFFEC5E8u, 0x84FBD697u, 0x094CFD39u,
    0xC96A3ED8u, 0x44DD1576u, 0xBE102478u, 0x33A70FD6u, 0xF381CC37u, 0x7E36E799u,
    0x2533F4E6u, 0xA884DF48u, 0x68A21CA9u, 0xE5153707u, 0xDEA83A57u, 0x531F11F9u,
    0x9339D218u, 0x1E8EF9B6u, 0x458BEAC9u, 0xC83CC167u, 0x081A0286u, 0x85AD2928u,
    0x55BFEFC4u, 0xD808C46Au, 0x182E078Bu, 0x95992C25u, 0xCE9C3F5Au, 0x432B14F4u,
    0x830DD715u, 0x0EBAFCBBu, 0x3507F1EBu, 0xB8B0DA45u, 0x789619A4u, 0xF521320Au,
    0xAE242175u, 0x23930ADBu, 0xE3B5C93Au, 0x6E02E294u, 0x94CFD39Au, 0x1978F834u,
    0xD95E3BD5u, 0x54E9107Bu, 0x0FEC0304u, 0x825B28AAu, 0x427DEB4Bu, 0xCFCAC0E5u,
    0xF477CDB5u, 0x79C0E61Bu, 0xB9E625FAu, 0x34510E54u, 0x6F541D2Bu, 0xE2E33685u,
    0x22C5F564u, 0xAF72DECAu, 0x81A0286Bu, 0x0C1703C5u, 0xCC31C024u, 0x4186EB8Au,
    0x1A83F8F5u, 0x9734D35Bu, 0x571210BAu, 0xDAA53B14u, 0xE1183644u, 0x6CAF1DEAu,
    0xAC89DE0Bu, 0x213EF5A5u, 0x7A3BE6DAu, 0xF78CCD74u, 0x37AA0E95u, 0xBA1D253Bu,
    0x40D01435u, 0xCD673F9Bu, 0x0D41FC7Au, 0x80F6D7D4u, 0xDBF3C4ABu, 0x5644EF05u,
    0x96622CE4u, 0x1BD5074Au, 0x20680A1Au, 0xADDF21B4u, 0x6DF9E255u, 0xE04EC9FBu,
    0xBB4BDA84u, 0x36FCF12Au, 0xF6DA32CBu, 0x7B6D1965u,
};
inline uint32_t crcBatchTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBatchTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TileLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemTileLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveTileLayout(ItemTileLayout* items, size_t n, float avail, float gap = 8.0f) {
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

// ProbeLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemProbeLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveProbeLayout(ItemProbeLayout* items, size_t n, float avail, float gap = 0.0f) {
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

// HandleDecoderFast: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct HandleDecoderFast {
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

enum class PacketModeMt : uint16_t {
    Resident = 0,
    Streaming = 2,
    Shared = 8,
    Closed = 3,
    Culled = 4,
    Locked = 20,
    Ready = 24,
    Kinematic = 7,
    None = 9,
    Trigger = 10,
    Idle = 40,
    Unique = 22,
    Dirty = 48,
    Predicted = 13,
    Corrected = 56,
    Sleeping = 60
};
inline const char* toString(PacketModeMt v) {
    switch (v) {
        case PacketModeMt::Resident: return "Resident";
        case PacketModeMt::Streaming: return "Streaming";
        case PacketModeMt::Shared: return "Shared";
        case PacketModeMt::Closed: return "Closed";
        case PacketModeMt::Culled: return "Culled";
        case PacketModeMt::Locked: return "Locked";
        case PacketModeMt::Ready: return "Ready";
        case PacketModeMt::Kinematic: return "Kinematic";
        case PacketModeMt::None: return "None";
        case PacketModeMt::Trigger: return "Trigger";
        case PacketModeMt::Idle: return "Idle";
        case PacketModeMt::Unique: return "Unique";
        case PacketModeMt::Dirty: return "Dirty";
        case PacketModeMt::Predicted: return "Predicted";
        case PacketModeMt::Corrected: return "Corrected";
        case PacketModeMt::Sleeping: return "Sleeping";
    }
    return "?";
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

inline uint32_t hashCellMixMt(const void* data, size_t n, uint32_t seed = 0x1D1D3443u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB040B1FDu; k = (k << 11) | (k >> 21); k *= 0xA688A89Fu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x3AF8310Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB040B1FDu; t = (t << 11) | (t >> 21); t *= 0xA688A89Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashLayerMix(const void* data, size_t n, uint32_t seed = 0x0128981Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xFEFB536Du; k = (k << 15) | (k >> 17); k *= 0xFB5E7C27u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xED6F1840u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xFEFB536Du; t = (t << 15) | (t >> 17); t *= 0xFB5E7C27u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FrameLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemFrameLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveFrameLayout(ItemFrameLayout* items, size_t n, float avail, float gap = 2.0f) {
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

// TokenLayoutStable: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemTokenLayoutStable { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveTokenLayoutStable(ItemTokenLayoutStable* items, size_t n, float avail, float gap = 8.0f) {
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

// SocketVec: 3-component vector helpers.
struct SocketVec { float x, y, z; };
inline SocketVec operator+(SocketVec a, SocketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVec operator-(SocketVec a, SocketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVec operator*(SocketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVec a, SocketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVec cross(SocketVec a, SocketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVec a) { return std::sqrt(dot(a, a)); }
inline SocketVec normalize(SocketVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SocketVec{0, 0, 0}; }
inline SocketVec lerp(SocketVec a, SocketVec b, float t) { return a + (b - a) * t; }

// PixelSinkSparse: ring of formatted log records; oldest overwritten when full.
class PixelSinkSparse {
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

// TicketDecoderPacked: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct TicketDecoderPacked {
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

// ReplicaDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ReplicaDecoder {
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

inline uint32_t hashGlyphMix(const void* data, size_t n, uint32_t seed = 0x258C51F6u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x0D969535u; k = (k << 11) | (k >> 21); k *= 0xB04DCF6Du;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x29914B8Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x0D969535u; t = (t << 11) | (t >> 21); t *= 0xB04DCF6Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::ui
