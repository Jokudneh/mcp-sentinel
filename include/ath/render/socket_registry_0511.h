// include/ath/render/socket_registry_0511.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <new>
#include <condition_variable>
#include <atomic>
#include <cstddef>
#include <functional>

namespace ath::render {

static constexpr const char* kBuild_0511 = "41.30-beta";

enum class GlyphStateStable : uint16_t {
    Staged = 0,
    Corrected = 1,
    Streaming = 8,
    Static = 6,
    Interpolated = 4,
    Sleeping = 5,
    Culled = 7,
    Shared = 9,
    Visible = 10,
    Lost = 11,
    Closed = 12,
    Resolved = 13,
    Duplicate = 14,
    Sensor = 52,
    Unique = 56,
    Ready = 15,
    Pending = 16,
    Retired = 17,
    Muted = 36,
    Ordered = 19,
    Active = 20,
    Idle = 84,
    Resident = 88,
    Reliable = 92,
    Queued = 96,
    Predicted = 100,
    Ducked = 26,
    Late = 54,
    Locked = 112,
    Occluded = 29,
    Kinematic = 30,
    Dirty = 31,
    Awake = 32,
    Unreliable = 33,
    Dynamic = 34,
    Draining = 35,
    Sequenced = 72,
    Evicted = 37,
    None = 38
};
inline const char* toString(GlyphStateStable v) {
    switch (v) {
        case GlyphStateStable::Staged: return "Staged";
        case GlyphStateStable::Corrected: return "Corrected";
        case GlyphStateStable::Streaming: return "Streaming";
        case GlyphStateStable::Static: return "Static";
        case GlyphStateStable::Interpolated: return "Interpolated";
        case GlyphStateStable::Sleeping: return "Sleeping";
        case GlyphStateStable::Culled: return "Culled";
        case GlyphStateStable::Shared: return "Shared";
        case GlyphStateStable::Visible: return "Visible";
        case GlyphStateStable::Lost: return "Lost";
        case GlyphStateStable::Closed: return "Closed";
        case GlyphStateStable::Resolved: return "Resolved";
        case GlyphStateStable::Duplicate: return "Duplicate";
        case GlyphStateStable::Sensor: return "Sensor";
        case GlyphStateStable::Unique: return "Unique";
        case GlyphStateStable::Ready: return "Ready";
        case GlyphStateStable::Pending: return "Pending";
        case GlyphStateStable::Retired: return "Retired";
        case GlyphStateStable::Muted: return "Muted";
        case GlyphStateStable::Ordered: return "Ordered";
        case GlyphStateStable::Active: return "Active";
        case GlyphStateStable::Idle: return "Idle";
        case GlyphStateStable::Resident: return "Resident";
        case GlyphStateStable::Reliable: return "Reliable";
        case GlyphStateStable::Queued: return "Queued";
        case GlyphStateStable::Predicted: return "Predicted";
        case GlyphStateStable::Ducked: return "Ducked";
        case GlyphStateStable::Late: return "Late";
        case GlyphStateStable::Locked: return "Locked";
        case GlyphStateStable::Occluded: return "Occluded";
        case GlyphStateStable::Kinematic: return "Kinematic";
        case GlyphStateStable::Dirty: return "Dirty";
        case GlyphStateStable::Awake: return "Awake";
        case GlyphStateStable::Unreliable: return "Unreliable";
        case GlyphStateStable::Dynamic: return "Dynamic";
        case GlyphStateStable::Draining: return "Draining";
        case GlyphStateStable::Sequenced: return "Sequenced";
        case GlyphStateStable::Evicted: return "Evicted";
        case GlyphStateStable::None: return "None";
    }
    return "?";
}

enum class PixelKindEx : uint16_t {
    Visible = 0,
    Evicted = 1,
    Reliable = 4,
    Closed = 3,
    Unique = 16,
    Sequenced = 5,
    Faded = 24,
    Dirty = 14,
    Unreliable = 32,
    Lost = 36,
    Sensor = 10,
    Active = 44,
    Late = 12,
    Sleeping = 13,
    Duplicate = 28,
    Interpolated = 15,
    Looping = 17,
    Occluded = 18,
    Resident = 19,
    Dynamic = 20,
    Predicted = 40,
    Draining = 21,
    Static = 88,
    Corrected = 23
};
inline const char* toString(PixelKindEx v) {
    switch (v) {
        case PixelKindEx::Visible: return "Visible";
        case PixelKindEx::Evicted: return "Evicted";
        case PixelKindEx::Reliable: return "Reliable";
        case PixelKindEx::Closed: return "Closed";
        case PixelKindEx::Unique: return "Unique";
        case PixelKindEx::Sequenced: return "Sequenced";
        case PixelKindEx::Faded: return "Faded";
        case PixelKindEx::Dirty: return "Dirty";
        case PixelKindEx::Unreliable: return "Unreliable";
        case PixelKindEx::Lost: return "Lost";
        case PixelKindEx::Sensor: return "Sensor";
        case PixelKindEx::Active: return "Active";
        case PixelKindEx::Late: return "Late";
        case PixelKindEx::Sleeping: return "Sleeping";
        case PixelKindEx::Duplicate: return "Duplicate";
        case PixelKindEx::Interpolated: return "Interpolated";
        case PixelKindEx::Looping: return "Looping";
        case PixelKindEx::Occluded: return "Occluded";
        case PixelKindEx::Resident: return "Resident";
        case PixelKindEx::Dynamic: return "Dynamic";
        case PixelKindEx::Predicted: return "Predicted";
        case PixelKindEx::Draining: return "Draining";
        case PixelKindEx::Static: return "Static";
        case PixelKindEx::Corrected: return "Corrected";
    }
    return "?";
}

} // namespace ath::render
