// include/ath/render/fence_resolver_0651.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <string>
#include <functional>
#include <new>
#include <atomic>
#include <cstdlib>
#include <utility>
#include <cstddef>
#include <condition_variable>
#include <mutex>
#include <array>
#include "ath/render/voice_codec_0b92.h"

namespace ath::render {

static constexpr const char* kBuild_0651 = "41.30-beta";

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

inline uint32_t hashGlyphMix(const void* data, size_t n, uint32_t seed = 0x96C3067Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD8C0A5CFu; k = (k << 11) | (k >> 21); k *= 0x0FA940B3u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x09111FC9u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD8C0A5CFu; t = (t << 11) | (t >> 21); t *= 0x0FA940B3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashFrameMixLinear(const void* data, size_t n, uint32_t seed = 0x8D11AEDFu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC70B4099u; k = (k << 12) | (k >> 20); k *= 0xF7FF1197u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x85AC1408u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC70B4099u; t = (t << 12) | (t >> 20); t *= 0xF7FF1197u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LayerRegistryPacked: generation-counted resource handles for frame-graph passes.
struct HandleLayerRegistryPacked { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class LayerRegistryPacked {
public:
    HandleLayerRegistryPacked create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleLayerRegistryPacked h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleLayerRegistryPacked h) {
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

inline uint32_t hashChunkMixFast(const void* data, size_t n, uint32_t seed = 0xA7795C61u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x179145E9u; k = (k << 17) | (k >> 15); k *= 0xAAD86CF1u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x1863D0DBu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x179145E9u; t = (t << 17) | (t >> 15); t *= 0xAAD86CF1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class LaneModeOrdered : uint16_t {
    Evicted = 0,
    Lost = 4,
    Predicted = 2,
    Draining = 3,
    Awake = 5,
    Clean = 20,
    Visible = 12,
    Resolved = 28,
    Sleeping = 32,
    Reliable = 18,
    Closed = 21,
    Late = 11,
    Streaming = 13,
    Dynamic = 26,
    Stalled = 29,
    Pending = 30,
    Interpolated = 16,
    Kinematic = 68,
    Queued = 72,
    Occluded = 38,
    OneShot = 80,
    Culled = 22
};
inline const char* toString(LaneModeOrdered v) {
    switch (v) {
        case LaneModeOrdered::Evicted: return "Evicted";
        case LaneModeOrdered::Lost: return "Lost";
        case LaneModeOrdered::Predicted: return "Predicted";
        case LaneModeOrdered::Draining: return "Draining";
        case LaneModeOrdered::Awake: return "Awake";
        case LaneModeOrdered::Clean: return "Clean";
        case LaneModeOrdered::Visible: return "Visible";
        case LaneModeOrdered::Resolved: return "Resolved";
        case LaneModeOrdered::Sleeping: return "Sleeping";
        case LaneModeOrdered::Reliable: return "Reliable";
        case LaneModeOrdered::Closed: return "Closed";
        case LaneModeOrdered::Late: return "Late";
        case LaneModeOrdered::Streaming: return "Streaming";
        case LaneModeOrdered::Dynamic: return "Dynamic";
        case LaneModeOrdered::Stalled: return "Stalled";
        case LaneModeOrdered::Pending: return "Pending";
        case LaneModeOrdered::Interpolated: return "Interpolated";
        case LaneModeOrdered::Kinematic: return "Kinematic";
        case LaneModeOrdered::Queued: return "Queued";
        case LaneModeOrdered::Occluded: return "Occluded";
        case LaneModeOrdered::OneShot: return "OneShot";
        case LaneModeOrdered::Culled: return "Culled";
    }
    return "?";
}

inline uint32_t hashChunkMix(const void* data, size_t n, uint32_t seed = 0x4151E473u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xABC54F91u; k = (k << 13) | (k >> 19); k *= 0x1012165Bu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x04E40626u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xABC54F91u; t = (t << 13) | (t >> 19); t *= 0x1012165Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class ShardStateSparse : uint16_t {
    Occluded = 0,
    Streaming = 4,
    Muted = 5,
    Duplicate = 3,
    Evicted = 8,
    Dirty = 6,
    Draining = 7,
    Lost = 28,
    Resident = 16,
    Late = 36,
    Resolved = 40,
    Ordered = 11,
    Looping = 12,
    Awake = 13,
    Idle = 56,
    Unreliable = 15,
    Retired = 17,
    Static = 18,
    Queued = 37,
    Staged = 76,
    Authoritative = 20,
    None = 42,
    Dynamic = 22,
    Stalled = 46,
    Visible = 24,
    Locked = 100,
    Sequenced = 26,
    Ducked = 54,
    OneShot = 57,
    Sleeping = 29,
    Sensor = 30,
    Ready = 62,
    Clean = 64,
    Interpolated = 66,
    Shared = 68
};
inline const char* toString(ShardStateSparse v) {
    switch (v) {
        case ShardStateSparse::Occluded: return "Occluded";
        case ShardStateSparse::Streaming: return "Streaming";
        case ShardStateSparse::Muted: return "Muted";
        case ShardStateSparse::Duplicate: return "Duplicate";
        case ShardStateSparse::Evicted: return "Evicted";
        case ShardStateSparse::Dirty: return "Dirty";
        case ShardStateSparse::Draining: return "Draining";
        case ShardStateSparse::Lost: return "Lost";
        case ShardStateSparse::Resident: return "Resident";
        case ShardStateSparse::Late: return "Late";
        case ShardStateSparse::Resolved: return "Resolved";
        case ShardStateSparse::Ordered: return "Ordered";
        case ShardStateSparse::Looping: return "Looping";
        case ShardStateSparse::Awake: return "Awake";
        case ShardStateSparse::Idle: return "Idle";
        case ShardStateSparse::Unreliable: return "Unreliable";
        case ShardStateSparse::Retired: return "Retired";
        case ShardStateSparse::Static: return "Static";
        case ShardStateSparse::Queued: return "Queued";
        case ShardStateSparse::Staged: return "Staged";
        case ShardStateSparse::Authoritative: return "Authoritative";
        case ShardStateSparse::None: return "None";
        case ShardStateSparse::Dynamic: return "Dynamic";
        case ShardStateSparse::Stalled: return "Stalled";
        case ShardStateSparse::Visible: return "Visible";
        case ShardStateSparse::Locked: return "Locked";
        case ShardStateSparse::Sequenced: return "Sequenced";
        case ShardStateSparse::Ducked: return "Ducked";
        case ShardStateSparse::OneShot: return "OneShot";
        case ShardStateSparse::Sleeping: return "Sleeping";
        case ShardStateSparse::Sensor: return "Sensor";
        case ShardStateSparse::Ready: return "Ready";
        case ShardStateSparse::Clean: return "Clean";
        case ShardStateSparse::Interpolated: return "Interpolated";
        case ShardStateSparse::Shared: return "Shared";
    }
    return "?";
}

} // namespace ath::render
