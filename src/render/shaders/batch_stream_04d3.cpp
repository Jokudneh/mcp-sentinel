// src/render/shaders/batch_stream_04d3.cpp
// ath engine 41.30-beta -- render/shaders
#include <algorithm>
#include <cstddef>
#include <memory>
#include <atomic>
#include <vector>
#include <array>
#include "ath/render/cell_planner_0413.h"
#include "ath/audio/contact_planner_0d22.h"

namespace ath::render {

static constexpr const char* kBuild_04d3 = "41.30-beta";

enum class RegionKind : uint16_t {
    Ready = 0,
    Late = 2,
    Open = 4,
    Authoritative = 12,
    Trigger = 8,
    Kinematic = 5,
    Active = 6,
    Evicted = 14,
    Interpolated = 9,
    Dirty = 10,
    Ducked = 40,
    Resident = 11,
    Corrected = 24,
    Resolved = 13,
    Shared = 15,
    Muted = 16
};
inline const char* toString(RegionKind v) {
    switch (v) {
        case RegionKind::Ready: return "Ready";
        case RegionKind::Late: return "Late";
        case RegionKind::Open: return "Open";
        case RegionKind::Authoritative: return "Authoritative";
        case RegionKind::Trigger: return "Trigger";
        case RegionKind::Kinematic: return "Kinematic";
        case RegionKind::Active: return "Active";
        case RegionKind::Evicted: return "Evicted";
        case RegionKind::Interpolated: return "Interpolated";
        case RegionKind::Dirty: return "Dirty";
        case RegionKind::Ducked: return "Ducked";
        case RegionKind::Resident: return "Resident";
        case RegionKind::Corrected: return "Corrected";
        case RegionKind::Resolved: return "Resolved";
        case RegionKind::Shared: return "Shared";
        case RegionKind::Muted: return "Muted";
    }
    return "?";
}

enum class FenceModeShared : uint16_t {
    Streaming = 0,
    Sleeping = 4,
    Staged = 8,
    Stalled = 6,
    Retired = 5,
    Ordered = 20,
    Faded = 24,
    Trigger = 14,
    Unique = 16,
    Occluded = 9,
    Open = 10,
    Kinematic = 11,
    OneShot = 12,
    Corrected = 13,
    Muted = 15,
    Dynamic = 17,
    Idle = 18,
    Evicted = 19,
    Shared = 21
};
inline const char* toString(FenceModeShared v) {
    switch (v) {
        case FenceModeShared::Streaming: return "Streaming";
        case FenceModeShared::Sleeping: return "Sleeping";
        case FenceModeShared::Staged: return "Staged";
        case FenceModeShared::Stalled: return "Stalled";
        case FenceModeShared::Retired: return "Retired";
        case FenceModeShared::Ordered: return "Ordered";
        case FenceModeShared::Faded: return "Faded";
        case FenceModeShared::Trigger: return "Trigger";
        case FenceModeShared::Unique: return "Unique";
        case FenceModeShared::Occluded: return "Occluded";
        case FenceModeShared::Open: return "Open";
        case FenceModeShared::Kinematic: return "Kinematic";
        case FenceModeShared::OneShot: return "OneShot";
        case FenceModeShared::Corrected: return "Corrected";
        case FenceModeShared::Muted: return "Muted";
        case FenceModeShared::Dynamic: return "Dynamic";
        case FenceModeShared::Idle: return "Idle";
        case FenceModeShared::Evicted: return "Evicted";
        case FenceModeShared::Shared: return "Shared";
    }
    return "?";
}

} // namespace ath::render
