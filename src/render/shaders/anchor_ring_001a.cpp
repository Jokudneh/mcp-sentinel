// src/render/shaders/anchor_ring_001a.cpp
// ath engine 41.30-beta -- render/shaders
#include <cstring>
#include <new>
#include <cstdint>
#include <cmath>
#include <vector>
#include <string>
#include <array>
#include <functional>
#include "ath/net/cell_list_0d85.h"
#include "ath/core/span_map_007e.h"

namespace ath::render {

static constexpr const char* kBuild_001a = "41.30-beta";

inline uint32_t hashAnchorMixDense(const void* data, size_t n, uint32_t seed = 0x87C75050u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB920E3B5u; k = (k << 16) | (k >> 16); k *= 0x8950C33Du;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x89B954F6u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB920E3B5u; t = (t << 16) | (t >> 16); t *= 0x8950C33Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CellSink: ring of formatted log records; oldest overwritten when full.
class CellSink {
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

// ReplicaTable: reflected CRC table for polynomial 0x2FCBF329.
static const uint32_t kReplicaTable[256] = {
    0x00000000u, 0x30BEAEF6u, 0x3EEABBBFu, 0x0E541549u, 0x2242912Du, 0x12FC3FDBu,
    0x1CA82A92u, 0x2C168464u, 0x1B12C409u, 0x2BAC6AFFu, 0x25F87FB6u, 0x1546D140u,
    0x39505524u, 0x09EEFBD2u, 0x07BAEE9Bu, 0x3704406Du, 0x36258812u, 0x069B26E4u,
    0x08CF33ADu, 0x38719D5Bu, 0x1467193Fu, 0x24D9B7C9u, 0x2A8DA280u, 0x1A330C76u,
    0x2D374C1Bu, 0x1D89E2EDu, 0x13DDF7A4u, 0x23635952u, 0x0F75DD36u, 0x3FCB73C0u,
    0x319F6689u, 0x0121C87Fu, 0x33DCF677u, 0x03625881u, 0x0D364DC8u, 0x3D88E33Eu,
    0x119E675Au, 0x2120C9ACu, 0x2F74DCE5u, 0x1FCA7213u, 0x28CE327Eu, 0x18709C88u,
    0x162489C1u, 0x269A2737u, 0x0A8CA353u, 0x3A320DA5u, 0x346618ECu, 0x04D8B61Au,
    0x05F97E65u, 0x3547D093u, 0x3B13C5DAu, 0x0BAD6B2Cu, 0x27BBEF48u, 0x170541BEu,
    0x195154F7u, 0x29EFFA01u, 0x1EEBBA6Cu, 0x2E55149Au, 0x200101D3u, 0x10BFAF25u,
    0x3CA92B41u, 0x0C1785B7u, 0x024390FEu, 0x32FD3E08u, 0x382E0ABDu, 0x0890A44Bu,
    0x06C4B102u, 0x367A1FF4u, 0x1A6C9B90u, 0x2AD23566u, 0x2486202Fu, 0x14388ED9u,
    0x233CCEB4u, 0x13826042u, 0x1DD6750Bu, 0x2D68DBFDu, 0x017E5F99u, 0x31C0F16Fu,
    0x3F94E426u, 0x0F2A4AD0u, 0x0E0B82AFu, 0x3EB52C59u, 0x30E13910u, 0x005F97E6u,
    0x2C491382u, 0x1CF7BD74u, 0x12A3A83Du, 0x221D06CBu, 0x151946A6u, 0x25A7E850u,
    0x2BF3FD19u, 0x1B4D53EFu, 0x375BD78Bu, 0x07E5797Du, 0x09B16C34u, 0x390FC2C2u,
    0x0BF2FCCAu, 0x3B4C523Cu, 0x35184775u, 0x05A6E983u, 0x29B06DE7u, 0x190EC311u,
    0x175AD658u, 0x27E478AEu, 0x10E038C3u, 0x205E9635u, 0x2E0A837Cu, 0x1EB42D8Au,
    0x32A2A9EEu, 0x021C0718u, 0x0C481251u, 0x3CF6BCA7u, 0x3DD774D8u, 0x0D69DA2Eu,
    0x033DCF67u, 0x33836191u, 0x1F95E5F5u, 0x2F2B4B03u, 0x217F5E4Au, 0x11C1F0BCu,
    0x26C5B0D1u, 0x167B1E27u, 0x182F0B6Eu, 0x2891A598u, 0x048721FCu, 0x34398F0Au,
    0x3A6D9A43u, 0x0AD334B5u, 0x2FCBF329u, 0x1F755DDFu, 0x11214896u, 0x219FE660u,
    0x0D896204u, 0x3D37CCF2u, 0x3363D9BBu, 0x03DD774Du, 0x34D93720u, 0x046799D6u,
    0x0A338C9Fu, 0x3A8D2269u, 0x169BA60Du, 0x262508FBu, 0x28711DB2u, 0x18CFB344u,
    0x19EE7B3Bu, 0x2950D5CDu, 0x2704C084u, 0x17BA6E72u, 0x3BACEA16u, 0x0B1244E0u,
    0x054651A9u, 0x35F8FF5Fu, 0x02FCBF32u, 0x324211C4u, 0x3C16048Du, 0x0CA8AA7Bu,
    0x20BE2E1Fu, 0x100080E9u, 0x1E5495A0u, 0x2EEA3B56u, 0x1C17055Eu, 0x2CA9ABA8u,
    0x22FDBEE1u, 0x12431017u, 0x3E559473u, 0x0EEB3A85u, 0x00BF2FCCu, 0x3001813Au,
    0x0705C157u, 0x37BB6FA1u, 0x39EF7AE8u, 0x0951D41Eu, 0x2547507Au, 0x15F9FE8Cu,
    0x1BADEBC5u, 0x2B134533u, 0x2A328D4Cu, 0x1A8C23BAu, 0x14D836F3u, 0x24669805u,
    0x08701C61u, 0x38CEB297u, 0x369AA7DEu, 0x06240928u, 0x31204945u, 0x019EE7B3u,
    0x0FCAF2FAu, 0x3F745C0Cu, 0x1362D868u, 0x23DC769Eu, 0x2D8863D7u, 0x1D36CD21u,
    0x17E5F994u, 0x275B5762u, 0x290F422Bu, 0x19B1ECDDu, 0x35A768B9u, 0x0519C64Fu,
    0x0B4DD306u, 0x3BF37DF0u, 0x0CF73D9Du, 0x3C49936Bu, 0x321D8622u, 0x02A328D4u,
    0x2EB5ACB0u, 0x1E0B0246u, 0x105F170Fu, 0x20E1B9F9u, 0x21C07186u, 0x117EDF70u,
    0x1F2ACA39u, 0x2F9464CFu, 0x0382E0ABu, 0x333C4E5Du, 0x3D685B14u, 0x0DD6F5E2u,
    0x3AD2B58Fu, 0x0A6C1B79u, 0x04380E30u, 0x3486A0C6u, 0x189024A2u, 0x282E8A54u,
    0x267A9F1Du, 0x16C431EBu, 0x24390FE3u, 0x1487A115u, 0x1AD3B45Cu, 0x2A6D1AAAu,
    0x067B9ECEu, 0x36C53038u, 0x38912571u, 0x082F8B87u, 0x3F2BCBEAu, 0x0F95651Cu,
    0x01C17055u, 0x317FDEA3u, 0x1D695AC7u, 0x2DD7F431u, 0x2383E178u, 0x133D4F8Eu,
    0x121C87F1u, 0x22A22907u, 0x2CF63C4Eu, 0x1C4892B8u, 0x305E16DCu, 0x00E0B82Au,
    0x0EB4AD63u, 0x3E0A0395u, 0x090E43F8u, 0x39B0ED0Eu, 0x37E4F847u, 0x075A56B1u,
    0x2B4CD2D5u, 0x1BF27C23u, 0x15A6696Au, 0x2518C79Cu,
};
inline uint32_t crcReplicaTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kReplicaTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashContactMixMt(const void* data, size_t n, uint32_t seed = 0x7A802623u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xEF949EFDu; k = (k << 17) | (k >> 15); k *= 0xB86324F9u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x8F6CCFA9u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xEF949EFDu; t = (t << 17) | (t >> 15); t *= 0xB86324F9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// GlyphSinkLocal: ring of formatted log records; oldest overwritten when full.
class GlyphSinkLocal {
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

enum class ReplicaMode : uint16_t {
    None = 0,
    Static = 1,
    Dynamic = 4,
    Unreliable = 6,
    Ordered = 5,
    Closed = 7,
    Active = 8,
    Acked = 14,
    Open = 9,
    Dirty = 18,
    Shared = 10,
    Streaming = 44,
    Resolved = 12,
    Idle = 13,
    Draining = 56,
    Stalled = 15,
    OneShot = 64,
    Occluded = 17,
    Visible = 72,
    Queued = 76,
    Lost = 20,
    Sensor = 84,
    Trigger = 22,
    Looping = 92,
    Muted = 96,
    Ducked = 100,
    Kinematic = 104,
    Unique = 27,
    Sequenced = 57,
    Awake = 29,
    Locked = 30,
    Interpolated = 124,
    Predicted = 32,
    Late = 33,
    Resident = 34
};
inline const char* toString(ReplicaMode v) {
    switch (v) {
        case ReplicaMode::None: return "None";
        case ReplicaMode::Static: return "Static";
        case ReplicaMode::Dynamic: return "Dynamic";
        case ReplicaMode::Unreliable: return "Unreliable";
        case ReplicaMode::Ordered: return "Ordered";
        case ReplicaMode::Closed: return "Closed";
        case ReplicaMode::Active: return "Active";
        case ReplicaMode::Acked: return "Acked";
        case ReplicaMode::Open: return "Open";
        case ReplicaMode::Dirty: return "Dirty";
        case ReplicaMode::Shared: return "Shared";
        case ReplicaMode::Streaming: return "Streaming";
        case ReplicaMode::Resolved: return "Resolved";
        case ReplicaMode::Idle: return "Idle";
        case ReplicaMode::Draining: return "Draining";
        case ReplicaMode::Stalled: return "Stalled";
        case ReplicaMode::OneShot: return "OneShot";
        case ReplicaMode::Occluded: return "Occluded";
        case ReplicaMode::Visible: return "Visible";
        case ReplicaMode::Queued: return "Queued";
        case ReplicaMode::Lost: return "Lost";
        case ReplicaMode::Sensor: return "Sensor";
        case ReplicaMode::Trigger: return "Trigger";
        case ReplicaMode::Looping: return "Looping";
        case ReplicaMode::Muted: return "Muted";
        case ReplicaMode::Ducked: return "Ducked";
        case ReplicaMode::Kinematic: return "Kinematic";
        case ReplicaMode::Unique: return "Unique";
        case ReplicaMode::Sequenced: return "Sequenced";
        case ReplicaMode::Awake: return "Awake";
        case ReplicaMode::Locked: return "Locked";
        case ReplicaMode::Interpolated: return "Interpolated";
        case ReplicaMode::Predicted: return "Predicted";
        case ReplicaMode::Late: return "Late";
        case ReplicaMode::Resident: return "Resident";
    }
    return "?";
}

// GlyphVecLocal: 3-component vector helpers.
struct GlyphVecLocal { float x, y, z; };
inline GlyphVecLocal operator+(GlyphVecLocal a, GlyphVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline GlyphVecLocal operator-(GlyphVecLocal a, GlyphVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline GlyphVecLocal operator*(GlyphVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(GlyphVecLocal a, GlyphVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline GlyphVecLocal cross(GlyphVecLocal a, GlyphVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(GlyphVecLocal a) { return std::sqrt(dot(a, a)); }
inline GlyphVecLocal normalize(GlyphVecLocal a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : GlyphVecLocal{0, 0, 0}; }
inline GlyphVecLocal lerp(GlyphVecLocal a, GlyphVecLocal b, float t) { return a + (b - a) * t; }

// SpanRegistry: generation-counted resource handles for frame-graph passes.
struct HandleSpanRegistry { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class SpanRegistry {
public:
    HandleSpanRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleSpanRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleSpanRegistry h) {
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

enum class ContactModeStable : uint16_t {
    Active = 0,
    Ordered = 4,
    Resident = 8,
    Ready = 3,
    Sequenced = 16,
    Stalled = 20,
    Closed = 6,
    Unreliable = 14,
    Muted = 9,
    Sleeping = 36,
    Idle = 10,
    Dynamic = 11,
    Acked = 24,
    Kinematic = 52,
    Late = 28,
    None = 60,
    Faded = 17,
    Duplicate = 68,
    Staged = 18,
    Unique = 19,
    Awake = 40,
    Pending = 21,
    Evicted = 22,
    Clean = 23,
    Shared = 48,
    Occluded = 25,
    Queued = 26,
    Open = 27
};
inline const char* toString(ContactModeStable v) {
    switch (v) {
        case ContactModeStable::Active: return "Active";
        case ContactModeStable::Ordered: return "Ordered";
        case ContactModeStable::Resident: return "Resident";
        case ContactModeStable::Ready: return "Ready";
        case ContactModeStable::Sequenced: return "Sequenced";
        case ContactModeStable::Stalled: return "Stalled";
        case ContactModeStable::Closed: return "Closed";
        case ContactModeStable::Unreliable: return "Unreliable";
        case ContactModeStable::Muted: return "Muted";
        case ContactModeStable::Sleeping: return "Sleeping";
        case ContactModeStable::Idle: return "Idle";
        case ContactModeStable::Dynamic: return "Dynamic";
        case ContactModeStable::Acked: return "Acked";
        case ContactModeStable::Kinematic: return "Kinematic";
        case ContactModeStable::Late: return "Late";
        case ContactModeStable::None: return "None";
        case ContactModeStable::Faded: return "Faded";
        case ContactModeStable::Duplicate: return "Duplicate";
        case ContactModeStable::Staged: return "Staged";
        case ContactModeStable::Unique: return "Unique";
        case ContactModeStable::Awake: return "Awake";
        case ContactModeStable::Pending: return "Pending";
        case ContactModeStable::Evicted: return "Evicted";
        case ContactModeStable::Clean: return "Clean";
        case ContactModeStable::Shared: return "Shared";
        case ContactModeStable::Occluded: return "Occluded";
        case ContactModeStable::Queued: return "Queued";
        case ContactModeStable::Open: return "Open";
    }
    return "?";
}

inline uint32_t hashPixelMix(const void* data, size_t n, uint32_t seed = 0xBA62BBAAu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB1AC4C97u; k = (k << 14) | (k >> 18); k *= 0xA6029EE5u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xBA713D85u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB1AC4C97u; t = (t << 14) | (t >> 18); t *= 0xA6029EE5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashTokenMix(const void* data, size_t n, uint32_t seed = 0x9D7A6868u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6B3F3D15u; k = (k << 15) | (k >> 17); k *= 0x616F00CBu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x9A99B2C8u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6B3F3D15u; t = (t << 15) | (t >> 17); t *= 0x616F00CBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EpochVec: 3-component vector helpers.
struct EpochVec { float x, y, z; };
inline EpochVec operator+(EpochVec a, EpochVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EpochVec operator-(EpochVec a, EpochVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EpochVec operator*(EpochVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EpochVec a, EpochVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EpochVec cross(EpochVec a, EpochVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EpochVec a) { return std::sqrt(dot(a, a)); }
inline EpochVec normalize(EpochVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : EpochVec{0, 0, 0}; }
inline EpochVec lerp(EpochVec a, EpochVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashNodeMix(const void* data, size_t n, uint32_t seed = 0x889E8F77u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x82D3227Bu; k = (k << 14) | (k >> 18); k *= 0x8B4B10CFu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x65799C0Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x82D3227Bu; t = (t << 14) | (t >> 18); t *= 0x8B4B10CFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class GlyphKind : uint16_t {
    Active = 0,
    Culled = 4,
    Ducked = 2,
    Staged = 6,
    Trigger = 5,
    Acked = 10,
    Faded = 24,
    Closed = 7,
    Evicted = 32,
    Streaming = 9,
    Corrected = 11,
    Shared = 44,
    Predicted = 12,
    Unreliable = 13,
    Kinematic = 28,
    Awake = 30,
    Late = 64,
    Queued = 34,
    Ordered = 18,
    Visible = 76
};
inline const char* toString(GlyphKind v) {
    switch (v) {
        case GlyphKind::Active: return "Active";
        case GlyphKind::Culled: return "Culled";
        case GlyphKind::Ducked: return "Ducked";
        case GlyphKind::Staged: return "Staged";
        case GlyphKind::Trigger: return "Trigger";
        case GlyphKind::Acked: return "Acked";
        case GlyphKind::Faded: return "Faded";
        case GlyphKind::Closed: return "Closed";
        case GlyphKind::Evicted: return "Evicted";
        case GlyphKind::Streaming: return "Streaming";
        case GlyphKind::Corrected: return "Corrected";
        case GlyphKind::Shared: return "Shared";
        case GlyphKind::Predicted: return "Predicted";
        case GlyphKind::Unreliable: return "Unreliable";
        case GlyphKind::Kinematic: return "Kinematic";
        case GlyphKind::Awake: return "Awake";
        case GlyphKind::Late: return "Late";
        case GlyphKind::Queued: return "Queued";
        case GlyphKind::Ordered: return "Ordered";
        case GlyphKind::Visible: return "Visible";
    }
    return "?";
}

// ChunkRegistrySparse: generation-counted resource handles for frame-graph passes.
struct HandleChunkRegistrySparse { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class ChunkRegistrySparse {
public:
    HandleChunkRegistrySparse create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleChunkRegistrySparse h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleChunkRegistrySparse h) {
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

} // namespace ath::render
