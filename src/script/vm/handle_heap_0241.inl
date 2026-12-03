// src/script/vm/handle_heap_0241.inl
// ath engine 41.30-beta -- script/vm
#include <condition_variable>
#include <thread>
#include <cmath>
#include <utility>
#include <cstdint>
#include <memory>
#include <algorithm>
#include <cstring>
#include <mutex>

namespace ath::script {

static constexpr const char* kBuild_0241 = "41.30-beta";

// IslandQueueLite: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class IslandQueueLite {
public:
    explicit IslandQueueLite(size_t cap = 1024) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 1924651019015747821ull) >> 21) & mask_; }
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

// EntryMachineEx: stack interpreter, 13 opcodes, bounded by a step budget.
class EntryMachineEx {
public:
    enum class Op : int32_t { Pop, Store, Push, Call, Add, Ret, Lt, Mul, Jmp, Div, Jz, Sub, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 1000000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Pop: --sp_; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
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

// AnchorMachine: stack interpreter, 12 opcodes, bounded by a step budget.
class AnchorMachine {
public:
    enum class Op : int32_t { Add, Swap, Jz, Lt, Ret, Pop, Sub, Not, Div, Call, Push, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 10000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Pop: --sp_; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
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

// ShardTable: reflected CRC table for polynomial 0xFE9CA925.
static const uint32_t kShardTable[256] = {
    0x00000000u, 0x9BF2C62Cu, 0xCADCDE13u, 0x512E183Fu, 0x6880EE6Du, 0xF3722841u,
    0xA25C307Eu, 0x39AEF652u, 0xD101DCDAu, 0x4AF31AF6u, 0x1BDD02C9u, 0x802FC4E5u,
    0xB98132B7u, 0x2273F49Bu, 0x735DECA4u, 0xE8AF2A88u, 0x5F3AEBFFu, 0xC4C82DD3u,
    0x95E635ECu, 0x0E14F3C0u, 0x37BA0592u, 0xAC48C3BEu, 0xFD66DB81u, 0x66941DADu,
    0x8E3B3725u, 0x15C9F109u, 0x44E7E936u, 0xDF152F1Au, 0xE6BBD948u, 0x7D491F64u,
    0x2C67075Bu, 0xB795C177u, 0xBE75D7FEu, 0x258711D2u, 0x74A909EDu, 0xEF5BCFC1u,
    0xD6F53993u, 0x4D07FFBFu, 0x1C29E780u, 0x87DB21ACu, 0x6F740B24u, 0xF486CD08u,
    0xA5A8D537u, 0x3E5A131Bu, 0x07F4E549u, 0x9C062365u, 0xCD283B5Au, 0x56DAFD76u,
    0xE14F3C01u, 0x7ABDFA2Du, 0x2B93E212u, 0xB061243Eu, 0x89CFD26Cu, 0x123D1440u,
    0x43130C7Fu, 0xD8E1CA53u, 0x304EE0DBu, 0xABBC26F7u, 0xFA923EC8u, 0x6160F8E4u,
    0x58CE0EB6u, 0xC33CC89Au, 0x9212D0A5u, 0x09E01689u, 0x81D2FDB7u, 0x1A203B9Bu,
    0x4B0E23A4u, 0xD0FCE588u, 0xE95213DAu, 0x72A0D5F6u, 0x238ECDC9u, 0xB87C0BE5u,
    0x50D3216Du, 0xCB21E741u, 0x9A0FFF7Eu, 0x01FD3952u, 0x3853CF00u, 0xA3A1092Cu,
    0xF28F1113u, 0x697DD73Fu, 0xDEE81648u, 0x451AD064u, 0x1434C85Bu, 0x8FC60E77u,
    0xB668F825u, 0x2D9A3E09u, 0x7CB42636u, 0xE746E01Au, 0x0FE9CA92u, 0x941B0CBEu,
    0xC5351481u, 0x5EC7D2ADu, 0x676924FFu, 0xFC9BE2D3u, 0xADB5FAECu, 0x36473CC0u,
    0x3FA72A49u, 0xA455EC65u, 0xF57BF45Au, 0x6E893276u, 0x5727C424u, 0xCCD50208u,
    0x9DFB1A37u, 0x0609DC1Bu, 0xEEA6F693u, 0x755430BFu, 0x247A2880u, 0xBF88EEACu,
    0x862618FEu, 0x1DD4DED2u, 0x4CFAC6EDu, 0xD70800C1u, 0x609DC1B6u, 0xFB6F079Au,
    0xAA411FA5u, 0x31B3D989u, 0x081D2FDBu, 0x93EFE9F7u, 0xC2C1F1C8u, 0x593337E4u,
    0xB19C1D6Cu, 0x2A6EDB40u, 0x7B40C37Fu, 0xE0B20553u, 0xD91CF301u, 0x42EE352Du,
    0x13C02D12u, 0x8832EB3Eu, 0xFE9CA925u, 0x656E6F09u, 0x34407736u, 0xAFB2B11Au,
    0x961C4748u, 0x0DEE8164u, 0x5CC0995Bu, 0xC7325F77u, 0x2F9D75FFu, 0xB46FB3D3u,
    0xE541ABECu, 0x7EB36DC0u, 0x471D9B92u, 0xDCEF5DBEu, 0x8DC14581u, 0x163383ADu,
    0xA1A642DAu, 0x3A5484F6u, 0x6B7A9CC9u, 0xF0885AE5u, 0xC926ACB7u, 0x52D46A9Bu,
    0x03FA72A4u, 0x9808B488u, 0x70A79E00u, 0xEB55582Cu, 0xBA7B4013u, 0x2189863Fu,
    0x1827706Du, 0x83D5B641u, 0xD2FBAE7Eu, 0x49096852u, 0x40E97EDBu, 0xDB1BB8F7u,
    0x8A35A0C8u, 0x11C766E4u, 0x286990B6u, 0xB39B569Au, 0xE2B54EA5u, 0x79478889u,
    0x91E8A201u, 0x0A1A642Du, 0x5B347C12u, 0xC0C6BA3Eu, 0xF9684C6Cu, 0x629A8A40u,
    0x33B4927Fu, 0xA8465453u, 0x1FD39524u, 0x84215308u, 0xD50F4B37u, 0x4EFD8D1Bu,
    0x77537B49u, 0xECA1BD65u, 0xBD8FA55Au, 0x267D6376u, 0xCED249FEu, 0x55208FD2u,
    0x040E97EDu, 0x9FFC51C1u, 0xA652A793u, 0x3DA061BFu, 0x6C8E7980u, 0xF77CBFACu,
    0x7F4E5492u, 0xE4BC92BEu, 0xB5928A81u, 0x2E604CADu, 0x17CEBAFFu, 0x8C3C7CD3u,
    0xDD1264ECu, 0x46E0A2C0u, 0xAE4F8848u, 0x35BD4E64u, 0x6493565Bu, 0xFF619077u,
    0xC6CF6625u, 0x5D3DA009u, 0x0C13B836u, 0x97E17E1Au, 0x2074BF6Du, 0xBB867941u,
    0xEAA8617Eu, 0x715AA752u, 0x48F45100u, 0xD306972Cu, 0x82288F13u, 0x19DA493Fu,
    0xF17563B7u, 0x6A87A59Bu, 0x3BA9BDA4u, 0xA05B7B88u, 0x99F58DDAu, 0x02074BF6u,
    0x532953C9u, 0xC8DB95E5u, 0xC13B836Cu, 0x5AC94540u, 0x0BE75D7Fu, 0x90159B53u,
    0xA9BB6D01u, 0x3249AB2Du, 0x6367B312u, 0xF895753Eu, 0x103A5FB6u, 0x8BC8999Au,
    0xDAE681A5u, 0x41144789u, 0x78BAB1DBu, 0xE34877F7u, 0xB2666FC8u, 0x2994A9E4u,
    0x9E016893u, 0x05F3AEBFu, 0x54DDB680u, 0xCF2F70ACu, 0xF68186FEu, 0x6D7340D2u,
    0x3C5D58EDu, 0xA7AF9EC1u, 0x4F00B449u, 0xD4F27265u, 0x85DC6A5Au, 0x1E2EAC76u,
    0x27805A24u, 0xBC729C08u, 0xED5C8437u, 0x76AE421Bu,
};
inline uint32_t crcShardTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kShardTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SpanMachine: stack interpreter, 12 opcodes, bounded by a step budget.
class SpanMachine {
public:
    enum class Op : int32_t { Jz, Load, Store, Sub, Push, Jmp, Mul, Dup, Call, Lt, Ret, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 10000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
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

// GlyphMachineDense: stack interpreter, 14 opcodes, bounded by a step budget.
class GlyphMachineDense {
public:
    enum class Op : int32_t { Eq, Div, Add, Not, Ret, Jz, Mul, Swap, Pop, Load, Lt, Dup, Store, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 1000000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Pop: --sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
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
    size_t calls_[32] = {};
    size_t sp_ = 0, cp_ = 0;
};

// BoneMachineLinear: stack interpreter, 13 opcodes, bounded by a step budget.
class BoneMachineLinear {
public:
    enum class Op : int32_t { Jmp, Div, Not, Dup, Call, Pop, Swap, Jz, Add, Ret, Store, Sub, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 1000000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Pop: --sp_; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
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

// NodeVecShared: 3-component vector helpers.
struct NodeVecShared { float x, y, z; };
inline NodeVecShared operator+(NodeVecShared a, NodeVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline NodeVecShared operator-(NodeVecShared a, NodeVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline NodeVecShared operator*(NodeVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(NodeVecShared a, NodeVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline NodeVecShared cross(NodeVecShared a, NodeVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(NodeVecShared a) { return std::sqrt(dot(a, a)); }
inline NodeVecShared normalize(NodeVecShared a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : NodeVecShared{0, 0, 0}; }
inline NodeVecShared lerp(NodeVecShared a, NodeVecShared b, float t) { return a + (b - a) * t; }

// PacketPool: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class PacketPool {
public:
    explicit PacketPool(size_t cap = 256) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 2003020919513584773ull) >> 20) & mask_; }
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

// PacketMachineSparse: stack interpreter, 15 opcodes, bounded by a step budget.
class PacketMachineSparse {
public:
    enum class Op : int32_t { Store, Eq, Add, Dup, Not, Jmp, Div, Mul, Call, Pop, Push, Sub, Jz, Swap, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 10000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Pop: --sp_; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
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

// SpanMapMt: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class SpanMapMt {
public:
    explicit SpanMapMt(size_t cap = 256) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 5223303799944750903ull) >> 37) & mask_; }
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

// LayerCursorLinear: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class LayerCursorLinear {
public:
    explicit LayerCursorLinear(size_t cap = 64) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 1523484671227657341ull) >> 32) & mask_; }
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

// TicketTablePacked: reflected CRC table for polynomial 0x3C4500CF.
static const uint32_t kTicketTablePacked[256] = {
    0x00000000u, 0x2DFF5E99u, 0x2374BCADu, 0x0E8BE234u, 0x3E6378C5u, 0x139C265Cu,
    0x1D17C468u, 0x30E89AF1u, 0x044CF015u, 0x29B3AE8Cu, 0x27384CB8u, 0x0AC71221u,
    0x3A2F88D0u, 0x17D0D649u, 0x195B347Du, 0x34A46AE4u, 0x0899E02Au, 0x2566BEB3u,
    0x2BED5C87u, 0x0612021Eu, 0x36FA98EFu, 0x1B05C676u, 0x158E2442u, 0x38717ADBu,
    0x0CD5103Fu, 0x212A4EA6u, 0x2FA1AC92u, 0x025EF20Bu, 0x32B668FAu, 0x1F493663u,
    0x11C2D457u, 0x3C3D8ACEu, 0x1133C054u, 0x3CCC9ECDu, 0x32477CF9u, 0x1FB82260u,
    0x2F50B891u, 0x02AFE608u, 0x0C24043Cu, 0x21DB5AA5u, 0x157F3041u, 0x38806ED8u,
    0x360B8CECu, 0x1BF4D275u, 0x2B1C4884u, 0x06E3161Du, 0x0868F429u, 0x2597AAB0u,
    0x19AA207Eu, 0x34557EE7u, 0x3ADE9CD3u, 0x1721C24Au, 0x27C958BBu, 0x0A360622u,
    0x04BDE416u, 0x2942BA8Fu, 0x1DE6D06Bu, 0x30198EF2u, 0x3E926CC6u, 0x136D325Fu,
    0x2385A8AEu, 0x0E7AF637u, 0x00F11403u, 0x2D0E4A9Au, 0x226780A8u, 0x0F98DE31u,
    0x01133C05u, 0x2CEC629Cu, 0x1C04F86Du, 0x31FBA6F4u, 0x3F7044C0u, 0x128F1A59u,
    0x262B70BDu, 0x0BD42E24u, 0x055FCC10u, 0x28A09289u, 0x18480878u, 0x35B756E1u,
    0x3B3CB4D5u, 0x16C3EA4Cu, 0x2AFE6082u, 0x07013E1Bu, 0x098ADC2Fu, 0x247582B6u,
    0x149D1847u, 0x396246DEu, 0x37E9A4EAu, 0x1A16FA73u, 0x2EB29097u, 0x034DCE0Eu,
    0x0DC62C3Au, 0x203972A3u, 0x10D1E852u, 0x3D2EB6CBu, 0x33A554FFu, 0x1E5A0A66u,
    0x335440FCu, 0x1EAB1E65u, 0x1020FC51u, 0x3DDFA2C8u, 0x0D373839u, 0x20C866A0u,
    0x2E438494u, 0x03BCDA0Du, 0x3718B0E9u, 0x1AE7EE70u, 0x146C0C44u, 0x399352DDu,
    0x097BC82Cu, 0x248496B5u, 0x2A0F7481u, 0x07F02A18u, 0x3BCDA0D6u, 0x1632FE4Fu,
    0x18B91C7Bu, 0x354642E2u, 0x05AED813u, 0x2851868Au, 0x26DA64BEu, 0x0B253A27u,
    0x3F8150C3u, 0x127E0E5Au, 0x1CF5EC6Eu, 0x310AB2F7u, 0x01E22806u, 0x2C1D769Fu,
    0x229694ABu, 0x0F69CA32u, 0x3C4500CFu, 0x11BA5E56u, 0x1F31BC62u, 0x32CEE2FBu,
    0x0226780Au, 0x2FD92693u, 0x2152C4A7u, 0x0CAD9A3Eu, 0x3809F0DAu, 0x15F6AE43u,
    0x1B7D4C77u, 0x368212EEu, 0x066A881Fu, 0x2B95D686u, 0x251E34B2u, 0x08E16A2Bu,
    0x34DCE0E5u, 0x1923BE7Cu, 0x17A85C48u, 0x3A5702D1u, 0x0ABF9820u, 0x2740C6B9u,
    0x29CB248Du, 0x04347A14u, 0x309010F0u, 0x1D6F4E69u, 0x13E4AC5Du, 0x3E1BF2C4u,
    0x0EF36835u, 0x230C36ACu, 0x2D87D498u, 0x00788A01u, 0x2D76C09Bu, 0x00899E02u,
    0x0E027C36u, 0x23FD22AFu, 0x1315B85Eu, 0x3EEAE6C7u, 0x306104F3u, 0x1D9E5A6Au,
    0x293A308Eu, 0x04C56E17u, 0x0A4E8C23u, 0x27B1D2BAu, 0x1759484Bu, 0x3AA616D2u,
    0x342DF4E6u, 0x19D2AA7Fu, 0x25EF20B1u, 0x08107E28u, 0x069B9C1Cu, 0x2B64C285u,
    0x1B8C5874u, 0x367306EDu, 0x38F8E4D9u, 0x1507BA40u, 0x21A3D0A4u, 0x0C5C8E3Du,
    0x02D76C09u, 0x2F283290u, 0x1FC0A861u, 0x323FF6F8u, 0x3CB414CCu, 0x114B4A55u,
    0x1E228067u, 0x33DDDEFEu, 0x3D563CCAu, 0x10A96253u, 0x2041F8A2u, 0x0DBEA63Bu,
    0x0335440Fu, 0x2ECA1A96u, 0x1A6E7072u, 0x37912EEBu, 0x391ACCDFu, 0x14E59246u,
    0x240D08B7u, 0x09F2562Eu, 0x0779B41Au, 0x2A86EA83u, 0x16BB604Du, 0x3B443ED4u,
    0x35CFDCE0u, 0x18308279u, 0x28D81888u, 0x05274611u, 0x0BACA425u, 0x2653FABCu,
    0x12F79058u, 0x3F08CEC1u, 0x31832CF5u, 0x1C7C726Cu, 0x2C94E89Du, 0x016BB604u,
    0x0FE05430u, 0x221F0AA9u, 0x0F114033u, 0x22EE1EAAu, 0x2C65FC9Eu, 0x019AA207u,
    0x317238F6u, 0x1C8D666Fu, 0x1206845Bu, 0x3FF9DAC2u, 0x0B5DB026u, 0x26A2EEBFu,
    0x28290C8Bu, 0x05D65212u, 0x353EC8E3u, 0x18C1967Au, 0x164A744Eu, 0x3BB52AD7u,
    0x0788A019u, 0x2A77FE80u, 0x24FC1CB4u, 0x0903422Du, 0x39EBD8DCu, 0x14148645u,
    0x1A9F6471u, 0x37603AE8u, 0x03C4500Cu, 0x2E3B0E95u, 0x20B0ECA1u, 0x0D4FB238u,
    0x3DA728C9u, 0x10587650u, 0x1ED39464u, 0x332CCAFDu,
};
inline uint32_t crcTicketTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTicketTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// FenceVec: 3-component vector helpers.
struct FenceVec { float x, y, z; };
inline FenceVec operator+(FenceVec a, FenceVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FenceVec operator-(FenceVec a, FenceVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FenceVec operator*(FenceVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FenceVec a, FenceVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FenceVec cross(FenceVec a, FenceVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FenceVec a) { return std::sqrt(dot(a, a)); }
inline FenceVec normalize(FenceVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : FenceVec{0, 0, 0}; }
inline FenceVec lerp(FenceVec a, FenceVec b, float t) { return a + (b - a) * t; }

// PixelMachineDense: stack interpreter, 15 opcodes, bounded by a step budget.
class PixelMachineDense {
public:
    enum class Op : int32_t { Jz, Not, Call, Dup, Ret, Mul, Eq, Jmp, Div, Store, Swap, Lt, Push, Load, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 100000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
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

inline uint32_t hashIslandMixLocal(const void* data, size_t n, uint32_t seed = 0x406F5E29u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x778B5BCDu; k = (k << 11) | (k >> 21); k *= 0xA8677BBDu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x2AAD481Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x778B5BCDu; t = (t << 11) | (t >> 21); t *= 0xA8677BBDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChannelVecLocal: 3-component vector helpers.
struct ChannelVecLocal { float x, y, z; };
inline ChannelVecLocal operator+(ChannelVecLocal a, ChannelVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVecLocal operator-(ChannelVecLocal a, ChannelVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVecLocal operator*(ChannelVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVecLocal a, ChannelVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVecLocal cross(ChannelVecLocal a, ChannelVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVecLocal a) { return std::sqrt(dot(a, a)); }
inline ChannelVecLocal normalize(ChannelVecLocal a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ChannelVecLocal{0, 0, 0}; }
inline ChannelVecLocal lerp(ChannelVecLocal a, ChannelVecLocal b, float t) { return a + (b - a) * t; }

// ReplicaMachine: stack interpreter, 11 opcodes, bounded by a step budget.
class ReplicaMachine {
public:
    enum class Op : int32_t { Push, Eq, Jmp, Load, Add, Not, Div, Jz, Lt, Ret, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 100000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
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
    size_t calls_[64] = {};
    size_t sp_ = 0, cp_ = 0;
};

// LaneMachine: stack interpreter, 13 opcodes, bounded by a step budget.
class LaneMachine {
public:
    enum class Op : int32_t { Sub, Swap, Dup, Div, Jz, Ret, Jmp, Push, Pop, Call, Store, Eq, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 100000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Pop: --sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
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

// ChunkMachine: stack interpreter, 11 opcodes, bounded by a step budget.
class ChunkMachine {
public:
    enum class Op : int32_t { Lt, Jmp, Swap, Jz, Ret, Dup, Call, Load, Pop, Store, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 100000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Pop: --sp_; break;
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
    size_t calls_[32] = {};
    size_t sp_ = 0, cp_ = 0;
};

} // namespace ath::script
