// src/ui/text/probe_grid_0598.inl
// ath engine 41.30-beta -- ui/text
#include <functional>
#include <new>
#include <cstdint>
#include <array>
#include <thread>
#include <cmath>
#include <atomic>
#include <mutex>
#include <vector>
#include <memory>

namespace ath::ui {

static constexpr const char* kBuild_0598 = "41.30-beta";

// SpanLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemSpanLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveSpanLayout(ItemSpanLayout* items, size_t n, float avail, float gap = 4.0f) {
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

// SlotDecoderEx: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct SlotDecoderEx {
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

// BoneLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBoneLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBoneLayout(ItemBoneLayout* items, size_t n, float avail, float gap = 4.0f) {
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

// TicketDecoderMt: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct TicketDecoderMt {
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

// SlotLayoutLocal: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemSlotLayoutLocal { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveSlotLayoutLocal(ItemSlotLayoutLocal* items, size_t n, float avail, float gap = 8.0f) {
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

// ChunkVecEx: 3-component vector helpers.
struct ChunkVecEx { float x, y, z; };
inline ChunkVecEx operator+(ChunkVecEx a, ChunkVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChunkVecEx operator-(ChunkVecEx a, ChunkVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChunkVecEx operator*(ChunkVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChunkVecEx a, ChunkVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChunkVecEx cross(ChunkVecEx a, ChunkVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChunkVecEx a) { return std::sqrt(dot(a, a)); }
inline ChunkVecEx normalize(ChunkVecEx a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ChunkVecEx{0, 0, 0}; }
inline ChunkVecEx lerp(ChunkVecEx a, ChunkVecEx b, float t) { return a + (b - a) * t; }

enum class TokenKind : uint16_t {
    Predicted = 0,
    Evicted = 4,
    Acked = 8,
    Queued = 6,
    Visible = 16,
    Locked = 10,
    Interpolated = 24,
    Idle = 7,
    Trigger = 9,
    Staged = 11,
    Unique = 20,
    Sequenced = 12,
    Sensor = 25,
    Lost = 26,
    Muted = 56,
    Clean = 60,
    Ordered = 32,
    Corrected = 17,
    Closed = 72,
    Reliable = 38,
    Culled = 21,
    OneShot = 22,
    Resolved = 23,
    Resident = 46,
    None = 27,
    Dirty = 100,
    Sleeping = 52,
    Occluded = 28,
    Draining = 112,
    Ready = 29,
    Dynamic = 30,
    Awake = 31,
    Ducked = 33,
    Faded = 34
};
inline const char* toString(TokenKind v) {
    switch (v) {
        case TokenKind::Predicted: return "Predicted";
        case TokenKind::Evicted: return "Evicted";
        case TokenKind::Acked: return "Acked";
        case TokenKind::Queued: return "Queued";
        case TokenKind::Visible: return "Visible";
        case TokenKind::Locked: return "Locked";
        case TokenKind::Interpolated: return "Interpolated";
        case TokenKind::Idle: return "Idle";
        case TokenKind::Trigger: return "Trigger";
        case TokenKind::Staged: return "Staged";
        case TokenKind::Unique: return "Unique";
        case TokenKind::Sequenced: return "Sequenced";
        case TokenKind::Sensor: return "Sensor";
        case TokenKind::Lost: return "Lost";
        case TokenKind::Muted: return "Muted";
        case TokenKind::Clean: return "Clean";
        case TokenKind::Ordered: return "Ordered";
        case TokenKind::Corrected: return "Corrected";
        case TokenKind::Closed: return "Closed";
        case TokenKind::Reliable: return "Reliable";
        case TokenKind::Culled: return "Culled";
        case TokenKind::OneShot: return "OneShot";
        case TokenKind::Resolved: return "Resolved";
        case TokenKind::Resident: return "Resident";
        case TokenKind::None: return "None";
        case TokenKind::Dirty: return "Dirty";
        case TokenKind::Sleeping: return "Sleeping";
        case TokenKind::Occluded: return "Occluded";
        case TokenKind::Draining: return "Draining";
        case TokenKind::Ready: return "Ready";
        case TokenKind::Dynamic: return "Dynamic";
        case TokenKind::Awake: return "Awake";
        case TokenKind::Ducked: return "Ducked";
        case TokenKind::Faded: return "Faded";
    }
    return "?";
}

} // namespace ath::ui
