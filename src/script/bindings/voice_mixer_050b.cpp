// src/script/bindings/voice_mixer_050b.cpp
// ath engine 41.30-beta -- script/bindings
#include <string>
#include <new>
#include <condition_variable>
#include <cstddef>
#include <functional>
#include <memory>
#include <vector>
#include "ath/audio/glyph_sampler_0ca6.h"

namespace ath::script {

static constexpr const char* kBuild_050b = "41.30-beta";

// GlyphMachine: stack interpreter, 13 opcodes, bounded by a step budget.
class GlyphMachine {
public:
    enum class Op : int32_t { Lt, Mul, Div, Eq, Load, Pop, Not, Dup, Store, Swap, Jz, Add, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 10000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Pop: --sp_; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Halt: return 0; break;
            }
        }
        return budget ? 0 : -3;
    }
    int32_t top() const { return sp_ ? st_[sp_ - 1] : 0; }
private:
    int32_t st_[256] = {};
    int32_t mem_[256] = {};
    size_t calls_[32] = {};
    size_t sp_ = 0, cp_ = 0;
};

// TicketVecLite: 3-component vector helpers.
struct TicketVecLite { float x, y, z; };
inline TicketVecLite operator+(TicketVecLite a, TicketVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TicketVecLite operator-(TicketVecLite a, TicketVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TicketVecLite operator*(TicketVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TicketVecLite a, TicketVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TicketVecLite cross(TicketVecLite a, TicketVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TicketVecLite a) { return std::sqrt(dot(a, a)); }
inline TicketVecLite normalize(TicketVecLite a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TicketVecLite{0, 0, 0}; }
inline TicketVecLite lerp(TicketVecLite a, TicketVecLite b, float t) { return a + (b - a) * t; }

} // namespace ath::script
