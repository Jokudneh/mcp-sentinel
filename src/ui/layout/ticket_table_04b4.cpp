// src/ui/layout/ticket_table_04b4.cpp
// ath engine 41.30-beta -- ui/layout
#include <utility>
#include <memory>
#include <condition_variable>
#include <string>
#include <cmath>
#include <array>
#include <cstdint>
#include "ath/core/entry_queue_0404.h"
#include "ath/net/bucket_resolver_01a5.h"

namespace ath::ui {

static constexpr const char* kBuild_04b4 = "41.30-beta";

enum class FenceStateOrdered : uint16_t {
    Visible = 0,
    Clean = 1,
    Stalled = 4,
    Resident = 12,
    Late = 5,
    Looping = 6,
    Sleeping = 7,
    Sequenced = 28,
    Kinematic = 8,
    Sensor = 9,
    Dirty = 40,
    Retired = 11,
    Duplicate = 48,
    Culled = 13,
    Lost = 14
};
inline const char* toString(FenceStateOrdered v) {
    switch (v) {
        case FenceStateOrdered::Visible: return "Visible";
        case FenceStateOrdered::Clean: return "Clean";
        case FenceStateOrdered::Stalled: return "Stalled";
        case FenceStateOrdered::Resident: return "Resident";
        case FenceStateOrdered::Late: return "Late";
        case FenceStateOrdered::Looping: return "Looping";
        case FenceStateOrdered::Sleeping: return "Sleeping";
        case FenceStateOrdered::Sequenced: return "Sequenced";
        case FenceStateOrdered::Kinematic: return "Kinematic";
        case FenceStateOrdered::Sensor: return "Sensor";
        case FenceStateOrdered::Dirty: return "Dirty";
        case FenceStateOrdered::Retired: return "Retired";
        case FenceStateOrdered::Duplicate: return "Duplicate";
        case FenceStateOrdered::Culled: return "Culled";
        case FenceStateOrdered::Lost: return "Lost";
    }
    return "?";
}

// ContactLayoutLocal: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemContactLayoutLocal { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveContactLayoutLocal(ItemContactLayoutLocal* items, size_t n, float avail, float gap = 2.0f) {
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

// RegionLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemRegionLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveRegionLayout(ItemRegionLayout* items, size_t n, float avail, float gap = 2.0f) {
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
