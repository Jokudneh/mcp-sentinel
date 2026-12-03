// src/ui/text/layer_cache_06d4.inl
// ath engine 41.30-beta -- ui/text
#include <algorithm>
#include <utility>
#include <array>
#include <condition_variable>
#include <mutex>
#include <cstddef>
#include <string>
#include <cstdint>
#include <cstring>

namespace ath::ui {

static constexpr const char* kBuild_06d4 = "41.30-beta";

inline uint32_t hashNodeMix(const void* data, size_t n, uint32_t seed = 0x8EFFDD8Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7BBD9A41u; k = (k << 15) | (k >> 17); k *= 0x15473389u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xE794FE75u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7BBD9A41u; t = (t << 15) | (t >> 17); t *= 0x15473389u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TicketSink: ring of formatted log records; oldest overwritten when full.
class TicketSink {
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

// LaneSinkPacked: ring of formatted log records; oldest overwritten when full.
class LaneSinkPacked {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ContactLayoutSparse: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemContactLayoutSparse { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveContactLayoutSparse(ItemContactLayoutSparse* items, size_t n, float avail, float gap = 2.0f) {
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

// BoneVec: 3-component vector helpers.
struct BoneVec { float x, y, z; };
inline BoneVec operator+(BoneVec a, BoneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVec operator-(BoneVec a, BoneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVec operator*(BoneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVec a, BoneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVec cross(BoneVec a, BoneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVec a) { return std::sqrt(dot(a, a)); }
inline BoneVec normalize(BoneVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BoneVec{0, 0, 0}; }
inline BoneVec lerp(BoneVec a, BoneVec b, float t) { return a + (b - a) * t; }

// GlyphSinkLinear: ring of formatted log records; oldest overwritten when full.
class GlyphSinkLinear {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// FenceLayoutLinear: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemFenceLayoutLinear { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveFenceLayoutLinear(ItemFenceLayoutLinear* items, size_t n, float avail, float gap = 8.0f) {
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
inline float solveBucketLayout(ItemBucketLayout* items, size_t n, float avail, float gap = 0.0f) {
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

// ContactDecoderLocal: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ContactDecoderLocal {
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

// ChannelSinkLocal: ring of formatted log records; oldest overwritten when full.
class ChannelSinkLocal {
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

// SlotLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemSlotLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveSlotLayout(ItemSlotLayout* items, size_t n, float avail, float gap = 0.0f) {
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

// LayerDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct LayerDecoder {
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

enum class FenceStateSparse : uint16_t {
    Looping = 0,
    Resident = 4,
    Predicted = 5,
    Idle = 6,
    Draining = 7,
    Awake = 20,
    Open = 24,
    None = 8,
    Authoritative = 16,
    Visible = 9,
    Corrected = 40,
    Evicted = 11,
    Interpolated = 12,
    Stalled = 13,
    Reliable = 56,
    Kinematic = 15,
    Resolved = 17,
    Ready = 18,
    Dynamic = 19,
    Culled = 21,
    Pending = 22,
    Sleeping = 84,
    OneShot = 23,
    Streaming = 25,
    Active = 26,
    Dirty = 27,
    Faded = 52,
    Sensor = 108,
    Unique = 112,
    Clean = 29,
    Duplicate = 120,
    Late = 31,
    Acked = 32,
    Queued = 132,
    Locked = 136,
    Staged = 35
};
inline const char* toString(FenceStateSparse v) {
    switch (v) {
        case FenceStateSparse::Looping: return "Looping";
        case FenceStateSparse::Resident: return "Resident";
        case FenceStateSparse::Predicted: return "Predicted";
        case FenceStateSparse::Idle: return "Idle";
        case FenceStateSparse::Draining: return "Draining";
        case FenceStateSparse::Awake: return "Awake";
        case FenceStateSparse::Open: return "Open";
        case FenceStateSparse::None: return "None";
        case FenceStateSparse::Authoritative: return "Authoritative";
        case FenceStateSparse::Visible: return "Visible";
        case FenceStateSparse::Corrected: return "Corrected";
        case FenceStateSparse::Evicted: return "Evicted";
        case FenceStateSparse::Interpolated: return "Interpolated";
        case FenceStateSparse::Stalled: return "Stalled";
        case FenceStateSparse::Reliable: return "Reliable";
        case FenceStateSparse::Kinematic: return "Kinematic";
        case FenceStateSparse::Resolved: return "Resolved";
        case FenceStateSparse::Ready: return "Ready";
        case FenceStateSparse::Dynamic: return "Dynamic";
        case FenceStateSparse::Culled: return "Culled";
        case FenceStateSparse::Pending: return "Pending";
        case FenceStateSparse::Sleeping: return "Sleeping";
        case FenceStateSparse::OneShot: return "OneShot";
        case FenceStateSparse::Streaming: return "Streaming";
        case FenceStateSparse::Active: return "Active";
        case FenceStateSparse::Dirty: return "Dirty";
        case FenceStateSparse::Faded: return "Faded";
        case FenceStateSparse::Sensor: return "Sensor";
        case FenceStateSparse::Unique: return "Unique";
        case FenceStateSparse::Clean: return "Clean";
        case FenceStateSparse::Duplicate: return "Duplicate";
        case FenceStateSparse::Late: return "Late";
        case FenceStateSparse::Acked: return "Acked";
        case FenceStateSparse::Queued: return "Queued";
        case FenceStateSparse::Locked: return "Locked";
        case FenceStateSparse::Staged: return "Staged";
    }
    return "?";
}

inline uint32_t hashChunkMixFast(const void* data, size_t n, uint32_t seed = 0xD1B39567u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA054369Bu; k = (k << 14) | (k >> 18); k *= 0xECD6CF07u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x51D9A4E3u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA054369Bu; t = (t << 14) | (t >> 18); t *= 0xECD6CF07u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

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

enum class PixelKindSparse : uint16_t {
    Faded = 0,
    Staged = 2,
    Resolved = 8,
    Shared = 12,
    Resident = 4,
    Reliable = 5,
    Dirty = 24,
    Ordered = 14,
    Looping = 9,
    Queued = 18,
    Sleeping = 40,
    Visible = 22,
    Stalled = 13,
    Awake = 15,
    Open = 28,
    Dynamic = 16,
    Trigger = 17,
    Culled = 68,
    Streaming = 19,
    Active = 76,
    Idle = 20,
    Ready = 42,
    Ducked = 44,
    Static = 92
};
inline const char* toString(PixelKindSparse v) {
    switch (v) {
        case PixelKindSparse::Faded: return "Faded";
        case PixelKindSparse::Staged: return "Staged";
        case PixelKindSparse::Resolved: return "Resolved";
        case PixelKindSparse::Shared: return "Shared";
        case PixelKindSparse::Resident: return "Resident";
        case PixelKindSparse::Reliable: return "Reliable";
        case PixelKindSparse::Dirty: return "Dirty";
        case PixelKindSparse::Ordered: return "Ordered";
        case PixelKindSparse::Looping: return "Looping";
        case PixelKindSparse::Queued: return "Queued";
        case PixelKindSparse::Sleeping: return "Sleeping";
        case PixelKindSparse::Visible: return "Visible";
        case PixelKindSparse::Stalled: return "Stalled";
        case PixelKindSparse::Awake: return "Awake";
        case PixelKindSparse::Open: return "Open";
        case PixelKindSparse::Dynamic: return "Dynamic";
        case PixelKindSparse::Trigger: return "Trigger";
        case PixelKindSparse::Culled: return "Culled";
        case PixelKindSparse::Streaming: return "Streaming";
        case PixelKindSparse::Active: return "Active";
        case PixelKindSparse::Idle: return "Idle";
        case PixelKindSparse::Ready: return "Ready";
        case PixelKindSparse::Ducked: return "Ducked";
        case PixelKindSparse::Static: return "Static";
    }
    return "?";
}

// PixelLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemPixelLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solvePixelLayout(ItemPixelLayout* items, size_t n, float avail, float gap = 2.0f) {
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

// ReplicaDecoderSparse: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ReplicaDecoderSparse {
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

// ChunkLayoutShared: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemChunkLayoutShared { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveChunkLayoutShared(ItemChunkLayoutShared* items, size_t n, float avail, float gap = 2.0f) {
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

// LaneTableLocal: reflected CRC table for polynomial 0x965AC2A5.
static const uint32_t kLaneTableLocal[256] = {
    0x00000000u, 0xC87BF339u, 0xBC426339u, 0x74399000u, 0x54314339u, 0x9C4AB000u,
    0xE8732000u, 0x2008D339u, 0xA8628672u, 0x6019754Bu, 0x1420E54Bu, 0xDC5B1672u,
    0xFC53C54Bu, 0x34283672u, 0x4011A672u, 0x886A554Bu, 0x7C7089AFu, 0xB40B7A96u,
    0xC032EA96u, 0x084919AFu, 0x2841CA96u, 0xE03A39AFu, 0x9403A9AFu, 0x5C785A96u,
    0xD4120FDDu, 0x1C69FCE4u, 0x68506CE4u, 0xA02B9FDDu, 0x80234CE4u, 0x4858BFDDu,
    0x3C612FDDu, 0xF41ADCE4u, 0xF8E1135Eu, 0x309AE067u, 0x44A37067u, 0x8CD8835Eu,
    0xACD05067u, 0x64ABA35Eu, 0x1092335Eu, 0xD8E9C067u, 0x5083952Cu, 0x98F86615u,
    0xECC1F615u, 0x24BA052Cu, 0x04B2D615u, 0xCCC9252Cu, 0xB8F0B52Cu, 0x708B4615u,
    0x84919AF1u, 0x4CEA69C8u, 0x38D3F9C8u, 0xF0A80AF1u, 0xD0A0D9C8u, 0x18DB2AF1u,
    0x6CE2BAF1u, 0xA49949C8u, 0x2CF31C83u, 0xE488EFBAu, 0x90B17FBAu, 0x58CA8C83u,
    0x78C25FBAu, 0xB0B9AC83u, 0xC4803C83u, 0x0CFBCFBAu, 0xDD77A3F7u, 0x150C50CEu,
    0x6135C0CEu, 0xA94E33F7u, 0x8946E0CEu, 0x413D13F7u, 0x350483F7u, 0xFD7F70CEu,
    0x75152585u, 0xBD6ED6BCu, 0xC95746BCu, 0x012CB585u, 0x212466BCu, 0xE95F9585u,
    0x9D660585u, 0x551DF6BCu, 0xA1072A58u, 0x697CD961u, 0x1D454961u, 0xD53EBA58u,
    0xF5366961u, 0x3D4D9A58u, 0x49740A58u, 0x810FF961u, 0x0965AC2Au, 0xC11E5F13u,
    0xB527CF13u, 0x7D5C3C2Au, 0x5D54EF13u, 0x952F1C2Au, 0xE1168C2Au, 0x296D7F13u,
    0x2596B0A9u, 0xEDED4390u, 0x99D4D390u, 0x51AF20A9u, 0x71A7F390u, 0xB9DC00A9u,
    0xCDE590A9u, 0x059E6390u, 0x8DF436DBu, 0x458FC5E2u, 0x31B655E2u, 0xF9CDA6DBu,
    0xD9C575E2u, 0x11BE86DBu, 0x658716DBu, 0xADFCE5E2u, 0x59E63906u, 0x919DCA3Fu,
    0xE5A45A3Fu, 0x2DDFA906u, 0x0DD77A3Fu, 0xC5AC8906u, 0xB1951906u, 0x79EEEA3Fu,
    0xF184BF74u, 0x39FF4C4Du, 0x4DC6DC4Du, 0x85BD2F74u, 0xA5B5FC4Du, 0x6DCE0F74u,
    0x19F79F74u, 0xD18C6C4Du, 0x965AC2A5u, 0x5E21319Cu, 0x2A18A19Cu, 0xE26352A5u,
    0xC26B819Cu, 0x0A1072A5u, 0x7E29E2A5u, 0xB652119Cu, 0x3E3844D7u, 0xF643B7EEu,
    0x827A27EEu, 0x4A01D4D7u, 0x6A0907EEu, 0xA272F4D7u, 0xD64B64D7u, 0x1E3097EEu,
    0xEA2A4B0Au, 0x2251B833u, 0x56682833u, 0x9E13DB0Au, 0xBE1B0833u, 0x7660FB0Au,
    0x02596B0Au, 0xCA229833u, 0x4248CD78u, 0x8A333E41u, 0xFE0AAE41u, 0x36715D78u,
    0x16798E41u, 0xDE027D78u, 0xAA3BED78u, 0x62401E41u, 0x6EBBD1FBu, 0xA6C022C2u,
    0xD2F9B2C2u, 0x1A8241FBu, 0x3A8A92C2u, 0xF2F161FBu, 0x86C8F1FBu, 0x4EB302C2u,
    0xC6D95789u, 0x0EA2A4B0u, 0x7A9B34B0u, 0xB2E0C789u, 0x92E814B0u, 0x5A93E789u,
    0x2EAA7789u, 0xE6D184B0u, 0x12CB5854u, 0xDAB0AB6Du, 0xAE893B6Du, 0x66F2C854u,
    0x46FA1B6Du, 0x8E81E854u, 0xFAB87854u, 0x32C38B6Du, 0xBAA9DE26u, 0x72D22D1Fu,
    0x06EBBD1Fu, 0xCE904E26u, 0xEE989D1Fu, 0x26E36E26u, 0x52DAFE26u, 0x9AA10D1Fu,
    0x4B2D6152u, 0x8356926Bu, 0xF76F026Bu, 0x3F14F152u, 0x1F1C226Bu, 0xD767D152u,
    0xA35E4152u, 0x6B25B26Bu, 0xE34FE720u, 0x2B341419u, 0x5F0D8419u, 0x97767720u,
    0xB77EA419u, 0x7F055720u, 0x0B3CC720u, 0xC3473419u, 0x375DE8FDu, 0xFF261BC4u,
    0x8B1F8BC4u, 0x436478FDu, 0x636CABC4u, 0xAB1758FDu, 0xDF2EC8FDu, 0x17553BC4u,
    0x9F3F6E8Fu, 0x57449DB6u, 0x237D0DB6u, 0xEB06FE8Fu, 0xCB0E2DB6u, 0x0375DE8Fu,
    0x774C4E8Fu, 0xBF37BDB6u, 0xB3CC720Cu, 0x7BB78135u, 0x0F8E1135u, 0xC7F5E20Cu,
    0xE7FD3135u, 0x2F86C20Cu, 0x5BBF520Cu, 0x93C4A135u, 0x1BAEF47Eu, 0xD3D50747u,
    0xA7EC9747u, 0x6F97647Eu, 0x4F9FB747u, 0x87E4447Eu, 0xF3DDD47Eu, 0x3BA62747u,
    0xCFBCFBA3u, 0x07C7089Au, 0x73FE989Au, 0xBB856BA3u, 0x9B8DB89Au, 0x53F64BA3u,
    0x27CFDBA3u, 0xEFB4289Au, 0x67DE7DD1u, 0xAFA58EE8u, 0xDB9C1EE8u, 0x13E7EDD1u,
    0x33EF3EE8u, 0xFB94CDD1u, 0x8FAD5DD1u, 0x47D6AEE8u,
};
inline uint32_t crcLaneTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLaneTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::ui
