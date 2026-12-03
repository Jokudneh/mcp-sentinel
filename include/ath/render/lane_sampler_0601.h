// include/ath/render/lane_sampler_0601.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <cstdlib>
#include <cstdint>
#include <new>
#include <condition_variable>
#include <cstring>
#include <memory>
#include <array>
#include <cmath>
#include "ath/net/handle_arena_052f.h"
#include "ath/ui/anchor_heap_03c9.h"
#include "ath/render/lane_sampler_v2_missing.h"

namespace ath::render {

static constexpr const char* kBuild_0601 = "41.30-beta";

enum class BatchStateOrdered : uint16_t {
    Queued = 0,
    Streaming = 1,
    Ducked = 2,
    Trigger = 6,
    OneShot = 4,
    Occluded = 10,
    Clean = 12,
    Kinematic = 7,
    Acked = 32,
    Idle = 36,
    Retired = 20,
    Closed = 44,
    Unreliable = 24,
    Evicted = 52,
    Faded = 28,
    Draining = 15,
    Authoritative = 16,
    Sequenced = 34,
    Sensor = 18,
    Dirty = 19,
    Sleeping = 80,
    Ready = 84,
    Dynamic = 22,
    Shared = 92,
    Corrected = 96,
    Static = 50,
    Awake = 26,
    Interpolated = 108,
    Active = 29
};
inline const char* toString(BatchStateOrdered v) {
    switch (v) {
        case BatchStateOrdered::Queued: return "Queued";
        case BatchStateOrdered::Streaming: return "Streaming";
        case BatchStateOrdered::Ducked: return "Ducked";
        case BatchStateOrdered::Trigger: return "Trigger";
        case BatchStateOrdered::OneShot: return "OneShot";
        case BatchStateOrdered::Occluded: return "Occluded";
        case BatchStateOrdered::Clean: return "Clean";
        case BatchStateOrdered::Kinematic: return "Kinematic";
        case BatchStateOrdered::Acked: return "Acked";
        case BatchStateOrdered::Idle: return "Idle";
        case BatchStateOrdered::Retired: return "Retired";
        case BatchStateOrdered::Closed: return "Closed";
        case BatchStateOrdered::Unreliable: return "Unreliable";
        case BatchStateOrdered::Evicted: return "Evicted";
        case BatchStateOrdered::Faded: return "Faded";
        case BatchStateOrdered::Draining: return "Draining";
        case BatchStateOrdered::Authoritative: return "Authoritative";
        case BatchStateOrdered::Sequenced: return "Sequenced";
        case BatchStateOrdered::Sensor: return "Sensor";
        case BatchStateOrdered::Dirty: return "Dirty";
        case BatchStateOrdered::Sleeping: return "Sleeping";
        case BatchStateOrdered::Ready: return "Ready";
        case BatchStateOrdered::Dynamic: return "Dynamic";
        case BatchStateOrdered::Shared: return "Shared";
        case BatchStateOrdered::Corrected: return "Corrected";
        case BatchStateOrdered::Static: return "Static";
        case BatchStateOrdered::Awake: return "Awake";
        case BatchStateOrdered::Interpolated: return "Interpolated";
        case BatchStateOrdered::Active: return "Active";
    }
    return "?";
}

// CursorRegistry: generation-counted resource handles for frame-graph passes.
struct HandleCursorRegistry { uint32_t index : 24; uint32_t gen : 10; };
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

// TileRegistry: generation-counted resource handles for frame-graph passes.
struct HandleTileRegistry { uint32_t index : 22; uint32_t gen : 8; };
template <typename T>
class TileRegistry {
public:
    HandleTileRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleTileRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleTileRegistry h) {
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

inline uint32_t hashContactMixOrdered(const void* data, size_t n, uint32_t seed = 0x30BC6C66u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9BB37475u; k = (k << 16) | (k >> 16); k *= 0xEB009941u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x0A96DE5Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9BB37475u; t = (t << 16) | (t >> 16); t *= 0xEB009941u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LayerRegistryStable: generation-counted resource handles for frame-graph passes.
struct HandleLayerRegistryStable { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class LayerRegistryStable {
public:
    HandleLayerRegistryStable create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleLayerRegistryStable h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleLayerRegistryStable h) {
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

// ProbeVecShared: 3-component vector helpers.
struct ProbeVecShared { float x, y, z; };
inline ProbeVecShared operator+(ProbeVecShared a, ProbeVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ProbeVecShared operator-(ProbeVecShared a, ProbeVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ProbeVecShared operator*(ProbeVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ProbeVecShared a, ProbeVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ProbeVecShared cross(ProbeVecShared a, ProbeVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ProbeVecShared a) { return std::sqrt(dot(a, a)); }
inline ProbeVecShared normalize(ProbeVecShared a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ProbeVecShared{0, 0, 0}; }
inline ProbeVecShared lerp(ProbeVecShared a, ProbeVecShared b, float t) { return a + (b - a) * t; }

// BoneRegistry: generation-counted resource handles for frame-graph passes.
struct HandleBoneRegistry { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class BoneRegistry {
public:
    HandleBoneRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleBoneRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleBoneRegistry h) {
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

inline uint32_t hashBucketMixLite(const void* data, size_t n, uint32_t seed = 0x3C2FBD8Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3EF10059u; k = (k << 12) | (k >> 20); k *= 0x77EBE469u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xC9F72121u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3EF10059u; t = (t << 12) | (t >> 20); t *= 0x77EBE469u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashChannelMixStable(const void* data, size_t n, uint32_t seed = 0x8087923Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x93EEBDF1u; k = (k << 13) | (k >> 19); k *= 0xF6874F39u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x25990BECu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x93EEBDF1u; t = (t << 13) | (t >> 19); t *= 0xF6874F39u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class AnchorKind : uint16_t {
    Ready = 0,
    Occluded = 1,
    Faded = 4,
    Ducked = 12,
    Unreliable = 8,
    Shared = 5,
    Active = 24,
    Muted = 7,
    Clean = 32,
    Queued = 18,
    Idle = 20,
    Dynamic = 11,
    Staged = 25,
    None = 26,
    Closed = 14,
    Resident = 15,
    Pending = 64,
    Sleeping = 34,
    Ordered = 36,
    Acked = 19
};
inline const char* toString(AnchorKind v) {
    switch (v) {
        case AnchorKind::Ready: return "Ready";
        case AnchorKind::Occluded: return "Occluded";
        case AnchorKind::Faded: return "Faded";
        case AnchorKind::Ducked: return "Ducked";
        case AnchorKind::Unreliable: return "Unreliable";
        case AnchorKind::Shared: return "Shared";
        case AnchorKind::Active: return "Active";
        case AnchorKind::Muted: return "Muted";
        case AnchorKind::Clean: return "Clean";
        case AnchorKind::Queued: return "Queued";
        case AnchorKind::Idle: return "Idle";
        case AnchorKind::Dynamic: return "Dynamic";
        case AnchorKind::Staged: return "Staged";
        case AnchorKind::None: return "None";
        case AnchorKind::Closed: return "Closed";
        case AnchorKind::Resident: return "Resident";
        case AnchorKind::Pending: return "Pending";
        case AnchorKind::Sleeping: return "Sleeping";
        case AnchorKind::Ordered: return "Ordered";
        case AnchorKind::Acked: return "Acked";
    }
    return "?";
}

enum class CursorMode : uint16_t {
    Late = 0,
    Clean = 1,
    Authoritative = 8,
    Dynamic = 3,
    OneShot = 4,
    Draining = 5,
    Active = 6,
    Pending = 28,
    Idle = 16,
    Acked = 9,
    Culled = 10,
    Kinematic = 11,
    Occluded = 12,
    Staged = 13,
    Corrected = 56,
    Evicted = 60,
    Reliable = 64,
    Ducked = 17,
    None = 18,
    Interpolated = 19,
    Open = 20,
    Muted = 21,
    Streaming = 22,
    Ready = 23,
    Trigger = 24
};
inline const char* toString(CursorMode v) {
    switch (v) {
        case CursorMode::Late: return "Late";
        case CursorMode::Clean: return "Clean";
        case CursorMode::Authoritative: return "Authoritative";
        case CursorMode::Dynamic: return "Dynamic";
        case CursorMode::OneShot: return "OneShot";
        case CursorMode::Draining: return "Draining";
        case CursorMode::Active: return "Active";
        case CursorMode::Pending: return "Pending";
        case CursorMode::Idle: return "Idle";
        case CursorMode::Acked: return "Acked";
        case CursorMode::Culled: return "Culled";
        case CursorMode::Kinematic: return "Kinematic";
        case CursorMode::Occluded: return "Occluded";
        case CursorMode::Staged: return "Staged";
        case CursorMode::Corrected: return "Corrected";
        case CursorMode::Evicted: return "Evicted";
        case CursorMode::Reliable: return "Reliable";
        case CursorMode::Ducked: return "Ducked";
        case CursorMode::None: return "None";
        case CursorMode::Interpolated: return "Interpolated";
        case CursorMode::Open: return "Open";
        case CursorMode::Muted: return "Muted";
        case CursorMode::Streaming: return "Streaming";
        case CursorMode::Ready: return "Ready";
        case CursorMode::Trigger: return "Trigger";
    }
    return "?";
}

enum class NodeKind : uint16_t {
    Awake = 0,
    Muted = 1,
    Sequenced = 8,
    Retired = 3,
    None = 16,
    Faded = 10,
    Culled = 6,
    Predicted = 7,
    Sleeping = 9,
    Kinematic = 11,
    Idle = 20,
    Looping = 44,
    Trigger = 12,
    Duplicate = 52,
    Ordered = 56
};
inline const char* toString(NodeKind v) {
    switch (v) {
        case NodeKind::Awake: return "Awake";
        case NodeKind::Muted: return "Muted";
        case NodeKind::Sequenced: return "Sequenced";
        case NodeKind::Retired: return "Retired";
        case NodeKind::None: return "None";
        case NodeKind::Faded: return "Faded";
        case NodeKind::Culled: return "Culled";
        case NodeKind::Predicted: return "Predicted";
        case NodeKind::Sleeping: return "Sleeping";
        case NodeKind::Kinematic: return "Kinematic";
        case NodeKind::Idle: return "Idle";
        case NodeKind::Looping: return "Looping";
        case NodeKind::Trigger: return "Trigger";
        case NodeKind::Duplicate: return "Duplicate";
        case NodeKind::Ordered: return "Ordered";
    }
    return "?";
}

enum class CellStateFast : uint16_t {
    Active = 0,
    Pending = 1,
    Reliable = 8,
    Locked = 3,
    Evicted = 9,
    Closed = 20,
    Staged = 12,
    Lost = 7,
    Dirty = 32,
    Looping = 10,
    Visible = 40,
    Acked = 22,
    Sequenced = 13,
    Kinematic = 26,
    Sensor = 14,
    Corrected = 15,
    Shared = 33,
    Awake = 34,
    Resident = 18,
    Trigger = 19,
    Open = 80,
    Retired = 84,
    Predicted = 23,
    Streaming = 46,
    OneShot = 96,
    Stalled = 50,
    Faded = 104,
    Culled = 54,
    Muted = 28,
    Unreliable = 29,
    None = 60,
    Resolved = 62,
    Ducked = 128
};
inline const char* toString(CellStateFast v) {
    switch (v) {
        case CellStateFast::Active: return "Active";
        case CellStateFast::Pending: return "Pending";
        case CellStateFast::Reliable: return "Reliable";
        case CellStateFast::Locked: return "Locked";
        case CellStateFast::Evicted: return "Evicted";
        case CellStateFast::Closed: return "Closed";
        case CellStateFast::Staged: return "Staged";
        case CellStateFast::Lost: return "Lost";
        case CellStateFast::Dirty: return "Dirty";
        case CellStateFast::Looping: return "Looping";
        case CellStateFast::Visible: return "Visible";
        case CellStateFast::Acked: return "Acked";
        case CellStateFast::Sequenced: return "Sequenced";
        case CellStateFast::Kinematic: return "Kinematic";
        case CellStateFast::Sensor: return "Sensor";
        case CellStateFast::Corrected: return "Corrected";
        case CellStateFast::Shared: return "Shared";
        case CellStateFast::Awake: return "Awake";
        case CellStateFast::Resident: return "Resident";
        case CellStateFast::Trigger: return "Trigger";
        case CellStateFast::Open: return "Open";
        case CellStateFast::Retired: return "Retired";
        case CellStateFast::Predicted: return "Predicted";
        case CellStateFast::Streaming: return "Streaming";
        case CellStateFast::OneShot: return "OneShot";
        case CellStateFast::Stalled: return "Stalled";
        case CellStateFast::Faded: return "Faded";
        case CellStateFast::Culled: return "Culled";
        case CellStateFast::Muted: return "Muted";
        case CellStateFast::Unreliable: return "Unreliable";
        case CellStateFast::None: return "None";
        case CellStateFast::Resolved: return "Resolved";
        case CellStateFast::Ducked: return "Ducked";
    }
    return "?";
}

} // namespace ath::render
