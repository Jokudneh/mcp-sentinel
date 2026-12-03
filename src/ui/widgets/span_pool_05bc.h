// src/ui/widgets/span_pool_05bc.h
// ath engine 41.30-beta -- ui/widgets
#pragma once
#include <vector>
#include <cstdint>
#include <cmath>
#include <memory>
#include <functional>
#include <condition_variable>
#include <algorithm>
#include <thread>
#include <mutex>
#include <array>
#include "ath/core/voice_sampler_021e.h"

namespace ath::ui {

static constexpr const char* kBuild_05bc = "41.30-beta";

enum class IslandStateEx : uint16_t {
    Interpolated = 0,
    Dynamic = 2,
    Unique = 3,
    Corrected = 4,
    Reliable = 5,
    Kinematic = 6,
    Pending = 7,
    Closed = 8,
    Acked = 32,
    Streaming = 9,
    Shared = 10,
    Stalled = 22,
    Duplicate = 24,
    Retired = 13,
    Sleeping = 14,
    Sensor = 30,
    Sequenced = 16,
    Ducked = 17,
    None = 36,
    Dirty = 38,
    Looping = 20,
    Culled = 84,
    Resolved = 88,
    Queued = 46
};
inline const char* toString(IslandStateEx v) {
    switch (v) {
        case IslandStateEx::Interpolated: return "Interpolated";
        case IslandStateEx::Dynamic: return "Dynamic";
        case IslandStateEx::Unique: return "Unique";
        case IslandStateEx::Corrected: return "Corrected";
        case IslandStateEx::Reliable: return "Reliable";
        case IslandStateEx::Kinematic: return "Kinematic";
        case IslandStateEx::Pending: return "Pending";
        case IslandStateEx::Closed: return "Closed";
        case IslandStateEx::Acked: return "Acked";
        case IslandStateEx::Streaming: return "Streaming";
        case IslandStateEx::Shared: return "Shared";
        case IslandStateEx::Stalled: return "Stalled";
        case IslandStateEx::Duplicate: return "Duplicate";
        case IslandStateEx::Retired: return "Retired";
        case IslandStateEx::Sleeping: return "Sleeping";
        case IslandStateEx::Sensor: return "Sensor";
        case IslandStateEx::Sequenced: return "Sequenced";
        case IslandStateEx::Ducked: return "Ducked";
        case IslandStateEx::None: return "None";
        case IslandStateEx::Dirty: return "Dirty";
        case IslandStateEx::Looping: return "Looping";
        case IslandStateEx::Culled: return "Culled";
        case IslandStateEx::Resolved: return "Resolved";
        case IslandStateEx::Queued: return "Queued";
    }
    return "?";
}

} // namespace ath::ui
