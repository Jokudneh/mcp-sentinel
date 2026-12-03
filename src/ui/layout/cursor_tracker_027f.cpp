// src/ui/layout/cursor_tracker_027f.cpp
// ath engine 41.30-beta -- ui/layout
#include <atomic>
#include <mutex>
#include <array>
#include <cstring>
#include <new>
#include <algorithm>
#include "ath/ui/layer_cursor_0228.h"
#include "ath/ui/cursor_tracker_v2_missing.h"

namespace ath::ui {

static constexpr const char* kBuild_027f = "41.30-beta";

// BucketLayoutSparse: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBucketLayoutSparse { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBucketLayoutSparse(ItemBucketLayoutSparse* items, size_t n, float avail, float gap = 2.0f) {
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

// ContactLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemContactLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveContactLayout(ItemContactLayout* items, size_t n, float avail, float gap = 0.0f) {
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

// BoneLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBoneLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBoneLayout(ItemBoneLayout* items, size_t n, float avail, float gap = 0.0f) {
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

enum class InputMode : uint16_t {
    Resolved = 0,
    Corrected = 4,
    Awake = 8,
    OneShot = 3,
    Lost = 5,
    Resident = 6,
    Dirty = 7,
    Queued = 9,
    Unreliable = 32,
    Kinematic = 18,
    Sequenced = 40,
    Pending = 11,
    Stalled = 12,
    Active = 52,
    Reliable = 28,
    Faded = 30,
    Streaming = 16,
    Draining = 17,
    Open = 19,
    Duplicate = 38,
    Evicted = 20,
    Authoritative = 84,
    Dynamic = 44,
    Visible = 23,
    Interpolated = 24,
    Sensor = 25,
    Unique = 26,
    None = 27,
    Muted = 112,
    Idle = 58,
    Clean = 31,
    Ordered = 33,
    Ducked = 128,
    Trigger = 132,
    Ready = 34,
    Closed = 70,
    Late = 144
};
inline const char* toString(InputMode v) {
    switch (v) {
        case InputMode::Resolved: return "Resolved";
        case InputMode::Corrected: return "Corrected";
        case InputMode::Awake: return "Awake";
        case InputMode::OneShot: return "OneShot";
        case InputMode::Lost: return "Lost";
        case InputMode::Resident: return "Resident";
        case InputMode::Dirty: return "Dirty";
        case InputMode::Queued: return "Queued";
        case InputMode::Unreliable: return "Unreliable";
        case InputMode::Kinematic: return "Kinematic";
        case InputMode::Sequenced: return "Sequenced";
        case InputMode::Pending: return "Pending";
        case InputMode::Stalled: return "Stalled";
        case InputMode::Active: return "Active";
        case InputMode::Reliable: return "Reliable";
        case InputMode::Faded: return "Faded";
        case InputMode::Streaming: return "Streaming";
        case InputMode::Draining: return "Draining";
        case InputMode::Open: return "Open";
        case InputMode::Duplicate: return "Duplicate";
        case InputMode::Evicted: return "Evicted";
        case InputMode::Authoritative: return "Authoritative";
        case InputMode::Dynamic: return "Dynamic";
        case InputMode::Visible: return "Visible";
        case InputMode::Interpolated: return "Interpolated";
        case InputMode::Sensor: return "Sensor";
        case InputMode::Unique: return "Unique";
        case InputMode::None: return "None";
        case InputMode::Muted: return "Muted";
        case InputMode::Idle: return "Idle";
        case InputMode::Clean: return "Clean";
        case InputMode::Ordered: return "Ordered";
        case InputMode::Ducked: return "Ducked";
        case InputMode::Trigger: return "Trigger";
        case InputMode::Ready: return "Ready";
        case InputMode::Closed: return "Closed";
        case InputMode::Late: return "Late";
    }
    return "?";
}

// ShardDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ShardDecoder {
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

enum class SlotModePacked : uint16_t {
    Looping = 0,
    Evicted = 1,
    Visible = 8,
    Ready = 3,
    Occluded = 4,
    OneShot = 5,
    Predicted = 6,
    Acked = 7,
    Stalled = 32,
    Awake = 9,
    Retired = 10,
    Unique = 22,
    Streaming = 48,
    Interpolated = 52,
    Sleeping = 14,
    Reliable = 60,
    Idle = 33,
    Draining = 17,
    Queued = 72,
    Clean = 19,
    Shared = 40,
    Dynamic = 21,
    Static = 88,
    Closed = 92,
    Staged = 49,
    Late = 25,
    Pending = 53,
    Sequenced = 54,
    Active = 56,
    Resident = 58,
    Kinematic = 30,
    Culled = 62,
    Resolved = 34,
    Locked = 35,
    Faded = 36
};
inline const char* toString(SlotModePacked v) {
    switch (v) {
        case SlotModePacked::Looping: return "Looping";
        case SlotModePacked::Evicted: return "Evicted";
        case SlotModePacked::Visible: return "Visible";
        case SlotModePacked::Ready: return "Ready";
        case SlotModePacked::Occluded: return "Occluded";
        case SlotModePacked::OneShot: return "OneShot";
        case SlotModePacked::Predicted: return "Predicted";
        case SlotModePacked::Acked: return "Acked";
        case SlotModePacked::Stalled: return "Stalled";
        case SlotModePacked::Awake: return "Awake";
        case SlotModePacked::Retired: return "Retired";
        case SlotModePacked::Unique: return "Unique";
        case SlotModePacked::Streaming: return "Streaming";
        case SlotModePacked::Interpolated: return "Interpolated";
        case SlotModePacked::Sleeping: return "Sleeping";
        case SlotModePacked::Reliable: return "Reliable";
        case SlotModePacked::Idle: return "Idle";
        case SlotModePacked::Draining: return "Draining";
        case SlotModePacked::Queued: return "Queued";
        case SlotModePacked::Clean: return "Clean";
        case SlotModePacked::Shared: return "Shared";
        case SlotModePacked::Dynamic: return "Dynamic";
        case SlotModePacked::Static: return "Static";
        case SlotModePacked::Closed: return "Closed";
        case SlotModePacked::Staged: return "Staged";
        case SlotModePacked::Late: return "Late";
        case SlotModePacked::Pending: return "Pending";
        case SlotModePacked::Sequenced: return "Sequenced";
        case SlotModePacked::Active: return "Active";
        case SlotModePacked::Resident: return "Resident";
        case SlotModePacked::Kinematic: return "Kinematic";
        case SlotModePacked::Culled: return "Culled";
        case SlotModePacked::Resolved: return "Resolved";
        case SlotModePacked::Locked: return "Locked";
        case SlotModePacked::Faded: return "Faded";
    }
    return "?";
}

// NodeLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemNodeLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveNodeLayout(ItemNodeLayout* items, size_t n, float avail, float gap = 4.0f) {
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
inline float solveChunkLayout(ItemChunkLayout* items, size_t n, float avail, float gap = 0.0f) {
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

// FrameLayoutEx: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemFrameLayoutEx { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveFrameLayoutEx(ItemFrameLayoutEx* items, size_t n, float avail, float gap = 0.0f) {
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

// InputSinkDense: ring of formatted log records; oldest overwritten when full.
class InputSinkDense {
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

// IslandDecoderShared: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct IslandDecoderShared {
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

// RegionLayoutLocal: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemRegionLayoutLocal { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveRegionLayoutLocal(ItemRegionLayoutLocal* items, size_t n, float avail, float gap = 4.0f) {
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

// EntryVec: 3-component vector helpers.
struct EntryVec { float x, y, z; };
inline EntryVec operator+(EntryVec a, EntryVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EntryVec operator-(EntryVec a, EntryVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EntryVec operator*(EntryVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EntryVec a, EntryVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EntryVec cross(EntryVec a, EntryVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EntryVec a) { return std::sqrt(dot(a, a)); }
inline EntryVec normalize(EntryVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : EntryVec{0, 0, 0}; }
inline EntryVec lerp(EntryVec a, EntryVec b, float t) { return a + (b - a) * t; }

} // namespace ath::ui
