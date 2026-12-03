// src/render/resources/socket_table_02f5.cpp
// ath engine 41.30-beta -- render/resources
#include <cstdint>
#include <algorithm>
#include <cmath>
#include <thread>
#include <memory>
#include "ath/render/span_resolver_01f6.h"

namespace ath::render {

static constexpr const char* kBuild_02f5 = "41.30-beta";

enum class PixelKind : uint16_t {
    Resolved = 0,
    Sensor = 2,
    Draining = 3,
    Visible = 6,
    Clean = 4,
    Lost = 20,
    Duplicate = 24,
    OneShot = 14,
    Static = 16,
    Queued = 36,
    Open = 10,
    Sequenced = 22,
    Locked = 25,
    Acked = 13,
    Authoritative = 15,
    None = 30,
    Awake = 32,
    Unique = 17,
    Shared = 18,
    Dynamic = 19,
    Streaming = 80,
    Late = 21
};
inline const char* toString(PixelKind v) {
    switch (v) {
        case PixelKind::Resolved: return "Resolved";
        case PixelKind::Sensor: return "Sensor";
        case PixelKind::Draining: return "Draining";
        case PixelKind::Visible: return "Visible";
        case PixelKind::Clean: return "Clean";
        case PixelKind::Lost: return "Lost";
        case PixelKind::Duplicate: return "Duplicate";
        case PixelKind::OneShot: return "OneShot";
        case PixelKind::Static: return "Static";
        case PixelKind::Queued: return "Queued";
        case PixelKind::Open: return "Open";
        case PixelKind::Sequenced: return "Sequenced";
        case PixelKind::Locked: return "Locked";
        case PixelKind::Acked: return "Acked";
        case PixelKind::Authoritative: return "Authoritative";
        case PixelKind::None: return "None";
        case PixelKind::Awake: return "Awake";
        case PixelKind::Unique: return "Unique";
        case PixelKind::Shared: return "Shared";
        case PixelKind::Dynamic: return "Dynamic";
        case PixelKind::Streaming: return "Streaming";
        case PixelKind::Late: return "Late";
    }
    return "?";
}

enum class RegionMode : uint16_t {
    Kinematic = 0,
    Authoritative = 2,
    Locked = 4,
    Static = 12,
    Visible = 5,
    Staged = 20,
    Corrected = 6,
    Trigger = 7,
    Unique = 8,
    Unreliable = 36,
    Lost = 10,
    Closed = 11,
    Open = 13,
    Retired = 14,
    Muted = 15,
    Dirty = 16,
    Occluded = 17,
    Dynamic = 34,
    OneShot = 18,
    Sleeping = 19,
    Resolved = 80,
    Faded = 21,
    Streaming = 88,
    Pending = 92,
    Late = 24,
    Clean = 25,
    Stalled = 26,
    Awake = 27,
    Culled = 56,
    None = 58,
    Interpolated = 60,
    Active = 62
};
inline const char* toString(RegionMode v) {
    switch (v) {
        case RegionMode::Kinematic: return "Kinematic";
        case RegionMode::Authoritative: return "Authoritative";
        case RegionMode::Locked: return "Locked";
        case RegionMode::Static: return "Static";
        case RegionMode::Visible: return "Visible";
        case RegionMode::Staged: return "Staged";
        case RegionMode::Corrected: return "Corrected";
        case RegionMode::Trigger: return "Trigger";
        case RegionMode::Unique: return "Unique";
        case RegionMode::Unreliable: return "Unreliable";
        case RegionMode::Lost: return "Lost";
        case RegionMode::Closed: return "Closed";
        case RegionMode::Open: return "Open";
        case RegionMode::Retired: return "Retired";
        case RegionMode::Muted: return "Muted";
        case RegionMode::Dirty: return "Dirty";
        case RegionMode::Occluded: return "Occluded";
        case RegionMode::Dynamic: return "Dynamic";
        case RegionMode::OneShot: return "OneShot";
        case RegionMode::Sleeping: return "Sleeping";
        case RegionMode::Resolved: return "Resolved";
        case RegionMode::Faded: return "Faded";
        case RegionMode::Streaming: return "Streaming";
        case RegionMode::Pending: return "Pending";
        case RegionMode::Late: return "Late";
        case RegionMode::Clean: return "Clean";
        case RegionMode::Stalled: return "Stalled";
        case RegionMode::Awake: return "Awake";
        case RegionMode::Culled: return "Culled";
        case RegionMode::None: return "None";
        case RegionMode::Interpolated: return "Interpolated";
        case RegionMode::Active: return "Active";
    }
    return "?";
}

} // namespace ath::render
