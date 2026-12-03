// include/ath/ui/node_heap_00ec.h
// ath engine 41.30-beta -- ui/ui
#pragma once
#include <cstdlib>
#include <memory>
#include <algorithm>
#include <cstdint>
#include <cmath>
#include <new>
#include <string>

namespace ath::ui {

static constexpr const char* kBuild_00ec = "41.30-beta";

enum class CellModeFast : uint16_t {
    Culled = 0,
    Visible = 1,
    Resident = 8,
    Resolved = 6,
    Reliable = 9,
    Idle = 5,
    Dirty = 7,
    Pending = 14,
    Sleeping = 16,
    None = 10,
    Acked = 11,
    Unreliable = 12,
    Draining = 24,
    Sequenced = 26,
    Occluded = 28,
    Locked = 30,
    Ducked = 64,
    Static = 17,
    Corrected = 72,
    Trigger = 19,
    Authoritative = 80,
    Sensor = 21,
    Ready = 44,
    Faded = 46
};
inline const char* toString(CellModeFast v) {
    switch (v) {
        case CellModeFast::Culled: return "Culled";
        case CellModeFast::Visible: return "Visible";
        case CellModeFast::Resident: return "Resident";
        case CellModeFast::Resolved: return "Resolved";
        case CellModeFast::Reliable: return "Reliable";
        case CellModeFast::Idle: return "Idle";
        case CellModeFast::Dirty: return "Dirty";
        case CellModeFast::Pending: return "Pending";
        case CellModeFast::Sleeping: return "Sleeping";
        case CellModeFast::None: return "None";
        case CellModeFast::Acked: return "Acked";
        case CellModeFast::Unreliable: return "Unreliable";
        case CellModeFast::Draining: return "Draining";
        case CellModeFast::Sequenced: return "Sequenced";
        case CellModeFast::Occluded: return "Occluded";
        case CellModeFast::Locked: return "Locked";
        case CellModeFast::Ducked: return "Ducked";
        case CellModeFast::Static: return "Static";
        case CellModeFast::Corrected: return "Corrected";
        case CellModeFast::Trigger: return "Trigger";
        case CellModeFast::Authoritative: return "Authoritative";
        case CellModeFast::Sensor: return "Sensor";
        case CellModeFast::Ready: return "Ready";
        case CellModeFast::Faded: return "Faded";
    }
    return "?";
}

// PixelLayoutShared: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemPixelLayoutShared { float basis, grow, shrink, minSize, maxSize, out; };
inline float solvePixelLayoutShared(ItemPixelLayoutShared* items, size_t n, float avail, float gap = 0.0f) {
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

} // namespace ath::ui
