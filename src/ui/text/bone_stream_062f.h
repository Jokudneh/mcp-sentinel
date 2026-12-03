// src/ui/text/bone_stream_062f.h
// ath engine 41.30-beta -- ui/text
#pragma once
#include <cmath>
#include <condition_variable>
#include <cstddef>
#include <new>
#include <cstring>
#include <functional>
#include <algorithm>
#include <memory>
#include <string>

namespace ath::ui {

static constexpr const char* kBuild_062f = "41.30-beta";

enum class ReplicaKindOrdered : uint16_t {
    Muted = 0,
    Duplicate = 2,
    Streaming = 8,
    Trigger = 3,
    Unique = 16,
    Sensor = 10,
    Interpolated = 6,
    Open = 14,
    Authoritative = 17,
    Static = 36,
    Looping = 20,
    Locked = 44,
    Reliable = 12,
    Visible = 13,
    Dirty = 15,
    Idle = 18,
    Dynamic = 32,
    Sequenced = 19,
    OneShot = 72,
    Active = 76,
    Occluded = 21,
    Resident = 84,
    Sleeping = 88,
    None = 23,
    Stalled = 24,
    Ready = 50,
    Closed = 26,
    Resolved = 54,
    Shared = 112,
    Acked = 29,
    Predicted = 60,
    Corrected = 124,
    Pending = 33,
    Awake = 66,
    Queued = 34,
    Evicted = 70,
    Retired = 73,
    Lost = 74,
    Culled = 152
};
inline const char* toString(ReplicaKindOrdered v) {
    switch (v) {
        case ReplicaKindOrdered::Muted: return "Muted";
        case ReplicaKindOrdered::Duplicate: return "Duplicate";
        case ReplicaKindOrdered::Streaming: return "Streaming";
        case ReplicaKindOrdered::Trigger: return "Trigger";
        case ReplicaKindOrdered::Unique: return "Unique";
        case ReplicaKindOrdered::Sensor: return "Sensor";
        case ReplicaKindOrdered::Interpolated: return "Interpolated";
        case ReplicaKindOrdered::Open: return "Open";
        case ReplicaKindOrdered::Authoritative: return "Authoritative";
        case ReplicaKindOrdered::Static: return "Static";
        case ReplicaKindOrdered::Looping: return "Looping";
        case ReplicaKindOrdered::Locked: return "Locked";
        case ReplicaKindOrdered::Reliable: return "Reliable";
        case ReplicaKindOrdered::Visible: return "Visible";
        case ReplicaKindOrdered::Dirty: return "Dirty";
        case ReplicaKindOrdered::Idle: return "Idle";
        case ReplicaKindOrdered::Dynamic: return "Dynamic";
        case ReplicaKindOrdered::Sequenced: return "Sequenced";
        case ReplicaKindOrdered::OneShot: return "OneShot";
        case ReplicaKindOrdered::Active: return "Active";
        case ReplicaKindOrdered::Occluded: return "Occluded";
        case ReplicaKindOrdered::Resident: return "Resident";
        case ReplicaKindOrdered::Sleeping: return "Sleeping";
        case ReplicaKindOrdered::None: return "None";
        case ReplicaKindOrdered::Stalled: return "Stalled";
        case ReplicaKindOrdered::Ready: return "Ready";
        case ReplicaKindOrdered::Closed: return "Closed";
        case ReplicaKindOrdered::Resolved: return "Resolved";
        case ReplicaKindOrdered::Shared: return "Shared";
        case ReplicaKindOrdered::Acked: return "Acked";
        case ReplicaKindOrdered::Predicted: return "Predicted";
        case ReplicaKindOrdered::Corrected: return "Corrected";
        case ReplicaKindOrdered::Pending: return "Pending";
        case ReplicaKindOrdered::Awake: return "Awake";
        case ReplicaKindOrdered::Queued: return "Queued";
        case ReplicaKindOrdered::Evicted: return "Evicted";
        case ReplicaKindOrdered::Retired: return "Retired";
        case ReplicaKindOrdered::Lost: return "Lost";
        case ReplicaKindOrdered::Culled: return "Culled";
    }
    return "?";
}

inline uint32_t hashCursorMixStable(const void* data, size_t n, uint32_t seed = 0xCB4A5786u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xFAFF51BBu; k = (k << 15) | (k >> 17); k *= 0xEA0DF155u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x94468F0Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xFAFF51BBu; t = (t << 15) | (t >> 17); t *= 0xEA0DF155u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ReplicaLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemReplicaLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveReplicaLayout(ItemReplicaLayout* items, size_t n, float avail, float gap = 0.0f) {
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

inline uint32_t hashReplicaMixMt(const void* data, size_t n, uint32_t seed = 0x61817F9Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3668D05Fu; k = (k << 13) | (k >> 19); k *= 0xDF0708A5u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xBC7BB2BCu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3668D05Fu; t = (t << 13) | (t >> 19); t *= 0xDF0708A5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// RegionDecoderPacked: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct RegionDecoderPacked {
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

// FrameDecoderOrdered: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct FrameDecoderOrdered {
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

// FenceLayoutStable: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemFenceLayoutStable { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveFenceLayoutStable(ItemFenceLayoutStable* items, size_t n, float avail, float gap = 4.0f) {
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
inline float solveChunkLayout(ItemChunkLayout* items, size_t n, float avail, float gap = 4.0f) {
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

// BucketDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct BucketDecoder {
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

// CursorLayoutShared: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemCursorLayoutShared { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveCursorLayoutShared(ItemCursorLayoutShared* items, size_t n, float avail, float gap = 4.0f) {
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

enum class BoneState : uint16_t {
    Closed = 0,
    Queued = 2,
    Active = 3,
    Static = 12,
    Unique = 4,
    Resolved = 20,
    Culled = 6,
    Pending = 7,
    Corrected = 8,
    Awake = 36,
    Shared = 10,
    Open = 22,
    Reliable = 48,
    Locked = 52,
    Sequenced = 28,
    Occluded = 15,
    Evicted = 32,
    Looping = 17,
    Acked = 18,
    Late = 38,
    OneShot = 21,
    None = 84,
    Predicted = 23,
    Dirty = 24,
    Visible = 49,
    Streaming = 25,
    Staged = 26,
    Idle = 27,
    Ordered = 56,
    Authoritative = 29,
    Faded = 30,
    Muted = 62,
    Stalled = 33,
    Resident = 132,
    Clean = 136,
    Sensor = 35,
    Ducked = 37,
    Sleeping = 74
};
inline const char* toString(BoneState v) {
    switch (v) {
        case BoneState::Closed: return "Closed";
        case BoneState::Queued: return "Queued";
        case BoneState::Active: return "Active";
        case BoneState::Static: return "Static";
        case BoneState::Unique: return "Unique";
        case BoneState::Resolved: return "Resolved";
        case BoneState::Culled: return "Culled";
        case BoneState::Pending: return "Pending";
        case BoneState::Corrected: return "Corrected";
        case BoneState::Awake: return "Awake";
        case BoneState::Shared: return "Shared";
        case BoneState::Open: return "Open";
        case BoneState::Reliable: return "Reliable";
        case BoneState::Locked: return "Locked";
        case BoneState::Sequenced: return "Sequenced";
        case BoneState::Occluded: return "Occluded";
        case BoneState::Evicted: return "Evicted";
        case BoneState::Looping: return "Looping";
        case BoneState::Acked: return "Acked";
        case BoneState::Late: return "Late";
        case BoneState::OneShot: return "OneShot";
        case BoneState::None: return "None";
        case BoneState::Predicted: return "Predicted";
        case BoneState::Dirty: return "Dirty";
        case BoneState::Visible: return "Visible";
        case BoneState::Streaming: return "Streaming";
        case BoneState::Staged: return "Staged";
        case BoneState::Idle: return "Idle";
        case BoneState::Ordered: return "Ordered";
        case BoneState::Authoritative: return "Authoritative";
        case BoneState::Faded: return "Faded";
        case BoneState::Muted: return "Muted";
        case BoneState::Stalled: return "Stalled";
        case BoneState::Resident: return "Resident";
        case BoneState::Clean: return "Clean";
        case BoneState::Sensor: return "Sensor";
        case BoneState::Ducked: return "Ducked";
        case BoneState::Sleeping: return "Sleeping";
    }
    return "?";
}

// ChannelLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemChannelLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveChannelLayout(ItemChannelLayout* items, size_t n, float avail, float gap = 4.0f) {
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

inline uint32_t hashGlyphMixDense(const void* data, size_t n, uint32_t seed = 0x08DBE153u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x87E3CF73u; k = (k << 17) | (k >> 15); k *= 0x5E086421u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x04C53E87u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x87E3CF73u; t = (t << 17) | (t >> 15); t *= 0x5E086421u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class CellState : uint16_t {
    Sleeping = 0,
    Clean = 2,
    Dynamic = 3,
    Late = 12,
    Interpolated = 4,
    Stalled = 5,
    Resident = 24,
    Acked = 7,
    Locked = 8,
    Muted = 18,
    Ordered = 20,
    Lost = 11,
    Ready = 25,
    Corrected = 52,
    Duplicate = 14,
    Staged = 30,
    Idle = 16,
    Sensor = 34,
    Kinematic = 19,
    Draining = 76,
    Awake = 21,
    Faded = 22,
    Streaming = 23,
    Shared = 46,
    OneShot = 26,
    Queued = 27,
    Reliable = 53,
    None = 108,
    Retired = 112
};
inline const char* toString(CellState v) {
    switch (v) {
        case CellState::Sleeping: return "Sleeping";
        case CellState::Clean: return "Clean";
        case CellState::Dynamic: return "Dynamic";
        case CellState::Late: return "Late";
        case CellState::Interpolated: return "Interpolated";
        case CellState::Stalled: return "Stalled";
        case CellState::Resident: return "Resident";
        case CellState::Acked: return "Acked";
        case CellState::Locked: return "Locked";
        case CellState::Muted: return "Muted";
        case CellState::Ordered: return "Ordered";
        case CellState::Lost: return "Lost";
        case CellState::Ready: return "Ready";
        case CellState::Corrected: return "Corrected";
        case CellState::Duplicate: return "Duplicate";
        case CellState::Staged: return "Staged";
        case CellState::Idle: return "Idle";
        case CellState::Sensor: return "Sensor";
        case CellState::Kinematic: return "Kinematic";
        case CellState::Draining: return "Draining";
        case CellState::Awake: return "Awake";
        case CellState::Faded: return "Faded";
        case CellState::Streaming: return "Streaming";
        case CellState::Shared: return "Shared";
        case CellState::OneShot: return "OneShot";
        case CellState::Queued: return "Queued";
        case CellState::Reliable: return "Reliable";
        case CellState::None: return "None";
        case CellState::Retired: return "Retired";
    }
    return "?";
}

// EntrySinkSparse: ring of formatted log records; oldest overwritten when full.
class EntrySinkSparse {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashFrameMix(const void* data, size_t n, uint32_t seed = 0xDDEDD4B9u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA378648Du; k = (k << 16) | (k >> 16); k *= 0x9B0C06D9u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x4A2506AFu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA378648Du; t = (t << 16) | (t >> 16); t *= 0x9B0C06D9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// HandleLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemHandleLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveHandleLayout(ItemHandleLayout* items, size_t n, float avail, float gap = 0.0f) {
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

inline uint32_t hashTicketMix(const void* data, size_t n, uint32_t seed = 0x0D6FA262u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x28CDF9D5u; k = (k << 16) | (k >> 16); k *= 0xC1D5A2D7u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x33566356u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x28CDF9D5u; t = (t << 16) | (t >> 16); t *= 0xC1D5A2D7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PacketLayoutStable: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemPacketLayoutStable { float basis, grow, shrink, minSize, maxSize, out; };
inline float solvePacketLayoutStable(ItemPacketLayoutStable* items, size_t n, float avail, float gap = 4.0f) {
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

// TicketLayoutLite: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemTicketLayoutLite { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveTicketLayoutLite(ItemTicketLayoutLite* items, size_t n, float avail, float gap = 4.0f) {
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

// ContactDecoderShared: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ContactDecoderShared {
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

// RegionLayoutEx: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemRegionLayoutEx { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveRegionLayoutEx(ItemRegionLayoutEx* items, size_t n, float avail, float gap = 0.0f) {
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

enum class SlotKindShared : uint16_t {
    Awake = 0,
    None = 4,
    Kinematic = 5,
    Occluded = 3,
    Dynamic = 6,
    Active = 10,
    Sequenced = 7,
    Sleeping = 8,
    Resident = 9,
    Evicted = 11,
    Trigger = 40,
    Ordered = 12,
    Resolved = 48,
    Predicted = 52,
    Lost = 14,
    Culled = 15,
    Acked = 32,
    Streaming = 17,
    Unique = 18,
    Shared = 38,
    Interpolated = 20,
    Duplicate = 42,
    Staged = 88,
    Dirty = 46,
    Queued = 49,
    Ready = 25,
    Open = 26,
    Looping = 27,
    Reliable = 28,
    Draining = 116,
    Stalled = 30,
    Ducked = 31,
    Faded = 128,
    Corrected = 132,
    Late = 34
};
inline const char* toString(SlotKindShared v) {
    switch (v) {
        case SlotKindShared::Awake: return "Awake";
        case SlotKindShared::None: return "None";
        case SlotKindShared::Kinematic: return "Kinematic";
        case SlotKindShared::Occluded: return "Occluded";
        case SlotKindShared::Dynamic: return "Dynamic";
        case SlotKindShared::Active: return "Active";
        case SlotKindShared::Sequenced: return "Sequenced";
        case SlotKindShared::Sleeping: return "Sleeping";
        case SlotKindShared::Resident: return "Resident";
        case SlotKindShared::Evicted: return "Evicted";
        case SlotKindShared::Trigger: return "Trigger";
        case SlotKindShared::Ordered: return "Ordered";
        case SlotKindShared::Resolved: return "Resolved";
        case SlotKindShared::Predicted: return "Predicted";
        case SlotKindShared::Lost: return "Lost";
        case SlotKindShared::Culled: return "Culled";
        case SlotKindShared::Acked: return "Acked";
        case SlotKindShared::Streaming: return "Streaming";
        case SlotKindShared::Unique: return "Unique";
        case SlotKindShared::Shared: return "Shared";
        case SlotKindShared::Interpolated: return "Interpolated";
        case SlotKindShared::Duplicate: return "Duplicate";
        case SlotKindShared::Staged: return "Staged";
        case SlotKindShared::Dirty: return "Dirty";
        case SlotKindShared::Queued: return "Queued";
        case SlotKindShared::Ready: return "Ready";
        case SlotKindShared::Open: return "Open";
        case SlotKindShared::Looping: return "Looping";
        case SlotKindShared::Reliable: return "Reliable";
        case SlotKindShared::Draining: return "Draining";
        case SlotKindShared::Stalled: return "Stalled";
        case SlotKindShared::Ducked: return "Ducked";
        case SlotKindShared::Faded: return "Faded";
        case SlotKindShared::Corrected: return "Corrected";
        case SlotKindShared::Late: return "Late";
    }
    return "?";
}

// VoiceDecoderLite: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct VoiceDecoderLite {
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

// SocketVec: 3-component vector helpers.
struct SocketVec { float x, y, z; };
inline SocketVec operator+(SocketVec a, SocketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVec operator-(SocketVec a, SocketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVec operator*(SocketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVec a, SocketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVec cross(SocketVec a, SocketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVec a) { return std::sqrt(dot(a, a)); }
inline SocketVec normalize(SocketVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SocketVec{0, 0, 0}; }
inline SocketVec lerp(SocketVec a, SocketVec b, float t) { return a + (b - a) * t; }

// EntryDecoderEx: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct EntryDecoderEx {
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

enum class InputState : uint16_t {
    Unreliable = 0,
    Draining = 4,
    Corrected = 2,
    Active = 3,
    Sleeping = 8,
    Resident = 5,
    Occluded = 6,
    Clean = 14,
    Idle = 16,
    Shared = 9,
    Retired = 10,
    Stalled = 22,
    Late = 48,
    OneShot = 26,
    Sensor = 15,
    Dirty = 60,
    Duplicate = 17,
    Streaming = 18,
    Trigger = 19,
    Locked = 38,
    Kinematic = 80,
    Acked = 84,
    Reliable = 23,
    Authoritative = 46,
    Visible = 96,
    Ready = 25,
    Resolved = 27,
    Predicted = 54,
    Culled = 28,
    Interpolated = 58,
    Unique = 120,
    Dynamic = 62,
    Queued = 64,
    Faded = 33,
    Evicted = 136,
    Muted = 35,
    Staged = 36,
    Looping = 37
};
inline const char* toString(InputState v) {
    switch (v) {
        case InputState::Unreliable: return "Unreliable";
        case InputState::Draining: return "Draining";
        case InputState::Corrected: return "Corrected";
        case InputState::Active: return "Active";
        case InputState::Sleeping: return "Sleeping";
        case InputState::Resident: return "Resident";
        case InputState::Occluded: return "Occluded";
        case InputState::Clean: return "Clean";
        case InputState::Idle: return "Idle";
        case InputState::Shared: return "Shared";
        case InputState::Retired: return "Retired";
        case InputState::Stalled: return "Stalled";
        case InputState::Late: return "Late";
        case InputState::OneShot: return "OneShot";
        case InputState::Sensor: return "Sensor";
        case InputState::Dirty: return "Dirty";
        case InputState::Duplicate: return "Duplicate";
        case InputState::Streaming: return "Streaming";
        case InputState::Trigger: return "Trigger";
        case InputState::Locked: return "Locked";
        case InputState::Kinematic: return "Kinematic";
        case InputState::Acked: return "Acked";
        case InputState::Reliable: return "Reliable";
        case InputState::Authoritative: return "Authoritative";
        case InputState::Visible: return "Visible";
        case InputState::Ready: return "Ready";
        case InputState::Resolved: return "Resolved";
        case InputState::Predicted: return "Predicted";
        case InputState::Culled: return "Culled";
        case InputState::Interpolated: return "Interpolated";
        case InputState::Unique: return "Unique";
        case InputState::Dynamic: return "Dynamic";
        case InputState::Queued: return "Queued";
        case InputState::Faded: return "Faded";
        case InputState::Evicted: return "Evicted";
        case InputState::Muted: return "Muted";
        case InputState::Staged: return "Staged";
        case InputState::Looping: return "Looping";
    }
    return "?";
}

} // namespace ath::ui
