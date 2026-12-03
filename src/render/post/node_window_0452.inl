// src/render/post/node_window_0452.inl
// ath engine 41.30-beta -- render/post
#include <cstdint>
#include <memory>
#include <functional>
#include <cstddef>
#include <string>
#include <thread>
#include "ath/ui/contact_arena_027e.h"

namespace ath::render {

static constexpr const char* kBuild_0452 = "41.30-beta";

inline uint32_t hashChannelMix(const void* data, size_t n, uint32_t seed = 0x8C31A159u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x72B2C1BDu; k = (k << 11) | (k >> 21); k *= 0x22FD9353u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xBC53E0D5u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x72B2C1BDu; t = (t << 11) | (t >> 21); t *= 0x22FD9353u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SocketRegistryOrdered: generation-counted resource handles for frame-graph passes.
struct HandleSocketRegistryOrdered { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class SocketRegistryOrdered {
public:
    HandleSocketRegistryOrdered create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleSocketRegistryOrdered h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleSocketRegistryOrdered h) {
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

// RegionVecDense: 3-component vector helpers.
struct RegionVecDense { float x, y, z; };
inline RegionVecDense operator+(RegionVecDense a, RegionVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVecDense operator-(RegionVecDense a, RegionVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVecDense operator*(RegionVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVecDense a, RegionVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVecDense cross(RegionVecDense a, RegionVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVecDense a) { return std::sqrt(dot(a, a)); }
inline RegionVecDense normalize(RegionVecDense a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : RegionVecDense{0, 0, 0}; }
inline RegionVecDense lerp(RegionVecDense a, RegionVecDense b, float t) { return a + (b - a) * t; }

enum class SpanModeSparse : uint16_t {
    Dirty = 0,
    Kinematic = 1,
    Streaming = 4,
    Staged = 3,
    Draining = 16,
    Reliable = 5,
    Unreliable = 12,
    Queued = 7,
    Muted = 8,
    Occluded = 9,
    Pending = 10,
    Interpolated = 22,
    Resident = 13,
    Active = 14,
    Stalled = 15,
    Retired = 30,
    Lost = 17,
    Evicted = 18,
    Unique = 72,
    Sensor = 38,
    Faded = 40,
    Sequenced = 84,
    Corrected = 44,
    Awake = 92,
    Authoritative = 24,
    Resolved = 100,
    Late = 26,
    Ready = 27,
    Predicted = 28,
    Static = 29
};
inline const char* toString(SpanModeSparse v) {
    switch (v) {
        case SpanModeSparse::Dirty: return "Dirty";
        case SpanModeSparse::Kinematic: return "Kinematic";
        case SpanModeSparse::Streaming: return "Streaming";
        case SpanModeSparse::Staged: return "Staged";
        case SpanModeSparse::Draining: return "Draining";
        case SpanModeSparse::Reliable: return "Reliable";
        case SpanModeSparse::Unreliable: return "Unreliable";
        case SpanModeSparse::Queued: return "Queued";
        case SpanModeSparse::Muted: return "Muted";
        case SpanModeSparse::Occluded: return "Occluded";
        case SpanModeSparse::Pending: return "Pending";
        case SpanModeSparse::Interpolated: return "Interpolated";
        case SpanModeSparse::Resident: return "Resident";
        case SpanModeSparse::Active: return "Active";
        case SpanModeSparse::Stalled: return "Stalled";
        case SpanModeSparse::Retired: return "Retired";
        case SpanModeSparse::Lost: return "Lost";
        case SpanModeSparse::Evicted: return "Evicted";
        case SpanModeSparse::Unique: return "Unique";
        case SpanModeSparse::Sensor: return "Sensor";
        case SpanModeSparse::Faded: return "Faded";
        case SpanModeSparse::Sequenced: return "Sequenced";
        case SpanModeSparse::Corrected: return "Corrected";
        case SpanModeSparse::Awake: return "Awake";
        case SpanModeSparse::Authoritative: return "Authoritative";
        case SpanModeSparse::Resolved: return "Resolved";
        case SpanModeSparse::Late: return "Late";
        case SpanModeSparse::Ready: return "Ready";
        case SpanModeSparse::Predicted: return "Predicted";
        case SpanModeSparse::Static: return "Static";
    }
    return "?";
}

// ShardVecDense: 3-component vector helpers.
struct ShardVecDense { float x, y, z; };
inline ShardVecDense operator+(ShardVecDense a, ShardVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVecDense operator-(ShardVecDense a, ShardVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVecDense operator*(ShardVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVecDense a, ShardVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVecDense cross(ShardVecDense a, ShardVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVecDense a) { return std::sqrt(dot(a, a)); }
inline ShardVecDense normalize(ShardVecDense a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ShardVecDense{0, 0, 0}; }
inline ShardVecDense lerp(ShardVecDense a, ShardVecDense b, float t) { return a + (b - a) * t; }

// RegionRegistryEx: generation-counted resource handles for frame-graph passes.
struct HandleRegionRegistryEx { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class RegionRegistryEx {
public:
    HandleRegionRegistryEx create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleRegionRegistryEx h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleRegionRegistryEx h) {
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

// VoiceVec: 3-component vector helpers.
struct VoiceVec { float x, y, z; };
inline VoiceVec operator+(VoiceVec a, VoiceVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline VoiceVec operator-(VoiceVec a, VoiceVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline VoiceVec operator*(VoiceVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(VoiceVec a, VoiceVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline VoiceVec cross(VoiceVec a, VoiceVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(VoiceVec a) { return std::sqrt(dot(a, a)); }
inline VoiceVec normalize(VoiceVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : VoiceVec{0, 0, 0}; }
inline VoiceVec lerp(VoiceVec a, VoiceVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashEntryMixStable(const void* data, size_t n, uint32_t seed = 0x0096DE32u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF861E3C5u; k = (k << 12) | (k >> 20); k *= 0xFF589FC5u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x6CC7D265u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF861E3C5u; t = (t << 12) | (t >> 20); t *= 0xFF589FC5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashProbeMix(const void* data, size_t n, uint32_t seed = 0xCDF54D6Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC1CF779Du; k = (k << 12) | (k >> 20); k *= 0x1245FB95u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x3DE42B0Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC1CF779Du; t = (t << 12) | (t >> 20); t *= 0x1245FB95u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SlotVecPacked: 3-component vector helpers.
struct SlotVecPacked { float x, y, z; };
inline SlotVecPacked operator+(SlotVecPacked a, SlotVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SlotVecPacked operator-(SlotVecPacked a, SlotVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SlotVecPacked operator*(SlotVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SlotVecPacked a, SlotVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SlotVecPacked cross(SlotVecPacked a, SlotVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SlotVecPacked a) { return std::sqrt(dot(a, a)); }
inline SlotVecPacked normalize(SlotVecPacked a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SlotVecPacked{0, 0, 0}; }
inline SlotVecPacked lerp(SlotVecPacked a, SlotVecPacked b, float t) { return a + (b - a) * t; }

inline uint32_t hashFenceMix(const void* data, size_t n, uint32_t seed = 0xBCD268B2u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA5510493u; k = (k << 13) | (k >> 19); k *= 0x1D7CBF83u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x82CAB335u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA5510493u; t = (t << 13) | (t >> 19); t *= 0x1D7CBF83u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EpochRegistry: generation-counted resource handles for frame-graph passes.
struct HandleEpochRegistry { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class EpochRegistry {
public:
    HandleEpochRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleEpochRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleEpochRegistry h) {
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

enum class InputState : uint16_t {
    Resolved = 0,
    Muted = 4,
    Open = 8,
    Active = 3,
    Dirty = 5,
    Reliable = 10,
    Interpolated = 6,
    Resident = 28,
    Late = 32,
    Trigger = 9,
    Corrected = 11,
    Queued = 12,
    Awake = 13,
    Staged = 14,
    Unreliable = 56,
    Sequenced = 30,
    Faded = 16,
    Draining = 34,
    Kinematic = 18,
    Closed = 38,
    OneShot = 20,
    None = 21,
    Dynamic = 88,
    Culled = 23,
    Clean = 24,
    Stalled = 25,
    Shared = 26,
    Looping = 27,
    Visible = 29,
    Ducked = 116,
    Evicted = 31,
    Lost = 124,
    Ready = 128,
    Retired = 66,
    Streaming = 35,
    Ordered = 36,
    Pending = 144
};
inline const char* toString(InputState v) {
    switch (v) {
        case InputState::Resolved: return "Resolved";
        case InputState::Muted: return "Muted";
        case InputState::Open: return "Open";
        case InputState::Active: return "Active";
        case InputState::Dirty: return "Dirty";
        case InputState::Reliable: return "Reliable";
        case InputState::Interpolated: return "Interpolated";
        case InputState::Resident: return "Resident";
        case InputState::Late: return "Late";
        case InputState::Trigger: return "Trigger";
        case InputState::Corrected: return "Corrected";
        case InputState::Queued: return "Queued";
        case InputState::Awake: return "Awake";
        case InputState::Staged: return "Staged";
        case InputState::Unreliable: return "Unreliable";
        case InputState::Sequenced: return "Sequenced";
        case InputState::Faded: return "Faded";
        case InputState::Draining: return "Draining";
        case InputState::Kinematic: return "Kinematic";
        case InputState::Closed: return "Closed";
        case InputState::OneShot: return "OneShot";
        case InputState::None: return "None";
        case InputState::Dynamic: return "Dynamic";
        case InputState::Culled: return "Culled";
        case InputState::Clean: return "Clean";
        case InputState::Stalled: return "Stalled";
        case InputState::Shared: return "Shared";
        case InputState::Looping: return "Looping";
        case InputState::Visible: return "Visible";
        case InputState::Ducked: return "Ducked";
        case InputState::Evicted: return "Evicted";
        case InputState::Lost: return "Lost";
        case InputState::Ready: return "Ready";
        case InputState::Retired: return "Retired";
        case InputState::Streaming: return "Streaming";
        case InputState::Ordered: return "Ordered";
        case InputState::Pending: return "Pending";
    }
    return "?";
}

enum class InputKind : uint16_t {
    Pending = 0,
    Static = 1,
    Sleeping = 4,
    Occluded = 6,
    Lost = 5,
    Kinematic = 10,
    None = 24,
    Evicted = 7,
    Active = 32,
    Corrected = 18,
    Awake = 11,
    Reliable = 44,
    Retired = 12,
    Unique = 52,
    Closed = 56,
    Shared = 15,
    Faded = 33,
    Looping = 34,
    Sensor = 19,
    Interpolated = 76,
    Resolved = 20
};
inline const char* toString(InputKind v) {
    switch (v) {
        case InputKind::Pending: return "Pending";
        case InputKind::Static: return "Static";
        case InputKind::Sleeping: return "Sleeping";
        case InputKind::Occluded: return "Occluded";
        case InputKind::Lost: return "Lost";
        case InputKind::Kinematic: return "Kinematic";
        case InputKind::None: return "None";
        case InputKind::Evicted: return "Evicted";
        case InputKind::Active: return "Active";
        case InputKind::Corrected: return "Corrected";
        case InputKind::Awake: return "Awake";
        case InputKind::Reliable: return "Reliable";
        case InputKind::Retired: return "Retired";
        case InputKind::Unique: return "Unique";
        case InputKind::Closed: return "Closed";
        case InputKind::Shared: return "Shared";
        case InputKind::Faded: return "Faded";
        case InputKind::Looping: return "Looping";
        case InputKind::Sensor: return "Sensor";
        case InputKind::Interpolated: return "Interpolated";
        case InputKind::Resolved: return "Resolved";
    }
    return "?";
}

// FrameTableEx: reflected CRC table for polynomial 0x1EDB6C79.
static const uint32_t kFrameTableEx[256] = {
    0x00000000u, 0x10EB6C88u, 0x1C6001E3u, 0x0C8B6D6Bu, 0x0576DB35u, 0x159DB7BDu,
    0x1916DAD6u, 0x09FDB65Eu, 0x0AEDB66Au, 0x1A06DAE2u, 0x168DB789u, 0x0666DB01u,
    0x0F9B6D5Fu, 0x1F7001D7u, 0x13FB6CBCu, 0x03100034u, 0x15DB6CD4u, 0x0530005Cu,
    0x09BB6D37u, 0x195001BFu, 0x10ADB7E1u, 0x0046DB69u, 0x0CCDB602u, 0x1C26DA8Au,
    0x1F36DABEu, 0x0FDDB636u, 0x0356DB5Du, 0x13BDB7D5u, 0x1A40018Bu, 0x0AAB6D03u,
    0x06200068u, 0x16CB6CE0u, 0x1600015Bu, 0x06EB6DD3u, 0x0A6000B8u, 0x1A8B6C30u,
    0x1376DA6Eu, 0x039DB6E6u, 0x0F16DB8Du, 0x1FFDB705u, 0x1CEDB731u, 0x0C06DBB9u,
    0x008DB6D2u, 0x1066DA5Au, 0x199B6C04u, 0x0970008Cu, 0x05FB6DE7u, 0x1510016Fu,
    0x03DB6D8Fu, 0x13300107u, 0x1FBB6C6Cu, 0x0F5000E4u, 0x06ADB6BAu, 0x1646DA32u,
    0x1ACDB759u, 0x0A26DBD1u, 0x0936DBE5u, 0x19DDB76Du, 0x1556DA06u, 0x05BDB68Eu,
    0x0C4000D0u, 0x1CAB6C58u, 0x10200133u, 0x00CB6DBBu, 0x11B6DA45u, 0x015DB6CDu,
    0x0DD6DBA6u, 0x1D3DB72Eu, 0x14C00170u, 0x042B6DF8u, 0x08A00093u, 0x184B6C1Bu,
    0x1B5B6C2Fu, 0x0BB000A7u, 0x073B6DCCu, 0x17D00144u, 0x1E2DB71Au, 0x0EC6DB92u,
    0x024DB6F9u, 0x12A6DA71u, 0x046DB691u, 0x1486DA19u, 0x180DB772u, 0x08E6DBFAu,
    0x011B6DA4u, 0x11F0012Cu, 0x1D7B6C47u, 0x0D9000CFu, 0x0E8000FBu, 0x1E6B6C73u,
    0x12E00118u, 0x020B6D90u, 0x0BF6DBCEu, 0x1B1DB746u, 0x1796DA2Du, 0x077DB6A5u,
    0x07B6DB1Eu, 0x175DB796u, 0x1BD6DAFDu, 0x0B3DB675u, 0x02C0002Bu, 0x122B6CA3u,
    0x1EA001C8u, 0x0E4B6D40u, 0x0D5B6D74u, 0x1DB001FCu, 0x113B6C97u, 0x01D0001Fu,
    0x082DB641u, 0x18C6DAC9u, 0x144DB7A2u, 0x04A6DB2Au, 0x126DB7CAu, 0x0286DB42u,
    0x0E0DB629u, 0x1EE6DAA1u, 0x171B6CFFu, 0x07F00077u, 0x0B7B6D1Cu, 0x1B900194u,
    0x188001A0u, 0x086B6D28u, 0x04E00043u, 0x140B6CCBu, 0x1DF6DA95u, 0x0D1DB61Du,
    0x0196DB76u, 0x117DB7FEu, 0x1EDB6C79u, 0x0E3000F1u, 0x02BB6D9Au, 0x12500112u,
    0x1BADB74Cu, 0x0B46DBC4u, 0x07CDB6AFu, 0x1726DA27u, 0x1436DA13u, 0x04DDB69Bu,
    0x0856DBF0u, 0x18BDB778u, 0x11400126u, 0x01AB6DAEu, 0x0D2000C5u, 0x1DCB6C4Du,
    0x0B0000ADu, 0x1BEB6C25u, 0x1760014Eu, 0x078B6DC6u, 0x0E76DB98u, 0x1E9DB710u,
    0x1216DA7Bu, 0x02FDB6F3u, 0x01EDB6C7u, 0x1106DA4Fu, 0x1D8DB724u, 0x0D66DBACu,
    0x049B6DF2u, 0x1470017Au, 0x18FB6C11u, 0x08100099u, 0x08DB6D22u, 0x183001AAu,
    0x14BB6CC1u, 0x04500049u, 0x0DADB617u, 0x1D46DA9Fu, 0x11CDB7F4u, 0x0126DB7Cu,
    0x0236DB48u, 0x12DDB7C0u, 0x1E56DAABu, 0x0EBDB623u, 0x0740007Du, 0x17AB6CF5u,
    0x1B20019Eu, 0x0BCB6D16u, 0x1D0001F6u, 0x0DEB6D7Eu, 0x01600015u, 0x118B6C9Du,
    0x1876DAC3u, 0x089DB64Bu, 0x0416DB20u, 0x14FDB7A8u, 0x17EDB79Cu, 0x0706DB14u,
    0x0B8DB67Fu, 0x1B66DAF7u, 0x129B6CA9u, 0x02700021u, 0x0EFB6D4Au, 0x1E1001C2u,
    0x0F6DB63Cu, 0x1F86DAB4u, 0x130DB7DFu, 0x03E6DB57u, 0x0A1B6D09u, 0x1AF00181u,
    0x167B6CEAu, 0x06900062u, 0x05800056u, 0x156B6CDEu, 0x19E001B5u, 0x090B6D3Du,
    0x00F6DB63u, 0x101DB7EBu, 0x1C96DA80u, 0x0C7DB608u, 0x1AB6DAE8u, 0x0A5DB660u,
    0x06D6DB0Bu, 0x163DB783u, 0x1FC001DDu, 0x0F2B6D55u, 0x03A0003Eu, 0x134B6CB6u,
    0x105B6C82u, 0x00B0000Au, 0x0C3B6D61u, 0x1CD001E9u, 0x152DB7B7u, 0x05C6DB3Fu,
    0x094DB654u, 0x19A6DADCu, 0x196DB767u, 0x0986DBEFu, 0x050DB684u, 0x15E6DA0Cu,
    0x1C1B6C52u, 0x0CF000DAu, 0x007B6DB1u, 0x10900139u, 0x1380010Du, 0x036B6D85u,
    0x0FE000EEu, 0x1F0B6C66u, 0x16F6DA38u, 0x061DB6B0u, 0x0A96DBDBu, 0x1A7DB753u,
    0x0CB6DBB3u, 0x1C5DB73Bu, 0x10D6DA50u, 0x003DB6D8u, 0x09C00086u, 0x192B6C0Eu,
    0x15A00165u, 0x054B6DEDu, 0x065B6DD9u, 0x16B00151u, 0x1A3B6C3Au, 0x0AD000B2u,
    0x032DB6ECu, 0x13C6DA64u, 0x1F4DB70Fu, 0x0FA6DB87u,
};
inline uint32_t crcFrameTableEx(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFrameTableEx[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class ChannelModeOrdered : uint16_t {
    Duplicate = 0,
    Staged = 4,
    Idle = 2,
    Kinematic = 12,
    Faded = 5,
    Active = 6,
    Visible = 7,
    Ready = 14,
    Evicted = 32,
    Looping = 9,
    Retired = 10,
    Unreliable = 11
};
inline const char* toString(ChannelModeOrdered v) {
    switch (v) {
        case ChannelModeOrdered::Duplicate: return "Duplicate";
        case ChannelModeOrdered::Staged: return "Staged";
        case ChannelModeOrdered::Idle: return "Idle";
        case ChannelModeOrdered::Kinematic: return "Kinematic";
        case ChannelModeOrdered::Faded: return "Faded";
        case ChannelModeOrdered::Active: return "Active";
        case ChannelModeOrdered::Visible: return "Visible";
        case ChannelModeOrdered::Ready: return "Ready";
        case ChannelModeOrdered::Evicted: return "Evicted";
        case ChannelModeOrdered::Looping: return "Looping";
        case ChannelModeOrdered::Retired: return "Retired";
        case ChannelModeOrdered::Unreliable: return "Unreliable";
    }
    return "?";
}

enum class SlotKind : uint16_t {
    OneShot = 0,
    Resolved = 2,
    Looping = 4,
    Ducked = 3,
    Shared = 5,
    Authoritative = 20,
    Unique = 6,
    Late = 14,
    Interpolated = 16,
    Stalled = 18,
    Draining = 21,
    Occluded = 22,
    Active = 48,
    Sleeping = 26,
    Sequenced = 28,
    Evicted = 15,
    Corrected = 64,
    Reliable = 17,
    None = 72,
    Sensor = 38,
    Trigger = 40,
    Static = 23,
    Staged = 24,
    Unreliable = 92,
    Predicted = 25,
    Pending = 50,
    Duplicate = 27,
    Dynamic = 29,
    Ready = 30,
    Faded = 31,
    Muted = 120,
    Dirty = 62,
    Ordered = 32,
    Clean = 33,
    Visible = 68,
    Lost = 35,
    Culled = 73,
    Resident = 37,
    Acked = 39
};
inline const char* toString(SlotKind v) {
    switch (v) {
        case SlotKind::OneShot: return "OneShot";
        case SlotKind::Resolved: return "Resolved";
        case SlotKind::Looping: return "Looping";
        case SlotKind::Ducked: return "Ducked";
        case SlotKind::Shared: return "Shared";
        case SlotKind::Authoritative: return "Authoritative";
        case SlotKind::Unique: return "Unique";
        case SlotKind::Late: return "Late";
        case SlotKind::Interpolated: return "Interpolated";
        case SlotKind::Stalled: return "Stalled";
        case SlotKind::Draining: return "Draining";
        case SlotKind::Occluded: return "Occluded";
        case SlotKind::Active: return "Active";
        case SlotKind::Sleeping: return "Sleeping";
        case SlotKind::Sequenced: return "Sequenced";
        case SlotKind::Evicted: return "Evicted";
        case SlotKind::Corrected: return "Corrected";
        case SlotKind::Reliable: return "Reliable";
        case SlotKind::None: return "None";
        case SlotKind::Sensor: return "Sensor";
        case SlotKind::Trigger: return "Trigger";
        case SlotKind::Static: return "Static";
        case SlotKind::Staged: return "Staged";
        case SlotKind::Unreliable: return "Unreliable";
        case SlotKind::Predicted: return "Predicted";
        case SlotKind::Pending: return "Pending";
        case SlotKind::Duplicate: return "Duplicate";
        case SlotKind::Dynamic: return "Dynamic";
        case SlotKind::Ready: return "Ready";
        case SlotKind::Faded: return "Faded";
        case SlotKind::Muted: return "Muted";
        case SlotKind::Dirty: return "Dirty";
        case SlotKind::Ordered: return "Ordered";
        case SlotKind::Clean: return "Clean";
        case SlotKind::Visible: return "Visible";
        case SlotKind::Lost: return "Lost";
        case SlotKind::Culled: return "Culled";
        case SlotKind::Resident: return "Resident";
        case SlotKind::Acked: return "Acked";
    }
    return "?";
}

inline uint32_t hashPixelMixShared(const void* data, size_t n, uint32_t seed = 0xD04F0761u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9491CEB3u; k = (k << 16) | (k >> 16); k *= 0xD4B330C5u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x2C54C46Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9491CEB3u; t = (t << 16) | (t >> 16); t *= 0xD4B330C5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// InputTable: reflected CRC table for polynomial 0x749A5A03.
static const uint32_t kInputTable[256] = {
    0x00000000u, 0x4636C43Eu, 0x65593C7Bu, 0x236FF845u, 0x2386CCF1u, 0x65B008CFu,
    0x46DFF08Au, 0x00E934B4u, 0x470D99E2u, 0x013B5DDCu, 0x2254A599u, 0x646261A7u,
    0x648B5513u, 0x22BD912Du, 0x01D26968u, 0x47E4AD56u, 0x672F87C3u, 0x211943FDu,
    0x0276BBB8u, 0x44407F86u, 0x44A94B32u, 0x029F8F0Cu, 0x21F07749u, 0x67C6B377u,
    0x20221E21u, 0x6614DA1Fu, 0x457B225Au, 0x034DE664u, 0x03A4D2D0u, 0x459216EEu,
    0x66FDEEABu, 0x20CB2A95u, 0x276BBB81u, 0x615D7FBFu, 0x423287FAu, 0x040443C4u,
    0x04ED7770u, 0x42DBB34Eu, 0x61B44B0Bu, 0x27828F35u, 0x60662263u, 0x2650E65Du,
    0x053F1E18u, 0x4309DA26u, 0x43E0EE92u, 0x05D62AACu, 0x26B9D2E9u, 0x608F16D7u,
    0x40443C42u, 0x0672F87Cu, 0x251D0039u, 0x632BC407u, 0x63C2F0B3u, 0x25F4348Du,
    0x069BCCC8u, 0x40AD08F6u, 0x0749A5A0u, 0x417F619Eu, 0x621099DBu, 0x24265DE5u,
    0x24CF6951u, 0x62F9AD6Fu, 0x4196552Au, 0x07A09114u, 0x4ED77702u, 0x08E1B33Cu,
    0x2B8E4B79u, 0x6DB88F47u, 0x6D51BBF3u, 0x2B677FCDu, 0x08088788u, 0x4E3E43B6u,
    0x09DAEEE0u, 0x4FEC2ADEu, 0x6C83D29Bu, 0x2AB516A5u, 0x2A5C2211u, 0x6C6AE62Fu,
    0x4F051E6Au, 0x0933DA54u, 0x29F8F0C1u, 0x6FCE34FFu, 0x4CA1CCBAu, 0x0A970884u,
    0x0A7E3C30u, 0x4C48F80Eu, 0x6F27004Bu, 0x2911C475u, 0x6EF56923u, 0x28C3AD1Du,
    0x0BAC5558u, 0x4D9A9166u, 0x4D73A5D2u, 0x0B4561ECu, 0x282A99A9u, 0x6E1C5D97u,
    0x69BCCC83u, 0x2F8A08BDu, 0x0CE5F0F8u, 0x4AD334C6u, 0x4A3A0072u, 0x0C0CC44Cu,
    0x2F633C09u, 0x6955F837u, 0x2EB15561u, 0x6887915Fu, 0x4BE8691Au, 0x0DDEAD24u,
    0x0D379990u, 0x4B015DAEu, 0x686EA5EBu, 0x2E5861D5u, 0x0E934B40u, 0x48A58F7Eu,
    0x6BCA773Bu, 0x2DFCB305u, 0x2D1587B1u, 0x6B23438Fu, 0x484CBBCAu, 0x0E7A7FF4u,
    0x499ED2A2u, 0x0FA8169Cu, 0x2CC7EED9u, 0x6AF12AE7u, 0x6A181E53u, 0x2C2EDA6Du,
    0x0F412228u, 0x4977E616u, 0x749A5A03u, 0x32AC9E3Du, 0x11C36678u, 0x57F5A246u,
    0x571C96F2u, 0x112A52CCu, 0x3245AA89u, 0x74736EB7u, 0x3397C3E1u, 0x75A107DFu,
    0x56CEFF9Au, 0x10F83BA4u, 0x10110F10u, 0x5627CB2Eu, 0x7548336Bu, 0x337EF755u,
    0x13B5DDC0u, 0x558319FEu, 0x76ECE1BBu, 0x30DA2585u, 0x30331131u, 0x7605D50Fu,
    0x556A2D4Au, 0x135CE974u, 0x54B84422u, 0x128E801Cu, 0x31E17859u, 0x77D7BC67u,
    0x773E88D3u, 0x31084CEDu, 0x1267B4A8u, 0x54517096u, 0x53F1E182u, 0x15C725BCu,
    0x36A8DDF9u, 0x709E19C7u, 0x70772D73u, 0x3641E94Du, 0x152E1108u, 0x5318D536u,
    0x14FC7860u, 0x52CABC5Eu, 0x71A5441Bu, 0x37938025u, 0x377AB491u, 0x714C70AFu,
    0x522388EAu, 0x14154CD4u, 0x34DE6641u, 0x72E8A27Fu, 0x51875A3Au, 0x17B19E04u,
    0x1758AAB0u, 0x516E6E8Eu, 0x720196CBu, 0x343752F5u, 0x73D3FFA3u, 0x35E53B9Du,
    0x168AC3D8u, 0x50BC07E6u, 0x50553352u, 0x1663F76Cu, 0x350C0F29u, 0x733ACB17u,
    0x3A4D2D01u, 0x7C7BE93Fu, 0x5F14117Au, 0x1922D544u, 0x19CBE1F0u, 0x5FFD25CEu,
    0x7C92DD8Bu, 0x3AA419B5u, 0x7D40B4E3u, 0x3B7670DDu, 0x18198898u, 0x5E2F4CA6u,
    0x5EC67812u, 0x18F0BC2Cu, 0x3B9F4469u, 0x7DA98057u, 0x5D62AAC2u, 0x1B546EFCu,
    0x383B96B9u, 0x7E0D5287u, 0x7EE46633u, 0x38D2A20Du, 0x1BBD5A48u, 0x5D8B9E76u,
    0x1A6F3320u, 0x5C59F71Eu, 0x7F360F5Bu, 0x3900CB65u, 0x39E9FFD1u, 0x7FDF3BEFu,
    0x5CB0C3AAu, 0x1A860794u, 0x1D269680u, 0x5B1052BEu, 0x787FAAFBu, 0x3E496EC5u,
    0x3EA05A71u, 0x78969E4Fu, 0x5BF9660Au, 0x1DCFA234u, 0x5A2B0F62u, 0x1C1DCB5Cu,
    0x3F723319u, 0x7944F727u, 0x79ADC393u, 0x3F9B07ADu, 0x1CF4FFE8u, 0x5AC23BD6u,
    0x7A091143u, 0x3C3FD57Du, 0x1F502D38u, 0x5966E906u, 0x598FDDB2u, 0x1FB9198Cu,
    0x3CD6E1C9u, 0x7AE025F7u, 0x3D0488A1u, 0x7B324C9Fu, 0x585DB4DAu, 0x1E6B70E4u,
    0x1E824450u, 0x58B4806Eu, 0x7BDB782Bu, 0x3DEDBC15u,
};
inline uint32_t crcInputTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kInputTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashHandleMix(const void* data, size_t n, uint32_t seed = 0xE5C724CFu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xAD74A39Fu; k = (k << 16) | (k >> 16); k *= 0x8FBB9E49u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x24F8B4C2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xAD74A39Fu; t = (t << 16) | (t >> 16); t *= 0x8FBB9E49u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashBucketMixStable(const void* data, size_t n, uint32_t seed = 0x325A0EE8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xECC0D9C3u; k = (k << 16) | (k >> 16); k *= 0xEEE71D23u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x7C85CDF3u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xECC0D9C3u; t = (t << 16) | (t >> 16); t *= 0xEEE71D23u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BatchSink: ring of formatted log records; oldest overwritten when full.
class BatchSink {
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

} // namespace ath::render
