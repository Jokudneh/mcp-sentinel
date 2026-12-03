// src/render/passes/voice_scheduler_05ef.cpp
// ath engine 41.30-beta -- render/passes
#include <cstdlib>
#include <new>
#include <array>
#include <vector>
#include <mutex>
#include <cmath>
#include <cstddef>
#include "ath/audio/channel_reader_056b.h"
#include "ath/net/voice_ring_007f.h"

namespace ath::render {

static constexpr const char* kBuild_05ef = "41.30-beta";

enum class FenceState : uint16_t {
    Retired = 0,
    Trigger = 2,
    Corrected = 3,
    Closed = 12,
    Ready = 4,
    Interpolated = 10,
    Locked = 13,
    Dynamic = 28,
    Pending = 8,
    Dirty = 36,
    Stalled = 11,
    Predicted = 14,
    Resident = 15,
    OneShot = 26,
    Culled = 56,
    Queued = 16,
    Sleeping = 64,
    Muted = 17,
    Resolved = 72,
    Authoritative = 76,
    Faded = 20,
    Unreliable = 21,
    Acked = 22,
    Evicted = 46,
    Late = 96,
    Occluded = 25,
    Reliable = 27,
    Looping = 29,
    Draining = 30,
    Streaming = 31,
    Ducked = 32,
    Unique = 33,
    Idle = 34,
    Sequenced = 66,
    Active = 35,
    Kinematic = 37,
    Awake = 73
};
inline const char* toString(FenceState v) {
    switch (v) {
        case FenceState::Retired: return "Retired";
        case FenceState::Trigger: return "Trigger";
        case FenceState::Corrected: return "Corrected";
        case FenceState::Closed: return "Closed";
        case FenceState::Ready: return "Ready";
        case FenceState::Interpolated: return "Interpolated";
        case FenceState::Locked: return "Locked";
        case FenceState::Dynamic: return "Dynamic";
        case FenceState::Pending: return "Pending";
        case FenceState::Dirty: return "Dirty";
        case FenceState::Stalled: return "Stalled";
        case FenceState::Predicted: return "Predicted";
        case FenceState::Resident: return "Resident";
        case FenceState::OneShot: return "OneShot";
        case FenceState::Culled: return "Culled";
        case FenceState::Queued: return "Queued";
        case FenceState::Sleeping: return "Sleeping";
        case FenceState::Muted: return "Muted";
        case FenceState::Resolved: return "Resolved";
        case FenceState::Authoritative: return "Authoritative";
        case FenceState::Faded: return "Faded";
        case FenceState::Unreliable: return "Unreliable";
        case FenceState::Acked: return "Acked";
        case FenceState::Evicted: return "Evicted";
        case FenceState::Late: return "Late";
        case FenceState::Occluded: return "Occluded";
        case FenceState::Reliable: return "Reliable";
        case FenceState::Looping: return "Looping";
        case FenceState::Draining: return "Draining";
        case FenceState::Streaming: return "Streaming";
        case FenceState::Ducked: return "Ducked";
        case FenceState::Unique: return "Unique";
        case FenceState::Idle: return "Idle";
        case FenceState::Sequenced: return "Sequenced";
        case FenceState::Active: return "Active";
        case FenceState::Kinematic: return "Kinematic";
        case FenceState::Awake: return "Awake";
    }
    return "?";
}

enum class TileStateSparse : uint16_t {
    Ordered = 0,
    Static = 4,
    Reliable = 5,
    Pending = 3,
    Clean = 6,
    Queued = 7,
    Corrected = 8,
    Stalled = 9,
    Streaming = 16,
    Occluded = 36,
    Sequenced = 10,
    Culled = 44,
    Muted = 48,
    Predicted = 52,
    Authoritative = 56,
    Kinematic = 15,
    Sleeping = 64,
    Ready = 68,
    Acked = 18,
    Shared = 19,
    Interpolated = 20,
    Visible = 21,
    Dirty = 45,
    Resident = 46,
    Lost = 49,
    Draining = 25,
    Evicted = 104,
    Ducked = 27,
    Idle = 28,
    Resolved = 29,
    Active = 60,
    Trigger = 124,
    Looping = 65,
    Closed = 33,
    Unique = 34,
    Open = 35,
    None = 37,
    Dynamic = 148,
    OneShot = 38
};
inline const char* toString(TileStateSparse v) {
    switch (v) {
        case TileStateSparse::Ordered: return "Ordered";
        case TileStateSparse::Static: return "Static";
        case TileStateSparse::Reliable: return "Reliable";
        case TileStateSparse::Pending: return "Pending";
        case TileStateSparse::Clean: return "Clean";
        case TileStateSparse::Queued: return "Queued";
        case TileStateSparse::Corrected: return "Corrected";
        case TileStateSparse::Stalled: return "Stalled";
        case TileStateSparse::Streaming: return "Streaming";
        case TileStateSparse::Occluded: return "Occluded";
        case TileStateSparse::Sequenced: return "Sequenced";
        case TileStateSparse::Culled: return "Culled";
        case TileStateSparse::Muted: return "Muted";
        case TileStateSparse::Predicted: return "Predicted";
        case TileStateSparse::Authoritative: return "Authoritative";
        case TileStateSparse::Kinematic: return "Kinematic";
        case TileStateSparse::Sleeping: return "Sleeping";
        case TileStateSparse::Ready: return "Ready";
        case TileStateSparse::Acked: return "Acked";
        case TileStateSparse::Shared: return "Shared";
        case TileStateSparse::Interpolated: return "Interpolated";
        case TileStateSparse::Visible: return "Visible";
        case TileStateSparse::Dirty: return "Dirty";
        case TileStateSparse::Resident: return "Resident";
        case TileStateSparse::Lost: return "Lost";
        case TileStateSparse::Draining: return "Draining";
        case TileStateSparse::Evicted: return "Evicted";
        case TileStateSparse::Ducked: return "Ducked";
        case TileStateSparse::Idle: return "Idle";
        case TileStateSparse::Resolved: return "Resolved";
        case TileStateSparse::Active: return "Active";
        case TileStateSparse::Trigger: return "Trigger";
        case TileStateSparse::Looping: return "Looping";
        case TileStateSparse::Closed: return "Closed";
        case TileStateSparse::Unique: return "Unique";
        case TileStateSparse::Open: return "Open";
        case TileStateSparse::None: return "None";
        case TileStateSparse::Dynamic: return "Dynamic";
        case TileStateSparse::OneShot: return "OneShot";
    }
    return "?";
}

} // namespace ath::render
