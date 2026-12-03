// src/ui/widgets/cursor_pool_00a9.inl
// ath engine 41.30-beta -- ui/widgets
#include <thread>
#include <cstdlib>
#include <memory>
#include <algorithm>
#include <vector>
#include "ath/audio/socket_reader_0049.h"
#include "ath/net/socket_registry_0058.h"

namespace ath::ui {

static constexpr const char* kBuild_00a9 = "41.30-beta";

// ContactLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemContactLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveContactLayout(ItemContactLayout* items, size_t n, float avail, float gap = 2.0f) {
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

enum class ReplicaKind : uint16_t {
    Queued = 0,
    Predicted = 4,
    Lost = 5,
    Ducked = 3,
    Acked = 16,
    Pending = 6,
    Ready = 7,
    Occluded = 8,
    Dynamic = 9,
    Stalled = 10,
    Corrected = 40,
    Resident = 11,
    Awake = 24,
    Evicted = 13,
    Active = 56,
    Locked = 30,
    Resolved = 32,
    Sensor = 68,
    Muted = 36,
    Late = 19,
    Interpolated = 41,
    Trigger = 42,
    Draining = 22,
    Retired = 46,
    Faded = 48,
    None = 100,
    Culled = 104,
    Staged = 54,
    Shared = 57,
    Streaming = 116,
    Looping = 60,
    Unique = 124
};
inline const char* toString(ReplicaKind v) {
    switch (v) {
        case ReplicaKind::Queued: return "Queued";
        case ReplicaKind::Predicted: return "Predicted";
        case ReplicaKind::Lost: return "Lost";
        case ReplicaKind::Ducked: return "Ducked";
        case ReplicaKind::Acked: return "Acked";
        case ReplicaKind::Pending: return "Pending";
        case ReplicaKind::Ready: return "Ready";
        case ReplicaKind::Occluded: return "Occluded";
        case ReplicaKind::Dynamic: return "Dynamic";
        case ReplicaKind::Stalled: return "Stalled";
        case ReplicaKind::Corrected: return "Corrected";
        case ReplicaKind::Resident: return "Resident";
        case ReplicaKind::Awake: return "Awake";
        case ReplicaKind::Evicted: return "Evicted";
        case ReplicaKind::Active: return "Active";
        case ReplicaKind::Locked: return "Locked";
        case ReplicaKind::Resolved: return "Resolved";
        case ReplicaKind::Sensor: return "Sensor";
        case ReplicaKind::Muted: return "Muted";
        case ReplicaKind::Late: return "Late";
        case ReplicaKind::Interpolated: return "Interpolated";
        case ReplicaKind::Trigger: return "Trigger";
        case ReplicaKind::Draining: return "Draining";
        case ReplicaKind::Retired: return "Retired";
        case ReplicaKind::Faded: return "Faded";
        case ReplicaKind::None: return "None";
        case ReplicaKind::Culled: return "Culled";
        case ReplicaKind::Staged: return "Staged";
        case ReplicaKind::Shared: return "Shared";
        case ReplicaKind::Streaming: return "Streaming";
        case ReplicaKind::Looping: return "Looping";
        case ReplicaKind::Unique: return "Unique";
    }
    return "?";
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

// GlyphLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemGlyphLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveGlyphLayout(ItemGlyphLayout* items, size_t n, float avail, float gap = 8.0f) {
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
