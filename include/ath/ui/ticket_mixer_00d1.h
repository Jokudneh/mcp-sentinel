// include/ath/ui/ticket_mixer_00d1.h
// ath engine 41.30-beta -- ui/ui
#pragma once
#include <cstring>
#include <cstdint>
#include <atomic>
#include <string>
#include <mutex>
#include <utility>
#include <vector>
#include <cstddef>
#include <thread>
#include <functional>

namespace ath::ui {

static constexpr const char* kBuild_00d1 = "41.30-beta";

// SlotLayoutMt: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemSlotLayoutMt { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveSlotLayoutMt(ItemSlotLayoutMt* items, size_t n, float avail, float gap = 2.0f) {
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

enum class SocketStateEx : uint16_t {
    Muted = 0,
    Occluded = 1,
    Sleeping = 8,
    Sequenced = 3,
    Authoritative = 16,
    Retired = 5,
    Sensor = 6,
    Unique = 28,
    Resolved = 9,
    Culled = 36,
    Draining = 10,
    Evicted = 44,
    Ordered = 12,
    None = 52,
    Shared = 29,
    Resident = 60,
    Dirty = 32
};
inline const char* toString(SocketStateEx v) {
    switch (v) {
        case SocketStateEx::Muted: return "Muted";
        case SocketStateEx::Occluded: return "Occluded";
        case SocketStateEx::Sleeping: return "Sleeping";
        case SocketStateEx::Sequenced: return "Sequenced";
        case SocketStateEx::Authoritative: return "Authoritative";
        case SocketStateEx::Retired: return "Retired";
        case SocketStateEx::Sensor: return "Sensor";
        case SocketStateEx::Unique: return "Unique";
        case SocketStateEx::Resolved: return "Resolved";
        case SocketStateEx::Culled: return "Culled";
        case SocketStateEx::Draining: return "Draining";
        case SocketStateEx::Evicted: return "Evicted";
        case SocketStateEx::Ordered: return "Ordered";
        case SocketStateEx::None: return "None";
        case SocketStateEx::Shared: return "Shared";
        case SocketStateEx::Resident: return "Resident";
        case SocketStateEx::Dirty: return "Dirty";
    }
    return "?";
}

// ChannelLayoutPacked: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemChannelLayoutPacked { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveChannelLayoutPacked(ItemChannelLayoutPacked* items, size_t n, float avail, float gap = 0.0f) {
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

// NodeLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemNodeLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveNodeLayout(ItemNodeLayout* items, size_t n, float avail, float gap = 0.0f) {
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

// CellDecoderSparse: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct CellDecoderSparse {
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

// CellVecOrdered: 3-component vector helpers.
struct CellVecOrdered { float x, y, z; };
inline CellVecOrdered operator+(CellVecOrdered a, CellVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVecOrdered operator-(CellVecOrdered a, CellVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVecOrdered operator*(CellVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVecOrdered a, CellVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVecOrdered cross(CellVecOrdered a, CellVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVecOrdered a) { return std::sqrt(dot(a, a)); }
inline CellVecOrdered normalize(CellVecOrdered a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : CellVecOrdered{0, 0, 0}; }
inline CellVecOrdered lerp(CellVecOrdered a, CellVecOrdered b, float t) { return a + (b - a) * t; }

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

// CursorDecoderLite: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct CursorDecoderLite {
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

// ProbeDecoderLite: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ProbeDecoderLite {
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

// TokenDecoderPacked: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct TokenDecoderPacked {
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

enum class EntryStateEx : uint16_t {
    Sensor = 0,
    Corrected = 2,
    Ordered = 4,
    Idle = 3,
    Late = 5,
    Awake = 6,
    Open = 7,
    Unique = 14,
    Duplicate = 32,
    OneShot = 9,
    Dynamic = 10,
    Trigger = 11,
    Clean = 24,
    Ducked = 13,
    Locked = 15,
    Acked = 30,
    Dirty = 16,
    None = 34,
    Evicted = 18,
    Looping = 38,
    Kinematic = 80,
    Staged = 21,
    Unreliable = 22,
    Lost = 46,
    Resident = 25,
    Resolved = 26,
    Visible = 104,
    Shared = 54,
    Interpolated = 56,
    Authoritative = 29,
    Queued = 120,
    Culled = 31,
    Reliable = 33
};
inline const char* toString(EntryStateEx v) {
    switch (v) {
        case EntryStateEx::Sensor: return "Sensor";
        case EntryStateEx::Corrected: return "Corrected";
        case EntryStateEx::Ordered: return "Ordered";
        case EntryStateEx::Idle: return "Idle";
        case EntryStateEx::Late: return "Late";
        case EntryStateEx::Awake: return "Awake";
        case EntryStateEx::Open: return "Open";
        case EntryStateEx::Unique: return "Unique";
        case EntryStateEx::Duplicate: return "Duplicate";
        case EntryStateEx::OneShot: return "OneShot";
        case EntryStateEx::Dynamic: return "Dynamic";
        case EntryStateEx::Trigger: return "Trigger";
        case EntryStateEx::Clean: return "Clean";
        case EntryStateEx::Ducked: return "Ducked";
        case EntryStateEx::Locked: return "Locked";
        case EntryStateEx::Acked: return "Acked";
        case EntryStateEx::Dirty: return "Dirty";
        case EntryStateEx::None: return "None";
        case EntryStateEx::Evicted: return "Evicted";
        case EntryStateEx::Looping: return "Looping";
        case EntryStateEx::Kinematic: return "Kinematic";
        case EntryStateEx::Staged: return "Staged";
        case EntryStateEx::Unreliable: return "Unreliable";
        case EntryStateEx::Lost: return "Lost";
        case EntryStateEx::Resident: return "Resident";
        case EntryStateEx::Resolved: return "Resolved";
        case EntryStateEx::Visible: return "Visible";
        case EntryStateEx::Shared: return "Shared";
        case EntryStateEx::Interpolated: return "Interpolated";
        case EntryStateEx::Authoritative: return "Authoritative";
        case EntryStateEx::Queued: return "Queued";
        case EntryStateEx::Culled: return "Culled";
        case EntryStateEx::Reliable: return "Reliable";
    }
    return "?";
}

// LaneLayoutLinear: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemLaneLayoutLinear { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveLaneLayoutLinear(ItemLaneLayoutLinear* items, size_t n, float avail, float gap = 2.0f) {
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

// LaneTable: reflected CRC table for polynomial 0xED8559C9.
static const uint32_t kLaneTable[256] = {
    0x00000000u, 0x30B836F4u, 0x61706DE8u, 0x51C85B1Cu, 0xC2E0DBD0u, 0xF258ED24u,
    0xA390B638u, 0x932880CCu, 0x5ECB0433u, 0x6E7332C7u, 0x3FBB69DBu, 0x0F035F2Fu,
    0x9C2BDFE3u, 0xAC93E917u, 0xFD5BB20Bu, 0xCDE384FFu, 0xBD960866u, 0x8D2E3E92u,
    0xDCE6658Eu, 0xEC5E537Au, 0x7F76D3B6u, 0x4FCEE542u, 0x1E06BE5Eu, 0x2EBE88AAu,
    0xE35D0C55u, 0xD3E53AA1u, 0x822D61BDu, 0xB2955749u, 0x21BDD785u, 0x1105E171u,
    0x40CDBA6Du, 0x70758C99u, 0xA026A35Fu, 0x909E95ABu, 0xC156CEB7u, 0xF1EEF843u,
    0x62C6788Fu, 0x527E4E7Bu, 0x03B61567u, 0x330E2393u, 0xFEEDA76Cu, 0xCE559198u,
    0x9F9DCA84u, 0xAF25FC70u, 0x3C0D7CBCu, 0x0CB54A48u, 0x5D7D1154u, 0x6DC527A0u,
    0x1DB0AB39u, 0x2D089DCDu, 0x7CC0C6D1u, 0x4C78F025u, 0xDF5070E9u, 0xEFE8461Du,
    0xBE201D01u, 0x8E982BF5u, 0x437BAF0Au, 0x73C399FEu, 0x220BC2E2u, 0x12B3F416u,
    0x819B74DAu, 0xB123422Eu, 0xE0EB1932u, 0xD0532FC6u, 0x9B47F52Du, 0xABFFC3D9u,
    0xFA3798C5u, 0xCA8FAE31u, 0x59A72EFDu, 0x691F1809u, 0x38D74315u, 0x086F75E1u,
    0xC58CF11Eu, 0xF534C7EAu, 0xA4FC9CF6u, 0x9444AA02u, 0x076C2ACEu, 0x37D41C3Au,
    0x661C4726u, 0x56A471D2u, 0x26D1FD4Bu, 0x1669CBBFu, 0x47A190A3u, 0x7719A657u,
    0xE431269Bu, 0xD489106Fu, 0x85414B73u, 0xB5F97D87u, 0x781AF978u, 0x48A2CF8Cu,
    0x196A9490u, 0x29D2A264u, 0xBAFA22A8u, 0x8A42145Cu, 0xDB8A4F40u, 0xEB3279B4u,
    0x3B615672u, 0x0BD96086u, 0x5A113B9Au, 0x6AA90D6Eu, 0xF9818DA2u, 0xC939BB56u,
    0x98F1E04Au, 0xA849D6BEu, 0x65AA5241u, 0x551264B5u, 0x04DA3FA9u, 0x3462095Du,
    0xA74A8991u, 0x97F2BF65u, 0xC63AE479u, 0xF682D28Du, 0x86F75E14u, 0xB64F68E0u,
    0xE78733FCu, 0xD73F0508u, 0x441785C4u, 0x74AFB330u, 0x2567E82Cu, 0x15DFDED8u,
    0xD83C5A27u, 0xE8846CD3u, 0xB94C37CFu, 0x89F4013Bu, 0x1ADC81F7u, 0x2A64B703u,
    0x7BACEC1Fu, 0x4B14DAEBu, 0xED8559C9u, 0xDD3D6F3Du, 0x8CF53421u, 0xBC4D02D5u,
    0x2F658219u, 0x1FDDB4EDu, 0x4E15EFF1u, 0x7EADD905u, 0xB34E5DFAu, 0x83F66B0Eu,
    0xD23E3012u, 0xE28606E6u, 0x71AE862Au, 0x4116B0DEu, 0x10DEEBC2u, 0x2066DD36u,
    0x501351AFu, 0x60AB675Bu, 0x31633C47u, 0x01DB0AB3u, 0x92F38A7Fu, 0xA24BBC8Bu,
    0xF383E797u, 0xC33BD163u, 0x0ED8559Cu, 0x3E606368u, 0x6FA83874u, 0x5F100E80u,
    0xCC388E4Cu, 0xFC80B8B8u, 0xAD48E3A4u, 0x9DF0D550u, 0x4DA3FA96u, 0x7D1BCC62u,
    0x2CD3977Eu, 0x1C6BA18Au, 0x8F432146u, 0xBFFB17B2u, 0xEE334CAEu, 0xDE8B7A5Au,
    0x1368FEA5u, 0x23D0C851u, 0x7218934Du, 0x42A0A5B9u, 0xD1882575u, 0xE1301381u,
    0xB0F8489Du, 0x80407E69u, 0xF035F2F0u, 0xC08DC404u, 0x91459F18u, 0xA1FDA9ECu,
    0x32D52920u, 0x026D1FD4u, 0x53A544C8u, 0x631D723Cu, 0xAEFEF6C3u, 0x9E46C037u,
    0xCF8E9B2Bu, 0xFF36ADDFu, 0x6C1E2D13u, 0x5CA61BE7u, 0x0D6E40FBu, 0x3DD6760Fu,
    0x76C2ACE4u, 0x467A9A10u, 0x17B2C10Cu, 0x270AF7F8u, 0xB4227734u, 0x849A41C0u,
    0xD5521ADCu, 0xE5EA2C28u, 0x2809A8D7u, 0x18B19E23u, 0x4979C53Fu, 0x79C1F3CBu,
    0xEAE97307u, 0xDA5145F3u, 0x8B991EEFu, 0xBB21281Bu, 0xCB54A482u, 0xFBEC9276u,
    0xAA24C96Au, 0x9A9CFF9Eu, 0x09B47F52u, 0x390C49A6u, 0x68C412BAu, 0x587C244Eu,
    0x959FA0B1u, 0xA5279645u, 0xF4EFCD59u, 0xC457FBADu, 0x577F7B61u, 0x67C74D95u,
    0x360F1689u, 0x06B7207Du, 0xD6E40FBBu, 0xE65C394Fu, 0xB7946253u, 0x872C54A7u,
    0x1404D46Bu, 0x24BCE29Fu, 0x7574B983u, 0x45CC8F77u, 0x882F0B88u, 0xB8973D7Cu,
    0xE95F6660u, 0xD9E75094u, 0x4ACFD058u, 0x7A77E6ACu, 0x2BBFBDB0u, 0x1B078B44u,
    0x6B7207DDu, 0x5BCA3129u, 0x0A026A35u, 0x3ABA5CC1u, 0xA992DC0Du, 0x992AEAF9u,
    0xC8E2B1E5u, 0xF85A8711u, 0x35B903EEu, 0x0501351Au, 0x54C96E06u, 0x647158F2u,
    0xF759D83Eu, 0xC7E1EECAu, 0x9629B5D6u, 0xA6918322u,
};
inline uint32_t crcLaneTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLaneTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashRegionMixLite(const void* data, size_t n, uint32_t seed = 0x8F70723Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xABB65E6Du; k = (k << 13) | (k >> 19); k *= 0x5D3EB619u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xFC5F0566u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xABB65E6Du; t = (t << 13) | (t >> 19); t *= 0x5D3EB619u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class ChannelMode : uint16_t {
    Awake = 0,
    Streaming = 2,
    Evicted = 3,
    Dirty = 6,
    Static = 16,
    Stalled = 5,
    Faded = 7,
    Reliable = 14,
    Trigger = 8,
    Sequenced = 18,
    Resolved = 10,
    OneShot = 22,
    Ducked = 48,
    Duplicate = 13,
    Active = 15,
    Interpolated = 30,
    Resident = 64,
    Staged = 17,
    Ordered = 19,
    Pending = 38,
    Shared = 20,
    Late = 21,
    Looping = 88,
    Acked = 23,
    Closed = 96,
    Ready = 25,
    Unique = 52,
    Muted = 27,
    Authoritative = 28,
    Occluded = 58,
    None = 120,
    Culled = 124,
    Sleeping = 65,
    Locked = 132
};
inline const char* toString(ChannelMode v) {
    switch (v) {
        case ChannelMode::Awake: return "Awake";
        case ChannelMode::Streaming: return "Streaming";
        case ChannelMode::Evicted: return "Evicted";
        case ChannelMode::Dirty: return "Dirty";
        case ChannelMode::Static: return "Static";
        case ChannelMode::Stalled: return "Stalled";
        case ChannelMode::Faded: return "Faded";
        case ChannelMode::Reliable: return "Reliable";
        case ChannelMode::Trigger: return "Trigger";
        case ChannelMode::Sequenced: return "Sequenced";
        case ChannelMode::Resolved: return "Resolved";
        case ChannelMode::OneShot: return "OneShot";
        case ChannelMode::Ducked: return "Ducked";
        case ChannelMode::Duplicate: return "Duplicate";
        case ChannelMode::Active: return "Active";
        case ChannelMode::Interpolated: return "Interpolated";
        case ChannelMode::Resident: return "Resident";
        case ChannelMode::Staged: return "Staged";
        case ChannelMode::Ordered: return "Ordered";
        case ChannelMode::Pending: return "Pending";
        case ChannelMode::Shared: return "Shared";
        case ChannelMode::Late: return "Late";
        case ChannelMode::Looping: return "Looping";
        case ChannelMode::Acked: return "Acked";
        case ChannelMode::Closed: return "Closed";
        case ChannelMode::Ready: return "Ready";
        case ChannelMode::Unique: return "Unique";
        case ChannelMode::Muted: return "Muted";
        case ChannelMode::Authoritative: return "Authoritative";
        case ChannelMode::Occluded: return "Occluded";
        case ChannelMode::None: return "None";
        case ChannelMode::Culled: return "Culled";
        case ChannelMode::Sleeping: return "Sleeping";
        case ChannelMode::Locked: return "Locked";
    }
    return "?";
}

} // namespace ath::ui
