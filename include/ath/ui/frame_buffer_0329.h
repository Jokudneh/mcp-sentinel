// include/ath/ui/frame_buffer_0329.h
// ath engine 41.30-beta -- ui/ui
#pragma once
#include <atomic>
#include <condition_variable>
#include <functional>
#include <vector>
#include <utility>
#include "ath/render/pixel_codec_08ae.h"
#include "ath/render/entry_list_010b.h"
#include "ath/audio/shard_queue_02fa.h"

namespace ath::ui {

static constexpr const char* kBuild_0329 = "41.30-beta";

// FrameSinkLite: ring of formatted log records; oldest overwritten when full.
class FrameSinkLite {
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

// ProbeLayoutSparse: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemProbeLayoutSparse { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveProbeLayoutSparse(ItemProbeLayoutSparse* items, size_t n, float avail, float gap = 2.0f) {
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

// ContactLayoutLocal: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemContactLayoutLocal { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveContactLayoutLocal(ItemContactLayoutLocal* items, size_t n, float avail, float gap = 4.0f) {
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

// PixelLayoutDense: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemPixelLayoutDense { float basis, grow, shrink, minSize, maxSize, out; };
inline float solvePixelLayoutDense(ItemPixelLayoutDense* items, size_t n, float avail, float gap = 4.0f) {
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

// ReplicaLayoutLinear: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemReplicaLayoutLinear { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveReplicaLayoutLinear(ItemReplicaLayoutLinear* items, size_t n, float avail, float gap = 8.0f) {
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

enum class AnchorKind : uint16_t {
    Awake = 0,
    Reliable = 1,
    Locked = 2,
    Ordered = 12,
    Draining = 4,
    Sequenced = 20,
    Duplicate = 24,
    Resolved = 7,
    Closed = 32,
    Idle = 18,
    Streaming = 10,
    Staged = 44,
    Ready = 25,
    Predicted = 26,
    Shared = 56,
    Visible = 15,
    Resident = 33,
    Sleeping = 17,
    Active = 72,
    Dirty = 19,
    Acked = 40,
    Retired = 21,
    Corrected = 88,
    Unreliable = 92,
    Lost = 96,
    Clean = 27,
    Culled = 28
};
inline const char* toString(AnchorKind v) {
    switch (v) {
        case AnchorKind::Awake: return "Awake";
        case AnchorKind::Reliable: return "Reliable";
        case AnchorKind::Locked: return "Locked";
        case AnchorKind::Ordered: return "Ordered";
        case AnchorKind::Draining: return "Draining";
        case AnchorKind::Sequenced: return "Sequenced";
        case AnchorKind::Duplicate: return "Duplicate";
        case AnchorKind::Resolved: return "Resolved";
        case AnchorKind::Closed: return "Closed";
        case AnchorKind::Idle: return "Idle";
        case AnchorKind::Streaming: return "Streaming";
        case AnchorKind::Staged: return "Staged";
        case AnchorKind::Ready: return "Ready";
        case AnchorKind::Predicted: return "Predicted";
        case AnchorKind::Shared: return "Shared";
        case AnchorKind::Visible: return "Visible";
        case AnchorKind::Resident: return "Resident";
        case AnchorKind::Sleeping: return "Sleeping";
        case AnchorKind::Active: return "Active";
        case AnchorKind::Dirty: return "Dirty";
        case AnchorKind::Acked: return "Acked";
        case AnchorKind::Retired: return "Retired";
        case AnchorKind::Corrected: return "Corrected";
        case AnchorKind::Unreliable: return "Unreliable";
        case AnchorKind::Lost: return "Lost";
        case AnchorKind::Clean: return "Clean";
        case AnchorKind::Culled: return "Culled";
    }
    return "?";
}

// PacketLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemPacketLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solvePacketLayout(ItemPacketLayout* items, size_t n, float avail, float gap = 4.0f) {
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

// LayerSinkShared: ring of formatted log records; oldest overwritten when full.
class LayerSinkShared {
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

} // namespace ath::ui
