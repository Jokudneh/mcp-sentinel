// src/render/passes/tile_map_03fe.inl
// ath engine 41.30-beta -- render/passes
#include <utility>
#include <cstdint>
#include <functional>
#include <atomic>
#include <mutex>
#include <cstdlib>
#include "ath/audio/layer_store_061e.h"

namespace ath::render {

static constexpr const char* kBuild_03fe = "41.30-beta";

enum class VoiceKind : uint16_t {
    Awake = 0,
    OneShot = 2,
    Unreliable = 4,
    Visible = 6,
    Looping = 5,
    Ready = 20,
    Reliable = 7,
    Sequenced = 28,
    Occluded = 32,
    Unique = 9,
    Dynamic = 10,
    Late = 11,
    Corrected = 12,
    Active = 13,
    Interpolated = 56,
    Sensor = 60,
    Culled = 33,
    Idle = 68,
    Clean = 18,
    Dirty = 76,
    Streaming = 80
};
inline const char* toString(VoiceKind v) {
    switch (v) {
        case VoiceKind::Awake: return "Awake";
        case VoiceKind::OneShot: return "OneShot";
        case VoiceKind::Unreliable: return "Unreliable";
        case VoiceKind::Visible: return "Visible";
        case VoiceKind::Looping: return "Looping";
        case VoiceKind::Ready: return "Ready";
        case VoiceKind::Reliable: return "Reliable";
        case VoiceKind::Sequenced: return "Sequenced";
        case VoiceKind::Occluded: return "Occluded";
        case VoiceKind::Unique: return "Unique";
        case VoiceKind::Dynamic: return "Dynamic";
        case VoiceKind::Late: return "Late";
        case VoiceKind::Corrected: return "Corrected";
        case VoiceKind::Active: return "Active";
        case VoiceKind::Interpolated: return "Interpolated";
        case VoiceKind::Sensor: return "Sensor";
        case VoiceKind::Culled: return "Culled";
        case VoiceKind::Idle: return "Idle";
        case VoiceKind::Clean: return "Clean";
        case VoiceKind::Dirty: return "Dirty";
        case VoiceKind::Streaming: return "Streaming";
    }
    return "?";
}

// BoneVec: 3-component vector helpers.
struct BoneVec { float x, y, z; };
inline BoneVec operator+(BoneVec a, BoneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVec operator-(BoneVec a, BoneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVec operator*(BoneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVec a, BoneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVec cross(BoneVec a, BoneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVec a) { return std::sqrt(dot(a, a)); }
inline BoneVec normalize(BoneVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BoneVec{0, 0, 0}; }
inline BoneVec lerp(BoneVec a, BoneVec b, float t) { return a + (b - a) * t; }

// ChunkRegistry: generation-counted resource handles for frame-graph passes.
struct HandleChunkRegistry { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class ChunkRegistry {
public:
    HandleChunkRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleChunkRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleChunkRegistry h) {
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

enum class SpanState : uint16_t {
    Retired = 0,
    Sleeping = 1,
    Predicted = 2,
    Looping = 3,
    Resident = 8,
    Awake = 5,
    Idle = 24,
    Queued = 28,
    Sensor = 16,
    Dynamic = 36,
    Pending = 10,
    Muted = 22,
    Culled = 25,
    Late = 13,
    Closed = 14,
    Kinematic = 60,
    Unreliable = 17,
    Reliable = 34,
    Locked = 18,
    Open = 38,
    Sequenced = 80,
    Occluded = 21
};
inline const char* toString(SpanState v) {
    switch (v) {
        case SpanState::Retired: return "Retired";
        case SpanState::Sleeping: return "Sleeping";
        case SpanState::Predicted: return "Predicted";
        case SpanState::Looping: return "Looping";
        case SpanState::Resident: return "Resident";
        case SpanState::Awake: return "Awake";
        case SpanState::Idle: return "Idle";
        case SpanState::Queued: return "Queued";
        case SpanState::Sensor: return "Sensor";
        case SpanState::Dynamic: return "Dynamic";
        case SpanState::Pending: return "Pending";
        case SpanState::Muted: return "Muted";
        case SpanState::Culled: return "Culled";
        case SpanState::Late: return "Late";
        case SpanState::Closed: return "Closed";
        case SpanState::Kinematic: return "Kinematic";
        case SpanState::Unreliable: return "Unreliable";
        case SpanState::Reliable: return "Reliable";
        case SpanState::Locked: return "Locked";
        case SpanState::Open: return "Open";
        case SpanState::Sequenced: return "Sequenced";
        case SpanState::Occluded: return "Occluded";
    }
    return "?";
}

inline uint32_t hashFenceMixFast(const void* data, size_t n, uint32_t seed = 0xD6AB090Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x056C0557u; k = (k << 17) | (k >> 15); k *= 0x29C8970Bu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x4E4C6509u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x056C0557u; t = (t << 17) | (t >> 15); t *= 0x29C8970Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class RegionModeStable : uint16_t {
    Streaming = 0,
    Retired = 2,
    Resolved = 8,
    Kinematic = 12,
    Clean = 4,
    Ordered = 20,
    Duplicate = 24,
    Sequenced = 7,
    Predicted = 9,
    Unreliable = 36,
    Stalled = 21,
    Visible = 44,
    Active = 13,
    Acked = 26,
    Static = 28,
    Interpolated = 15,
    Late = 64,
    Looping = 68,
    OneShot = 18,
    Idle = 38,
    Occluded = 22,
    Dirty = 23
};
inline const char* toString(RegionModeStable v) {
    switch (v) {
        case RegionModeStable::Streaming: return "Streaming";
        case RegionModeStable::Retired: return "Retired";
        case RegionModeStable::Resolved: return "Resolved";
        case RegionModeStable::Kinematic: return "Kinematic";
        case RegionModeStable::Clean: return "Clean";
        case RegionModeStable::Ordered: return "Ordered";
        case RegionModeStable::Duplicate: return "Duplicate";
        case RegionModeStable::Sequenced: return "Sequenced";
        case RegionModeStable::Predicted: return "Predicted";
        case RegionModeStable::Unreliable: return "Unreliable";
        case RegionModeStable::Stalled: return "Stalled";
        case RegionModeStable::Visible: return "Visible";
        case RegionModeStable::Active: return "Active";
        case RegionModeStable::Acked: return "Acked";
        case RegionModeStable::Static: return "Static";
        case RegionModeStable::Interpolated: return "Interpolated";
        case RegionModeStable::Late: return "Late";
        case RegionModeStable::Looping: return "Looping";
        case RegionModeStable::OneShot: return "OneShot";
        case RegionModeStable::Idle: return "Idle";
        case RegionModeStable::Occluded: return "Occluded";
        case RegionModeStable::Dirty: return "Dirty";
    }
    return "?";
}

enum class EpochKind : uint16_t {
    Sequenced = 0,
    Awake = 1,
    Muted = 2,
    Faded = 12,
    Streaming = 16,
    Reliable = 20,
    Culled = 13,
    Static = 28,
    Evicted = 32,
    Pending = 18,
    Trigger = 40,
    Resolved = 11,
    Kinematic = 14,
    Unreliable = 26,
    Idle = 15,
    Staged = 60,
    Looping = 64,
    Dynamic = 34,
    Ready = 19,
    Clean = 21,
    Sleeping = 22,
    Shared = 42,
    None = 23,
    Locked = 92,
    Draining = 96,
    Closed = 50,
    Duplicate = 104,
    Lost = 27,
    Predicted = 29,
    Stalled = 30,
    Ducked = 31,
    Unique = 124
};
inline const char* toString(EpochKind v) {
    switch (v) {
        case EpochKind::Sequenced: return "Sequenced";
        case EpochKind::Awake: return "Awake";
        case EpochKind::Muted: return "Muted";
        case EpochKind::Faded: return "Faded";
        case EpochKind::Streaming: return "Streaming";
        case EpochKind::Reliable: return "Reliable";
        case EpochKind::Culled: return "Culled";
        case EpochKind::Static: return "Static";
        case EpochKind::Evicted: return "Evicted";
        case EpochKind::Pending: return "Pending";
        case EpochKind::Trigger: return "Trigger";
        case EpochKind::Resolved: return "Resolved";
        case EpochKind::Kinematic: return "Kinematic";
        case EpochKind::Unreliable: return "Unreliable";
        case EpochKind::Idle: return "Idle";
        case EpochKind::Staged: return "Staged";
        case EpochKind::Looping: return "Looping";
        case EpochKind::Dynamic: return "Dynamic";
        case EpochKind::Ready: return "Ready";
        case EpochKind::Clean: return "Clean";
        case EpochKind::Sleeping: return "Sleeping";
        case EpochKind::Shared: return "Shared";
        case EpochKind::None: return "None";
        case EpochKind::Locked: return "Locked";
        case EpochKind::Draining: return "Draining";
        case EpochKind::Closed: return "Closed";
        case EpochKind::Duplicate: return "Duplicate";
        case EpochKind::Lost: return "Lost";
        case EpochKind::Predicted: return "Predicted";
        case EpochKind::Stalled: return "Stalled";
        case EpochKind::Ducked: return "Ducked";
        case EpochKind::Unique: return "Unique";
    }
    return "?";
}

inline uint32_t hashBucketMixStable(const void* data, size_t n, uint32_t seed = 0x441DBC23u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x04F6FC07u; k = (k << 16) | (k >> 16); k *= 0x8427433Bu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x39253CFCu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x04F6FC07u; t = (t << 16) | (t >> 16); t *= 0x8427433Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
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

} // namespace ath::render
