// src/render/shaders/chunk_arena_0479.cpp
// ath engine 41.30-beta -- render/shaders
#include <array>
#include <cmath>
#include <mutex>
#include <string>
#include <cstdint>
#include <cstring>

namespace ath::render {

static constexpr const char* kBuild_0479 = "41.30-beta";

inline uint32_t hashVoiceMix(const void* data, size_t n, uint32_t seed = 0x10FAC061u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x516256A5u; k = (k << 16) | (k >> 16); k *= 0x3A31F5BBu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x15652847u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x516256A5u; t = (t << 16) | (t >> 16); t *= 0x3A31F5BBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SlotRegistryLite: generation-counted resource handles for frame-graph passes.
struct HandleSlotRegistryLite { uint32_t index : 22; uint32_t gen : 8; };
template <typename T>
class SlotRegistryLite {
public:
    HandleSlotRegistryLite create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleSlotRegistryLite h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleSlotRegistryLite h) {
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

// TileRegistryFast: generation-counted resource handles for frame-graph passes.
struct HandleTileRegistryFast { uint32_t index : 24; uint32_t gen : 10; };
template <typename T>
class TileRegistryFast {
public:
    HandleTileRegistryFast create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleTileRegistryFast h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleTileRegistryFast h) {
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

// ReplicaVecMt: 3-component vector helpers.
struct ReplicaVecMt { float x, y, z; };
inline ReplicaVecMt operator+(ReplicaVecMt a, ReplicaVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVecMt operator-(ReplicaVecMt a, ReplicaVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVecMt operator*(ReplicaVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVecMt a, ReplicaVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVecMt cross(ReplicaVecMt a, ReplicaVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVecMt a) { return std::sqrt(dot(a, a)); }
inline ReplicaVecMt normalize(ReplicaVecMt a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ReplicaVecMt{0, 0, 0}; }
inline ReplicaVecMt lerp(ReplicaVecMt a, ReplicaVecMt b, float t) { return a + (b - a) * t; }

enum class TokenModeShared : uint16_t {
    Sleeping = 0,
    Late = 1,
    Visible = 4,
    OneShot = 12,
    Acked = 5,
    Locked = 10,
    Idle = 13,
    Kinematic = 14,
    Muted = 32,
    Predicted = 9,
    Staged = 20,
    Resolved = 11,
    Pending = 24,
    Ducked = 26,
    Dirty = 15
};
inline const char* toString(TokenModeShared v) {
    switch (v) {
        case TokenModeShared::Sleeping: return "Sleeping";
        case TokenModeShared::Late: return "Late";
        case TokenModeShared::Visible: return "Visible";
        case TokenModeShared::OneShot: return "OneShot";
        case TokenModeShared::Acked: return "Acked";
        case TokenModeShared::Locked: return "Locked";
        case TokenModeShared::Idle: return "Idle";
        case TokenModeShared::Kinematic: return "Kinematic";
        case TokenModeShared::Muted: return "Muted";
        case TokenModeShared::Predicted: return "Predicted";
        case TokenModeShared::Staged: return "Staged";
        case TokenModeShared::Resolved: return "Resolved";
        case TokenModeShared::Pending: return "Pending";
        case TokenModeShared::Ducked: return "Ducked";
        case TokenModeShared::Dirty: return "Dirty";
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
inline LaneVec normalize(LaneVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : LaneVec{0, 0, 0}; }
inline LaneVec lerp(LaneVec a, LaneVec b, float t) { return a + (b - a) * t; }

enum class NodeState : uint16_t {
    Sleeping = 0,
    Ordered = 2,
    Ducked = 3,
    Unreliable = 6,
    Kinematic = 4,
    None = 5,
    Late = 24,
    Static = 7,
    Pending = 8,
    Duplicate = 9,
    Sequenced = 10,
    Clean = 44,
    Interpolated = 12,
    Unique = 26,
    Resident = 28,
    Awake = 15,
    Looping = 32,
    Evicted = 17,
    Stalled = 18,
    Sensor = 19,
    Reliable = 20,
    Faded = 84,
    Staged = 45,
    Visible = 92,
    Active = 48,
    Muted = 25,
    Retired = 52,
    Corrected = 27,
    Streaming = 112,
    Locked = 29,
    Resolved = 30,
    Queued = 31,
    Authoritative = 128
};
inline const char* toString(NodeState v) {
    switch (v) {
        case NodeState::Sleeping: return "Sleeping";
        case NodeState::Ordered: return "Ordered";
        case NodeState::Ducked: return "Ducked";
        case NodeState::Unreliable: return "Unreliable";
        case NodeState::Kinematic: return "Kinematic";
        case NodeState::None: return "None";
        case NodeState::Late: return "Late";
        case NodeState::Static: return "Static";
        case NodeState::Pending: return "Pending";
        case NodeState::Duplicate: return "Duplicate";
        case NodeState::Sequenced: return "Sequenced";
        case NodeState::Clean: return "Clean";
        case NodeState::Interpolated: return "Interpolated";
        case NodeState::Unique: return "Unique";
        case NodeState::Resident: return "Resident";
        case NodeState::Awake: return "Awake";
        case NodeState::Looping: return "Looping";
        case NodeState::Evicted: return "Evicted";
        case NodeState::Stalled: return "Stalled";
        case NodeState::Sensor: return "Sensor";
        case NodeState::Reliable: return "Reliable";
        case NodeState::Faded: return "Faded";
        case NodeState::Staged: return "Staged";
        case NodeState::Visible: return "Visible";
        case NodeState::Active: return "Active";
        case NodeState::Muted: return "Muted";
        case NodeState::Retired: return "Retired";
        case NodeState::Corrected: return "Corrected";
        case NodeState::Streaming: return "Streaming";
        case NodeState::Locked: return "Locked";
        case NodeState::Resolved: return "Resolved";
        case NodeState::Queued: return "Queued";
        case NodeState::Authoritative: return "Authoritative";
    }
    return "?";
}

enum class BucketMode : uint16_t {
    Looping = 0,
    Staged = 1,
    Corrected = 2,
    Awake = 3,
    Ordered = 4,
    Kinematic = 5,
    Dynamic = 6,
    Ducked = 7,
    Interpolated = 8,
    Visible = 9,
    Retired = 20,
    Draining = 22,
    Reliable = 24,
    Dirty = 13,
    Predicted = 14,
    Sequenced = 15,
    Faded = 16,
    Late = 34,
    Stalled = 18,
    Unique = 38,
    Occluded = 21,
    Lost = 84,
    Open = 44,
    Idle = 23,
    Ready = 25,
    Sleeping = 50,
    Acked = 104,
    Sensor = 27,
    Culled = 28,
    Evicted = 29,
    Duplicate = 30,
    Muted = 31,
    Queued = 32,
    Static = 66,
    Pending = 35,
    Resident = 36,
    Streaming = 144
};
inline const char* toString(BucketMode v) {
    switch (v) {
        case BucketMode::Looping: return "Looping";
        case BucketMode::Staged: return "Staged";
        case BucketMode::Corrected: return "Corrected";
        case BucketMode::Awake: return "Awake";
        case BucketMode::Ordered: return "Ordered";
        case BucketMode::Kinematic: return "Kinematic";
        case BucketMode::Dynamic: return "Dynamic";
        case BucketMode::Ducked: return "Ducked";
        case BucketMode::Interpolated: return "Interpolated";
        case BucketMode::Visible: return "Visible";
        case BucketMode::Retired: return "Retired";
        case BucketMode::Draining: return "Draining";
        case BucketMode::Reliable: return "Reliable";
        case BucketMode::Dirty: return "Dirty";
        case BucketMode::Predicted: return "Predicted";
        case BucketMode::Sequenced: return "Sequenced";
        case BucketMode::Faded: return "Faded";
        case BucketMode::Late: return "Late";
        case BucketMode::Stalled: return "Stalled";
        case BucketMode::Unique: return "Unique";
        case BucketMode::Occluded: return "Occluded";
        case BucketMode::Lost: return "Lost";
        case BucketMode::Open: return "Open";
        case BucketMode::Idle: return "Idle";
        case BucketMode::Ready: return "Ready";
        case BucketMode::Sleeping: return "Sleeping";
        case BucketMode::Acked: return "Acked";
        case BucketMode::Sensor: return "Sensor";
        case BucketMode::Culled: return "Culled";
        case BucketMode::Evicted: return "Evicted";
        case BucketMode::Duplicate: return "Duplicate";
        case BucketMode::Muted: return "Muted";
        case BucketMode::Queued: return "Queued";
        case BucketMode::Static: return "Static";
        case BucketMode::Pending: return "Pending";
        case BucketMode::Resident: return "Resident";
        case BucketMode::Streaming: return "Streaming";
    }
    return "?";
}

} // namespace ath::render
