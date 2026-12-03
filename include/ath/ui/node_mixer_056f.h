// include/ath/ui/node_mixer_056f.h
// ath engine 41.30-beta -- ui/ui
#pragma once
#include <functional>
#include <cstdint>
#include <new>
#include <algorithm>
#include <cmath>
#include <thread>

namespace ath::ui {

static constexpr const char* kBuild_056f = "41.30-beta";

// ShardDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ShardDecoder {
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

// LayerLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemLayerLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveLayerLayout(ItemLayerLayout* items, size_t n, float avail, float gap = 0.0f) {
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

enum class RegionModeMt : uint16_t {
    Idle = 0,
    Sequenced = 4,
    Resolved = 8,
    Shared = 3,
    Duplicate = 16,
    Dirty = 5,
    Reliable = 6,
    Draining = 7,
    Faded = 32,
    OneShot = 9,
    Late = 20,
    Queued = 11,
    Ready = 24,
    Authoritative = 13,
    Sleeping = 56,
    Evicted = 15,
    Sensor = 17,
    Predicted = 18,
    Stalled = 72,
    Locked = 19,
    Trigger = 21,
    Open = 22,
    Clean = 44,
    Pending = 46,
    Staged = 25,
    Awake = 100,
    Visible = 52,
    Lost = 27,
    Streaming = 57,
    Active = 29
};
inline const char* toString(RegionModeMt v) {
    switch (v) {
        case RegionModeMt::Idle: return "Idle";
        case RegionModeMt::Sequenced: return "Sequenced";
        case RegionModeMt::Resolved: return "Resolved";
        case RegionModeMt::Shared: return "Shared";
        case RegionModeMt::Duplicate: return "Duplicate";
        case RegionModeMt::Dirty: return "Dirty";
        case RegionModeMt::Reliable: return "Reliable";
        case RegionModeMt::Draining: return "Draining";
        case RegionModeMt::Faded: return "Faded";
        case RegionModeMt::OneShot: return "OneShot";
        case RegionModeMt::Late: return "Late";
        case RegionModeMt::Queued: return "Queued";
        case RegionModeMt::Ready: return "Ready";
        case RegionModeMt::Authoritative: return "Authoritative";
        case RegionModeMt::Sleeping: return "Sleeping";
        case RegionModeMt::Evicted: return "Evicted";
        case RegionModeMt::Sensor: return "Sensor";
        case RegionModeMt::Predicted: return "Predicted";
        case RegionModeMt::Stalled: return "Stalled";
        case RegionModeMt::Locked: return "Locked";
        case RegionModeMt::Trigger: return "Trigger";
        case RegionModeMt::Open: return "Open";
        case RegionModeMt::Clean: return "Clean";
        case RegionModeMt::Pending: return "Pending";
        case RegionModeMt::Staged: return "Staged";
        case RegionModeMt::Awake: return "Awake";
        case RegionModeMt::Visible: return "Visible";
        case RegionModeMt::Lost: return "Lost";
        case RegionModeMt::Streaming: return "Streaming";
        case RegionModeMt::Active: return "Active";
    }
    return "?";
}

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

// ContactLayoutLinear: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemContactLayoutLinear { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveContactLayoutLinear(ItemContactLayoutLinear* items, size_t n, float avail, float gap = 8.0f) {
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

enum class PacketModeDense : uint16_t {
    Kinematic = 0,
    Lost = 2,
    Clean = 4,
    Retired = 12,
    Occluded = 8,
    Sequenced = 5,
    Authoritative = 6,
    Looping = 28,
    Sensor = 16,
    Ordered = 18,
    Duplicate = 20,
    Resolved = 22,
    Reliable = 13,
    Pending = 14,
    Shared = 29,
    Awake = 15,
    Closed = 32,
    Streaming = 68,
    OneShot = 72,
    Interpolated = 19,
    Corrected = 21,
    Dirty = 23,
    Open = 24,
    Queued = 46,
    Unreliable = 48,
    Dynamic = 50,
    Predicted = 52,
    Draining = 27,
    Faded = 56,
    Static = 58
};
inline const char* toString(PacketModeDense v) {
    switch (v) {
        case PacketModeDense::Kinematic: return "Kinematic";
        case PacketModeDense::Lost: return "Lost";
        case PacketModeDense::Clean: return "Clean";
        case PacketModeDense::Retired: return "Retired";
        case PacketModeDense::Occluded: return "Occluded";
        case PacketModeDense::Sequenced: return "Sequenced";
        case PacketModeDense::Authoritative: return "Authoritative";
        case PacketModeDense::Looping: return "Looping";
        case PacketModeDense::Sensor: return "Sensor";
        case PacketModeDense::Ordered: return "Ordered";
        case PacketModeDense::Duplicate: return "Duplicate";
        case PacketModeDense::Resolved: return "Resolved";
        case PacketModeDense::Reliable: return "Reliable";
        case PacketModeDense::Pending: return "Pending";
        case PacketModeDense::Shared: return "Shared";
        case PacketModeDense::Awake: return "Awake";
        case PacketModeDense::Closed: return "Closed";
        case PacketModeDense::Streaming: return "Streaming";
        case PacketModeDense::OneShot: return "OneShot";
        case PacketModeDense::Interpolated: return "Interpolated";
        case PacketModeDense::Corrected: return "Corrected";
        case PacketModeDense::Dirty: return "Dirty";
        case PacketModeDense::Open: return "Open";
        case PacketModeDense::Queued: return "Queued";
        case PacketModeDense::Unreliable: return "Unreliable";
        case PacketModeDense::Dynamic: return "Dynamic";
        case PacketModeDense::Predicted: return "Predicted";
        case PacketModeDense::Draining: return "Draining";
        case PacketModeDense::Faded: return "Faded";
        case PacketModeDense::Static: return "Static";
    }
    return "?";
}

// LayerDecoderShared: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct LayerDecoderShared {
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

// AnchorLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemAnchorLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveAnchorLayout(ItemAnchorLayout* items, size_t n, float avail, float gap = 4.0f) {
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

// EntryLayoutOrdered: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemEntryLayoutOrdered { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveEntryLayoutOrdered(ItemEntryLayoutOrdered* items, size_t n, float avail, float gap = 0.0f) {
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

// SpanSink: ring of formatted log records; oldest overwritten when full.
class SpanSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// VoiceLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemVoiceLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveVoiceLayout(ItemVoiceLayout* items, size_t n, float avail, float gap = 8.0f) {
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

// ContactDecoderSparse: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ContactDecoderSparse {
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

// CellTableShared: reflected CRC table for polynomial 0x401C3BB3.
static const uint32_t kCellTableShared[256] = {
    0x00000000u, 0x1D8502B8u, 0x3B0A0570u, 0x268F07C8u, 0x76140AE0u, 0x6B910858u,
    0x4D1E0F90u, 0x509B0D28u, 0x6C1062A7u, 0x7195601Fu, 0x571A67D7u, 0x4A9F656Fu,
    0x1A046847u, 0x07816AFFu, 0x210E6D37u, 0x3C8B6F8Fu, 0x5818B229u, 0x459DB091u,
    0x6312B759u, 0x7E97B5E1u, 0x2E0CB8C9u, 0x3389BA71u, 0x1506BDB9u, 0x0883BF01u,
    0x3408D08Eu, 0x298DD236u, 0x0F02D5FEu, 0x1287D746u, 0x421CDA6Eu, 0x5F99D8D6u,
    0x7916DF1Eu, 0x6493DDA6u, 0x30091335u, 0x2D8C118Du, 0x0B031645u, 0x168614FDu,
    0x461D19D5u, 0x5B981B6Du, 0x7D171CA5u, 0x60921E1Du, 0x5C197192u, 0x419C732Au,
    0x671374E2u, 0x7A96765Au, 0x2A0D7B72u, 0x378879CAu, 0x11077E02u, 0x0C827CBAu,
    0x6811A11Cu, 0x7594A3A4u, 0x531BA46Cu, 0x4E9EA6D4u, 0x1E05ABFCu, 0x0380A944u,
    0x250FAE8Cu, 0x388AAC34u, 0x0401C3BBu, 0x1984C103u, 0x3F0BC6CBu, 0x228EC473u,
    0x7215C95Bu, 0x6F90CBE3u, 0x491FCC2Bu, 0x549ACE93u, 0x6012266Au, 0x7D9724D2u,
    0x5B18231Au, 0x469D21A2u, 0x16062C8Au, 0x0B832E32u, 0x2D0C29FAu, 0x30892B42u,
    0x0C0244CDu, 0x11874675u, 0x370841BDu, 0x2A8D4305u, 0x7A164E2Du, 0x67934C95u,
    0x411C4B5Du, 0x5C9949E5u, 0x380A9443u, 0x258F96FBu, 0x03009133u, 0x1E85938Bu,
    0x4E1E9EA3u, 0x539B9C1Bu, 0x75149BD3u, 0x6891996Bu, 0x541AF6E4u, 0x499FF45Cu,
    0x6F10F394u, 0x7295F12Cu, 0x220EFC04u, 0x3F8BFEBCu, 0x1904F974u, 0x0481FBCCu,
    0x501B355Fu, 0x4D9E37E7u, 0x6B11302Fu, 0x76943297u, 0x260F3FBFu, 0x3B8A3D07u,
    0x1D053ACFu, 0x00803877u, 0x3C0B57F8u, 0x218E5540u, 0x07015288u, 0x1A845030u,
    0x4A1F5D18u, 0x579A5FA0u, 0x71155868u, 0x6C905AD0u, 0x08038776u, 0x158685CEu,
    0x33098206u, 0x2E8C80BEu, 0x7E178D96u, 0x63928F2Eu, 0x451D88E6u, 0x58988A5Eu,
    0x6413E5D1u, 0x7996E769u, 0x5F19E0A1u, 0x429CE219u, 0x1207EF31u, 0x0F82ED89u,
    0x290DEA41u, 0x3488E8F9u, 0x401C3BB3u, 0x5D99390Bu, 0x7B163EC3u, 0x66933C7Bu,
    0x36083153u, 0x2B8D33EBu, 0x0D023423u, 0x1087369Bu, 0x2C0C5914u, 0x31895BACu,
    0x17065C64u, 0x0A835EDCu, 0x5A1853F4u, 0x479D514Cu, 0x61125684u, 0x7C97543Cu,
    0x1804899Au, 0x05818B22u, 0x230E8CEAu, 0x3E8B8E52u, 0x6E10837Au, 0x739581C2u,
    0x551A860Au, 0x489F84B2u, 0x7414EB3Du, 0x6991E985u, 0x4F1EEE4Du, 0x529BECF5u,
    0x0200E1DDu, 0x1F85E365u, 0x390AE4ADu, 0x248FE615u, 0x70152886u, 0x6D902A3Eu,
    0x4B1F2DF6u, 0x569A2F4Eu, 0x06012266u, 0x1B8420DEu, 0x3D0B2716u, 0x208E25AEu,
    0x1C054A21u, 0x01804899u, 0x270F4F51u, 0x3A8A4DE9u, 0x6A1140C1u, 0x77944279u,
    0x511B45B1u, 0x4C9E4709u, 0x280D9AAFu, 0x35889817u, 0x13079FDFu, 0x0E829D67u,
    0x5E19904Fu, 0x439C92F7u, 0x6513953Fu, 0x78969787u, 0x441DF808u, 0x5998FAB0u,
    0x7F17FD78u, 0x6292FFC0u, 0x3209F2E8u, 0x2F8CF050u, 0x0903F798u, 0x1486F520u,
    0x200E1DD9u, 0x3D8B1F61u, 0x1B0418A9u, 0x06811A11u, 0x561A1739u, 0x4B9F1581u,
    0x6D101249u, 0x709510F1u, 0x4C1E7F7Eu, 0x519B7DC6u, 0x77147A0Eu, 0x6A9178B6u,
    0x3A0A759Eu, 0x278F7726u, 0x010070EEu, 0x1C857256u, 0x7816AFF0u, 0x6593AD48u,
    0x431CAA80u, 0x5E99A838u, 0x0E02A510u, 0x1387A7A8u, 0x3508A060u, 0x288DA2D8u,
    0x1406CD57u, 0x0983CFEFu, 0x2F0CC827u, 0x3289CA9Fu, 0x6212C7B7u, 0x7F97C50Fu,
    0x5918C2C7u, 0x449DC07Fu, 0x10070EECu, 0x0D820C54u, 0x2B0D0B9Cu, 0x36880924u,
    0x6613040Cu, 0x7B9606B4u, 0x5D19017Cu, 0x409C03C4u, 0x7C176C4Bu, 0x61926EF3u,
    0x471D693Bu, 0x5A986B83u, 0x0A0366ABu, 0x17866413u, 0x310963DBu, 0x2C8C6163u,
    0x481FBCC5u, 0x559ABE7Du, 0x7315B9B5u, 0x6E90BB0Du, 0x3E0BB625u, 0x238EB49Du,
    0x0501B355u, 0x1884B1EDu, 0x240FDE62u, 0x398ADCDAu, 0x1F05DB12u, 0x0280D9AAu,
    0x521BD482u, 0x4F9ED63Au, 0x6911D1F2u, 0x7494D34Au,
};
inline uint32_t crcCellTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCellTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// EpochDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct EpochDecoder {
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

// PacketDecoderStable: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct PacketDecoderStable {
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

// ContactDecoderEx: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ContactDecoderEx {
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

// LaneLayoutFast: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemLaneLayoutFast { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveLaneLayoutFast(ItemLaneLayoutFast* items, size_t n, float avail, float gap = 8.0f) {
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

inline uint32_t hashProbeMix(const void* data, size_t n, uint32_t seed = 0xD9B50A03u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8C5CFA05u; k = (k << 12) | (k >> 20); k *= 0xDAD53D03u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xB0743397u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8C5CFA05u; t = (t << 12) | (t >> 20); t *= 0xDAD53D03u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BatchTableLocal: reflected CRC table for polynomial 0xDAE767C3.
static const uint32_t kBatchTableLocal[256] = {
    0x00000000u, 0x795F7A35u, 0xF2BEF46Au, 0x8BE18E5Fu, 0x50B32753u, 0x29EC5D66u,
    0xA20DD339u, 0xDB52A90Cu, 0xA1664EA6u, 0xD8393493u, 0x53D8BACCu, 0x2A87C0F9u,
    0xF1D569F5u, 0x888A13C0u, 0x036B9D9Fu, 0x7A34E7AAu, 0xF70252CBu, 0x8E5D28FEu,
    0x05BCA6A1u, 0x7CE3DC94u, 0xA7B17598u, 0xDEEE0FADu, 0x550F81F2u, 0x2C50FBC7u,
    0x56641C6Du, 0x2F3B6658u, 0xA4DAE807u, 0xDD859232u, 0x06D73B3Eu, 0x7F88410Bu,
    0xF469CF54u, 0x8D36B561u, 0x5BCA6A11u, 0x22951024u, 0xA9749E7Bu, 0xD02BE44Eu,
    0x0B794D42u, 0x72263777u, 0xF9C7B928u, 0x8098C31Du, 0xFAAC24B7u, 0x83F35E82u,
    0x0812D0DDu, 0x714DAAE8u, 0xAA1F03E4u, 0xD34079D1u, 0x58A1F78Eu, 0x21FE8DBBu,
    0xACC838DAu, 0xD59742EFu, 0x5E76CCB0u, 0x2729B685u, 0xFC7B1F89u, 0x852465BCu,
    0x0EC5EBE3u, 0x779A91D6u, 0x0DAE767Cu, 0x74F10C49u, 0xFF108216u, 0x864FF823u,
    0x5D1D512Fu, 0x24422B1Au, 0xAFA3A545u, 0xD6FCDF70u, 0xB794D422u, 0xCECBAE17u,
    0x452A2048u, 0x3C755A7Du, 0xE727F371u, 0x9E788944u, 0x1599071Bu, 0x6CC67D2Eu,
    0x16F29A84u, 0x6FADE0B1u, 0xE44C6EEEu, 0x9D1314DBu, 0x4641BDD7u, 0x3F1EC7E2u,
    0xB4FF49BDu, 0xCDA03388u, 0x409686E9u, 0x39C9FCDCu, 0xB2287283u, 0xCB7708B6u,
    0x1025A1BAu, 0x697ADB8Fu, 0xE29B55D0u, 0x9BC42FE5u, 0xE1F0C84Fu, 0x98AFB27Au,
    0x134E3C25u, 0x6A114610u, 0xB143EF1Cu, 0xC81C9529u, 0x43FD1B76u, 0x3AA26143u,
    0xEC5EBE33u, 0x9501C406u, 0x1EE04A59u, 0x67BF306Cu, 0xBCED9960u, 0xC5B2E355u,
    0x4E536D0Au, 0x370C173Fu, 0x4D38F095u, 0x34678AA0u, 0xBF8604FFu, 0xC6D97ECAu,
    0x1D8BD7C6u, 0x64D4ADF3u, 0xEF3523ACu, 0x966A5999u, 0x1B5CECF8u, 0x620396CDu,
    0xE9E21892u, 0x90BD62A7u, 0x4BEFCBABu, 0x32B0B19Eu, 0xB9513FC1u, 0xC00E45F4u,
    0xBA3AA25Eu, 0xC365D86Bu, 0x48845634u, 0x31DB2C01u, 0xEA89850Du, 0x93D6FF38u,
    0x18377167u, 0x61680B52u, 0xDAE767C3u, 0xA3B81DF6u, 0x285993A9u, 0x5106E99Cu,
    0x8A544090u, 0xF30B3AA5u, 0x78EAB4FAu, 0x01B5CECFu, 0x7B812965u, 0x02DE5350u,
    0x893FDD0Fu, 0xF060A73Au, 0x2B320E36u, 0x526D7403u, 0xD98CFA5Cu, 0xA0D38069u,
    0x2DE53508u, 0x54BA4F3Du, 0xDF5BC162u, 0xA604BB57u, 0x7D56125Bu, 0x0409686Eu,
    0x8FE8E631u, 0xF6B79C04u, 0x8C837BAEu, 0xF5DC019Bu, 0x7E3D8FC4u, 0x0762F5F1u,
    0xDC305CFDu, 0xA56F26C8u, 0x2E8EA897u, 0x57D1D2A2u, 0x812D0DD2u, 0xF87277E7u,
    0x7393F9B8u, 0x0ACC838Du, 0xD19E2A81u, 0xA8C150B4u, 0x2320DEEBu, 0x5A7FA4DEu,
    0x204B4374u, 0x59143941u, 0xD2F5B71Eu, 0xABAACD2Bu, 0x70F86427u, 0x09A71E12u,
    0x8246904Du, 0xFB19EA78u, 0x762F5F19u, 0x0F70252Cu, 0x8491AB73u, 0xFDCED146u,
    0x269C784Au, 0x5FC3027Fu, 0xD4228C20u, 0xAD7DF615u, 0xD74911BFu, 0xAE166B8Au,
    0x25F7E5D5u, 0x5CA89FE0u, 0x87FA36ECu, 0xFEA54CD9u, 0x7544C286u, 0x0C1BB8B3u,
    0x6D73B3E1u, 0x142CC9D4u, 0x9FCD478Bu, 0xE6923DBEu, 0x3DC094B2u, 0x449FEE87u,
    0xCF7E60D8u, 0xB6211AEDu, 0xCC15FD47u, 0xB54A8772u, 0x3EAB092Du, 0x47F47318u,
    0x9CA6DA14u, 0xE5F9A021u, 0x6E182E7Eu, 0x1747544Bu, 0x9A71E12Au, 0xE32E9B1Fu,
    0x68CF1540u, 0x11906F75u, 0xCAC2C679u, 0xB39DBC4Cu, 0x387C3213u, 0x41234826u,
    0x3B17AF8Cu, 0x4248D5B9u, 0xC9A95BE6u, 0xB0F621D3u, 0x6BA488DFu, 0x12FBF2EAu,
    0x991A7CB5u, 0xE0450680u, 0x36B9D9F0u, 0x4FE6A3C5u, 0xC4072D9Au, 0xBD5857AFu,
    0x660AFEA3u, 0x1F558496u, 0x94B40AC9u, 0xEDEB70FCu, 0x97DF9756u, 0xEE80ED63u,
    0x6561633Cu, 0x1C3E1909u, 0xC76CB005u, 0xBE33CA30u, 0x35D2446Fu, 0x4C8D3E5Au,
    0xC1BB8B3Bu, 0xB8E4F10Eu, 0x33057F51u, 0x4A5A0564u, 0x9108AC68u, 0xE857D65Du,
    0x63B65802u, 0x1AE92237u, 0x60DDC59Du, 0x1982BFA8u, 0x926331F7u, 0xEB3C4BC2u,
    0x306EE2CEu, 0x493198FBu, 0xC2D016A4u, 0xBB8F6C91u,
};
inline uint32_t crcBatchTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBatchTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// InputLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemInputLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveInputLayout(ItemInputLayout* items, size_t n, float avail, float gap = 0.0f) {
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

// PixelLayoutPacked: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemPixelLayoutPacked { float basis, grow, shrink, minSize, maxSize, out; };
inline float solvePixelLayoutPacked(ItemPixelLayoutPacked* items, size_t n, float avail, float gap = 2.0f) {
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

// EntryVec: 3-component vector helpers.
struct EntryVec { float x, y, z; };
inline EntryVec operator+(EntryVec a, EntryVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EntryVec operator-(EntryVec a, EntryVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EntryVec operator*(EntryVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EntryVec a, EntryVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EntryVec cross(EntryVec a, EntryVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EntryVec a) { return std::sqrt(dot(a, a)); }
inline EntryVec normalize(EntryVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : EntryVec{0, 0, 0}; }
inline EntryVec lerp(EntryVec a, EntryVec b, float t) { return a + (b - a) * t; }

// ReplicaDecoderDense: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ReplicaDecoderDense {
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

// SocketLayoutMt: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemSocketLayoutMt { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveSocketLayoutMt(ItemSocketLayoutMt* items, size_t n, float avail, float gap = 0.0f) {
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

// IslandLayoutPacked: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemIslandLayoutPacked { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveIslandLayoutPacked(ItemIslandLayoutPacked* items, size_t n, float avail, float gap = 2.0f) {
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
