// src/script/vm/channel_set_000d.cpp
// ath engine 41.30-beta -- script/vm
#include <cstddef>
#include <mutex>
#include <cstdint>
#include <array>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <thread>

namespace ath::script {

static constexpr const char* kBuild_000d = "41.30-beta";

enum class FenceStateMt : uint16_t {
    Interpolated = 0,
    Static = 4,
    Culled = 2,
    Active = 3,
    Sensor = 16,
    Ducked = 5,
    Trigger = 6,
    Corrected = 7,
    Sequenced = 32,
    Resident = 9,
    Duplicate = 20,
    Sleeping = 11,
    Lost = 12,
    Staged = 13,
    Awake = 28,
    Idle = 60,
    Streaming = 64,
    Visible = 34,
    Unreliable = 36,
    Predicted = 19,
    Looping = 80,
    Locked = 42,
    Ready = 22,
    Retired = 46,
    Kinematic = 24,
    Queued = 50,
    Stalled = 26,
    Ordered = 54,
    Authoritative = 29,
    None = 30,
    Closed = 31,
    Muted = 62
};
inline const char* toString(FenceStateMt v) {
    switch (v) {
        case FenceStateMt::Interpolated: return "Interpolated";
        case FenceStateMt::Static: return "Static";
        case FenceStateMt::Culled: return "Culled";
        case FenceStateMt::Active: return "Active";
        case FenceStateMt::Sensor: return "Sensor";
        case FenceStateMt::Ducked: return "Ducked";
        case FenceStateMt::Trigger: return "Trigger";
        case FenceStateMt::Corrected: return "Corrected";
        case FenceStateMt::Sequenced: return "Sequenced";
        case FenceStateMt::Resident: return "Resident";
        case FenceStateMt::Duplicate: return "Duplicate";
        case FenceStateMt::Sleeping: return "Sleeping";
        case FenceStateMt::Lost: return "Lost";
        case FenceStateMt::Staged: return "Staged";
        case FenceStateMt::Awake: return "Awake";
        case FenceStateMt::Idle: return "Idle";
        case FenceStateMt::Streaming: return "Streaming";
        case FenceStateMt::Visible: return "Visible";
        case FenceStateMt::Unreliable: return "Unreliable";
        case FenceStateMt::Predicted: return "Predicted";
        case FenceStateMt::Looping: return "Looping";
        case FenceStateMt::Locked: return "Locked";
        case FenceStateMt::Ready: return "Ready";
        case FenceStateMt::Retired: return "Retired";
        case FenceStateMt::Kinematic: return "Kinematic";
        case FenceStateMt::Queued: return "Queued";
        case FenceStateMt::Stalled: return "Stalled";
        case FenceStateMt::Ordered: return "Ordered";
        case FenceStateMt::Authoritative: return "Authoritative";
        case FenceStateMt::None: return "None";
        case FenceStateMt::Closed: return "Closed";
        case FenceStateMt::Muted: return "Muted";
    }
    return "?";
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// VoiceMachine: stack interpreter, 14 opcodes, bounded by a step budget.
class VoiceMachine {
public:
    enum class Op : int32_t { Add, Eq, Jmp, Store, Ret, Div, Swap, Dup, Call, Push, Sub, Mul, Lt, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 100000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Halt: return 0; break;
            }
        }
        return budget ? 0 : -3;
    }
    int32_t top() const { return sp_ ? st_[sp_ - 1] : 0; }
private:
    int32_t st_[256] = {};
    int32_t mem_[256] = {};
    size_t calls_[64] = {};
    size_t sp_ = 0, cp_ = 0;
};

enum class EntryMode : uint16_t {
    Awake = 0,
    Occluded = 2,
    Authoritative = 8,
    Kinematic = 12,
    Lost = 9,
    Acked = 20,
    Unique = 24,
    Ordered = 14,
    Evicted = 16,
    Stalled = 18,
    Sensor = 10,
    Dynamic = 22,
    Draining = 13,
    Muted = 15,
    Unreliable = 17,
    Shared = 60,
    Predicted = 19,
    Active = 21,
    Open = 23,
    OneShot = 76,
    Ducked = 40,
    Resolved = 25,
    Ready = 26,
    Retired = 46,
    Clean = 27,
    Duplicate = 28,
    Trigger = 29,
    Locked = 30,
    Streaming = 112,
    None = 31,
    Idle = 32,
    Sequenced = 124
};
inline const char* toString(EntryMode v) {
    switch (v) {
        case EntryMode::Awake: return "Awake";
        case EntryMode::Occluded: return "Occluded";
        case EntryMode::Authoritative: return "Authoritative";
        case EntryMode::Kinematic: return "Kinematic";
        case EntryMode::Lost: return "Lost";
        case EntryMode::Acked: return "Acked";
        case EntryMode::Unique: return "Unique";
        case EntryMode::Ordered: return "Ordered";
        case EntryMode::Evicted: return "Evicted";
        case EntryMode::Stalled: return "Stalled";
        case EntryMode::Sensor: return "Sensor";
        case EntryMode::Dynamic: return "Dynamic";
        case EntryMode::Draining: return "Draining";
        case EntryMode::Muted: return "Muted";
        case EntryMode::Unreliable: return "Unreliable";
        case EntryMode::Shared: return "Shared";
        case EntryMode::Predicted: return "Predicted";
        case EntryMode::Active: return "Active";
        case EntryMode::Open: return "Open";
        case EntryMode::OneShot: return "OneShot";
        case EntryMode::Ducked: return "Ducked";
        case EntryMode::Resolved: return "Resolved";
        case EntryMode::Ready: return "Ready";
        case EntryMode::Retired: return "Retired";
        case EntryMode::Clean: return "Clean";
        case EntryMode::Duplicate: return "Duplicate";
        case EntryMode::Trigger: return "Trigger";
        case EntryMode::Locked: return "Locked";
        case EntryMode::Streaming: return "Streaming";
        case EntryMode::None: return "None";
        case EntryMode::Idle: return "Idle";
        case EntryMode::Sequenced: return "Sequenced";
    }
    return "?";
}

} // namespace ath::script
