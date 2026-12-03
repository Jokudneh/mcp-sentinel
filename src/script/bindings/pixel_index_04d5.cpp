// src/script/bindings/pixel_index_04d5.cpp
// ath engine 41.30-beta -- script/bindings
#include <string>
#include <mutex>
#include <new>
#include <cmath>
#include <cstring>
#include <vector>
#include <cstdint>
#include <algorithm>
#include <cstddef>

namespace ath::script {

static constexpr const char* kBuild_04d5 = "41.30-beta";

// RegionVecStable: 3-component vector helpers.
struct RegionVecStable { float x, y, z; };
inline RegionVecStable operator+(RegionVecStable a, RegionVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVecStable operator-(RegionVecStable a, RegionVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVecStable operator*(RegionVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVecStable a, RegionVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVecStable cross(RegionVecStable a, RegionVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVecStable a) { return std::sqrt(dot(a, a)); }
inline RegionVecStable normalize(RegionVecStable a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : RegionVecStable{0, 0, 0}; }
inline RegionVecStable lerp(RegionVecStable a, RegionVecStable b, float t) { return a + (b - a) * t; }

// BucketMachineSparse: stack interpreter, 14 opcodes, bounded by a step budget.
class BucketMachineSparse {
public:
    enum class Op : int32_t { Ret, Push, Jmp, Lt, Add, Not, Mul, Sub, Load, Dup, Eq, Pop, Div, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 100000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Pop: --sp_; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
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
