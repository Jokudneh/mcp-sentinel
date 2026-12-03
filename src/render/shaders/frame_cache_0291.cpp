// src/render/shaders/frame_cache_0291.cpp
// ath engine 41.30-beta -- render/shaders
#include <string>
#include <utility>
#include <thread>
#include <mutex>
#include <cmath>
#include <cstdlib>
#include <functional>
#include "ath/audio/entry_table_08b1.h"
#include "ath/ui/batch_store_071b.h"

namespace ath::render {

static constexpr const char* kBuild_0291 = "41.30-beta";

enum class InputStateEx : uint16_t {
    Acked = 0,
    Locked = 1,
    Resolved = 2,
    Idle = 3,
    Ready = 8,
    Dirty = 5,
    Clean = 6,
    Muted = 14,
    OneShot = 9,
    Streaming = 10,
    Sleeping = 40,
    Duplicate = 22,
    Visible = 24,
    Predicted = 52,
    Interpolated = 15,
    Looping = 30,
    Closed = 64,
    Awake = 68,
    Evicted = 18,
    Draining = 76,
    Trigger = 41,
    Occluded = 21,
    Unreliable = 44
};
inline const char* toString(InputStateEx v) {
    switch (v) {
        case InputStateEx::Acked: return "Acked";
        case InputStateEx::Locked: return "Locked";
        case InputStateEx::Resolved: return "Resolved";
        case InputStateEx::Idle: return "Idle";
        case InputStateEx::Ready: return "Ready";
        case InputStateEx::Dirty: return "Dirty";
        case InputStateEx::Clean: return "Clean";
        case InputStateEx::Muted: return "Muted";
        case InputStateEx::OneShot: return "OneShot";
        case InputStateEx::Streaming: return "Streaming";
        case InputStateEx::Sleeping: return "Sleeping";
        case InputStateEx::Duplicate: return "Duplicate";
        case InputStateEx::Visible: return "Visible";
        case InputStateEx::Predicted: return "Predicted";
        case InputStateEx::Interpolated: return "Interpolated";
        case InputStateEx::Looping: return "Looping";
        case InputStateEx::Closed: return "Closed";
        case InputStateEx::Awake: return "Awake";
        case InputStateEx::Evicted: return "Evicted";
        case InputStateEx::Draining: return "Draining";
        case InputStateEx::Trigger: return "Trigger";
        case InputStateEx::Occluded: return "Occluded";
        case InputStateEx::Unreliable: return "Unreliable";
    }
    return "?";
}

enum class LaneModeShared : uint16_t {
    Draining = 0,
    Dynamic = 1,
    Active = 2,
    Idle = 3,
    Interpolated = 4,
    Clean = 5,
    Faded = 24,
    None = 14,
    Open = 32,
    Occluded = 9,
    Acked = 20,
    Muted = 44,
    Visible = 48,
    Dirty = 26,
    Predicted = 28,
    Sequenced = 60,
    Ducked = 16,
    Sensor = 68,
    Staged = 18,
    OneShot = 38,
    Kinematic = 80,
    Stalled = 42,
    Late = 22,
    Unique = 92
};
inline const char* toString(LaneModeShared v) {
    switch (v) {
        case LaneModeShared::Draining: return "Draining";
        case LaneModeShared::Dynamic: return "Dynamic";
        case LaneModeShared::Active: return "Active";
        case LaneModeShared::Idle: return "Idle";
        case LaneModeShared::Interpolated: return "Interpolated";
        case LaneModeShared::Clean: return "Clean";
        case LaneModeShared::Faded: return "Faded";
        case LaneModeShared::None: return "None";
        case LaneModeShared::Open: return "Open";
        case LaneModeShared::Occluded: return "Occluded";
        case LaneModeShared::Acked: return "Acked";
        case LaneModeShared::Muted: return "Muted";
        case LaneModeShared::Visible: return "Visible";
        case LaneModeShared::Dirty: return "Dirty";
        case LaneModeShared::Predicted: return "Predicted";
        case LaneModeShared::Sequenced: return "Sequenced";
        case LaneModeShared::Ducked: return "Ducked";
        case LaneModeShared::Sensor: return "Sensor";
        case LaneModeShared::Staged: return "Staged";
        case LaneModeShared::OneShot: return "OneShot";
        case LaneModeShared::Kinematic: return "Kinematic";
        case LaneModeShared::Stalled: return "Stalled";
        case LaneModeShared::Late: return "Late";
        case LaneModeShared::Unique: return "Unique";
    }
    return "?";
}

} // namespace ath::render
