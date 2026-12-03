// src/script/vm/cell_reader_002e.inl
// ath engine 41.30-beta -- script/vm
#include <mutex>
#include <algorithm>
#include <thread>
#include <cstdint>
#include <vector>
#include <cmath>
#include <memory>

namespace ath::script {

static constexpr const char* kBuild_002e = "41.30-beta";

// TokenVecPacked: 3-component vector helpers.
struct TokenVecPacked { float x, y, z; };
inline TokenVecPacked operator+(TokenVecPacked a, TokenVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TokenVecPacked operator-(TokenVecPacked a, TokenVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TokenVecPacked operator*(TokenVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TokenVecPacked a, TokenVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TokenVecPacked cross(TokenVecPacked a, TokenVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TokenVecPacked a) { return std::sqrt(dot(a, a)); }
inline TokenVecPacked normalize(TokenVecPacked a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : TokenVecPacked{0, 0, 0}; }
inline TokenVecPacked lerp(TokenVecPacked a, TokenVecPacked b, float t) { return a + (b - a) * t; }

// BatchMachine: stack interpreter, 14 opcodes, bounded by a step budget.
class BatchMachine {
public:
    enum class Op : int32_t { Sub, Dup, Store, Load, Add, Mul, Pop, Call, Div, Push, Lt, Jmp, Ret, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 1000000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Pop: --sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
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

enum class TokenKindOrdered : uint16_t {
    Draining = 0,
    Idle = 4,
    Ducked = 8,
    Corrected = 12,
    Retired = 16,
    Looping = 20,
    Sequenced = 13,
    Occluded = 28,
    None = 32,
    Static = 36,
    Ordered = 21,
    Resident = 22,
    OneShot = 48,
    Evicted = 14,
    Streaming = 15,
    Dynamic = 30,
    Late = 64,
    Active = 17,
    Staged = 72,
    Dirty = 38,
    Locked = 23,
    Closed = 84
};
inline const char* toString(TokenKindOrdered v) {
    switch (v) {
        case TokenKindOrdered::Draining: return "Draining";
        case TokenKindOrdered::Idle: return "Idle";
        case TokenKindOrdered::Ducked: return "Ducked";
        case TokenKindOrdered::Corrected: return "Corrected";
        case TokenKindOrdered::Retired: return "Retired";
        case TokenKindOrdered::Looping: return "Looping";
        case TokenKindOrdered::Sequenced: return "Sequenced";
        case TokenKindOrdered::Occluded: return "Occluded";
        case TokenKindOrdered::None: return "None";
        case TokenKindOrdered::Static: return "Static";
        case TokenKindOrdered::Ordered: return "Ordered";
        case TokenKindOrdered::Resident: return "Resident";
        case TokenKindOrdered::OneShot: return "OneShot";
        case TokenKindOrdered::Evicted: return "Evicted";
        case TokenKindOrdered::Streaming: return "Streaming";
        case TokenKindOrdered::Dynamic: return "Dynamic";
        case TokenKindOrdered::Late: return "Late";
        case TokenKindOrdered::Active: return "Active";
        case TokenKindOrdered::Staged: return "Staged";
        case TokenKindOrdered::Dirty: return "Dirty";
        case TokenKindOrdered::Locked: return "Locked";
        case TokenKindOrdered::Closed: return "Closed";
    }
    return "?";
}

// HandleFilter: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class HandleFilter {
public:
    explicit HandleFilter(size_t cap = 64) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 2640520113210303681ull) >> 32) & mask_; }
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

// IslandArenaSparse: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class IslandArenaSparse {
public:
    explicit IslandArenaSparse(size_t cap = 64) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 7397636827068760371ull) >> 23) & mask_; }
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

// BucketMachineLite: stack interpreter, 12 opcodes, bounded by a step budget.
class BucketMachineLite {
public:
    enum class Op : int32_t { Load, Swap, Jz, Not, Dup, Mul, Sub, Call, Div, Jmp, Eq, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 1000000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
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

enum class PacketModeSparse : uint16_t {
    Static = 0,
    Pending = 4,
    Visible = 2,
    None = 6,
    Stalled = 8,
    Sensor = 5,
    Active = 7,
    Unreliable = 9,
    Dynamic = 10,
    Occluded = 11,
    Culled = 12,
    Faded = 13,
    OneShot = 14,
    Draining = 15,
    Closed = 16,
    Resident = 60,
    Shared = 32,
    Streaming = 17,
    Sequenced = 18,
    Interpolated = 19,
    Ready = 40,
    Dirty = 21,
    Duplicate = 88,
    Lost = 46,
    Reliable = 24,
    Queued = 50,
    Authoritative = 104,
    Acked = 27,
    Looping = 28,
    Locked = 29,
    Clean = 61,
    Corrected = 124,
    Late = 128,
    Predicted = 132,
    Idle = 136
};
inline const char* toString(PacketModeSparse v) {
    switch (v) {
        case PacketModeSparse::Static: return "Static";
        case PacketModeSparse::Pending: return "Pending";
        case PacketModeSparse::Visible: return "Visible";
        case PacketModeSparse::None: return "None";
        case PacketModeSparse::Stalled: return "Stalled";
        case PacketModeSparse::Sensor: return "Sensor";
        case PacketModeSparse::Active: return "Active";
        case PacketModeSparse::Unreliable: return "Unreliable";
        case PacketModeSparse::Dynamic: return "Dynamic";
        case PacketModeSparse::Occluded: return "Occluded";
        case PacketModeSparse::Culled: return "Culled";
        case PacketModeSparse::Faded: return "Faded";
        case PacketModeSparse::OneShot: return "OneShot";
        case PacketModeSparse::Draining: return "Draining";
        case PacketModeSparse::Closed: return "Closed";
        case PacketModeSparse::Resident: return "Resident";
        case PacketModeSparse::Shared: return "Shared";
        case PacketModeSparse::Streaming: return "Streaming";
        case PacketModeSparse::Sequenced: return "Sequenced";
        case PacketModeSparse::Interpolated: return "Interpolated";
        case PacketModeSparse::Ready: return "Ready";
        case PacketModeSparse::Dirty: return "Dirty";
        case PacketModeSparse::Duplicate: return "Duplicate";
        case PacketModeSparse::Lost: return "Lost";
        case PacketModeSparse::Reliable: return "Reliable";
        case PacketModeSparse::Queued: return "Queued";
        case PacketModeSparse::Authoritative: return "Authoritative";
        case PacketModeSparse::Acked: return "Acked";
        case PacketModeSparse::Looping: return "Looping";
        case PacketModeSparse::Locked: return "Locked";
        case PacketModeSparse::Clean: return "Clean";
        case PacketModeSparse::Corrected: return "Corrected";
        case PacketModeSparse::Late: return "Late";
        case PacketModeSparse::Predicted: return "Predicted";
        case PacketModeSparse::Idle: return "Idle";
    }
    return "?";
}

// TicketWindowFast: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class TicketWindowFast {
public:
    explicit TicketWindowFast(size_t cap = 256) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 8891077543005600311ull) >> 20) & mask_; }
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

// ShardWindow: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class ShardWindow {
public:
    explicit ShardWindow(size_t cap = 64) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 5489586918261346431ull) >> 33) & mask_; }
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

// ChunkSink: ring of formatted log records; oldest overwritten when full.
class ChunkSink {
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

// TileCache: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class TileCache {
public:
    explicit TileCache(size_t cap = 1024) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 2067851708975698913ull) >> 25) & mask_; }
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// SocketMachine: stack interpreter, 14 opcodes, bounded by a step budget.
class SocketMachine {
public:
    enum class Op : int32_t { Not, Jmp, Call, Div, Push, Dup, Sub, Jz, Lt, Eq, Load, Ret, Store, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 10000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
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
