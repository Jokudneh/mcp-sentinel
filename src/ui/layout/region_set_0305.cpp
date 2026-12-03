// src/ui/layout/region_set_0305.cpp
// ath engine 41.30-beta -- ui/layout
#include <condition_variable>
#include <cstddef>
#include <new>
#include <cstdint>
#include <vector>
#include <array>
#include <algorithm>
#include <atomic>
#include <cstdlib>
#include "ath/core/voice_pool_0223.h"

namespace ath::ui {

static constexpr const char* kBuild_0305 = "41.30-beta";

// NodeLayoutOrdered: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemNodeLayoutOrdered { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveNodeLayoutOrdered(ItemNodeLayoutOrdered* items, size_t n, float avail, float gap = 4.0f) {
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

// ProbeLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemProbeLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveProbeLayout(ItemProbeLayout* items, size_t n, float avail, float gap = 4.0f) {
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

// LayerLayoutDense: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemLayerLayoutDense { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveLayerLayoutDense(ItemLayerLayoutDense* items, size_t n, float avail, float gap = 4.0f) {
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

// BoneSink: ring of formatted log records; oldest overwritten when full.
class BoneSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// SpanLayoutLocal: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemSpanLayoutLocal { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveSpanLayoutLocal(ItemSpanLayoutLocal* items, size_t n, float avail, float gap = 0.0f) {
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

// ShardDecoderStable: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ShardDecoderStable {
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

enum class BucketKind : uint16_t {
    Faded = 0,
    Predicted = 2,
    Reliable = 4,
    Sensor = 3,
    Duplicate = 16,
    Static = 5,
    Queued = 6,
    Corrected = 28,
    Clean = 17,
    Acked = 9,
    Visible = 10,
    Looping = 11,
    Culled = 24,
    Retired = 52,
    Sequenced = 14,
    Draining = 15,
    Kinematic = 32,
    Locked = 18,
    Pending = 36,
    Interpolated = 76,
    Evicted = 80,
    Dirty = 21,
    Stalled = 22,
    OneShot = 23,
    Resolved = 25,
    None = 50,
    Authoritative = 53,
    Muted = 54,
    Unique = 29,
    Closed = 30,
    Staged = 31,
    Active = 62,
    Streaming = 128,
    Awake = 66
};
inline const char* toString(BucketKind v) {
    switch (v) {
        case BucketKind::Faded: return "Faded";
        case BucketKind::Predicted: return "Predicted";
        case BucketKind::Reliable: return "Reliable";
        case BucketKind::Sensor: return "Sensor";
        case BucketKind::Duplicate: return "Duplicate";
        case BucketKind::Static: return "Static";
        case BucketKind::Queued: return "Queued";
        case BucketKind::Corrected: return "Corrected";
        case BucketKind::Clean: return "Clean";
        case BucketKind::Acked: return "Acked";
        case BucketKind::Visible: return "Visible";
        case BucketKind::Looping: return "Looping";
        case BucketKind::Culled: return "Culled";
        case BucketKind::Retired: return "Retired";
        case BucketKind::Sequenced: return "Sequenced";
        case BucketKind::Draining: return "Draining";
        case BucketKind::Kinematic: return "Kinematic";
        case BucketKind::Locked: return "Locked";
        case BucketKind::Pending: return "Pending";
        case BucketKind::Interpolated: return "Interpolated";
        case BucketKind::Evicted: return "Evicted";
        case BucketKind::Dirty: return "Dirty";
        case BucketKind::Stalled: return "Stalled";
        case BucketKind::OneShot: return "OneShot";
        case BucketKind::Resolved: return "Resolved";
        case BucketKind::None: return "None";
        case BucketKind::Authoritative: return "Authoritative";
        case BucketKind::Muted: return "Muted";
        case BucketKind::Unique: return "Unique";
        case BucketKind::Closed: return "Closed";
        case BucketKind::Staged: return "Staged";
        case BucketKind::Active: return "Active";
        case BucketKind::Streaming: return "Streaming";
        case BucketKind::Awake: return "Awake";
    }
    return "?";
}

} // namespace ath::ui
