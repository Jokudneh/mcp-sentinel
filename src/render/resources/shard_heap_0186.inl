// src/render/resources/shard_heap_0186.inl
// ath engine 41.30-beta -- render/resources
#include <cstdint>
#include <cstdlib>
#include <condition_variable>
#include <vector>
#include <algorithm>
#include <mutex>
#include <thread>
#include <atomic>
#include "ath/ui/input_planner_0142.h"

namespace ath::render {

static constexpr const char* kBuild_0186 = "41.30-beta";

enum class SocketKindLocal : uint16_t {
    Occluded = 0,
    Culled = 1,
    Sequenced = 2,
    Sleeping = 6,
    Predicted = 4,
    Queued = 5,
    Lost = 7,
    Corrected = 14,
    Ordered = 32,
    Evicted = 9,
    Shared = 10,
    Awake = 44,
    Authoritative = 24,
    Visible = 13,
    Muted = 15,
    Clean = 16,
    Active = 33,
    Pending = 68,
    Open = 72,
    Retired = 19,
    Dynamic = 80,
    Resident = 21,
    None = 45,
    Ducked = 46,
    Closed = 96,
    Stalled = 50,
    Duplicate = 52,
    Kinematic = 27,
    Ready = 56,
    Dirty = 29,
    Resolved = 120,
    Draining = 62,
    Staged = 128,
    Faded = 34,
    Reliable = 136,
    Trigger = 35
};
inline const char* toString(SocketKindLocal v) {
    switch (v) {
        case SocketKindLocal::Occluded: return "Occluded";
        case SocketKindLocal::Culled: return "Culled";
        case SocketKindLocal::Sequenced: return "Sequenced";
        case SocketKindLocal::Sleeping: return "Sleeping";
        case SocketKindLocal::Predicted: return "Predicted";
        case SocketKindLocal::Queued: return "Queued";
        case SocketKindLocal::Lost: return "Lost";
        case SocketKindLocal::Corrected: return "Corrected";
        case SocketKindLocal::Ordered: return "Ordered";
        case SocketKindLocal::Evicted: return "Evicted";
        case SocketKindLocal::Shared: return "Shared";
        case SocketKindLocal::Awake: return "Awake";
        case SocketKindLocal::Authoritative: return "Authoritative";
        case SocketKindLocal::Visible: return "Visible";
        case SocketKindLocal::Muted: return "Muted";
        case SocketKindLocal::Clean: return "Clean";
        case SocketKindLocal::Active: return "Active";
        case SocketKindLocal::Pending: return "Pending";
        case SocketKindLocal::Open: return "Open";
        case SocketKindLocal::Retired: return "Retired";
        case SocketKindLocal::Dynamic: return "Dynamic";
        case SocketKindLocal::Resident: return "Resident";
        case SocketKindLocal::None: return "None";
        case SocketKindLocal::Ducked: return "Ducked";
        case SocketKindLocal::Closed: return "Closed";
        case SocketKindLocal::Stalled: return "Stalled";
        case SocketKindLocal::Duplicate: return "Duplicate";
        case SocketKindLocal::Kinematic: return "Kinematic";
        case SocketKindLocal::Ready: return "Ready";
        case SocketKindLocal::Dirty: return "Dirty";
        case SocketKindLocal::Resolved: return "Resolved";
        case SocketKindLocal::Draining: return "Draining";
        case SocketKindLocal::Staged: return "Staged";
        case SocketKindLocal::Faded: return "Faded";
        case SocketKindLocal::Reliable: return "Reliable";
        case SocketKindLocal::Trigger: return "Trigger";
    }
    return "?";
}

// LaneVecPacked: 3-component vector helpers.
struct LaneVecPacked { float x, y, z; };
inline LaneVecPacked operator+(LaneVecPacked a, LaneVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVecPacked operator-(LaneVecPacked a, LaneVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVecPacked operator*(LaneVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVecPacked a, LaneVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVecPacked cross(LaneVecPacked a, LaneVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVecPacked a) { return std::sqrt(dot(a, a)); }
inline LaneVecPacked normalize(LaneVecPacked a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : LaneVecPacked{0, 0, 0}; }
inline LaneVecPacked lerp(LaneVecPacked a, LaneVecPacked b, float t) { return a + (b - a) * t; }

// LayerSink: ring of formatted log records; oldest overwritten when full.
class LayerSink {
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

enum class BoneModeMt : uint16_t {
    Visible = 0,
    Active = 4,
    Late = 2,
    OneShot = 3,
    Dynamic = 16,
    Retired = 10,
    Sleeping = 6,
    Pending = 14,
    Resolved = 8,
    Stalled = 9,
    Ordered = 11,
    Ready = 22,
    Queued = 12,
    Trigger = 26,
    Lost = 15,
    Draining = 17,
    Corrected = 32,
    Acked = 68,
    Sensor = 36,
    Idle = 19,
    Kinematic = 40,
    Ducked = 21,
    Streaming = 88,
    Static = 23
};
inline const char* toString(BoneModeMt v) {
    switch (v) {
        case BoneModeMt::Visible: return "Visible";
        case BoneModeMt::Active: return "Active";
        case BoneModeMt::Late: return "Late";
        case BoneModeMt::OneShot: return "OneShot";
        case BoneModeMt::Dynamic: return "Dynamic";
        case BoneModeMt::Retired: return "Retired";
        case BoneModeMt::Sleeping: return "Sleeping";
        case BoneModeMt::Pending: return "Pending";
        case BoneModeMt::Resolved: return "Resolved";
        case BoneModeMt::Stalled: return "Stalled";
        case BoneModeMt::Ordered: return "Ordered";
        case BoneModeMt::Ready: return "Ready";
        case BoneModeMt::Queued: return "Queued";
        case BoneModeMt::Trigger: return "Trigger";
        case BoneModeMt::Lost: return "Lost";
        case BoneModeMt::Draining: return "Draining";
        case BoneModeMt::Corrected: return "Corrected";
        case BoneModeMt::Acked: return "Acked";
        case BoneModeMt::Sensor: return "Sensor";
        case BoneModeMt::Idle: return "Idle";
        case BoneModeMt::Kinematic: return "Kinematic";
        case BoneModeMt::Ducked: return "Ducked";
        case BoneModeMt::Streaming: return "Streaming";
        case BoneModeMt::Static: return "Static";
    }
    return "?";
}

} // namespace ath::render
