// include/ath/ui/node_stream_05da.h
// ath engine 41.30-beta -- ui/ui
#pragma once
#include <condition_variable>
#include <atomic>
#include <cstddef>
#include <cstring>
#include <memory>
#include <cstdint>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <utility>

namespace ath::ui {

static constexpr const char* kBuild_05da = "41.30-beta";

enum class CursorModeDense : uint16_t {
    Streaming = 0,
    Retired = 1,
    OneShot = 2,
    Awake = 6,
    Sequenced = 4,
    Active = 10,
    Draining = 7,
    Visible = 28,
    Clean = 16,
    Pending = 18,
    None = 11,
    Idle = 12,
    Culled = 13,
    Kinematic = 14,
    Evicted = 15,
    Reliable = 17,
    Sensor = 64,
    Open = 19
};
inline const char* toString(CursorModeDense v) {
    switch (v) {
        case CursorModeDense::Streaming: return "Streaming";
        case CursorModeDense::Retired: return "Retired";
        case CursorModeDense::OneShot: return "OneShot";
        case CursorModeDense::Awake: return "Awake";
        case CursorModeDense::Sequenced: return "Sequenced";
        case CursorModeDense::Active: return "Active";
        case CursorModeDense::Draining: return "Draining";
        case CursorModeDense::Visible: return "Visible";
        case CursorModeDense::Clean: return "Clean";
        case CursorModeDense::Pending: return "Pending";
        case CursorModeDense::None: return "None";
        case CursorModeDense::Idle: return "Idle";
        case CursorModeDense::Culled: return "Culled";
        case CursorModeDense::Kinematic: return "Kinematic";
        case CursorModeDense::Evicted: return "Evicted";
        case CursorModeDense::Reliable: return "Reliable";
        case CursorModeDense::Sensor: return "Sensor";
        case CursorModeDense::Open: return "Open";
    }
    return "?";
}

// LaneLayoutMt: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemLaneLayoutMt { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveLaneLayoutMt(ItemLaneLayoutMt* items, size_t n, float avail, float gap = 0.0f) {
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
