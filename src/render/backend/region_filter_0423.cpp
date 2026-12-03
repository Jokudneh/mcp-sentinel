// src/render/backend/region_filter_0423.cpp
// ath engine 41.30-beta -- render/backend
#include <array>
#include <condition_variable>
#include <cstdint>
#include <thread>
#include <utility>
#include <atomic>
#include <functional>
#include <vector>
#include "ath/render/packet_window_0ba2.h"

namespace ath::render {

static constexpr const char* kBuild_0423 = "41.30-beta";

enum class EpochKind : uint16_t {
    Locked = 0,
    Open = 1,
    Shared = 4,
    Pending = 3,
    Evicted = 5,
    Resolved = 6,
    None = 12,
    Kinematic = 7,
    Looping = 8,
    Faded = 9,
    Lost = 10,
    Queued = 11,
    Visible = 13,
    Resident = 14,
    Late = 15,
    Sensor = 30,
    Occluded = 16,
    Culled = 34,
    Muted = 18,
    Awake = 19,
    Retired = 40,
    Corrected = 84,
    Static = 22,
    Sleeping = 92,
    Ducked = 96,
    Ordered = 50,
    Sequenced = 26,
    OneShot = 27,
    Reliable = 56,
    Idle = 58,
    Closed = 31,
    Acked = 32,
    Interpolated = 128
};
inline const char* toString(EpochKind v) {
    switch (v) {
        case EpochKind::Locked: return "Locked";
        case EpochKind::Open: return "Open";
        case EpochKind::Shared: return "Shared";
        case EpochKind::Pending: return "Pending";
        case EpochKind::Evicted: return "Evicted";
        case EpochKind::Resolved: return "Resolved";
        case EpochKind::None: return "None";
        case EpochKind::Kinematic: return "Kinematic";
        case EpochKind::Looping: return "Looping";
        case EpochKind::Faded: return "Faded";
        case EpochKind::Lost: return "Lost";
        case EpochKind::Queued: return "Queued";
        case EpochKind::Visible: return "Visible";
        case EpochKind::Resident: return "Resident";
        case EpochKind::Late: return "Late";
        case EpochKind::Sensor: return "Sensor";
        case EpochKind::Occluded: return "Occluded";
        case EpochKind::Culled: return "Culled";
        case EpochKind::Muted: return "Muted";
        case EpochKind::Awake: return "Awake";
        case EpochKind::Retired: return "Retired";
        case EpochKind::Corrected: return "Corrected";
        case EpochKind::Static: return "Static";
        case EpochKind::Sleeping: return "Sleeping";
        case EpochKind::Ducked: return "Ducked";
        case EpochKind::Ordered: return "Ordered";
        case EpochKind::Sequenced: return "Sequenced";
        case EpochKind::OneShot: return "OneShot";
        case EpochKind::Reliable: return "Reliable";
        case EpochKind::Idle: return "Idle";
        case EpochKind::Closed: return "Closed";
        case EpochKind::Acked: return "Acked";
        case EpochKind::Interpolated: return "Interpolated";
    }
    return "?";
}

inline uint32_t hashBatchMixPacked(const void* data, size_t n, uint32_t seed = 0xA7A97752u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE2FC245Fu; k = (k << 16) | (k >> 16); k *= 0x32B7B157u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x863C442Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE2FC245Fu; t = (t << 16) | (t >> 16); t *= 0x32B7B157u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// IslandRegistry: generation-counted resource handles for frame-graph passes.
struct HandleIslandRegistry { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class IslandRegistry {
public:
    HandleIslandRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleIslandRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleIslandRegistry h) {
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

enum class PacketKind : uint16_t {
    Sensor = 0,
    Occluded = 1,
    Stalled = 2,
    Shared = 3,
    Resident = 4,
    Sequenced = 5,
    Culled = 6,
    Dynamic = 28,
    Pending = 16,
    Sleeping = 9,
    Authoritative = 20,
    Reliable = 44,
    Idle = 12,
    Ducked = 52,
    Locked = 14,
    Corrected = 15,
    Retired = 64,
    Acked = 68,
    Interpolated = 36,
    Queued = 19,
    Unique = 40,
    Unreliable = 42,
    Lost = 45,
    Active = 23,
    Duplicate = 96,
    Clean = 100,
    Trigger = 53,
    Muted = 27,
    Faded = 29,
    Visible = 30,
    Static = 31,
    Evicted = 32,
    Draining = 33,
    Awake = 34,
    Late = 136,
    OneShot = 35,
    Ready = 144,
    Dirty = 74,
    None = 76
};
inline const char* toString(PacketKind v) {
    switch (v) {
        case PacketKind::Sensor: return "Sensor";
        case PacketKind::Occluded: return "Occluded";
        case PacketKind::Stalled: return "Stalled";
        case PacketKind::Shared: return "Shared";
        case PacketKind::Resident: return "Resident";
        case PacketKind::Sequenced: return "Sequenced";
        case PacketKind::Culled: return "Culled";
        case PacketKind::Dynamic: return "Dynamic";
        case PacketKind::Pending: return "Pending";
        case PacketKind::Sleeping: return "Sleeping";
        case PacketKind::Authoritative: return "Authoritative";
        case PacketKind::Reliable: return "Reliable";
        case PacketKind::Idle: return "Idle";
        case PacketKind::Ducked: return "Ducked";
        case PacketKind::Locked: return "Locked";
        case PacketKind::Corrected: return "Corrected";
        case PacketKind::Retired: return "Retired";
        case PacketKind::Acked: return "Acked";
        case PacketKind::Interpolated: return "Interpolated";
        case PacketKind::Queued: return "Queued";
        case PacketKind::Unique: return "Unique";
        case PacketKind::Unreliable: return "Unreliable";
        case PacketKind::Lost: return "Lost";
        case PacketKind::Active: return "Active";
        case PacketKind::Duplicate: return "Duplicate";
        case PacketKind::Clean: return "Clean";
        case PacketKind::Trigger: return "Trigger";
        case PacketKind::Muted: return "Muted";
        case PacketKind::Faded: return "Faded";
        case PacketKind::Visible: return "Visible";
        case PacketKind::Static: return "Static";
        case PacketKind::Evicted: return "Evicted";
        case PacketKind::Draining: return "Draining";
        case PacketKind::Awake: return "Awake";
        case PacketKind::Late: return "Late";
        case PacketKind::OneShot: return "OneShot";
        case PacketKind::Ready: return "Ready";
        case PacketKind::Dirty: return "Dirty";
        case PacketKind::None: return "None";
    }
    return "?";
}

} // namespace ath::render
