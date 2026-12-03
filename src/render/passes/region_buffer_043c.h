// src/render/passes/region_buffer_043c.h
// ath engine 41.30-beta -- render/passes
#pragma once
#include <functional>
#include <condition_variable>
#include <cstddef>
#include <cmath>
#include <mutex>
#include <utility>
#include <string>
#include "ath/core/handle_heap_0390.h"

namespace ath::render {

static constexpr const char* kBuild_043c = "41.30-beta";

// ReplicaVec: 3-component vector helpers.
struct ReplicaVec { float x, y, z; };
inline ReplicaVec operator+(ReplicaVec a, ReplicaVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVec operator-(ReplicaVec a, ReplicaVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVec operator*(ReplicaVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVec a, ReplicaVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVec cross(ReplicaVec a, ReplicaVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVec a) { return std::sqrt(dot(a, a)); }
inline ReplicaVec normalize(ReplicaVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ReplicaVec{0, 0, 0}; }
inline ReplicaVec lerp(ReplicaVec a, ReplicaVec b, float t) { return a + (b - a) * t; }

enum class CursorModeDense : uint16_t {
    Active = 0,
    Streaming = 2,
    Retired = 8,
    Shared = 12,
    Acked = 16,
    Ducked = 20,
    Ordered = 6,
    Corrected = 14,
    Unreliable = 9,
    Evicted = 18,
    Lost = 40,
    Draining = 22,
    Awake = 24,
    Pending = 26,
    Unique = 56,
    Authoritative = 30,
    Dynamic = 64,
    Resident = 68,
    Dirty = 72,
    Staged = 38,
    Faded = 80,
    Open = 42,
    Kinematic = 44,
    Muted = 46,
    Locked = 25,
    Predicted = 27,
    Sequenced = 52
};
inline const char* toString(CursorModeDense v) {
    switch (v) {
        case CursorModeDense::Active: return "Active";
        case CursorModeDense::Streaming: return "Streaming";
        case CursorModeDense::Retired: return "Retired";
        case CursorModeDense::Shared: return "Shared";
        case CursorModeDense::Acked: return "Acked";
        case CursorModeDense::Ducked: return "Ducked";
        case CursorModeDense::Ordered: return "Ordered";
        case CursorModeDense::Corrected: return "Corrected";
        case CursorModeDense::Unreliable: return "Unreliable";
        case CursorModeDense::Evicted: return "Evicted";
        case CursorModeDense::Lost: return "Lost";
        case CursorModeDense::Draining: return "Draining";
        case CursorModeDense::Awake: return "Awake";
        case CursorModeDense::Pending: return "Pending";
        case CursorModeDense::Unique: return "Unique";
        case CursorModeDense::Authoritative: return "Authoritative";
        case CursorModeDense::Dynamic: return "Dynamic";
        case CursorModeDense::Resident: return "Resident";
        case CursorModeDense::Dirty: return "Dirty";
        case CursorModeDense::Staged: return "Staged";
        case CursorModeDense::Faded: return "Faded";
        case CursorModeDense::Open: return "Open";
        case CursorModeDense::Kinematic: return "Kinematic";
        case CursorModeDense::Muted: return "Muted";
        case CursorModeDense::Locked: return "Locked";
        case CursorModeDense::Predicted: return "Predicted";
        case CursorModeDense::Sequenced: return "Sequenced";
    }
    return "?";
}

// CellVec: 3-component vector helpers.
struct CellVec { float x, y, z; };
inline CellVec operator+(CellVec a, CellVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVec operator-(CellVec a, CellVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVec operator*(CellVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVec a, CellVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVec cross(CellVec a, CellVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVec a) { return std::sqrt(dot(a, a)); }
inline CellVec normalize(CellVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : CellVec{0, 0, 0}; }
inline CellVec lerp(CellVec a, CellVec b, float t) { return a + (b - a) * t; }

// LaneRegistrySparse: generation-counted resource handles for frame-graph passes.
struct HandleLaneRegistrySparse { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class LaneRegistrySparse {
public:
    HandleLaneRegistrySparse create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleLaneRegistrySparse h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleLaneRegistrySparse h) {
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

// RegionVecEx: 3-component vector helpers.
struct RegionVecEx { float x, y, z; };
inline RegionVecEx operator+(RegionVecEx a, RegionVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVecEx operator-(RegionVecEx a, RegionVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVecEx operator*(RegionVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVecEx a, RegionVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVecEx cross(RegionVecEx a, RegionVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVecEx a) { return std::sqrt(dot(a, a)); }
inline RegionVecEx normalize(RegionVecEx a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : RegionVecEx{0, 0, 0}; }
inline RegionVecEx lerp(RegionVecEx a, RegionVecEx b, float t) { return a + (b - a) * t; }

inline uint32_t hashIslandMix(const void* data, size_t n, uint32_t seed = 0x45A48E71u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xCCCC13B7u; k = (k << 16) | (k >> 16); k *= 0x6F9F9E31u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x200313A0u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xCCCC13B7u; t = (t << 16) | (t >> 16); t *= 0x6F9F9E31u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashAnchorMixFast(const void* data, size_t n, uint32_t seed = 0x188648BBu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF3714069u; k = (k << 12) | (k >> 20); k *= 0x26219A93u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xCEFE8451u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF3714069u; t = (t << 12) | (t >> 20); t *= 0x26219A93u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class NodeMode : uint16_t {
    Reliable = 0,
    Culled = 2,
    Occluded = 3,
    Evicted = 6,
    OneShot = 4,
    Ready = 5,
    Trigger = 24,
    Unreliable = 7,
    Streaming = 16,
    Corrected = 9,
    Dirty = 40,
    Idle = 44,
    Pending = 48,
    Open = 52,
    Unique = 28,
    Retired = 15,
    Looping = 32,
    Ducked = 34,
    Muted = 36,
    Stalled = 19,
    Kinematic = 20,
    Staged = 21,
    Sleeping = 88,
    Predicted = 23,
    None = 25,
    Shared = 100
};
inline const char* toString(NodeMode v) {
    switch (v) {
        case NodeMode::Reliable: return "Reliable";
        case NodeMode::Culled: return "Culled";
        case NodeMode::Occluded: return "Occluded";
        case NodeMode::Evicted: return "Evicted";
        case NodeMode::OneShot: return "OneShot";
        case NodeMode::Ready: return "Ready";
        case NodeMode::Trigger: return "Trigger";
        case NodeMode::Unreliable: return "Unreliable";
        case NodeMode::Streaming: return "Streaming";
        case NodeMode::Corrected: return "Corrected";
        case NodeMode::Dirty: return "Dirty";
        case NodeMode::Idle: return "Idle";
        case NodeMode::Pending: return "Pending";
        case NodeMode::Open: return "Open";
        case NodeMode::Unique: return "Unique";
        case NodeMode::Retired: return "Retired";
        case NodeMode::Looping: return "Looping";
        case NodeMode::Ducked: return "Ducked";
        case NodeMode::Muted: return "Muted";
        case NodeMode::Stalled: return "Stalled";
        case NodeMode::Kinematic: return "Kinematic";
        case NodeMode::Staged: return "Staged";
        case NodeMode::Sleeping: return "Sleeping";
        case NodeMode::Predicted: return "Predicted";
        case NodeMode::None: return "None";
        case NodeMode::Shared: return "Shared";
    }
    return "?";
}

// PacketVec: 3-component vector helpers.
struct PacketVec { float x, y, z; };
inline PacketVec operator+(PacketVec a, PacketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PacketVec operator-(PacketVec a, PacketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PacketVec operator*(PacketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PacketVec a, PacketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PacketVec cross(PacketVec a, PacketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PacketVec a) { return std::sqrt(dot(a, a)); }
inline PacketVec normalize(PacketVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : PacketVec{0, 0, 0}; }
inline PacketVec lerp(PacketVec a, PacketVec b, float t) { return a + (b - a) * t; }

// VoiceVec: 3-component vector helpers.
struct VoiceVec { float x, y, z; };
inline VoiceVec operator+(VoiceVec a, VoiceVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline VoiceVec operator-(VoiceVec a, VoiceVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline VoiceVec operator*(VoiceVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(VoiceVec a, VoiceVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline VoiceVec cross(VoiceVec a, VoiceVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(VoiceVec a) { return std::sqrt(dot(a, a)); }
inline VoiceVec normalize(VoiceVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : VoiceVec{0, 0, 0}; }
inline VoiceVec lerp(VoiceVec a, VoiceVec b, float t) { return a + (b - a) * t; }

// InputRegistryPacked: generation-counted resource handles for frame-graph passes.
struct HandleInputRegistryPacked { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class InputRegistryPacked {
public:
    HandleInputRegistryPacked create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleInputRegistryPacked h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleInputRegistryPacked h) {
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

// BatchRegistry: generation-counted resource handles for frame-graph passes.
struct HandleBatchRegistry { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class BatchRegistry {
public:
    HandleBatchRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleBatchRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleBatchRegistry h) {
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

enum class IslandStateStable : uint16_t {
    Acked = 0,
    Unreliable = 1,
    Stalled = 2,
    Shared = 12,
    Late = 16,
    Dirty = 5,
    Dynamic = 24,
    Sequenced = 7,
    Corrected = 17,
    Visible = 9,
    Ready = 10,
    Evicted = 44,
    Resident = 13,
    Sensor = 26,
    Open = 14,
    Reliable = 15,
    Trigger = 32,
    Idle = 18,
    None = 72,
    Looping = 19,
    Interpolated = 40,
    Lost = 42,
    Resolved = 22,
    Static = 23,
    Occluded = 25,
    Muted = 100,
    Draining = 104,
    Closed = 54,
    Pending = 28,
    Authoritative = 29,
    Sleeping = 120,
    Ducked = 31,
    Active = 33,
    Faded = 132,
    Duplicate = 68,
    Queued = 140
};
inline const char* toString(IslandStateStable v) {
    switch (v) {
        case IslandStateStable::Acked: return "Acked";
        case IslandStateStable::Unreliable: return "Unreliable";
        case IslandStateStable::Stalled: return "Stalled";
        case IslandStateStable::Shared: return "Shared";
        case IslandStateStable::Late: return "Late";
        case IslandStateStable::Dirty: return "Dirty";
        case IslandStateStable::Dynamic: return "Dynamic";
        case IslandStateStable::Sequenced: return "Sequenced";
        case IslandStateStable::Corrected: return "Corrected";
        case IslandStateStable::Visible: return "Visible";
        case IslandStateStable::Ready: return "Ready";
        case IslandStateStable::Evicted: return "Evicted";
        case IslandStateStable::Resident: return "Resident";
        case IslandStateStable::Sensor: return "Sensor";
        case IslandStateStable::Open: return "Open";
        case IslandStateStable::Reliable: return "Reliable";
        case IslandStateStable::Trigger: return "Trigger";
        case IslandStateStable::Idle: return "Idle";
        case IslandStateStable::None: return "None";
        case IslandStateStable::Looping: return "Looping";
        case IslandStateStable::Interpolated: return "Interpolated";
        case IslandStateStable::Lost: return "Lost";
        case IslandStateStable::Resolved: return "Resolved";
        case IslandStateStable::Static: return "Static";
        case IslandStateStable::Occluded: return "Occluded";
        case IslandStateStable::Muted: return "Muted";
        case IslandStateStable::Draining: return "Draining";
        case IslandStateStable::Closed: return "Closed";
        case IslandStateStable::Pending: return "Pending";
        case IslandStateStable::Authoritative: return "Authoritative";
        case IslandStateStable::Sleeping: return "Sleeping";
        case IslandStateStable::Ducked: return "Ducked";
        case IslandStateStable::Active: return "Active";
        case IslandStateStable::Faded: return "Faded";
        case IslandStateStable::Duplicate: return "Duplicate";
        case IslandStateStable::Queued: return "Queued";
    }
    return "?";
}

inline uint32_t hashRegionMixFast(const void* data, size_t n, uint32_t seed = 0x67F6AEC4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xBAE0D559u; k = (k << 15) | (k >> 17); k *= 0x27B638F9u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x2DBA51E0u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xBAE0D559u; t = (t << 15) | (t >> 17); t *= 0x27B638F9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashLaneMix(const void* data, size_t n, uint32_t seed = 0x58C3AB4Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF3C0D079u; k = (k << 13) | (k >> 19); k *= 0x2D0F5CA1u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x17CDE486u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF3C0D079u; t = (t << 13) | (t >> 19); t *= 0x2D0F5CA1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// HandleTable: reflected CRC table for polynomial 0x98720AD3.
static const uint32_t kHandleTable[256] = {
    0x00000000u, 0xEB8FC0C7u, 0xE7FB9429u, 0x0C7454EEu, 0xFF133DF5u, 0x149CFD32u,
    0x18E8A9DCu, 0xF367691Bu, 0xCEC26E4Du, 0x254DAE8Au, 0x2939FA64u, 0xC2B63AA3u,
    0x31D153B8u, 0xDA5E937Fu, 0xD62AC791u, 0x3DA50756u, 0xAD60C93Du, 0x46EF09FAu,
    0x4A9B5D14u, 0xA1149DD3u, 0x5273F4C8u, 0xB9FC340Fu, 0xB58860E1u, 0x5E07A026u,
    0x63A2A770u, 0x882D67B7u, 0x84593359u, 0x6FD6F39Eu, 0x9CB19A85u, 0x773E5A42u,
    0x7B4A0EACu, 0x90C5CE6Bu, 0x6A2587DDu, 0x81AA471Au, 0x8DDE13F4u, 0x6651D333u,
    0x9536BA28u, 0x7EB97AEFu, 0x72CD2E01u, 0x9942EEC6u, 0xA4E7E990u, 0x4F682957u,
    0x431C7DB9u, 0xA893BD7Eu, 0x5BF4D465u, 0xB07B14A2u, 0xBC0F404Cu, 0x5780808Bu,
    0xC7454EE0u, 0x2CCA8E27u, 0x20BEDAC9u, 0xCB311A0Eu, 0x38567315u, 0xD3D9B3D2u,
    0xDFADE73Cu, 0x342227FBu, 0x098720ADu, 0xE208E06Au, 0xEE7CB484u, 0x05F37443u,
    0xF6941D58u, 0x1D1BDD9Fu, 0x116F8971u, 0xFAE049B6u, 0xD44B0FBAu, 0x3FC4CF7Du,
    0x33B09B93u, 0xD83F5B54u, 0x2B58324Fu, 0xC0D7F288u, 0xCCA3A666u, 0x272C66A1u,
    0x1A8961F7u, 0xF106A130u, 0xFD72F5DEu, 0x16FD3519u, 0xE59A5C02u, 0x0E159CC5u,
    0x0261C82Bu, 0xE9EE08ECu, 0x792BC687u, 0x92A40640u, 0x9ED052AEu, 0x755F9269u,
    0x8638FB72u, 0x6DB73BB5u, 0x61C36F5Bu, 0x8A4CAF9Cu, 0xB7E9A8CAu, 0x5C66680Du,
    0x50123CE3u, 0xBB9DFC24u, 0x48FA953Fu, 0xA37555F8u, 0xAF010116u, 0x448EC1D1u,
    0xBE6E8867u, 0x55E148A0u, 0x59951C4Eu, 0xB21ADC89u, 0x417DB592u, 0xAAF27555u,
    0xA68621BBu, 0x4D09E17Cu, 0x70ACE62Au, 0x9B2326EDu, 0x97577203u, 0x7CD8B2C4u,
    0x8FBFDBDFu, 0x64301B18u, 0x68444FF6u, 0x83CB8F31u, 0x130E415Au, 0xF881819Du,
    0xF4F5D573u, 0x1F7A15B4u, 0xEC1D7CAFu, 0x0792BC68u, 0x0BE6E886u, 0xE0692841u,
    0xDDCC2F17u, 0x3643EFD0u, 0x3A37BB3Eu, 0xD1B87BF9u, 0x22DF12E2u, 0xC950D225u,
    0xC52486CBu, 0x2EAB460Cu, 0x98720AD3u, 0x73FDCA14u, 0x7F899EFAu, 0x94065E3Du,
    0x67613726u, 0x8CEEF7E1u, 0x809AA30Fu, 0x6B1563C8u, 0x56B0649Eu, 0xBD3FA459u,
    0xB14BF0B7u, 0x5AC43070u, 0xA9A3596Bu, 0x422C99ACu, 0x4E58CD42u, 0xA5D70D85u,
    0x3512C3EEu, 0xDE9D0329u, 0xD2E957C7u, 0x39669700u, 0xCA01FE1Bu, 0x218E3EDCu,
    0x2DFA6A32u, 0xC675AAF5u, 0xFBD0ADA3u, 0x105F6D64u, 0x1C2B398Au, 0xF7A4F94Du,
    0x04C39056u, 0xEF4C5091u, 0xE338047Fu, 0x08B7C4B8u, 0xF2578D0Eu, 0x19D84DC9u,
    0x15AC1927u, 0xFE23D9E0u, 0x0D44B0FBu, 0xE6CB703Cu, 0xEABF24D2u, 0x0130E415u,
    0x3C95E343u, 0xD71A2384u, 0xDB6E776Au, 0x30E1B7ADu, 0xC386DEB6u, 0x28091E71u,
    0x247D4A9Fu, 0xCFF28A58u, 0x5F374433u, 0xB4B884F4u, 0xB8CCD01Au, 0x534310DDu,
    0xA02479C6u, 0x4BABB901u, 0x47DFEDEFu, 0xAC502D28u, 0x91F52A7Eu, 0x7A7AEAB9u,
    0x760EBE57u, 0x9D817E90u, 0x6EE6178Bu, 0x8569D74Cu, 0x891D83A2u, 0x62924365u,
    0x4C390569u, 0xA7B6C5AEu, 0xABC29140u, 0x404D5187u, 0xB32A389Cu, 0x58A5F85Bu,
    0x54D1ACB5u, 0xBF5E6C72u, 0x82FB6B24u, 0x6974ABE3u, 0x6500FF0Du, 0x8E8F3FCAu,
    0x7DE856D1u, 0x96679616u, 0x9A13C2F8u, 0x719C023Fu, 0xE159CC54u, 0x0AD60C93u,
    0x06A2587Du, 0xED2D98BAu, 0x1E4AF1A1u, 0xF5C53166u, 0xF9B16588u, 0x123EA54Fu,
    0x2F9BA219u, 0xC41462DEu, 0xC8603630u, 0x23EFF6F7u, 0xD0889FECu, 0x3B075F2Bu,
    0x37730BC5u, 0xDCFCCB02u, 0x261C82B4u, 0xCD934273u, 0xC1E7169Du, 0x2A68D65Au,
    0xD90FBF41u, 0x32807F86u, 0x3EF42B68u, 0xD57BEBAFu, 0xE8DEECF9u, 0x03512C3Eu,
    0x0F2578D0u, 0xE4AAB817u, 0x17CDD10Cu, 0xFC4211CBu, 0xF0364525u, 0x1BB985E2u,
    0x8B7C4B89u, 0x60F38B4Eu, 0x6C87DFA0u, 0x87081F67u, 0x746F767Cu, 0x9FE0B6BBu,
    0x9394E255u, 0x781B2292u, 0x45BE25C4u, 0xAE31E503u, 0xA245B1EDu, 0x49CA712Au,
    0xBAAD1831u, 0x5122D8F6u, 0x5D568C18u, 0xB6D94CDFu,
};
inline uint32_t crcHandleTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kHandleTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// NodeTableMt: reflected CRC table for polynomial 0xD627A88D.
static const uint32_t kNodeTableMt[256] = {
    0x00000000u, 0xB971907Cu, 0xDEAC71E3u, 0x67DDE19Fu, 0x1117B2DDu, 0xA86622A1u,
    0xCFBBC33Eu, 0x76CA5342u, 0x222F65BAu, 0x9B5EF5C6u, 0xFC831459u, 0x45F28425u,
    0x3338D767u, 0x8A49471Bu, 0xED94A684u, 0x54E536F8u, 0x445ECB74u, 0xFD2F5B08u,
    0x9AF2BA97u, 0x23832AEBu, 0x554979A9u, 0xEC38E9D5u, 0x8BE5084Au, 0x32949836u,
    0x6671AECEu, 0xDF003EB2u, 0xB8DDDF2Du, 0x01AC4F51u, 0x77661C13u, 0xCE178C6Fu,
    0xA9CA6DF0u, 0x10BBFD8Cu, 0x88BD96E8u, 0x31CC0694u, 0x5611E70Bu, 0xEF607777u,
    0x99AA2435u, 0x20DBB449u, 0x470655D6u, 0xFE77C5AAu, 0xAA92F352u, 0x13E3632Eu,
    0x743E82B1u, 0xCD4F12CDu, 0xBB85418Fu, 0x02F4D1F3u, 0x6529306Cu, 0xDC58A010u,
    0xCCE35D9Cu, 0x7592CDE0u, 0x124F2C7Fu, 0xAB3EBC03u, 0xDDF4EF41u, 0x64857F3Du,
    0x03589EA2u, 0xBA290EDEu, 0xEECC3826u, 0x57BDA85Au, 0x306049C5u, 0x8911D9B9u,
    0xFFDB8AFBu, 0x46AA1A87u, 0x2177FB18u, 0x98066B64u, 0xBD347CCBu, 0x0445ECB7u,
    0x63980D28u, 0xDAE99D54u, 0xAC23CE16u, 0x15525E6Au, 0x728FBFF5u, 0xCBFE2F89u,
    0x9F1B1971u, 0x266A890Du, 0x41B76892u, 0xF8C6F8EEu, 0x8E0CABACu, 0x377D3BD0u,
    0x50A0DA4Fu, 0xE9D14A33u, 0xF96AB7BFu, 0x401B27C3u, 0x27C6C65Cu, 0x9EB75620u,
    0xE87D0562u, 0x510C951Eu, 0x36D17481u, 0x8FA0E4FDu, 0xDB45D205u, 0x62344279u,
    0x05E9A3E6u, 0xBC98339Au, 0xCA5260D8u, 0x7323F0A4u, 0x14FE113Bu, 0xAD8F8147u,
    0x3589EA23u, 0x8CF87A5Fu, 0xEB259BC0u, 0x52540BBCu, 0x249E58FEu, 0x9DEFC882u,
    0xFA32291Du, 0x4343B961u, 0x17A68F99u, 0xAED71FE5u, 0xC90AFE7Au, 0x707B6E06u,
    0x06B13D44u, 0xBFC0AD38u, 0xD81D4CA7u, 0x616CDCDBu, 0x71D72157u, 0xC8A6B12Bu,
    0xAF7B50B4u, 0x160AC0C8u, 0x60C0938Au, 0xD9B103F6u, 0xBE6CE269u, 0x071D7215u,
    0x53F844EDu, 0xEA89D491u, 0x8D54350Eu, 0x3425A572u, 0x42EFF630u, 0xFB9E664Cu,
    0x9C4387D3u, 0x253217AFu, 0xD627A88Du, 0x6F5638F1u, 0x088BD96Eu, 0xB1FA4912u,
    0xC7301A50u, 0x7E418A2Cu, 0x199C6BB3u, 0xA0EDFBCFu, 0xF408CD37u, 0x4D795D4Bu,
    0x2AA4BCD4u, 0x93D52CA8u, 0xE51F7FEAu, 0x5C6EEF96u, 0x3BB30E09u, 0x82C29E75u,
    0x927963F9u, 0x2B08F385u, 0x4CD5121Au, 0xF5A48266u, 0x836ED124u, 0x3A1F4158u,
    0x5DC2A0C7u, 0xE4B330BBu, 0xB0560643u, 0x0927963Fu, 0x6EFA77A0u, 0xD78BE7DCu,
    0xA141B49Eu, 0x183024E2u, 0x7FEDC57Du, 0xC69C5501u, 0x5E9A3E65u, 0xE7EBAE19u,
    0x80364F86u, 0x3947DFFAu, 0x4F8D8CB8u, 0xF6FC1CC4u, 0x9121FD5Bu, 0x28506D27u,
    0x7CB55BDFu, 0xC5C4CBA3u, 0xA2192A3Cu, 0x1B68BA40u, 0x6DA2E902u, 0xD4D3797Eu,
    0xB30E98E1u, 0x0A7F089Du, 0x1AC4F511u, 0xA3B5656Du, 0xC46884F2u, 0x7D19148Eu,
    0x0BD347CCu, 0xB2A2D7B0u, 0xD57F362Fu, 0x6C0EA653u, 0x38EB90ABu, 0x819A00D7u,
    0xE647E148u, 0x5F367134u, 0x29FC2276u, 0x908DB20Au, 0xF7505395u, 0x4E21C3E9u,
    0x6B13D446u, 0xD262443Au, 0xB5BFA5A5u, 0x0CCE35D9u, 0x7A04669Bu, 0xC375F6E7u,
    0xA4A81778u, 0x1DD98704u, 0x493CB1FCu, 0xF04D2180u, 0x9790C01Fu, 0x2EE15063u,
    0x582B0321u, 0xE15A935Du, 0x868772C2u, 0x3FF6E2BEu, 0x2F4D1F32u, 0x963C8F4Eu,
    0xF1E16ED1u, 0x4890FEADu, 0x3E5AADEFu, 0x872B3D93u, 0xE0F6DC0Cu, 0x59874C70u,
    0x0D627A88u, 0xB413EAF4u, 0xD3CE0B6Bu, 0x6ABF9B17u, 0x1C75C855u, 0xA5045829u,
    0xC2D9B9B6u, 0x7BA829CAu, 0xE3AE42AEu, 0x5ADFD2D2u, 0x3D02334Du, 0x8473A331u,
    0xF2B9F073u, 0x4BC8600Fu, 0x2C158190u, 0x956411ECu, 0xC1812714u, 0x78F0B768u,
    0x1F2D56F7u, 0xA65CC68Bu, 0xD09695C9u, 0x69E705B5u, 0x0E3AE42Au, 0xB74B7456u,
    0xA7F089DAu, 0x1E8119A6u, 0x795CF839u, 0xC02D6845u, 0xB6E73B07u, 0x0F96AB7Bu,
    0x684B4AE4u, 0xD13ADA98u, 0x85DFEC60u, 0x3CAE7C1Cu, 0x5B739D83u, 0xE2020DFFu,
    0x94C85EBDu, 0x2DB9CEC1u, 0x4A642F5Eu, 0xF315BF22u,
};
inline uint32_t crcNodeTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kNodeTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashBoneMix(const void* data, size_t n, uint32_t seed = 0x20ECF438u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9BD1C18Fu; k = (k << 13) | (k >> 19); k *= 0xE7E8F321u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x46FB529Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9BD1C18Fu; t = (t << 13) | (t >> 19); t *= 0xE7E8F321u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashChannelMixStable(const void* data, size_t n, uint32_t seed = 0x899370E9u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB2E5F46Du; k = (k << 11) | (k >> 21); k *= 0x056C120Du;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x7B927062u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB2E5F46Du; t = (t << 11) | (t >> 21); t *= 0x056C120Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class AnchorKindOrdered : uint16_t {
    Occluded = 0,
    Idle = 4,
    Stalled = 5,
    Interpolated = 3,
    Resident = 16,
    Dirty = 10,
    Trigger = 24,
    Kinematic = 14,
    Reliable = 8,
    Retired = 9,
    Late = 40,
    Static = 22,
    Staged = 12,
    Draining = 52,
    Predicted = 15,
    Unreliable = 17,
    Duplicate = 18,
    Ducked = 34,
    Dynamic = 19,
    Open = 20
};
inline const char* toString(AnchorKindOrdered v) {
    switch (v) {
        case AnchorKindOrdered::Occluded: return "Occluded";
        case AnchorKindOrdered::Idle: return "Idle";
        case AnchorKindOrdered::Stalled: return "Stalled";
        case AnchorKindOrdered::Interpolated: return "Interpolated";
        case AnchorKindOrdered::Resident: return "Resident";
        case AnchorKindOrdered::Dirty: return "Dirty";
        case AnchorKindOrdered::Trigger: return "Trigger";
        case AnchorKindOrdered::Kinematic: return "Kinematic";
        case AnchorKindOrdered::Reliable: return "Reliable";
        case AnchorKindOrdered::Retired: return "Retired";
        case AnchorKindOrdered::Late: return "Late";
        case AnchorKindOrdered::Static: return "Static";
        case AnchorKindOrdered::Staged: return "Staged";
        case AnchorKindOrdered::Draining: return "Draining";
        case AnchorKindOrdered::Predicted: return "Predicted";
        case AnchorKindOrdered::Unreliable: return "Unreliable";
        case AnchorKindOrdered::Duplicate: return "Duplicate";
        case AnchorKindOrdered::Ducked: return "Ducked";
        case AnchorKindOrdered::Dynamic: return "Dynamic";
        case AnchorKindOrdered::Open: return "Open";
    }
    return "?";
}

// LaneVec: 3-component vector helpers.
struct LaneVec { float x, y, z; };
inline LaneVec operator+(LaneVec a, LaneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVec operator-(LaneVec a, LaneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVec operator*(LaneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVec a, LaneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVec cross(LaneVec a, LaneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVec a) { return std::sqrt(dot(a, a)); }
inline LaneVec normalize(LaneVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : LaneVec{0, 0, 0}; }
inline LaneVec lerp(LaneVec a, LaneVec b, float t) { return a + (b - a) * t; }

// GlyphVecLinear: 3-component vector helpers.
struct GlyphVecLinear { float x, y, z; };
inline GlyphVecLinear operator+(GlyphVecLinear a, GlyphVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline GlyphVecLinear operator-(GlyphVecLinear a, GlyphVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline GlyphVecLinear operator*(GlyphVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(GlyphVecLinear a, GlyphVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline GlyphVecLinear cross(GlyphVecLinear a, GlyphVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(GlyphVecLinear a) { return std::sqrt(dot(a, a)); }
inline GlyphVecLinear normalize(GlyphVecLinear a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : GlyphVecLinear{0, 0, 0}; }
inline GlyphVecLinear lerp(GlyphVecLinear a, GlyphVecLinear b, float t) { return a + (b - a) * t; }

inline uint32_t hashPacketMixStable(const void* data, size_t n, uint32_t seed = 0x32362D3Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3E803013u; k = (k << 14) | (k >> 18); k *= 0xC3B18F75u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x1AE02FD7u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3E803013u; t = (t << 14) | (t >> 18); t *= 0xC3B18F75u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashPacketMix(const void* data, size_t n, uint32_t seed = 0xD574D353u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3513858Du; k = (k << 12) | (k >> 20); k *= 0xF875D261u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xAFB70894u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3513858Du; t = (t << 12) | (t >> 20); t *= 0xF875D261u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChannelRegistry: generation-counted resource handles for frame-graph passes.
struct HandleChannelRegistry { uint32_t index : 24; uint32_t gen : 10; };
template <typename T>
class ChannelRegistry {
public:
    HandleChannelRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleChannelRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleChannelRegistry h) {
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
