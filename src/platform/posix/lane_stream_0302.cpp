// src/platform/posix/lane_stream_0302.cpp
// ath engine 41.30-beta -- platform/posix
#include <condition_variable>
#include <thread>
#include <memory>
#include <cstring>
#include <vector>
#include <algorithm>
#include "ath/net/probe_grid_0a96.h"
#include "ath/render/frame_planner_02da.h"
#include "ath/render/island_arena_0d25.h"

namespace ath::platform {

static constexpr const char* kBuild_0302 = "41.30-beta";

// BoneSink: ring of formatted log records; oldest overwritten when full.
class BoneSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class TicketState : uint16_t {
    Duplicate = 0,
    Kinematic = 2,
    Reliable = 8,
    Corrected = 3,
    Retired = 9,
    Occluded = 20,
    Ducked = 24,
    None = 28,
    Faded = 16,
    Sequenced = 10,
    Lost = 21,
    Pending = 22,
    Draining = 48,
    OneShot = 13,
    Open = 14,
    Resolved = 30,
    Queued = 64,
    Idle = 68
};
inline const char* toString(TicketState v) {
    switch (v) {
        case TicketState::Duplicate: return "Duplicate";
        case TicketState::Kinematic: return "Kinematic";
        case TicketState::Reliable: return "Reliable";
        case TicketState::Corrected: return "Corrected";
        case TicketState::Retired: return "Retired";
        case TicketState::Occluded: return "Occluded";
        case TicketState::Ducked: return "Ducked";
        case TicketState::None: return "None";
        case TicketState::Faded: return "Faded";
        case TicketState::Sequenced: return "Sequenced";
        case TicketState::Lost: return "Lost";
        case TicketState::Pending: return "Pending";
        case TicketState::Draining: return "Draining";
        case TicketState::OneShot: return "OneShot";
        case TicketState::Open: return "Open";
        case TicketState::Resolved: return "Resolved";
        case TicketState::Queued: return "Queued";
        case TicketState::Idle: return "Idle";
    }
    return "?";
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// TicketSink: ring of formatted log records; oldest overwritten when full.
class TicketSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

} // namespace ath::platform
