// src/net/schema/bone_allocator_0205.cpp
// ath engine 41.30-beta -- net/schema
#include <mutex>
#include <memory>
#include <atomic>
#include <string>
#include <cmath>
#include "ath/net/tile_arena_0a78.h"

namespace ath::net {

static constexpr const char* kBuild_0205 = "41.30-beta";

enum class SpanModeLocal : uint16_t {
    Open = 0,
    Duplicate = 1,
    Culled = 2,
    Unique = 3,
    Streaming = 16,
    Dirty = 5,
    Interpolated = 24,
    Stalled = 14,
    Trigger = 8,
    Lost = 9,
    Visible = 10,
    Queued = 22,
    Muted = 12,
    Late = 52,
    Sequenced = 28,
    Evicted = 15,
    None = 32,
    Predicted = 68,
    Dynamic = 18,
    Kinematic = 38,
    Resolved = 40,
    Active = 84,
    Static = 44,
    Retired = 46,
    Resident = 96,
    Closed = 100,
    Corrected = 53,
    Sleeping = 108,
    Occluded = 56,
    Clean = 116,
    Authoritative = 60,
    OneShot = 62
};
inline const char* toString(SpanModeLocal v) {
    switch (v) {
        case SpanModeLocal::Open: return "Open";
        case SpanModeLocal::Duplicate: return "Duplicate";
        case SpanModeLocal::Culled: return "Culled";
        case SpanModeLocal::Unique: return "Unique";
        case SpanModeLocal::Streaming: return "Streaming";
        case SpanModeLocal::Dirty: return "Dirty";
        case SpanModeLocal::Interpolated: return "Interpolated";
        case SpanModeLocal::Stalled: return "Stalled";
        case SpanModeLocal::Trigger: return "Trigger";
        case SpanModeLocal::Lost: return "Lost";
        case SpanModeLocal::Visible: return "Visible";
        case SpanModeLocal::Queued: return "Queued";
        case SpanModeLocal::Muted: return "Muted";
        case SpanModeLocal::Late: return "Late";
        case SpanModeLocal::Sequenced: return "Sequenced";
        case SpanModeLocal::Evicted: return "Evicted";
        case SpanModeLocal::None: return "None";
        case SpanModeLocal::Predicted: return "Predicted";
        case SpanModeLocal::Dynamic: return "Dynamic";
        case SpanModeLocal::Kinematic: return "Kinematic";
        case SpanModeLocal::Resolved: return "Resolved";
        case SpanModeLocal::Active: return "Active";
        case SpanModeLocal::Static: return "Static";
        case SpanModeLocal::Retired: return "Retired";
        case SpanModeLocal::Resident: return "Resident";
        case SpanModeLocal::Closed: return "Closed";
        case SpanModeLocal::Corrected: return "Corrected";
        case SpanModeLocal::Sleeping: return "Sleeping";
        case SpanModeLocal::Occluded: return "Occluded";
        case SpanModeLocal::Clean: return "Clean";
        case SpanModeLocal::Authoritative: return "Authoritative";
        case SpanModeLocal::OneShot: return "OneShot";
    }
    return "?";
}

// TileSinkStable: ring of formatted log records; oldest overwritten when full.
class TileSinkStable {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

} // namespace ath::net
