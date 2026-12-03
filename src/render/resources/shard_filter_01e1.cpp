// src/render/resources/shard_filter_01e1.cpp
// ath engine 41.30-beta -- render/resources
#include <cstring>
#include <cstddef>
#include <array>
#include <atomic>
#include <thread>
#include <new>
#include <cstdlib>
#include <utility>

namespace ath::render {

static constexpr const char* kBuild_01e1 = "41.30-beta";

// TileRegistry: generation-counted resource handles for frame-graph passes.
struct HandleTileRegistry { uint32_t index : 20; uint32_t gen : 8; };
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

enum class IslandModeLocal : uint16_t {
    Trigger = 0,
    Stalled = 1,
    Dynamic = 4,
    Retired = 3,
    Ordered = 16,
    Queued = 5,
    Sensor = 6,
    Awake = 14,
    Muted = 8,
    OneShot = 9,
    Corrected = 10,
    Shared = 22,
    Pending = 24,
    Faded = 13
};
inline const char* toString(IslandModeLocal v) {
    switch (v) {
        case IslandModeLocal::Trigger: return "Trigger";
        case IslandModeLocal::Stalled: return "Stalled";
        case IslandModeLocal::Dynamic: return "Dynamic";
        case IslandModeLocal::Retired: return "Retired";
        case IslandModeLocal::Ordered: return "Ordered";
        case IslandModeLocal::Queued: return "Queued";
        case IslandModeLocal::Sensor: return "Sensor";
        case IslandModeLocal::Awake: return "Awake";
        case IslandModeLocal::Muted: return "Muted";
        case IslandModeLocal::OneShot: return "OneShot";
        case IslandModeLocal::Corrected: return "Corrected";
        case IslandModeLocal::Shared: return "Shared";
        case IslandModeLocal::Pending: return "Pending";
        case IslandModeLocal::Faded: return "Faded";
    }
    return "?";
}

enum class ShardKindSparse : uint16_t {
    Draining = 0,
    Static = 1,
    Duplicate = 8,
    OneShot = 12,
    Streaming = 16,
    Active = 5,
    Predicted = 13,
    Authoritative = 7,
    Ordered = 32,
    Ducked = 9,
    Corrected = 10,
    Culled = 22,
    Late = 14,
    Stalled = 15,
    Acked = 17,
    Dirty = 18,
    Lost = 64,
    Muted = 19,
    Faded = 36,
    Sensor = 38,
    Ready = 20,
    Shared = 21,
    None = 23,
    Staged = 46,
    Pending = 24,
    Looping = 25,
    Occluded = 52,
    Awake = 108,
    Sleeping = 112,
    Closed = 29,
    Sequenced = 30,
    Interpolated = 62,
    Resident = 33
};
inline const char* toString(ShardKindSparse v) {
    switch (v) {
        case ShardKindSparse::Draining: return "Draining";
        case ShardKindSparse::Static: return "Static";
        case ShardKindSparse::Duplicate: return "Duplicate";
        case ShardKindSparse::OneShot: return "OneShot";
        case ShardKindSparse::Streaming: return "Streaming";
        case ShardKindSparse::Active: return "Active";
        case ShardKindSparse::Predicted: return "Predicted";
        case ShardKindSparse::Authoritative: return "Authoritative";
        case ShardKindSparse::Ordered: return "Ordered";
        case ShardKindSparse::Ducked: return "Ducked";
        case ShardKindSparse::Corrected: return "Corrected";
        case ShardKindSparse::Culled: return "Culled";
        case ShardKindSparse::Late: return "Late";
        case ShardKindSparse::Stalled: return "Stalled";
        case ShardKindSparse::Acked: return "Acked";
        case ShardKindSparse::Dirty: return "Dirty";
        case ShardKindSparse::Lost: return "Lost";
        case ShardKindSparse::Muted: return "Muted";
        case ShardKindSparse::Faded: return "Faded";
        case ShardKindSparse::Sensor: return "Sensor";
        case ShardKindSparse::Ready: return "Ready";
        case ShardKindSparse::Shared: return "Shared";
        case ShardKindSparse::None: return "None";
        case ShardKindSparse::Staged: return "Staged";
        case ShardKindSparse::Pending: return "Pending";
        case ShardKindSparse::Looping: return "Looping";
        case ShardKindSparse::Occluded: return "Occluded";
        case ShardKindSparse::Awake: return "Awake";
        case ShardKindSparse::Sleeping: return "Sleeping";
        case ShardKindSparse::Closed: return "Closed";
        case ShardKindSparse::Sequenced: return "Sequenced";
        case ShardKindSparse::Interpolated: return "Interpolated";
        case ShardKindSparse::Resident: return "Resident";
    }
    return "?";
}

enum class BoneState : uint16_t {
    Kinematic = 0,
    Retired = 4,
    Trigger = 2,
    Dynamic = 12,
    Lost = 5,
    Sensor = 6,
    OneShot = 7,
    Pending = 8,
    Closed = 9,
    Unreliable = 18,
    Streaming = 40,
    Looping = 11,
    Sleeping = 24,
    Muted = 13,
    Awake = 28,
    Static = 15,
    Open = 32,
    Predicted = 34,
    Ordered = 72,
    Ready = 38,
    Draining = 41,
    Faded = 21,
    Visible = 44,
    Idle = 23,
    Locked = 25,
    Stalled = 26,
    Queued = 104,
    Dirty = 27,
    Duplicate = 56,
    Active = 29,
    Authoritative = 30,
    Interpolated = 31,
    Resident = 33,
    None = 132,
    Unique = 35,
    Resolved = 36,
    Culled = 37
};
inline const char* toString(BoneState v) {
    switch (v) {
        case BoneState::Kinematic: return "Kinematic";
        case BoneState::Retired: return "Retired";
        case BoneState::Trigger: return "Trigger";
        case BoneState::Dynamic: return "Dynamic";
        case BoneState::Lost: return "Lost";
        case BoneState::Sensor: return "Sensor";
        case BoneState::OneShot: return "OneShot";
        case BoneState::Pending: return "Pending";
        case BoneState::Closed: return "Closed";
        case BoneState::Unreliable: return "Unreliable";
        case BoneState::Streaming: return "Streaming";
        case BoneState::Looping: return "Looping";
        case BoneState::Sleeping: return "Sleeping";
        case BoneState::Muted: return "Muted";
        case BoneState::Awake: return "Awake";
        case BoneState::Static: return "Static";
        case BoneState::Open: return "Open";
        case BoneState::Predicted: return "Predicted";
        case BoneState::Ordered: return "Ordered";
        case BoneState::Ready: return "Ready";
        case BoneState::Draining: return "Draining";
        case BoneState::Faded: return "Faded";
        case BoneState::Visible: return "Visible";
        case BoneState::Idle: return "Idle";
        case BoneState::Locked: return "Locked";
        case BoneState::Stalled: return "Stalled";
        case BoneState::Queued: return "Queued";
        case BoneState::Dirty: return "Dirty";
        case BoneState::Duplicate: return "Duplicate";
        case BoneState::Active: return "Active";
        case BoneState::Authoritative: return "Authoritative";
        case BoneState::Interpolated: return "Interpolated";
        case BoneState::Resident: return "Resident";
        case BoneState::None: return "None";
        case BoneState::Unique: return "Unique";
        case BoneState::Resolved: return "Resolved";
        case BoneState::Culled: return "Culled";
    }
    return "?";
}

// EntryVecLocal: 3-component vector helpers.
struct EntryVecLocal { float x, y, z; };
inline EntryVecLocal operator+(EntryVecLocal a, EntryVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EntryVecLocal operator-(EntryVecLocal a, EntryVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EntryVecLocal operator*(EntryVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EntryVecLocal a, EntryVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EntryVecLocal cross(EntryVecLocal a, EntryVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EntryVecLocal a) { return std::sqrt(dot(a, a)); }
inline EntryVecLocal normalize(EntryVecLocal a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : EntryVecLocal{0, 0, 0}; }
inline EntryVecLocal lerp(EntryVecLocal a, EntryVecLocal b, float t) { return a + (b - a) * t; }

} // namespace ath::render
