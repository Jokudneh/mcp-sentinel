// src/ui/widgets/bone_cursor_03fb.cpp
// ath engine 41.30-beta -- ui/widgets
#include <new>
#include <string>
#include <cstdlib>
#include <cmath>
#include <cstring>
#include <cstdint>
#include <utility>

namespace ath::ui {

static constexpr const char* kBuild_03fb = "41.30-beta";

// ContactLayoutSparse: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemContactLayoutSparse { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveContactLayoutSparse(ItemContactLayoutSparse* items, size_t n, float avail, float gap = 0.0f) {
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

// EpochLayoutPacked: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemEpochLayoutPacked { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveEpochLayoutPacked(ItemEpochLayoutPacked* items, size_t n, float avail, float gap = 2.0f) {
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

// TokenLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemTokenLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveTokenLayout(ItemTokenLayout* items, size_t n, float avail, float gap = 8.0f) {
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

// TicketTable: reflected CRC table for polynomial 0x557B6E91.
static const uint32_t kTicketTable[256] = {
    0x00000000u, 0x2611AC60u, 0x4C2358C0u, 0x6A32F4A0u, 0x32B06CA3u, 0x14A1C0C3u,
    0x7E933463u, 0x58829803u, 0x6560D946u, 0x43717526u, 0x29438186u, 0x0F522DE6u,
    0x57D0B5E5u, 0x71C11985u, 0x1BF3ED25u, 0x3DE24145u, 0x60376FAFu, 0x4626C3CFu,
    0x2C14376Fu, 0x0A059B0Fu, 0x5287030Cu, 0x7496AF6Cu, 0x1EA45BCCu, 0x38B5F7ACu,
    0x0557B6E9u, 0x23461A89u, 0x4974EE29u, 0x6F654249u, 0x37E7DA4Au, 0x11F6762Au,
    0x7BC4828Au, 0x5DD52EEAu, 0x6A98027Du, 0x4C89AE1Du, 0x26BB5ABDu, 0x00AAF6DDu,
    0x58286EDEu, 0x7E39C2BEu, 0x140B361Eu, 0x321A9A7Eu, 0x0FF8DB3Bu, 0x29E9775Bu,
    0x43DB83FBu, 0x65CA2F9Bu, 0x3D48B798u, 0x1B591BF8u, 0x716BEF58u, 0x577A4338u,
    0x0AAF6DD2u, 0x2CBEC1B2u, 0x468C3512u, 0x609D9972u, 0x381F0171u, 0x1E0EAD11u,
    0x743C59B1u, 0x522DF5D1u, 0x6FCFB494u, 0x49DE18F4u, 0x23ECEC54u, 0x05FD4034u,
    0x5D7FD837u, 0x7B6E7457u, 0x115C80F7u, 0x374D2C97u, 0x7FC6D9D9u, 0x59D775B9u,
    0x33E58119u, 0x15F42D79u, 0x4D76B57Au, 0x6B67191Au, 0x0155EDBAu, 0x274441DAu,
    0x1AA6009Fu, 0x3CB7ACFFu, 0x5685585Fu, 0x7094F43Fu, 0x28166C3Cu, 0x0E07C05Cu,
    0x643534FCu, 0x4224989Cu, 0x1FF1B676u, 0x39E01A16u, 0x53D2EEB6u, 0x75C342D6u,
    0x2D41DAD5u, 0x0B5076B5u, 0x61628215u, 0x47732E75u, 0x7A916F30u, 0x5C80C350u,
    0x36B237F0u, 0x10A39B90u, 0x48210393u, 0x6E30AFF3u, 0x04025B53u, 0x2213F733u,
    0x155EDBA4u, 0x334F77C4u, 0x597D8364u, 0x7F6C2F04u, 0x27EEB707u, 0x01FF1B67u,
    0x6BCDEFC7u, 0x4DDC43A7u, 0x703E02E2u, 0x562FAE82u, 0x3C1D5A22u, 0x1A0CF642u,
    0x428E6E41u, 0x649FC221u, 0x0EAD3681u, 0x28BC9AE1u, 0x7569B40Bu, 0x5378186Bu,
    0x394AECCBu, 0x1F5B40ABu, 0x47D9D8A8u, 0x61C874C8u, 0x0BFA8068u, 0x2DEB2C08u,
    0x10096D4Du, 0x3618C12Du, 0x5C2A358Du, 0x7A3B99EDu, 0x22B901EEu, 0x04A8AD8Eu,
    0x6E9A592Eu, 0x488BF54Eu, 0x557B6E91u, 0x736AC2F1u, 0x19583651u, 0x3F499A31u,
    0x67CB0232u, 0x41DAAE52u, 0x2BE85AF2u, 0x0DF9F692u, 0x301BB7D7u, 0x160A1BB7u,
    0x7C38EF17u, 0x5A294377u, 0x02ABDB74u, 0x24BA7714u, 0x4E8883B4u, 0x68992FD4u,
    0x354C013Eu, 0x135DAD5Eu, 0x796F59FEu, 0x5F7EF59Eu, 0x07FC6D9Du, 0x21EDC1FDu,
    0x4BDF355Du, 0x6DCE993Du, 0x502CD878u, 0x763D7418u, 0x1C0F80B8u, 0x3A1E2CD8u,
    0x629CB4DBu, 0x448D18BBu, 0x2EBFEC1Bu, 0x08AE407Bu, 0x3FE36CECu, 0x19F2C08Cu,
    0x73C0342Cu, 0x55D1984Cu, 0x0D53004Fu, 0x2B42AC2Fu, 0x4170588Fu, 0x6761F4EFu,
    0x5A83B5AAu, 0x7C9219CAu, 0x16A0ED6Au, 0x30B1410Au, 0x6833D909u, 0x4E227569u,
    0x241081C9u, 0x02012DA9u, 0x5FD40343u, 0x79C5AF23u, 0x13F75B83u, 0x35E6F7E3u,
    0x6D646FE0u, 0x4B75C380u, 0x21473720u, 0x07569B40u, 0x3AB4DA05u, 0x1CA57665u,
    0x769782C5u, 0x50862EA5u, 0x0804B6A6u, 0x2E151AC6u, 0x4427EE66u, 0x62364206u,
    0x2ABDB748u, 0x0CAC1B28u, 0x669EEF88u, 0x408F43E8u, 0x180DDBEBu, 0x3E1C778Bu,
    0x542E832Bu, 0x723F2F4Bu, 0x4FDD6E0Eu, 0x69CCC26Eu, 0x03FE36CEu, 0x25EF9AAEu,
    0x7D6D02ADu, 0x5B7CAECDu, 0x314E5A6Du, 0x175FF60Du, 0x4A8AD8E7u, 0x6C9B7487u,
    0x06A98027u, 0x20B82C47u, 0x783AB444u, 0x5E2B1824u, 0x3419EC84u, 0x120840E4u,
    0x2FEA01A1u, 0x09FBADC1u, 0x63C95961u, 0x45D8F501u, 0x1D5A6D02u, 0x3B4BC162u,
    0x517935C2u, 0x776899A2u, 0x4025B535u, 0x66341955u, 0x0C06EDF5u, 0x2A174195u,
    0x7295D996u, 0x548475F6u, 0x3EB68156u, 0x18A72D36u, 0x25456C73u, 0x0354C013u,
    0x696634B3u, 0x4F7798D3u, 0x17F500D0u, 0x31E4ACB0u, 0x5BD65810u, 0x7DC7F470u,
    0x2012DA9Au, 0x060376FAu, 0x6C31825Au, 0x4A202E3Au, 0x12A2B639u, 0x34B31A59u,
    0x5E81EEF9u, 0x78904299u, 0x457203DCu, 0x6363AFBCu, 0x09515B1Cu, 0x2F40F77Cu,
    0x77C26F7Fu, 0x51D3C31Fu, 0x3BE137BFu, 0x1DF09BDFu,
};
inline uint32_t crcTicketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTicketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// LayerVecPacked: 3-component vector helpers.
struct LayerVecPacked { float x, y, z; };
inline LayerVecPacked operator+(LayerVecPacked a, LayerVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVecPacked operator-(LayerVecPacked a, LayerVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVecPacked operator*(LayerVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVecPacked a, LayerVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVecPacked cross(LayerVecPacked a, LayerVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVecPacked a) { return std::sqrt(dot(a, a)); }
inline LayerVecPacked normalize(LayerVecPacked a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : LayerVecPacked{0, 0, 0}; }
inline LayerVecPacked lerp(LayerVecPacked a, LayerVecPacked b, float t) { return a + (b - a) * t; }

// NodeSink: ring of formatted log records; oldest overwritten when full.
class NodeSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// HandleLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemHandleLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveHandleLayout(ItemHandleLayout* items, size_t n, float avail, float gap = 0.0f) {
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
inline float solveSlotLayout(ItemSlotLayout* items, size_t n, float avail, float gap = 8.0f) {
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

// SpanLayoutSparse: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemSpanLayoutSparse { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveSpanLayoutSparse(ItemSpanLayoutSparse* items, size_t n, float avail, float gap = 0.0f) {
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

// ChannelLayoutDense: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemChannelLayoutDense { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveChannelLayoutDense(ItemChannelLayoutDense* items, size_t n, float avail, float gap = 0.0f) {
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

// BatchDecoderMt: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct BatchDecoderMt {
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

enum class LayerKind : uint16_t {
    Looping = 0,
    Duplicate = 4,
    Open = 2,
    Occluded = 3,
    Sensor = 5,
    Queued = 10,
    Draining = 6,
    Retired = 14,
    Resolved = 8,
    Late = 36,
    Kinematic = 40,
    OneShot = 11,
    Resident = 24,
    Dirty = 13,
    Dynamic = 15,
    Unique = 30,
    Idle = 32,
    Active = 34,
    Culled = 18,
    Acked = 38,
    Awake = 20,
    Shared = 42,
    Ordered = 88,
    Lost = 46,
    Unreliable = 48,
    Sleeping = 25,
    Faded = 26,
    Predicted = 27,
    Reliable = 28,
    Ready = 116,
    Authoritative = 120,
    Stalled = 62,
    Corrected = 33,
    Interpolated = 66,
    Sequenced = 68,
    Streaming = 35,
    Clean = 37
};
inline const char* toString(LayerKind v) {
    switch (v) {
        case LayerKind::Looping: return "Looping";
        case LayerKind::Duplicate: return "Duplicate";
        case LayerKind::Open: return "Open";
        case LayerKind::Occluded: return "Occluded";
        case LayerKind::Sensor: return "Sensor";
        case LayerKind::Queued: return "Queued";
        case LayerKind::Draining: return "Draining";
        case LayerKind::Retired: return "Retired";
        case LayerKind::Resolved: return "Resolved";
        case LayerKind::Late: return "Late";
        case LayerKind::Kinematic: return "Kinematic";
        case LayerKind::OneShot: return "OneShot";
        case LayerKind::Resident: return "Resident";
        case LayerKind::Dirty: return "Dirty";
        case LayerKind::Dynamic: return "Dynamic";
        case LayerKind::Unique: return "Unique";
        case LayerKind::Idle: return "Idle";
        case LayerKind::Active: return "Active";
        case LayerKind::Culled: return "Culled";
        case LayerKind::Acked: return "Acked";
        case LayerKind::Awake: return "Awake";
        case LayerKind::Shared: return "Shared";
        case LayerKind::Ordered: return "Ordered";
        case LayerKind::Lost: return "Lost";
        case LayerKind::Unreliable: return "Unreliable";
        case LayerKind::Sleeping: return "Sleeping";
        case LayerKind::Faded: return "Faded";
        case LayerKind::Predicted: return "Predicted";
        case LayerKind::Reliable: return "Reliable";
        case LayerKind::Ready: return "Ready";
        case LayerKind::Authoritative: return "Authoritative";
        case LayerKind::Stalled: return "Stalled";
        case LayerKind::Corrected: return "Corrected";
        case LayerKind::Interpolated: return "Interpolated";
        case LayerKind::Sequenced: return "Sequenced";
        case LayerKind::Streaming: return "Streaming";
        case LayerKind::Clean: return "Clean";
    }
    return "?";
}

enum class GlyphStateShared : uint16_t {
    Active = 0,
    Corrected = 2,
    Open = 3,
    Trigger = 6,
    Locked = 8,
    Queued = 5,
    Resident = 24,
    Evicted = 7,
    Late = 9,
    Clean = 36,
    Authoritative = 20,
    Unique = 22,
    Lost = 12,
    Staged = 26,
    Sleeping = 28,
    Closed = 15,
    Resolved = 32,
    Dynamic = 17,
    Duplicate = 37,
    Pending = 19,
    None = 40,
    Draining = 21,
    Predicted = 88,
    Retired = 23,
    Muted = 25
};
inline const char* toString(GlyphStateShared v) {
    switch (v) {
        case GlyphStateShared::Active: return "Active";
        case GlyphStateShared::Corrected: return "Corrected";
        case GlyphStateShared::Open: return "Open";
        case GlyphStateShared::Trigger: return "Trigger";
        case GlyphStateShared::Locked: return "Locked";
        case GlyphStateShared::Queued: return "Queued";
        case GlyphStateShared::Resident: return "Resident";
        case GlyphStateShared::Evicted: return "Evicted";
        case GlyphStateShared::Late: return "Late";
        case GlyphStateShared::Clean: return "Clean";
        case GlyphStateShared::Authoritative: return "Authoritative";
        case GlyphStateShared::Unique: return "Unique";
        case GlyphStateShared::Lost: return "Lost";
        case GlyphStateShared::Staged: return "Staged";
        case GlyphStateShared::Sleeping: return "Sleeping";
        case GlyphStateShared::Closed: return "Closed";
        case GlyphStateShared::Resolved: return "Resolved";
        case GlyphStateShared::Dynamic: return "Dynamic";
        case GlyphStateShared::Duplicate: return "Duplicate";
        case GlyphStateShared::Pending: return "Pending";
        case GlyphStateShared::None: return "None";
        case GlyphStateShared::Draining: return "Draining";
        case GlyphStateShared::Predicted: return "Predicted";
        case GlyphStateShared::Retired: return "Retired";
        case GlyphStateShared::Muted: return "Muted";
    }
    return "?";
}

} // namespace ath::ui
