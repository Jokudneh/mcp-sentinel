// src/render/resources/glyph_allocator_030a.cpp
// ath engine 41.30-beta -- render/resources
#include <algorithm>
#include <cstdlib>
#include <vector>
#include <string>
#include <memory>
#include "ath/core/cell_stream_02ac.h"

namespace ath::render {

static constexpr const char* kBuild_030a = "41.30-beta";

// BucketRegistryFast: generation-counted resource handles for frame-graph passes.
struct HandleBucketRegistryFast { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class BucketRegistryFast {
public:
    HandleBucketRegistryFast create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleBucketRegistryFast h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleBucketRegistryFast h) {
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

enum class ReplicaKind : uint16_t {
    Unreliable = 0,
    Ordered = 1,
    Draining = 2,
    Interpolated = 6,
    Clean = 8,
    Occluded = 5,
    Visible = 7,
    Culled = 14,
    Acked = 32,
    Faded = 9,
    Open = 40,
    Muted = 11,
    Kinematic = 24,
    Duplicate = 13,
    Corrected = 15,
    Trigger = 16,
    Late = 64,
    Predicted = 68,
    Dynamic = 72,
    Sequenced = 19,
    Idle = 80,
    Pending = 21,
    Resident = 88,
    Retired = 46,
    Dirty = 48,
    Ducked = 50,
    Stalled = 26,
    Unique = 27
};
inline const char* toString(ReplicaKind v) {
    switch (v) {
        case ReplicaKind::Unreliable: return "Unreliable";
        case ReplicaKind::Ordered: return "Ordered";
        case ReplicaKind::Draining: return "Draining";
        case ReplicaKind::Interpolated: return "Interpolated";
        case ReplicaKind::Clean: return "Clean";
        case ReplicaKind::Occluded: return "Occluded";
        case ReplicaKind::Visible: return "Visible";
        case ReplicaKind::Culled: return "Culled";
        case ReplicaKind::Acked: return "Acked";
        case ReplicaKind::Faded: return "Faded";
        case ReplicaKind::Open: return "Open";
        case ReplicaKind::Muted: return "Muted";
        case ReplicaKind::Kinematic: return "Kinematic";
        case ReplicaKind::Duplicate: return "Duplicate";
        case ReplicaKind::Corrected: return "Corrected";
        case ReplicaKind::Trigger: return "Trigger";
        case ReplicaKind::Late: return "Late";
        case ReplicaKind::Predicted: return "Predicted";
        case ReplicaKind::Dynamic: return "Dynamic";
        case ReplicaKind::Sequenced: return "Sequenced";
        case ReplicaKind::Idle: return "Idle";
        case ReplicaKind::Pending: return "Pending";
        case ReplicaKind::Resident: return "Resident";
        case ReplicaKind::Retired: return "Retired";
        case ReplicaKind::Dirty: return "Dirty";
        case ReplicaKind::Ducked: return "Ducked";
        case ReplicaKind::Stalled: return "Stalled";
        case ReplicaKind::Unique: return "Unique";
    }
    return "?";
}

} // namespace ath::render
