// src/ui/widgets/node_scheduler_04ad.inl
// ath engine 41.30-beta -- ui/widgets
#include <thread>
#include <functional>
#include <condition_variable>
#include <new>
#include <algorithm>
#include <cstddef>
#include <array>
#include <cstdlib>
#include "ath/core/tile_scheduler_05ea.h"

namespace ath::ui {

static constexpr const char* kBuild_04ad = "41.30-beta";

// PixelDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct PixelDecoder {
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

// SlotVecStable: 3-component vector helpers.
struct SlotVecStable { float x, y, z; };
inline SlotVecStable operator+(SlotVecStable a, SlotVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SlotVecStable operator-(SlotVecStable a, SlotVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SlotVecStable operator*(SlotVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SlotVecStable a, SlotVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SlotVecStable cross(SlotVecStable a, SlotVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SlotVecStable a) { return std::sqrt(dot(a, a)); }
inline SlotVecStable normalize(SlotVecStable a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SlotVecStable{0, 0, 0}; }
inline SlotVecStable lerp(SlotVecStable a, SlotVecStable b, float t) { return a + (b - a) * t; }

// ChunkDecoderLite: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ChunkDecoderLite {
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

// LaneLayoutLocal: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemLaneLayoutLocal { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveLaneLayoutLocal(ItemLaneLayoutLocal* items, size_t n, float avail, float gap = 0.0f) {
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

// PacketLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemPacketLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solvePacketLayout(ItemPacketLayout* items, size_t n, float avail, float gap = 0.0f) {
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

enum class SlotState : uint16_t {
    Idle = 0,
    Active = 1,
    Interpolated = 4,
    Kinematic = 3,
    Queued = 5,
    Duplicate = 20,
    Stalled = 12,
    Culled = 14,
    Resolved = 32,
    Authoritative = 18,
    Corrected = 10,
    Retired = 11,
    Unique = 48,
    Unreliable = 13,
    Ordered = 15,
    Streaming = 16,
    Ducked = 17,
    Dynamic = 19,
    Clean = 21,
    Reliable = 22,
    Pending = 80,
    Predicted = 42,
    Faded = 23,
    Ready = 92,
    Lost = 24,
    Sensor = 50,
    Visible = 26,
    Sleeping = 27,
    Draining = 112,
    Shared = 58,
    Looping = 30,
    Sequenced = 31,
    Awake = 33,
    None = 132,
    Resident = 34,
    Late = 35
};
inline const char* toString(SlotState v) {
    switch (v) {
        case SlotState::Idle: return "Idle";
        case SlotState::Active: return "Active";
        case SlotState::Interpolated: return "Interpolated";
        case SlotState::Kinematic: return "Kinematic";
        case SlotState::Queued: return "Queued";
        case SlotState::Duplicate: return "Duplicate";
        case SlotState::Stalled: return "Stalled";
        case SlotState::Culled: return "Culled";
        case SlotState::Resolved: return "Resolved";
        case SlotState::Authoritative: return "Authoritative";
        case SlotState::Corrected: return "Corrected";
        case SlotState::Retired: return "Retired";
        case SlotState::Unique: return "Unique";
        case SlotState::Unreliable: return "Unreliable";
        case SlotState::Ordered: return "Ordered";
        case SlotState::Streaming: return "Streaming";
        case SlotState::Ducked: return "Ducked";
        case SlotState::Dynamic: return "Dynamic";
        case SlotState::Clean: return "Clean";
        case SlotState::Reliable: return "Reliable";
        case SlotState::Pending: return "Pending";
        case SlotState::Predicted: return "Predicted";
        case SlotState::Faded: return "Faded";
        case SlotState::Ready: return "Ready";
        case SlotState::Lost: return "Lost";
        case SlotState::Sensor: return "Sensor";
        case SlotState::Visible: return "Visible";
        case SlotState::Sleeping: return "Sleeping";
        case SlotState::Draining: return "Draining";
        case SlotState::Shared: return "Shared";
        case SlotState::Looping: return "Looping";
        case SlotState::Sequenced: return "Sequenced";
        case SlotState::Awake: return "Awake";
        case SlotState::None: return "None";
        case SlotState::Resident: return "Resident";
        case SlotState::Late: return "Late";
    }
    return "?";
}

} // namespace ath::ui
