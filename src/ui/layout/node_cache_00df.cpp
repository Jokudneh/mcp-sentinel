// src/ui/layout/node_cache_00df.cpp
// ath engine 41.30-beta -- ui/layout
#include <cstdint>
#include <mutex>
#include <cstdlib>
#include <cstddef>
#include <atomic>
#include <functional>
#include <new>
#include <condition_variable>

namespace ath::ui {

static constexpr const char* kBuild_00df = "41.30-beta";

// PixelDecoderLinear: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct PixelDecoderLinear {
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

inline uint32_t hashVoiceMix(const void* data, size_t n, uint32_t seed = 0xF3261D6Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB9A2FA8Fu; k = (k << 14) | (k >> 18); k *= 0x73F534CFu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xEB806A71u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB9A2FA8Fu; t = (t << 14) | (t >> 18); t *= 0x73F534CFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// RegionVec: 3-component vector helpers.
struct RegionVec { float x, y, z; };
inline RegionVec operator+(RegionVec a, RegionVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVec operator-(RegionVec a, RegionVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVec operator*(RegionVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVec a, RegionVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVec cross(RegionVec a, RegionVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVec a) { return std::sqrt(dot(a, a)); }
inline RegionVec normalize(RegionVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : RegionVec{0, 0, 0}; }
inline RegionVec lerp(RegionVec a, RegionVec b, float t) { return a + (b - a) * t; }

// InputDecoderStable: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct InputDecoderStable {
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

enum class ProbeStateOrdered : uint16_t {
    Culled = 0,
    Draining = 2,
    Clean = 4,
    Ready = 6,
    Duplicate = 5,
    Resident = 7,
    Idle = 24,
    Resolved = 8,
    None = 9,
    Lost = 10,
    Ordered = 11,
    OneShot = 12,
    Unreliable = 13,
    Open = 26,
    Sequenced = 14,
    Interpolated = 15,
    Queued = 16,
    Stalled = 17,
    Sensor = 18,
    Corrected = 76,
    Awake = 20,
    Staged = 21,
    Late = 22,
    Kinematic = 23,
    Predicted = 25,
    Reliable = 100,
    Occluded = 27,
    Pending = 54,
    Retired = 28,
    Trigger = 29,
    Sleeping = 30,
    Muted = 31,
    Locked = 32
};
inline const char* toString(ProbeStateOrdered v) {
    switch (v) {
        case ProbeStateOrdered::Culled: return "Culled";
        case ProbeStateOrdered::Draining: return "Draining";
        case ProbeStateOrdered::Clean: return "Clean";
        case ProbeStateOrdered::Ready: return "Ready";
        case ProbeStateOrdered::Duplicate: return "Duplicate";
        case ProbeStateOrdered::Resident: return "Resident";
        case ProbeStateOrdered::Idle: return "Idle";
        case ProbeStateOrdered::Resolved: return "Resolved";
        case ProbeStateOrdered::None: return "None";
        case ProbeStateOrdered::Lost: return "Lost";
        case ProbeStateOrdered::Ordered: return "Ordered";
        case ProbeStateOrdered::OneShot: return "OneShot";
        case ProbeStateOrdered::Unreliable: return "Unreliable";
        case ProbeStateOrdered::Open: return "Open";
        case ProbeStateOrdered::Sequenced: return "Sequenced";
        case ProbeStateOrdered::Interpolated: return "Interpolated";
        case ProbeStateOrdered::Queued: return "Queued";
        case ProbeStateOrdered::Stalled: return "Stalled";
        case ProbeStateOrdered::Sensor: return "Sensor";
        case ProbeStateOrdered::Corrected: return "Corrected";
        case ProbeStateOrdered::Awake: return "Awake";
        case ProbeStateOrdered::Staged: return "Staged";
        case ProbeStateOrdered::Late: return "Late";
        case ProbeStateOrdered::Kinematic: return "Kinematic";
        case ProbeStateOrdered::Predicted: return "Predicted";
        case ProbeStateOrdered::Reliable: return "Reliable";
        case ProbeStateOrdered::Occluded: return "Occluded";
        case ProbeStateOrdered::Pending: return "Pending";
        case ProbeStateOrdered::Retired: return "Retired";
        case ProbeStateOrdered::Trigger: return "Trigger";
        case ProbeStateOrdered::Sleeping: return "Sleeping";
        case ProbeStateOrdered::Muted: return "Muted";
        case ProbeStateOrdered::Locked: return "Locked";
    }
    return "?";
}

// CursorLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemCursorLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveCursorLayout(ItemCursorLayout* items, size_t n, float avail, float gap = 2.0f) {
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

// BatchLayoutFast: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBatchLayoutFast { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBatchLayoutFast(ItemBatchLayoutFast* items, size_t n, float avail, float gap = 4.0f) {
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

// BoneDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct BoneDecoder {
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

enum class TileKind : uint16_t {
    OneShot = 0,
    Kinematic = 1,
    Unreliable = 2,
    Ordered = 12,
    Stalled = 16,
    Ducked = 5,
    Trigger = 6,
    Resident = 14,
    Ready = 32,
    Corrected = 18,
    Draining = 10,
    Sequenced = 11,
    None = 13,
    Retired = 26,
    Resolved = 15,
    Muted = 17,
    Shared = 19,
    Closed = 20,
    Sensor = 36,
    Evicted = 38,
    Active = 40,
    Acked = 21,
    Authoritative = 44,
    Culled = 92,
    Idle = 96,
    Interpolated = 25,
    Pending = 27,
    Unique = 28,
    Staged = 29,
    Awake = 30,
    Queued = 120,
    Open = 124,
    Visible = 33,
    Reliable = 34,
    Sleeping = 68,
    Looping = 35
};
inline const char* toString(TileKind v) {
    switch (v) {
        case TileKind::OneShot: return "OneShot";
        case TileKind::Kinematic: return "Kinematic";
        case TileKind::Unreliable: return "Unreliable";
        case TileKind::Ordered: return "Ordered";
        case TileKind::Stalled: return "Stalled";
        case TileKind::Ducked: return "Ducked";
        case TileKind::Trigger: return "Trigger";
        case TileKind::Resident: return "Resident";
        case TileKind::Ready: return "Ready";
        case TileKind::Corrected: return "Corrected";
        case TileKind::Draining: return "Draining";
        case TileKind::Sequenced: return "Sequenced";
        case TileKind::None: return "None";
        case TileKind::Retired: return "Retired";
        case TileKind::Resolved: return "Resolved";
        case TileKind::Muted: return "Muted";
        case TileKind::Shared: return "Shared";
        case TileKind::Closed: return "Closed";
        case TileKind::Sensor: return "Sensor";
        case TileKind::Evicted: return "Evicted";
        case TileKind::Active: return "Active";
        case TileKind::Acked: return "Acked";
        case TileKind::Authoritative: return "Authoritative";
        case TileKind::Culled: return "Culled";
        case TileKind::Idle: return "Idle";
        case TileKind::Interpolated: return "Interpolated";
        case TileKind::Pending: return "Pending";
        case TileKind::Unique: return "Unique";
        case TileKind::Staged: return "Staged";
        case TileKind::Awake: return "Awake";
        case TileKind::Queued: return "Queued";
        case TileKind::Open: return "Open";
        case TileKind::Visible: return "Visible";
        case TileKind::Reliable: return "Reliable";
        case TileKind::Sleeping: return "Sleeping";
        case TileKind::Looping: return "Looping";
    }
    return "?";
}

// BoneDecoderLite: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct BoneDecoderLite {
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

// EpochDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct EpochDecoder {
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

enum class IslandState : uint16_t {
    Culled = 0,
    Looping = 1,
    Open = 4,
    Lost = 12,
    Retired = 5,
    Late = 6,
    Ducked = 13,
    Resident = 7,
    Streaming = 16,
    Unique = 18,
    Evicted = 40,
    Resolved = 44,
    OneShot = 24,
    Sensor = 52,
    Corrected = 14,
    Visible = 15,
    Predicted = 32,
    Draining = 68,
    Faded = 36,
    Dynamic = 19,
    Shared = 20,
    Dirty = 84,
    Static = 22,
    Staged = 46,
    Pending = 48,
    Authoritative = 25,
    Awake = 26,
    Clean = 27,
    Muted = 112,
    Active = 29,
    Reliable = 30,
    Kinematic = 62,
    Sequenced = 33,
    Acked = 34,
    Duplicate = 136
};
inline const char* toString(IslandState v) {
    switch (v) {
        case IslandState::Culled: return "Culled";
        case IslandState::Looping: return "Looping";
        case IslandState::Open: return "Open";
        case IslandState::Lost: return "Lost";
        case IslandState::Retired: return "Retired";
        case IslandState::Late: return "Late";
        case IslandState::Ducked: return "Ducked";
        case IslandState::Resident: return "Resident";
        case IslandState::Streaming: return "Streaming";
        case IslandState::Unique: return "Unique";
        case IslandState::Evicted: return "Evicted";
        case IslandState::Resolved: return "Resolved";
        case IslandState::OneShot: return "OneShot";
        case IslandState::Sensor: return "Sensor";
        case IslandState::Corrected: return "Corrected";
        case IslandState::Visible: return "Visible";
        case IslandState::Predicted: return "Predicted";
        case IslandState::Draining: return "Draining";
        case IslandState::Faded: return "Faded";
        case IslandState::Dynamic: return "Dynamic";
        case IslandState::Shared: return "Shared";
        case IslandState::Dirty: return "Dirty";
        case IslandState::Static: return "Static";
        case IslandState::Staged: return "Staged";
        case IslandState::Pending: return "Pending";
        case IslandState::Authoritative: return "Authoritative";
        case IslandState::Awake: return "Awake";
        case IslandState::Clean: return "Clean";
        case IslandState::Muted: return "Muted";
        case IslandState::Active: return "Active";
        case IslandState::Reliable: return "Reliable";
        case IslandState::Kinematic: return "Kinematic";
        case IslandState::Sequenced: return "Sequenced";
        case IslandState::Acked: return "Acked";
        case IslandState::Duplicate: return "Duplicate";
    }
    return "?";
}

} // namespace ath::ui
