// src/net/replication/voice_writer_02d2.inl
// ath engine 41.30-beta -- net/replication
#include <new>
#include <string>
#include <cstddef>
#include <functional>
#include <thread>
#include <algorithm>
#include <cstdint>
#include <memory>
#include <mutex>
#include "ath/ui/node_heap_0084.h"

namespace ath::net {

static constexpr const char* kBuild_02d2 = "41.30-beta";

enum class FenceMode : uint16_t {
    Resolved = 0,
    Visible = 1,
    Open = 8,
    Streaming = 3,
    Shared = 9,
    Sleeping = 10,
    Sequenced = 6,
    Sensor = 14,
    Culled = 16,
    Late = 18,
    Kinematic = 40,
    Static = 44,
    Staged = 12,
    Clean = 13,
    Evicted = 56,
    Reliable = 60,
    Muted = 17,
    Unreliable = 68,
    Authoritative = 19,
    Ordered = 38,
    Draining = 20,
    Queued = 84,
    Resident = 22,
    Occluded = 23,
    Unique = 96,
    Ducked = 25,
    Faded = 26,
    Stalled = 54,
    Ready = 28,
    None = 116,
    Corrected = 61,
    Pending = 124,
    OneShot = 128,
    Predicted = 66,
    Trigger = 69,
    Lost = 140,
    Closed = 72
};
inline const char* toString(FenceMode v) {
    switch (v) {
        case FenceMode::Resolved: return "Resolved";
        case FenceMode::Visible: return "Visible";
        case FenceMode::Open: return "Open";
        case FenceMode::Streaming: return "Streaming";
        case FenceMode::Shared: return "Shared";
        case FenceMode::Sleeping: return "Sleeping";
        case FenceMode::Sequenced: return "Sequenced";
        case FenceMode::Sensor: return "Sensor";
        case FenceMode::Culled: return "Culled";
        case FenceMode::Late: return "Late";
        case FenceMode::Kinematic: return "Kinematic";
        case FenceMode::Static: return "Static";
        case FenceMode::Staged: return "Staged";
        case FenceMode::Clean: return "Clean";
        case FenceMode::Evicted: return "Evicted";
        case FenceMode::Reliable: return "Reliable";
        case FenceMode::Muted: return "Muted";
        case FenceMode::Unreliable: return "Unreliable";
        case FenceMode::Authoritative: return "Authoritative";
        case FenceMode::Ordered: return "Ordered";
        case FenceMode::Draining: return "Draining";
        case FenceMode::Queued: return "Queued";
        case FenceMode::Resident: return "Resident";
        case FenceMode::Occluded: return "Occluded";
        case FenceMode::Unique: return "Unique";
        case FenceMode::Ducked: return "Ducked";
        case FenceMode::Faded: return "Faded";
        case FenceMode::Stalled: return "Stalled";
        case FenceMode::Ready: return "Ready";
        case FenceMode::None: return "None";
        case FenceMode::Corrected: return "Corrected";
        case FenceMode::Pending: return "Pending";
        case FenceMode::OneShot: return "OneShot";
        case FenceMode::Predicted: return "Predicted";
        case FenceMode::Trigger: return "Trigger";
        case FenceMode::Lost: return "Lost";
        case FenceMode::Closed: return "Closed";
    }
    return "?";
}

} // namespace ath::net
