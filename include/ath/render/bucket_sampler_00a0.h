// include/ath/render/bucket_sampler_00a0.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <new>
#include <condition_variable>
#include <algorithm>
#include <cstdlib>
#include <vector>
#include <cstring>
#include <atomic>
#include <cmath>
#include <array>
#include <thread>

namespace ath::render {

static constexpr const char* kBuild_00a0 = "41.30-beta";

inline uint32_t hashBatchMixStable(const void* data, size_t n, uint32_t seed = 0x41FCEC95u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x1D718CC7u; k = (k << 16) | (k >> 16); k *= 0x84EF3BE3u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xAA1BDFE5u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x1D718CC7u; t = (t << 16) | (t >> 16); t *= 0x84EF3BE3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class ProbeKindShared : uint16_t {
    Retired = 0,
    Resident = 4,
    Predicted = 2,
    Locked = 12,
    Ready = 8,
    Authoritative = 10,
    Visible = 24,
    Occluded = 14,
    Acked = 9,
    Streaming = 36,
    Evicted = 20,
    Corrected = 22,
    Sleeping = 13,
    Dirty = 26,
    Resolved = 15,
    Lost = 30,
    Draining = 16,
    Static = 34,
    Muted = 72,
    Faded = 19,
    Dynamic = 21,
    Staged = 84,
    Interpolated = 88,
    Clean = 92,
    Sequenced = 96,
    Ordered = 25,
    Open = 27,
    Late = 28,
    Duplicate = 112
};
inline const char* toString(ProbeKindShared v) {
    switch (v) {
        case ProbeKindShared::Retired: return "Retired";
        case ProbeKindShared::Resident: return "Resident";
        case ProbeKindShared::Predicted: return "Predicted";
        case ProbeKindShared::Locked: return "Locked";
        case ProbeKindShared::Ready: return "Ready";
        case ProbeKindShared::Authoritative: return "Authoritative";
        case ProbeKindShared::Visible: return "Visible";
        case ProbeKindShared::Occluded: return "Occluded";
        case ProbeKindShared::Acked: return "Acked";
        case ProbeKindShared::Streaming: return "Streaming";
        case ProbeKindShared::Evicted: return "Evicted";
        case ProbeKindShared::Corrected: return "Corrected";
        case ProbeKindShared::Sleeping: return "Sleeping";
        case ProbeKindShared::Dirty: return "Dirty";
        case ProbeKindShared::Resolved: return "Resolved";
        case ProbeKindShared::Lost: return "Lost";
        case ProbeKindShared::Draining: return "Draining";
        case ProbeKindShared::Static: return "Static";
        case ProbeKindShared::Muted: return "Muted";
        case ProbeKindShared::Faded: return "Faded";
        case ProbeKindShared::Dynamic: return "Dynamic";
        case ProbeKindShared::Staged: return "Staged";
        case ProbeKindShared::Interpolated: return "Interpolated";
        case ProbeKindShared::Clean: return "Clean";
        case ProbeKindShared::Sequenced: return "Sequenced";
        case ProbeKindShared::Ordered: return "Ordered";
        case ProbeKindShared::Open: return "Open";
        case ProbeKindShared::Late: return "Late";
        case ProbeKindShared::Duplicate: return "Duplicate";
    }
    return "?";
}

// FenceVec: 3-component vector helpers.
struct FenceVec { float x, y, z; };
inline FenceVec operator+(FenceVec a, FenceVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FenceVec operator-(FenceVec a, FenceVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FenceVec operator*(FenceVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FenceVec a, FenceVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FenceVec cross(FenceVec a, FenceVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FenceVec a) { return std::sqrt(dot(a, a)); }
inline FenceVec normalize(FenceVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : FenceVec{0, 0, 0}; }
inline FenceVec lerp(FenceVec a, FenceVec b, float t) { return a + (b - a) * t; }

enum class SocketKind : uint16_t {
    Faded = 0,
    Unique = 4,
    Awake = 8,
    Culled = 3,
    Muted = 5,
    Unreliable = 10,
    Clean = 24,
    Occluded = 7,
    Locked = 16,
    Authoritative = 9,
    Active = 11,
    Streaming = 22,
    Shared = 25,
    Closed = 13,
    Draining = 28,
    Queued = 15,
    Pending = 32,
    Sleeping = 34,
    Idle = 18,
    Ducked = 19,
    Corrected = 20,
    Acked = 84
};
inline const char* toString(SocketKind v) {
    switch (v) {
        case SocketKind::Faded: return "Faded";
        case SocketKind::Unique: return "Unique";
        case SocketKind::Awake: return "Awake";
        case SocketKind::Culled: return "Culled";
        case SocketKind::Muted: return "Muted";
        case SocketKind::Unreliable: return "Unreliable";
        case SocketKind::Clean: return "Clean";
        case SocketKind::Occluded: return "Occluded";
        case SocketKind::Locked: return "Locked";
        case SocketKind::Authoritative: return "Authoritative";
        case SocketKind::Active: return "Active";
        case SocketKind::Streaming: return "Streaming";
        case SocketKind::Shared: return "Shared";
        case SocketKind::Closed: return "Closed";
        case SocketKind::Draining: return "Draining";
        case SocketKind::Queued: return "Queued";
        case SocketKind::Pending: return "Pending";
        case SocketKind::Sleeping: return "Sleeping";
        case SocketKind::Idle: return "Idle";
        case SocketKind::Ducked: return "Ducked";
        case SocketKind::Corrected: return "Corrected";
        case SocketKind::Acked: return "Acked";
    }
    return "?";
}

// BucketVecShared: 3-component vector helpers.
struct BucketVecShared { float x, y, z; };
inline BucketVecShared operator+(BucketVecShared a, BucketVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BucketVecShared operator-(BucketVecShared a, BucketVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BucketVecShared operator*(BucketVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BucketVecShared a, BucketVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BucketVecShared cross(BucketVecShared a, BucketVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BucketVecShared a) { return std::sqrt(dot(a, a)); }
inline BucketVecShared normalize(BucketVecShared a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BucketVecShared{0, 0, 0}; }
inline BucketVecShared lerp(BucketVecShared a, BucketVecShared b, float t) { return a + (b - a) * t; }

enum class SpanModeLocal : uint16_t {
    Streaming = 0,
    Lost = 1,
    Draining = 2,
    Looping = 6,
    Interpolated = 4,
    Closed = 5,
    Locked = 12,
    Trigger = 28,
    Authoritative = 8,
    Muted = 9,
    Ready = 10,
    Pending = 11,
    Corrected = 48,
    Dynamic = 26,
    Reliable = 29,
    Ordered = 30,
    Active = 32,
    Stalled = 34,
    Evicted = 72,
    Dirty = 38,
    Open = 20,
    Visible = 21,
    None = 44,
    Resolved = 23,
    Static = 24,
    Culled = 25,
    Sleeping = 52,
    Awake = 27,
    Staged = 31,
    Late = 116,
    Predicted = 60
};
inline const char* toString(SpanModeLocal v) {
    switch (v) {
        case SpanModeLocal::Streaming: return "Streaming";
        case SpanModeLocal::Lost: return "Lost";
        case SpanModeLocal::Draining: return "Draining";
        case SpanModeLocal::Looping: return "Looping";
        case SpanModeLocal::Interpolated: return "Interpolated";
        case SpanModeLocal::Closed: return "Closed";
        case SpanModeLocal::Locked: return "Locked";
        case SpanModeLocal::Trigger: return "Trigger";
        case SpanModeLocal::Authoritative: return "Authoritative";
        case SpanModeLocal::Muted: return "Muted";
        case SpanModeLocal::Ready: return "Ready";
        case SpanModeLocal::Pending: return "Pending";
        case SpanModeLocal::Corrected: return "Corrected";
        case SpanModeLocal::Dynamic: return "Dynamic";
        case SpanModeLocal::Reliable: return "Reliable";
        case SpanModeLocal::Ordered: return "Ordered";
        case SpanModeLocal::Active: return "Active";
        case SpanModeLocal::Stalled: return "Stalled";
        case SpanModeLocal::Evicted: return "Evicted";
        case SpanModeLocal::Dirty: return "Dirty";
        case SpanModeLocal::Open: return "Open";
        case SpanModeLocal::Visible: return "Visible";
        case SpanModeLocal::None: return "None";
        case SpanModeLocal::Resolved: return "Resolved";
        case SpanModeLocal::Static: return "Static";
        case SpanModeLocal::Culled: return "Culled";
        case SpanModeLocal::Sleeping: return "Sleeping";
        case SpanModeLocal::Awake: return "Awake";
        case SpanModeLocal::Staged: return "Staged";
        case SpanModeLocal::Late: return "Late";
        case SpanModeLocal::Predicted: return "Predicted";
    }
    return "?";
}

inline uint32_t hashLayerMix(const void* data, size_t n, uint32_t seed = 0xF852E0DAu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC78ADABBu; k = (k << 11) | (k >> 21); k *= 0x5AA264D3u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x6A45A268u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC78ADABBu; t = (t << 11) | (t >> 21); t *= 0x5AA264D3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashFrameMixFast(const void* data, size_t n, uint32_t seed = 0x5C14CC66u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6B48B693u; k = (k << 14) | (k >> 18); k *= 0x6B727A01u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xDB35282Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6B48B693u; t = (t << 14) | (t >> 18); t *= 0x6B727A01u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChannelSink: ring of formatted log records; oldest overwritten when full.
class ChannelSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// InputVec: 3-component vector helpers.
struct InputVec { float x, y, z; };
inline InputVec operator+(InputVec a, InputVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVec operator-(InputVec a, InputVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVec operator*(InputVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVec a, InputVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVec cross(InputVec a, InputVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVec a) { return std::sqrt(dot(a, a)); }
inline InputVec normalize(InputVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : InputVec{0, 0, 0}; }
inline InputVec lerp(InputVec a, InputVec b, float t) { return a + (b - a) * t; }

// SlotTableShared: reflected CRC table for polynomial 0x2C658717.
static const uint32_t kSlotTableShared[256] = {
    0x00000000u, 0x29006AE7u, 0x0ACBDBE1u, 0x23CBB106u, 0x1597B7C2u, 0x3C97DD25u,
    0x1F5C6C23u, 0x365C06C4u, 0x2B2F6F84u, 0x022F0563u, 0x21E4B465u, 0x08E4DE82u,
    0x3EB8D846u, 0x17B8B2A1u, 0x347303A7u, 0x1D736940u, 0x0E95D127u, 0x2795BBC0u,
    0x045E0AC6u, 0x2D5E6021u, 0x1B0266E5u, 0x32020C02u, 0x11C9BD04u, 0x38C9D7E3u,
    0x25BABEA3u, 0x0CBAD444u, 0x2F716542u, 0x06710FA5u, 0x302D0961u, 0x192D6386u,
    0x3AE6D280u, 0x13E6B867u, 0x1D2BA24Eu, 0x342BC8A9u, 0x17E079AFu, 0x3EE01348u,
    0x08BC158Cu, 0x21BC7F6Bu, 0x0277CE6Du, 0x2B77A48Au, 0x3604CDCAu, 0x1F04A72Du,
    0x3CCF162Bu, 0x15CF7CCCu, 0x23937A08u, 0x0A9310EFu, 0x2958A1E9u, 0x0058CB0Eu,
    0x13BE7369u, 0x3ABE198Eu, 0x1975A888u, 0x3075C26Fu, 0x0629C4ABu, 0x2F29AE4Cu,
    0x0CE21F4Au, 0x25E275ADu, 0x38911CEDu, 0x1191760Au, 0x325AC70Cu, 0x1B5AADEBu,
    0x2D06AB2Fu, 0x0406C1C8u, 0x27CD70CEu, 0x0ECD1A29u, 0x3A57449Cu, 0x13572E7Bu,
    0x309C9F7Du, 0x199CF59Au, 0x2FC0F35Eu, 0x06C099B9u, 0x250B28BFu, 0x0C0B4258u,
    0x11782B18u, 0x387841FFu, 0x1BB3F0F9u, 0x32B39A1Eu, 0x04EF9CDAu, 0x2DEFF63Du,
    0x0E24473Bu, 0x27242DDCu, 0x34C295BBu, 0x1DC2FF5Cu, 0x3E094E5Au, 0x170924BDu,
    0x21552279u, 0x0855489Eu, 0x2B9EF998u, 0x029E937Fu, 0x1FEDFA3Fu, 0x36ED90D8u,
    0x152621DEu, 0x3C264B39u, 0x0A7A4DFDu, 0x237A271Au, 0x00B1961Cu, 0x29B1FCFBu,
    0x277CE6D2u, 0x0E7C8C35u, 0x2DB73D33u, 0x04B757D4u, 0x32EB5110u, 0x1BEB3BF7u,
    0x38208AF1u, 0x1120E016u, 0x0C538956u, 0x2553E3B1u, 0x069852B7u, 0x2F983850u,
    0x19C43E94u, 0x30C45473u, 0x130FE575u, 0x3A0F8F92u, 0x29E937F5u, 0x00E95D12u,
    0x2322EC14u, 0x0A2286F3u, 0x3C7E8037u, 0x157EEAD0u, 0x36B55BD6u, 0x1FB53131u,
    0x02C65871u, 0x2BC63296u, 0x080D8390u, 0x210DE977u, 0x1751EFB3u, 0x3E518554u,
    0x1D9A3452u, 0x349A5EB5u, 0x2C658717u, 0x0565EDF0u, 0x26AE5CF6u, 0x0FAE3611u,
    0x39F230D5u, 0x10F25A32u, 0x3339EB34u, 0x1A3981D3u, 0x074AE893u, 0x2E4A8274u,
    0x0D813372u, 0x24815995u, 0x12DD5F51u, 0x3BDD35B6u, 0x181684B0u, 0x3116EE57u,
    0x22F05630u, 0x0BF03CD7u, 0x283B8DD1u, 0x013BE736u, 0x3767E1F2u, 0x1E678B15u,
    0x3DAC3A13u, 0x14AC50F4u, 0x09DF39B4u, 0x20DF5353u, 0x0314E255u, 0x2A1488B2u,
    0x1C488E76u, 0x3548E491u, 0x16835597u, 0x3F833F70u, 0x314E2559u, 0x184E4FBEu,
    0x3B85FEB8u, 0x1285945Fu, 0x24D9929Bu, 0x0DD9F87Cu, 0x2E12497Au, 0x0712239Du,
    0x1A614ADDu, 0x3361203Au, 0x10AA913Cu, 0x39AAFBDBu, 0x0FF6FD1Fu, 0x26F697F8u,
    0x053D26FEu, 0x2C3D4C19u, 0x3FDBF47Eu, 0x16DB9E99u, 0x35102F9Fu, 0x1C104578u,
    0x2A4C43BCu, 0x034C295Bu, 0x2087985Du, 0x0987F2BAu, 0x14F49BFAu, 0x3DF4F11Du,
    0x1E3F401Bu, 0x373F2AFCu, 0x01632C38u, 0x286346DFu, 0x0BA8F7D9u, 0x22A89D3Eu,
    0x1632C38Bu, 0x3F32A96Cu, 0x1CF9186Au, 0x35F9728Du, 0x03A57449u, 0x2AA51EAEu,
    0x096EAFA8u, 0x206EC54Fu, 0x3D1DAC0Fu, 0x141DC6E8u, 0x37D677EEu, 0x1ED61D09u,
    0x288A1BCDu, 0x018A712Au, 0x2241C02Cu, 0x0B41AACBu, 0x18A712ACu, 0x31A7784Bu,
    0x126CC94Du, 0x3B6CA3AAu, 0x0D30A56Eu, 0x2430CF89u, 0x07FB7E8Fu, 0x2EFB1468u,
    0x33887D28u, 0x1A8817CFu, 0x3943A6C9u, 0x1043CC2Eu, 0x261FCAEAu, 0x0F1FA00Du,
    0x2CD4110Bu, 0x05D47BECu, 0x0B1961C5u, 0x22190B22u, 0x01D2BA24u, 0x28D2D0C3u,
    0x1E8ED607u, 0x378EBCE0u, 0x14450DE6u, 0x3D456701u, 0x20360E41u, 0x093664A6u,
    0x2AFDD5A0u, 0x03FDBF47u, 0x35A1B983u, 0x1CA1D364u, 0x3F6A6262u, 0x166A0885u,
    0x058CB0E2u, 0x2C8CDA05u, 0x0F476B03u, 0x264701E4u, 0x101B0720u, 0x391B6DC7u,
    0x1AD0DCC1u, 0x33D0B626u, 0x2EA3DF66u, 0x07A3B581u, 0x24680487u, 0x0D686E60u,
    0x3B3468A4u, 0x12340243u, 0x31FFB345u, 0x18FFD9A2u,
};
inline uint32_t crcSlotTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSlotTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// CursorRegistry: generation-counted resource handles for frame-graph passes.
struct HandleCursorRegistry { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class CursorRegistry {
public:
    HandleCursorRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleCursorRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleCursorRegistry h) {
        if (!get(h)) return;
        ++gens_[h.index];
        free_.push_back(h.index);
    }
    size_t live() const { return items_.size() - free_.size(); }
private:
    std::vector<T> items_;
    std::vector<uint32_t> gens_;
    std::vector<uint32_t> free_;
};

enum class FrameState : uint16_t {
    Reliable = 0,
    Dynamic = 2,
    Staged = 3,
    Queued = 12,
    Interpolated = 8,
    Corrected = 5,
    Occluded = 6,
    Trigger = 7,
    Awake = 32,
    Faded = 36,
    Sequenced = 10,
    Dirty = 22,
    Sleeping = 13,
    Static = 26,
    Active = 56,
    Locked = 30,
    Unique = 64,
    Resolved = 17,
    Clean = 37,
    Open = 19,
    Visible = 40,
    Late = 21,
    Acked = 88,
    OneShot = 46,
    Ordered = 96,
    Looping = 100,
    Authoritative = 104,
    Duplicate = 108,
    Culled = 28,
    Ready = 58,
    Lost = 31,
    Resident = 124
};
inline const char* toString(FrameState v) {
    switch (v) {
        case FrameState::Reliable: return "Reliable";
        case FrameState::Dynamic: return "Dynamic";
        case FrameState::Staged: return "Staged";
        case FrameState::Queued: return "Queued";
        case FrameState::Interpolated: return "Interpolated";
        case FrameState::Corrected: return "Corrected";
        case FrameState::Occluded: return "Occluded";
        case FrameState::Trigger: return "Trigger";
        case FrameState::Awake: return "Awake";
        case FrameState::Faded: return "Faded";
        case FrameState::Sequenced: return "Sequenced";
        case FrameState::Dirty: return "Dirty";
        case FrameState::Sleeping: return "Sleeping";
        case FrameState::Static: return "Static";
        case FrameState::Active: return "Active";
        case FrameState::Locked: return "Locked";
        case FrameState::Unique: return "Unique";
        case FrameState::Resolved: return "Resolved";
        case FrameState::Clean: return "Clean";
        case FrameState::Open: return "Open";
        case FrameState::Visible: return "Visible";
        case FrameState::Late: return "Late";
        case FrameState::Acked: return "Acked";
        case FrameState::OneShot: return "OneShot";
        case FrameState::Ordered: return "Ordered";
        case FrameState::Looping: return "Looping";
        case FrameState::Authoritative: return "Authoritative";
        case FrameState::Duplicate: return "Duplicate";
        case FrameState::Culled: return "Culled";
        case FrameState::Ready: return "Ready";
        case FrameState::Lost: return "Lost";
        case FrameState::Resident: return "Resident";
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
inline FrameVec normalize(FrameVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : FrameVec{0, 0, 0}; }
inline FrameVec lerp(FrameVec a, FrameVec b, float t) { return a + (b - a) * t; }

// InputVecShared: 3-component vector helpers.
struct InputVecShared { float x, y, z; };
inline InputVecShared operator+(InputVecShared a, InputVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVecShared operator-(InputVecShared a, InputVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVecShared operator*(InputVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVecShared a, InputVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVecShared cross(InputVecShared a, InputVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVecShared a) { return std::sqrt(dot(a, a)); }
inline InputVecShared normalize(InputVecShared a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : InputVecShared{0, 0, 0}; }
inline InputVecShared lerp(InputVecShared a, InputVecShared b, float t) { return a + (b - a) * t; }

inline uint32_t hashIslandMixMt(const void* data, size_t n, uint32_t seed = 0x5BE2AA0Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB060D699u; k = (k << 16) | (k >> 16); k *= 0x80205A71u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x7C5CEA24u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB060D699u; t = (t << 16) | (t >> 16); t *= 0x80205A71u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashEntryMixLite(const void* data, size_t n, uint32_t seed = 0xE962B101u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x5AC0A7A7u; k = (k << 11) | (k >> 21); k *= 0xE3774713u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x0D7CFE64u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x5AC0A7A7u; t = (t << 11) | (t >> 21); t *= 0xE3774713u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FenceTableFast: reflected CRC table for polynomial 0x5622D54B.
static const uint32_t kFenceTableFast[256] = {
    0x00000000u, 0x0496E3ABu, 0x092DC756u, 0x0DBB24FDu, 0x125B8EACu, 0x16CD6D07u,
    0x1B7649FAu, 0x1FE0AA51u, 0x24B71D58u, 0x2021FEF3u, 0x2D9ADA0Eu, 0x290C39A5u,
    0x36EC93F4u, 0x327A705Fu, 0x3FC154A2u, 0x3B57B709u, 0x496E3AB0u, 0x4DF8D91Bu,
    0x4043FDE6u, 0x44D51E4Du, 0x5B35B41Cu, 0x5FA357B7u, 0x5218734Au, 0x568E90E1u,
    0x6DD927E8u, 0x694FC443u, 0x64F4E0BEu, 0x60620315u, 0x7F82A944u, 0x7B144AEFu,
    0x76AF6E12u, 0x72398DB9u, 0x3E99DFF7u, 0x3A0F3C5Cu, 0x37B418A1u, 0x3322FB0Au,
    0x2CC2515Bu, 0x2854B2F0u, 0x25EF960Du, 0x217975A6u, 0x1A2EC2AFu, 0x1EB82104u,
    0x130305F9u, 0x1795E652u, 0x08754C03u, 0x0CE3AFA8u, 0x01588B55u, 0x05CE68FEu,
    0x77F7E547u, 0x736106ECu, 0x7EDA2211u, 0x7A4CC1BAu, 0x65AC6BEBu, 0x613A8840u,
    0x6C81ACBDu, 0x68174F16u, 0x5340F81Fu, 0x57D61BB4u, 0x5A6D3F49u, 0x5EFBDCE2u,
    0x411B76B3u, 0x458D9518u, 0x4836B1E5u, 0x4CA0524Eu, 0x7D33BFEEu, 0x79A55C45u,
    0x741E78B8u, 0x70889B13u, 0x6F683142u, 0x6BFED2E9u, 0x6645F614u, 0x62D315BFu,
    0x5984A2B6u, 0x5D12411Du, 0x50A965E0u, 0x543F864Bu, 0x4BDF2C1Au, 0x4F49CFB1u,
    0x42F2EB4Cu, 0x466408E7u, 0x345D855Eu, 0x30CB66F5u, 0x3D704208u, 0x39E6A1A3u,
    0x26060BF2u, 0x2290E859u, 0x2F2BCCA4u, 0x2BBD2F0Fu, 0x10EA9806u, 0x147C7BADu,
    0x19C75F50u, 0x1D51BCFBu, 0x02B116AAu, 0x0627F501u, 0x0B9CD1FCu, 0x0F0A3257u,
    0x43AA6019u, 0x473C83B2u, 0x4A87A74Fu, 0x4E1144E4u, 0x51F1EEB5u, 0x55670D1Eu,
    0x58DC29E3u, 0x5C4ACA48u, 0x671D7D41u, 0x638B9EEAu, 0x6E30BA17u, 0x6AA659BCu,
    0x7546F3EDu, 0x71D01046u, 0x7C6B34BBu, 0x78FDD710u, 0x0AC45AA9u, 0x0E52B902u,
    0x03E99DFFu, 0x077F7E54u, 0x189FD405u, 0x1C0937AEu, 0x11B21353u, 0x1524F0F8u,
    0x2E7347F1u, 0x2AE5A45Au, 0x275E80A7u, 0x23C8630Cu, 0x3C28C95Du, 0x38BE2AF6u,
    0x35050E0Bu, 0x3193EDA0u, 0x5622D54Bu, 0x52B436E0u, 0x5F0F121Du, 0x5B99F1B6u,
    0x44795BE7u, 0x40EFB84Cu, 0x4D549CB1u, 0x49C27F1Au, 0x7295C813u, 0x76032BB8u,
    0x7BB80F45u, 0x7F2EECEEu, 0x60CE46BFu, 0x6458A514u, 0x69E381E9u, 0x6D756242u,
    0x1F4CEFFBu, 0x1BDA0C50u, 0x166128ADu, 0x12F7CB06u, 0x0D176157u, 0x098182FCu,
    0x043AA601u, 0x00AC45AAu, 0x3BFBF2A3u, 0x3F6D1108u, 0x32D635F5u, 0x3640D65Eu,
    0x29A07C0Fu, 0x2D369FA4u, 0x208DBB59u, 0x241B58F2u, 0x68BB0ABCu, 0x6C2DE917u,
    0x6196CDEAu, 0x65002E41u, 0x7AE08410u, 0x7E7667BBu, 0x73CD4346u, 0x775BA0EDu,
    0x4C0C17E4u, 0x489AF44Fu, 0x4521D0B2u, 0x41B73319u, 0x5E579948u, 0x5AC17AE3u,
    0x577A5E1Eu, 0x53ECBDB5u, 0x21D5300Cu, 0x2543D3A7u, 0x28F8F75Au, 0x2C6E14F1u,
    0x338EBEA0u, 0x37185D0Bu, 0x3AA379F6u, 0x3E359A5Du, 0x05622D54u, 0x01F4CEFFu,
    0x0C4FEA02u, 0x08D909A9u, 0x1739A3F8u, 0x13AF4053u, 0x1E1464AEu, 0x1A828705u,
    0x2B116AA5u, 0x2F87890Eu, 0x223CADF3u, 0x26AA4E58u, 0x394AE409u, 0x3DDC07A2u,
    0x3067235Fu, 0x34F1C0F4u, 0x0FA677FDu, 0x0B309456u, 0x068BB0ABu, 0x021D5300u,
    0x1DFDF951u, 0x196B1AFAu, 0x14D03E07u, 0x1046DDACu, 0x627F5015u, 0x66E9B3BEu,
    0x6B529743u, 0x6FC474E8u, 0x7024DEB9u, 0x74B23D12u, 0x790919EFu, 0x7D9FFA44u,
    0x46C84D4Du, 0x425EAEE6u, 0x4FE58A1Bu, 0x4B7369B0u, 0x5493C3E1u, 0x5005204Au,
    0x5DBE04B7u, 0x5928E71Cu, 0x1588B552u, 0x111E56F9u, 0x1CA57204u, 0x183391AFu,
    0x07D33BFEu, 0x0345D855u, 0x0EFEFCA8u, 0x0A681F03u, 0x313FA80Au, 0x35A94BA1u,
    0x38126F5Cu, 0x3C848CF7u, 0x236426A6u, 0x27F2C50Du, 0x2A49E1F0u, 0x2EDF025Bu,
    0x5CE68FE2u, 0x58706C49u, 0x55CB48B4u, 0x515DAB1Fu, 0x4EBD014Eu, 0x4A2BE2E5u,
    0x4790C618u, 0x430625B3u, 0x785192BAu, 0x7CC77111u, 0x717C55ECu, 0x75EAB647u,
    0x6A0A1C16u, 0x6E9CFFBDu, 0x6327DB40u, 0x67B138EBu,
};
inline uint32_t crcFenceTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashFenceMixDense(const void* data, size_t n, uint32_t seed = 0xA2654222u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9CA2FEC1u; k = (k << 14) | (k >> 18); k *= 0x05FD4D39u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xAD372F87u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9CA2FEC1u; t = (t << 14) | (t >> 18); t *= 0x05FD4D39u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashBucketMix(const void* data, size_t n, uint32_t seed = 0x8F6E00E8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x1848B05Fu; k = (k << 12) | (k >> 20); k *= 0xF94B5523u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x24EF1502u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x1848B05Fu; t = (t << 12) | (t >> 20); t *= 0xF94B5523u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TicketRegistryLite: generation-counted resource handles for frame-graph passes.
struct HandleTicketRegistryLite { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class TicketRegistryLite {
public:
    HandleTicketRegistryLite create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleTicketRegistryLite h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleTicketRegistryLite h) {
        if (!get(h)) return;
        ++gens_[h.index];
        free_.push_back(h.index);
    }
    size_t live() const { return items_.size() - free_.size(); }
private:
    std::vector<T> items_;
    std::vector<uint32_t> gens_;
    std::vector<uint32_t> free_;
};

// SocketSink: ring of formatted log records; oldest overwritten when full.
class SocketSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashPacketMixStable(const void* data, size_t n, uint32_t seed = 0x205C0A6Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x55A0C3AFu; k = (k << 13) | (k >> 19); k *= 0x0EDC9CBBu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x4A60A0E5u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x55A0C3AFu; t = (t << 13) | (t >> 19); t *= 0x0EDC9CBBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ReplicaRegistry: generation-counted resource handles for frame-graph passes.
struct HandleReplicaRegistry { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class ReplicaRegistry {
public:
    HandleReplicaRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleReplicaRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleReplicaRegistry h) {
        if (!get(h)) return;
        ++gens_[h.index];
        free_.push_back(h.index);
    }
    size_t live() const { return items_.size() - free_.size(); }
private:
    std::vector<T> items_;
    std::vector<uint32_t> gens_;
    std::vector<uint32_t> free_;
};

// EntrySink: ring of formatted log records; oldest overwritten when full.
class EntrySink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// RegionSink: ring of formatted log records; oldest overwritten when full.
class RegionSink {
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

// TicketRegistryLocal: generation-counted resource handles for frame-graph passes.
struct HandleTicketRegistryLocal { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class TicketRegistryLocal {
public:
    HandleTicketRegistryLocal create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleTicketRegistryLocal h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleTicketRegistryLocal h) {
        if (!get(h)) return;
        ++gens_[h.index];
        free_.push_back(h.index);
    }
    size_t live() const { return items_.size() - free_.size(); }
private:
    std::vector<T> items_;
    std::vector<uint32_t> gens_;
    std::vector<uint32_t> free_;
};

inline uint32_t hashEntryMixOrdered(const void* data, size_t n, uint32_t seed = 0xF5BEF30Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x65189691u; k = (k << 14) | (k >> 18); k *= 0x0491F439u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x9B8A7340u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x65189691u; t = (t << 14) | (t >> 18); t *= 0x0491F439u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
