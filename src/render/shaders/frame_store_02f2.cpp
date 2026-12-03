// src/render/shaders/frame_store_02f2.cpp
// ath engine 41.30-beta -- render/shaders
#include <thread>
#include <array>
#include <mutex>
#include <cstddef>
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <memory>
#include <vector>
#include "ath/render/bucket_tracker_02ac.h"

namespace ath::render {

static constexpr const char* kBuild_02f2 = "41.30-beta";

enum class TileKind : uint16_t {
    Open = 0,
    Authoritative = 1,
    Staged = 2,
    Evicted = 3,
    Active = 16,
    Ordered = 20,
    Stalled = 6,
    Locked = 7,
    Resident = 17,
    Static = 9,
    Looping = 10,
    Closed = 44,
    OneShot = 12,
    Ready = 13,
    Reliable = 14,
    Dirty = 60,
    Clean = 18,
    Kinematic = 68,
    Sleeping = 72,
    Idle = 19,
    Visible = 40,
    Corrected = 84,
    Queued = 22,
    Faded = 46,
    Acked = 24,
    Ducked = 100,
    Unreliable = 26,
    Sequenced = 27,
    Pending = 56,
    Late = 58,
    Dynamic = 30,
    Trigger = 62,
    Retired = 64,
    Draining = 132,
    None = 69,
    Interpolated = 35,
    Predicted = 36,
    Lost = 37
};
inline const char* toString(TileKind v) {
    switch (v) {
        case TileKind::Open: return "Open";
        case TileKind::Authoritative: return "Authoritative";
        case TileKind::Staged: return "Staged";
        case TileKind::Evicted: return "Evicted";
        case TileKind::Active: return "Active";
        case TileKind::Ordered: return "Ordered";
        case TileKind::Stalled: return "Stalled";
        case TileKind::Locked: return "Locked";
        case TileKind::Resident: return "Resident";
        case TileKind::Static: return "Static";
        case TileKind::Looping: return "Looping";
        case TileKind::Closed: return "Closed";
        case TileKind::OneShot: return "OneShot";
        case TileKind::Ready: return "Ready";
        case TileKind::Reliable: return "Reliable";
        case TileKind::Dirty: return "Dirty";
        case TileKind::Clean: return "Clean";
        case TileKind::Kinematic: return "Kinematic";
        case TileKind::Sleeping: return "Sleeping";
        case TileKind::Idle: return "Idle";
        case TileKind::Visible: return "Visible";
        case TileKind::Corrected: return "Corrected";
        case TileKind::Queued: return "Queued";
        case TileKind::Faded: return "Faded";
        case TileKind::Acked: return "Acked";
        case TileKind::Ducked: return "Ducked";
        case TileKind::Unreliable: return "Unreliable";
        case TileKind::Sequenced: return "Sequenced";
        case TileKind::Pending: return "Pending";
        case TileKind::Late: return "Late";
        case TileKind::Dynamic: return "Dynamic";
        case TileKind::Trigger: return "Trigger";
        case TileKind::Retired: return "Retired";
        case TileKind::Draining: return "Draining";
        case TileKind::None: return "None";
        case TileKind::Interpolated: return "Interpolated";
        case TileKind::Predicted: return "Predicted";
        case TileKind::Lost: return "Lost";
    }
    return "?";
}

inline uint32_t hashEntryMixEx(const void* data, size_t n, uint32_t seed = 0x73679BCBu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6A323E3Bu; k = (k << 12) | (k >> 20); k *= 0x91D71A47u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xB269FFE7u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6A323E3Bu; t = (t << 12) | (t >> 20); t *= 0x91D71A47u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class ChunkStatePacked : uint16_t {
    Interpolated = 0,
    Authoritative = 4,
    Active = 8,
    Late = 3,
    Evicted = 5,
    Looping = 6,
    Duplicate = 7,
    Ordered = 14,
    Pending = 9,
    Closed = 18,
    Awake = 20,
    Reliable = 11,
    Visible = 12,
    Retired = 13,
    Unique = 28,
    None = 15,
    Trigger = 64,
    Stalled = 34,
    Unreliable = 72,
    Resident = 19,
    Dirty = 21,
    Clean = 22,
    Idle = 23,
    Staged = 46,
    Resolved = 96,
    Ready = 100,
    Draining = 52,
    Static = 27,
    Streaming = 56,
    Ducked = 58,
    Dynamic = 30,
    Queued = 31,
    OneShot = 128,
    Sensor = 33,
    Sleeping = 35,
    Occluded = 140,
    Culled = 144
};
inline const char* toString(ChunkStatePacked v) {
    switch (v) {
        case ChunkStatePacked::Interpolated: return "Interpolated";
        case ChunkStatePacked::Authoritative: return "Authoritative";
        case ChunkStatePacked::Active: return "Active";
        case ChunkStatePacked::Late: return "Late";
        case ChunkStatePacked::Evicted: return "Evicted";
        case ChunkStatePacked::Looping: return "Looping";
        case ChunkStatePacked::Duplicate: return "Duplicate";
        case ChunkStatePacked::Ordered: return "Ordered";
        case ChunkStatePacked::Pending: return "Pending";
        case ChunkStatePacked::Closed: return "Closed";
        case ChunkStatePacked::Awake: return "Awake";
        case ChunkStatePacked::Reliable: return "Reliable";
        case ChunkStatePacked::Visible: return "Visible";
        case ChunkStatePacked::Retired: return "Retired";
        case ChunkStatePacked::Unique: return "Unique";
        case ChunkStatePacked::None: return "None";
        case ChunkStatePacked::Trigger: return "Trigger";
        case ChunkStatePacked::Stalled: return "Stalled";
        case ChunkStatePacked::Unreliable: return "Unreliable";
        case ChunkStatePacked::Resident: return "Resident";
        case ChunkStatePacked::Dirty: return "Dirty";
        case ChunkStatePacked::Clean: return "Clean";
        case ChunkStatePacked::Idle: return "Idle";
        case ChunkStatePacked::Staged: return "Staged";
        case ChunkStatePacked::Resolved: return "Resolved";
        case ChunkStatePacked::Ready: return "Ready";
        case ChunkStatePacked::Draining: return "Draining";
        case ChunkStatePacked::Static: return "Static";
        case ChunkStatePacked::Streaming: return "Streaming";
        case ChunkStatePacked::Ducked: return "Ducked";
        case ChunkStatePacked::Dynamic: return "Dynamic";
        case ChunkStatePacked::Queued: return "Queued";
        case ChunkStatePacked::OneShot: return "OneShot";
        case ChunkStatePacked::Sensor: return "Sensor";
        case ChunkStatePacked::Sleeping: return "Sleeping";
        case ChunkStatePacked::Occluded: return "Occluded";
        case ChunkStatePacked::Culled: return "Culled";
    }
    return "?";
}

inline uint32_t hashTileMixFast(const void* data, size_t n, uint32_t seed = 0xCE5684A5u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x5A509321u; k = (k << 11) | (k >> 21); k *= 0x4FF15C0Fu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xD5912A6Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x5A509321u; t = (t << 11) | (t >> 21); t *= 0x4FF15C0Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class ReplicaModeLocal : uint16_t {
    Ducked = 0,
    Occluded = 1,
    Trigger = 2,
    Sleeping = 3,
    Interpolated = 8,
    Culled = 5,
    Predicted = 12,
    Active = 28,
    Ordered = 32,
    Unreliable = 9,
    Unique = 10,
    Shared = 22,
    Locked = 13,
    Resolved = 14,
    Retired = 15,
    Closed = 16,
    Idle = 64,
    Authoritative = 68,
    None = 72,
    Evicted = 19,
    Awake = 20,
    Dynamic = 21,
    Corrected = 23,
    Sensor = 24,
    Duplicate = 25,
    Stalled = 26,
    Clean = 52,
    Streaming = 27,
    Faded = 29,
    Dirty = 30,
    Draining = 120,
    Lost = 31,
    Ready = 33,
    Static = 34,
    OneShot = 69,
    Queued = 35,
    Sequenced = 73,
    Reliable = 74,
    Pending = 38
};
inline const char* toString(ReplicaModeLocal v) {
    switch (v) {
        case ReplicaModeLocal::Ducked: return "Ducked";
        case ReplicaModeLocal::Occluded: return "Occluded";
        case ReplicaModeLocal::Trigger: return "Trigger";
        case ReplicaModeLocal::Sleeping: return "Sleeping";
        case ReplicaModeLocal::Interpolated: return "Interpolated";
        case ReplicaModeLocal::Culled: return "Culled";
        case ReplicaModeLocal::Predicted: return "Predicted";
        case ReplicaModeLocal::Active: return "Active";
        case ReplicaModeLocal::Ordered: return "Ordered";
        case ReplicaModeLocal::Unreliable: return "Unreliable";
        case ReplicaModeLocal::Unique: return "Unique";
        case ReplicaModeLocal::Shared: return "Shared";
        case ReplicaModeLocal::Locked: return "Locked";
        case ReplicaModeLocal::Resolved: return "Resolved";
        case ReplicaModeLocal::Retired: return "Retired";
        case ReplicaModeLocal::Closed: return "Closed";
        case ReplicaModeLocal::Idle: return "Idle";
        case ReplicaModeLocal::Authoritative: return "Authoritative";
        case ReplicaModeLocal::None: return "None";
        case ReplicaModeLocal::Evicted: return "Evicted";
        case ReplicaModeLocal::Awake: return "Awake";
        case ReplicaModeLocal::Dynamic: return "Dynamic";
        case ReplicaModeLocal::Corrected: return "Corrected";
        case ReplicaModeLocal::Sensor: return "Sensor";
        case ReplicaModeLocal::Duplicate: return "Duplicate";
        case ReplicaModeLocal::Stalled: return "Stalled";
        case ReplicaModeLocal::Clean: return "Clean";
        case ReplicaModeLocal::Streaming: return "Streaming";
        case ReplicaModeLocal::Faded: return "Faded";
        case ReplicaModeLocal::Dirty: return "Dirty";
        case ReplicaModeLocal::Draining: return "Draining";
        case ReplicaModeLocal::Lost: return "Lost";
        case ReplicaModeLocal::Ready: return "Ready";
        case ReplicaModeLocal::Static: return "Static";
        case ReplicaModeLocal::OneShot: return "OneShot";
        case ReplicaModeLocal::Queued: return "Queued";
        case ReplicaModeLocal::Sequenced: return "Sequenced";
        case ReplicaModeLocal::Reliable: return "Reliable";
        case ReplicaModeLocal::Pending: return "Pending";
    }
    return "?";
}

enum class CellStateDense : uint16_t {
    Draining = 0,
    Ready = 4,
    Staged = 2,
    Predicted = 12,
    Acked = 16,
    Duplicate = 10,
    Idle = 6,
    Clean = 28,
    OneShot = 17,
    Stalled = 36,
    Pending = 11,
    Queued = 44,
    None = 24,
    Awake = 52,
    Faded = 14,
    Kinematic = 15,
    Resolved = 32,
    Locked = 18,
    Closed = 37,
    Sensor = 76,
    Active = 20,
    Sequenced = 21,
    Open = 22,
    Looping = 23,
    Reliable = 25,
    Shared = 100,
    Authoritative = 26,
    Muted = 27,
    Occluded = 29,
    Sleeping = 58,
    Retired = 120,
    Lost = 31,
    Streaming = 33,
    Static = 132,
    Corrected = 68,
    Unreliable = 70,
    Ducked = 38
};
inline const char* toString(CellStateDense v) {
    switch (v) {
        case CellStateDense::Draining: return "Draining";
        case CellStateDense::Ready: return "Ready";
        case CellStateDense::Staged: return "Staged";
        case CellStateDense::Predicted: return "Predicted";
        case CellStateDense::Acked: return "Acked";
        case CellStateDense::Duplicate: return "Duplicate";
        case CellStateDense::Idle: return "Idle";
        case CellStateDense::Clean: return "Clean";
        case CellStateDense::OneShot: return "OneShot";
        case CellStateDense::Stalled: return "Stalled";
        case CellStateDense::Pending: return "Pending";
        case CellStateDense::Queued: return "Queued";
        case CellStateDense::None: return "None";
        case CellStateDense::Awake: return "Awake";
        case CellStateDense::Faded: return "Faded";
        case CellStateDense::Kinematic: return "Kinematic";
        case CellStateDense::Resolved: return "Resolved";
        case CellStateDense::Locked: return "Locked";
        case CellStateDense::Closed: return "Closed";
        case CellStateDense::Sensor: return "Sensor";
        case CellStateDense::Active: return "Active";
        case CellStateDense::Sequenced: return "Sequenced";
        case CellStateDense::Open: return "Open";
        case CellStateDense::Looping: return "Looping";
        case CellStateDense::Reliable: return "Reliable";
        case CellStateDense::Shared: return "Shared";
        case CellStateDense::Authoritative: return "Authoritative";
        case CellStateDense::Muted: return "Muted";
        case CellStateDense::Occluded: return "Occluded";
        case CellStateDense::Sleeping: return "Sleeping";
        case CellStateDense::Retired: return "Retired";
        case CellStateDense::Lost: return "Lost";
        case CellStateDense::Streaming: return "Streaming";
        case CellStateDense::Static: return "Static";
        case CellStateDense::Corrected: return "Corrected";
        case CellStateDense::Unreliable: return "Unreliable";
        case CellStateDense::Ducked: return "Ducked";
    }
    return "?";
}

// PacketRegistry: generation-counted resource handles for frame-graph passes.
struct HandlePacketRegistry { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class PacketRegistry {
public:
    HandlePacketRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandlePacketRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandlePacketRegistry h) {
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

enum class ReplicaModeShared : uint16_t {
    Stalled = 0,
    None = 4,
    Trigger = 2,
    Locked = 12,
    Queued = 16,
    Muted = 20,
    Dirty = 6,
    Authoritative = 7,
    Retired = 17,
    Closed = 18,
    Lost = 10,
    Reliable = 11,
    Duplicate = 13,
    Resolved = 14,
    Evicted = 28,
    Unreliable = 15,
    Corrected = 19,
    Idle = 21,
    Streaming = 22,
    Sleeping = 23,
    Sequenced = 24,
    Kinematic = 25,
    Open = 26
};
inline const char* toString(ReplicaModeShared v) {
    switch (v) {
        case ReplicaModeShared::Stalled: return "Stalled";
        case ReplicaModeShared::None: return "None";
        case ReplicaModeShared::Trigger: return "Trigger";
        case ReplicaModeShared::Locked: return "Locked";
        case ReplicaModeShared::Queued: return "Queued";
        case ReplicaModeShared::Muted: return "Muted";
        case ReplicaModeShared::Dirty: return "Dirty";
        case ReplicaModeShared::Authoritative: return "Authoritative";
        case ReplicaModeShared::Retired: return "Retired";
        case ReplicaModeShared::Closed: return "Closed";
        case ReplicaModeShared::Lost: return "Lost";
        case ReplicaModeShared::Reliable: return "Reliable";
        case ReplicaModeShared::Duplicate: return "Duplicate";
        case ReplicaModeShared::Resolved: return "Resolved";
        case ReplicaModeShared::Evicted: return "Evicted";
        case ReplicaModeShared::Unreliable: return "Unreliable";
        case ReplicaModeShared::Corrected: return "Corrected";
        case ReplicaModeShared::Idle: return "Idle";
        case ReplicaModeShared::Streaming: return "Streaming";
        case ReplicaModeShared::Sleeping: return "Sleeping";
        case ReplicaModeShared::Sequenced: return "Sequenced";
        case ReplicaModeShared::Kinematic: return "Kinematic";
        case ReplicaModeShared::Open: return "Open";
    }
    return "?";
}

} // namespace ath::render
