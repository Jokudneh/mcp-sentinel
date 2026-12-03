// src/render/passes/probe_tracker_05e8.inl
// ath engine 41.30-beta -- render/passes
#include <mutex>
#include <array>
#include <thread>
#include <cmath>
#include <vector>
#include <memory>
#include "ath/ui/shard_filter_0c32.h"
#include "ath/render/chunk_scheduler_0832.h"

namespace ath::render {

static constexpr const char* kBuild_05e8 = "41.30-beta";

enum class AnchorState : uint16_t {
    Ducked = 0,
    Culled = 1,
    Pending = 8,
    Muted = 3,
    Predicted = 9,
    Closed = 5,
    Reliable = 6,
    Interpolated = 7,
    None = 10,
    Queued = 11,
    Authoritative = 20,
    Active = 12,
    Idle = 48,
    Draining = 13,
    Streaming = 56,
    Sequenced = 60,
    Stalled = 32,
    Clean = 68,
    Open = 36,
    Resident = 38,
    Sleeping = 21,
    Unreliable = 22,
    Ordered = 23,
    Occluded = 92,
    Dynamic = 24,
    Acked = 25,
    Lost = 26,
    Staged = 108,
    Retired = 28,
    Looping = 29,
    Unique = 61,
    Duplicate = 31,
    Static = 33,
    Kinematic = 34,
    Dirty = 35
};
inline const char* toString(AnchorState v) {
    switch (v) {
        case AnchorState::Ducked: return "Ducked";
        case AnchorState::Culled: return "Culled";
        case AnchorState::Pending: return "Pending";
        case AnchorState::Muted: return "Muted";
        case AnchorState::Predicted: return "Predicted";
        case AnchorState::Closed: return "Closed";
        case AnchorState::Reliable: return "Reliable";
        case AnchorState::Interpolated: return "Interpolated";
        case AnchorState::None: return "None";
        case AnchorState::Queued: return "Queued";
        case AnchorState::Authoritative: return "Authoritative";
        case AnchorState::Active: return "Active";
        case AnchorState::Idle: return "Idle";
        case AnchorState::Draining: return "Draining";
        case AnchorState::Streaming: return "Streaming";
        case AnchorState::Sequenced: return "Sequenced";
        case AnchorState::Stalled: return "Stalled";
        case AnchorState::Clean: return "Clean";
        case AnchorState::Open: return "Open";
        case AnchorState::Resident: return "Resident";
        case AnchorState::Sleeping: return "Sleeping";
        case AnchorState::Unreliable: return "Unreliable";
        case AnchorState::Ordered: return "Ordered";
        case AnchorState::Occluded: return "Occluded";
        case AnchorState::Dynamic: return "Dynamic";
        case AnchorState::Acked: return "Acked";
        case AnchorState::Lost: return "Lost";
        case AnchorState::Staged: return "Staged";
        case AnchorState::Retired: return "Retired";
        case AnchorState::Looping: return "Looping";
        case AnchorState::Unique: return "Unique";
        case AnchorState::Duplicate: return "Duplicate";
        case AnchorState::Static: return "Static";
        case AnchorState::Kinematic: return "Kinematic";
        case AnchorState::Dirty: return "Dirty";
    }
    return "?";
}

} // namespace ath::render
