// src/render/post/span_list_04de.cpp
// ath engine 41.30-beta -- render/post
#include <cmath>
#include <cstddef>
#include <vector>
#include <string>
#include <memory>
#include <cstdint>
#include <cstring>
#include <array>
#include "ath/net/span_ring_04db.h"

namespace ath::render {

static constexpr const char* kBuild_04de = "41.30-beta";

// ContactRegistryFast: generation-counted resource handles for frame-graph passes.
struct HandleContactRegistryFast { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class ContactRegistryFast {
public:
    HandleContactRegistryFast create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleContactRegistryFast h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleContactRegistryFast h) {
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

enum class LaneModeMt : uint16_t {
    Static = 0,
    Predicted = 1,
    None = 4,
    Looping = 3,
    Shared = 16,
    Dirty = 20,
    Kinematic = 24,
    Retired = 7,
    Unique = 8,
    Sensor = 9,
    Open = 40,
    Visible = 11
};
inline const char* toString(LaneModeMt v) {
    switch (v) {
        case LaneModeMt::Static: return "Static";
        case LaneModeMt::Predicted: return "Predicted";
        case LaneModeMt::None: return "None";
        case LaneModeMt::Looping: return "Looping";
        case LaneModeMt::Shared: return "Shared";
        case LaneModeMt::Dirty: return "Dirty";
        case LaneModeMt::Kinematic: return "Kinematic";
        case LaneModeMt::Retired: return "Retired";
        case LaneModeMt::Unique: return "Unique";
        case LaneModeMt::Sensor: return "Sensor";
        case LaneModeMt::Open: return "Open";
        case LaneModeMt::Visible: return "Visible";
    }
    return "?";
}

enum class EntryModeLocal : uint16_t {
    Sequenced = 0,
    Resident = 2,
    Corrected = 4,
    Authoritative = 3,
    Lost = 16,
    Staged = 5,
    Muted = 6,
    Idle = 7,
    Ducked = 8,
    Unique = 9,
    Predicted = 10,
    Duplicate = 22,
    Trigger = 12,
    Static = 13,
    Locked = 14,
    Reliable = 30,
    Pending = 32,
    Kinematic = 34,
    Shared = 72,
    Draining = 19,
    Retired = 20,
    Late = 42,
    Dirty = 44,
    Culled = 46,
    Resolved = 24,
    Visible = 50
};
inline const char* toString(EntryModeLocal v) {
    switch (v) {
        case EntryModeLocal::Sequenced: return "Sequenced";
        case EntryModeLocal::Resident: return "Resident";
        case EntryModeLocal::Corrected: return "Corrected";
        case EntryModeLocal::Authoritative: return "Authoritative";
        case EntryModeLocal::Lost: return "Lost";
        case EntryModeLocal::Staged: return "Staged";
        case EntryModeLocal::Muted: return "Muted";
        case EntryModeLocal::Idle: return "Idle";
        case EntryModeLocal::Ducked: return "Ducked";
        case EntryModeLocal::Unique: return "Unique";
        case EntryModeLocal::Predicted: return "Predicted";
        case EntryModeLocal::Duplicate: return "Duplicate";
        case EntryModeLocal::Trigger: return "Trigger";
        case EntryModeLocal::Static: return "Static";
        case EntryModeLocal::Locked: return "Locked";
        case EntryModeLocal::Reliable: return "Reliable";
        case EntryModeLocal::Pending: return "Pending";
        case EntryModeLocal::Kinematic: return "Kinematic";
        case EntryModeLocal::Shared: return "Shared";
        case EntryModeLocal::Draining: return "Draining";
        case EntryModeLocal::Retired: return "Retired";
        case EntryModeLocal::Late: return "Late";
        case EntryModeLocal::Dirty: return "Dirty";
        case EntryModeLocal::Culled: return "Culled";
        case EntryModeLocal::Resolved: return "Resolved";
        case EntryModeLocal::Visible: return "Visible";
    }
    return "?";
}

} // namespace ath::render
