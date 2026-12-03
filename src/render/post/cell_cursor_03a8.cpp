// src/render/post/cell_cursor_03a8.cpp
// ath engine 41.30-beta -- render/post
#include <cstdlib>
#include <array>
#include <cmath>
#include <utility>
#include <algorithm>
#include <memory>
#include <cstddef>
#include <atomic>
#include <cstdint>

namespace ath::render {

static constexpr const char* kBuild_03a8 = "41.30-beta";

// TileVecSparse: 3-component vector helpers.
struct TileVecSparse { float x, y, z; };
inline TileVecSparse operator+(TileVecSparse a, TileVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TileVecSparse operator-(TileVecSparse a, TileVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TileVecSparse operator*(TileVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TileVecSparse a, TileVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TileVecSparse cross(TileVecSparse a, TileVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TileVecSparse a) { return std::sqrt(dot(a, a)); }
inline TileVecSparse normalize(TileVecSparse a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TileVecSparse{0, 0, 0}; }
inline TileVecSparse lerp(TileVecSparse a, TileVecSparse b, float t) { return a + (b - a) * t; }

enum class GlyphMode : uint16_t {
    Predicted = 0,
    Stalled = 2,
    Acked = 4,
    Staged = 3,
    Clean = 16,
    Sensor = 20,
    Resolved = 6,
    Idle = 7,
    Interpolated = 8,
    Kinematic = 9,
    Corrected = 10,
    Ready = 22,
    Locked = 24,
    Closed = 13,
    Queued = 14,
    Dirty = 15,
    Reliable = 17,
    Visible = 18,
    Ducked = 19,
    Awake = 21,
    Open = 23,
    Culled = 25,
    Occluded = 88,
    Ordered = 46,
    Pending = 96,
    Unique = 100,
    Dynamic = 52,
    Resident = 54,
    None = 28,
    Static = 29
};
inline const char* toString(GlyphMode v) {
    switch (v) {
        case GlyphMode::Predicted: return "Predicted";
        case GlyphMode::Stalled: return "Stalled";
        case GlyphMode::Acked: return "Acked";
        case GlyphMode::Staged: return "Staged";
        case GlyphMode::Clean: return "Clean";
        case GlyphMode::Sensor: return "Sensor";
        case GlyphMode::Resolved: return "Resolved";
        case GlyphMode::Idle: return "Idle";
        case GlyphMode::Interpolated: return "Interpolated";
        case GlyphMode::Kinematic: return "Kinematic";
        case GlyphMode::Corrected: return "Corrected";
        case GlyphMode::Ready: return "Ready";
        case GlyphMode::Locked: return "Locked";
        case GlyphMode::Closed: return "Closed";
        case GlyphMode::Queued: return "Queued";
        case GlyphMode::Dirty: return "Dirty";
        case GlyphMode::Reliable: return "Reliable";
        case GlyphMode::Visible: return "Visible";
        case GlyphMode::Ducked: return "Ducked";
        case GlyphMode::Awake: return "Awake";
        case GlyphMode::Open: return "Open";
        case GlyphMode::Culled: return "Culled";
        case GlyphMode::Occluded: return "Occluded";
        case GlyphMode::Ordered: return "Ordered";
        case GlyphMode::Pending: return "Pending";
        case GlyphMode::Unique: return "Unique";
        case GlyphMode::Dynamic: return "Dynamic";
        case GlyphMode::Resident: return "Resident";
        case GlyphMode::None: return "None";
        case GlyphMode::Static: return "Static";
    }
    return "?";
}

inline uint32_t hashChannelMix(const void* data, size_t n, uint32_t seed = 0xA22A4014u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7FDB1085u; k = (k << 12) | (k >> 20); k *= 0x97899993u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x9570AB67u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7FDB1085u; t = (t << 12) | (t >> 20); t *= 0x97899993u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LaneRegistry: generation-counted resource handles for frame-graph passes.
struct HandleLaneRegistry { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class LaneRegistry {
public:
    HandleLaneRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleLaneRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleLaneRegistry h) {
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

inline uint32_t hashCellMix(const void* data, size_t n, uint32_t seed = 0x69B0A973u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC2A7ABA7u; k = (k << 13) | (k >> 19); k *= 0x88BE7A91u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x862E8BE9u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC2A7ABA7u; t = (t << 13) | (t >> 19); t *= 0x88BE7A91u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LayerVecOrdered: 3-component vector helpers.
struct LayerVecOrdered { float x, y, z; };
inline LayerVecOrdered operator+(LayerVecOrdered a, LayerVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVecOrdered operator-(LayerVecOrdered a, LayerVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVecOrdered operator*(LayerVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVecOrdered a, LayerVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVecOrdered cross(LayerVecOrdered a, LayerVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVecOrdered a) { return std::sqrt(dot(a, a)); }
inline LayerVecOrdered normalize(LayerVecOrdered a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : LayerVecOrdered{0, 0, 0}; }
inline LayerVecOrdered lerp(LayerVecOrdered a, LayerVecOrdered b, float t) { return a + (b - a) * t; }

inline uint32_t hashSlotMix(const void* data, size_t n, uint32_t seed = 0xD3520DB4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2C8D7E03u; k = (k << 11) | (k >> 21); k *= 0x08431C65u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xFCAAEA1Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2C8D7E03u; t = (t << 11) | (t >> 21); t *= 0x08431C65u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PacketVec: 3-component vector helpers.
struct PacketVec { float x, y, z; };
inline PacketVec operator+(PacketVec a, PacketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PacketVec operator-(PacketVec a, PacketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PacketVec operator*(PacketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PacketVec a, PacketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PacketVec cross(PacketVec a, PacketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PacketVec a) { return std::sqrt(dot(a, a)); }
inline PacketVec normalize(PacketVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : PacketVec{0, 0, 0}; }
inline PacketVec lerp(PacketVec a, PacketVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashFenceMix(const void* data, size_t n, uint32_t seed = 0xAB277EE4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x24D2A1E7u; k = (k << 14) | (k >> 18); k *= 0xB502B4D7u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x10A76E3Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x24D2A1E7u; t = (t << 14) | (t >> 18); t *= 0xB502B4D7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashContactMix(const void* data, size_t n, uint32_t seed = 0xDEDB79FCu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3889A177u; k = (k << 11) | (k >> 21); k *= 0x263AB773u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x797BB7C1u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3889A177u; t = (t << 11) | (t >> 21); t *= 0x263AB773u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EpochRegistrySparse: generation-counted resource handles for frame-graph passes.
struct HandleEpochRegistrySparse { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class EpochRegistrySparse {
public:
    HandleEpochRegistrySparse create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleEpochRegistrySparse h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleEpochRegistrySparse h) {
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

enum class FenceState : uint16_t {
    Dynamic = 0,
    Looping = 2,
    Open = 8,
    Acked = 3,
    Culled = 16,
    Sequenced = 10,
    Unique = 24,
    Sensor = 28,
    Active = 32,
    Visible = 9,
    Interpolated = 40,
    Draining = 44,
    Resolved = 25,
    Duplicate = 52,
    Idle = 29,
    Muted = 60,
    Ducked = 33,
    Predicted = 17,
    Lost = 72,
    Ordered = 38
};
inline const char* toString(FenceState v) {
    switch (v) {
        case FenceState::Dynamic: return "Dynamic";
        case FenceState::Looping: return "Looping";
        case FenceState::Open: return "Open";
        case FenceState::Acked: return "Acked";
        case FenceState::Culled: return "Culled";
        case FenceState::Sequenced: return "Sequenced";
        case FenceState::Unique: return "Unique";
        case FenceState::Sensor: return "Sensor";
        case FenceState::Active: return "Active";
        case FenceState::Visible: return "Visible";
        case FenceState::Interpolated: return "Interpolated";
        case FenceState::Draining: return "Draining";
        case FenceState::Resolved: return "Resolved";
        case FenceState::Duplicate: return "Duplicate";
        case FenceState::Idle: return "Idle";
        case FenceState::Muted: return "Muted";
        case FenceState::Ducked: return "Ducked";
        case FenceState::Predicted: return "Predicted";
        case FenceState::Lost: return "Lost";
        case FenceState::Ordered: return "Ordered";
    }
    return "?";
}

inline uint32_t hashEpochMix(const void* data, size_t n, uint32_t seed = 0xF7B85FC6u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x1DEBD009u; k = (k << 12) | (k >> 20); k *= 0x1598E401u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xDBF34472u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x1DEBD009u; t = (t << 12) | (t >> 20); t *= 0x1598E401u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashInputMix(const void* data, size_t n, uint32_t seed = 0x9042BE07u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE1A80133u; k = (k << 15) | (k >> 17); k *= 0xC8CBD28Bu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x63642851u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE1A80133u; t = (t << 15) | (t >> 17); t *= 0xC8CBD28Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashProbeMix(const void* data, size_t n, uint32_t seed = 0x8C8A8170u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x65182DDDu; k = (k << 11) | (k >> 21); k *= 0x8E9AED31u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xAB4F34ABu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x65182DDDu; t = (t << 11) | (t >> 21); t *= 0x8E9AED31u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class ShardKindMt : uint16_t {
    Reliable = 0,
    Clean = 1,
    Ducked = 2,
    Interpolated = 6,
    Awake = 16,
    Staged = 5,
    OneShot = 7,
    Muted = 28,
    Lost = 8,
    Looping = 18,
    Retired = 10,
    Queued = 44,
    Dirty = 12,
    Trigger = 13,
    Pending = 14,
    Sensor = 60,
    Static = 32,
    None = 34,
    Occluded = 19,
    Late = 20,
    Acked = 21,
    Authoritative = 22,
    Resident = 23,
    Ready = 24,
    Draining = 25,
    Sequenced = 100,
    Resolved = 26,
    Visible = 27,
    Kinematic = 112,
    Shared = 29,
    Evicted = 120,
    Duplicate = 124,
    Stalled = 128,
    Faded = 66,
    Idle = 136,
    Dynamic = 140
};
inline const char* toString(ShardKindMt v) {
    switch (v) {
        case ShardKindMt::Reliable: return "Reliable";
        case ShardKindMt::Clean: return "Clean";
        case ShardKindMt::Ducked: return "Ducked";
        case ShardKindMt::Interpolated: return "Interpolated";
        case ShardKindMt::Awake: return "Awake";
        case ShardKindMt::Staged: return "Staged";
        case ShardKindMt::OneShot: return "OneShot";
        case ShardKindMt::Muted: return "Muted";
        case ShardKindMt::Lost: return "Lost";
        case ShardKindMt::Looping: return "Looping";
        case ShardKindMt::Retired: return "Retired";
        case ShardKindMt::Queued: return "Queued";
        case ShardKindMt::Dirty: return "Dirty";
        case ShardKindMt::Trigger: return "Trigger";
        case ShardKindMt::Pending: return "Pending";
        case ShardKindMt::Sensor: return "Sensor";
        case ShardKindMt::Static: return "Static";
        case ShardKindMt::None: return "None";
        case ShardKindMt::Occluded: return "Occluded";
        case ShardKindMt::Late: return "Late";
        case ShardKindMt::Acked: return "Acked";
        case ShardKindMt::Authoritative: return "Authoritative";
        case ShardKindMt::Resident: return "Resident";
        case ShardKindMt::Ready: return "Ready";
        case ShardKindMt::Draining: return "Draining";
        case ShardKindMt::Sequenced: return "Sequenced";
        case ShardKindMt::Resolved: return "Resolved";
        case ShardKindMt::Visible: return "Visible";
        case ShardKindMt::Kinematic: return "Kinematic";
        case ShardKindMt::Shared: return "Shared";
        case ShardKindMt::Evicted: return "Evicted";
        case ShardKindMt::Duplicate: return "Duplicate";
        case ShardKindMt::Stalled: return "Stalled";
        case ShardKindMt::Faded: return "Faded";
        case ShardKindMt::Idle: return "Idle";
        case ShardKindMt::Dynamic: return "Dynamic";
    }
    return "?";
}

enum class EpochState : uint16_t {
    Occluded = 0,
    Sequenced = 4,
    Reliable = 2,
    OneShot = 3,
    Corrected = 16,
    Unique = 20,
    Retired = 12,
    Looping = 28,
    Awake = 8,
    None = 18,
    Pending = 10,
    Interpolated = 11,
    Active = 48,
    Duplicate = 26,
    Open = 56,
    Shared = 30,
    Dynamic = 64,
    Streaming = 17,
    Closed = 19,
    Culled = 38,
    Clean = 40,
    Predicted = 84,
    Resident = 88,
    Trigger = 23,
    Faded = 24,
    Ordered = 50,
    Unreliable = 52,
    Static = 108,
    Late = 57,
    Ducked = 58,
    Sleeping = 120,
    Lost = 124
};
inline const char* toString(EpochState v) {
    switch (v) {
        case EpochState::Occluded: return "Occluded";
        case EpochState::Sequenced: return "Sequenced";
        case EpochState::Reliable: return "Reliable";
        case EpochState::OneShot: return "OneShot";
        case EpochState::Corrected: return "Corrected";
        case EpochState::Unique: return "Unique";
        case EpochState::Retired: return "Retired";
        case EpochState::Looping: return "Looping";
        case EpochState::Awake: return "Awake";
        case EpochState::None: return "None";
        case EpochState::Pending: return "Pending";
        case EpochState::Interpolated: return "Interpolated";
        case EpochState::Active: return "Active";
        case EpochState::Duplicate: return "Duplicate";
        case EpochState::Open: return "Open";
        case EpochState::Shared: return "Shared";
        case EpochState::Dynamic: return "Dynamic";
        case EpochState::Streaming: return "Streaming";
        case EpochState::Closed: return "Closed";
        case EpochState::Culled: return "Culled";
        case EpochState::Clean: return "Clean";
        case EpochState::Predicted: return "Predicted";
        case EpochState::Resident: return "Resident";
        case EpochState::Trigger: return "Trigger";
        case EpochState::Faded: return "Faded";
        case EpochState::Ordered: return "Ordered";
        case EpochState::Unreliable: return "Unreliable";
        case EpochState::Static: return "Static";
        case EpochState::Late: return "Late";
        case EpochState::Ducked: return "Ducked";
        case EpochState::Sleeping: return "Sleeping";
        case EpochState::Lost: return "Lost";
    }
    return "?";
}

// BoneSink: ring of formatted log records; oldest overwritten when full.
class BoneSink {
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

enum class ContactState : uint16_t {
    Duplicate = 0,
    Looping = 1,
    Evicted = 8,
    Predicted = 3,
    Authoritative = 4,
    Active = 20,
    Sequenced = 6,
    Ordered = 14,
    Idle = 16,
    Resident = 9,
    Dirty = 10,
    Late = 11,
    Retired = 12,
    Occluded = 26,
    Closed = 56,
    Trigger = 60,
    Queued = 32,
    Streaming = 34,
    Stalled = 18,
    Draining = 19,
    Kinematic = 21,
    Acked = 22,
    Unreliable = 88,
    Static = 92,
    Visible = 24,
    Ducked = 100,
    OneShot = 104,
    Locked = 108,
    Awake = 57,
    Dynamic = 58,
    Clean = 120,
    Corrected = 31,
    Faded = 128,
    Shared = 132,
    Muted = 35,
    Interpolated = 36
};
inline const char* toString(ContactState v) {
    switch (v) {
        case ContactState::Duplicate: return "Duplicate";
        case ContactState::Looping: return "Looping";
        case ContactState::Evicted: return "Evicted";
        case ContactState::Predicted: return "Predicted";
        case ContactState::Authoritative: return "Authoritative";
        case ContactState::Active: return "Active";
        case ContactState::Sequenced: return "Sequenced";
        case ContactState::Ordered: return "Ordered";
        case ContactState::Idle: return "Idle";
        case ContactState::Resident: return "Resident";
        case ContactState::Dirty: return "Dirty";
        case ContactState::Late: return "Late";
        case ContactState::Retired: return "Retired";
        case ContactState::Occluded: return "Occluded";
        case ContactState::Closed: return "Closed";
        case ContactState::Trigger: return "Trigger";
        case ContactState::Queued: return "Queued";
        case ContactState::Streaming: return "Streaming";
        case ContactState::Stalled: return "Stalled";
        case ContactState::Draining: return "Draining";
        case ContactState::Kinematic: return "Kinematic";
        case ContactState::Acked: return "Acked";
        case ContactState::Unreliable: return "Unreliable";
        case ContactState::Static: return "Static";
        case ContactState::Visible: return "Visible";
        case ContactState::Ducked: return "Ducked";
        case ContactState::OneShot: return "OneShot";
        case ContactState::Locked: return "Locked";
        case ContactState::Awake: return "Awake";
        case ContactState::Dynamic: return "Dynamic";
        case ContactState::Clean: return "Clean";
        case ContactState::Corrected: return "Corrected";
        case ContactState::Faded: return "Faded";
        case ContactState::Shared: return "Shared";
        case ContactState::Muted: return "Muted";
        case ContactState::Interpolated: return "Interpolated";
    }
    return "?";
}

} // namespace ath::render
