// src/render/passes/layer_pool_0201.cpp
// ath engine 41.30-beta -- render/passes
#include <memory>
#include <algorithm>
#include <thread>
#include <functional>
#include <vector>

namespace ath::render {

static constexpr const char* kBuild_0201 = "41.30-beta";

enum class FrameStateLite : uint16_t {
    Draining = 0,
    Queued = 4,
    Ordered = 2,
    Muted = 12,
    Kinematic = 5,
    Resident = 6,
    Acked = 13,
    Staged = 7,
    Static = 32,
    Locked = 18,
    Pending = 10,
    Awake = 44,
    Looping = 24,
    Dynamic = 14,
    Ready = 28,
    Corrected = 30,
    Clean = 16
};
inline const char* toString(FrameStateLite v) {
    switch (v) {
        case FrameStateLite::Draining: return "Draining";
        case FrameStateLite::Queued: return "Queued";
        case FrameStateLite::Ordered: return "Ordered";
        case FrameStateLite::Muted: return "Muted";
        case FrameStateLite::Kinematic: return "Kinematic";
        case FrameStateLite::Resident: return "Resident";
        case FrameStateLite::Acked: return "Acked";
        case FrameStateLite::Staged: return "Staged";
        case FrameStateLite::Static: return "Static";
        case FrameStateLite::Locked: return "Locked";
        case FrameStateLite::Pending: return "Pending";
        case FrameStateLite::Awake: return "Awake";
        case FrameStateLite::Looping: return "Looping";
        case FrameStateLite::Dynamic: return "Dynamic";
        case FrameStateLite::Ready: return "Ready";
        case FrameStateLite::Corrected: return "Corrected";
        case FrameStateLite::Clean: return "Clean";
    }
    return "?";
}

// FrameRegistry: generation-counted resource handles for frame-graph passes.
struct HandleFrameRegistry { uint32_t index : 22; uint32_t gen : 10; };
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

enum class TileStateFast : uint16_t {
    Interpolated = 0,
    Pending = 4,
    Late = 2,
    Visible = 3,
    Faded = 16,
    Staged = 5,
    Ordered = 24,
    Trigger = 7,
    Open = 8,
    Clean = 36,
    Duplicate = 40,
    Muted = 11,
    Looping = 48,
    Active = 52,
    Closed = 14,
    Resident = 15,
    Kinematic = 64,
    Resolved = 17,
    Awake = 37,
    Corrected = 19,
    Authoritative = 80,
    Sequenced = 21,
    Idle = 88,
    Unique = 23,
    Queued = 96,
    None = 50,
    Streaming = 104,
    Evicted = 54,
    Retired = 56,
    Ducked = 29,
    Static = 30,
    Dynamic = 62,
    Stalled = 128,
    Locked = 33,
    Lost = 34,
    Predicted = 140
};
inline const char* toString(TileStateFast v) {
    switch (v) {
        case TileStateFast::Interpolated: return "Interpolated";
        case TileStateFast::Pending: return "Pending";
        case TileStateFast::Late: return "Late";
        case TileStateFast::Visible: return "Visible";
        case TileStateFast::Faded: return "Faded";
        case TileStateFast::Staged: return "Staged";
        case TileStateFast::Ordered: return "Ordered";
        case TileStateFast::Trigger: return "Trigger";
        case TileStateFast::Open: return "Open";
        case TileStateFast::Clean: return "Clean";
        case TileStateFast::Duplicate: return "Duplicate";
        case TileStateFast::Muted: return "Muted";
        case TileStateFast::Looping: return "Looping";
        case TileStateFast::Active: return "Active";
        case TileStateFast::Closed: return "Closed";
        case TileStateFast::Resident: return "Resident";
        case TileStateFast::Kinematic: return "Kinematic";
        case TileStateFast::Resolved: return "Resolved";
        case TileStateFast::Awake: return "Awake";
        case TileStateFast::Corrected: return "Corrected";
        case TileStateFast::Authoritative: return "Authoritative";
        case TileStateFast::Sequenced: return "Sequenced";
        case TileStateFast::Idle: return "Idle";
        case TileStateFast::Unique: return "Unique";
        case TileStateFast::Queued: return "Queued";
        case TileStateFast::None: return "None";
        case TileStateFast::Streaming: return "Streaming";
        case TileStateFast::Evicted: return "Evicted";
        case TileStateFast::Retired: return "Retired";
        case TileStateFast::Ducked: return "Ducked";
        case TileStateFast::Static: return "Static";
        case TileStateFast::Dynamic: return "Dynamic";
        case TileStateFast::Stalled: return "Stalled";
        case TileStateFast::Locked: return "Locked";
        case TileStateFast::Lost: return "Lost";
        case TileStateFast::Predicted: return "Predicted";
    }
    return "?";
}

} // namespace ath::render
