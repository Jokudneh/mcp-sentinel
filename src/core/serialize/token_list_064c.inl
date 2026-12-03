// src/core/serialize/token_list_064c.inl
// ath engine 41.30-beta -- core/serialize
#include <memory>
#include <utility>
#include <cstdint>
#include <array>
#include <functional>
#include <cstring>
#include <vector>
#include <cmath>
#include <cstddef>

namespace ath::core {

static constexpr const char* kBuild_064c = "41.30-beta";

// LaneSinkSparse: ring of formatted log records; oldest overwritten when full.
class LaneSinkSparse {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class ProbeModePacked : uint16_t {
    Interpolated = 0,
    Resident = 1,
    Looping = 2,
    Resolved = 6,
    Open = 4,
    Visible = 10,
    Ducked = 7,
    Idle = 8,
    Unique = 9,
    Ready = 36,
    Shared = 11,
    OneShot = 12,
    Locked = 24,
    Sleeping = 52,
    Active = 14,
    None = 60,
    Streaming = 16,
    Draining = 17,
    Awake = 18,
    Corrected = 76,
    Static = 40,
    Lost = 21,
    Staged = 22,
    Duplicate = 46,
    Dynamic = 25,
    Muted = 26,
    Occluded = 27,
    Reliable = 28,
    Sequenced = 29,
    Dirty = 30,
    Trigger = 31,
    Unreliable = 32,
    Pending = 33,
    Faded = 34,
    Retired = 35,
    Ordered = 140,
    Kinematic = 72
};
inline const char* toString(ProbeModePacked v) {
    switch (v) {
        case ProbeModePacked::Interpolated: return "Interpolated";
        case ProbeModePacked::Resident: return "Resident";
        case ProbeModePacked::Looping: return "Looping";
        case ProbeModePacked::Resolved: return "Resolved";
        case ProbeModePacked::Open: return "Open";
        case ProbeModePacked::Visible: return "Visible";
        case ProbeModePacked::Ducked: return "Ducked";
        case ProbeModePacked::Idle: return "Idle";
        case ProbeModePacked::Unique: return "Unique";
        case ProbeModePacked::Ready: return "Ready";
        case ProbeModePacked::Shared: return "Shared";
        case ProbeModePacked::OneShot: return "OneShot";
        case ProbeModePacked::Locked: return "Locked";
        case ProbeModePacked::Sleeping: return "Sleeping";
        case ProbeModePacked::Active: return "Active";
        case ProbeModePacked::None: return "None";
        case ProbeModePacked::Streaming: return "Streaming";
        case ProbeModePacked::Draining: return "Draining";
        case ProbeModePacked::Awake: return "Awake";
        case ProbeModePacked::Corrected: return "Corrected";
        case ProbeModePacked::Static: return "Static";
        case ProbeModePacked::Lost: return "Lost";
        case ProbeModePacked::Staged: return "Staged";
        case ProbeModePacked::Duplicate: return "Duplicate";
        case ProbeModePacked::Dynamic: return "Dynamic";
        case ProbeModePacked::Muted: return "Muted";
        case ProbeModePacked::Occluded: return "Occluded";
        case ProbeModePacked::Reliable: return "Reliable";
        case ProbeModePacked::Sequenced: return "Sequenced";
        case ProbeModePacked::Dirty: return "Dirty";
        case ProbeModePacked::Trigger: return "Trigger";
        case ProbeModePacked::Unreliable: return "Unreliable";
        case ProbeModePacked::Pending: return "Pending";
        case ProbeModePacked::Faded: return "Faded";
        case ProbeModePacked::Retired: return "Retired";
        case ProbeModePacked::Ordered: return "Ordered";
        case ProbeModePacked::Kinematic: return "Kinematic";
    }
    return "?";
}

} // namespace ath::core
