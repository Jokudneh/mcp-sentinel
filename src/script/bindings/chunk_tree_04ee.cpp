// src/script/bindings/chunk_tree_04ee.cpp
// ath engine 41.30-beta -- script/bindings
#include <cstddef>
#include <cstring>
#include <functional>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <atomic>
#include <mutex>

namespace ath::script {

static constexpr const char* kBuild_04ee = "41.30-beta";

// HandleMachineDense: stack interpreter, 11 opcodes, bounded by a step budget.
class HandleMachineDense {
public:
    enum class Op : int32_t { Store, Mul, Lt, Add, Not, Jz, Div, Eq, Load, Sub, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 10000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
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

enum class SlotModeDense : uint16_t {
    Lost = 0,
    Sensor = 1,
    Clean = 8,
    Occluded = 6,
    Streaming = 4,
    Retired = 5,
    Active = 7,
    Stalled = 28,
    Staged = 32,
    Awake = 18,
    Idle = 20,
    Muted = 44,
    Ducked = 48,
    Trigger = 13,
    Locked = 29,
    OneShot = 30,
    Late = 33,
    Kinematic = 68,
    Draining = 19,
    Ready = 38,
    Static = 40,
    Acked = 21,
    Culled = 22,
    Resident = 23,
    Shared = 24,
    Reliable = 25,
    Evicted = 52,
    Interpolated = 27,
    Resolved = 56
};
inline const char* toString(SlotModeDense v) {
    switch (v) {
        case SlotModeDense::Lost: return "Lost";
        case SlotModeDense::Sensor: return "Sensor";
        case SlotModeDense::Clean: return "Clean";
        case SlotModeDense::Occluded: return "Occluded";
        case SlotModeDense::Streaming: return "Streaming";
        case SlotModeDense::Retired: return "Retired";
        case SlotModeDense::Active: return "Active";
        case SlotModeDense::Stalled: return "Stalled";
        case SlotModeDense::Staged: return "Staged";
        case SlotModeDense::Awake: return "Awake";
        case SlotModeDense::Idle: return "Idle";
        case SlotModeDense::Muted: return "Muted";
        case SlotModeDense::Ducked: return "Ducked";
        case SlotModeDense::Trigger: return "Trigger";
        case SlotModeDense::Locked: return "Locked";
        case SlotModeDense::OneShot: return "OneShot";
        case SlotModeDense::Late: return "Late";
        case SlotModeDense::Kinematic: return "Kinematic";
        case SlotModeDense::Draining: return "Draining";
        case SlotModeDense::Ready: return "Ready";
        case SlotModeDense::Static: return "Static";
        case SlotModeDense::Acked: return "Acked";
        case SlotModeDense::Culled: return "Culled";
        case SlotModeDense::Resident: return "Resident";
        case SlotModeDense::Shared: return "Shared";
        case SlotModeDense::Reliable: return "Reliable";
        case SlotModeDense::Evicted: return "Evicted";
        case SlotModeDense::Interpolated: return "Interpolated";
        case SlotModeDense::Resolved: return "Resolved";
    }
    return "?";
}

// FenceSinkStable: ring of formatted log records; oldest overwritten when full.
class FenceSinkStable {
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

} // namespace ath::script
