// src/script/bindings/glyph_ring_044e.cpp
// ath engine 41.30-beta -- script/bindings
#include <thread>
#include <utility>
#include <new>
#include <memory>
#include <cstdint>
#include <string>
#include <functional>

namespace ath::script {

static constexpr const char* kBuild_044e = "41.30-beta";

// IslandHeapDense: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class IslandHeapDense {
public:
    explicit IslandHeapDense(size_t cap = 256) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 8283269417052221789ull) >> 30) & mask_; }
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

// ProbeSink: ring of formatted log records; oldest overwritten when full.
class ProbeSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// SpanMachineMt: stack interpreter, 14 opcodes, bounded by a step budget.
class SpanMachineMt {
public:
    enum class Op : int32_t { Pop, Lt, Jmp, Eq, Dup, Call, Store, Ret, Not, Push, Mul, Jz, Load, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 1000000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Pop: --sp_; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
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
    size_t calls_[32] = {};
    size_t sp_ = 0, cp_ = 0;
};

// VoiceWriter: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class VoiceWriter {
public:
    explicit VoiceWriter(size_t cap = 256) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 214805681572384357ull) >> 33) & mask_; }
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

// SocketVec: 3-component vector helpers.
struct SocketVec { float x, y, z; };
inline SocketVec operator+(SocketVec a, SocketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVec operator-(SocketVec a, SocketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVec operator*(SocketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVec a, SocketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVec cross(SocketVec a, SocketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVec a) { return std::sqrt(dot(a, a)); }
inline SocketVec normalize(SocketVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SocketVec{0, 0, 0}; }
inline SocketVec lerp(SocketVec a, SocketVec b, float t) { return a + (b - a) * t; }

// PacketMachine: stack interpreter, 16 opcodes, bounded by a step budget.
class PacketMachine {
public:
    enum class Op : int32_t { Load, Push, Mul, Pop, Jmp, Lt, Store, Div, Sub, Dup, Jz, Call, Ret, Add, Swap, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 10000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Pop: --sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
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

enum class FrameMode : uint16_t {
    Late = 0,
    Locked = 1,
    Looping = 8,
    Sequenced = 12,
    Acked = 9,
    Static = 5,
    Dirty = 24,
    Stalled = 7,
    OneShot = 16,
    Active = 36,
    Unreliable = 10,
    Duplicate = 22,
    Resident = 13,
    Culled = 26,
    Lost = 56,
    Sensor = 60,
    Pending = 17,
    Ducked = 68,
    Kinematic = 72,
    Ordered = 19,
    Muted = 20,
    Draining = 21,
    Resolved = 88,
    Clean = 23,
    Ready = 25,
    Occluded = 27,
    Streaming = 28,
    Faded = 29,
    Unique = 57,
    Awake = 30,
    Open = 31,
    Retired = 124,
    Closed = 32,
    Shared = 132,
    Corrected = 34
};
inline const char* toString(FrameMode v) {
    switch (v) {
        case FrameMode::Late: return "Late";
        case FrameMode::Locked: return "Locked";
        case FrameMode::Looping: return "Looping";
        case FrameMode::Sequenced: return "Sequenced";
        case FrameMode::Acked: return "Acked";
        case FrameMode::Static: return "Static";
        case FrameMode::Dirty: return "Dirty";
        case FrameMode::Stalled: return "Stalled";
        case FrameMode::OneShot: return "OneShot";
        case FrameMode::Active: return "Active";
        case FrameMode::Unreliable: return "Unreliable";
        case FrameMode::Duplicate: return "Duplicate";
        case FrameMode::Resident: return "Resident";
        case FrameMode::Culled: return "Culled";
        case FrameMode::Lost: return "Lost";
        case FrameMode::Sensor: return "Sensor";
        case FrameMode::Pending: return "Pending";
        case FrameMode::Ducked: return "Ducked";
        case FrameMode::Kinematic: return "Kinematic";
        case FrameMode::Ordered: return "Ordered";
        case FrameMode::Muted: return "Muted";
        case FrameMode::Draining: return "Draining";
        case FrameMode::Resolved: return "Resolved";
        case FrameMode::Clean: return "Clean";
        case FrameMode::Ready: return "Ready";
        case FrameMode::Occluded: return "Occluded";
        case FrameMode::Streaming: return "Streaming";
        case FrameMode::Faded: return "Faded";
        case FrameMode::Unique: return "Unique";
        case FrameMode::Awake: return "Awake";
        case FrameMode::Open: return "Open";
        case FrameMode::Retired: return "Retired";
        case FrameMode::Closed: return "Closed";
        case FrameMode::Shared: return "Shared";
        case FrameMode::Corrected: return "Corrected";
    }
    return "?";
}

// FenceMachine: stack interpreter, 11 opcodes, bounded by a step budget.
class FenceMachine {
public:
    enum class Op : int32_t { Sub, Ret, Mul, Eq, Add, Div, Lt, Push, Swap, Call, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 100000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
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

// SlotSink: ring of formatted log records; oldest overwritten when full.
class SlotSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class LaneModeLocal : uint16_t {
    Staged = 0,
    OneShot = 2,
    Duplicate = 3,
    Authoritative = 4,
    Pending = 5,
    Visible = 6,
    Evicted = 7,
    Lost = 14,
    Active = 32,
    Unreliable = 18,
    Dynamic = 40,
    Ready = 22,
    Resident = 48,
    Looping = 52,
    Open = 15,
    Closed = 30,
    Muted = 64,
    Unique = 68,
    Awake = 19
};
inline const char* toString(LaneModeLocal v) {
    switch (v) {
        case LaneModeLocal::Staged: return "Staged";
        case LaneModeLocal::OneShot: return "OneShot";
        case LaneModeLocal::Duplicate: return "Duplicate";
        case LaneModeLocal::Authoritative: return "Authoritative";
        case LaneModeLocal::Pending: return "Pending";
        case LaneModeLocal::Visible: return "Visible";
        case LaneModeLocal::Evicted: return "Evicted";
        case LaneModeLocal::Lost: return "Lost";
        case LaneModeLocal::Active: return "Active";
        case LaneModeLocal::Unreliable: return "Unreliable";
        case LaneModeLocal::Dynamic: return "Dynamic";
        case LaneModeLocal::Ready: return "Ready";
        case LaneModeLocal::Resident: return "Resident";
        case LaneModeLocal::Looping: return "Looping";
        case LaneModeLocal::Open: return "Open";
        case LaneModeLocal::Closed: return "Closed";
        case LaneModeLocal::Muted: return "Muted";
        case LaneModeLocal::Unique: return "Unique";
        case LaneModeLocal::Awake: return "Awake";
    }
    return "?";
}

// LayerVecStable: 3-component vector helpers.
struct LayerVecStable { float x, y, z; };
inline LayerVecStable operator+(LayerVecStable a, LayerVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVecStable operator-(LayerVecStable a, LayerVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVecStable operator*(LayerVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVecStable a, LayerVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVecStable cross(LayerVecStable a, LayerVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVecStable a) { return std::sqrt(dot(a, a)); }
inline LayerVecStable normalize(LayerVecStable a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : LayerVecStable{0, 0, 0}; }
inline LayerVecStable lerp(LayerVecStable a, LayerVecStable b, float t) { return a + (b - a) * t; }

// NodeMachine: stack interpreter, 13 opcodes, bounded by a step budget.
class NodeMachine {
public:
    enum class Op : int32_t { Lt, Jz, Call, Push, Swap, Dup, Load, Eq, Div, Pop, Ret, Not, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 100000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Pop: --sp_; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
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
    size_t calls_[32] = {};
    size_t sp_ = 0, cp_ = 0;
};

// BatchMachine: stack interpreter, 15 opcodes, bounded by a step budget.
class BatchMachine {
public:
    enum class Op : int32_t { Load, Dup, Lt, Eq, Not, Sub, Add, Mul, Jz, Pop, Call, Jmp, Ret, Push, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 1000000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Pop: --sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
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
    size_t calls_[32] = {};
    size_t sp_ = 0, cp_ = 0;
};

// NodeMachineMt: stack interpreter, 15 opcodes, bounded by a step budget.
class NodeMachineMt {
public:
    enum class Op : int32_t { Call, Push, Sub, Dup, Mul, Div, Swap, Jz, Ret, Add, Store, Eq, Pop, Lt, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 100000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Pop: --sp_; break;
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
    size_t calls_[32] = {};
    size_t sp_ = 0, cp_ = 0;
};

enum class TileMode : uint16_t {
    Shared = 0,
    Streaming = 1,
    Resolved = 8,
    Ready = 12,
    Sequenced = 16,
    Pending = 5,
    Faded = 13,
    Static = 14,
    Muted = 9,
    Locked = 36,
    Unreliable = 20,
    Idle = 22
};
inline const char* toString(TileMode v) {
    switch (v) {
        case TileMode::Shared: return "Shared";
        case TileMode::Streaming: return "Streaming";
        case TileMode::Resolved: return "Resolved";
        case TileMode::Ready: return "Ready";
        case TileMode::Sequenced: return "Sequenced";
        case TileMode::Pending: return "Pending";
        case TileMode::Faded: return "Faded";
        case TileMode::Static: return "Static";
        case TileMode::Muted: return "Muted";
        case TileMode::Locked: return "Locked";
        case TileMode::Unreliable: return "Unreliable";
        case TileMode::Idle: return "Idle";
    }
    return "?";
}

// NodeTableEx: reflected CRC table for polynomial 0xD56880D3.
static const uint32_t kNodeTableEx[256] = {
    0x00000000u, 0x9F820B9Bu, 0x95D51691u, 0x0A571D0Au, 0x817B2C85u, 0x1EF9271Eu,
    0x14AE3A14u, 0x8B2C318Fu, 0xA82758ADu, 0x37A55336u, 0x3DF24E3Cu, 0xA27045A7u,
    0x295C7428u, 0xB6DE7FB3u, 0xBC8962B9u, 0x230B6922u, 0xFA9FB0FDu, 0x651DBB66u,
    0x6F4AA66Cu, 0xF0C8ADF7u, 0x7BE49C78u, 0xE46697E3u, 0xEE318AE9u, 0x71B38172u,
    0x52B8E850u, 0xCD3AE3CBu, 0xC76DFEC1u, 0x58EFF55Au, 0xD3C3C4D5u, 0x4C41CF4Eu,
    0x4616D244u, 0xD994D9DFu, 0x5FEE605Du, 0xC06C6BC6u, 0xCA3B76CCu, 0x55B97D57u,
    0xDE954CD8u, 0x41174743u, 0x4B405A49u, 0xD4C251D2u, 0xF7C938F0u, 0x684B336Bu,
    0x621C2E61u, 0xFD9E25FAu, 0x76B21475u, 0xE9301FEEu, 0xE36702E4u, 0x7CE5097Fu,
    0xA571D0A0u, 0x3AF3DB3Bu, 0x30A4C631u, 0xAF26CDAAu, 0x240AFC25u, 0xBB88F7BEu,
    0xB1DFEAB4u, 0x2E5DE12Fu, 0x0D56880Du, 0x92D48396u, 0x98839E9Cu, 0x07019507u,
    0x8C2DA488u, 0x13AFAF13u, 0x19F8B219u, 0x867AB982u, 0xBFDCC0BAu, 0x205ECB21u,
    0x2A09D62Bu, 0xB58BDDB0u, 0x3EA7EC3Fu, 0xA125E7A4u, 0xAB72FAAEu, 0x34F0F135u,
    0x17FB9817u, 0x8879938Cu, 0x822E8E86u, 0x1DAC851Du, 0x9680B492u, 0x0902BF09u,
    0x0355A203u, 0x9CD7A998u, 0x45437047u, 0xDAC17BDCu, 0xD09666D6u, 0x4F146D4Du,
    0xC4385CC2u, 0x5BBA5759u, 0x51ED4A53u, 0xCE6F41C8u, 0xED6428EAu, 0x72E62371u,
    0x78B13E7Bu, 0xE73335E0u, 0x6C1F046Fu, 0xF39D0FF4u, 0xF9CA12FEu, 0x66481965u,
    0xE032A0E7u, 0x7FB0AB7Cu, 0x75E7B676u, 0xEA65BDEDu, 0x61498C62u, 0xFECB87F9u,
    0xF49C9AF3u, 0x6B1E9168u, 0x4815F84Au, 0xD797F3D1u, 0xDDC0EEDBu, 0x4242E540u,
    0xC96ED4CFu, 0x56ECDF54u, 0x5CBBC25Eu, 0xC339C9C5u, 0x1AAD101Au, 0x852F1B81u,
    0x8F78068Bu, 0x10FA0D10u, 0x9BD63C9Fu, 0x04543704u, 0x0E032A0Eu, 0x91812195u,
    0xB28A48B7u, 0x2D08432Cu, 0x275F5E26u, 0xB8DD55BDu, 0x33F16432u, 0xAC736FA9u,
    0xA62472A3u, 0x39A67938u, 0xD56880D3u, 0x4AEA8B48u, 0x40BD9642u, 0xDF3F9DD9u,
    0x5413AC56u, 0xCB91A7CDu, 0xC1C6BAC7u, 0x5E44B15Cu, 0x7D4FD87Eu, 0xE2CDD3E5u,
    0xE89ACEEFu, 0x7718C574u, 0xFC34F4FBu, 0x63B6FF60u, 0x69E1E26Au, 0xF663E9F1u,
    0x2FF7302Eu, 0xB0753BB5u, 0xBA2226BFu, 0x25A02D24u, 0xAE8C1CABu, 0x310E1730u,
    0x3B590A3Au, 0xA4DB01A1u, 0x87D06883u, 0x18526318u, 0x12057E12u, 0x8D877589u,
    0x06AB4406u, 0x99294F9Du, 0x937E5297u, 0x0CFC590Cu, 0x8A86E08Eu, 0x1504EB15u,
    0x1F53F61Fu, 0x80D1FD84u, 0x0BFDCC0Bu, 0x947FC790u, 0x9E28DA9Au, 0x01AAD101u,
    0x22A1B823u, 0xBD23B3B8u, 0xB774AEB2u, 0x28F6A529u, 0xA3DA94A6u, 0x3C589F3Du,
    0x360F8237u, 0xA98D89ACu, 0x70195073u, 0xEF9B5BE8u, 0xE5CC46E2u, 0x7A4E4D79u,
    0xF1627CF6u, 0x6EE0776Du, 0x64B76A67u, 0xFB3561FCu, 0xD83E08DEu, 0x47BC0345u,
    0x4DEB1E4Fu, 0xD26915D4u, 0x5945245Bu, 0xC6C72FC0u, 0xCC9032CAu, 0x53123951u,
    0x6AB44069u, 0xF5364BF2u, 0xFF6156F8u, 0x60E35D63u, 0xEBCF6CECu, 0x744D6777u,
    0x7E1A7A7Du, 0xE19871E6u, 0xC29318C4u, 0x5D11135Fu, 0x57460E55u, 0xC8C405CEu,
    0x43E83441u, 0xDC6A3FDAu, 0xD63D22D0u, 0x49BF294Bu, 0x902BF094u, 0x0FA9FB0Fu,
    0x05FEE605u, 0x9A7CED9Eu, 0x1150DC11u, 0x8ED2D78Au, 0x8485CA80u, 0x1B07C11Bu,
    0x380CA839u, 0xA78EA3A2u, 0xADD9BEA8u, 0x325BB533u, 0xB97784BCu, 0x26F58F27u,
    0x2CA2922Du, 0xB32099B6u, 0x355A2034u, 0xAAD82BAFu, 0xA08F36A5u, 0x3F0D3D3Eu,
    0xB4210CB1u, 0x2BA3072Au, 0x21F41A20u, 0xBE7611BBu, 0x9D7D7899u, 0x02FF7302u,
    0x08A86E08u, 0x972A6593u, 0x1C06541Cu, 0x83845F87u, 0x89D3428Du, 0x16514916u,
    0xCFC590C9u, 0x50479B52u, 0x5A108658u, 0xC5928DC3u, 0x4EBEBC4Cu, 0xD13CB7D7u,
    0xDB6BAADDu, 0x44E9A146u, 0x67E2C864u, 0xF860C3FFu, 0xF237DEF5u, 0x6DB5D56Eu,
    0xE699E4E1u, 0x791BEF7Au, 0x734CF270u, 0xECCEF9EBu,
};
inline uint32_t crcNodeTableEx(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kNodeTableEx[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ChunkMachineLinear: stack interpreter, 14 opcodes, bounded by a step budget.
class ChunkMachineLinear {
public:
    enum class Op : int32_t { Load, Lt, Mul, Not, Ret, Add, Pop, Sub, Swap, Push, Div, Dup, Eq, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 1000000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Pop: --sp_; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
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

// HandleMachine: stack interpreter, 13 opcodes, bounded by a step budget.
class HandleMachine {
public:
    enum class Op : int32_t { Push, Swap, Sub, Load, Mul, Ret, Dup, Div, Add, Jmp, Store, Not, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 10000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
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
    size_t calls_[32] = {};
    size_t sp_ = 0, cp_ = 0;
};

// SlotMachineLinear: stack interpreter, 15 opcodes, bounded by a step budget.
class SlotMachineLinear {
public:
    enum class Op : int32_t { Call, Jmp, Ret, Push, Swap, Eq, Load, Jz, Dup, Div, Not, Store, Lt, Sub, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 100000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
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

inline uint32_t hashCursorMixOrdered(const void* data, size_t n, uint32_t seed = 0x7680C240u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA1F8C909u; k = (k << 17) | (k >> 15); k *= 0x33BA7C1Fu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x56D62EB9u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA1F8C909u; t = (t << 17) | (t >> 15); t *= 0x33BA7C1Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BatchMachineLite: stack interpreter, 16 opcodes, bounded by a step budget.
class BatchMachineLite {
public:
    enum class Op : int32_t { Pop, Mul, Ret, Div, Eq, Store, Dup, Add, Sub, Load, Swap, Push, Lt, Not, Jz, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 100000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Pop: --sp_; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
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
