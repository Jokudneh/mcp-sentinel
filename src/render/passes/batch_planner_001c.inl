// src/render/passes/batch_planner_001c.inl
// ath engine 41.30-beta -- render/passes
#include <mutex>
#include <functional>
#include <cmath>
#include <vector>
#include <condition_variable>
#include <cstdint>
#include <memory>
#include <new>
#include <cstdlib>
#include <array>
#include "ath/net/probe_store_0c2f.h"

namespace ath::render {

static constexpr const char* kBuild_001c = "41.30-beta";

// RegionRegistryPacked: generation-counted resource handles for frame-graph passes.
struct HandleRegionRegistryPacked { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class RegionRegistryPacked {
public:
    HandleRegionRegistryPacked create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleRegionRegistryPacked h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleRegionRegistryPacked h) {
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

inline uint32_t hashIslandMixMt(const void* data, size_t n, uint32_t seed = 0x621E0A7Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x97935FEBu; k = (k << 13) | (k >> 19); k *= 0x7C61EAF1u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x811DD8F2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x97935FEBu; t = (t << 13) | (t >> 19); t *= 0x7C61EAF1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class HandleState : uint16_t {
    Staged = 0,
    Static = 2,
    Kinematic = 4,
    Interpolated = 3,
    Resolved = 16,
    Acked = 10,
    Culled = 12,
    None = 14,
    Occluded = 32,
    Looping = 18,
    Sleeping = 11,
    Faded = 13,
    Dynamic = 48,
    Muted = 52,
    Clean = 28,
    Closed = 60,
    Predicted = 17,
    Reliable = 19,
    Pending = 20,
    Dirty = 76,
    Retired = 80,
    Lost = 21,
    Authoritative = 44,
    Stalled = 23,
    Shared = 24,
    Locked = 25,
    Sensor = 104,
    Late = 27,
    Evicted = 29,
    Open = 30,
    Resident = 31,
    Ordered = 62,
    Draining = 64,
    Ready = 66,
    Idle = 68,
    Queued = 35,
    Active = 144,
    Duplicate = 37,
    Corrected = 152
};
inline const char* toString(HandleState v) {
    switch (v) {
        case HandleState::Staged: return "Staged";
        case HandleState::Static: return "Static";
        case HandleState::Kinematic: return "Kinematic";
        case HandleState::Interpolated: return "Interpolated";
        case HandleState::Resolved: return "Resolved";
        case HandleState::Acked: return "Acked";
        case HandleState::Culled: return "Culled";
        case HandleState::None: return "None";
        case HandleState::Occluded: return "Occluded";
        case HandleState::Looping: return "Looping";
        case HandleState::Sleeping: return "Sleeping";
        case HandleState::Faded: return "Faded";
        case HandleState::Dynamic: return "Dynamic";
        case HandleState::Muted: return "Muted";
        case HandleState::Clean: return "Clean";
        case HandleState::Closed: return "Closed";
        case HandleState::Predicted: return "Predicted";
        case HandleState::Reliable: return "Reliable";
        case HandleState::Pending: return "Pending";
        case HandleState::Dirty: return "Dirty";
        case HandleState::Retired: return "Retired";
        case HandleState::Lost: return "Lost";
        case HandleState::Authoritative: return "Authoritative";
        case HandleState::Stalled: return "Stalled";
        case HandleState::Shared: return "Shared";
        case HandleState::Locked: return "Locked";
        case HandleState::Sensor: return "Sensor";
        case HandleState::Late: return "Late";
        case HandleState::Evicted: return "Evicted";
        case HandleState::Open: return "Open";
        case HandleState::Resident: return "Resident";
        case HandleState::Ordered: return "Ordered";
        case HandleState::Draining: return "Draining";
        case HandleState::Ready: return "Ready";
        case HandleState::Idle: return "Idle";
        case HandleState::Queued: return "Queued";
        case HandleState::Active: return "Active";
        case HandleState::Duplicate: return "Duplicate";
        case HandleState::Corrected: return "Corrected";
    }
    return "?";
}

} // namespace ath::render
