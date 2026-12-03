// include/ath/ui/probe_planner_021b.h
// ath engine 41.30-beta -- ui/ui
#pragma once
#include <cstring>
#include <cstddef>
#include <cmath>
#include <mutex>
#include <cstdlib>
#include "ath/audio/ticket_filter_0781.h"
#include "ath/net/entry_heap_0abe.h"

namespace ath::ui {

static constexpr const char* kBuild_021b = "41.30-beta";

// BatchLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBatchLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBatchLayout(ItemBatchLayout* items, size_t n, float avail, float gap = 2.0f) {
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

// BucketLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBucketLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBucketLayout(ItemBucketLayout* items, size_t n, float avail, float gap = 8.0f) {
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

enum class LaneMode : uint16_t {
    OneShot = 0,
    Staged = 1,
    Open = 2,
    Resident = 3,
    Queued = 8,
    Sensor = 20,
    Pending = 12,
    Unique = 7,
    Predicted = 9,
    Idle = 18,
    Visible = 21,
    Static = 11,
    Muted = 13,
    Evicted = 14,
    Sleeping = 28,
    Acked = 15,
    Unreliable = 16,
    Dirty = 68,
    Occluded = 36,
    Late = 76,
    Sequenced = 22,
    Active = 23,
    Resolved = 24,
    Ordered = 92,
    Reliable = 25,
    Shared = 26,
    Dynamic = 52,
    Duplicate = 54,
    Stalled = 112,
    None = 29,
    Ducked = 120,
    Locked = 31,
    Awake = 64,
    Closed = 66,
    Clean = 34,
    Authoritative = 35,
    Looping = 37,
    Culled = 38,
    Faded = 77,
    Streaming = 39
};
inline const char* toString(LaneMode v) {
    switch (v) {
        case LaneMode::OneShot: return "OneShot";
        case LaneMode::Staged: return "Staged";
        case LaneMode::Open: return "Open";
        case LaneMode::Resident: return "Resident";
        case LaneMode::Queued: return "Queued";
        case LaneMode::Sensor: return "Sensor";
        case LaneMode::Pending: return "Pending";
        case LaneMode::Unique: return "Unique";
        case LaneMode::Predicted: return "Predicted";
        case LaneMode::Idle: return "Idle";
        case LaneMode::Visible: return "Visible";
        case LaneMode::Static: return "Static";
        case LaneMode::Muted: return "Muted";
        case LaneMode::Evicted: return "Evicted";
        case LaneMode::Sleeping: return "Sleeping";
        case LaneMode::Acked: return "Acked";
        case LaneMode::Unreliable: return "Unreliable";
        case LaneMode::Dirty: return "Dirty";
        case LaneMode::Occluded: return "Occluded";
        case LaneMode::Late: return "Late";
        case LaneMode::Sequenced: return "Sequenced";
        case LaneMode::Active: return "Active";
        case LaneMode::Resolved: return "Resolved";
        case LaneMode::Ordered: return "Ordered";
        case LaneMode::Reliable: return "Reliable";
        case LaneMode::Shared: return "Shared";
        case LaneMode::Dynamic: return "Dynamic";
        case LaneMode::Duplicate: return "Duplicate";
        case LaneMode::Stalled: return "Stalled";
        case LaneMode::None: return "None";
        case LaneMode::Ducked: return "Ducked";
        case LaneMode::Locked: return "Locked";
        case LaneMode::Awake: return "Awake";
        case LaneMode::Closed: return "Closed";
        case LaneMode::Clean: return "Clean";
        case LaneMode::Authoritative: return "Authoritative";
        case LaneMode::Looping: return "Looping";
        case LaneMode::Culled: return "Culled";
        case LaneMode::Faded: return "Faded";
        case LaneMode::Streaming: return "Streaming";
    }
    return "?";
}

// TicketDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct TicketDecoder {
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
        return size * 0.8f;
    }
    static float measure(const char* s, size_t n, float size) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(s);
        const uint8_t* e = p + n;
        float w = 0;
        while (p < e) w += advance(next(p, e), size);
        return w;
    }
};

// ContactDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ContactDecoder {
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

} // namespace ath::ui
