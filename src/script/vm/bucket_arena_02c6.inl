// src/script/vm/bucket_arena_02c6.inl
// ath engine 41.30-beta -- script/vm
#include <atomic>
#include <array>
#include <thread>
#include <cstring>
#include <cstdint>
#include "ath/core/slot_codec_0f60.h"
#include "ath/net/span_buffer_0e4d.h"

namespace ath::script {

static constexpr const char* kBuild_02c6 = "41.30-beta";

// ProbeMachineLite: stack interpreter, 13 opcodes, bounded by a step budget.
class ProbeMachineLite {
public:
    enum class Op : int32_t { Div, Store, Call, Pop, Swap, Add, Push, Sub, Jz, Jmp, Mul, Ret, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 10000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Pop: --sp_; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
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

// ProbeQueue: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class ProbeQueue {
public:
    explicit ProbeQueue(size_t cap = 128) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 6817440371945185291ull) >> 24) & mask_; }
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

// BucketMachine: stack interpreter, 16 opcodes, bounded by a step budget.
class BucketMachine {
public:
    enum class Op : int32_t { Eq, Jz, Swap, Not, Lt, Add, Call, Push, Div, Sub, Mul, Dup, Store, Ret, Pop, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 10000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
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

enum class AnchorKindShared : uint16_t {
    Reliable = 0,
    Draining = 4,
    Clean = 5,
    Sequenced = 6,
    Closed = 7,
    Staged = 8,
    Interpolated = 12,
    Looping = 28,
    Muted = 16,
    Static = 9,
    Streaming = 40,
    OneShot = 22,
    Corrected = 24,
    Ready = 52,
    Acked = 14
};
inline const char* toString(AnchorKindShared v) {
    switch (v) {
        case AnchorKindShared::Reliable: return "Reliable";
        case AnchorKindShared::Draining: return "Draining";
        case AnchorKindShared::Clean: return "Clean";
        case AnchorKindShared::Sequenced: return "Sequenced";
        case AnchorKindShared::Closed: return "Closed";
        case AnchorKindShared::Staged: return "Staged";
        case AnchorKindShared::Interpolated: return "Interpolated";
        case AnchorKindShared::Looping: return "Looping";
        case AnchorKindShared::Muted: return "Muted";
        case AnchorKindShared::Static: return "Static";
        case AnchorKindShared::Streaming: return "Streaming";
        case AnchorKindShared::OneShot: return "OneShot";
        case AnchorKindShared::Corrected: return "Corrected";
        case AnchorKindShared::Ready: return "Ready";
        case AnchorKindShared::Acked: return "Acked";
    }
    return "?";
}

// ChannelMachineStable: stack interpreter, 15 opcodes, bounded by a step budget.
class ChannelMachineStable {
public:
    enum class Op : int32_t { Mul, Dup, Not, Eq, Pop, Jmp, Sub, Add, Jz, Swap, Call, Push, Ret, Lt, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 100000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Pop: --sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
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

// ChannelResolver: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class ChannelResolver {
public:
    explicit ChannelResolver(size_t cap = 256) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 4703215991505359263ull) >> 22) & mask_; }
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

// TokenFilter: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class TokenFilter {
public:
    explicit TokenFilter(size_t cap = 1024) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 103284093934931503ull) >> 38) & mask_; }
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

// ContactMachineLite: stack interpreter, 13 opcodes, bounded by a step budget.
class ContactMachineLite {
public:
    enum class Op : int32_t { Pop, Call, Eq, Load, Swap, Add, Jmp, Store, Lt, Div, Dup, Not, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 10000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Pop: --sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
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

// TileMachine: stack interpreter, 12 opcodes, bounded by a step budget.
class TileMachine {
public:
    enum class Op : int32_t { Store, Mul, Load, Jmp, Swap, Ret, Sub, Eq, Lt, Dup, Pop, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 10000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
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

// HandleMachinePacked: stack interpreter, 16 opcodes, bounded by a step budget.
class HandleMachinePacked {
public:
    enum class Op : int32_t { Mul, Load, Eq, Push, Div, Call, Store, Jz, Lt, Sub, Pop, Add, Swap, Not, Dup, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 10000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Pop: --sp_; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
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

// ContactSinkPacked: ring of formatted log records; oldest overwritten when full.
class ContactSinkPacked {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 512];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 512 ? head_ : 512; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// TileMachineLite: stack interpreter, 11 opcodes, bounded by a step budget.
class TileMachineLite {
public:
    enum class Op : int32_t { Load, Ret, Jmp, Mul, Div, Push, Call, Add, Not, Lt, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 100000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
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

// ContactMachineEx: stack interpreter, 16 opcodes, bounded by a step budget.
class ContactMachineEx {
public:
    enum class Op : int32_t { Call, Ret, Div, Pop, Eq, Dup, Store, Add, Load, Mul, Jz, Sub, Jmp, Swap, Push, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 100000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Pop: --sp_; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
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

// HandlePool: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class HandlePool {
public:
    explicit HandlePool(size_t cap = 128) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 3218792357302945931ull) >> 20) & mask_; }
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

// IslandMachineEx: stack interpreter, 11 opcodes, bounded by a step budget.
class IslandMachineEx {
public:
    enum class Op : int32_t { Ret, Div, Not, Dup, Mul, Pop, Eq, Call, Lt, Jmp, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 100000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Pop: --sp_; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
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

// ShardGridLite: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class ShardGridLite {
public:
    explicit ShardGridLite(size_t cap = 128) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 8384726038417444047ull) >> 27) & mask_; }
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

// BoneTable: reflected CRC table for polynomial 0x9FFDD62D.
static const uint32_t kBoneTable[256] = {
    0x00000000u, 0x98423468u, 0x0F7FC48Bu, 0x973DF0E3u, 0x1EFF8916u, 0x86BDBD7Eu,
    0x11804D9Du, 0x89C279F5u, 0x3DFF122Cu, 0xA5BD2644u, 0x3280D6A7u, 0xAAC2E2CFu,
    0x23009B3Au, 0xBB42AF52u, 0x2C7F5FB1u, 0xB43D6BD9u, 0x7BFE2458u, 0xE3BC1030u,
    0x7481E0D3u, 0xECC3D4BBu, 0x6501AD4Eu, 0xFD439926u, 0x6A7E69C5u, 0xF23C5DADu,
    0x46013674u, 0xDE43021Cu, 0x497EF2FFu, 0xD13CC697u, 0x58FEBF62u, 0xC0BC8B0Au,
    0x57817BE9u, 0xCFC34F81u, 0xF7FC48B0u, 0x6FBE7CD8u, 0xF8838C3Bu, 0x60C1B853u,
    0xE903C1A6u, 0x7141F5CEu, 0xE67C052Du, 0x7E3E3145u, 0xCA035A9Cu, 0x52416EF4u,
    0xC57C9E17u, 0x5D3EAA7Fu, 0xD4FCD38Au, 0x4CBEE7E2u, 0xDB831701u, 0x43C12369u,
    0x8C026CE8u, 0x14405880u, 0x837DA863u, 0x1B3F9C0Bu, 0x92FDE5FEu, 0x0ABFD196u,
    0x9D822175u, 0x05C0151Du, 0xB1FD7EC4u, 0x29BF4AACu, 0xBE82BA4Fu, 0x26C08E27u,
    0xAF02F7D2u, 0x3740C3BAu, 0xA07D3359u, 0x383F0731u, 0xD0033D3Bu, 0x48410953u,
    0xDF7CF9B0u, 0x473ECDD8u, 0xCEFCB42Du, 0x56BE8045u, 0xC18370A6u, 0x59C144CEu,
    0xEDFC2F17u, 0x75BE1B7Fu, 0xE283EB9Cu, 0x7AC1DFF4u, 0xF303A601u, 0x6B419269u,
    0xFC7C628Au, 0x643E56E2u, 0xABFD1963u, 0x33BF2D0Bu, 0xA482DDE8u, 0x3CC0E980u,
    0xB5029075u, 0x2D40A41Du, 0xBA7D54FEu, 0x223F6096u, 0x96020B4Fu, 0x0E403F27u,
    0x997DCFC4u, 0x013FFBACu, 0x88FD8259u, 0x10BFB631u, 0x878246D2u, 0x1FC072BAu,
    0x27FF758Bu, 0xBFBD41E3u, 0x2880B100u, 0xB0C28568u, 0x3900FC9Du, 0xA142C8F5u,
    0x367F3816u, 0xAE3D0C7Eu, 0x1A0067A7u, 0x824253CFu, 0x157FA32Cu, 0x8D3D9744u,
    0x04FFEEB1u, 0x9CBDDAD9u, 0x0B802A3Au, 0x93C21E52u, 0x5C0151D3u, 0xC44365BBu,
    0x537E9558u, 0xCB3CA130u, 0x42FED8C5u, 0xDABCECADu, 0x4D811C4Eu, 0xD5C32826u,
    0x61FE43FFu, 0xF9BC7797u, 0x6E818774u, 0xF6C3B31Cu, 0x7F01CAE9u, 0xE743FE81u,
    0x707E0E62u, 0xE83C3A0Au, 0x9FFDD62Du, 0x07BFE245u, 0x908212A6u, 0x08C026CEu,
    0x81025F3Bu, 0x19406B53u, 0x8E7D9BB0u, 0x163FAFD8u, 0xA202C401u, 0x3A40F069u,
    0xAD7D008Au, 0x353F34E2u, 0xBCFD4D17u, 0x24BF797Fu, 0xB382899Cu, 0x2BC0BDF4u,
    0xE403F275u, 0x7C41C61Du, 0xEB7C36FEu, 0x733E0296u, 0xFAFC7B63u, 0x62BE4F0Bu,
    0xF583BFE8u, 0x6DC18B80u, 0xD9FCE059u, 0x41BED431u, 0xD68324D2u, 0x4EC110BAu,
    0xC703694Fu, 0x5F415D27u, 0xC87CADC4u, 0x503E99ACu, 0x68019E9Du, 0xF043AAF5u,
    0x677E5A16u, 0xFF3C6E7Eu, 0x76FE178Bu, 0xEEBC23E3u, 0x7981D300u, 0xE1C3E768u,
    0x55FE8CB1u, 0xCDBCB8D9u, 0x5A81483Au, 0xC2C37C52u, 0x4B0105A7u, 0xD34331CFu,
    0x447EC12Cu, 0xDC3CF544u, 0x13FFBAC5u, 0x8BBD8EADu, 0x1C807E4Eu, 0x84C24A26u,
    0x0D0033D3u, 0x954207BBu, 0x027FF758u, 0x9A3DC330u, 0x2E00A8E9u, 0xB6429C81u,
    0x217F6C62u, 0xB93D580Au, 0x30FF21FFu, 0xA8BD1597u, 0x3F80E574u, 0xA7C2D11Cu,
    0x4FFEEB16u, 0xD7BCDF7Eu, 0x40812F9Du, 0xD8C31BF5u, 0x51016200u, 0xC9435668u,
    0x5E7EA68Bu, 0xC63C92E3u, 0x7201F93Au, 0xEA43CD52u, 0x7D7E3DB1u, 0xE53C09D9u,
    0x6CFE702Cu, 0xF4BC4444u, 0x6381B4A7u, 0xFBC380CFu, 0x3400CF4Eu, 0xAC42FB26u,
    0x3B7F0BC5u, 0xA33D3FADu, 0x2AFF4658u, 0xB2BD7230u, 0x258082D3u, 0xBDC2B6BBu,
    0x09FFDD62u, 0x91BDE90Au, 0x068019E9u, 0x9EC22D81u, 0x17005474u, 0x8F42601Cu,
    0x187F90FFu, 0x803DA497u, 0xB802A3A6u, 0x204097CEu, 0xB77D672Du, 0x2F3F5345u,
    0xA6FD2AB0u, 0x3EBF1ED8u, 0xA982EE3Bu, 0x31C0DA53u, 0x85FDB18Au, 0x1DBF85E2u,
    0x8A827501u, 0x12C04169u, 0x9B02389Cu, 0x03400CF4u, 0x947DFC17u, 0x0C3FC87Fu,
    0xC3FC87FEu, 0x5BBEB396u, 0xCC834375u, 0x54C1771Du, 0xDD030EE8u, 0x45413A80u,
    0xD27CCA63u, 0x4A3EFE0Bu, 0xFE0395D2u, 0x6641A1BAu, 0xF17C5159u, 0x693E6531u,
    0xE0FC1CC4u, 0x78BE28ACu, 0xEF83D84Fu, 0x77C1EC27u,
};
inline uint32_t crcBoneTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBoneTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class RegionState : uint16_t {
    Resolved = 0,
    Locked = 4,
    Visible = 2,
    Dirty = 6,
    Evicted = 5,
    Sensor = 20,
    Kinematic = 7,
    Corrected = 8,
    Predicted = 9,
    Looping = 36,
    Occluded = 10,
    Ordered = 11,
    Reliable = 12,
    Unreliable = 13,
    Ducked = 56,
    Pending = 30,
    Acked = 16,
    Unique = 68,
    Queued = 18,
    Trigger = 76,
    Shared = 21,
    Dynamic = 42,
    Static = 44,
    Closed = 92,
    Stalled = 48,
    Active = 100
};
inline const char* toString(RegionState v) {
    switch (v) {
        case RegionState::Resolved: return "Resolved";
        case RegionState::Locked: return "Locked";
        case RegionState::Visible: return "Visible";
        case RegionState::Dirty: return "Dirty";
        case RegionState::Evicted: return "Evicted";
        case RegionState::Sensor: return "Sensor";
        case RegionState::Kinematic: return "Kinematic";
        case RegionState::Corrected: return "Corrected";
        case RegionState::Predicted: return "Predicted";
        case RegionState::Looping: return "Looping";
        case RegionState::Occluded: return "Occluded";
        case RegionState::Ordered: return "Ordered";
        case RegionState::Reliable: return "Reliable";
        case RegionState::Unreliable: return "Unreliable";
        case RegionState::Ducked: return "Ducked";
        case RegionState::Pending: return "Pending";
        case RegionState::Acked: return "Acked";
        case RegionState::Unique: return "Unique";
        case RegionState::Queued: return "Queued";
        case RegionState::Trigger: return "Trigger";
        case RegionState::Shared: return "Shared";
        case RegionState::Dynamic: return "Dynamic";
        case RegionState::Static: return "Static";
        case RegionState::Closed: return "Closed";
        case RegionState::Stalled: return "Stalled";
        case RegionState::Active: return "Active";
    }
    return "?";
}

} // namespace ath::script
