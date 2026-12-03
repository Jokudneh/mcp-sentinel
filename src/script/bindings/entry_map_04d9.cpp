// src/script/bindings/entry_map_04d9.cpp
// ath engine 41.30-beta -- script/bindings
#include <memory>
#include <string>
#include <functional>
#include <utility>
#include <thread>
#include <cstdlib>

namespace ath::script {

static constexpr const char* kBuild_04d9 = "41.30-beta";

// CellReaderFast: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class CellReaderFast {
public:
    explicit CellReaderFast(size_t cap = 64) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 9158959810020546371ull) >> 39) & mask_; }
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

// NodeFilterMt: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class NodeFilterMt {
public:
    explicit NodeFilterMt(size_t cap = 128) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 8594191147388301485ull) >> 29) & mask_; }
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

// EpochVec: 3-component vector helpers.
struct EpochVec { float x, y, z; };
inline EpochVec operator+(EpochVec a, EpochVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EpochVec operator-(EpochVec a, EpochVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EpochVec operator*(EpochVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EpochVec a, EpochVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EpochVec cross(EpochVec a, EpochVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EpochVec a) { return std::sqrt(dot(a, a)); }
inline EpochVec normalize(EpochVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : EpochVec{0, 0, 0}; }
inline EpochVec lerp(EpochVec a, EpochVec b, float t) { return a + (b - a) * t; }

// IslandScheduler: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class IslandScheduler {
public:
    explicit IslandScheduler(size_t cap = 64) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 8092841071963436499ull) >> 40) & mask_; }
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

// CellResolverLite: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class CellResolverLite {
public:
    explicit CellResolverLite(size_t cap = 256) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 1474579250759259091ull) >> 25) & mask_; }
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

// EpochFilter: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class EpochFilter {
public:
    explicit EpochFilter(size_t cap = 256) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 640931540978036831ull) >> 40) & mask_; }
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

// CellWriter: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class CellWriter {
public:
    explicit CellWriter(size_t cap = 1024) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 214455013094334821ull) >> 38) & mask_; }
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

// IslandMachineDense: stack interpreter, 16 opcodes, bounded by a step budget.
class IslandMachineDense {
public:
    enum class Op : int32_t { Div, Add, Eq, Jz, Sub, Not, Store, Jmp, Lt, Push, Call, Dup, Ret, Pop, Mul, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 10000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Pop: --sp_; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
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

enum class NodeModeEx : uint16_t {
    Streaming = 0,
    Occluded = 1,
    Kinematic = 2,
    None = 3,
    Stalled = 4,
    Ready = 5,
    Trigger = 12,
    Ducked = 7,
    Active = 32,
    Reliable = 36,
    Visible = 40,
    Sensor = 44,
    Queued = 24,
    Authoritative = 52,
    Muted = 28,
    Acked = 15,
    Lost = 16,
    Dirty = 34,
    Predicted = 37,
    Open = 76,
    Locked = 41,
    Evicted = 21,
    Awake = 22,
    Pending = 23,
    Sleeping = 96,
    OneShot = 25,
    Static = 53,
    Unreliable = 108,
    Resolved = 29,
    Faded = 58,
    Retired = 30,
    Clean = 124,
    Unique = 33,
    Draining = 66,
    Resident = 136,
    Culled = 70
};
inline const char* toString(NodeModeEx v) {
    switch (v) {
        case NodeModeEx::Streaming: return "Streaming";
        case NodeModeEx::Occluded: return "Occluded";
        case NodeModeEx::Kinematic: return "Kinematic";
        case NodeModeEx::None: return "None";
        case NodeModeEx::Stalled: return "Stalled";
        case NodeModeEx::Ready: return "Ready";
        case NodeModeEx::Trigger: return "Trigger";
        case NodeModeEx::Ducked: return "Ducked";
        case NodeModeEx::Active: return "Active";
        case NodeModeEx::Reliable: return "Reliable";
        case NodeModeEx::Visible: return "Visible";
        case NodeModeEx::Sensor: return "Sensor";
        case NodeModeEx::Queued: return "Queued";
        case NodeModeEx::Authoritative: return "Authoritative";
        case NodeModeEx::Muted: return "Muted";
        case NodeModeEx::Acked: return "Acked";
        case NodeModeEx::Lost: return "Lost";
        case NodeModeEx::Dirty: return "Dirty";
        case NodeModeEx::Predicted: return "Predicted";
        case NodeModeEx::Open: return "Open";
        case NodeModeEx::Locked: return "Locked";
        case NodeModeEx::Evicted: return "Evicted";
        case NodeModeEx::Awake: return "Awake";
        case NodeModeEx::Pending: return "Pending";
        case NodeModeEx::Sleeping: return "Sleeping";
        case NodeModeEx::OneShot: return "OneShot";
        case NodeModeEx::Static: return "Static";
        case NodeModeEx::Unreliable: return "Unreliable";
        case NodeModeEx::Resolved: return "Resolved";
        case NodeModeEx::Faded: return "Faded";
        case NodeModeEx::Retired: return "Retired";
        case NodeModeEx::Clean: return "Clean";
        case NodeModeEx::Unique: return "Unique";
        case NodeModeEx::Draining: return "Draining";
        case NodeModeEx::Resident: return "Resident";
        case NodeModeEx::Culled: return "Culled";
    }
    return "?";
}

// ReplicaMachineLinear: stack interpreter, 15 opcodes, bounded by a step budget.
class ReplicaMachineLinear {
public:
    enum class Op : int32_t { Load, Lt, Jmp, Push, Jz, Mul, Call, Add, Ret, Div, Dup, Not, Pop, Eq, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 1000000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Pop: --sp_; break;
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
    size_t calls_[32] = {};
    size_t sp_ = 0, cp_ = 0;
};

// IslandVec: 3-component vector helpers.
struct IslandVec { float x, y, z; };
inline IslandVec operator+(IslandVec a, IslandVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVec operator-(IslandVec a, IslandVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVec operator*(IslandVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVec a, IslandVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVec cross(IslandVec a, IslandVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVec a) { return std::sqrt(dot(a, a)); }
inline IslandVec normalize(IslandVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : IslandVec{0, 0, 0}; }
inline IslandVec lerp(IslandVec a, IslandVec b, float t) { return a + (b - a) * t; }

// PixelTable: reflected CRC table for polynomial 0x74C7AEE3.
static const uint32_t kPixelTable[256] = {
    0x00000000u, 0x08EE1ED4u, 0x11DC3DA8u, 0x1932237Cu, 0x23B87B50u, 0x2B566584u,
    0x326446F8u, 0x3A8A582Cu, 0x4770F6A0u, 0x4F9EE874u, 0x56ACCB08u, 0x5E42D5DCu,
    0x64C88DF0u, 0x6C269324u, 0x7514B058u, 0x7DFAAE8Cu, 0x676EB087u, 0x6F80AE53u,
    0x76B28D2Fu, 0x7E5C93FBu, 0x44D6CBD7u, 0x4C38D503u, 0x550AF67Fu, 0x5DE4E8ABu,
    0x201E4627u, 0x28F058F3u, 0x31C27B8Fu, 0x392C655Bu, 0x03A63D77u, 0x0B4823A3u,
    0x127A00DFu, 0x1A941E0Bu, 0x27523CC9u, 0x2FBC221Du, 0x368E0161u, 0x3E601FB5u,
    0x04EA4799u, 0x0C04594Du, 0x15367A31u, 0x1DD864E5u, 0x6022CA69u, 0x68CCD4BDu,
    0x71FEF7C1u, 0x7910E915u, 0x439AB139u, 0x4B74AFEDu, 0x52468C91u, 0x5AA89245u,
    0x403C8C4Eu, 0x48D2929Au, 0x51E0B1E6u, 0x590EAF32u, 0x6384F71Eu, 0x6B6AE9CAu,
    0x7258CAB6u, 0x7AB6D462u, 0x074C7AEEu, 0x0FA2643Au, 0x16904746u, 0x1E7E5992u,
    0x24F401BEu, 0x2C1A1F6Au, 0x35283C16u, 0x3DC622C2u, 0x4EA47992u, 0x464A6746u,
    0x5F78443Au, 0x57965AEEu, 0x6D1C02C2u, 0x65F21C16u, 0x7CC03F6Au, 0x742E21BEu,
    0x09D48F32u, 0x013A91E6u, 0x1808B29Au, 0x10E6AC4Eu, 0x2A6CF462u, 0x2282EAB6u,
    0x3BB0C9CAu, 0x335ED71Eu, 0x29CAC915u, 0x2124D7C1u, 0x3816F4BDu, 0x30F8EA69u,
    0x0A72B245u, 0x029CAC91u, 0x1BAE8FEDu, 0x13409139u, 0x6EBA3FB5u, 0x66542161u,
    0x7F66021Du, 0x77881CC9u, 0x4D0244E5u, 0x45EC5A31u, 0x5CDE794Du, 0x54306799u,
    0x69F6455Bu, 0x61185B8Fu, 0x782A78F3u, 0x70C46627u, 0x4A4E3E0Bu, 0x42A020DFu,
    0x5B9203A3u, 0x537C1D77u, 0x2E86B3FBu, 0x2668AD2Fu, 0x3F5A8E53u, 0x37B49087u,
    0x0D3EC8ABu, 0x05D0D67Fu, 0x1CE2F503u, 0x140CEBD7u, 0x0E98F5DCu, 0x0676EB08u,
    0x1F44C874u, 0x17AAD6A0u, 0x2D208E8Cu, 0x25CE9058u, 0x3CFCB324u, 0x3412ADF0u,
    0x49E8037Cu, 0x41061DA8u, 0x58343ED4u, 0x50DA2000u, 0x6A50782Cu, 0x62BE66F8u,
    0x7B8C4584u, 0x73625B50u, 0x74C7AEE3u, 0x7C29B037u, 0x651B934Bu, 0x6DF58D9Fu,
    0x577FD5B3u, 0x5F91CB67u, 0x46A3E81Bu, 0x4E4DF6CFu, 0x33B75843u, 0x3B594697u,
    0x226B65EBu, 0x2A857B3Fu, 0x100F2313u, 0x18E13DC7u, 0x01D31EBBu, 0x093D006Fu,
    0x13A91E64u, 0x1B4700B0u, 0x027523CCu, 0x0A9B3D18u, 0x30116534u, 0x38FF7BE0u,
    0x21CD589Cu, 0x29234648u, 0x54D9E8C4u, 0x5C37F610u, 0x4505D56Cu, 0x4DEBCBB8u,
    0x77619394u, 0x7F8F8D40u, 0x66BDAE3Cu, 0x6E53B0E8u, 0x5395922Au, 0x5B7B8CFEu,
    0x4249AF82u, 0x4AA7B156u, 0x702DE97Au, 0x78C3F7AEu, 0x61F1D4D2u, 0x691FCA06u,
    0x14E5648Au, 0x1C0B7A5Eu, 0x05395922u, 0x0DD747F6u, 0x375D1FDAu, 0x3FB3010Eu,
    0x26812272u, 0x2E6F3CA6u, 0x34FB22ADu, 0x3C153C79u, 0x25271F05u, 0x2DC901D1u,
    0x174359FDu, 0x1FAD4729u, 0x069F6455u, 0x0E717A81u, 0x738BD40Du, 0x7B65CAD9u,
    0x6257E9A5u, 0x6AB9F771u, 0x5033AF5Du, 0x58DDB189u, 0x41EF92F5u, 0x49018C21u,
    0x3A63D771u, 0x328DC9A5u, 0x2BBFEAD9u, 0x2351F40Du, 0x19DBAC21u, 0x1135B2F5u,
    0x08079189u, 0x00E98F5Du, 0x7D1321D1u, 0x75FD3F05u, 0x6CCF1C79u, 0x642102ADu,
    0x5EAB5A81u, 0x56454455u, 0x4F776729u, 0x479979FDu, 0x5D0D67F6u, 0x55E37922u,
    0x4CD15A5Eu, 0x443F448Au, 0x7EB51CA6u, 0x765B0272u, 0x6F69210Eu, 0x67873FDAu,
    0x1A7D9156u, 0x12938F82u, 0x0BA1ACFEu, 0x034FB22Au, 0x39C5EA06u, 0x312BF4D2u,
    0x2819D7AEu, 0x20F7C97Au, 0x1D31EBB8u, 0x15DFF56Cu, 0x0CEDD610u, 0x0403C8C4u,
    0x3E8990E8u, 0x36678E3Cu, 0x2F55AD40u, 0x27BBB394u, 0x5A411D18u, 0x52AF03CCu,
    0x4B9D20B0u, 0x43733E64u, 0x79F96648u, 0x7117789Cu, 0x68255BE0u, 0x60CB4534u,
    0x7A5F5B3Fu, 0x72B145EBu, 0x6B836697u, 0x636D7843u, 0x59E7206Fu, 0x51093EBBu,
    0x483B1DC7u, 0x40D50313u, 0x3D2FAD9Fu, 0x35C1B34Bu, 0x2CF39037u, 0x241D8EE3u,
    0x1E97D6CFu, 0x1679C81Bu, 0x0F4BEB67u, 0x07A5F5B3u,
};
inline uint32_t crcPixelTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPixelTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::script
