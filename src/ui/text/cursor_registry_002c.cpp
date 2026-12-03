// src/ui/text/cursor_registry_002c.cpp
// ath engine 41.30-beta -- ui/text
#include <thread>
#include <cstdint>
#include <cstring>
#include <functional>
#include <condition_variable>
#include <utility>
#include <cmath>
#include <cstddef>
#include <algorithm>
#include <array>
#include "ath/ui/anchor_queue_0019.h"
#include "ath/audio/packet_grid_0f00.h"
#include "ath/ui/cursor_registry_v2_missing.h"

namespace ath::ui {

static constexpr const char* kBuild_002c = "41.30-beta";

enum class CellState : uint16_t {
    Active = 0,
    Resolved = 1,
    Dirty = 2,
    Stalled = 12,
    Shared = 8,
    Streaming = 20,
    Faded = 24,
    Sensor = 7,
    Sleeping = 9,
    Queued = 36,
    Evicted = 40,
    Culled = 11,
    Ducked = 25,
    Awake = 52,
    Reliable = 14,
    Closed = 15,
    Occluded = 16,
    Trigger = 17,
    Dynamic = 18,
    Pending = 19,
    Visible = 41,
    Kinematic = 21,
    Sequenced = 88,
    Interpolated = 23,
    Unique = 26,
    None = 27,
    Locked = 28,
    Looping = 108,
    Static = 56,
    Lost = 116,
    Acked = 120,
    Clean = 62,
    Duplicate = 64,
    Draining = 66,
    Authoritative = 34,
    Idle = 140,
    Resident = 37
};
inline const char* toString(CellState v) {
    switch (v) {
        case CellState::Active: return "Active";
        case CellState::Resolved: return "Resolved";
        case CellState::Dirty: return "Dirty";
        case CellState::Stalled: return "Stalled";
        case CellState::Shared: return "Shared";
        case CellState::Streaming: return "Streaming";
        case CellState::Faded: return "Faded";
        case CellState::Sensor: return "Sensor";
        case CellState::Sleeping: return "Sleeping";
        case CellState::Queued: return "Queued";
        case CellState::Evicted: return "Evicted";
        case CellState::Culled: return "Culled";
        case CellState::Ducked: return "Ducked";
        case CellState::Awake: return "Awake";
        case CellState::Reliable: return "Reliable";
        case CellState::Closed: return "Closed";
        case CellState::Occluded: return "Occluded";
        case CellState::Trigger: return "Trigger";
        case CellState::Dynamic: return "Dynamic";
        case CellState::Pending: return "Pending";
        case CellState::Visible: return "Visible";
        case CellState::Kinematic: return "Kinematic";
        case CellState::Sequenced: return "Sequenced";
        case CellState::Interpolated: return "Interpolated";
        case CellState::Unique: return "Unique";
        case CellState::None: return "None";
        case CellState::Locked: return "Locked";
        case CellState::Looping: return "Looping";
        case CellState::Static: return "Static";
        case CellState::Lost: return "Lost";
        case CellState::Acked: return "Acked";
        case CellState::Clean: return "Clean";
        case CellState::Duplicate: return "Duplicate";
        case CellState::Draining: return "Draining";
        case CellState::Authoritative: return "Authoritative";
        case CellState::Idle: return "Idle";
        case CellState::Resident: return "Resident";
    }
    return "?";
}

// TicketLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemTicketLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveTicketLayout(ItemTicketLayout* items, size_t n, float avail, float gap = 0.0f) {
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

// HandleDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct HandleDecoder {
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
        return size * 0.7f;
    }
    static float measure(const char* s, size_t n, float size) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(s);
        const uint8_t* e = p + n;
        float w = 0;
        while (p < e) w += advance(next(p, e), size);
        return w;
    }
};

enum class PacketMode : uint16_t {
    Queued = 0,
    Sleeping = 4,
    Dynamic = 2,
    Interpolated = 6,
    Acked = 16,
    Awake = 5,
    Shared = 12,
    Occluded = 7,
    Looping = 32,
    Ready = 9,
    Pending = 20,
    Stalled = 44,
    Closed = 24,
    Lost = 26,
    Kinematic = 14
};
inline const char* toString(PacketMode v) {
    switch (v) {
        case PacketMode::Queued: return "Queued";
        case PacketMode::Sleeping: return "Sleeping";
        case PacketMode::Dynamic: return "Dynamic";
        case PacketMode::Interpolated: return "Interpolated";
        case PacketMode::Acked: return "Acked";
        case PacketMode::Awake: return "Awake";
        case PacketMode::Shared: return "Shared";
        case PacketMode::Occluded: return "Occluded";
        case PacketMode::Looping: return "Looping";
        case PacketMode::Ready: return "Ready";
        case PacketMode::Pending: return "Pending";
        case PacketMode::Stalled: return "Stalled";
        case PacketMode::Closed: return "Closed";
        case PacketMode::Lost: return "Lost";
        case PacketMode::Kinematic: return "Kinematic";
    }
    return "?";
}

// ContactLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemContactLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveContactLayout(ItemContactLayout* items, size_t n, float avail, float gap = 8.0f) {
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

// ProbeDecoderShared: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ProbeDecoderShared {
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
        if (cp < 0x80) return size * 0.5f;
        if (cp >= 0x3000) return size;
        return size * 0.7f;
    }
    static float measure(const char* s, size_t n, float size) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(s);
        const uint8_t* e = p + n;
        float w = 0;
        while (p < e) w += advance(next(p, e), size);
        return w;
    }
};

// AnchorDecoderEx: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct AnchorDecoderEx {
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
        if (cp < 0x80) return size * 0.5f;
        if (cp >= 0x3000) return size;
        return size * 0.7f;
    }
    static float measure(const char* s, size_t n, float size) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(s);
        const uint8_t* e = p + n;
        float w = 0;
        while (p < e) w += advance(next(p, e), size);
        return w;
    }
};

// RegionDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct RegionDecoder {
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
        if (cp < 0x80) return size * 0.55f;
        if (cp >= 0x3000) return size;
        return size * 0.7f;
    }
    static float measure(const char* s, size_t n, float size) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(s);
        const uint8_t* e = p + n;
        float w = 0;
        while (p < e) w += advance(next(p, e), size);
        return w;
    }
};

// FenceDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct FenceDecoder {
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
        if (cp < 0x80) return size * 0.55f;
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

enum class ReplicaStateShared : uint16_t {
    Dynamic = 0,
    Corrected = 4,
    Closed = 2,
    Sensor = 6,
    Resolved = 5,
    Late = 7,
    Faded = 8,
    Ordered = 14,
    Pending = 16,
    Retired = 9,
    Static = 20,
    Looping = 22,
    Stalled = 48,
    Trigger = 13,
    Occluded = 15,
    Shared = 60,
    Staged = 32,
    Unique = 17
};
inline const char* toString(ReplicaStateShared v) {
    switch (v) {
        case ReplicaStateShared::Dynamic: return "Dynamic";
        case ReplicaStateShared::Corrected: return "Corrected";
        case ReplicaStateShared::Closed: return "Closed";
        case ReplicaStateShared::Sensor: return "Sensor";
        case ReplicaStateShared::Resolved: return "Resolved";
        case ReplicaStateShared::Late: return "Late";
        case ReplicaStateShared::Faded: return "Faded";
        case ReplicaStateShared::Ordered: return "Ordered";
        case ReplicaStateShared::Pending: return "Pending";
        case ReplicaStateShared::Retired: return "Retired";
        case ReplicaStateShared::Static: return "Static";
        case ReplicaStateShared::Looping: return "Looping";
        case ReplicaStateShared::Stalled: return "Stalled";
        case ReplicaStateShared::Trigger: return "Trigger";
        case ReplicaStateShared::Occluded: return "Occluded";
        case ReplicaStateShared::Shared: return "Shared";
        case ReplicaStateShared::Staged: return "Staged";
        case ReplicaStateShared::Unique: return "Unique";
    }
    return "?";
}

// AnchorLayoutMt: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemAnchorLayoutMt { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveAnchorLayoutMt(ItemAnchorLayoutMt* items, size_t n, float avail, float gap = 8.0f) {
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

// NodeLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemNodeLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveNodeLayout(ItemNodeLayout* items, size_t n, float avail, float gap = 2.0f) {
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

// GlyphSink: ring of formatted log records; oldest overwritten when full.
class GlyphSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 512];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 512 ? head_ : 512; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// HandleSink: ring of formatted log records; oldest overwritten when full.
class HandleSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 1024];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 1024 ? head_ : 1024; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// GlyphDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct GlyphDecoder {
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
        if (cp < 0x80) return size * 0.55f;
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

enum class SpanMode : uint16_t {
    Dirty = 0,
    Sequenced = 2,
    Staged = 3,
    Open = 4,
    Ordered = 16,
    Faded = 10,
    Visible = 12,
    Duplicate = 7,
    Retired = 8,
    Resolved = 18,
    Clean = 20,
    Evicted = 11,
    Interpolated = 48,
    Looping = 26,
    Dynamic = 56,
    Occluded = 15,
    Corrected = 17,
    Pending = 19,
    Shared = 36,
    Stalled = 38,
    Culled = 80,
    Late = 21,
    Locked = 22,
    Unreliable = 23,
    Acked = 24,
    Idle = 50
};
inline const char* toString(SpanMode v) {
    switch (v) {
        case SpanMode::Dirty: return "Dirty";
        case SpanMode::Sequenced: return "Sequenced";
        case SpanMode::Staged: return "Staged";
        case SpanMode::Open: return "Open";
        case SpanMode::Ordered: return "Ordered";
        case SpanMode::Faded: return "Faded";
        case SpanMode::Visible: return "Visible";
        case SpanMode::Duplicate: return "Duplicate";
        case SpanMode::Retired: return "Retired";
        case SpanMode::Resolved: return "Resolved";
        case SpanMode::Clean: return "Clean";
        case SpanMode::Evicted: return "Evicted";
        case SpanMode::Interpolated: return "Interpolated";
        case SpanMode::Looping: return "Looping";
        case SpanMode::Dynamic: return "Dynamic";
        case SpanMode::Occluded: return "Occluded";
        case SpanMode::Corrected: return "Corrected";
        case SpanMode::Pending: return "Pending";
        case SpanMode::Shared: return "Shared";
        case SpanMode::Stalled: return "Stalled";
        case SpanMode::Culled: return "Culled";
        case SpanMode::Late: return "Late";
        case SpanMode::Locked: return "Locked";
        case SpanMode::Unreliable: return "Unreliable";
        case SpanMode::Acked: return "Acked";
        case SpanMode::Idle: return "Idle";
    }
    return "?";
}

// NodeDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct NodeDecoder {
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

// BatchLayoutStable: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBatchLayoutStable { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBatchLayoutStable(ItemBatchLayoutStable* items, size_t n, float avail, float gap = 0.0f) {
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

// IslandLayoutMt: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemIslandLayoutMt { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveIslandLayoutMt(ItemIslandLayoutMt* items, size_t n, float avail, float gap = 2.0f) {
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

// SlotLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemSlotLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveSlotLayout(ItemSlotLayout* items, size_t n, float avail, float gap = 8.0f) {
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

// SocketDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct SocketDecoder {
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
        return size * 0.7f;
    }
    static float measure(const char* s, size_t n, float size) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(s);
        const uint8_t* e = p + n;
        float w = 0;
        while (p < e) w += advance(next(p, e), size);
        return w;
    }
};

// SpanDecoderEx: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct SpanDecoderEx {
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
        if (cp < 0x80) return size * 0.55f;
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

// ReplicaSinkShared: ring of formatted log records; oldest overwritten when full.
class ReplicaSinkShared {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 1024];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 1024 ? head_ : 1024; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// PacketTableDense: reflected CRC table for polynomial 0x07F9B45D.
static const uint32_t kPacketTableDense[256] = {
    0x00000000u, 0x05D4DB7Fu, 0x045ADE45u, 0x018E053Au, 0x0746D431u, 0x02920F4Eu,
    0x031C0A74u, 0x06C8D10Bu, 0x017EC0D9u, 0x04AA1BA6u, 0x05241E9Cu, 0x00F0C5E3u,
    0x063814E8u, 0x03ECCF97u, 0x0262CAADu, 0x07B611D2u, 0x02FD81B2u, 0x07295ACDu,
    0x06A75FF7u, 0x03738488u, 0x05BB5583u, 0x006F8EFCu, 0x01E18BC6u, 0x043550B9u,
    0x0383416Bu, 0x06579A14u, 0x07D99F2Eu, 0x020D4451u, 0x04C5955Au, 0x01114E25u,
    0x009F4B1Fu, 0x054B9060u, 0x05FB0364u, 0x002FD81Bu, 0x01A1DD21u, 0x0475065Eu,
    0x02BDD755u, 0x07690C2Au, 0x06E70910u, 0x0333D26Fu, 0x0485C3BDu, 0x015118C2u,
    0x00DF1DF8u, 0x050BC687u, 0x03C3178Cu, 0x0617CCF3u, 0x0799C9C9u, 0x024D12B6u,
    0x070682D6u, 0x02D259A9u, 0x035C5C93u, 0x068887ECu, 0x004056E7u, 0x05948D98u,
    0x041A88A2u, 0x01CE53DDu, 0x0678420Fu, 0x03AC9970u, 0x02229C4Au, 0x07F64735u,
    0x013E963Eu, 0x04EA4D41u, 0x0564487Bu, 0x00B09304u, 0x04056E73u, 0x01D1B50Cu,
    0x005FB036u, 0x058B6B49u, 0x0343BA42u, 0x0697613Du, 0x07196407u, 0x02CDBF78u,
    0x057BAEAAu, 0x00AF75D5u, 0x012170EFu, 0x04F5AB90u, 0x023D7A9Bu, 0x07E9A1E4u,
    0x0667A4DEu, 0x03B37FA1u, 0x06F8EFC1u, 0x032C34BEu, 0x02A23184u, 0x0776EAFBu,
    0x01BE3BF0u, 0x046AE08Fu, 0x05E4E5B5u, 0x00303ECAu, 0x07862F18u, 0x0252F467u,
    0x03DCF15Du, 0x06082A22u, 0x00C0FB29u, 0x05142056u, 0x049A256Cu, 0x014EFE13u,
    0x01FE6D17u, 0x042AB668u, 0x05A4B352u, 0x0070682Du, 0x06B8B926u, 0x036C6259u,
    0x02E26763u, 0x0736BC1Cu, 0x0080ADCEu, 0x055476B1u, 0x04DA738Bu, 0x010EA8F4u,
    0x07C679FFu, 0x0212A280u, 0x039CA7BAu, 0x06487CC5u, 0x0303ECA5u, 0x06D737DAu,
    0x075932E0u, 0x028DE99Fu, 0x04453894u, 0x0191E3EBu, 0x001FE6D1u, 0x05CB3DAEu,
    0x027D2C7Cu, 0x07A9F703u, 0x0627F239u, 0x03F32946u, 0x053BF84Du, 0x00EF2332u,
    0x01612608u, 0x04B5FD77u, 0x07F9B45Du, 0x022D6F22u, 0x03A36A18u, 0x0677B167u,
    0x00BF606Cu, 0x056BBB13u, 0x04E5BE29u, 0x01316556u, 0x06877484u, 0x0353AFFBu,
    0x02DDAAC1u, 0x070971BEu, 0x01C1A0B5u, 0x04157BCAu, 0x059B7EF0u, 0x004FA58Fu,
    0x050435EFu, 0x00D0EE90u, 0x015EEBAAu, 0x048A30D5u, 0x0242E1DEu, 0x07963AA1u,
    0x06183F9Bu, 0x03CCE4E4u, 0x047AF536u, 0x01AE2E49u, 0x00202B73u, 0x05F4F00Cu,
    0x033C2107u, 0x06E8FA78u, 0x0766FF42u, 0x02B2243Du, 0x0202B739u, 0x07D66C46u,
    0x0658697Cu, 0x038CB203u, 0x05446308u, 0x0090B877u, 0x011EBD4Du, 0x04CA6632u,
    0x037C77E0u, 0x06A8AC9Fu, 0x0726A9A5u, 0x02F272DAu, 0x043AA3D1u, 0x01EE78AEu,
    0x00607D94u, 0x05B4A6EBu, 0x00FF368Bu, 0x052BEDF4u, 0x04A5E8CEu, 0x017133B1u,
    0x07B9E2BAu, 0x026D39C5u, 0x03E33CFFu, 0x0637E780u, 0x0181F652u, 0x04552D2Du,
    0x05DB2817u, 0x000FF368u, 0x06C72263u, 0x0313F91Cu, 0x029DFC26u, 0x07492759u,
    0x03FCDA2Eu, 0x06280151u, 0x07A6046Bu, 0x0272DF14u, 0x04BA0E1Fu, 0x016ED560u,
    0x00E0D05Au, 0x05340B25u, 0x02821AF7u, 0x0756C188u, 0x06D8C4B2u, 0x030C1FCDu,
    0x05C4CEC6u, 0x001015B9u, 0x019E1083u, 0x044ACBFCu, 0x01015B9Cu, 0x04D580E3u,
    0x055B85D9u, 0x008F5EA6u, 0x06478FADu, 0x039354D2u, 0x021D51E8u, 0x07C98A97u,
    0x007F9B45u, 0x05AB403Au, 0x04254500u, 0x01F19E7Fu, 0x07394F74u, 0x02ED940Bu,
    0x03639131u, 0x06B74A4Eu, 0x0607D94Au, 0x03D30235u, 0x025D070Fu, 0x0789DC70u,
    0x01410D7Bu, 0x0495D604u, 0x051BD33Eu, 0x00CF0841u, 0x07791993u, 0x02ADC2ECu,
    0x0323C7D6u, 0x06F71CA9u, 0x003FCDA2u, 0x05EB16DDu, 0x046513E7u, 0x01B1C898u,
    0x04FA58F8u, 0x012E8387u, 0x00A086BDu, 0x05745DC2u, 0x03BC8CC9u, 0x066857B6u,
    0x07E6528Cu, 0x023289F3u, 0x05849821u, 0x0050435Eu, 0x01DE4664u, 0x040A9D1Bu,
    0x02C24C10u, 0x0716976Fu, 0x06989255u, 0x034C492Au,
};
inline uint32_t crcPacketTableDense(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPacketTableDense[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// NodeSinkLinear: ring of formatted log records; oldest overwritten when full.
class NodeSinkLinear {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 1024];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 1024 ? head_ : 1024; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// BatchDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct BatchDecoder {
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
        if (cp < 0x80) return size * 0.55f;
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

// FrameDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct FrameDecoder {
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
        if (cp < 0x80) return size * 0.55f;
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

enum class EpochKind : uint16_t {
    OneShot = 0,
    Authoritative = 1,
    Dynamic = 2,
    Ready = 3,
    Pending = 16,
    Looping = 10,
    Awake = 6,
    Unreliable = 7,
    Staged = 8,
    Corrected = 36,
    Unique = 40,
    Culled = 22,
    Interpolated = 48,
    Sequenced = 13,
    Streaming = 14,
    Ordered = 60,
    Faded = 32,
    Static = 68,
    Draining = 18,
    Open = 19,
    Kinematic = 80,
    Closed = 42,
    Clean = 23,
    Queued = 24,
    Duplicate = 96,
    Sensor = 100,
    Lost = 104,
    Reliable = 27,
    Visible = 28,
    Acked = 29,
    Shared = 30,
    Evicted = 31,
    Resolved = 33,
    Muted = 132,
    Sleeping = 34,
    Trigger = 70,
    Predicted = 144,
    Resident = 74,
    Stalled = 76,
    Occluded = 39
};
inline const char* toString(EpochKind v) {
    switch (v) {
        case EpochKind::OneShot: return "OneShot";
        case EpochKind::Authoritative: return "Authoritative";
        case EpochKind::Dynamic: return "Dynamic";
        case EpochKind::Ready: return "Ready";
        case EpochKind::Pending: return "Pending";
        case EpochKind::Looping: return "Looping";
        case EpochKind::Awake: return "Awake";
        case EpochKind::Unreliable: return "Unreliable";
        case EpochKind::Staged: return "Staged";
        case EpochKind::Corrected: return "Corrected";
        case EpochKind::Unique: return "Unique";
        case EpochKind::Culled: return "Culled";
        case EpochKind::Interpolated: return "Interpolated";
        case EpochKind::Sequenced: return "Sequenced";
        case EpochKind::Streaming: return "Streaming";
        case EpochKind::Ordered: return "Ordered";
        case EpochKind::Faded: return "Faded";
        case EpochKind::Static: return "Static";
        case EpochKind::Draining: return "Draining";
        case EpochKind::Open: return "Open";
        case EpochKind::Kinematic: return "Kinematic";
        case EpochKind::Closed: return "Closed";
        case EpochKind::Clean: return "Clean";
        case EpochKind::Queued: return "Queued";
        case EpochKind::Duplicate: return "Duplicate";
        case EpochKind::Sensor: return "Sensor";
        case EpochKind::Lost: return "Lost";
        case EpochKind::Reliable: return "Reliable";
        case EpochKind::Visible: return "Visible";
        case EpochKind::Acked: return "Acked";
        case EpochKind::Shared: return "Shared";
        case EpochKind::Evicted: return "Evicted";
        case EpochKind::Resolved: return "Resolved";
        case EpochKind::Muted: return "Muted";
        case EpochKind::Sleeping: return "Sleeping";
        case EpochKind::Trigger: return "Trigger";
        case EpochKind::Predicted: return "Predicted";
        case EpochKind::Resident: return "Resident";
        case EpochKind::Stalled: return "Stalled";
        case EpochKind::Occluded: return "Occluded";
    }
    return "?";
}

// LaneDecoderEx: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct LaneDecoderEx {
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
        if (cp < 0x80) return size * 0.55f;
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

// NodeSink: ring of formatted log records; oldest overwritten when full.
class NodeSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 512];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 512 ? head_ : 512; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// AnchorVecMt: 3-component vector helpers.
struct AnchorVecMt { float x, y, z; };
inline AnchorVecMt operator+(AnchorVecMt a, AnchorVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline AnchorVecMt operator-(AnchorVecMt a, AnchorVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline AnchorVecMt operator*(AnchorVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(AnchorVecMt a, AnchorVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline AnchorVecMt cross(AnchorVecMt a, AnchorVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(AnchorVecMt a) { return std::sqrt(dot(a, a)); }
inline AnchorVecMt normalize(AnchorVecMt a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : AnchorVecMt{0, 0, 0}; }
inline AnchorVecMt lerp(AnchorVecMt a, AnchorVecMt b, float t) { return a + (b - a) * t; }

// ReplicaLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemReplicaLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveReplicaLayout(ItemReplicaLayout* items, size_t n, float avail, float gap = 2.0f) {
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
