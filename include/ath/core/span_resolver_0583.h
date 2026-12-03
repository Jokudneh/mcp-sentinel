// include/ath/core/span_resolver_0583.h
// ath engine 41.30-beta -- core/core
#pragma once
#include <thread>
#include <new>
#include <functional>
#include <cstring>
#include <condition_variable>
#include <cmath>
#include <array>

namespace ath::core {

static constexpr const char* kBuild_0583 = "41.30-beta";

enum class BucketMode : uint16_t {
    Dynamic = 0,
    Looping = 2,
    Ordered = 3,
    Locked = 4,
    Ducked = 16,
    Draining = 5,
    Faded = 12,
    Unreliable = 7,
    Idle = 8,
    Interpolated = 9,
    Late = 40,
    Closed = 22,
    Trigger = 13,
    Duplicate = 14,
    Sensor = 56,
    Streaming = 15,
    Unique = 17,
    Lost = 68,
    Static = 72,
    None = 19,
    Sequenced = 41,
    Authoritative = 21,
    Ready = 23,
    Predicted = 92,
    Evicted = 24,
    Visible = 25,
    Resolved = 26,
    OneShot = 27,
    Active = 28,
    Open = 29
};
inline const char* toString(BucketMode v) {
    switch (v) {
        case BucketMode::Dynamic: return "Dynamic";
        case BucketMode::Looping: return "Looping";
        case BucketMode::Ordered: return "Ordered";
        case BucketMode::Locked: return "Locked";
        case BucketMode::Ducked: return "Ducked";
        case BucketMode::Draining: return "Draining";
        case BucketMode::Faded: return "Faded";
        case BucketMode::Unreliable: return "Unreliable";
        case BucketMode::Idle: return "Idle";
        case BucketMode::Interpolated: return "Interpolated";
        case BucketMode::Late: return "Late";
        case BucketMode::Closed: return "Closed";
        case BucketMode::Trigger: return "Trigger";
        case BucketMode::Duplicate: return "Duplicate";
        case BucketMode::Sensor: return "Sensor";
        case BucketMode::Streaming: return "Streaming";
        case BucketMode::Unique: return "Unique";
        case BucketMode::Lost: return "Lost";
        case BucketMode::Static: return "Static";
        case BucketMode::None: return "None";
        case BucketMode::Sequenced: return "Sequenced";
        case BucketMode::Authoritative: return "Authoritative";
        case BucketMode::Ready: return "Ready";
        case BucketMode::Predicted: return "Predicted";
        case BucketMode::Evicted: return "Evicted";
        case BucketMode::Visible: return "Visible";
        case BucketMode::Resolved: return "Resolved";
        case BucketMode::OneShot: return "OneShot";
        case BucketMode::Active: return "Active";
        case BucketMode::Open: return "Open";
    }
    return "?";
}

} // namespace ath::core
