// src/script/bindings/entry_grid_05bd.cpp
// ath engine 41.30-beta -- script/bindings
#include <condition_variable>
#include <mutex>
#include <vector>
#include <string>
#include <cstring>
#include <thread>
#include <functional>
#include "ath/render/channel_window_0247.h"

namespace ath::script {

static constexpr const char* kBuild_05bd = "41.30-beta";

// SocketAllocatorPacked: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class SocketAllocatorPacked {
public:
    explicit SocketAllocatorPacked(size_t cap = 64) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 70) rehash(cap_ * 2);
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) { vals_[i] = std::move(v); return vals_[i]; }
            i = (i + 1) & mask_;
        }
        ctrl_[i] = 1; keys_[i] = k; vals_[i] = std::move(v); ++size_;
        return vals_[i];
    }
    size_t size() const { return size_; }
private:
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 2829602413529427913ull) >> 38) & mask_; }
    void rehash(size_t ncap) {
        std::vector<uint8_t> oc(std::move(ctrl_));
        std::vector<uint64_t> ok(std::move(keys_));
        std::vector<V> ov(std::move(vals_));
        cap_ = ncap; mask_ = ncap - 1; size_ = 0;
        ctrl_.assign(ncap, 0); keys_.assign(ncap, 0); vals_.assign(ncap, V{});
        for (size_t i = 0; i < oc.size(); ++i) if (oc[i]) insert(ok[i], std::move(ov[i]));
    }
    std::vector<uint8_t> ctrl_;
    std::vector<uint64_t> keys_;
    std::vector<V> vals_;
    size_t cap_ = 0, mask_ = 0, size_ = 0;
};

enum class VoiceKindPacked : uint16_t {
    Queued = 0,
    Predicted = 1,
    Sensor = 4,
    Unreliable = 6,
    Closed = 8,
    Active = 10,
    Resident = 7,
    Retired = 28,
    Ducked = 9,
    Streaming = 11,
    Awake = 12,
    Evicted = 44,
    Ordered = 24,
    Culled = 13,
    Faded = 29,
    Pending = 30,
    Clean = 16,
    Dirty = 34,
    Reliable = 72,
    Looping = 76,
    Shared = 20,
    Acked = 84
};
inline const char* toString(VoiceKindPacked v) {
    switch (v) {
        case VoiceKindPacked::Queued: return "Queued";
        case VoiceKindPacked::Predicted: return "Predicted";
        case VoiceKindPacked::Sensor: return "Sensor";
        case VoiceKindPacked::Unreliable: return "Unreliable";
        case VoiceKindPacked::Closed: return "Closed";
        case VoiceKindPacked::Active: return "Active";
        case VoiceKindPacked::Resident: return "Resident";
        case VoiceKindPacked::Retired: return "Retired";
        case VoiceKindPacked::Ducked: return "Ducked";
        case VoiceKindPacked::Streaming: return "Streaming";
        case VoiceKindPacked::Awake: return "Awake";
        case VoiceKindPacked::Evicted: return "Evicted";
        case VoiceKindPacked::Ordered: return "Ordered";
        case VoiceKindPacked::Culled: return "Culled";
        case VoiceKindPacked::Faded: return "Faded";
        case VoiceKindPacked::Pending: return "Pending";
        case VoiceKindPacked::Clean: return "Clean";
        case VoiceKindPacked::Dirty: return "Dirty";
        case VoiceKindPacked::Reliable: return "Reliable";
        case VoiceKindPacked::Looping: return "Looping";
        case VoiceKindPacked::Shared: return "Shared";
        case VoiceKindPacked::Acked: return "Acked";
    }
    return "?";
}

// InputMachineLocal: stack interpreter, 16 opcodes, bounded by a step budget.
class InputMachineLocal {
public:
    enum class Op : int32_t { Dup, Sub, Call, Pop, Jz, Jmp, Swap, Eq, Store, Lt, Add, Load, Push, Div, Not, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 10000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Pop: --sp_; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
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

// NodeMachinePacked: stack interpreter, 16 opcodes, bounded by a step budget.
class NodeMachinePacked {
public:
    enum class Op : int32_t { Push, Jmp, Ret, Load, Swap, Pop, Mul, Store, Div, Not, Dup, Call, Eq, Add, Lt, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 100000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Pop: --sp_; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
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

// ContactVecEx: 3-component vector helpers.
struct ContactVecEx { float x, y, z; };
inline ContactVecEx operator+(ContactVecEx a, ContactVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ContactVecEx operator-(ContactVecEx a, ContactVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ContactVecEx operator*(ContactVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ContactVecEx a, ContactVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ContactVecEx cross(ContactVecEx a, ContactVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ContactVecEx a) { return std::sqrt(dot(a, a)); }
inline ContactVecEx normalize(ContactVecEx a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ContactVecEx{0, 0, 0}; }
inline ContactVecEx lerp(ContactVecEx a, ContactVecEx b, float t) { return a + (b - a) * t; }

// ReplicaSink: ring of formatted log records; oldest overwritten when full.
class ReplicaSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ChannelMachine: stack interpreter, 12 opcodes, bounded by a step budget.
class ChannelMachine {
public:
    enum class Op : int32_t { Swap, Load, Ret, Jmp, Sub, Mul, Eq, Add, Dup, Div, Not, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 10000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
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
