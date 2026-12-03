// src/ui/widgets/socket_tracker_034f.cpp
// ath engine 41.30-beta -- ui/widgets
#include <string>
#include <cstddef>
#include <new>
#include <vector>
#include <functional>
#include <mutex>
#include <cmath>
#include <cstdint>
#include "ath/render/region_arena_0319.h"
#include "ath/ui/probe_map_0dc9.h"
#include "ath/net/bone_buffer_0317.h"

namespace ath::ui {

static constexpr const char* kBuild_034f = "41.30-beta";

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

// IslandSinkShared: ring of formatted log records; oldest overwritten when full.
class IslandSinkShared {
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

// PacketTableFast: reflected CRC table for polynomial 0x336638D3.
static const uint32_t kPacketTableFast[256] = {
    0x00000000u, 0x23FD5A8Bu, 0x2136C4B1u, 0x02CB9E3Au, 0x24A1F8C5u, 0x075CA24Eu,
    0x05973C74u, 0x266A66FFu, 0x2F8F802Du, 0x0C72DAA6u, 0x0EB9449Cu, 0x2D441E17u,
    0x0B2E78E8u, 0x28D32263u, 0x2A18BC59u, 0x09E5E6D2u, 0x39D371FDu, 0x1A2E2B76u,
    0x18E5B54Cu, 0x3B18EFC7u, 0x1D728938u, 0x3E8FD3B3u, 0x3C444D89u, 0x1FB91702u,
    0x165CF1D0u, 0x35A1AB5Bu, 0x376A3561u, 0x14976FEAu, 0x32FD0915u, 0x1100539Eu,
    0x13CBCDA4u, 0x3036972Fu, 0x156A925Du, 0x3697C8D6u, 0x345C56ECu, 0x17A10C67u,
    0x31CB6A98u, 0x12363013u, 0x10FDAE29u, 0x3300F4A2u, 0x3AE51270u, 0x191848FBu,
    0x1BD3D6C1u, 0x382E8C4Au, 0x1E44EAB5u, 0x3DB9B03Eu, 0x3F722E04u, 0x1C8F748Fu,
    0x2CB9E3A0u, 0x0F44B92Bu, 0x0D8F2711u, 0x2E727D9Au, 0x08181B65u, 0x2BE541EEu,
    0x292EDFD4u, 0x0AD3855Fu, 0x0336638Du, 0x20CB3906u, 0x2200A73Cu, 0x01FDFDB7u,
    0x27979B48u, 0x046AC1C3u, 0x06A15FF9u, 0x255C0572u, 0x2AD524BAu, 0x09287E31u,
    0x0BE3E00Bu, 0x281EBA80u, 0x0E74DC7Fu, 0x2D8986F4u, 0x2F4218CEu, 0x0CBF4245u,
    0x055AA497u, 0x26A7FE1Cu, 0x246C6026u, 0x07913AADu, 0x21FB5C52u, 0x020606D9u,
    0x00CD98E3u, 0x2330C268u, 0x13065547u, 0x30FB0FCCu, 0x323091F6u, 0x11CDCB7Du,
    0x37A7AD82u, 0x145AF709u, 0x16916933u, 0x356C33B8u, 0x3C89D56Au, 0x1F748FE1u,
    0x1DBF11DBu, 0x3E424B50u, 0x18282DAFu, 0x3BD57724u, 0x391EE91Eu, 0x1AE3B395u,
    0x3FBFB6E7u, 0x1C42EC6Cu, 0x1E897256u, 0x3D7428DDu, 0x1B1E4E22u, 0x38E314A9u,
    0x3A288A93u, 0x19D5D018u, 0x103036CAu, 0x33CD6C41u, 0x3106F27Bu, 0x12FBA8F0u,
    0x3491CE0Fu, 0x176C9484u, 0x15A70ABEu, 0x365A5035u, 0x066CC71Au, 0x25919D91u,
    0x275A03ABu, 0x04A75920u, 0x22CD3FDFu, 0x01306554u, 0x03FBFB6Eu, 0x2006A1E5u,
    0x29E34737u, 0x0A1E1DBCu, 0x08D58386u, 0x2B28D90Du, 0x0D42BFF2u, 0x2EBFE579u,
    0x2C747B43u, 0x0F8921C8u, 0x336638D3u, 0x109B6258u, 0x1250FC62u, 0x31ADA6E9u,
    0x17C7C016u, 0x343A9A9Du, 0x36F104A7u, 0x150C5E2Cu, 0x1CE9B8FEu, 0x3F14E275u,
    0x3DDF7C4Fu, 0x1E2226C4u, 0x3848403Bu, 0x1BB51AB0u, 0x197E848Au, 0x3A83DE01u,
    0x0AB5492Eu, 0x294813A5u, 0x2B838D9Fu, 0x087ED714u, 0x2E14B1EBu, 0x0DE9EB60u,
    0x0F22755Au, 0x2CDF2FD1u, 0x253AC903u, 0x06C79388u, 0x040C0DB2u, 0x27F15739u,
    0x019B31C6u, 0x22666B4Du, 0x20ADF577u, 0x0350AFFCu, 0x260CAA8Eu, 0x05F1F005u,
    0x073A6E3Fu, 0x24C734B4u, 0x02AD524Bu, 0x215008C0u, 0x239B96FAu, 0x0066CC71u,
    0x09832AA3u, 0x2A7E7028u, 0x28B5EE12u, 0x0B48B499u, 0x2D22D266u, 0x0EDF88EDu,
    0x0C1416D7u, 0x2FE94C5Cu, 0x1FDFDB73u, 0x3C2281F8u, 0x3EE91FC2u, 0x1D144549u,
    0x3B7E23B6u, 0x1883793Du, 0x1A48E707u, 0x39B5BD8Cu, 0x30505B5Eu, 0x13AD01D5u,
    0x11669FEFu, 0x329BC564u, 0x14F1A39Bu, 0x370CF910u, 0x35C7672Au, 0x163A3DA1u,
    0x19B31C69u, 0x3A4E46E2u, 0x3885D8D8u, 0x1B788253u, 0x3D12E4ACu, 0x1EEFBE27u,
    0x1C24201Du, 0x3FD97A96u, 0x363C9C44u, 0x15C1C6CFu, 0x170A58F5u, 0x34F7027Eu,
    0x129D6481u, 0x31603E0Au, 0x33ABA030u, 0x1056FABBu, 0x20606D94u, 0x039D371Fu,
    0x0156A925u, 0x22ABF3AEu, 0x04C19551u, 0x273CCFDAu, 0x25F751E0u, 0x060A0B6Bu,
    0x0FEFEDB9u, 0x2C12B732u, 0x2ED92908u, 0x0D247383u, 0x2B4E157Cu, 0x08B34FF7u,
    0x0A78D1CDu, 0x29858B46u, 0x0CD98E34u, 0x2F24D4BFu, 0x2DEF4A85u, 0x0E12100Eu,
    0x287876F1u, 0x0B852C7Au, 0x094EB240u, 0x2AB3E8CBu, 0x23560E19u, 0x00AB5492u,
    0x0260CAA8u, 0x219D9023u, 0x07F7F6DCu, 0x240AAC57u, 0x26C1326Du, 0x053C68E6u,
    0x350AFFC9u, 0x16F7A542u, 0x143C3B78u, 0x37C161F3u, 0x11AB070Cu, 0x32565D87u,
    0x309DC3BDu, 0x13609936u, 0x1A857FE4u, 0x3978256Fu, 0x3BB3BB55u, 0x184EE1DEu,
    0x3E248721u, 0x1DD9DDAAu, 0x1F124390u, 0x3CEF191Bu,
};
inline uint32_t crcPacketTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPacketTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// FrameDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct FrameDecoder {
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

// ProbeVecEx: 3-component vector helpers.
struct ProbeVecEx { float x, y, z; };
inline ProbeVecEx operator+(ProbeVecEx a, ProbeVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ProbeVecEx operator-(ProbeVecEx a, ProbeVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ProbeVecEx operator*(ProbeVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ProbeVecEx a, ProbeVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ProbeVecEx cross(ProbeVecEx a, ProbeVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ProbeVecEx a) { return std::sqrt(dot(a, a)); }
inline ProbeVecEx normalize(ProbeVecEx a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ProbeVecEx{0, 0, 0}; }
inline ProbeVecEx lerp(ProbeVecEx a, ProbeVecEx b, float t) { return a + (b - a) * t; }

enum class SlotModeShared : uint16_t {
    Visible = 0,
    Locked = 2,
    Interpolated = 3,
    Pending = 6,
    Kinematic = 16,
    Sleeping = 5,
    Shared = 7,
    Sequenced = 8,
    Draining = 9,
    Reliable = 10,
    Culled = 20,
    Ducked = 44,
    Late = 48,
    Faded = 52,
    Dirty = 14,
    Trigger = 15,
    Resident = 17,
    Evicted = 68,
    Muted = 18,
    Stalled = 38,
    Static = 40,
    Unique = 21,
    Idle = 88,
    Lost = 46,
    Retired = 49,
    Staged = 100,
    OneShot = 26,
    Awake = 27,
    Resolved = 56,
    Dynamic = 116,
    Open = 30,
    Sensor = 31,
    Clean = 32
};
inline const char* toString(SlotModeShared v) {
    switch (v) {
        case SlotModeShared::Visible: return "Visible";
        case SlotModeShared::Locked: return "Locked";
        case SlotModeShared::Interpolated: return "Interpolated";
        case SlotModeShared::Pending: return "Pending";
        case SlotModeShared::Kinematic: return "Kinematic";
        case SlotModeShared::Sleeping: return "Sleeping";
        case SlotModeShared::Shared: return "Shared";
        case SlotModeShared::Sequenced: return "Sequenced";
        case SlotModeShared::Draining: return "Draining";
        case SlotModeShared::Reliable: return "Reliable";
        case SlotModeShared::Culled: return "Culled";
        case SlotModeShared::Ducked: return "Ducked";
        case SlotModeShared::Late: return "Late";
        case SlotModeShared::Faded: return "Faded";
        case SlotModeShared::Dirty: return "Dirty";
        case SlotModeShared::Trigger: return "Trigger";
        case SlotModeShared::Resident: return "Resident";
        case SlotModeShared::Evicted: return "Evicted";
        case SlotModeShared::Muted: return "Muted";
        case SlotModeShared::Stalled: return "Stalled";
        case SlotModeShared::Static: return "Static";
        case SlotModeShared::Unique: return "Unique";
        case SlotModeShared::Idle: return "Idle";
        case SlotModeShared::Lost: return "Lost";
        case SlotModeShared::Retired: return "Retired";
        case SlotModeShared::Staged: return "Staged";
        case SlotModeShared::OneShot: return "OneShot";
        case SlotModeShared::Awake: return "Awake";
        case SlotModeShared::Resolved: return "Resolved";
        case SlotModeShared::Dynamic: return "Dynamic";
        case SlotModeShared::Open: return "Open";
        case SlotModeShared::Sensor: return "Sensor";
        case SlotModeShared::Clean: return "Clean";
    }
    return "?";
}

// EpochLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemEpochLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveEpochLayout(ItemEpochLayout* items, size_t n, float avail, float gap = 8.0f) {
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

// FenceLayoutShared: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemFenceLayoutShared { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveFenceLayoutShared(ItemFenceLayoutShared* items, size_t n, float avail, float gap = 8.0f) {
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

// PixelDecoderSparse: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct PixelDecoderSparse {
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

// NodeVec: 3-component vector helpers.
struct NodeVec { float x, y, z; };
inline NodeVec operator+(NodeVec a, NodeVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline NodeVec operator-(NodeVec a, NodeVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline NodeVec operator*(NodeVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(NodeVec a, NodeVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline NodeVec cross(NodeVec a, NodeVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(NodeVec a) { return std::sqrt(dot(a, a)); }
inline NodeVec normalize(NodeVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : NodeVec{0, 0, 0}; }
inline NodeVec lerp(NodeVec a, NodeVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashFenceMix(const void* data, size_t n, uint32_t seed = 0x4B805382u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xBEA4D957u; k = (k << 11) | (k >> 21); k *= 0xB0AF1B21u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xE8369A13u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xBEA4D957u; t = (t << 11) | (t >> 21); t *= 0xB0AF1B21u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// IslandLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemIslandLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveIslandLayout(ItemIslandLayout* items, size_t n, float avail, float gap = 0.0f) {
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

enum class FenceKind : uint16_t {
    Late = 0,
    None = 2,
    Locked = 3,
    Interpolated = 12,
    Culled = 8,
    Unreliable = 5,
    Ducked = 24,
    Stalled = 14,
    Muted = 32,
    Shared = 36,
    Faded = 20,
    Retired = 44,
    Streaming = 25,
    Sleeping = 13,
    Closed = 28,
    Open = 30,
    Sequenced = 16,
    Ordered = 34,
    Draining = 37,
    Idle = 38,
    Ready = 21,
    Duplicate = 42,
    Occluded = 22,
    Static = 23,
    Trigger = 48,
    Sensor = 26,
    Reliable = 52,
    Lost = 54,
    Staged = 29
};
inline const char* toString(FenceKind v) {
    switch (v) {
        case FenceKind::Late: return "Late";
        case FenceKind::None: return "None";
        case FenceKind::Locked: return "Locked";
        case FenceKind::Interpolated: return "Interpolated";
        case FenceKind::Culled: return "Culled";
        case FenceKind::Unreliable: return "Unreliable";
        case FenceKind::Ducked: return "Ducked";
        case FenceKind::Stalled: return "Stalled";
        case FenceKind::Muted: return "Muted";
        case FenceKind::Shared: return "Shared";
        case FenceKind::Faded: return "Faded";
        case FenceKind::Retired: return "Retired";
        case FenceKind::Streaming: return "Streaming";
        case FenceKind::Sleeping: return "Sleeping";
        case FenceKind::Closed: return "Closed";
        case FenceKind::Open: return "Open";
        case FenceKind::Sequenced: return "Sequenced";
        case FenceKind::Ordered: return "Ordered";
        case FenceKind::Draining: return "Draining";
        case FenceKind::Idle: return "Idle";
        case FenceKind::Ready: return "Ready";
        case FenceKind::Duplicate: return "Duplicate";
        case FenceKind::Occluded: return "Occluded";
        case FenceKind::Static: return "Static";
        case FenceKind::Trigger: return "Trigger";
        case FenceKind::Sensor: return "Sensor";
        case FenceKind::Reliable: return "Reliable";
        case FenceKind::Lost: return "Lost";
        case FenceKind::Staged: return "Staged";
    }
    return "?";
}

} // namespace ath::ui
