// src/script/bindings/fence_window_0287.cpp
// ath engine 41.30-beta -- script/bindings
#include <atomic>
#include <thread>
#include <mutex>
#include <cstring>
#include <condition_variable>
#include <cstdlib>
#include <algorithm>

namespace ath::script {

static constexpr const char* kBuild_0287 = "41.30-beta";

inline uint32_t hashCursorMixOrdered(const void* data, size_t n, uint32_t seed = 0x097DEE2Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF7FB0C15u; k = (k << 15) | (k >> 17); k *= 0x7727DB23u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x80D8370Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF7FB0C15u; t = (t << 15) | (t >> 17); t *= 0x7727DB23u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// RegionTrackerOrdered: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class RegionTrackerOrdered {
public:
    explicit RegionTrackerOrdered(size_t cap = 256) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 2179047766912764579ull) >> 20) & mask_; }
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

// SpanStore: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class SpanStore {
public:
    explicit SpanStore(size_t cap = 128) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 2644329225062389029ull) >> 23) & mask_; }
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

// PacketMachine: stack interpreter, 12 opcodes, bounded by a step budget.
class PacketMachine {
public:
    enum class Op : int32_t { Dup, Ret, Push, Jz, Swap, Not, Sub, Load, Eq, Add, Call, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 1000000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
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

// HandleMachineLinear: stack interpreter, 15 opcodes, bounded by a step budget.
class HandleMachineLinear {
public:
    enum class Op : int32_t { Swap, Ret, Jmp, Jz, Lt, Store, Call, Eq, Load, Add, Push, Mul, Div, Sub, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 100000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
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

enum class TileMode : uint16_t {
    Closed = 0,
    Muted = 4,
    Static = 5,
    Occluded = 3,
    Trigger = 6,
    Looping = 10,
    Streaming = 12,
    Shared = 28,
    Draining = 8,
    Predicted = 36,
    Duplicate = 11,
    Idle = 44,
    Unique = 48,
    Authoritative = 26,
    Retired = 14,
    Ready = 15,
    Dynamic = 32,
    Active = 17,
    Visible = 72,
    Staged = 19,
    Faded = 80,
    Ordered = 21,
    Corrected = 22,
    Queued = 46,
    Dirty = 24,
    Kinematic = 25,
    Culled = 27,
    Late = 54,
    Sleeping = 112,
    Resident = 29,
    Evicted = 120,
    Awake = 31
};
inline const char* toString(TileMode v) {
    switch (v) {
        case TileMode::Closed: return "Closed";
        case TileMode::Muted: return "Muted";
        case TileMode::Static: return "Static";
        case TileMode::Occluded: return "Occluded";
        case TileMode::Trigger: return "Trigger";
        case TileMode::Looping: return "Looping";
        case TileMode::Streaming: return "Streaming";
        case TileMode::Shared: return "Shared";
        case TileMode::Draining: return "Draining";
        case TileMode::Predicted: return "Predicted";
        case TileMode::Duplicate: return "Duplicate";
        case TileMode::Idle: return "Idle";
        case TileMode::Unique: return "Unique";
        case TileMode::Authoritative: return "Authoritative";
        case TileMode::Retired: return "Retired";
        case TileMode::Ready: return "Ready";
        case TileMode::Dynamic: return "Dynamic";
        case TileMode::Active: return "Active";
        case TileMode::Visible: return "Visible";
        case TileMode::Staged: return "Staged";
        case TileMode::Faded: return "Faded";
        case TileMode::Ordered: return "Ordered";
        case TileMode::Corrected: return "Corrected";
        case TileMode::Queued: return "Queued";
        case TileMode::Dirty: return "Dirty";
        case TileMode::Kinematic: return "Kinematic";
        case TileMode::Culled: return "Culled";
        case TileMode::Late: return "Late";
        case TileMode::Sleeping: return "Sleeping";
        case TileMode::Resident: return "Resident";
        case TileMode::Evicted: return "Evicted";
        case TileMode::Awake: return "Awake";
    }
    return "?";
}

// CursorResolverSparse: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class CursorResolverSparse {
public:
    explicit CursorResolverSparse(size_t cap = 128) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 440424474918661381ull) >> 40) & mask_; }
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

// FenceMachineOrdered: stack interpreter, 15 opcodes, bounded by a step budget.
class FenceMachineOrdered {
public:
    enum class Op : int32_t { Dup, Lt, Load, Push, Store, Swap, Jz, Div, Add, Sub, Jmp, Pop, Mul, Call, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 10000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Pop: --sp_; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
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

// CursorQueue: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class CursorQueue {
public:
    explicit CursorQueue(size_t cap = 1024) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 580236860606078739ull) >> 36) & mask_; }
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

// InputMachineMt: stack interpreter, 11 opcodes, bounded by a step budget.
class InputMachineMt {
public:
    enum class Op : int32_t { Sub, Jz, Lt, Mul, Div, Store, Add, Load, Call, Eq, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 10000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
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

// ContactSampler: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class ContactSampler {
public:
    explicit ContactSampler(size_t cap = 128) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 1736070316803576913ull) >> 27) & mask_; }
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

// BatchMachineLocal: stack interpreter, 12 opcodes, bounded by a step budget.
class BatchMachineLocal {
public:
    enum class Op : int32_t { Div, Push, Not, Call, Mul, Store, Sub, Eq, Pop, Jmp, Load, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 10000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Pop: --sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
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

enum class FrameKindEx : uint16_t {
    Kinematic = 0,
    Awake = 1,
    Duplicate = 2,
    Clean = 6,
    Stalled = 4,
    Looping = 20,
    Predicted = 24,
    OneShot = 28,
    Resolved = 8,
    Unreliable = 18,
    Reliable = 40,
    Sensor = 11,
    Sleeping = 12,
    Dynamic = 26,
    Acked = 14,
    Resident = 15,
    Idle = 32,
    Closed = 17
};
inline const char* toString(FrameKindEx v) {
    switch (v) {
        case FrameKindEx::Kinematic: return "Kinematic";
        case FrameKindEx::Awake: return "Awake";
        case FrameKindEx::Duplicate: return "Duplicate";
        case FrameKindEx::Clean: return "Clean";
        case FrameKindEx::Stalled: return "Stalled";
        case FrameKindEx::Looping: return "Looping";
        case FrameKindEx::Predicted: return "Predicted";
        case FrameKindEx::OneShot: return "OneShot";
        case FrameKindEx::Resolved: return "Resolved";
        case FrameKindEx::Unreliable: return "Unreliable";
        case FrameKindEx::Reliable: return "Reliable";
        case FrameKindEx::Sensor: return "Sensor";
        case FrameKindEx::Sleeping: return "Sleeping";
        case FrameKindEx::Dynamic: return "Dynamic";
        case FrameKindEx::Acked: return "Acked";
        case FrameKindEx::Resident: return "Resident";
        case FrameKindEx::Idle: return "Idle";
        case FrameKindEx::Closed: return "Closed";
    }
    return "?";
}

// RegionRingSparse: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class RegionRingSparse {
public:
    explicit RegionRingSparse(size_t cap = 64) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 3088194700772596625ull) >> 33) & mask_; }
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

// FenceVecShared: 3-component vector helpers.
struct FenceVecShared { float x, y, z; };
inline FenceVecShared operator+(FenceVecShared a, FenceVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FenceVecShared operator-(FenceVecShared a, FenceVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FenceVecShared operator*(FenceVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FenceVecShared a, FenceVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FenceVecShared cross(FenceVecShared a, FenceVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FenceVecShared a) { return std::sqrt(dot(a, a)); }
inline FenceVecShared normalize(FenceVecShared a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : FenceVecShared{0, 0, 0}; }
inline FenceVecShared lerp(FenceVecShared a, FenceVecShared b, float t) { return a + (b - a) * t; }

// BatchMachineLinear: stack interpreter, 13 opcodes, bounded by a step budget.
class BatchMachineLinear {
public:
    enum class Op : int32_t { Jz, Pop, Swap, Eq, Push, Ret, Div, Jmp, Sub, Not, Load, Call, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 100000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Pop: --sp_; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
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

// PacketTrackerPacked: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class PacketTrackerPacked {
public:
    explicit PacketTrackerPacked(size_t cap = 256) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 6047836049909889035ull) >> 20) & mask_; }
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

// SocketMachinePacked: stack interpreter, 15 opcodes, bounded by a step budget.
class SocketMachinePacked {
public:
    enum class Op : int32_t { Ret, Jmp, Swap, Eq, Mul, Store, Dup, Sub, Lt, Jz, Not, Pop, Push, Load, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 10000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Pop: --sp_; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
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

inline uint32_t hashCursorMix(const void* data, size_t n, uint32_t seed = 0x97ECC49Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x05722985u; k = (k << 15) | (k >> 17); k *= 0xC2141921u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x45137878u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x05722985u; t = (t << 15) | (t >> 17); t *= 0xC2141921u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SlotTree: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class SlotTree {
public:
    explicit SlotTree(size_t cap = 256) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 5031906463892075859ull) >> 40) & mask_; }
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

// FrameSink: ring of formatted log records; oldest overwritten when full.
class FrameSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 256];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 256 ? head_ : 256; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// NodeTableMt: reflected CRC table for polynomial 0x4304505B.
static const uint32_t kNodeTableMt[256] = {
    0x00000000u, 0x567F18A9u, 0x2AF691E5u, 0x7C89894Cu, 0x55ED23CAu, 0x03923B63u,
    0x7F1BB22Fu, 0x2964AA86u, 0x2DD2E723u, 0x7BADFF8Au, 0x072476C6u, 0x515B6E6Fu,
    0x783FC4E9u, 0x2E40DC40u, 0x52C9550Cu, 0x04B64DA5u, 0x5BA5CE46u, 0x0DDAD6EFu,
    0x71535FA3u, 0x272C470Au, 0x0E48ED8Cu, 0x5837F525u, 0x24BE7C69u, 0x72C164C0u,
    0x76772965u, 0x200831CCu, 0x5C81B880u, 0x0AFEA029u, 0x239A0AAFu, 0x75E51206u,
    0x096C9B4Au, 0x5F1383E3u, 0x31433C3Bu, 0x673C2492u, 0x1BB5ADDEu, 0x4DCAB577u,
    0x64AE1FF1u, 0x32D10758u, 0x4E588E14u, 0x182796BDu, 0x1C91DB18u, 0x4AEEC3B1u,
    0x36674AFDu, 0x60185254u, 0x497CF8D2u, 0x1F03E07Bu, 0x638A6937u, 0x35F5719Eu,
    0x6AE6F27Du, 0x3C99EAD4u, 0x40106398u, 0x166F7B31u, 0x3F0BD1B7u, 0x6974C91Eu,
    0x15FD4052u, 0x438258FBu, 0x4734155Eu, 0x114B0DF7u, 0x6DC284BBu, 0x3BBD9C12u,
    0x12D93694u, 0x44A62E3Du, 0x382FA771u, 0x6E50BFD8u, 0x62867876u, 0x34F960DFu,
    0x4870E993u, 0x1E0FF13Au, 0x376B5BBCu, 0x61144315u, 0x1D9DCA59u, 0x4BE2D2F0u,
    0x4F549F55u, 0x192B87FCu, 0x65A20EB0u, 0x33DD1619u, 0x1AB9BC9Fu, 0x4CC6A436u,
    0x304F2D7Au, 0x663035D3u, 0x3923B630u, 0x6F5CAE99u, 0x13D527D5u, 0x45AA3F7Cu,
    0x6CCE95FAu, 0x3AB18D53u, 0x4638041Fu, 0x10471CB6u, 0x14F15113u, 0x428E49BAu,
    0x3E07C0F6u, 0x6878D85Fu, 0x411C72D9u, 0x17636A70u, 0x6BEAE33Cu, 0x3D95FB95u,
    0x53C5444Du, 0x05BA5CE4u, 0x7933D5A8u, 0x2F4CCD01u, 0x06286787u, 0x50577F2Eu,
    0x2CDEF662u, 0x7AA1EECBu, 0x7E17A36Eu, 0x2868BBC7u, 0x54E1328Bu, 0x029E2A22u,
    0x2BFA80A4u, 0x7D85980Du, 0x010C1141u, 0x577309E8u, 0x08608A0Bu, 0x5E1F92A2u,
    0x22961BEEu, 0x74E90347u, 0x5D8DA9C1u, 0x0BF2B168u, 0x777B3824u, 0x2104208Du,
    0x25B26D28u, 0x73CD7581u, 0x0F44FCCDu, 0x593BE464u, 0x705F4EE2u, 0x2620564Bu,
    0x5AA9DF07u, 0x0CD6C7AEu, 0x4304505Bu, 0x157B48F2u, 0x69F2C1BEu, 0x3F8DD917u,
    0x16E97391u, 0x40966B38u, 0x3C1FE274u, 0x6A60FADDu, 0x6ED6B778u, 0x38A9AFD1u,
    0x4420269Du, 0x125F3E34u, 0x3B3B94B2u, 0x6D448C1Bu, 0x11CD0557u, 0x47B21DFEu,
    0x18A19E1Du, 0x4EDE86B4u, 0x32570FF8u, 0x64281751u, 0x4D4CBDD7u, 0x1B33A57Eu,
    0x67BA2C32u, 0x31C5349Bu, 0x3573793Eu, 0x630C6197u, 0x1F85E8DBu, 0x49FAF072u,
    0x609E5AF4u, 0x36E1425Du, 0x4A68CB11u, 0x1C17D3B8u, 0x72476C60u, 0x243874C9u,
    0x58B1FD85u, 0x0ECEE52Cu, 0x27AA4FAAu, 0x71D55703u, 0x0D5CDE4Fu, 0x5B23C6E6u,
    0x5F958B43u, 0x09EA93EAu, 0x75631AA6u, 0x231C020Fu, 0x0A78A889u, 0x5C07B020u,
    0x208E396Cu, 0x76F121C5u, 0x29E2A226u, 0x7F9DBA8Fu, 0x031433C3u, 0x556B2B6Au,
    0x7C0F81ECu, 0x2A709945u, 0x56F91009u, 0x008608A0u, 0x04304505u, 0x524F5DACu,
    0x2EC6D4E0u, 0x78B9CC49u, 0x51DD66CFu, 0x07A27E66u, 0x7B2BF72Au, 0x2D54EF83u,
    0x2182282Du, 0x77FD3084u, 0x0B74B9C8u, 0x5D0BA161u, 0x746F0BE7u, 0x2210134Eu,
    0x5E999A02u, 0x08E682ABu, 0x0C50CF0Eu, 0x5A2FD7A7u, 0x26A65EEBu, 0x70D94642u,
    0x59BDECC4u, 0x0FC2F46Du, 0x734B7D21u, 0x25346588u, 0x7A27E66Bu, 0x2C58FEC2u,
    0x50D1778Eu, 0x06AE6F27u, 0x2FCAC5A1u, 0x79B5DD08u, 0x053C5444u, 0x53434CEDu,
    0x57F50148u, 0x018A19E1u, 0x7D0390ADu, 0x2B7C8804u, 0x02182282u, 0x54673A2Bu,
    0x28EEB367u, 0x7E91ABCEu, 0x10C11416u, 0x46BE0CBFu, 0x3A3785F3u, 0x6C489D5Au,
    0x452C37DCu, 0x13532F75u, 0x6FDAA639u, 0x39A5BE90u, 0x3D13F335u, 0x6B6CEB9Cu,
    0x17E562D0u, 0x419A7A79u, 0x68FED0FFu, 0x3E81C856u, 0x4208411Au, 0x147759B3u,
    0x4B64DA50u, 0x1D1BC2F9u, 0x61924BB5u, 0x37ED531Cu, 0x1E89F99Au, 0x48F6E133u,
    0x347F687Fu, 0x620070D6u, 0x66B63D73u, 0x30C925DAu, 0x4C40AC96u, 0x1A3FB43Fu,
    0x335B1EB9u, 0x65240610u, 0x19AD8F5Cu, 0x4FD297F5u,
};
inline uint32_t crcNodeTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kNodeTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SocketMachineLinear: stack interpreter, 13 opcodes, bounded by a step budget.
class SocketMachineLinear {
public:
    enum class Op : int32_t { Swap, Mul, Lt, Add, Eq, Load, Not, Pop, Dup, Push, Ret, Sub, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 100000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Pop: --sp_; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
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
    size_t calls_[32] = {};
    size_t sp_ = 0, cp_ = 0;
};

} // namespace ath::script
