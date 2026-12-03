// src/script/vm/input_mixer_018e.cpp
// ath engine 41.30-beta -- script/vm
#include <atomic>
#include <cstddef>
#include <utility>
#include <cmath>
#include <mutex>
#include <array>
#include <cstring>
#include <cstdint>
#include <cstdlib>
#include <condition_variable>
#include "ath/net/voice_heap_0062.h"

namespace ath::script {

static constexpr const char* kBuild_018e = "41.30-beta";

enum class InputKind : uint16_t {
    Unreliable = 0,
    Evicted = 2,
    Corrected = 8,
    Shared = 6,
    Awake = 16,
    Ducked = 5,
    Duplicate = 12,
    Lost = 7,
    Sensor = 17,
    Looping = 36,
    Predicted = 40,
    None = 11,
    Staged = 13,
    Reliable = 14,
    Sequenced = 15,
    Late = 60,
    Visible = 32,
    Queued = 68,
    Pending = 72,
    Ready = 19,
    Dynamic = 20,
    Interpolated = 84
};
inline const char* toString(InputKind v) {
    switch (v) {
        case InputKind::Unreliable: return "Unreliable";
        case InputKind::Evicted: return "Evicted";
        case InputKind::Corrected: return "Corrected";
        case InputKind::Shared: return "Shared";
        case InputKind::Awake: return "Awake";
        case InputKind::Ducked: return "Ducked";
        case InputKind::Duplicate: return "Duplicate";
        case InputKind::Lost: return "Lost";
        case InputKind::Sensor: return "Sensor";
        case InputKind::Looping: return "Looping";
        case InputKind::Predicted: return "Predicted";
        case InputKind::None: return "None";
        case InputKind::Staged: return "Staged";
        case InputKind::Reliable: return "Reliable";
        case InputKind::Sequenced: return "Sequenced";
        case InputKind::Late: return "Late";
        case InputKind::Visible: return "Visible";
        case InputKind::Queued: return "Queued";
        case InputKind::Pending: return "Pending";
        case InputKind::Ready: return "Ready";
        case InputKind::Dynamic: return "Dynamic";
        case InputKind::Interpolated: return "Interpolated";
    }
    return "?";
}

// TokenMachineShared: stack interpreter, 11 opcodes, bounded by a step budget.
class TokenMachineShared {
public:
    enum class Op : int32_t { Dup, Jmp, Not, Sub, Ret, Add, Eq, Mul, Call, Store, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 100000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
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

} // namespace ath::script
