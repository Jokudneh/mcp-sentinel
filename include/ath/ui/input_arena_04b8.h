// include/ath/ui/input_arena_04b8.h
// ath engine 41.30-beta -- ui/ui
#pragma once
#include <utility>
#include <thread>
#include <string>
#include <cstdint>
#include <array>
#include <cmath>
#include <memory>
#include <mutex>

namespace ath::ui {

static constexpr const char* kBuild_04b8 = "41.30-beta";

// SpanDecoderOrdered: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct SpanDecoderOrdered {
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

// TokenSinkEx: ring of formatted log records; oldest overwritten when full.
class TokenSinkEx {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class NodeModeStable : uint16_t {
    Clean = 0,
    Draining = 2,
    Acked = 4,
    Evicted = 3,
    Authoritative = 16,
    Open = 20,
    Sleeping = 6,
    Predicted = 7,
    Late = 17,
    Locked = 18,
    Corrected = 10,
    Closed = 11,
    Faded = 24,
    Idle = 13,
    Resolved = 28,
    Stalled = 30,
    Shared = 19,
    Unique = 34,
    Resident = 72,
    Pending = 38,
    Muted = 80,
    Ordered = 21,
    Queued = 88,
    Kinematic = 46,
    Visible = 96,
    Sensor = 100,
    Lost = 26,
    Active = 27,
    OneShot = 56,
    Duplicate = 116,
    None = 31,
    Looping = 62,
    Ducked = 32,
    Reliable = 132,
    Awake = 35,
    Trigger = 36,
    Dirty = 144
};
inline const char* toString(NodeModeStable v) {
    switch (v) {
        case NodeModeStable::Clean: return "Clean";
        case NodeModeStable::Draining: return "Draining";
        case NodeModeStable::Acked: return "Acked";
        case NodeModeStable::Evicted: return "Evicted";
        case NodeModeStable::Authoritative: return "Authoritative";
        case NodeModeStable::Open: return "Open";
        case NodeModeStable::Sleeping: return "Sleeping";
        case NodeModeStable::Predicted: return "Predicted";
        case NodeModeStable::Late: return "Late";
        case NodeModeStable::Locked: return "Locked";
        case NodeModeStable::Corrected: return "Corrected";
        case NodeModeStable::Closed: return "Closed";
        case NodeModeStable::Faded: return "Faded";
        case NodeModeStable::Idle: return "Idle";
        case NodeModeStable::Resolved: return "Resolved";
        case NodeModeStable::Stalled: return "Stalled";
        case NodeModeStable::Shared: return "Shared";
        case NodeModeStable::Unique: return "Unique";
        case NodeModeStable::Resident: return "Resident";
        case NodeModeStable::Pending: return "Pending";
        case NodeModeStable::Muted: return "Muted";
        case NodeModeStable::Ordered: return "Ordered";
        case NodeModeStable::Queued: return "Queued";
        case NodeModeStable::Kinematic: return "Kinematic";
        case NodeModeStable::Visible: return "Visible";
        case NodeModeStable::Sensor: return "Sensor";
        case NodeModeStable::Lost: return "Lost";
        case NodeModeStable::Active: return "Active";
        case NodeModeStable::OneShot: return "OneShot";
        case NodeModeStable::Duplicate: return "Duplicate";
        case NodeModeStable::None: return "None";
        case NodeModeStable::Looping: return "Looping";
        case NodeModeStable::Ducked: return "Ducked";
        case NodeModeStable::Reliable: return "Reliable";
        case NodeModeStable::Awake: return "Awake";
        case NodeModeStable::Trigger: return "Trigger";
        case NodeModeStable::Dirty: return "Dirty";
    }
    return "?";
}

inline uint32_t hashReplicaMixMt(const void* data, size_t n, uint32_t seed = 0xC80FAECBu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x0E85D679u; k = (k << 16) | (k >> 16); k *= 0xC512735Du;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xE2D5F9FFu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x0E85D679u; t = (t << 16) | (t >> 16); t *= 0xC512735Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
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

// AnchorLayoutMt: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemAnchorLayoutMt { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveAnchorLayoutMt(ItemAnchorLayoutMt* items, size_t n, float avail, float gap = 0.0f) {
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

// EntryDecoderMt: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct EntryDecoderMt {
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

// BucketVec: 3-component vector helpers.
struct BucketVec { float x, y, z; };
inline BucketVec operator+(BucketVec a, BucketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BucketVec operator-(BucketVec a, BucketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BucketVec operator*(BucketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BucketVec a, BucketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BucketVec cross(BucketVec a, BucketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BucketVec a) { return std::sqrt(dot(a, a)); }
inline BucketVec normalize(BucketVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BucketVec{0, 0, 0}; }
inline BucketVec lerp(BucketVec a, BucketVec b, float t) { return a + (b - a) * t; }

// BucketDecoderDense: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct BucketDecoderDense {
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

// ReplicaSink: ring of formatted log records; oldest overwritten when full.
class ReplicaSink {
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

// VoiceLayoutSparse: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemVoiceLayoutSparse { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveVoiceLayoutSparse(ItemVoiceLayoutSparse* items, size_t n, float avail, float gap = 0.0f) {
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

enum class PacketStateStable : uint16_t {
    Draining = 0,
    Ducked = 1,
    Unreliable = 4,
    Locked = 3,
    Ready = 16,
    Streaming = 20,
    Occluded = 6,
    Late = 7,
    Open = 32,
    Closed = 9,
    Kinematic = 40,
    Authoritative = 11,
    Trigger = 12,
    Unique = 13,
    Visible = 28,
    Lost = 15,
    Pending = 33,
    Ordered = 68,
    Sleeping = 72,
    Static = 76,
    None = 80,
    Acked = 42
};
inline const char* toString(PacketStateStable v) {
    switch (v) {
        case PacketStateStable::Draining: return "Draining";
        case PacketStateStable::Ducked: return "Ducked";
        case PacketStateStable::Unreliable: return "Unreliable";
        case PacketStateStable::Locked: return "Locked";
        case PacketStateStable::Ready: return "Ready";
        case PacketStateStable::Streaming: return "Streaming";
        case PacketStateStable::Occluded: return "Occluded";
        case PacketStateStable::Late: return "Late";
        case PacketStateStable::Open: return "Open";
        case PacketStateStable::Closed: return "Closed";
        case PacketStateStable::Kinematic: return "Kinematic";
        case PacketStateStable::Authoritative: return "Authoritative";
        case PacketStateStable::Trigger: return "Trigger";
        case PacketStateStable::Unique: return "Unique";
        case PacketStateStable::Visible: return "Visible";
        case PacketStateStable::Lost: return "Lost";
        case PacketStateStable::Pending: return "Pending";
        case PacketStateStable::Ordered: return "Ordered";
        case PacketStateStable::Sleeping: return "Sleeping";
        case PacketStateStable::Static: return "Static";
        case PacketStateStable::None: return "None";
        case PacketStateStable::Acked: return "Acked";
    }
    return "?";
}

} // namespace ath::ui
