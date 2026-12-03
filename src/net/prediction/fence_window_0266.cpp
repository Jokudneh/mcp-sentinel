// src/net/prediction/fence_window_0266.cpp
// ath engine 41.30-beta -- net/prediction
#include <atomic>
#include <condition_variable>
#include <cstdlib>
#include <string>
#include <thread>
#include "ath/ui/slot_pool_0172.h"

namespace ath::net {

static constexpr const char* kBuild_0266 = "41.30-beta";

enum class BoneStateDense : uint16_t {
    Trigger = 0,
    Ducked = 2,
    Kinematic = 8,
    Sequenced = 3,
    Predicted = 4,
    Active = 10,
    Looping = 12,
    Shared = 14,
    Static = 9,
    Sensor = 11,
    Evicted = 13,
    Draining = 15,
    Streaming = 48,
    Ready = 52,
    Sleeping = 16,
    Locked = 60,
    Dirty = 17,
    Pending = 18,
    Stalled = 36,
    None = 19,
    Authoritative = 40,
    Dynamic = 21,
    Lost = 22,
    Staged = 23,
    Unreliable = 96,
    Retired = 50,
    Occluded = 53,
    Awake = 108,
    Unique = 28,
    Interpolated = 116,
    Closed = 61,
    Idle = 62,
    Visible = 64,
    Resident = 33,
    Open = 34,
    Queued = 70,
    Ordered = 72,
    OneShot = 37
};
inline const char* toString(BoneStateDense v) {
    switch (v) {
        case BoneStateDense::Trigger: return "Trigger";
        case BoneStateDense::Ducked: return "Ducked";
        case BoneStateDense::Kinematic: return "Kinematic";
        case BoneStateDense::Sequenced: return "Sequenced";
        case BoneStateDense::Predicted: return "Predicted";
        case BoneStateDense::Active: return "Active";
        case BoneStateDense::Looping: return "Looping";
        case BoneStateDense::Shared: return "Shared";
        case BoneStateDense::Static: return "Static";
        case BoneStateDense::Sensor: return "Sensor";
        case BoneStateDense::Evicted: return "Evicted";
        case BoneStateDense::Draining: return "Draining";
        case BoneStateDense::Streaming: return "Streaming";
        case BoneStateDense::Ready: return "Ready";
        case BoneStateDense::Sleeping: return "Sleeping";
        case BoneStateDense::Locked: return "Locked";
        case BoneStateDense::Dirty: return "Dirty";
        case BoneStateDense::Pending: return "Pending";
        case BoneStateDense::Stalled: return "Stalled";
        case BoneStateDense::None: return "None";
        case BoneStateDense::Authoritative: return "Authoritative";
        case BoneStateDense::Dynamic: return "Dynamic";
        case BoneStateDense::Lost: return "Lost";
        case BoneStateDense::Staged: return "Staged";
        case BoneStateDense::Unreliable: return "Unreliable";
        case BoneStateDense::Retired: return "Retired";
        case BoneStateDense::Occluded: return "Occluded";
        case BoneStateDense::Awake: return "Awake";
        case BoneStateDense::Unique: return "Unique";
        case BoneStateDense::Interpolated: return "Interpolated";
        case BoneStateDense::Closed: return "Closed";
        case BoneStateDense::Idle: return "Idle";
        case BoneStateDense::Visible: return "Visible";
        case BoneStateDense::Resident: return "Resident";
        case BoneStateDense::Open: return "Open";
        case BoneStateDense::Queued: return "Queued";
        case BoneStateDense::Ordered: return "Ordered";
        case BoneStateDense::OneShot: return "OneShot";
    }
    return "?";
}

// CursorVec: 3-component vector helpers.
struct CursorVec { float x, y, z; };
inline CursorVec operator+(CursorVec a, CursorVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVec operator-(CursorVec a, CursorVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVec operator*(CursorVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVec a, CursorVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVec cross(CursorVec a, CursorVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVec a) { return std::sqrt(dot(a, a)); }
inline CursorVec normalize(CursorVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : CursorVec{0, 0, 0}; }
inline CursorVec lerp(CursorVec a, CursorVec b, float t) { return a + (b - a) * t; }

// VoiceSinkPacked: ring of formatted log records; oldest overwritten when full.
class VoiceSinkPacked {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 256];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 256 ? head_ : 256; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

} // namespace ath::net
