// src/ui/layout/anchor_reader_00b8.cpp
// ath engine 41.30-beta -- ui/layout
#include <condition_variable>
#include <string>
#include <atomic>
#include <memory>
#include <cstring>
#include <cstdint>
#include <vector>
#include "ath/ui/anchor_reader_v2_missing.h"

namespace ath::ui {

static constexpr const char* kBuild_00b8 = "41.30-beta";

// EpochTableMt: reflected CRC table for polynomial 0xED32BA33.
static const uint32_t kEpochTableMt[256] = {
    0x00000000u, 0x2A577DF5u, 0x54AEFBEAu, 0x7EF9861Fu, 0xA95DF7D4u, 0x830A8A21u,
    0xFDF30C3Eu, 0xD7A471CBu, 0x88DE9BCFu, 0xA289E63Au, 0xDC706025u, 0xF6271DD0u,
    0x21836C1Bu, 0x0BD411EEu, 0x752D97F1u, 0x5F7AEA04u, 0xCBD843F9u, 0xE18F3E0Cu,
    0x9F76B813u, 0xB521C5E6u, 0x6285B42Du, 0x48D2C9D8u, 0x362B4FC7u, 0x1C7C3232u,
    0x4306D836u, 0x6951A5C3u, 0x17A823DCu, 0x3DFF5E29u, 0xEA5B2FE2u, 0xC00C5217u,
    0xBEF5D408u, 0x94A2A9FDu, 0x4DD5F395u, 0x67828E60u, 0x197B087Fu, 0x332C758Au,
    0xE4880441u, 0xCEDF79B4u, 0xB026FFABu, 0x9A71825Eu, 0xC50B685Au, 0xEF5C15AFu,
    0x91A593B0u, 0xBBF2EE45u, 0x6C569F8Eu, 0x4601E27Bu, 0x38F86464u, 0x12AF1991u,
    0x860DB06Cu, 0xAC5ACD99u, 0xD2A34B86u, 0xF8F43673u, 0x2F5047B8u, 0x05073A4Du,
    0x7BFEBC52u, 0x51A9C1A7u, 0x0ED32BA3u, 0x24845656u, 0x5A7DD049u, 0x702AADBCu,
    0xA78EDC77u, 0x8DD9A182u, 0xF320279Du, 0xD9775A68u, 0x9BABE72Au, 0xB1FC9ADFu,
    0xCF051CC0u, 0xE5526135u, 0x32F610FEu, 0x18A16D0Bu, 0x6658EB14u, 0x4C0F96E1u,
    0x13757CE5u, 0x39220110u, 0x47DB870Fu, 0x6D8CFAFAu, 0xBA288B31u, 0x907FF6C4u,
    0xEE8670DBu, 0xC4D10D2Eu, 0x5073A4D3u, 0x7A24D926u, 0x04DD5F39u, 0x2E8A22CCu,
    0xF92E5307u, 0xD3792EF2u, 0xAD80A8EDu, 0x87D7D518u, 0xD8AD3F1Cu, 0xF2FA42E9u,
    0x8C03C4F6u, 0xA654B903u, 0x71F0C8C8u, 0x5BA7B53Du, 0x255E3322u, 0x0F094ED7u,
    0xD67E14BFu, 0xFC29694Au, 0x82D0EF55u, 0xA88792A0u, 0x7F23E36Bu, 0x55749E9Eu,
    0x2B8D1881u, 0x01DA6574u, 0x5EA08F70u, 0x74F7F285u, 0x0A0E749Au, 0x2059096Fu,
    0xF7FD78A4u, 0xDDAA0551u, 0xA353834Eu, 0x8904FEBBu, 0x1DA65746u, 0x37F12AB3u,
    0x4908ACACu, 0x635FD159u, 0xB4FBA092u, 0x9EACDD67u, 0xE0555B78u, 0xCA02268Du,
    0x9578CC89u, 0xBF2FB17Cu, 0xC1D63763u, 0xEB814A96u, 0x3C253B5Du, 0x167246A8u,
    0x688BC0B7u, 0x42DCBD42u, 0xED32BA33u, 0xC765C7C6u, 0xB99C41D9u, 0x93CB3C2Cu,
    0x446F4DE7u, 0x6E383012u, 0x10C1B60Du, 0x3A96CBF8u, 0x65EC21FCu, 0x4FBB5C09u,
    0x3142DA16u, 0x1B15A7E3u, 0xCCB1D628u, 0xE6E6ABDDu, 0x981F2DC2u, 0xB2485037u,
    0x26EAF9CAu, 0x0CBD843Fu, 0x72440220u, 0x58137FD5u, 0x8FB70E1Eu, 0xA5E073EBu,
    0xDB19F5F4u, 0xF14E8801u, 0xAE346205u, 0x84631FF0u, 0xFA9A99EFu, 0xD0CDE41Au,
    0x076995D1u, 0x2D3EE824u, 0x53C76E3Bu, 0x799013CEu, 0xA0E749A6u, 0x8AB03453u,
    0xF449B24Cu, 0xDE1ECFB9u, 0x09BABE72u, 0x23EDC387u, 0x5D144598u, 0x7743386Du,
    0x2839D269u, 0x026EAF9Cu, 0x7C972983u, 0x56C05476u, 0x816425BDu, 0xAB335848u,
    0xD5CADE57u, 0xFF9DA3A2u, 0x6B3F0A5Fu, 0x416877AAu, 0x3F91F1B5u, 0x15C68C40u,
    0xC262FD8Bu, 0xE835807Eu, 0x96CC0661u, 0xBC9B7B94u, 0xE3E19190u, 0xC9B6EC65u,
    0xB74F6A7Au, 0x9D18178Fu, 0x4ABC6644u, 0x60EB1BB1u, 0x1E129DAEu, 0x3445E05Bu,
    0x76995D19u, 0x5CCE20ECu, 0x2237A6F3u, 0x0860DB06u, 0xDFC4AACDu, 0xF593D738u,
    0x8B6A5127u, 0xA13D2CD2u, 0xFE47C6D6u, 0xD410BB23u, 0xAAE93D3Cu, 0x80BE40C9u,
    0x571A3102u, 0x7D4D4CF7u, 0x03B4CAE8u, 0x29E3B71Du, 0xBD411EE0u, 0x97166315u,
    0xE9EFE50Au, 0xC3B898FFu, 0x141CE934u, 0x3E4B94C1u, 0x40B212DEu, 0x6AE56F2Bu,
    0x359F852Fu, 0x1FC8F8DAu, 0x61317EC5u, 0x4B660330u, 0x9CC272FBu, 0xB6950F0Eu,
    0xC86C8911u, 0xE23BF4E4u, 0x3B4CAE8Cu, 0x111BD379u, 0x6FE25566u, 0x45B52893u,
    0x92115958u, 0xB84624ADu, 0xC6BFA2B2u, 0xECE8DF47u, 0xB3923543u, 0x99C548B6u,
    0xE73CCEA9u, 0xCD6BB35Cu, 0x1ACFC297u, 0x3098BF62u, 0x4E61397Du, 0x64364488u,
    0xF094ED75u, 0xDAC39080u, 0xA43A169Fu, 0x8E6D6B6Au, 0x59C91AA1u, 0x739E6754u,
    0x0D67E14Bu, 0x27309CBEu, 0x784A76BAu, 0x521D0B4Fu, 0x2CE48D50u, 0x06B3F0A5u,
    0xD117816Eu, 0xFB40FC9Bu, 0x85B97A84u, 0xAFEE0771u,
};
inline uint32_t crcEpochTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEpochTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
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

// TicketLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemTicketLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveTicketLayout(ItemTicketLayout* items, size_t n, float avail, float gap = 0.0f) {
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

// FenceSinkFast: ring of formatted log records; oldest overwritten when full.
class FenceSinkFast {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// EpochLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemEpochLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveEpochLayout(ItemEpochLayout* items, size_t n, float avail, float gap = 2.0f) {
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

enum class LaneKind : uint16_t {
    Sleeping = 0,
    Ordered = 2,
    Culled = 3,
    Queued = 6,
    Ready = 4,
    Idle = 5,
    Resolved = 12,
    Predicted = 28,
    Occluded = 8,
    Acked = 9,
    Shared = 10,
    Static = 11,
    Open = 48,
    Closed = 13,
    Evicted = 29,
    Pending = 60,
    Ducked = 32,
    Authoritative = 68,
    Clean = 36,
    Streaming = 19,
    Sensor = 40,
    Dirty = 21,
    Kinematic = 22,
    None = 46,
    Faded = 96,
    Duplicate = 25,
    Resident = 26,
    Unique = 108,
    Late = 112,
    OneShot = 58,
    Corrected = 120,
    Stalled = 31,
    Muted = 33,
    Retired = 34,
    Lost = 136,
    Reliable = 70
};
inline const char* toString(LaneKind v) {
    switch (v) {
        case LaneKind::Sleeping: return "Sleeping";
        case LaneKind::Ordered: return "Ordered";
        case LaneKind::Culled: return "Culled";
        case LaneKind::Queued: return "Queued";
        case LaneKind::Ready: return "Ready";
        case LaneKind::Idle: return "Idle";
        case LaneKind::Resolved: return "Resolved";
        case LaneKind::Predicted: return "Predicted";
        case LaneKind::Occluded: return "Occluded";
        case LaneKind::Acked: return "Acked";
        case LaneKind::Shared: return "Shared";
        case LaneKind::Static: return "Static";
        case LaneKind::Open: return "Open";
        case LaneKind::Closed: return "Closed";
        case LaneKind::Evicted: return "Evicted";
        case LaneKind::Pending: return "Pending";
        case LaneKind::Ducked: return "Ducked";
        case LaneKind::Authoritative: return "Authoritative";
        case LaneKind::Clean: return "Clean";
        case LaneKind::Streaming: return "Streaming";
        case LaneKind::Sensor: return "Sensor";
        case LaneKind::Dirty: return "Dirty";
        case LaneKind::Kinematic: return "Kinematic";
        case LaneKind::None: return "None";
        case LaneKind::Faded: return "Faded";
        case LaneKind::Duplicate: return "Duplicate";
        case LaneKind::Resident: return "Resident";
        case LaneKind::Unique: return "Unique";
        case LaneKind::Late: return "Late";
        case LaneKind::OneShot: return "OneShot";
        case LaneKind::Corrected: return "Corrected";
        case LaneKind::Stalled: return "Stalled";
        case LaneKind::Muted: return "Muted";
        case LaneKind::Retired: return "Retired";
        case LaneKind::Lost: return "Lost";
        case LaneKind::Reliable: return "Reliable";
    }
    return "?";
}

// TicketDecoderShared: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct TicketDecoderShared {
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

// GlyphDecoderPacked: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct GlyphDecoderPacked {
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

// BucketDecoderShared: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct BucketDecoderShared {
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

// CursorTableEx: reflected CRC table for polynomial 0x4D823087.
static const uint32_t kCursorTableEx[256] = {
    0x00000000u, 0x1B7DC692u, 0x36FB8D24u, 0x2D864BB6u, 0x6DF71A48u, 0x768ADCDAu,
    0x5B0C976Cu, 0x407151FEu, 0x40EA559Fu, 0x5B97930Du, 0x7611D8BBu, 0x6D6C1E29u,
    0x2D1D4FD7u, 0x36608945u, 0x1BE6C2F3u, 0x009B0461u, 0x1AD0CA31u, 0x01AD0CA3u,
    0x2C2B4715u, 0x37568187u, 0x7727D079u, 0x6C5A16EBu, 0x41DC5D5Du, 0x5AA19BCFu,
    0x5A3A9FAEu, 0x4147593Cu, 0x6CC1128Au, 0x77BCD418u, 0x37CD85E6u, 0x2CB04374u,
    0x013608C2u, 0x1A4BCE50u, 0x35A19462u, 0x2EDC52F0u, 0x035A1946u, 0x1827DFD4u,
    0x58568E2Au, 0x432B48B8u, 0x6EAD030Eu, 0x75D0C59Cu, 0x754BC1FDu, 0x6E36076Fu,
    0x43B04CD9u, 0x58CD8A4Bu, 0x18BCDBB5u, 0x03C11D27u, 0x2E475691u, 0x353A9003u,
    0x2F715E53u, 0x340C98C1u, 0x198AD377u, 0x02F715E5u, 0x4286441Bu, 0x59FB8289u,
    0x747DC93Fu, 0x6F000FADu, 0x6F9B0BCCu, 0x74E6CD5Eu, 0x596086E8u, 0x421D407Au,
    0x026C1184u, 0x1911D716u, 0x34979CA0u, 0x2FEA5A32u, 0x6B4328C4u, 0x703EEE56u,
    0x5DB8A5E0u, 0x46C56372u, 0x06B4328Cu, 0x1DC9F41Eu, 0x304FBFA8u, 0x2B32793Au,
    0x2BA97D5Bu, 0x30D4BBC9u, 0x1D52F07Fu, 0x062F36EDu, 0x465E6713u, 0x5D23A181u,
    0x70A5EA37u, 0x6BD82CA5u, 0x7193E2F5u, 0x6AEE2467u, 0x47686FD1u, 0x5C15A943u,
    0x1C64F8BDu, 0x07193E2Fu, 0x2A9F7599u, 0x31E2B30Bu, 0x3179B76Au, 0x2A0471F8u,
    0x07823A4Eu, 0x1CFFFCDCu, 0x5C8EAD22u, 0x47F36BB0u, 0x6A752006u, 0x7108E694u,
    0x5EE2BCA6u, 0x459F7A34u, 0x68193182u, 0x7364F710u, 0x3315A6EEu, 0x2868607Cu,
    0x05EE2BCAu, 0x1E93ED58u, 0x1E08E939u, 0x05752FABu, 0x28F3641Du, 0x338EA28Fu,
    0x73FFF371u, 0x688235E3u, 0x45047E55u, 0x5E79B8C7u, 0x44327697u, 0x5F4FB005u,
    0x72C9FBB3u, 0x69B43D21u, 0x29C56CDFu, 0x32B8AA4Du, 0x1F3EE1FBu, 0x04432769u,
    0x04D82308u, 0x1FA5E59Au, 0x3223AE2Cu, 0x295E68BEu, 0x692F3940u, 0x7252FFD2u,
    0x5FD4B464u, 0x44A972F6u, 0x4D823087u, 0x56FFF615u, 0x7B79BDA3u, 0x60047B31u,
    0x20752ACFu, 0x3B08EC5Du, 0x168EA7EBu, 0x0DF36179u, 0x0D686518u, 0x1615A38Au,
    0x3B93E83Cu, 0x20EE2EAEu, 0x609F7F50u, 0x7BE2B9C2u, 0x5664F274u, 0x4D1934E6u,
    0x5752FAB6u, 0x4C2F3C24u, 0x61A97792u, 0x7AD4B100u, 0x3AA5E0FEu, 0x21D8266Cu,
    0x0C5E6DDAu, 0x1723AB48u, 0x17B8AF29u, 0x0CC569BBu, 0x2143220Du, 0x3A3EE49Fu,
    0x7A4FB561u, 0x613273F3u, 0x4CB43845u, 0x57C9FED7u, 0x7823A4E5u, 0x635E6277u,
    0x4ED829C1u, 0x55A5EF53u, 0x15D4BEADu, 0x0EA9783Fu, 0x232F3389u, 0x3852F51Bu,
    0x38C9F17Au, 0x23B437E8u, 0x0E327C5Eu, 0x154FBACCu, 0x553EEB32u, 0x4E432DA0u,
    0x63C56616u, 0x78B8A084u, 0x62F36ED4u, 0x798EA846u, 0x5408E3F0u, 0x4F752562u,
    0x0F04749Cu, 0x1479B20Eu, 0x39FFF9B8u, 0x22823F2Au, 0x22193B4Bu, 0x3964FDD9u,
    0x14E2B66Fu, 0x0F9F70FDu, 0x4FEE2103u, 0x5493E791u, 0x7915AC27u, 0x62686AB5u,
    0x26C11843u, 0x3DBCDED1u, 0x103A9567u, 0x0B4753F5u, 0x4B36020Bu, 0x504BC499u,
    0x7DCD8F2Fu, 0x66B049BDu, 0x662B4DDCu, 0x7D568B4Eu, 0x50D0C0F8u, 0x4BAD066Au,
    0x0BDC5794u, 0x10A19106u, 0x3D27DAB0u, 0x265A1C22u, 0x3C11D272u, 0x276C14E0u,
    0x0AEA5F56u, 0x119799C4u, 0x51E6C83Au, 0x4A9B0EA8u, 0x671D451Eu, 0x7C60838Cu,
    0x7CFB87EDu, 0x6786417Fu, 0x4A000AC9u, 0x517DCC5Bu, 0x110C9DA5u, 0x0A715B37u,
    0x27F71081u, 0x3C8AD613u, 0x13608C21u, 0x081D4AB3u, 0x259B0105u, 0x3EE6C797u,
    0x7E979669u, 0x65EA50FBu, 0x486C1B4Du, 0x5311DDDFu, 0x538AD9BEu, 0x48F71F2Cu,
    0x6571549Au, 0x7E0C9208u, 0x3E7DC3F6u, 0x25000564u, 0x08864ED2u, 0x13FB8840u,
    0x09B04610u, 0x12CD8082u, 0x3F4BCB34u, 0x24360DA6u, 0x64475C58u, 0x7F3A9ACAu,
    0x52BCD17Cu, 0x49C117EEu, 0x495A138Fu, 0x5227D51Du, 0x7FA19EABu, 0x64DC5839u,
    0x24AD09C7u, 0x3FD0CF55u, 0x125684E3u, 0x092B4271u,
};
inline uint32_t crcCursorTableEx(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCursorTableEx[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// RegionSinkLinear: ring of formatted log records; oldest overwritten when full.
class RegionSinkLinear {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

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

inline uint32_t hashBoneMix(const void* data, size_t n, uint32_t seed = 0x34F68809u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD084CD2Fu; k = (k << 11) | (k >> 21); k *= 0x1ECCB67Fu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x617DCD2Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD084CD2Fu; t = (t << 11) | (t >> 21); t *= 0x1ECCB67Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// IslandDecoderLinear: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct IslandDecoderLinear {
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

enum class EntryStateLite : uint16_t {
    Faded = 0,
    Kinematic = 1,
    Visible = 4,
    Dirty = 12,
    Authoritative = 5,
    Open = 20,
    Active = 6,
    Ready = 28,
    Streaming = 32,
    Closed = 18,
    Muted = 40,
    Shared = 11,
    Trigger = 24,
    Evicted = 52,
    Clean = 29,
    Pending = 15,
    OneShot = 16,
    Sleeping = 34,
    Late = 72,
    Static = 76
};
inline const char* toString(EntryStateLite v) {
    switch (v) {
        case EntryStateLite::Faded: return "Faded";
        case EntryStateLite::Kinematic: return "Kinematic";
        case EntryStateLite::Visible: return "Visible";
        case EntryStateLite::Dirty: return "Dirty";
        case EntryStateLite::Authoritative: return "Authoritative";
        case EntryStateLite::Open: return "Open";
        case EntryStateLite::Active: return "Active";
        case EntryStateLite::Ready: return "Ready";
        case EntryStateLite::Streaming: return "Streaming";
        case EntryStateLite::Closed: return "Closed";
        case EntryStateLite::Muted: return "Muted";
        case EntryStateLite::Shared: return "Shared";
        case EntryStateLite::Trigger: return "Trigger";
        case EntryStateLite::Evicted: return "Evicted";
        case EntryStateLite::Clean: return "Clean";
        case EntryStateLite::Pending: return "Pending";
        case EntryStateLite::OneShot: return "OneShot";
        case EntryStateLite::Sleeping: return "Sleeping";
        case EntryStateLite::Late: return "Late";
        case EntryStateLite::Static: return "Static";
    }
    return "?";
}

} // namespace ath::ui
