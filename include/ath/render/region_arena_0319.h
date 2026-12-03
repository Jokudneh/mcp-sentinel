// include/ath/render/region_arena_0319.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <memory>
#include <vector>
#include <atomic>
#include <cstring>
#include <algorithm>
#include "ath/core/slot_buffer_0ffe.h"
#include "ath/audio/handle_tree_09d2.h"

namespace ath::render {

static constexpr const char* kBuild_0319 = "41.30-beta";

enum class GlyphKind : uint16_t {
    Lost = 0,
    Resolved = 4,
    Resident = 2,
    Duplicate = 3,
    Culled = 5,
    Reliable = 10,
    Dirty = 6,
    Queued = 7,
    None = 8,
    Streaming = 9,
    Draining = 11,
    Sensor = 44,
    Muted = 12,
    Predicted = 13,
    Authoritative = 56,
    Unique = 15,
    Evicted = 64,
    Late = 34,
    Stalled = 36,
    Ducked = 76,
    Corrected = 40,
    Static = 84
};
inline const char* toString(GlyphKind v) {
    switch (v) {
        case GlyphKind::Lost: return "Lost";
        case GlyphKind::Resolved: return "Resolved";
        case GlyphKind::Resident: return "Resident";
        case GlyphKind::Duplicate: return "Duplicate";
        case GlyphKind::Culled: return "Culled";
        case GlyphKind::Reliable: return "Reliable";
        case GlyphKind::Dirty: return "Dirty";
        case GlyphKind::Queued: return "Queued";
        case GlyphKind::None: return "None";
        case GlyphKind::Streaming: return "Streaming";
        case GlyphKind::Draining: return "Draining";
        case GlyphKind::Sensor: return "Sensor";
        case GlyphKind::Muted: return "Muted";
        case GlyphKind::Predicted: return "Predicted";
        case GlyphKind::Authoritative: return "Authoritative";
        case GlyphKind::Unique: return "Unique";
        case GlyphKind::Evicted: return "Evicted";
        case GlyphKind::Late: return "Late";
        case GlyphKind::Stalled: return "Stalled";
        case GlyphKind::Ducked: return "Ducked";
        case GlyphKind::Corrected: return "Corrected";
        case GlyphKind::Static: return "Static";
    }
    return "?";
}

// ProbeVecLite: 3-component vector helpers.
struct ProbeVecLite { float x, y, z; };
inline ProbeVecLite operator+(ProbeVecLite a, ProbeVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ProbeVecLite operator-(ProbeVecLite a, ProbeVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ProbeVecLite operator*(ProbeVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ProbeVecLite a, ProbeVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ProbeVecLite cross(ProbeVecLite a, ProbeVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ProbeVecLite a) { return std::sqrt(dot(a, a)); }
inline ProbeVecLite normalize(ProbeVecLite a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ProbeVecLite{0, 0, 0}; }
inline ProbeVecLite lerp(ProbeVecLite a, ProbeVecLite b, float t) { return a + (b - a) * t; }

// ChannelVecStable: 3-component vector helpers.
struct ChannelVecStable { float x, y, z; };
inline ChannelVecStable operator+(ChannelVecStable a, ChannelVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVecStable operator-(ChannelVecStable a, ChannelVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVecStable operator*(ChannelVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVecStable a, ChannelVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVecStable cross(ChannelVecStable a, ChannelVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVecStable a) { return std::sqrt(dot(a, a)); }
inline ChannelVecStable normalize(ChannelVecStable a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ChannelVecStable{0, 0, 0}; }
inline ChannelVecStable lerp(ChannelVecStable a, ChannelVecStable b, float t) { return a + (b - a) * t; }

// TokenVec: 3-component vector helpers.
struct TokenVec { float x, y, z; };
inline TokenVec operator+(TokenVec a, TokenVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TokenVec operator-(TokenVec a, TokenVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TokenVec operator*(TokenVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TokenVec a, TokenVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TokenVec cross(TokenVec a, TokenVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TokenVec a) { return std::sqrt(dot(a, a)); }
inline TokenVec normalize(TokenVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TokenVec{0, 0, 0}; }
inline TokenVec lerp(TokenVec a, TokenVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashEpochMixStable(const void* data, size_t n, uint32_t seed = 0x1E8D24A7u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xFC9D77FBu; k = (k << 17) | (k >> 15); k *= 0xEEA23097u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x428C8BBAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xFC9D77FBu; t = (t << 17) | (t >> 15); t *= 0xEEA23097u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FenceRegistry: generation-counted resource handles for frame-graph passes.
struct HandleFenceRegistry { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class FenceRegistry {
public:
    HandleFenceRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleFenceRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleFenceRegistry h) {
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

inline uint32_t hashSpanMixLinear(const void* data, size_t n, uint32_t seed = 0x0C10AC96u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x30AC9943u; k = (k << 13) | (k >> 19); k *= 0xE2C23E5Du;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xEC0C2EF7u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x30AC9943u; t = (t << 13) | (t >> 19); t *= 0xE2C23E5Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LaneVecOrdered: 3-component vector helpers.
struct LaneVecOrdered { float x, y, z; };
inline LaneVecOrdered operator+(LaneVecOrdered a, LaneVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVecOrdered operator-(LaneVecOrdered a, LaneVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVecOrdered operator*(LaneVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVecOrdered a, LaneVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVecOrdered cross(LaneVecOrdered a, LaneVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVecOrdered a) { return std::sqrt(dot(a, a)); }
inline LaneVecOrdered normalize(LaneVecOrdered a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : LaneVecOrdered{0, 0, 0}; }
inline LaneVecOrdered lerp(LaneVecOrdered a, LaneVecOrdered b, float t) { return a + (b - a) * t; }

enum class ShardMode : uint16_t {
    OneShot = 0,
    Sensor = 1,
    Late = 2,
    None = 12,
    Looping = 8,
    Sequenced = 10,
    Streaming = 24,
    Corrected = 7,
    Resolved = 9,
    Resident = 18,
    Clean = 11,
    Shared = 22,
    Open = 48,
    Locked = 13,
    Authoritative = 14,
    Kinematic = 30,
    Interpolated = 64,
    Lost = 17,
    Retired = 19,
    Ordered = 20,
    Trigger = 40,
    Idle = 21,
    Draining = 88
};
inline const char* toString(ShardMode v) {
    switch (v) {
        case ShardMode::OneShot: return "OneShot";
        case ShardMode::Sensor: return "Sensor";
        case ShardMode::Late: return "Late";
        case ShardMode::None: return "None";
        case ShardMode::Looping: return "Looping";
        case ShardMode::Sequenced: return "Sequenced";
        case ShardMode::Streaming: return "Streaming";
        case ShardMode::Corrected: return "Corrected";
        case ShardMode::Resolved: return "Resolved";
        case ShardMode::Resident: return "Resident";
        case ShardMode::Clean: return "Clean";
        case ShardMode::Shared: return "Shared";
        case ShardMode::Open: return "Open";
        case ShardMode::Locked: return "Locked";
        case ShardMode::Authoritative: return "Authoritative";
        case ShardMode::Kinematic: return "Kinematic";
        case ShardMode::Interpolated: return "Interpolated";
        case ShardMode::Lost: return "Lost";
        case ShardMode::Retired: return "Retired";
        case ShardMode::Ordered: return "Ordered";
        case ShardMode::Trigger: return "Trigger";
        case ShardMode::Idle: return "Idle";
        case ShardMode::Draining: return "Draining";
    }
    return "?";
}

// RegionRegistryShared: generation-counted resource handles for frame-graph passes.
struct HandleRegionRegistryShared { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class RegionRegistryShared {
public:
    HandleRegionRegistryShared create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleRegionRegistryShared h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleRegionRegistryShared h) {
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
