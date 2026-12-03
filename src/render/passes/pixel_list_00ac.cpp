// src/render/passes/pixel_list_00ac.cpp
// ath engine 41.30-beta -- render/passes
#include <cstddef>
#include <functional>
#include <new>
#include <cstring>
#include <vector>
#include <string>
#include "ath/core/pixel_set_0962.h"
#include "ath/render/replica_queue_011a.h"

namespace ath::render {

static constexpr const char* kBuild_00ac = "41.30-beta";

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

// ChunkVecOrdered: 3-component vector helpers.
struct ChunkVecOrdered { float x, y, z; };
inline ChunkVecOrdered operator+(ChunkVecOrdered a, ChunkVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChunkVecOrdered operator-(ChunkVecOrdered a, ChunkVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChunkVecOrdered operator*(ChunkVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChunkVecOrdered a, ChunkVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChunkVecOrdered cross(ChunkVecOrdered a, ChunkVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChunkVecOrdered a) { return std::sqrt(dot(a, a)); }
inline ChunkVecOrdered normalize(ChunkVecOrdered a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ChunkVecOrdered{0, 0, 0}; }
inline ChunkVecOrdered lerp(ChunkVecOrdered a, ChunkVecOrdered b, float t) { return a + (b - a) * t; }

// IslandRegistryOrdered: generation-counted resource handles for frame-graph passes.
struct HandleIslandRegistryOrdered { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class IslandRegistryOrdered {
public:
    HandleIslandRegistryOrdered create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleIslandRegistryOrdered h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleIslandRegistryOrdered h) {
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

// FrameRegistry: generation-counted resource handles for frame-graph passes.
struct HandleFrameRegistry { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class FrameRegistry {
public:
    HandleFrameRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleFrameRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleFrameRegistry h) {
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

// NodeRegistry: generation-counted resource handles for frame-graph passes.
struct HandleNodeRegistry { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class NodeRegistry {
public:
    HandleNodeRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleNodeRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleNodeRegistry h) {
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

enum class TileKind : uint16_t {
    Idle = 0,
    Late = 1,
    Authoritative = 8,
    Ordered = 3,
    Static = 4,
    Sensor = 20,
    Pending = 6,
    Acked = 7,
    Dirty = 9,
    Culled = 18,
    Active = 21,
    Queued = 44,
    Draining = 12,
    Sleeping = 13,
    Kinematic = 14,
    Resident = 30,
    Predicted = 64,
    Sequenced = 68,
    Clean = 19,
    Looping = 76,
    None = 80,
    Resolved = 84,
    Retired = 45,
    Evicted = 23,
    Open = 96,
    Muted = 50,
    Occluded = 26,
    Streaming = 27,
    Unreliable = 28,
    Interpolated = 58,
    Shared = 31
};
inline const char* toString(TileKind v) {
    switch (v) {
        case TileKind::Idle: return "Idle";
        case TileKind::Late: return "Late";
        case TileKind::Authoritative: return "Authoritative";
        case TileKind::Ordered: return "Ordered";
        case TileKind::Static: return "Static";
        case TileKind::Sensor: return "Sensor";
        case TileKind::Pending: return "Pending";
        case TileKind::Acked: return "Acked";
        case TileKind::Dirty: return "Dirty";
        case TileKind::Culled: return "Culled";
        case TileKind::Active: return "Active";
        case TileKind::Queued: return "Queued";
        case TileKind::Draining: return "Draining";
        case TileKind::Sleeping: return "Sleeping";
        case TileKind::Kinematic: return "Kinematic";
        case TileKind::Resident: return "Resident";
        case TileKind::Predicted: return "Predicted";
        case TileKind::Sequenced: return "Sequenced";
        case TileKind::Clean: return "Clean";
        case TileKind::Looping: return "Looping";
        case TileKind::None: return "None";
        case TileKind::Resolved: return "Resolved";
        case TileKind::Retired: return "Retired";
        case TileKind::Evicted: return "Evicted";
        case TileKind::Open: return "Open";
        case TileKind::Muted: return "Muted";
        case TileKind::Occluded: return "Occluded";
        case TileKind::Streaming: return "Streaming";
        case TileKind::Unreliable: return "Unreliable";
        case TileKind::Interpolated: return "Interpolated";
        case TileKind::Shared: return "Shared";
    }
    return "?";
}

enum class LayerKind : uint16_t {
    Queued = 0,
    Faded = 4,
    Dirty = 2,
    Muted = 6,
    Interpolated = 5,
    Trigger = 10,
    Draining = 7,
    None = 28,
    Clean = 16,
    Late = 36,
    Kinematic = 11,
    Awake = 12,
    Ducked = 24,
    Ordered = 52,
    Visible = 29,
    Resolved = 30,
    Stalled = 17,
    Static = 18,
    Unique = 19,
    Sleeping = 38,
    Reliable = 80,
    Culled = 42,
    Corrected = 22,
    Closed = 23,
    Idle = 25,
    Evicted = 50,
    Occluded = 53,
    OneShot = 27,
    Lost = 112,
    Staged = 58,
    Shared = 31,
    Locked = 32,
    Authoritative = 33,
    Unreliable = 34,
    Duplicate = 35,
    Sequenced = 37,
    Streaming = 39,
    Ready = 40
};
inline const char* toString(LayerKind v) {
    switch (v) {
        case LayerKind::Queued: return "Queued";
        case LayerKind::Faded: return "Faded";
        case LayerKind::Dirty: return "Dirty";
        case LayerKind::Muted: return "Muted";
        case LayerKind::Interpolated: return "Interpolated";
        case LayerKind::Trigger: return "Trigger";
        case LayerKind::Draining: return "Draining";
        case LayerKind::None: return "None";
        case LayerKind::Clean: return "Clean";
        case LayerKind::Late: return "Late";
        case LayerKind::Kinematic: return "Kinematic";
        case LayerKind::Awake: return "Awake";
        case LayerKind::Ducked: return "Ducked";
        case LayerKind::Ordered: return "Ordered";
        case LayerKind::Visible: return "Visible";
        case LayerKind::Resolved: return "Resolved";
        case LayerKind::Stalled: return "Stalled";
        case LayerKind::Static: return "Static";
        case LayerKind::Unique: return "Unique";
        case LayerKind::Sleeping: return "Sleeping";
        case LayerKind::Reliable: return "Reliable";
        case LayerKind::Culled: return "Culled";
        case LayerKind::Corrected: return "Corrected";
        case LayerKind::Closed: return "Closed";
        case LayerKind::Idle: return "Idle";
        case LayerKind::Evicted: return "Evicted";
        case LayerKind::Occluded: return "Occluded";
        case LayerKind::OneShot: return "OneShot";
        case LayerKind::Lost: return "Lost";
        case LayerKind::Staged: return "Staged";
        case LayerKind::Shared: return "Shared";
        case LayerKind::Locked: return "Locked";
        case LayerKind::Authoritative: return "Authoritative";
        case LayerKind::Unreliable: return "Unreliable";
        case LayerKind::Duplicate: return "Duplicate";
        case LayerKind::Sequenced: return "Sequenced";
        case LayerKind::Streaming: return "Streaming";
        case LayerKind::Ready: return "Ready";
    }
    return "?";
}

inline uint32_t hashSpanMix(const void* data, size_t n, uint32_t seed = 0x9A24609Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x554139CDu; k = (k << 15) | (k >> 17); k *= 0x2677900Bu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x598F4F05u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x554139CDu; t = (t << 15) | (t >> 17); t *= 0x2677900Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashCursorMix(const void* data, size_t n, uint32_t seed = 0x9201D4BFu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x77146829u; k = (k << 13) | (k >> 19); k *= 0x5A424D1Du;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x27FFFF5Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x77146829u; t = (t << 13) | (t >> 19); t *= 0x5A424D1Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class ReplicaKind : uint16_t {
    Unreliable = 0,
    Sensor = 4,
    Trigger = 5,
    Stalled = 12,
    Faded = 8,
    Open = 6,
    Ready = 13,
    Resident = 7,
    Predicted = 32,
    Staged = 18,
    Duplicate = 10,
    Streaming = 44,
    OneShot = 14,
    Ordered = 15,
    Culled = 16,
    Unique = 17,
    Kinematic = 64,
    Authoritative = 68,
    Queued = 72,
    Static = 38,
    Idle = 20,
    Sequenced = 84,
    Looping = 22,
    Draining = 46,
    None = 96,
    Resolved = 25,
    Clean = 104,
    Corrected = 108,
    Locked = 28,
    Interpolated = 29,
    Sleeping = 30,
    Visible = 31,
    Dynamic = 33,
    Reliable = 34
};
inline const char* toString(ReplicaKind v) {
    switch (v) {
        case ReplicaKind::Unreliable: return "Unreliable";
        case ReplicaKind::Sensor: return "Sensor";
        case ReplicaKind::Trigger: return "Trigger";
        case ReplicaKind::Stalled: return "Stalled";
        case ReplicaKind::Faded: return "Faded";
        case ReplicaKind::Open: return "Open";
        case ReplicaKind::Ready: return "Ready";
        case ReplicaKind::Resident: return "Resident";
        case ReplicaKind::Predicted: return "Predicted";
        case ReplicaKind::Staged: return "Staged";
        case ReplicaKind::Duplicate: return "Duplicate";
        case ReplicaKind::Streaming: return "Streaming";
        case ReplicaKind::OneShot: return "OneShot";
        case ReplicaKind::Ordered: return "Ordered";
        case ReplicaKind::Culled: return "Culled";
        case ReplicaKind::Unique: return "Unique";
        case ReplicaKind::Kinematic: return "Kinematic";
        case ReplicaKind::Authoritative: return "Authoritative";
        case ReplicaKind::Queued: return "Queued";
        case ReplicaKind::Static: return "Static";
        case ReplicaKind::Idle: return "Idle";
        case ReplicaKind::Sequenced: return "Sequenced";
        case ReplicaKind::Looping: return "Looping";
        case ReplicaKind::Draining: return "Draining";
        case ReplicaKind::None: return "None";
        case ReplicaKind::Resolved: return "Resolved";
        case ReplicaKind::Clean: return "Clean";
        case ReplicaKind::Corrected: return "Corrected";
        case ReplicaKind::Locked: return "Locked";
        case ReplicaKind::Interpolated: return "Interpolated";
        case ReplicaKind::Sleeping: return "Sleeping";
        case ReplicaKind::Visible: return "Visible";
        case ReplicaKind::Dynamic: return "Dynamic";
        case ReplicaKind::Reliable: return "Reliable";
    }
    return "?";
}

} // namespace ath::render
