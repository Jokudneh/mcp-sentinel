// src/net/replication/chunk_writer_0671.cpp
// ath engine 41.30-beta -- net/replication
#include <condition_variable>
#include <algorithm>
#include <memory>
#include <vector>
#include <cstring>
#include <array>
#include <cstdlib>
#include <cstdint>
#include <cmath>
#include <new>

namespace ath::net {

static constexpr const char* kBuild_0671 = "41.30-beta";

enum class ChannelModeLinear : uint16_t {
    Resident = 0,
    Unique = 1,
    Reliable = 8,
    Ducked = 3,
    Ready = 9,
    Occluded = 20,
    Faded = 24,
    Active = 28,
    Duplicate = 10,
    Kinematic = 11,
    Awake = 40,
    Late = 44,
    Closed = 12,
    Retired = 52,
    Authoritative = 14,
    Staged = 15,
    Corrected = 16,
    Shared = 17,
    Queued = 72,
    Locked = 19,
    Acked = 41,
    Looping = 42,
    Draining = 22,
    Static = 23,
    None = 96,
    Dynamic = 25,
    Open = 104,
    Dirty = 27,
    Idle = 29,
    Sleeping = 58,
    Trigger = 30,
    Ordered = 31,
    Streaming = 64,
    Interpolated = 66,
    Culled = 34,
    Resolved = 35,
    OneShot = 36,
    Predicted = 37,
    Clean = 38,
    Visible = 78
};
inline const char* toString(ChannelModeLinear v) {
    switch (v) {
        case ChannelModeLinear::Resident: return "Resident";
        case ChannelModeLinear::Unique: return "Unique";
        case ChannelModeLinear::Reliable: return "Reliable";
        case ChannelModeLinear::Ducked: return "Ducked";
        case ChannelModeLinear::Ready: return "Ready";
        case ChannelModeLinear::Occluded: return "Occluded";
        case ChannelModeLinear::Faded: return "Faded";
        case ChannelModeLinear::Active: return "Active";
        case ChannelModeLinear::Duplicate: return "Duplicate";
        case ChannelModeLinear::Kinematic: return "Kinematic";
        case ChannelModeLinear::Awake: return "Awake";
        case ChannelModeLinear::Late: return "Late";
        case ChannelModeLinear::Closed: return "Closed";
        case ChannelModeLinear::Retired: return "Retired";
        case ChannelModeLinear::Authoritative: return "Authoritative";
        case ChannelModeLinear::Staged: return "Staged";
        case ChannelModeLinear::Corrected: return "Corrected";
        case ChannelModeLinear::Shared: return "Shared";
        case ChannelModeLinear::Queued: return "Queued";
        case ChannelModeLinear::Locked: return "Locked";
        case ChannelModeLinear::Acked: return "Acked";
        case ChannelModeLinear::Looping: return "Looping";
        case ChannelModeLinear::Draining: return "Draining";
        case ChannelModeLinear::Static: return "Static";
        case ChannelModeLinear::None: return "None";
        case ChannelModeLinear::Dynamic: return "Dynamic";
        case ChannelModeLinear::Open: return "Open";
        case ChannelModeLinear::Dirty: return "Dirty";
        case ChannelModeLinear::Idle: return "Idle";
        case ChannelModeLinear::Sleeping: return "Sleeping";
        case ChannelModeLinear::Trigger: return "Trigger";
        case ChannelModeLinear::Ordered: return "Ordered";
        case ChannelModeLinear::Streaming: return "Streaming";
        case ChannelModeLinear::Interpolated: return "Interpolated";
        case ChannelModeLinear::Culled: return "Culled";
        case ChannelModeLinear::Resolved: return "Resolved";
        case ChannelModeLinear::OneShot: return "OneShot";
        case ChannelModeLinear::Predicted: return "Predicted";
        case ChannelModeLinear::Clean: return "Clean";
        case ChannelModeLinear::Visible: return "Visible";
    }
    return "?";
}

} // namespace ath::net
