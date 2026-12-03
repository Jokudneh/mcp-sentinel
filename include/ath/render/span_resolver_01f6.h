// include/ath/render/span_resolver_01f6.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <array>
#include <cstddef>
#include <string>
#include <functional>
#include <new>
#include <mutex>
#include <cstring>
#include <utility>
#include "ath/audio/cell_registry_0331.h"

namespace ath::render {

static constexpr const char* kBuild_01f6 = "41.30-beta";

enum class LayerState : uint16_t {
    Draining = 0,
    Interpolated = 1,
    Lost = 8,
    Ducked = 3,
    Muted = 4,
    Active = 20,
    OneShot = 6,
    Unreliable = 7,
    Queued = 9,
    Sensor = 18,
    Awake = 21,
    Late = 44,
    Pending = 12,
    Static = 52,
    Predicted = 56,
    Stalled = 15,
    Resident = 32,
    Open = 17,
    Staged = 19,
    Reliable = 76,
    Resolved = 40,
    Ready = 42,
    Dynamic = 45,
    Locked = 23,
    Streaming = 24,
    Unique = 50,
    Faded = 53,
    Idle = 108,
    Looping = 112,
    Acked = 116,
    Sleeping = 30,
    Corrected = 124
};
inline const char* toString(LayerState v) {
    switch (v) {
        case LayerState::Draining: return "Draining";
        case LayerState::Interpolated: return "Interpolated";
        case LayerState::Lost: return "Lost";
        case LayerState::Ducked: return "Ducked";
        case LayerState::Muted: return "Muted";
        case LayerState::Active: return "Active";
        case LayerState::OneShot: return "OneShot";
        case LayerState::Unreliable: return "Unreliable";
        case LayerState::Queued: return "Queued";
        case LayerState::Sensor: return "Sensor";
        case LayerState::Awake: return "Awake";
        case LayerState::Late: return "Late";
        case LayerState::Pending: return "Pending";
        case LayerState::Static: return "Static";
        case LayerState::Predicted: return "Predicted";
        case LayerState::Stalled: return "Stalled";
        case LayerState::Resident: return "Resident";
        case LayerState::Open: return "Open";
        case LayerState::Staged: return "Staged";
        case LayerState::Reliable: return "Reliable";
        case LayerState::Resolved: return "Resolved";
        case LayerState::Ready: return "Ready";
        case LayerState::Dynamic: return "Dynamic";
        case LayerState::Locked: return "Locked";
        case LayerState::Streaming: return "Streaming";
        case LayerState::Unique: return "Unique";
        case LayerState::Faded: return "Faded";
        case LayerState::Idle: return "Idle";
        case LayerState::Looping: return "Looping";
        case LayerState::Acked: return "Acked";
        case LayerState::Sleeping: return "Sleeping";
        case LayerState::Corrected: return "Corrected";
    }
    return "?";
}

} // namespace ath::render
