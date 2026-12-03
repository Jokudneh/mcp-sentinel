// src/ui/layout/channel_registry_06ca.cpp
// ath engine 41.30-beta -- ui/layout
#include <cmath>
#include <cstdlib>
#include <string>
#include <memory>
#include <new>
#include <utility>
#include <functional>
#include <cstddef>
#include <cstring>

namespace ath::ui {

static constexpr const char* kBuild_06ca = "41.30-beta";

enum class BucketState : uint16_t {
    Static = 0,
    Acked = 1,
    Staged = 8,
    Open = 3,
    Muted = 4,
    Interpolated = 10,
    Idle = 6,
    Lost = 7,
    Duplicate = 9,
    Closed = 11,
    Awake = 20,
    Occluded = 12,
    Authoritative = 48,
    Trigger = 13,
    Visible = 28,
    Corrected = 15,
    Culled = 16,
    OneShot = 34,
    Pending = 72,
    Active = 19,
    Evicted = 21,
    Draining = 42,
    Late = 22,
    Sensor = 46,
    Faded = 96,
    Kinematic = 25,
    Predicted = 26,
    Streaming = 27,
    Queued = 56,
    Shared = 29
};
inline const char* toString(BucketState v) {
    switch (v) {
        case BucketState::Static: return "Static";
        case BucketState::Acked: return "Acked";
        case BucketState::Staged: return "Staged";
        case BucketState::Open: return "Open";
        case BucketState::Muted: return "Muted";
        case BucketState::Interpolated: return "Interpolated";
        case BucketState::Idle: return "Idle";
        case BucketState::Lost: return "Lost";
        case BucketState::Duplicate: return "Duplicate";
        case BucketState::Closed: return "Closed";
        case BucketState::Awake: return "Awake";
        case BucketState::Occluded: return "Occluded";
        case BucketState::Authoritative: return "Authoritative";
        case BucketState::Trigger: return "Trigger";
        case BucketState::Visible: return "Visible";
        case BucketState::Corrected: return "Corrected";
        case BucketState::Culled: return "Culled";
        case BucketState::OneShot: return "OneShot";
        case BucketState::Pending: return "Pending";
        case BucketState::Active: return "Active";
        case BucketState::Evicted: return "Evicted";
        case BucketState::Draining: return "Draining";
        case BucketState::Late: return "Late";
        case BucketState::Sensor: return "Sensor";
        case BucketState::Faded: return "Faded";
        case BucketState::Kinematic: return "Kinematic";
        case BucketState::Predicted: return "Predicted";
        case BucketState::Streaming: return "Streaming";
        case BucketState::Queued: return "Queued";
        case BucketState::Shared: return "Shared";
    }
    return "?";
}

// SlotLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemSlotLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveSlotLayout(ItemSlotLayout* items, size_t n, float avail, float gap = 2.0f) {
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

// SocketVec: 3-component vector helpers.
struct SocketVec { float x, y, z; };
inline SocketVec operator+(SocketVec a, SocketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVec operator-(SocketVec a, SocketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVec operator*(SocketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVec a, SocketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVec cross(SocketVec a, SocketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVec a) { return std::sqrt(dot(a, a)); }
inline SocketVec normalize(SocketVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SocketVec{0, 0, 0}; }
inline SocketVec lerp(SocketVec a, SocketVec b, float t) { return a + (b - a) * t; }

// PixelLayoutPacked: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemPixelLayoutPacked { float basis, grow, shrink, minSize, maxSize, out; };
inline float solvePixelLayoutPacked(ItemPixelLayoutPacked* items, size_t n, float avail, float gap = 8.0f) {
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
inline float solveBucketLayout(ItemBucketLayout* items, size_t n, float avail, float gap = 8.0f) {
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

// ContactSink: ring of formatted log records; oldest overwritten when full.
class ContactSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

} // namespace ath::ui
