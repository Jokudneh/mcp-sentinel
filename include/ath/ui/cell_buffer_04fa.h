// include/ath/ui/cell_buffer_04fa.h
// ath engine 41.30-beta -- ui/ui
#pragma once
#include <algorithm>
#include <mutex>
#include <cstring>
#include <array>
#include <new>
#include <atomic>
#include <vector>
#include <cstdint>
#include <utility>

namespace ath::ui {

static constexpr const char* kBuild_04fa = "41.30-beta";

enum class LaneModeShared : uint16_t {
    Ordered = 0,
    Resolved = 1,
    None = 2,
    Unreliable = 3,
    Lost = 8,
    Acked = 10,
    Reliable = 6,
    Clean = 28,
    Occluded = 9,
    Looping = 11,
    Staged = 20,
    Queued = 22,
    Ducked = 24,
    Static = 13,
    Faded = 29,
    Trigger = 15,
    Sensor = 16,
    Stalled = 17,
    Unique = 72,
    Resident = 38,
    Muted = 80,
    Interpolated = 84,
    Open = 88,
    Predicted = 92,
    Dynamic = 25,
    Duplicate = 50,
    Late = 104,
    Closed = 27,
    Idle = 30,
    Culled = 31,
    Authoritative = 32,
    Draining = 124,
    Streaming = 33,
    Evicted = 132,
    Visible = 34
};
inline const char* toString(LaneModeShared v) {
    switch (v) {
        case LaneModeShared::Ordered: return "Ordered";
        case LaneModeShared::Resolved: return "Resolved";
        case LaneModeShared::None: return "None";
        case LaneModeShared::Unreliable: return "Unreliable";
        case LaneModeShared::Lost: return "Lost";
        case LaneModeShared::Acked: return "Acked";
        case LaneModeShared::Reliable: return "Reliable";
        case LaneModeShared::Clean: return "Clean";
        case LaneModeShared::Occluded: return "Occluded";
        case LaneModeShared::Looping: return "Looping";
        case LaneModeShared::Staged: return "Staged";
        case LaneModeShared::Queued: return "Queued";
        case LaneModeShared::Ducked: return "Ducked";
        case LaneModeShared::Static: return "Static";
        case LaneModeShared::Faded: return "Faded";
        case LaneModeShared::Trigger: return "Trigger";
        case LaneModeShared::Sensor: return "Sensor";
        case LaneModeShared::Stalled: return "Stalled";
        case LaneModeShared::Unique: return "Unique";
        case LaneModeShared::Resident: return "Resident";
        case LaneModeShared::Muted: return "Muted";
        case LaneModeShared::Interpolated: return "Interpolated";
        case LaneModeShared::Open: return "Open";
        case LaneModeShared::Predicted: return "Predicted";
        case LaneModeShared::Dynamic: return "Dynamic";
        case LaneModeShared::Duplicate: return "Duplicate";
        case LaneModeShared::Late: return "Late";
        case LaneModeShared::Closed: return "Closed";
        case LaneModeShared::Idle: return "Idle";
        case LaneModeShared::Culled: return "Culled";
        case LaneModeShared::Authoritative: return "Authoritative";
        case LaneModeShared::Draining: return "Draining";
        case LaneModeShared::Streaming: return "Streaming";
        case LaneModeShared::Evicted: return "Evicted";
        case LaneModeShared::Visible: return "Visible";
    }
    return "?";
}

// SpanDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct SpanDecoder {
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

enum class VoiceMode : uint16_t {
    Acked = 0,
    Culled = 4,
    Predicted = 2,
    Late = 3,
    Unreliable = 5,
    Duplicate = 10,
    Streaming = 24,
    Resolved = 7,
    Static = 8,
    Interpolated = 9,
    Ready = 11,
    Closed = 22,
    Occluded = 25,
    Authoritative = 52,
    Draining = 14,
    Locked = 15,
    Visible = 16,
    Idle = 34,
    Evicted = 18,
    Sequenced = 19,
    Awake = 40,
    Reliable = 84,
    Lost = 44,
    Ducked = 23,
    Ordered = 96,
    Corrected = 26,
    Resident = 27,
    Active = 108
};
inline const char* toString(VoiceMode v) {
    switch (v) {
        case VoiceMode::Acked: return "Acked";
        case VoiceMode::Culled: return "Culled";
        case VoiceMode::Predicted: return "Predicted";
        case VoiceMode::Late: return "Late";
        case VoiceMode::Unreliable: return "Unreliable";
        case VoiceMode::Duplicate: return "Duplicate";
        case VoiceMode::Streaming: return "Streaming";
        case VoiceMode::Resolved: return "Resolved";
        case VoiceMode::Static: return "Static";
        case VoiceMode::Interpolated: return "Interpolated";
        case VoiceMode::Ready: return "Ready";
        case VoiceMode::Closed: return "Closed";
        case VoiceMode::Occluded: return "Occluded";
        case VoiceMode::Authoritative: return "Authoritative";
        case VoiceMode::Draining: return "Draining";
        case VoiceMode::Locked: return "Locked";
        case VoiceMode::Visible: return "Visible";
        case VoiceMode::Idle: return "Idle";
        case VoiceMode::Evicted: return "Evicted";
        case VoiceMode::Sequenced: return "Sequenced";
        case VoiceMode::Awake: return "Awake";
        case VoiceMode::Reliable: return "Reliable";
        case VoiceMode::Lost: return "Lost";
        case VoiceMode::Ducked: return "Ducked";
        case VoiceMode::Ordered: return "Ordered";
        case VoiceMode::Corrected: return "Corrected";
        case VoiceMode::Resident: return "Resident";
        case VoiceMode::Active: return "Active";
    }
    return "?";
}

// EpochTableLocal: reflected CRC table for polynomial 0x4FE99EFB.
static const uint32_t kEpochTableLocal[256] = {
    0x00000000u, 0x7EB9DA91u, 0x62A088D5u, 0x1C195244u, 0x5A922C5Du, 0x242BF6CCu,
    0x3832A488u, 0x468B7E19u, 0x2AF7654Du, 0x544EBFDCu, 0x4857ED98u, 0x36EE3709u,
    0x70654910u, 0x0EDC9381u, 0x12C5C1C5u, 0x6C7C1B54u, 0x55EECA9Au, 0x2B57100Bu,
    0x374E424Fu, 0x49F798DEu, 0x0F7CE6C7u, 0x71C53C56u, 0x6DDC6E12u, 0x1365B483u,
    0x7F19AFD7u, 0x01A07546u, 0x1DB92702u, 0x6300FD93u, 0x258B838Au, 0x5B32591Bu,
    0x472B0B5Fu, 0x3992D1CEu, 0x340EA8C3u, 0x4AB77252u, 0x56AE2016u, 0x2817FA87u,
    0x6E9C849Eu, 0x10255E0Fu, 0x0C3C0C4Bu, 0x7285D6DAu, 0x1EF9CD8Eu, 0x6040171Fu,
    0x7C59455Bu, 0x02E09FCAu, 0x446BE1D3u, 0x3AD23B42u, 0x26CB6906u, 0x5872B397u,
    0x61E06259u, 0x1F59B8C8u, 0x0340EA8Cu, 0x7DF9301Du, 0x3B724E04u, 0x45CB9495u,
    0x59D2C6D1u, 0x276B1C40u, 0x4B170714u, 0x35AEDD85u, 0x29B78FC1u, 0x570E5550u,
    0x11852B49u, 0x6F3CF1D8u, 0x7325A39Cu, 0x0D9C790Du, 0x681D5186u, 0x16A48B17u,
    0x0ABDD953u, 0x740403C2u, 0x328F7DDBu, 0x4C36A74Au, 0x502FF50Eu, 0x2E962F9Fu,
    0x42EA34CBu, 0x3C53EE5Au, 0x204ABC1Eu, 0x5EF3668Fu, 0x18781896u, 0x66C1C207u,
    0x7AD89043u, 0x04614AD2u, 0x3DF39B1Cu, 0x434A418Du, 0x5F5313C9u, 0x21EAC958u,
    0x6761B741u, 0x19D86DD0u, 0x05C13F94u, 0x7B78E505u, 0x1704FE51u, 0x69BD24C0u,
    0x75A47684u, 0x0B1DAC15u, 0x4D96D20Cu, 0x332F089Du, 0x2F365AD9u, 0x518F8048u,
    0x5C13F945u, 0x22AA23D4u, 0x3EB37190u, 0x400AAB01u, 0x0681D518u, 0x78380F89u,
    0x64215DCDu, 0x1A98875Cu, 0x76E49C08u, 0x085D4699u, 0x144414DDu, 0x6AFDCE4Cu,
    0x2C76B055u, 0x52CF6AC4u, 0x4ED63880u, 0x306FE211u, 0x09FD33DFu, 0x7744E94Eu,
    0x6B5DBB0Au, 0x15E4619Bu, 0x536F1F82u, 0x2DD6C513u, 0x31CF9757u, 0x4F764DC6u,
    0x230A5692u, 0x5DB38C03u, 0x41AADE47u, 0x3F1304D6u, 0x79987ACFu, 0x0721A05Eu,
    0x1B38F21Au, 0x6581288Bu, 0x4FE99EFBu, 0x3150446Au, 0x2D49162Eu, 0x53F0CCBFu,
    0x157BB2A6u, 0x6BC26837u, 0x77DB3A73u, 0x0962E0E2u, 0x651EFBB6u, 0x1BA72127u,
    0x07BE7363u, 0x7907A9F2u, 0x3F8CD7EBu, 0x41350D7Au, 0x5D2C5F3Eu, 0x239585AFu,
    0x1A075461u, 0x64BE8EF0u, 0x78A7DCB4u, 0x061E0625u, 0x4095783Cu, 0x3E2CA2ADu,
    0x2235F0E9u, 0x5C8C2A78u, 0x30F0312Cu, 0x4E49EBBDu, 0x5250B9F9u, 0x2CE96368u,
    0x6A621D71u, 0x14DBC7E0u, 0x08C295A4u, 0x767B4F35u, 0x7BE73638u, 0x055EECA9u,
    0x1947BEEDu, 0x67FE647Cu, 0x21751A65u, 0x5FCCC0F4u, 0x43D592B0u, 0x3D6C4821u,
    0x51105375u, 0x2FA989E4u, 0x33B0DBA0u, 0x4D090131u, 0x0B827F28u, 0x753BA5B9u,
    0x6922F7FDu, 0x179B2D6Cu, 0x2E09FCA2u, 0x50B02633u, 0x4CA97477u, 0x3210AEE6u,
    0x749BD0FFu, 0x0A220A6Eu, 0x163B582Au, 0x688282BBu, 0x04FE99EFu, 0x7A47437Eu,
    0x665E113Au, 0x18E7CBABu, 0x5E6CB5B2u, 0x20D56F23u, 0x3CCC3D67u, 0x4275E7F6u,
    0x27F4CF7Du, 0x594D15ECu, 0x455447A8u, 0x3BED9D39u, 0x7D66E320u, 0x03DF39B1u,
    0x1FC66BF5u, 0x617FB164u, 0x0D03AA30u, 0x73BA70A1u, 0x6FA322E5u, 0x111AF874u,
    0x5791866Du, 0x29285CFCu, 0x35310EB8u, 0x4B88D429u, 0x721A05E7u, 0x0CA3DF76u,
    0x10BA8D32u, 0x6E0357A3u, 0x288829BAu, 0x5631F32Bu, 0x4A28A16Fu, 0x34917BFEu,
    0x58ED60AAu, 0x2654BA3Bu, 0x3A4DE87Fu, 0x44F432EEu, 0x027F4CF7u, 0x7CC69666u,
    0x60DFC422u, 0x1E661EB3u, 0x13FA67BEu, 0x6D43BD2Fu, 0x715AEF6Bu, 0x0FE335FAu,
    0x49684BE3u, 0x37D19172u, 0x2BC8C336u, 0x557119A7u, 0x390D02F3u, 0x47B4D862u,
    0x5BAD8A26u, 0x251450B7u, 0x639F2EAEu, 0x1D26F43Fu, 0x013FA67Bu, 0x7F867CEAu,
    0x4614AD24u, 0x38AD77B5u, 0x24B425F1u, 0x5A0DFF60u, 0x1C868179u, 0x623F5BE8u,
    0x7E2609ACu, 0x009FD33Du, 0x6CE3C869u, 0x125A12F8u, 0x0E4340BCu, 0x70FA9A2Du,
    0x3671E434u, 0x48C83EA5u, 0x54D16CE1u, 0x2A68B670u,
};
inline uint32_t crcEpochTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEpochTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ChunkDecoderOrdered: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ChunkDecoderOrdered {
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

// RegionSinkLite: ring of formatted log records; oldest overwritten when full.
class RegionSinkLite {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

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

// ReplicaLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemReplicaLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveReplicaLayout(ItemReplicaLayout* items, size_t n, float avail, float gap = 2.0f) {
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
