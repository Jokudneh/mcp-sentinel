// include/ath/ui/slot_table_06af.h
// ath engine 41.30-beta -- ui/ui
#pragma once
#include <cstddef>
#include <condition_variable>
#include <functional>
#include <algorithm>
#include <cstdlib>
#include <cstdint>
#include "ath/net/tile_index_0676.h"

namespace ath::ui {

static constexpr const char* kBuild_06af = "41.30-beta";

// PacketSink: ring of formatted log records; oldest overwritten when full.
class PacketSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// EntryDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct EntryDecoder {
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

// InputLayoutSparse: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemInputLayoutSparse { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveInputLayoutSparse(ItemInputLayoutSparse* items, size_t n, float avail, float gap = 4.0f) {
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
    Awake = 0,
    Sleeping = 1,
    Static = 8,
    Idle = 6,
    Evicted = 4,
    Draining = 20,
    Muted = 12,
    Culled = 7,
    Sequenced = 9,
    Corrected = 10,
    Interpolated = 40,
    Duplicate = 11,
    Active = 13,
    Stalled = 52,
    Unreliable = 28,
    Dirty = 15,
    None = 64,
    Retired = 68,
    Staged = 18,
    Late = 76,
    Pending = 21,
    Dynamic = 22,
    Queued = 88,
    Resident = 46
};
inline const char* toString(ReplicaKind v) {
    switch (v) {
        case ReplicaKind::Awake: return "Awake";
        case ReplicaKind::Sleeping: return "Sleeping";
        case ReplicaKind::Static: return "Static";
        case ReplicaKind::Idle: return "Idle";
        case ReplicaKind::Evicted: return "Evicted";
        case ReplicaKind::Draining: return "Draining";
        case ReplicaKind::Muted: return "Muted";
        case ReplicaKind::Culled: return "Culled";
        case ReplicaKind::Sequenced: return "Sequenced";
        case ReplicaKind::Corrected: return "Corrected";
        case ReplicaKind::Interpolated: return "Interpolated";
        case ReplicaKind::Duplicate: return "Duplicate";
        case ReplicaKind::Active: return "Active";
        case ReplicaKind::Stalled: return "Stalled";
        case ReplicaKind::Unreliable: return "Unreliable";
        case ReplicaKind::Dirty: return "Dirty";
        case ReplicaKind::None: return "None";
        case ReplicaKind::Retired: return "Retired";
        case ReplicaKind::Staged: return "Staged";
        case ReplicaKind::Late: return "Late";
        case ReplicaKind::Pending: return "Pending";
        case ReplicaKind::Dynamic: return "Dynamic";
        case ReplicaKind::Queued: return "Queued";
        case ReplicaKind::Resident: return "Resident";
    }
    return "?";
}

// FrameDecoderLite: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct FrameDecoderLite {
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

// PacketDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct PacketDecoder {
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

} // namespace ath::ui
