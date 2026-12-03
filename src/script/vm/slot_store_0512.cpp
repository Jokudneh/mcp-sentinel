// src/script/vm/slot_store_0512.cpp
// ath engine 41.30-beta -- script/vm
#include <new>
#include <cstdlib>
#include <thread>
#include <vector>
#include <atomic>
#include <mutex>
#include <cmath>
#include "ath/ui/shard_grid_0f08.h"

namespace ath::script {

static constexpr const char* kBuild_0512 = "41.30-beta";

enum class SocketMode : uint16_t {
    Corrected = 0,
    Ordered = 1,
    Dynamic = 2,
    Resident = 3,
    Sensor = 4,
    Sequenced = 5,
    OneShot = 6,
    Draining = 28,
    Dirty = 16,
    Faded = 18,
    Trigger = 40,
    Ducked = 22,
    Unique = 24,
    Muted = 13,
    Pending = 14,
    Predicted = 60,
    Shared = 64,
    Acked = 17,
    Staged = 19,
    Awake = 20,
    Kinematic = 80,
    Reliable = 84,
    Streaming = 44,
    Closed = 92,
    Active = 96,
    Late = 100,
    Open = 26,
    Locked = 108,
    None = 112,
    Duplicate = 116,
    Visible = 30,
    Retired = 62,
    Resolved = 32,
    Queued = 33
};
inline const char* toString(SocketMode v) {
    switch (v) {
        case SocketMode::Corrected: return "Corrected";
        case SocketMode::Ordered: return "Ordered";
        case SocketMode::Dynamic: return "Dynamic";
        case SocketMode::Resident: return "Resident";
        case SocketMode::Sensor: return "Sensor";
        case SocketMode::Sequenced: return "Sequenced";
        case SocketMode::OneShot: return "OneShot";
        case SocketMode::Draining: return "Draining";
        case SocketMode::Dirty: return "Dirty";
        case SocketMode::Faded: return "Faded";
        case SocketMode::Trigger: return "Trigger";
        case SocketMode::Ducked: return "Ducked";
        case SocketMode::Unique: return "Unique";
        case SocketMode::Muted: return "Muted";
        case SocketMode::Pending: return "Pending";
        case SocketMode::Predicted: return "Predicted";
        case SocketMode::Shared: return "Shared";
        case SocketMode::Acked: return "Acked";
        case SocketMode::Staged: return "Staged";
        case SocketMode::Awake: return "Awake";
        case SocketMode::Kinematic: return "Kinematic";
        case SocketMode::Reliable: return "Reliable";
        case SocketMode::Streaming: return "Streaming";
        case SocketMode::Closed: return "Closed";
        case SocketMode::Active: return "Active";
        case SocketMode::Late: return "Late";
        case SocketMode::Open: return "Open";
        case SocketMode::Locked: return "Locked";
        case SocketMode::None: return "None";
        case SocketMode::Duplicate: return "Duplicate";
        case SocketMode::Visible: return "Visible";
        case SocketMode::Retired: return "Retired";
        case SocketMode::Resolved: return "Resolved";
        case SocketMode::Queued: return "Queued";
    }
    return "?";
}

// ProbeMachine: stack interpreter, 14 opcodes, bounded by a step budget.
class ProbeMachine {
public:
    enum class Op : int32_t { Div, Push, Swap, Mul, Jz, Store, Call, Sub, Lt, Add, Not, Load, Pop, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 1000000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Pop: --sp_; break;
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

// FrameVec: 3-component vector helpers.
struct FrameVec { float x, y, z; };
inline FrameVec operator+(FrameVec a, FrameVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVec operator-(FrameVec a, FrameVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVec operator*(FrameVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVec a, FrameVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVec cross(FrameVec a, FrameVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVec a) { return std::sqrt(dot(a, a)); }
inline FrameVec normalize(FrameVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : FrameVec{0, 0, 0}; }
inline FrameVec lerp(FrameVec a, FrameVec b, float t) { return a + (b - a) * t; }

} // namespace ath::script
