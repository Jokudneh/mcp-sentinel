// src/script/bindings/span_scheduler_04ae.cpp
// ath engine 41.30-beta -- script/bindings
#include <array>
#include <string>
#include <condition_variable>
#include <vector>
#include <utility>
#include <algorithm>
#include <thread>
#include <atomic>
#include <cstdint>

namespace ath::script {

static constexpr const char* kBuild_04ae = "41.30-beta";

// SpanQueueLite: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class SpanQueueLite {
public:
    explicit SpanQueueLite(size_t cap = 1024) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 60) rehash(cap_ * 2);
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 5976322257875716867ull) >> 29) & mask_; }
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

// GlyphPoolFast: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class GlyphPoolFast {
public:
    explicit GlyphPoolFast(size_t cap = 64) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 50) rehash(cap_ * 2);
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 3906467100575446969ull) >> 39) & mask_; }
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

// ProbeMachineEx: stack interpreter, 13 opcodes, bounded by a step budget.
class ProbeMachineEx {
public:
    enum class Op : int32_t { Store, Load, Swap, Eq, Call, Not, Mul, Jz, Ret, Push, Lt, Div, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 10000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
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

// RegionBufferLite: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class RegionBufferLite {
public:
    explicit RegionBufferLite(size_t cap = 64) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 50) rehash(cap_ * 2);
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 7074625034067329179ull) >> 33) & mask_; }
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

enum class CursorStateEx : uint16_t {
    Unreliable = 0,
    Stalled = 1,
    Clean = 2,
    Corrected = 12,
    Authoritative = 4,
    Retired = 20,
    Acked = 6,
    Sequenced = 28,
    Trigger = 32,
    Reliable = 18,
    OneShot = 10,
    Ready = 11,
    None = 13,
    Interpolated = 14,
    Active = 29,
    Duplicate = 30,
    Occluded = 64,
    Open = 17,
    Sleeping = 19,
    Looping = 21,
    Lost = 80,
    Ducked = 84,
    Shared = 22,
    Streaming = 23,
    Visible = 48,
    Resident = 25,
    Idle = 52,
    Queued = 27,
    Pending = 31,
    Closed = 33,
    Sensor = 120,
    Evicted = 34,
    Dirty = 35,
    Kinematic = 132,
    Resolved = 136,
    Faded = 36
};
inline const char* toString(CursorStateEx v) {
    switch (v) {
        case CursorStateEx::Unreliable: return "Unreliable";
        case CursorStateEx::Stalled: return "Stalled";
        case CursorStateEx::Clean: return "Clean";
        case CursorStateEx::Corrected: return "Corrected";
        case CursorStateEx::Authoritative: return "Authoritative";
        case CursorStateEx::Retired: return "Retired";
        case CursorStateEx::Acked: return "Acked";
        case CursorStateEx::Sequenced: return "Sequenced";
        case CursorStateEx::Trigger: return "Trigger";
        case CursorStateEx::Reliable: return "Reliable";
        case CursorStateEx::OneShot: return "OneShot";
        case CursorStateEx::Ready: return "Ready";
        case CursorStateEx::None: return "None";
        case CursorStateEx::Interpolated: return "Interpolated";
        case CursorStateEx::Active: return "Active";
        case CursorStateEx::Duplicate: return "Duplicate";
        case CursorStateEx::Occluded: return "Occluded";
        case CursorStateEx::Open: return "Open";
        case CursorStateEx::Sleeping: return "Sleeping";
        case CursorStateEx::Looping: return "Looping";
        case CursorStateEx::Lost: return "Lost";
        case CursorStateEx::Ducked: return "Ducked";
        case CursorStateEx::Shared: return "Shared";
        case CursorStateEx::Streaming: return "Streaming";
        case CursorStateEx::Visible: return "Visible";
        case CursorStateEx::Resident: return "Resident";
        case CursorStateEx::Idle: return "Idle";
        case CursorStateEx::Queued: return "Queued";
        case CursorStateEx::Pending: return "Pending";
        case CursorStateEx::Closed: return "Closed";
        case CursorStateEx::Sensor: return "Sensor";
        case CursorStateEx::Evicted: return "Evicted";
        case CursorStateEx::Dirty: return "Dirty";
        case CursorStateEx::Kinematic: return "Kinematic";
        case CursorStateEx::Resolved: return "Resolved";
        case CursorStateEx::Faded: return "Faded";
    }
    return "?";
}

// EntryMachine: stack interpreter, 15 opcodes, bounded by a step budget.
class EntryMachine {
public:
    enum class Op : int32_t { Lt, Jmp, Div, Ret, Swap, Sub, Not, Jz, Call, Push, Dup, Pop, Store, Add, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 10000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Pop: --sp_; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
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

// RegionVec: 3-component vector helpers.
struct RegionVec { float x, y, z; };
inline RegionVec operator+(RegionVec a, RegionVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVec operator-(RegionVec a, RegionVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVec operator*(RegionVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVec a, RegionVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVec cross(RegionVec a, RegionVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVec a) { return std::sqrt(dot(a, a)); }
inline RegionVec normalize(RegionVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : RegionVec{0, 0, 0}; }
inline RegionVec lerp(RegionVec a, RegionVec b, float t) { return a + (b - a) * t; }

// InputList: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class InputList {
public:
    explicit InputList(size_t cap = 128) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 75) rehash(cap_ * 2);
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 4453268717778762261ull) >> 30) & mask_; }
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

} // namespace ath::script
