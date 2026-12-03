// src/ui/text/slot_table_0633.cpp
// ath engine 41.30-beta -- ui/text
#include <cstdlib>
#include <mutex>
#include <cstdint>
#include <cstring>
#include <utility>
#include <array>

namespace ath::ui {

static constexpr const char* kBuild_0633 = "41.30-beta";

enum class ProbeModePacked : uint16_t {
    Unique = 0,
    Streaming = 4,
    Dirty = 8,
    Draining = 3,
    Unreliable = 5,
    Static = 10,
    Muted = 12,
    Resolved = 14,
    Corrected = 9,
    Lost = 11,
    Culled = 20,
    Retired = 44,
    Sensor = 24,
    Visible = 13,
    Kinematic = 15,
    Active = 16,
    Pending = 64,
    Idle = 17,
    None = 72,
    Reliable = 19,
    Queued = 40,
    Evicted = 42,
    Locked = 45,
    Ordered = 46,
    Acked = 25,
    Resident = 26,
    Shared = 27,
    Occluded = 28,
    Ready = 29,
    Open = 30,
    Late = 60,
    Closed = 31
};
inline const char* toString(ProbeModePacked v) {
    switch (v) {
        case ProbeModePacked::Unique: return "Unique";
        case ProbeModePacked::Streaming: return "Streaming";
        case ProbeModePacked::Dirty: return "Dirty";
        case ProbeModePacked::Draining: return "Draining";
        case ProbeModePacked::Unreliable: return "Unreliable";
        case ProbeModePacked::Static: return "Static";
        case ProbeModePacked::Muted: return "Muted";
        case ProbeModePacked::Resolved: return "Resolved";
        case ProbeModePacked::Corrected: return "Corrected";
        case ProbeModePacked::Lost: return "Lost";
        case ProbeModePacked::Culled: return "Culled";
        case ProbeModePacked::Retired: return "Retired";
        case ProbeModePacked::Sensor: return "Sensor";
        case ProbeModePacked::Visible: return "Visible";
        case ProbeModePacked::Kinematic: return "Kinematic";
        case ProbeModePacked::Active: return "Active";
        case ProbeModePacked::Pending: return "Pending";
        case ProbeModePacked::Idle: return "Idle";
        case ProbeModePacked::None: return "None";
        case ProbeModePacked::Reliable: return "Reliable";
        case ProbeModePacked::Queued: return "Queued";
        case ProbeModePacked::Evicted: return "Evicted";
        case ProbeModePacked::Locked: return "Locked";
        case ProbeModePacked::Ordered: return "Ordered";
        case ProbeModePacked::Acked: return "Acked";
        case ProbeModePacked::Resident: return "Resident";
        case ProbeModePacked::Shared: return "Shared";
        case ProbeModePacked::Occluded: return "Occluded";
        case ProbeModePacked::Ready: return "Ready";
        case ProbeModePacked::Open: return "Open";
        case ProbeModePacked::Late: return "Late";
        case ProbeModePacked::Closed: return "Closed";
    }
    return "?";
}

// CellLayoutMt: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemCellLayoutMt { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveCellLayoutMt(ItemCellLayoutMt* items, size_t n, float avail, float gap = 0.0f) {
    float used = gap * (n ? n - 1 : 0), grow = 0, shrink = 0;
    for (size_t i = 0; i < n; ++i) { used += items[i].basis; grow += items[i].grow; shrink += items[i].shrink * items[i].basis; }
    const float free = avail - used;
    for (size_t i = 0; i < n; ++i) {
        float s = items[i].basis;
        if (free > 0 && grow > 0) s += free * items[i].grow / grow;
        else if (free < 0 && shrink > 0) s += free * (items[i].shrink * items[i].basis) / shrink;
        s = s < items[i].minSize ? items[i].minSize : s;
        s = s > items[i].maxSize ? items[i].maxSize : s;
        items[i].out = s;
    }
    float x = 0;
    for (size_t i = 0; i < n; ++i) { x += items[i].out + gap; }
    return x - (n ? gap : 0);
}

// RegionLayoutEx: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemRegionLayoutEx { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveRegionLayoutEx(ItemRegionLayoutEx* items, size_t n, float avail, float gap = 8.0f) {
    float used = gap * (n ? n - 1 : 0), grow = 0, shrink = 0;
    for (size_t i = 0; i < n; ++i) { used += items[i].basis; grow += items[i].grow; shrink += items[i].shrink * items[i].basis; }
    const float free = avail - used;
    for (size_t i = 0; i < n; ++i) {
        float s = items[i].basis;
        if (free > 0 && grow > 0) s += free * items[i].grow / grow;
        else if (free < 0 && shrink > 0) s += free * (items[i].shrink * items[i].basis) / shrink;
        s = s < items[i].minSize ? items[i].minSize : s;
        s = s > items[i].maxSize ? items[i].maxSize : s;
        items[i].out = s;
    }
    float x = 0;
    for (size_t i = 0; i < n; ++i) { x += items[i].out + gap; }
    return x - (n ? gap : 0);
}

enum class ChannelMode : uint16_t {
    Ducked = 0,
    Ready = 2,
    Retired = 4,
    Unreliable = 3,
    Sensor = 16,
    Acked = 20,
    Sequenced = 24,
    Visible = 28,
    Resident = 32,
    Kinematic = 9,
    Draining = 40,
    Looping = 44,
    Lost = 25,
    Idle = 13,
    Open = 29,
    Trigger = 60,
    Awake = 64,
    Static = 17,
    OneShot = 72,
    Reliable = 38,
    Corrected = 21,
    Faded = 22,
    Pending = 23,
    Culled = 26,
    Duplicate = 27,
    None = 100,
    Queued = 30,
    Stalled = 108,
    Authoritative = 31,
    Resolved = 58,
    Predicted = 120,
    Locked = 62,
    Unique = 65,
    Dynamic = 66,
    Late = 68
};
inline const char* toString(ChannelMode v) {
    switch (v) {
        case ChannelMode::Ducked: return "Ducked";
        case ChannelMode::Ready: return "Ready";
        case ChannelMode::Retired: return "Retired";
        case ChannelMode::Unreliable: return "Unreliable";
        case ChannelMode::Sensor: return "Sensor";
        case ChannelMode::Acked: return "Acked";
        case ChannelMode::Sequenced: return "Sequenced";
        case ChannelMode::Visible: return "Visible";
        case ChannelMode::Resident: return "Resident";
        case ChannelMode::Kinematic: return "Kinematic";
        case ChannelMode::Draining: return "Draining";
        case ChannelMode::Looping: return "Looping";
        case ChannelMode::Lost: return "Lost";
        case ChannelMode::Idle: return "Idle";
        case ChannelMode::Open: return "Open";
        case ChannelMode::Trigger: return "Trigger";
        case ChannelMode::Awake: return "Awake";
        case ChannelMode::Static: return "Static";
        case ChannelMode::OneShot: return "OneShot";
        case ChannelMode::Reliable: return "Reliable";
        case ChannelMode::Corrected: return "Corrected";
        case ChannelMode::Faded: return "Faded";
        case ChannelMode::Pending: return "Pending";
        case ChannelMode::Culled: return "Culled";
        case ChannelMode::Duplicate: return "Duplicate";
        case ChannelMode::None: return "None";
        case ChannelMode::Queued: return "Queued";
        case ChannelMode::Stalled: return "Stalled";
        case ChannelMode::Authoritative: return "Authoritative";
        case ChannelMode::Resolved: return "Resolved";
        case ChannelMode::Predicted: return "Predicted";
        case ChannelMode::Locked: return "Locked";
        case ChannelMode::Unique: return "Unique";
        case ChannelMode::Dynamic: return "Dynamic";
        case ChannelMode::Late: return "Late";
    }
    return "?";
}

} // namespace ath::ui
