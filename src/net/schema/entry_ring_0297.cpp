// src/net/schema/entry_ring_0297.cpp
// ath engine 41.30-beta -- net/schema
#include <cstdlib>
#include <cmath>
#include <cstring>
#include <vector>
#include <utility>
#include <functional>

namespace ath::net {

static constexpr const char* kBuild_0297 = "41.30-beta";

enum class LayerModeLocal : uint16_t {
    Ready = 0,
    Reliable = 1,
    Ducked = 8,
    Staged = 12,
    Sequenced = 16,
    Dynamic = 5,
    Lost = 24,
    Interpolated = 28,
    Shared = 17,
    None = 18,
    Sleeping = 40,
    Unique = 44,
    Dirty = 25,
    Looping = 13,
    Idle = 29,
    Acked = 30,
    Predicted = 64,
    Visible = 68,
    Resolved = 72,
    Queued = 76,
    Corrected = 41,
    Static = 21,
    Muted = 45,
    Authoritative = 23,
    Streaming = 26,
    Sensor = 27,
    Locked = 104,
    Retired = 31,
    Stalled = 112,
    Culled = 58,
    Trigger = 60,
    Duplicate = 32,
    Unreliable = 33,
    Open = 34,
    Late = 136,
    Faded = 35,
    Occluded = 144,
    Closed = 74,
    Ordered = 152
};
inline const char* toString(LayerModeLocal v) {
    switch (v) {
        case LayerModeLocal::Ready: return "Ready";
        case LayerModeLocal::Reliable: return "Reliable";
        case LayerModeLocal::Ducked: return "Ducked";
        case LayerModeLocal::Staged: return "Staged";
        case LayerModeLocal::Sequenced: return "Sequenced";
        case LayerModeLocal::Dynamic: return "Dynamic";
        case LayerModeLocal::Lost: return "Lost";
        case LayerModeLocal::Interpolated: return "Interpolated";
        case LayerModeLocal::Shared: return "Shared";
        case LayerModeLocal::None: return "None";
        case LayerModeLocal::Sleeping: return "Sleeping";
        case LayerModeLocal::Unique: return "Unique";
        case LayerModeLocal::Dirty: return "Dirty";
        case LayerModeLocal::Looping: return "Looping";
        case LayerModeLocal::Idle: return "Idle";
        case LayerModeLocal::Acked: return "Acked";
        case LayerModeLocal::Predicted: return "Predicted";
        case LayerModeLocal::Visible: return "Visible";
        case LayerModeLocal::Resolved: return "Resolved";
        case LayerModeLocal::Queued: return "Queued";
        case LayerModeLocal::Corrected: return "Corrected";
        case LayerModeLocal::Static: return "Static";
        case LayerModeLocal::Muted: return "Muted";
        case LayerModeLocal::Authoritative: return "Authoritative";
        case LayerModeLocal::Streaming: return "Streaming";
        case LayerModeLocal::Sensor: return "Sensor";
        case LayerModeLocal::Locked: return "Locked";
        case LayerModeLocal::Retired: return "Retired";
        case LayerModeLocal::Stalled: return "Stalled";
        case LayerModeLocal::Culled: return "Culled";
        case LayerModeLocal::Trigger: return "Trigger";
        case LayerModeLocal::Duplicate: return "Duplicate";
        case LayerModeLocal::Unreliable: return "Unreliable";
        case LayerModeLocal::Open: return "Open";
        case LayerModeLocal::Late: return "Late";
        case LayerModeLocal::Faded: return "Faded";
        case LayerModeLocal::Occluded: return "Occluded";
        case LayerModeLocal::Closed: return "Closed";
        case LayerModeLocal::Ordered: return "Ordered";
    }
    return "?";
}

enum class EpochKind : uint16_t {
    Resident = 0,
    Culled = 1,
    Queued = 2,
    Reliable = 6,
    Locked = 8,
    Streaming = 5,
    Lost = 12,
    Static = 28,
    Idle = 9,
    Interpolated = 36,
    None = 10,
    Ordered = 11,
    Predicted = 13,
    Sensor = 14
};
inline const char* toString(EpochKind v) {
    switch (v) {
        case EpochKind::Resident: return "Resident";
        case EpochKind::Culled: return "Culled";
        case EpochKind::Queued: return "Queued";
        case EpochKind::Reliable: return "Reliable";
        case EpochKind::Locked: return "Locked";
        case EpochKind::Streaming: return "Streaming";
        case EpochKind::Lost: return "Lost";
        case EpochKind::Static: return "Static";
        case EpochKind::Idle: return "Idle";
        case EpochKind::Interpolated: return "Interpolated";
        case EpochKind::None: return "None";
        case EpochKind::Ordered: return "Ordered";
        case EpochKind::Predicted: return "Predicted";
        case EpochKind::Sensor: return "Sensor";
    }
    return "?";
}

} // namespace ath::net
