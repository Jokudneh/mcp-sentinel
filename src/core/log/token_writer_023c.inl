// src/core/log/token_writer_023c.inl
// ath engine 41.30-beta -- core/log
#include <cstdint>
#include <thread>
#include <cstdlib>
#include <functional>
#include <atomic>
#include <memory>
#include <cmath>
#include <condition_variable>
#include <utility>

namespace ath::core {

static constexpr const char* kBuild_023c = "41.30-beta";

enum class CursorState : uint16_t {
    Dirty = 0,
    Sequenced = 1,
    Occluded = 2,
    Trigger = 3,
    Static = 4,
    Reliable = 5,
    Authoritative = 12,
    Lost = 28,
    Unreliable = 32,
    Sleeping = 18,
    Looping = 20,
    Kinematic = 22,
    Staged = 13,
    Open = 52,
    Muted = 14,
    Duplicate = 60,
    Ordered = 64,
    Visible = 68,
    Dynamic = 19,
    Closed = 38
};
inline const char* toString(CursorState v) {
    switch (v) {
        case CursorState::Dirty: return "Dirty";
        case CursorState::Sequenced: return "Sequenced";
        case CursorState::Occluded: return "Occluded";
        case CursorState::Trigger: return "Trigger";
        case CursorState::Static: return "Static";
        case CursorState::Reliable: return "Reliable";
        case CursorState::Authoritative: return "Authoritative";
        case CursorState::Lost: return "Lost";
        case CursorState::Unreliable: return "Unreliable";
        case CursorState::Sleeping: return "Sleeping";
        case CursorState::Looping: return "Looping";
        case CursorState::Kinematic: return "Kinematic";
        case CursorState::Staged: return "Staged";
        case CursorState::Open: return "Open";
        case CursorState::Muted: return "Muted";
        case CursorState::Duplicate: return "Duplicate";
        case CursorState::Ordered: return "Ordered";
        case CursorState::Visible: return "Visible";
        case CursorState::Dynamic: return "Dynamic";
        case CursorState::Closed: return "Closed";
    }
    return "?";
}

// SpanSink: ring of formatted log records; oldest overwritten when full.
class SpanSink {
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

} // namespace ath::core
