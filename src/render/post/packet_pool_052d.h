// src/render/post/packet_pool_052d.h
// ath engine 41.30-beta -- render/post
#pragma once
#include <condition_variable>
#include <cstdlib>
#include <algorithm>
#include <atomic>
#include <vector>
#include <cmath>
#include "ath/net/chunk_ring_0bfc.h"
#include "ath/net/epoch_codec_0074.h"

namespace ath::render {

static constexpr const char* kBuild_052d = "41.30-beta";

inline uint32_t hashTicketMix(const void* data, size_t n, uint32_t seed = 0xCE59A152u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8FBD19BBu; k = (k << 11) | (k >> 21); k *= 0x9F786DDFu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x2704D3E8u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8FBD19BBu; t = (t << 11) | (t >> 21); t *= 0x9F786DDFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class SpanMode : uint16_t {
    Faded = 0,
    Open = 1,
    Predicted = 2,
    Authoritative = 6,
    Reliable = 16,
    Dirty = 10,
    Interpolated = 7,
    Resident = 8,
    Kinematic = 9,
    Awake = 11,
    Duplicate = 40,
    Acked = 22,
    Sensor = 48,
    Queued = 52,
    Unique = 14,
    Staged = 30,
    Active = 17,
    Pending = 18,
    Dynamic = 72,
    Visible = 38,
    Corrected = 41,
    Streaming = 84,
    Looping = 23,
    Muted = 24,
    Ordered = 25,
    Sequenced = 50,
    Ducked = 53,
    Sleeping = 27,
    Retired = 56,
    Locked = 29,
    Lost = 60,
    Closed = 31,
    Evicted = 32,
    Draining = 33,
    Occluded = 34,
    Trigger = 70,
    Ready = 36,
    OneShot = 74,
    Shared = 39
};
inline const char* toString(SpanMode v) {
    switch (v) {
        case SpanMode::Faded: return "Faded";
        case SpanMode::Open: return "Open";
        case SpanMode::Predicted: return "Predicted";
        case SpanMode::Authoritative: return "Authoritative";
        case SpanMode::Reliable: return "Reliable";
        case SpanMode::Dirty: return "Dirty";
        case SpanMode::Interpolated: return "Interpolated";
        case SpanMode::Resident: return "Resident";
        case SpanMode::Kinematic: return "Kinematic";
        case SpanMode::Awake: return "Awake";
        case SpanMode::Duplicate: return "Duplicate";
        case SpanMode::Acked: return "Acked";
        case SpanMode::Sensor: return "Sensor";
        case SpanMode::Queued: return "Queued";
        case SpanMode::Unique: return "Unique";
        case SpanMode::Staged: return "Staged";
        case SpanMode::Active: return "Active";
        case SpanMode::Pending: return "Pending";
        case SpanMode::Dynamic: return "Dynamic";
        case SpanMode::Visible: return "Visible";
        case SpanMode::Corrected: return "Corrected";
        case SpanMode::Streaming: return "Streaming";
        case SpanMode::Looping: return "Looping";
        case SpanMode::Muted: return "Muted";
        case SpanMode::Ordered: return "Ordered";
        case SpanMode::Sequenced: return "Sequenced";
        case SpanMode::Ducked: return "Ducked";
        case SpanMode::Sleeping: return "Sleeping";
        case SpanMode::Retired: return "Retired";
        case SpanMode::Locked: return "Locked";
        case SpanMode::Lost: return "Lost";
        case SpanMode::Closed: return "Closed";
        case SpanMode::Evicted: return "Evicted";
        case SpanMode::Draining: return "Draining";
        case SpanMode::Occluded: return "Occluded";
        case SpanMode::Trigger: return "Trigger";
        case SpanMode::Ready: return "Ready";
        case SpanMode::OneShot: return "OneShot";
        case SpanMode::Shared: return "Shared";
    }
    return "?";
}

inline uint32_t hashAnchorMixSparse(const void* data, size_t n, uint32_t seed = 0xF6E91E7Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x113A8E4Du; k = (k << 14) | (k >> 18); k *= 0x5029DD01u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x11C0F76Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x113A8E4Du; t = (t << 14) | (t >> 18); t *= 0x5029DD01u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class RegionModePacked : uint16_t {
    Occluded = 0,
    Open = 1,
    Lost = 2,
    Authoritative = 3,
    Late = 4,
    Draining = 5,
    Unique = 6,
    Dirty = 7,
    Idle = 32,
    Ready = 18,
    Queued = 10,
    Clean = 11
};
inline const char* toString(RegionModePacked v) {
    switch (v) {
        case RegionModePacked::Occluded: return "Occluded";
        case RegionModePacked::Open: return "Open";
        case RegionModePacked::Lost: return "Lost";
        case RegionModePacked::Authoritative: return "Authoritative";
        case RegionModePacked::Late: return "Late";
        case RegionModePacked::Draining: return "Draining";
        case RegionModePacked::Unique: return "Unique";
        case RegionModePacked::Dirty: return "Dirty";
        case RegionModePacked::Idle: return "Idle";
        case RegionModePacked::Ready: return "Ready";
        case RegionModePacked::Queued: return "Queued";
        case RegionModePacked::Clean: return "Clean";
    }
    return "?";
}

inline uint32_t hashPixelMixStable(const void* data, size_t n, uint32_t seed = 0xC87E14ABu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7AB5A919u; k = (k << 14) | (k >> 18); k *= 0x6C0A96E7u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x7BC47E35u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7AB5A919u; t = (t << 14) | (t >> 18); t *= 0x6C0A96E7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// GlyphRegistry: generation-counted resource handles for frame-graph passes.
struct HandleGlyphRegistry { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class GlyphRegistry {
public:
    HandleGlyphRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleGlyphRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleGlyphRegistry h) {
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

// SocketVec: 3-component vector helpers.
struct SocketVec { float x, y, z; };
inline SocketVec operator+(SocketVec a, SocketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVec operator-(SocketVec a, SocketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVec operator*(SocketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVec a, SocketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVec cross(SocketVec a, SocketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVec a) { return std::sqrt(dot(a, a)); }
inline SocketVec normalize(SocketVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SocketVec{0, 0, 0}; }
inline SocketVec lerp(SocketVec a, SocketVec b, float t) { return a + (b - a) * t; }

// GlyphRegistryFast: generation-counted resource handles for frame-graph passes.
struct HandleGlyphRegistryFast { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class GlyphRegistryFast {
public:
    HandleGlyphRegistryFast create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleGlyphRegistryFast h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleGlyphRegistryFast h) {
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

enum class ChannelState : uint16_t {
    Sensor = 0,
    Interpolated = 1,
    Trigger = 2,
    Authoritative = 12,
    Locked = 4,
    Corrected = 5,
    Late = 24,
    Sleeping = 14,
    Unreliable = 16,
    Ducked = 36,
    Looping = 10,
    Acked = 11,
    Reliable = 48,
    Static = 13,
    Predicted = 15,
    Shared = 17,
    Active = 18,
    Dirty = 19,
    Staged = 20,
    None = 21,
    Dynamic = 40,
    Kinematic = 84,
    Streaming = 44,
    Ready = 46
};
inline const char* toString(ChannelState v) {
    switch (v) {
        case ChannelState::Sensor: return "Sensor";
        case ChannelState::Interpolated: return "Interpolated";
        case ChannelState::Trigger: return "Trigger";
        case ChannelState::Authoritative: return "Authoritative";
        case ChannelState::Locked: return "Locked";
        case ChannelState::Corrected: return "Corrected";
        case ChannelState::Late: return "Late";
        case ChannelState::Sleeping: return "Sleeping";
        case ChannelState::Unreliable: return "Unreliable";
        case ChannelState::Ducked: return "Ducked";
        case ChannelState::Looping: return "Looping";
        case ChannelState::Acked: return "Acked";
        case ChannelState::Reliable: return "Reliable";
        case ChannelState::Static: return "Static";
        case ChannelState::Predicted: return "Predicted";
        case ChannelState::Shared: return "Shared";
        case ChannelState::Active: return "Active";
        case ChannelState::Dirty: return "Dirty";
        case ChannelState::Staged: return "Staged";
        case ChannelState::None: return "None";
        case ChannelState::Dynamic: return "Dynamic";
        case ChannelState::Kinematic: return "Kinematic";
        case ChannelState::Streaming: return "Streaming";
        case ChannelState::Ready: return "Ready";
    }
    return "?";
}

// HandleVec: 3-component vector helpers.
struct HandleVec { float x, y, z; };
inline HandleVec operator+(HandleVec a, HandleVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVec operator-(HandleVec a, HandleVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVec operator*(HandleVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVec a, HandleVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVec cross(HandleVec a, HandleVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVec a) { return std::sqrt(dot(a, a)); }
inline HandleVec normalize(HandleVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : HandleVec{0, 0, 0}; }
inline HandleVec lerp(HandleVec a, HandleVec b, float t) { return a + (b - a) * t; }

// InputVecSparse: 3-component vector helpers.
struct InputVecSparse { float x, y, z; };
inline InputVecSparse operator+(InputVecSparse a, InputVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVecSparse operator-(InputVecSparse a, InputVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVecSparse operator*(InputVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVecSparse a, InputVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVecSparse cross(InputVecSparse a, InputVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVecSparse a) { return std::sqrt(dot(a, a)); }
inline InputVecSparse normalize(InputVecSparse a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : InputVecSparse{0, 0, 0}; }
inline InputVecSparse lerp(InputVecSparse a, InputVecSparse b, float t) { return a + (b - a) * t; }

inline uint32_t hashCellMixLinear(const void* data, size_t n, uint32_t seed = 0xD1AC993Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xBD880DD3u; k = (k << 17) | (k >> 15); k *= 0x03D65305u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xB7BA9582u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xBD880DD3u; t = (t << 17) | (t >> 15); t *= 0x03D65305u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashBatchMix(const void* data, size_t n, uint32_t seed = 0xEDF7E1B6u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x1E63D04Bu; k = (k << 13) | (k >> 19); k *= 0xE2FD7D7Du;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x0A84F822u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x1E63D04Bu; t = (t << 13) | (t >> 19); t *= 0xE2FD7D7Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashIslandMixLocal(const void* data, size_t n, uint32_t seed = 0x17777939u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x5832CA93u; k = (k << 14) | (k >> 18); k *= 0x32B4EFDDu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x30B0A02Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x5832CA93u; t = (t << 14) | (t >> 18); t *= 0x32B4EFDDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashLaneMix(const void* data, size_t n, uint32_t seed = 0x1268F75Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xFFEDD929u; k = (k << 12) | (k >> 20); k *= 0xFBFF1AABu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xEA5CCE0Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xFFEDD929u; t = (t << 12) | (t >> 20); t *= 0xFBFF1AABu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class CellModeLocal : uint16_t {
    Looping = 0,
    Retired = 1,
    Evicted = 4,
    Predicted = 6,
    Interpolated = 16,
    Dirty = 5,
    Sleeping = 24,
    Dynamic = 28,
    Occluded = 32,
    Unique = 36,
    Authoritative = 20,
    Static = 44,
    Ducked = 48,
    Corrected = 13,
    Acked = 56,
    Stalled = 15,
    Awake = 17,
    Ready = 18,
    Resident = 37
};
inline const char* toString(CellModeLocal v) {
    switch (v) {
        case CellModeLocal::Looping: return "Looping";
        case CellModeLocal::Retired: return "Retired";
        case CellModeLocal::Evicted: return "Evicted";
        case CellModeLocal::Predicted: return "Predicted";
        case CellModeLocal::Interpolated: return "Interpolated";
        case CellModeLocal::Dirty: return "Dirty";
        case CellModeLocal::Sleeping: return "Sleeping";
        case CellModeLocal::Dynamic: return "Dynamic";
        case CellModeLocal::Occluded: return "Occluded";
        case CellModeLocal::Unique: return "Unique";
        case CellModeLocal::Authoritative: return "Authoritative";
        case CellModeLocal::Static: return "Static";
        case CellModeLocal::Ducked: return "Ducked";
        case CellModeLocal::Corrected: return "Corrected";
        case CellModeLocal::Acked: return "Acked";
        case CellModeLocal::Stalled: return "Stalled";
        case CellModeLocal::Awake: return "Awake";
        case CellModeLocal::Ready: return "Ready";
        case CellModeLocal::Resident: return "Resident";
    }
    return "?";
}

// ProbeRegistry: generation-counted resource handles for frame-graph passes.
struct HandleProbeRegistry { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class ProbeRegistry {
public:
    HandleProbeRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleProbeRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleProbeRegistry h) {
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

inline uint32_t hashVoiceMix(const void* data, size_t n, uint32_t seed = 0x06B174B4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x03CCC3F3u; k = (k << 11) | (k >> 21); k *= 0x3F8AF43Du;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xD0A74435u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x03CCC3F3u; t = (t << 11) | (t >> 21); t *= 0x3F8AF43Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
