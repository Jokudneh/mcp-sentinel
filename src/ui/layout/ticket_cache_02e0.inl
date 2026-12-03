// src/ui/layout/ticket_cache_02e0.inl
// ath engine 41.30-beta -- ui/layout
#include <atomic>
#include <utility>
#include <cstdint>
#include <vector>
#include <cstddef>
#include <cstdlib>

namespace ath::ui {

static constexpr const char* kBuild_02e0 = "41.30-beta";

// InputDecoderDense: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct InputDecoderDense {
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

inline uint32_t hashGlyphMixDense(const void* data, size_t n, uint32_t seed = 0x5F25E80Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF3ADABF3u; k = (k << 15) | (k >> 17); k *= 0x17E4D3A7u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x5B1945DCu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF3ADABF3u; t = (t << 15) | (t >> 17); t *= 0x17E4D3A7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// AnchorSinkPacked: ring of formatted log records; oldest overwritten when full.
class AnchorSinkPacked {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ContactDecoderShared: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ContactDecoderShared {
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

// SocketDecoderLocal: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct SocketDecoderLocal {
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

enum class PacketState : uint16_t {
    Lost = 0,
    Clean = 1,
    Draining = 2,
    Stalled = 3,
    Open = 4,
    Ready = 5,
    Resident = 24,
    Corrected = 7,
    Sleeping = 16,
    Trigger = 18,
    Reliable = 10,
    Closed = 11,
    Queued = 48,
    None = 52,
    Dynamic = 14,
    Sensor = 15,
    Pending = 32,
    Faded = 68,
    Retired = 36,
    Ordered = 19,
    Visible = 20,
    Streaming = 84,
    Active = 44,
    Staged = 46,
    OneShot = 96,
    Ducked = 25,
    Resolved = 26,
    Dirty = 54,
    Static = 28,
    Occluded = 58,
    Looping = 30,
    Evicted = 31,
    Interpolated = 128,
    Muted = 66,
    Authoritative = 69,
    Culled = 35,
    Kinematic = 72,
    Awake = 74,
    Locked = 152,
    Idle = 78
};
inline const char* toString(PacketState v) {
    switch (v) {
        case PacketState::Lost: return "Lost";
        case PacketState::Clean: return "Clean";
        case PacketState::Draining: return "Draining";
        case PacketState::Stalled: return "Stalled";
        case PacketState::Open: return "Open";
        case PacketState::Ready: return "Ready";
        case PacketState::Resident: return "Resident";
        case PacketState::Corrected: return "Corrected";
        case PacketState::Sleeping: return "Sleeping";
        case PacketState::Trigger: return "Trigger";
        case PacketState::Reliable: return "Reliable";
        case PacketState::Closed: return "Closed";
        case PacketState::Queued: return "Queued";
        case PacketState::None: return "None";
        case PacketState::Dynamic: return "Dynamic";
        case PacketState::Sensor: return "Sensor";
        case PacketState::Pending: return "Pending";
        case PacketState::Faded: return "Faded";
        case PacketState::Retired: return "Retired";
        case PacketState::Ordered: return "Ordered";
        case PacketState::Visible: return "Visible";
        case PacketState::Streaming: return "Streaming";
        case PacketState::Active: return "Active";
        case PacketState::Staged: return "Staged";
        case PacketState::OneShot: return "OneShot";
        case PacketState::Ducked: return "Ducked";
        case PacketState::Resolved: return "Resolved";
        case PacketState::Dirty: return "Dirty";
        case PacketState::Static: return "Static";
        case PacketState::Occluded: return "Occluded";
        case PacketState::Looping: return "Looping";
        case PacketState::Evicted: return "Evicted";
        case PacketState::Interpolated: return "Interpolated";
        case PacketState::Muted: return "Muted";
        case PacketState::Authoritative: return "Authoritative";
        case PacketState::Culled: return "Culled";
        case PacketState::Kinematic: return "Kinematic";
        case PacketState::Awake: return "Awake";
        case PacketState::Locked: return "Locked";
        case PacketState::Idle: return "Idle";
    }
    return "?";
}

enum class RegionKind : uint16_t {
    Sleeping = 0,
    Queued = 4,
    Pending = 2,
    OneShot = 6,
    None = 5,
    Lost = 7,
    Acked = 8,
    Open = 9,
    Shared = 10,
    Muted = 11,
    Dirty = 12,
    Draining = 44,
    Retired = 13,
    Interpolated = 26,
    Streaming = 14,
    Resident = 30,
    Awake = 16,
    Ordered = 34,
    Predicted = 18,
    Active = 19,
    Unique = 20,
    Ducked = 21,
    Duplicate = 88,
    Evicted = 46,
    Corrected = 24,
    Staged = 100,
    Reliable = 27,
    Idle = 108,
    Dynamic = 28,
    Sequenced = 116,
    Unreliable = 120
};
inline const char* toString(RegionKind v) {
    switch (v) {
        case RegionKind::Sleeping: return "Sleeping";
        case RegionKind::Queued: return "Queued";
        case RegionKind::Pending: return "Pending";
        case RegionKind::OneShot: return "OneShot";
        case RegionKind::None: return "None";
        case RegionKind::Lost: return "Lost";
        case RegionKind::Acked: return "Acked";
        case RegionKind::Open: return "Open";
        case RegionKind::Shared: return "Shared";
        case RegionKind::Muted: return "Muted";
        case RegionKind::Dirty: return "Dirty";
        case RegionKind::Draining: return "Draining";
        case RegionKind::Retired: return "Retired";
        case RegionKind::Interpolated: return "Interpolated";
        case RegionKind::Streaming: return "Streaming";
        case RegionKind::Resident: return "Resident";
        case RegionKind::Awake: return "Awake";
        case RegionKind::Ordered: return "Ordered";
        case RegionKind::Predicted: return "Predicted";
        case RegionKind::Active: return "Active";
        case RegionKind::Unique: return "Unique";
        case RegionKind::Ducked: return "Ducked";
        case RegionKind::Duplicate: return "Duplicate";
        case RegionKind::Evicted: return "Evicted";
        case RegionKind::Corrected: return "Corrected";
        case RegionKind::Staged: return "Staged";
        case RegionKind::Reliable: return "Reliable";
        case RegionKind::Idle: return "Idle";
        case RegionKind::Dynamic: return "Dynamic";
        case RegionKind::Sequenced: return "Sequenced";
        case RegionKind::Unreliable: return "Unreliable";
    }
    return "?";
}

// EntryDecoderShared: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct EntryDecoderShared {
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

// EpochVec: 3-component vector helpers.
struct EpochVec { float x, y, z; };
inline EpochVec operator+(EpochVec a, EpochVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EpochVec operator-(EpochVec a, EpochVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EpochVec operator*(EpochVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EpochVec a, EpochVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EpochVec cross(EpochVec a, EpochVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EpochVec a) { return std::sqrt(dot(a, a)); }
inline EpochVec normalize(EpochVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : EpochVec{0, 0, 0}; }
inline EpochVec lerp(EpochVec a, EpochVec b, float t) { return a + (b - a) * t; }

// ChannelVec: 3-component vector helpers.
struct ChannelVec { float x, y, z; };
inline ChannelVec operator+(ChannelVec a, ChannelVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVec operator-(ChannelVec a, ChannelVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVec operator*(ChannelVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVec a, ChannelVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVec cross(ChannelVec a, ChannelVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVec a) { return std::sqrt(dot(a, a)); }
inline ChannelVec normalize(ChannelVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ChannelVec{0, 0, 0}; }
inline ChannelVec lerp(ChannelVec a, ChannelVec b, float t) { return a + (b - a) * t; }

// HandleLayoutSparse: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemHandleLayoutSparse { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveHandleLayoutSparse(ItemHandleLayoutSparse* items, size_t n, float avail, float gap = 0.0f) {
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

enum class VoiceStateSparse : uint16_t {
    Sequenced = 0,
    OneShot = 4,
    Stalled = 5,
    Evicted = 3,
    Kinematic = 6,
    Open = 7,
    Queued = 8,
    Awake = 14,
    Resident = 9,
    Unreliable = 36,
    Static = 10,
    Faded = 11,
    Retired = 48,
    Ordered = 13,
    Culled = 15,
    Staged = 30,
    Clean = 32,
    Visible = 34,
    Authoritative = 37,
    Reliable = 19
};
inline const char* toString(VoiceStateSparse v) {
    switch (v) {
        case VoiceStateSparse::Sequenced: return "Sequenced";
        case VoiceStateSparse::OneShot: return "OneShot";
        case VoiceStateSparse::Stalled: return "Stalled";
        case VoiceStateSparse::Evicted: return "Evicted";
        case VoiceStateSparse::Kinematic: return "Kinematic";
        case VoiceStateSparse::Open: return "Open";
        case VoiceStateSparse::Queued: return "Queued";
        case VoiceStateSparse::Awake: return "Awake";
        case VoiceStateSparse::Resident: return "Resident";
        case VoiceStateSparse::Unreliable: return "Unreliable";
        case VoiceStateSparse::Static: return "Static";
        case VoiceStateSparse::Faded: return "Faded";
        case VoiceStateSparse::Retired: return "Retired";
        case VoiceStateSparse::Ordered: return "Ordered";
        case VoiceStateSparse::Culled: return "Culled";
        case VoiceStateSparse::Staged: return "Staged";
        case VoiceStateSparse::Clean: return "Clean";
        case VoiceStateSparse::Visible: return "Visible";
        case VoiceStateSparse::Authoritative: return "Authoritative";
        case VoiceStateSparse::Reliable: return "Reliable";
    }
    return "?";
}

// TokenTableEx: reflected CRC table for polynomial 0xE32B2FA3.
static const uint32_t kTokenTableEx[256] = {
    0x00000000u, 0xF336024Cu, 0x203A5BDFu, 0xD30C5993u, 0x4074B7BEu, 0xB342B5F2u,
    0x604EEC61u, 0x9378EE2Du, 0x80E96F7Cu, 0x73DF6D30u, 0xA0D334A3u, 0x53E536EFu,
    0xC09DD8C2u, 0x33ABDA8Eu, 0xE0A7831Du, 0x13918151u, 0xC78481BFu, 0x34B283F3u,
    0xE7BEDA60u, 0x1488D82Cu, 0x87F03601u, 0x74C6344Du, 0xA7CA6DDEu, 0x54FC6F92u,
    0x476DEEC3u, 0xB45BEC8Fu, 0x6757B51Cu, 0x9461B750u, 0x0719597Du, 0xF42F5B31u,
    0x272302A2u, 0xD41500EEu, 0x495F5C39u, 0xBA695E75u, 0x696507E6u, 0x9A5305AAu,
    0x092BEB87u, 0xFA1DE9CBu, 0x2911B058u, 0xDA27B214u, 0xC9B63345u, 0x3A803109u,
    0xE98C689Au, 0x1ABA6AD6u, 0x89C284FBu, 0x7AF486B7u, 0xA9F8DF24u, 0x5ACEDD68u,
    0x8EDBDD86u, 0x7DEDDFCAu, 0xAEE18659u, 0x5DD78415u, 0xCEAF6A38u, 0x3D996874u,
    0xEE9531E7u, 0x1DA333ABu, 0x0E32B2FAu, 0xFD04B0B6u, 0x2E08E925u, 0xDD3EEB69u,
    0x4E460544u, 0xBD700708u, 0x6E7C5E9Bu, 0x9D4A5CD7u, 0x92BEB872u, 0x6188BA3Eu,
    0xB284E3ADu, 0x41B2E1E1u, 0xD2CA0FCCu, 0x21FC0D80u, 0xF2F05413u, 0x01C6565Fu,
    0x1257D70Eu, 0xE161D542u, 0x326D8CD1u, 0xC15B8E9Du, 0x522360B0u, 0xA11562FCu,
    0x72193B6Fu, 0x812F3923u, 0x553A39CDu, 0xA60C3B81u, 0x75006212u, 0x8636605Eu,
    0x154E8E73u, 0xE6788C3Fu, 0x3574D5ACu, 0xC642D7E0u, 0xD5D356B1u, 0x26E554FDu,
    0xF5E90D6Eu, 0x06DF0F22u, 0x95A7E10Fu, 0x6691E343u, 0xB59DBAD0u, 0x46ABB89Cu,
    0xDBE1E44Bu, 0x28D7E607u, 0xFBDBBF94u, 0x08EDBDD8u, 0x9B9553F5u, 0x68A351B9u,
    0xBBAF082Au, 0x48990A66u, 0x5B088B37u, 0xA83E897Bu, 0x7B32D0E8u, 0x8804D2A4u,
    0x1B7C3C89u, 0xE84A3EC5u, 0x3B466756u, 0xC870651Au, 0x1C6565F4u, 0xEF5367B8u,
    0x3C5F3E2Bu, 0xCF693C67u, 0x5C11D24Au, 0xAF27D006u, 0x7C2B8995u, 0x8F1D8BD9u,
    0x9C8C0A88u, 0x6FBA08C4u, 0xBCB65157u, 0x4F80531Bu, 0xDCF8BD36u, 0x2FCEBF7Au,
    0xFCC2E6E9u, 0x0FF4E4A5u, 0xE32B2FA3u, 0x101D2DEFu, 0xC311747Cu, 0x30277630u,
    0xA35F981Du, 0x50699A51u, 0x8365C3C2u, 0x7053C18Eu, 0x63C240DFu, 0x90F44293u,
    0x43F81B00u, 0xB0CE194Cu, 0x23B6F761u, 0xD080F52Du, 0x038CACBEu, 0xF0BAAEF2u,
    0x24AFAE1Cu, 0xD799AC50u, 0x0495F5C3u, 0xF7A3F78Fu, 0x64DB19A2u, 0x97ED1BEEu,
    0x44E1427Du, 0xB7D74031u, 0xA446C160u, 0x5770C32Cu, 0x847C9ABFu, 0x774A98F3u,
    0xE43276DEu, 0x17047492u, 0xC4082D01u, 0x373E2F4Du, 0xAA74739Au, 0x594271D6u,
    0x8A4E2845u, 0x79782A09u, 0xEA00C424u, 0x1936C668u, 0xCA3A9FFBu, 0x390C9DB7u,
    0x2A9D1CE6u, 0xD9AB1EAAu, 0x0AA74739u, 0xF9914575u, 0x6AE9AB58u, 0x99DFA914u,
    0x4AD3F087u, 0xB9E5F2CBu, 0x6DF0F225u, 0x9EC6F069u, 0x4DCAA9FAu, 0xBEFCABB6u,
    0x2D84459Bu, 0xDEB247D7u, 0x0DBE1E44u, 0xFE881C08u, 0xED199D59u, 0x1E2F9F15u,
    0xCD23C686u, 0x3E15C4CAu, 0xAD6D2AE7u, 0x5E5B28ABu, 0x8D577138u, 0x7E617374u,
    0x719597D1u, 0x82A3959Du, 0x51AFCC0Eu, 0xA299CE42u, 0x31E1206Fu, 0xC2D72223u,
    0x11DB7BB0u, 0xE2ED79FCu, 0xF17CF8ADu, 0x024AFAE1u, 0xD146A372u, 0x2270A13Eu,
    0xB1084F13u, 0x423E4D5Fu, 0x913214CCu, 0x62041680u, 0xB611166Eu, 0x45271422u,
    0x962B4DB1u, 0x651D4FFDu, 0xF665A1D0u, 0x0553A39Cu, 0xD65FFA0Fu, 0x2569F843u,
    0x36F87912u, 0xC5CE7B5Eu, 0x16C222CDu, 0xE5F42081u, 0x768CCEACu, 0x85BACCE0u,
    0x56B69573u, 0xA580973Fu, 0x38CACBE8u, 0xCBFCC9A4u, 0x18F09037u, 0xEBC6927Bu,
    0x78BE7C56u, 0x8B887E1Au, 0x58842789u, 0xABB225C5u, 0xB823A494u, 0x4B15A6D8u,
    0x9819FF4Bu, 0x6B2FFD07u, 0xF857132Au, 0x0B611166u, 0xD86D48F5u, 0x2B5B4AB9u,
    0xFF4E4A57u, 0x0C78481Bu, 0xDF741188u, 0x2C4213C4u, 0xBF3AFDE9u, 0x4C0CFFA5u,
    0x9F00A636u, 0x6C36A47Au, 0x7FA7252Bu, 0x8C912767u, 0x5F9D7EF4u, 0xACAB7CB8u,
    0x3FD39295u, 0xCCE590D9u, 0x1FE9C94Au, 0xECDFCB06u,
};
inline uint32_t crcTokenTableEx(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTokenTableEx[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TicketLayoutMt: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemTicketLayoutMt { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveTicketLayoutMt(ItemTicketLayoutMt* items, size_t n, float avail, float gap = 0.0f) {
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

// CursorDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct CursorDecoder {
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

// CellDecoderLite: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct CellDecoderLite {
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

// TileDecoderShared: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct TileDecoderShared {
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

// RegionLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemRegionLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveRegionLayout(ItemRegionLayout* items, size_t n, float avail, float gap = 8.0f) {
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

// LaneDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct LaneDecoder {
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

// InputLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemInputLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveInputLayout(ItemInputLayout* items, size_t n, float avail, float gap = 4.0f) {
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

// FenceDecoderShared: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct FenceDecoderShared {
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

} // namespace ath::ui
