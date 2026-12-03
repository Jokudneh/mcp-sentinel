// src/ui/widgets/lane_map_036a.inl
// ath engine 41.30-beta -- ui/widgets
#include <functional>
#include <cstring>
#include <string>
#include <memory>
#include <new>
#include <condition_variable>
#include <cstdlib>
#include <cstddef>
#include "ath/render/lane_queue_0273.h"
#include "ath/net/glyph_resolver_02af.h"

namespace ath::ui {

static constexpr const char* kBuild_036a = "41.30-beta";

// PacketDecoderFast: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct PacketDecoderFast {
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

enum class InputMode : uint16_t {
    Visible = 0,
    Closed = 4,
    Stalled = 5,
    Static = 3,
    Muted = 8,
    Sleeping = 10,
    Kinematic = 6,
    Unique = 14,
    Shared = 9,
    Unreliable = 36,
    Trigger = 11,
    Active = 12,
    Ready = 13,
    Awake = 26,
    Retired = 28,
    Resolved = 30,
    Occluded = 16,
    Ordered = 17,
    Culled = 18,
    Evicted = 76,
    Authoritative = 20,
    Clean = 84,
    Acked = 44,
    Draining = 92,
    Late = 96,
    Predicted = 25,
    Faded = 104,
    None = 27,
    Queued = 29,
    Looping = 31,
    Sequenced = 32
};
inline const char* toString(InputMode v) {
    switch (v) {
        case InputMode::Visible: return "Visible";
        case InputMode::Closed: return "Closed";
        case InputMode::Stalled: return "Stalled";
        case InputMode::Static: return "Static";
        case InputMode::Muted: return "Muted";
        case InputMode::Sleeping: return "Sleeping";
        case InputMode::Kinematic: return "Kinematic";
        case InputMode::Unique: return "Unique";
        case InputMode::Shared: return "Shared";
        case InputMode::Unreliable: return "Unreliable";
        case InputMode::Trigger: return "Trigger";
        case InputMode::Active: return "Active";
        case InputMode::Ready: return "Ready";
        case InputMode::Awake: return "Awake";
        case InputMode::Retired: return "Retired";
        case InputMode::Resolved: return "Resolved";
        case InputMode::Occluded: return "Occluded";
        case InputMode::Ordered: return "Ordered";
        case InputMode::Culled: return "Culled";
        case InputMode::Evicted: return "Evicted";
        case InputMode::Authoritative: return "Authoritative";
        case InputMode::Clean: return "Clean";
        case InputMode::Acked: return "Acked";
        case InputMode::Draining: return "Draining";
        case InputMode::Late: return "Late";
        case InputMode::Predicted: return "Predicted";
        case InputMode::Faded: return "Faded";
        case InputMode::None: return "None";
        case InputMode::Queued: return "Queued";
        case InputMode::Looping: return "Looping";
        case InputMode::Sequenced: return "Sequenced";
    }
    return "?";
}

// FrameSinkFast: ring of formatted log records; oldest overwritten when full.
class FrameSinkFast {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// FrameTableMt: reflected CRC table for polynomial 0xECFA0AAF.
static const uint32_t kFrameTableMt[256] = {
    0x00000000u, 0x39549E94u, 0x72A93D28u, 0x4BFDA3BCu, 0xE5527A50u, 0xDC06E4C4u,
    0x97FB4778u, 0xAEAFD9ECu, 0x1350E1FFu, 0x2A047F6Bu, 0x61F9DCD7u, 0x58AD4243u,
    0xF6029BAFu, 0xCF56053Bu, 0x84ABA687u, 0xBDFF3813u, 0x26A1C3FEu, 0x1FF55D6Au,
    0x5408FED6u, 0x6D5C6042u, 0xC3F3B9AEu, 0xFAA7273Au, 0xB15A8486u, 0x880E1A12u,
    0x35F12201u, 0x0CA5BC95u, 0x47581F29u, 0x7E0C81BDu, 0xD0A35851u, 0xE9F7C6C5u,
    0xA20A6579u, 0x9B5EFBEDu, 0x4D4387FCu, 0x74171968u, 0x3FEABAD4u, 0x06BE2440u,
    0xA811FDACu, 0x91456338u, 0xDAB8C084u, 0xE3EC5E10u, 0x5E136603u, 0x6747F897u,
    0x2CBA5B2Bu, 0x15EEC5BFu, 0xBB411C53u, 0x821582C7u, 0xC9E8217Bu, 0xF0BCBFEFu,
    0x6BE24402u, 0x52B6DA96u, 0x194B792Au, 0x201FE7BEu, 0x8EB03E52u, 0xB7E4A0C6u,
    0xFC19037Au, 0xC54D9DEEu, 0x78B2A5FDu, 0x41E63B69u, 0x0A1B98D5u, 0x334F0641u,
    0x9DE0DFADu, 0xA4B44139u, 0xEF49E285u, 0xD61D7C11u, 0x9A870FF8u, 0xA3D3916Cu,
    0xE82E32D0u, 0xD17AAC44u, 0x7FD575A8u, 0x4681EB3Cu, 0x0D7C4880u, 0x3428D614u,
    0x89D7EE07u, 0xB0837093u, 0xFB7ED32Fu, 0xC22A4DBBu, 0x6C859457u, 0x55D10AC3u,
    0x1E2CA97Fu, 0x277837EBu, 0xBC26CC06u, 0x85725292u, 0xCE8FF12Eu, 0xF7DB6FBAu,
    0x5974B656u, 0x602028C2u, 0x2BDD8B7Eu, 0x128915EAu, 0xAF762DF9u, 0x9622B36Du,
    0xDDDF10D1u, 0xE48B8E45u, 0x4A2457A9u, 0x7370C93Du, 0x388D6A81u, 0x01D9F415u,
    0xD7C48804u, 0xEE901690u, 0xA56DB52Cu, 0x9C392BB8u, 0x3296F254u, 0x0BC26CC0u,
    0x403FCF7Cu, 0x796B51E8u, 0xC49469FBu, 0xFDC0F76Fu, 0xB63D54D3u, 0x8F69CA47u,
    0x21C613ABu, 0x18928D3Fu, 0x536F2E83u, 0x6A3BB017u, 0xF1654BFAu, 0xC831D56Eu,
    0x83CC76D2u, 0xBA98E846u, 0x143731AAu, 0x2D63AF3Eu, 0x669E0C82u, 0x5FCA9216u,
    0xE235AA05u, 0xDB613491u, 0x909C972Du, 0xA9C809B9u, 0x0767D055u, 0x3E334EC1u,
    0x75CEED7Du, 0x4C9A73E9u, 0xECFA0AAFu, 0xD5AE943Bu, 0x9E533787u, 0xA707A913u,
    0x09A870FFu, 0x30FCEE6Bu, 0x7B014DD7u, 0x4255D343u, 0xFFAAEB50u, 0xC6FE75C4u,
    0x8D03D678u, 0xB45748ECu, 0x1AF89100u, 0x23AC0F94u, 0x6851AC28u, 0x510532BCu,
    0xCA5BC951u, 0xF30F57C5u, 0xB8F2F479u, 0x81A66AEDu, 0x2F09B301u, 0x165D2D95u,
    0x5DA08E29u, 0x64F410BDu, 0xD90B28AEu, 0xE05FB63Au, 0xABA21586u, 0x92F68B12u,
    0x3C5952FEu, 0x050DCC6Au, 0x4EF06FD6u, 0x77A4F142u, 0xA1B98D53u, 0x98ED13C7u,
    0xD310B07Bu, 0xEA442EEFu, 0x44EBF703u, 0x7DBF6997u, 0x3642CA2Bu, 0x0F1654BFu,
    0xB2E96CACu, 0x8BBDF238u, 0xC0405184u, 0xF914CF10u, 0x57BB16FCu, 0x6EEF8868u,
    0x25122BD4u, 0x1C46B540u, 0x87184EADu, 0xBE4CD039u, 0xF5B17385u, 0xCCE5ED11u,
    0x624A34FDu, 0x5B1EAA69u, 0x10E309D5u, 0x29B79741u, 0x9448AF52u, 0xAD1C31C6u,
    0xE6E1927Au, 0xDFB50CEEu, 0x711AD502u, 0x484E4B96u, 0x03B3E82Au, 0x3AE776BEu,
    0x767D0557u, 0x4F299BC3u, 0x04D4387Fu, 0x3D80A6EBu, 0x932F7F07u, 0xAA7BE193u,
    0xE186422Fu, 0xD8D2DCBBu, 0x652DE4A8u, 0x5C797A3Cu, 0x1784D980u, 0x2ED04714u,
    0x807F9EF8u, 0xB92B006Cu, 0xF2D6A3D0u, 0xCB823D44u, 0x50DCC6A9u, 0x6988583Du,
    0x2275FB81u, 0x1B216515u, 0xB58EBCF9u, 0x8CDA226Du, 0xC72781D1u, 0xFE731F45u,
    0x438C2756u, 0x7AD8B9C2u, 0x31251A7Eu, 0x087184EAu, 0xA6DE5D06u, 0x9F8AC392u,
    0xD477602Eu, 0xED23FEBAu, 0x3B3E82ABu, 0x026A1C3Fu, 0x4997BF83u, 0x70C32117u,
    0xDE6CF8FBu, 0xE738666Fu, 0xACC5C5D3u, 0x95915B47u, 0x286E6354u, 0x113AFDC0u,
    0x5AC75E7Cu, 0x6393C0E8u, 0xCD3C1904u, 0xF4688790u, 0xBF95242Cu, 0x86C1BAB8u,
    0x1D9F4155u, 0x24CBDFC1u, 0x6F367C7Du, 0x5662E2E9u, 0xF8CD3B05u, 0xC199A591u,
    0x8A64062Du, 0xB33098B9u, 0x0ECFA0AAu, 0x379B3E3Eu, 0x7C669D82u, 0x45320316u,
    0xEB9DDAFAu, 0xD2C9446Eu, 0x9934E7D2u, 0xA0607946u,
};
inline uint32_t crcFrameTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFrameTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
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

enum class TicketModeSparse : uint16_t {
    Active = 0,
    Unreliable = 2,
    Closed = 4,
    Resolved = 12,
    Reliable = 5,
    Corrected = 20,
    Culled = 6,
    Authoritative = 7,
    Ordered = 16,
    Clean = 18,
    Streaming = 21,
    Acked = 11,
    Muted = 24,
    Looping = 26,
    Sleeping = 56,
    Locked = 15
};
inline const char* toString(TicketModeSparse v) {
    switch (v) {
        case TicketModeSparse::Active: return "Active";
        case TicketModeSparse::Unreliable: return "Unreliable";
        case TicketModeSparse::Closed: return "Closed";
        case TicketModeSparse::Resolved: return "Resolved";
        case TicketModeSparse::Reliable: return "Reliable";
        case TicketModeSparse::Corrected: return "Corrected";
        case TicketModeSparse::Culled: return "Culled";
        case TicketModeSparse::Authoritative: return "Authoritative";
        case TicketModeSparse::Ordered: return "Ordered";
        case TicketModeSparse::Clean: return "Clean";
        case TicketModeSparse::Streaming: return "Streaming";
        case TicketModeSparse::Acked: return "Acked";
        case TicketModeSparse::Muted: return "Muted";
        case TicketModeSparse::Looping: return "Looping";
        case TicketModeSparse::Sleeping: return "Sleeping";
        case TicketModeSparse::Locked: return "Locked";
    }
    return "?";
}

// FrameVec: 3-component vector helpers.
struct FrameVec { float x, y, z; };
inline FrameVec operator+(FrameVec a, FrameVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVec operator-(FrameVec a, FrameVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVec operator*(FrameVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVec a, FrameVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVec cross(FrameVec a, FrameVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVec a) { return std::sqrt(dot(a, a)); }
inline FrameVec normalize(FrameVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : FrameVec{0, 0, 0}; }
inline FrameVec lerp(FrameVec a, FrameVec b, float t) { return a + (b - a) * t; }

// AnchorLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemAnchorLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveAnchorLayout(ItemAnchorLayout* items, size_t n, float avail, float gap = 0.0f) {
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

// ProbeLayoutFast: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemProbeLayoutFast { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveProbeLayoutFast(ItemProbeLayoutFast* items, size_t n, float avail, float gap = 8.0f) {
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

enum class TileKind : uint16_t {
    Resolved = 0,
    Idle = 4,
    Open = 5,
    Sleeping = 3,
    Trigger = 6,
    Dynamic = 7,
    Late = 24,
    Corrected = 28,
    Acked = 16,
    Draining = 9,
    Reliable = 10,
    Unreliable = 22,
    Interpolated = 48,
    Visible = 52,
    Clean = 14,
    Ready = 60,
    Evicted = 17,
    Muted = 18,
    Static = 36,
    None = 38,
    Locked = 40,
    Queued = 21,
    Ducked = 23,
    Faded = 46,
    Occluded = 96,
    Closed = 100,
    Staged = 53,
    Sequenced = 27,
    Stalled = 29,
    Active = 30,
    Awake = 31,
    Dirty = 62,
    Unique = 32,
    Duplicate = 33,
    Resident = 34,
    Ordered = 70
};
inline const char* toString(TileKind v) {
    switch (v) {
        case TileKind::Resolved: return "Resolved";
        case TileKind::Idle: return "Idle";
        case TileKind::Open: return "Open";
        case TileKind::Sleeping: return "Sleeping";
        case TileKind::Trigger: return "Trigger";
        case TileKind::Dynamic: return "Dynamic";
        case TileKind::Late: return "Late";
        case TileKind::Corrected: return "Corrected";
        case TileKind::Acked: return "Acked";
        case TileKind::Draining: return "Draining";
        case TileKind::Reliable: return "Reliable";
        case TileKind::Unreliable: return "Unreliable";
        case TileKind::Interpolated: return "Interpolated";
        case TileKind::Visible: return "Visible";
        case TileKind::Clean: return "Clean";
        case TileKind::Ready: return "Ready";
        case TileKind::Evicted: return "Evicted";
        case TileKind::Muted: return "Muted";
        case TileKind::Static: return "Static";
        case TileKind::None: return "None";
        case TileKind::Locked: return "Locked";
        case TileKind::Queued: return "Queued";
        case TileKind::Ducked: return "Ducked";
        case TileKind::Faded: return "Faded";
        case TileKind::Occluded: return "Occluded";
        case TileKind::Closed: return "Closed";
        case TileKind::Staged: return "Staged";
        case TileKind::Sequenced: return "Sequenced";
        case TileKind::Stalled: return "Stalled";
        case TileKind::Active: return "Active";
        case TileKind::Awake: return "Awake";
        case TileKind::Dirty: return "Dirty";
        case TileKind::Unique: return "Unique";
        case TileKind::Duplicate: return "Duplicate";
        case TileKind::Resident: return "Resident";
        case TileKind::Ordered: return "Ordered";
    }
    return "?";
}

} // namespace ath::ui
