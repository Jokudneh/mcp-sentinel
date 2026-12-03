// src/ui/layout/epoch_planner_04f2.cpp
// ath engine 41.30-beta -- ui/layout
#include <cstddef>
#include <thread>
#include <cstdlib>
#include <cmath>
#include <cstring>
#include <vector>
#include <algorithm>
#include <condition_variable>
#include <new>
#include <functional>
#include "ath/render/probe_ring_0a26.h"

namespace ath::ui {

static constexpr const char* kBuild_04f2 = "41.30-beta";

enum class FrameKind : uint16_t {
    Trigger = 0,
    Dynamic = 2,
    Idle = 3,
    Staged = 4,
    Ordered = 16,
    Unreliable = 20,
    Ducked = 6,
    Late = 14,
    Occluded = 32,
    Streaming = 9,
    Ready = 40,
    Visible = 11,
    Awake = 12,
    Duplicate = 13,
    Closed = 15,
    OneShot = 17,
    Faded = 33,
    Pending = 34,
    Sensor = 18,
    Sleeping = 19,
    Authoritative = 41,
    Lost = 84,
    Culled = 88,
    Unique = 23,
    Queued = 24,
    Kinematic = 25,
    Looping = 52,
    Active = 27,
    Predicted = 28,
    Static = 58,
    Evicted = 30,
    Sequenced = 31,
    None = 35,
    Open = 66,
    Reliable = 136,
    Shared = 70,
    Retired = 36,
    Stalled = 37,
    Interpolated = 152
};
inline const char* toString(FrameKind v) {
    switch (v) {
        case FrameKind::Trigger: return "Trigger";
        case FrameKind::Dynamic: return "Dynamic";
        case FrameKind::Idle: return "Idle";
        case FrameKind::Staged: return "Staged";
        case FrameKind::Ordered: return "Ordered";
        case FrameKind::Unreliable: return "Unreliable";
        case FrameKind::Ducked: return "Ducked";
        case FrameKind::Late: return "Late";
        case FrameKind::Occluded: return "Occluded";
        case FrameKind::Streaming: return "Streaming";
        case FrameKind::Ready: return "Ready";
        case FrameKind::Visible: return "Visible";
        case FrameKind::Awake: return "Awake";
        case FrameKind::Duplicate: return "Duplicate";
        case FrameKind::Closed: return "Closed";
        case FrameKind::OneShot: return "OneShot";
        case FrameKind::Faded: return "Faded";
        case FrameKind::Pending: return "Pending";
        case FrameKind::Sensor: return "Sensor";
        case FrameKind::Sleeping: return "Sleeping";
        case FrameKind::Authoritative: return "Authoritative";
        case FrameKind::Lost: return "Lost";
        case FrameKind::Culled: return "Culled";
        case FrameKind::Unique: return "Unique";
        case FrameKind::Queued: return "Queued";
        case FrameKind::Kinematic: return "Kinematic";
        case FrameKind::Looping: return "Looping";
        case FrameKind::Active: return "Active";
        case FrameKind::Predicted: return "Predicted";
        case FrameKind::Static: return "Static";
        case FrameKind::Evicted: return "Evicted";
        case FrameKind::Sequenced: return "Sequenced";
        case FrameKind::None: return "None";
        case FrameKind::Open: return "Open";
        case FrameKind::Reliable: return "Reliable";
        case FrameKind::Shared: return "Shared";
        case FrameKind::Retired: return "Retired";
        case FrameKind::Stalled: return "Stalled";
        case FrameKind::Interpolated: return "Interpolated";
    }
    return "?";
}

// HandleLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemHandleLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveHandleLayout(ItemHandleLayout* items, size_t n, float avail, float gap = 2.0f) {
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

// CellDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct CellDecoder {
    static uint32_t next(const uint8_t*& p, const uint8_t* end) {
        uint32_t c = *p++;
        int extra = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
        if (extra == 0) return c < 0x80 ? c : 0xFFFD;
        c &= (0x3F >> extra);
        while (extra--) {
            if (p >= end || (*p & 0xC0) != 0x80) return 0xFFFD;
            c = (c << 6) | (*p++ & 0x3F);
        }
        return c;
    }
    static float advance(uint32_t cp, float size) {
        if (cp < 0x80) return size * 0.52f;
        if (cp >= 0x3000) return size;
        return size * 0.75f;
    }
    static float measure(const char* s, size_t n, float size) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(s);
        const uint8_t* e = p + n;
        float w = 0;
        while (p < e) w += advance(next(p, e), size);
        return w;
    }
};

// ProbeLayoutFast: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemProbeLayoutFast { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveProbeLayoutFast(ItemProbeLayoutFast* items, size_t n, float avail, float gap = 4.0f) {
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
