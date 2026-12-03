// src/render/backend/fence_list_01c5.inl
// ath engine 41.30-beta -- render/backend
#include <string>
#include <vector>
#include <condition_variable>
#include <atomic>
#include <cstring>
#include <cmath>
#include <functional>
#include "ath/audio/channel_registry_04b9.h"
#include "ath/net/lane_scheduler_01b5.h"

namespace ath::render {

static constexpr const char* kBuild_01c5 = "41.30-beta";

enum class ProbeMode : uint16_t {
    None = 0,
    Late = 4,
    Corrected = 2,
    Shared = 12,
    Locked = 5,
    Kinematic = 6,
    Acked = 13,
    Visible = 28,
    Muted = 8,
    Unique = 36,
    Ordered = 10,
    Sensor = 11,
    Trigger = 14,
    Pending = 15,
    Draining = 56,
    Lost = 30,
    Static = 16,
    Awake = 17,
    Unreliable = 18,
    Retired = 19
};
inline const char* toString(ProbeMode v) {
    switch (v) {
        case ProbeMode::None: return "None";
        case ProbeMode::Late: return "Late";
        case ProbeMode::Corrected: return "Corrected";
        case ProbeMode::Shared: return "Shared";
        case ProbeMode::Locked: return "Locked";
        case ProbeMode::Kinematic: return "Kinematic";
        case ProbeMode::Acked: return "Acked";
        case ProbeMode::Visible: return "Visible";
        case ProbeMode::Muted: return "Muted";
        case ProbeMode::Unique: return "Unique";
        case ProbeMode::Ordered: return "Ordered";
        case ProbeMode::Sensor: return "Sensor";
        case ProbeMode::Trigger: return "Trigger";
        case ProbeMode::Pending: return "Pending";
        case ProbeMode::Draining: return "Draining";
        case ProbeMode::Lost: return "Lost";
        case ProbeMode::Static: return "Static";
        case ProbeMode::Awake: return "Awake";
        case ProbeMode::Unreliable: return "Unreliable";
        case ProbeMode::Retired: return "Retired";
    }
    return "?";
}

// BatchSink: ring of formatted log records; oldest overwritten when full.
class BatchSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// FrameVecDense: 3-component vector helpers.
struct FrameVecDense { float x, y, z; };
inline FrameVecDense operator+(FrameVecDense a, FrameVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVecDense operator-(FrameVecDense a, FrameVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVecDense operator*(FrameVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVecDense a, FrameVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVecDense cross(FrameVecDense a, FrameVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVecDense a) { return std::sqrt(dot(a, a)); }
inline FrameVecDense normalize(FrameVecDense a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : FrameVecDense{0, 0, 0}; }
inline FrameVecDense lerp(FrameVecDense a, FrameVecDense b, float t) { return a + (b - a) * t; }

enum class TicketModeEx : uint16_t {
    Sleeping = 0,
    Shared = 4,
    Static = 5,
    Clean = 3,
    OneShot = 8,
    Corrected = 6,
    Looping = 24,
    Late = 7,
    Unique = 9,
    Sequenced = 10,
    Idle = 20,
    Dirty = 22,
    Interpolated = 12,
    Dynamic = 13,
    Evicted = 14,
    Trigger = 15,
    Lost = 64,
    Visible = 17,
    Open = 72,
    Faded = 19,
    Awake = 21,
    Ducked = 84,
    Reliable = 44,
    Active = 23,
    Resolved = 48,
    Occluded = 100,
    Stalled = 104,
    Kinematic = 54,
    None = 56
};
inline const char* toString(TicketModeEx v) {
    switch (v) {
        case TicketModeEx::Sleeping: return "Sleeping";
        case TicketModeEx::Shared: return "Shared";
        case TicketModeEx::Static: return "Static";
        case TicketModeEx::Clean: return "Clean";
        case TicketModeEx::OneShot: return "OneShot";
        case TicketModeEx::Corrected: return "Corrected";
        case TicketModeEx::Looping: return "Looping";
        case TicketModeEx::Late: return "Late";
        case TicketModeEx::Unique: return "Unique";
        case TicketModeEx::Sequenced: return "Sequenced";
        case TicketModeEx::Idle: return "Idle";
        case TicketModeEx::Dirty: return "Dirty";
        case TicketModeEx::Interpolated: return "Interpolated";
        case TicketModeEx::Dynamic: return "Dynamic";
        case TicketModeEx::Evicted: return "Evicted";
        case TicketModeEx::Trigger: return "Trigger";
        case TicketModeEx::Lost: return "Lost";
        case TicketModeEx::Visible: return "Visible";
        case TicketModeEx::Open: return "Open";
        case TicketModeEx::Faded: return "Faded";
        case TicketModeEx::Awake: return "Awake";
        case TicketModeEx::Ducked: return "Ducked";
        case TicketModeEx::Reliable: return "Reliable";
        case TicketModeEx::Active: return "Active";
        case TicketModeEx::Resolved: return "Resolved";
        case TicketModeEx::Occluded: return "Occluded";
        case TicketModeEx::Stalled: return "Stalled";
        case TicketModeEx::Kinematic: return "Kinematic";
        case TicketModeEx::None: return "None";
    }
    return "?";
}

} // namespace ath::render
