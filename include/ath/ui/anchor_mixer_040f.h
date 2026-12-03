// include/ath/ui/anchor_mixer_040f.h
// ath engine 41.30-beta -- ui/ui
#pragma once
#include <condition_variable>
#include <string>
#include <new>
#include <functional>
#include <algorithm>
#include <array>
#include "ath/render/batch_allocator_0b44.h"
#include "ath/audio/batch_table_04b5.h"

namespace ath::ui {

static constexpr const char* kBuild_040f = "41.30-beta";

// RegionLayoutOrdered: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemRegionLayoutOrdered { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveRegionLayoutOrdered(ItemRegionLayoutOrdered* items, size_t n, float avail, float gap = 4.0f) {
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

// EntryLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemEntryLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveEntryLayout(ItemEntryLayout* items, size_t n, float avail, float gap = 8.0f) {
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

// FenceLayoutLite: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemFenceLayoutLite { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveFenceLayoutLite(ItemFenceLayoutLite* items, size_t n, float avail, float gap = 0.0f) {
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

// LayerDecoderOrdered: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct LayerDecoderOrdered {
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

// ReplicaDecoderLinear: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ReplicaDecoderLinear {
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

// SlotVec: 3-component vector helpers.
struct SlotVec { float x, y, z; };
inline SlotVec operator+(SlotVec a, SlotVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SlotVec operator-(SlotVec a, SlotVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SlotVec operator*(SlotVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SlotVec a, SlotVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SlotVec cross(SlotVec a, SlotVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SlotVec a) { return std::sqrt(dot(a, a)); }
inline SlotVec normalize(SlotVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SlotVec{0, 0, 0}; }
inline SlotVec lerp(SlotVec a, SlotVec b, float t) { return a + (b - a) * t; }

// ProbeLayoutLinear: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemProbeLayoutLinear { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveProbeLayoutLinear(ItemProbeLayoutLinear* items, size_t n, float avail, float gap = 2.0f) {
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

// LaneDecoderShared: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct LaneDecoderShared {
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

// LaneDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct LaneDecoder {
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

// NodeSinkStable: ring of formatted log records; oldest overwritten when full.
class NodeSinkStable {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 256];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 256 ? head_ : 256; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[256];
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
        if (cp < 0x80) return size * 0.5f;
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

// FrameSink: ring of formatted log records; oldest overwritten when full.
class FrameSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class PacketKind : uint16_t {
    Resident = 0,
    Interpolated = 1,
    Looping = 2,
    Locked = 3,
    Ready = 4,
    Authoritative = 5,
    Evicted = 6,
    Streaming = 7,
    Sequenced = 8,
    Sleeping = 9,
    Draining = 10,
    Occluded = 11
};
inline const char* toString(PacketKind v) {
    switch (v) {
        case PacketKind::Resident: return "Resident";
        case PacketKind::Interpolated: return "Interpolated";
        case PacketKind::Looping: return "Looping";
        case PacketKind::Locked: return "Locked";
        case PacketKind::Ready: return "Ready";
        case PacketKind::Authoritative: return "Authoritative";
        case PacketKind::Evicted: return "Evicted";
        case PacketKind::Streaming: return "Streaming";
        case PacketKind::Sequenced: return "Sequenced";
        case PacketKind::Sleeping: return "Sleeping";
        case PacketKind::Draining: return "Draining";
        case PacketKind::Occluded: return "Occluded";
    }
    return "?";
}

// BucketLayoutShared: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBucketLayoutShared { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBucketLayoutShared(ItemBucketLayoutShared* items, size_t n, float avail, float gap = 2.0f) {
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

enum class ShardKindStable : uint16_t {
    Visible = 0,
    None = 2,
    Shared = 3,
    Acked = 12,
    Resident = 4,
    Ordered = 5,
    Idle = 6,
    Kinematic = 28,
    Retired = 32,
    Lost = 9,
    Closed = 10,
    Resolved = 44,
    Authoritative = 48,
    Dynamic = 26,
    Active = 56,
    Muted = 15,
    Dirty = 33,
    Occluded = 17,
    Static = 18,
    Duplicate = 76,
    OneShot = 40,
    Predicted = 21,
    Unique = 22,
    Clean = 23,
    Unreliable = 24,
    Awake = 50,
    Reliable = 27,
    Sensor = 29,
    Sleeping = 112,
    Trigger = 30,
    Ready = 120,
    Pending = 31,
    Queued = 34,
    Streaming = 35,
    Staged = 136,
    Draining = 70
};
inline const char* toString(ShardKindStable v) {
    switch (v) {
        case ShardKindStable::Visible: return "Visible";
        case ShardKindStable::None: return "None";
        case ShardKindStable::Shared: return "Shared";
        case ShardKindStable::Acked: return "Acked";
        case ShardKindStable::Resident: return "Resident";
        case ShardKindStable::Ordered: return "Ordered";
        case ShardKindStable::Idle: return "Idle";
        case ShardKindStable::Kinematic: return "Kinematic";
        case ShardKindStable::Retired: return "Retired";
        case ShardKindStable::Lost: return "Lost";
        case ShardKindStable::Closed: return "Closed";
        case ShardKindStable::Resolved: return "Resolved";
        case ShardKindStable::Authoritative: return "Authoritative";
        case ShardKindStable::Dynamic: return "Dynamic";
        case ShardKindStable::Active: return "Active";
        case ShardKindStable::Muted: return "Muted";
        case ShardKindStable::Dirty: return "Dirty";
        case ShardKindStable::Occluded: return "Occluded";
        case ShardKindStable::Static: return "Static";
        case ShardKindStable::Duplicate: return "Duplicate";
        case ShardKindStable::OneShot: return "OneShot";
        case ShardKindStable::Predicted: return "Predicted";
        case ShardKindStable::Unique: return "Unique";
        case ShardKindStable::Clean: return "Clean";
        case ShardKindStable::Unreliable: return "Unreliable";
        case ShardKindStable::Awake: return "Awake";
        case ShardKindStable::Reliable: return "Reliable";
        case ShardKindStable::Sensor: return "Sensor";
        case ShardKindStable::Sleeping: return "Sleeping";
        case ShardKindStable::Trigger: return "Trigger";
        case ShardKindStable::Ready: return "Ready";
        case ShardKindStable::Pending: return "Pending";
        case ShardKindStable::Queued: return "Queued";
        case ShardKindStable::Streaming: return "Streaming";
        case ShardKindStable::Staged: return "Staged";
        case ShardKindStable::Draining: return "Draining";
    }
    return "?";
}

// ReplicaLayoutFast: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemReplicaLayoutFast { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveReplicaLayoutFast(ItemReplicaLayoutFast* items, size_t n, float avail, float gap = 0.0f) {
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

// ChunkLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemChunkLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveChunkLayout(ItemChunkLayout* items, size_t n, float avail, float gap = 8.0f) {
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

// TicketLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemTicketLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveTicketLayout(ItemTicketLayout* items, size_t n, float avail, float gap = 8.0f) {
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

// NodeVec: 3-component vector helpers.
struct NodeVec { float x, y, z; };
inline NodeVec operator+(NodeVec a, NodeVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline NodeVec operator-(NodeVec a, NodeVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline NodeVec operator*(NodeVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(NodeVec a, NodeVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline NodeVec cross(NodeVec a, NodeVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(NodeVec a) { return std::sqrt(dot(a, a)); }
inline NodeVec normalize(NodeVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : NodeVec{0, 0, 0}; }
inline NodeVec lerp(NodeVec a, NodeVec b, float t) { return a + (b - a) * t; }

// ChannelTableEx: reflected CRC table for polynomial 0xA4D1A009.
static const uint32_t kChannelTableEx[256] = {
    0x00000000u, 0x8154BACBu, 0x4B0A3585u, 0xCA5E8F4Eu, 0x96146B0Au, 0x1740D1C1u,
    0xDD1E5E8Fu, 0x5C4AE444u, 0x658B9607u, 0xE4DF2CCCu, 0x2E81A382u, 0xAFD51949u,
    0xF39FFD0Du, 0x72CB47C6u, 0xB895C888u, 0x39C17243u, 0xCB172C0Eu, 0x4A4396C5u,
    0x801D198Bu, 0x0149A340u, 0x5D034704u, 0xDC57FDCFu, 0x16097281u, 0x975DC84Au,
    0xAE9CBA09u, 0x2FC800C2u, 0xE5968F8Cu, 0x64C23547u, 0x3888D103u, 0xB9DC6BC8u,
    0x7382E486u, 0xF2D65E4Du, 0xDF8D180Fu, 0x5ED9A2C4u, 0x94872D8Au, 0x15D39741u,
    0x49997305u, 0xC8CDC9CEu, 0x02934680u, 0x83C7FC4Bu, 0xBA068E08u, 0x3B5234C3u,
    0xF10CBB8Du, 0x70580146u, 0x2C12E502u, 0xAD465FC9u, 0x6718D087u, 0xE64C6A4Cu,
    0x149A3401u, 0x95CE8ECAu, 0x5F900184u, 0xDEC4BB4Fu, 0x828E5F0Bu, 0x03DAE5C0u,
    0xC9846A8Eu, 0x48D0D045u, 0x7111A206u, 0xF04518CDu, 0x3A1B9783u, 0xBB4F2D48u,
    0xE705C90Cu, 0x665173C7u, 0xAC0FFC89u, 0x2D5B4642u, 0xF6B9700Du, 0x77EDCAC6u,
    0xBDB34588u, 0x3CE7FF43u, 0x60AD1B07u, 0xE1F9A1CCu, 0x2BA72E82u, 0xAAF39449u,
    0x9332E60Au, 0x12665CC1u, 0xD838D38Fu, 0x596C6944u, 0x05268D00u, 0x847237CBu,
    0x4E2CB885u, 0xCF78024Eu, 0x3DAE5C03u, 0xBCFAE6C8u, 0x76A46986u, 0xF7F0D34Du,
    0xABBA3709u, 0x2AEE8DC2u, 0xE0B0028Cu, 0x61E4B847u, 0x5825CA04u, 0xD97170CFu,
    0x132FFF81u, 0x927B454Au, 0xCE31A10Eu, 0x4F651BC5u, 0x853B948Bu, 0x046F2E40u,
    0x29346802u, 0xA860D2C9u, 0x623E5D87u, 0xE36AE74Cu, 0xBF200308u, 0x3E74B9C3u,
    0xF42A368Du, 0x757E8C46u, 0x4CBFFE05u, 0xCDEB44CEu, 0x07B5CB80u, 0x86E1714Bu,
    0xDAAB950Fu, 0x5BFF2FC4u, 0x91A1A08Au, 0x10F51A41u, 0xE223440Cu, 0x6377FEC7u,
    0xA9297189u, 0x287DCB42u, 0x74372F06u, 0xF56395CDu, 0x3F3D1A83u, 0xBE69A048u,
    0x87A8D20Bu, 0x06FC68C0u, 0xCCA2E78Eu, 0x4DF65D45u, 0x11BCB901u, 0x90E803CAu,
    0x5AB68C84u, 0xDBE2364Fu, 0xA4D1A009u, 0x25851AC2u, 0xEFDB958Cu, 0x6E8F2F47u,
    0x32C5CB03u, 0xB39171C8u, 0x79CFFE86u, 0xF89B444Du, 0xC15A360Eu, 0x400E8CC5u,
    0x8A50038Bu, 0x0B04B940u, 0x574E5D04u, 0xD61AE7CFu, 0x1C446881u, 0x9D10D24Au,
    0x6FC68C07u, 0xEE9236CCu, 0x24CCB982u, 0xA5980349u, 0xF9D2E70Du, 0x78865DC6u,
    0xB2D8D288u, 0x338C6843u, 0x0A4D1A00u, 0x8B19A0CBu, 0x41472F85u, 0xC013954Eu,
    0x9C59710Au, 0x1D0DCBC1u, 0xD753448Fu, 0x5607FE44u, 0x7B5CB806u, 0xFA0802CDu,
    0x30568D83u, 0xB1023748u, 0xED48D30Cu, 0x6C1C69C7u, 0xA642E689u, 0x27165C42u,
    0x1ED72E01u, 0x9F8394CAu, 0x55DD1B84u, 0xD489A14Fu, 0x88C3450Bu, 0x0997FFC0u,
    0xC3C9708Eu, 0x429DCA45u, 0xB04B9408u, 0x311F2EC3u, 0xFB41A18Du, 0x7A151B46u,
    0x265FFF02u, 0xA70B45C9u, 0x6D55CA87u, 0xEC01704Cu, 0xD5C0020Fu, 0x5494B8C4u,
    0x9ECA378Au, 0x1F9E8D41u, 0x43D46905u, 0xC280D3CEu, 0x08DE5C80u, 0x898AE64Bu,
    0x5268D004u, 0xD33C6ACFu, 0x1962E581u, 0x98365F4Au, 0xC47CBB0Eu, 0x452801C5u,
    0x8F768E8Bu, 0x0E223440u, 0x37E34603u, 0xB6B7FCC8u, 0x7CE97386u, 0xFDBDC94Du,
    0xA1F72D09u, 0x20A397C2u, 0xEAFD188Cu, 0x6BA9A247u, 0x997FFC0Au, 0x182B46C1u,
    0xD275C98Fu, 0x53217344u, 0x0F6B9700u, 0x8E3F2DCBu, 0x4461A285u, 0xC535184Eu,
    0xFCF46A0Du, 0x7DA0D0C6u, 0xB7FE5F88u, 0x36AAE543u, 0x6AE00107u, 0xEBB4BBCCu,
    0x21EA3482u, 0xA0BE8E49u, 0x8DE5C80Bu, 0x0CB172C0u, 0xC6EFFD8Eu, 0x47BB4745u,
    0x1BF1A301u, 0x9AA519CAu, 0x50FB9684u, 0xD1AF2C4Fu, 0xE86E5E0Cu, 0x693AE4C7u,
    0xA3646B89u, 0x2230D142u, 0x7E7A3506u, 0xFF2E8FCDu, 0x35700083u, 0xB424BA48u,
    0x46F2E405u, 0xC7A65ECEu, 0x0DF8D180u, 0x8CAC6B4Bu, 0xD0E68F0Fu, 0x51B235C4u,
    0x9BECBA8Au, 0x1AB80041u, 0x23797202u, 0xA22DC8C9u, 0x68734787u, 0xE927FD4Cu,
    0xB56D1908u, 0x3439A3C3u, 0xFE672C8Du, 0x7F339646u,
};
inline uint32_t crcChannelTableEx(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChannelTableEx[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// GlyphDecoderLocal: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct GlyphDecoderLocal {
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

// PixelLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemPixelLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solvePixelLayout(ItemPixelLayout* items, size_t n, float avail, float gap = 8.0f) {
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

enum class TicketState : uint16_t {
    Dynamic = 0,
    Acked = 1,
    Active = 4,
    OneShot = 3,
    Corrected = 16,
    Faded = 5,
    Ordered = 12,
    Authoritative = 7,
    Ready = 8,
    Dirty = 36,
    Muted = 40,
    None = 44,
    Lost = 13,
    Closed = 14,
    Resolved = 15,
    Unique = 60,
    Culled = 64,
    Idle = 68,
    Duplicate = 18,
    Clean = 19,
    Awake = 20,
    Draining = 42,
    Staged = 22,
    Ducked = 23,
    Shared = 48,
    Interpolated = 25,
    Sleeping = 104,
    Kinematic = 27
};
inline const char* toString(TicketState v) {
    switch (v) {
        case TicketState::Dynamic: return "Dynamic";
        case TicketState::Acked: return "Acked";
        case TicketState::Active: return "Active";
        case TicketState::OneShot: return "OneShot";
        case TicketState::Corrected: return "Corrected";
        case TicketState::Faded: return "Faded";
        case TicketState::Ordered: return "Ordered";
        case TicketState::Authoritative: return "Authoritative";
        case TicketState::Ready: return "Ready";
        case TicketState::Dirty: return "Dirty";
        case TicketState::Muted: return "Muted";
        case TicketState::None: return "None";
        case TicketState::Lost: return "Lost";
        case TicketState::Closed: return "Closed";
        case TicketState::Resolved: return "Resolved";
        case TicketState::Unique: return "Unique";
        case TicketState::Culled: return "Culled";
        case TicketState::Idle: return "Idle";
        case TicketState::Duplicate: return "Duplicate";
        case TicketState::Clean: return "Clean";
        case TicketState::Awake: return "Awake";
        case TicketState::Draining: return "Draining";
        case TicketState::Staged: return "Staged";
        case TicketState::Ducked: return "Ducked";
        case TicketState::Shared: return "Shared";
        case TicketState::Interpolated: return "Interpolated";
        case TicketState::Sleeping: return "Sleeping";
        case TicketState::Kinematic: return "Kinematic";
    }
    return "?";
}

enum class VoiceKindLite : uint16_t {
    Ordered = 0,
    Visible = 2,
    Locked = 3,
    Trigger = 12,
    Clean = 16,
    Unique = 10,
    Closed = 13,
    Sensor = 7,
    Queued = 32,
    Shared = 18,
    None = 11,
    Stalled = 14,
    Open = 24,
    Draining = 15,
    Sleeping = 17,
    Unreliable = 30,
    Predicted = 19,
    Ducked = 20,
    Resolved = 21,
    OneShot = 22
};
inline const char* toString(VoiceKindLite v) {
    switch (v) {
        case VoiceKindLite::Ordered: return "Ordered";
        case VoiceKindLite::Visible: return "Visible";
        case VoiceKindLite::Locked: return "Locked";
        case VoiceKindLite::Trigger: return "Trigger";
        case VoiceKindLite::Clean: return "Clean";
        case VoiceKindLite::Unique: return "Unique";
        case VoiceKindLite::Closed: return "Closed";
        case VoiceKindLite::Sensor: return "Sensor";
        case VoiceKindLite::Queued: return "Queued";
        case VoiceKindLite::Shared: return "Shared";
        case VoiceKindLite::None: return "None";
        case VoiceKindLite::Stalled: return "Stalled";
        case VoiceKindLite::Open: return "Open";
        case VoiceKindLite::Draining: return "Draining";
        case VoiceKindLite::Sleeping: return "Sleeping";
        case VoiceKindLite::Unreliable: return "Unreliable";
        case VoiceKindLite::Predicted: return "Predicted";
        case VoiceKindLite::Ducked: return "Ducked";
        case VoiceKindLite::Resolved: return "Resolved";
        case VoiceKindLite::OneShot: return "OneShot";
    }
    return "?";
}

// FrameDecoderSparse: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct FrameDecoderSparse {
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

// TileLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemTileLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveTileLayout(ItemTileLayout* items, size_t n, float avail, float gap = 0.0f) {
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

// ProbeSink: ring of formatted log records; oldest overwritten when full.
class ProbeSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 256];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 256 ? head_ : 256; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

} // namespace ath::ui
