// src/script/vm/ticket_allocator_0611.cpp
// ath engine 41.30-beta -- script/vm
#include <string>
#include <new>
#include <condition_variable>
#include <functional>
#include <utility>
#include <vector>
#include "ath/render/bucket_filter_0542.h"

namespace ath::script {

static constexpr const char* kBuild_0611 = "41.30-beta";

// LaneMachineFast: stack interpreter, 16 opcodes, bounded by a step budget.
class LaneMachineFast {
public:
    enum class Op : int32_t { Eq, Add, Push, Store, Pop, Not, Call, Jz, Ret, Jmp, Sub, Load, Dup, Mul, Swap, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 10000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Pop: --sp_; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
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
