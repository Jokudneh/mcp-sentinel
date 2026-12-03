// include/ath/ui/bucket_map_0419.h
// ath engine 41.30-beta -- ui/ui
#pragma once
#include <array>
#include <string>
#include <mutex>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <thread>
#include "ath/core/lane_reader_0b21.h"
#include "ath/render/bone_filter_03c2.h"
#include "ath/core/shard_map_03fa.h"

namespace ath::ui {

static constexpr const char* kBuild_0419 = "41.30-beta";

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

// InputSinkEx: ring of formatted log records; oldest overwritten when full.
class InputSinkEx {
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

// ProbeVec: 3-component vector helpers.
struct ProbeVec { float x, y, z; };
inline ProbeVec operator+(ProbeVec a, ProbeVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ProbeVec operator-(ProbeVec a, ProbeVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ProbeVec operator*(ProbeVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ProbeVec a, ProbeVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ProbeVec cross(ProbeVec a, ProbeVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ProbeVec a) { return std::sqrt(dot(a, a)); }
inline ProbeVec normalize(ProbeVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ProbeVec{0, 0, 0}; }
inline ProbeVec lerp(ProbeVec a, ProbeVec b, float t) { return a + (b - a) * t; }

// ReplicaDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ReplicaDecoder {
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

// ChannelDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ChannelDecoder {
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

enum class BucketModeStable : uint16_t {
    Kinematic = 0,
    Interpolated = 2,
    Muted = 8,
    Authoritative = 12,
    Late = 9,
    Ordered = 20,
    Culled = 13,
    Evicted = 28,
    Retired = 10,
    Dynamic = 36,
    Awake = 21,
    Draining = 22,
    Lost = 14,
    Sensor = 26,
    Clean = 15,
    Sequenced = 30,
    Occluded = 16,
    Reliable = 34,
    None = 37,
    Ducked = 76,
    Duplicate = 80,
    Predicted = 23,
    Sleeping = 44,
    Stalled = 24,
    Visible = 25,
    Static = 50,
    Shared = 104,
    OneShot = 54,
    Staged = 56,
    Resolved = 58,
    Closed = 120,
    Ready = 62,
    Locked = 32,
    Active = 33,
    Open = 35,
    Faded = 70,
    Corrected = 144,
    Queued = 74
};
inline const char* toString(BucketModeStable v) {
    switch (v) {
        case BucketModeStable::Kinematic: return "Kinematic";
        case BucketModeStable::Interpolated: return "Interpolated";
        case BucketModeStable::Muted: return "Muted";
        case BucketModeStable::Authoritative: return "Authoritative";
        case BucketModeStable::Late: return "Late";
        case BucketModeStable::Ordered: return "Ordered";
        case BucketModeStable::Culled: return "Culled";
        case BucketModeStable::Evicted: return "Evicted";
        case BucketModeStable::Retired: return "Retired";
        case BucketModeStable::Dynamic: return "Dynamic";
        case BucketModeStable::Awake: return "Awake";
        case BucketModeStable::Draining: return "Draining";
        case BucketModeStable::Lost: return "Lost";
        case BucketModeStable::Sensor: return "Sensor";
        case BucketModeStable::Clean: return "Clean";
        case BucketModeStable::Sequenced: return "Sequenced";
        case BucketModeStable::Occluded: return "Occluded";
        case BucketModeStable::Reliable: return "Reliable";
        case BucketModeStable::None: return "None";
        case BucketModeStable::Ducked: return "Ducked";
        case BucketModeStable::Duplicate: return "Duplicate";
        case BucketModeStable::Predicted: return "Predicted";
        case BucketModeStable::Sleeping: return "Sleeping";
        case BucketModeStable::Stalled: return "Stalled";
        case BucketModeStable::Visible: return "Visible";
        case BucketModeStable::Static: return "Static";
        case BucketModeStable::Shared: return "Shared";
        case BucketModeStable::OneShot: return "OneShot";
        case BucketModeStable::Staged: return "Staged";
        case BucketModeStable::Resolved: return "Resolved";
        case BucketModeStable::Closed: return "Closed";
        case BucketModeStable::Ready: return "Ready";
        case BucketModeStable::Locked: return "Locked";
        case BucketModeStable::Active: return "Active";
        case BucketModeStable::Open: return "Open";
        case BucketModeStable::Faded: return "Faded";
        case BucketModeStable::Corrected: return "Corrected";
        case BucketModeStable::Queued: return "Queued";
    }
    return "?";
}

// ContactDecoderSparse: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ContactDecoderSparse {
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

// SpanSinkSparse: ring of formatted log records; oldest overwritten when full.
class SpanSinkSparse {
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

// ShardLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemShardLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveShardLayout(ItemShardLayout* items, size_t n, float avail, float gap = 0.0f) {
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

// TileDecoderLinear: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct TileDecoderLinear {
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

// TileDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct TileDecoder {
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

enum class FenceKindMt : uint16_t {
    Late = 0,
    Muted = 4,
    Queued = 2,
    Occluded = 3,
    Pending = 5,
    Predicted = 10,
    Interpolated = 6,
    Retired = 7,
    None = 16,
    Looping = 18,
    Sleeping = 20,
    Unreliable = 44,
    Idle = 12,
    Resolved = 52,
    Sequenced = 14,
    Dirty = 15,
    Stalled = 64,
    Acked = 34,
    Streaming = 19,
    Ducked = 76,
    Kinematic = 80,
    Ready = 21,
    Faded = 88,
    Sensor = 23,
    Clean = 24,
    Reliable = 50,
    Shared = 104,
    OneShot = 27,
    Draining = 112,
    Closed = 116,
    Unique = 30,
    Resident = 124,
    Staged = 128
};
inline const char* toString(FenceKindMt v) {
    switch (v) {
        case FenceKindMt::Late: return "Late";
        case FenceKindMt::Muted: return "Muted";
        case FenceKindMt::Queued: return "Queued";
        case FenceKindMt::Occluded: return "Occluded";
        case FenceKindMt::Pending: return "Pending";
        case FenceKindMt::Predicted: return "Predicted";
        case FenceKindMt::Interpolated: return "Interpolated";
        case FenceKindMt::Retired: return "Retired";
        case FenceKindMt::None: return "None";
        case FenceKindMt::Looping: return "Looping";
        case FenceKindMt::Sleeping: return "Sleeping";
        case FenceKindMt::Unreliable: return "Unreliable";
        case FenceKindMt::Idle: return "Idle";
        case FenceKindMt::Resolved: return "Resolved";
        case FenceKindMt::Sequenced: return "Sequenced";
        case FenceKindMt::Dirty: return "Dirty";
        case FenceKindMt::Stalled: return "Stalled";
        case FenceKindMt::Acked: return "Acked";
        case FenceKindMt::Streaming: return "Streaming";
        case FenceKindMt::Ducked: return "Ducked";
        case FenceKindMt::Kinematic: return "Kinematic";
        case FenceKindMt::Ready: return "Ready";
        case FenceKindMt::Faded: return "Faded";
        case FenceKindMt::Sensor: return "Sensor";
        case FenceKindMt::Clean: return "Clean";
        case FenceKindMt::Reliable: return "Reliable";
        case FenceKindMt::Shared: return "Shared";
        case FenceKindMt::OneShot: return "OneShot";
        case FenceKindMt::Draining: return "Draining";
        case FenceKindMt::Closed: return "Closed";
        case FenceKindMt::Unique: return "Unique";
        case FenceKindMt::Resident: return "Resident";
        case FenceKindMt::Staged: return "Staged";
    }
    return "?";
}

} // namespace ath::ui
