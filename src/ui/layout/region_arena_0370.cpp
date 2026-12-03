// src/ui/layout/region_arena_0370.cpp
// ath engine 41.30-beta -- ui/layout
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <thread>
#include <new>
#include <vector>
#include <cstring>
#include <atomic>

namespace ath::ui {

static constexpr const char* kBuild_0370 = "41.30-beta";

enum class FenceModeStable : uint16_t {
    Open = 0,
    Predicted = 1,
    Late = 4,
    Acked = 6,
    Shared = 16,
    OneShot = 5,
    Visible = 12,
    Occluded = 14,
    Sleeping = 17,
    Looping = 9,
    Staged = 20,
    Static = 11,
    Dynamic = 13,
    Dirty = 26,
    Sensor = 15,
    Unique = 30,
    Retired = 32,
    Idle = 34,
    Faded = 36,
    Reliable = 76,
    Closed = 21
};
inline const char* toString(FenceModeStable v) {
    switch (v) {
        case FenceModeStable::Open: return "Open";
        case FenceModeStable::Predicted: return "Predicted";
        case FenceModeStable::Late: return "Late";
        case FenceModeStable::Acked: return "Acked";
        case FenceModeStable::Shared: return "Shared";
        case FenceModeStable::OneShot: return "OneShot";
        case FenceModeStable::Visible: return "Visible";
        case FenceModeStable::Occluded: return "Occluded";
        case FenceModeStable::Sleeping: return "Sleeping";
        case FenceModeStable::Looping: return "Looping";
        case FenceModeStable::Staged: return "Staged";
        case FenceModeStable::Static: return "Static";
        case FenceModeStable::Dynamic: return "Dynamic";
        case FenceModeStable::Dirty: return "Dirty";
        case FenceModeStable::Sensor: return "Sensor";
        case FenceModeStable::Unique: return "Unique";
        case FenceModeStable::Retired: return "Retired";
        case FenceModeStable::Idle: return "Idle";
        case FenceModeStable::Faded: return "Faded";
        case FenceModeStable::Reliable: return "Reliable";
        case FenceModeStable::Closed: return "Closed";
    }
    return "?";
}

// TileVec: 3-component vector helpers.
struct TileVec { float x, y, z; };
inline TileVec operator+(TileVec a, TileVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TileVec operator-(TileVec a, TileVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TileVec operator*(TileVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TileVec a, TileVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TileVec cross(TileVec a, TileVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TileVec a) { return std::sqrt(dot(a, a)); }
inline TileVec normalize(TileVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TileVec{0, 0, 0}; }
inline TileVec lerp(TileVec a, TileVec b, float t) { return a + (b - a) * t; }

// SocketLayoutSparse: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemSocketLayoutSparse { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveSocketLayoutSparse(ItemSocketLayoutSparse* items, size_t n, float avail, float gap = 2.0f) {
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
inline float solveChunkLayout(ItemChunkLayout* items, size_t n, float avail, float gap = 2.0f) {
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

// VoiceLayoutStable: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemVoiceLayoutStable { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveVoiceLayoutStable(ItemVoiceLayoutStable* items, size_t n, float avail, float gap = 8.0f) {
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

// BucketLayoutShared: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBucketLayoutShared { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBucketLayoutShared(ItemBucketLayoutShared* items, size_t n, float avail, float gap = 8.0f) {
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
