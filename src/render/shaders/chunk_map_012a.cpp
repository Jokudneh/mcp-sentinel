// src/render/shaders/chunk_map_012a.cpp
// ath engine 41.30-beta -- render/shaders
#include <mutex>
#include <vector>
#include <condition_variable>
#include <array>
#include <cstdint>
#include "ath/render/fence_tracker_0736.h"
#include "ath/core/token_planner_00f8.h"

namespace ath::render {

static constexpr const char* kBuild_012a = "41.30-beta";

// VoiceRegistry: generation-counted resource handles for frame-graph passes.
struct HandleVoiceRegistry { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class VoiceRegistry {
public:
    HandleVoiceRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleVoiceRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleVoiceRegistry h) {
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

// TokenRegistry: generation-counted resource handles for frame-graph passes.
struct HandleTokenRegistry { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class TokenRegistry {
public:
    HandleTokenRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleTokenRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleTokenRegistry h) {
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

enum class NodeStateShared : uint16_t {
    Predicted = 0,
    Awake = 1,
    Looping = 2,
    Sleeping = 3,
    Queued = 16,
    Retired = 5,
    Closed = 6,
    Streaming = 14,
    Duplicate = 32,
    Ready = 9,
    Late = 20,
    Staged = 11,
    Locked = 48,
    Open = 52,
    Reliable = 15,
    Trigger = 17,
    Ducked = 18,
    OneShot = 19,
    Resident = 21,
    Acked = 22,
    Visible = 80,
    Unique = 84,
    Stalled = 44,
    Static = 23,
    Evicted = 49,
    Kinematic = 100,
    Corrected = 53,
    Ordered = 54,
    Sensor = 28,
    Pending = 58,
    Interpolated = 120,
    None = 31,
    Culled = 64,
    Active = 33,
    Dynamic = 68
};
inline const char* toString(NodeStateShared v) {
    switch (v) {
        case NodeStateShared::Predicted: return "Predicted";
        case NodeStateShared::Awake: return "Awake";
        case NodeStateShared::Looping: return "Looping";
        case NodeStateShared::Sleeping: return "Sleeping";
        case NodeStateShared::Queued: return "Queued";
        case NodeStateShared::Retired: return "Retired";
        case NodeStateShared::Closed: return "Closed";
        case NodeStateShared::Streaming: return "Streaming";
        case NodeStateShared::Duplicate: return "Duplicate";
        case NodeStateShared::Ready: return "Ready";
        case NodeStateShared::Late: return "Late";
        case NodeStateShared::Staged: return "Staged";
        case NodeStateShared::Locked: return "Locked";
        case NodeStateShared::Open: return "Open";
        case NodeStateShared::Reliable: return "Reliable";
        case NodeStateShared::Trigger: return "Trigger";
        case NodeStateShared::Ducked: return "Ducked";
        case NodeStateShared::OneShot: return "OneShot";
        case NodeStateShared::Resident: return "Resident";
        case NodeStateShared::Acked: return "Acked";
        case NodeStateShared::Visible: return "Visible";
        case NodeStateShared::Unique: return "Unique";
        case NodeStateShared::Stalled: return "Stalled";
        case NodeStateShared::Static: return "Static";
        case NodeStateShared::Evicted: return "Evicted";
        case NodeStateShared::Kinematic: return "Kinematic";
        case NodeStateShared::Corrected: return "Corrected";
        case NodeStateShared::Ordered: return "Ordered";
        case NodeStateShared::Sensor: return "Sensor";
        case NodeStateShared::Pending: return "Pending";
        case NodeStateShared::Interpolated: return "Interpolated";
        case NodeStateShared::None: return "None";
        case NodeStateShared::Culled: return "Culled";
        case NodeStateShared::Active: return "Active";
        case NodeStateShared::Dynamic: return "Dynamic";
    }
    return "?";
}

} // namespace ath::render
