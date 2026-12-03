// src/script/bindings/frame_resolver_0631.cpp
// ath engine 41.30-beta -- script/bindings
#include <cstring>
#include <cstddef>
#include <new>
#include <memory>
#include <cmath>

namespace ath::script {

static constexpr const char* kBuild_0631 = "41.30-beta";

// FrameTable: reflected CRC table for polynomial 0xEC348A21.
static const uint32_t kFrameTable[256] = {
    0x00000000u, 0xC1756E22u, 0x5A83C807u, 0x9BF6A625u, 0xB507900Eu, 0x7472FE2Cu,
    0xEF845809u, 0x2EF1362Bu, 0xB266345Fu, 0x73135A7Du, 0xE8E5FC58u, 0x2990927Au,
    0x0761A451u, 0xC614CA73u, 0x5DE26C56u, 0x9C970274u, 0xBCA57CFDu, 0x7DD012DFu,
    0xE626B4FAu, 0x2753DAD8u, 0x09A2ECF3u, 0xC8D782D1u, 0x532124F4u, 0x92544AD6u,
    0x0EC348A2u, 0xCFB62680u, 0x544080A5u, 0x9535EE87u, 0xBBC4D8ACu, 0x7AB1B68Eu,
    0xE14710ABu, 0x20327E89u, 0xA123EDB9u, 0x6056839Bu, 0xFBA025BEu, 0x3AD54B9Cu,
    0x14247DB7u, 0xD5511395u, 0x4EA7B5B0u, 0x8FD2DB92u, 0x1345D9E6u, 0xD230B7C4u,
    0x49C611E1u, 0x88B37FC3u, 0xA64249E8u, 0x673727CAu, 0xFCC181EFu, 0x3DB4EFCDu,
    0x1D869144u, 0xDCF3FF66u, 0x47055943u, 0x86703761u, 0xA881014Au, 0x69F46F68u,
    0xF202C94Du, 0x3377A76Fu, 0xAFE0A51Bu, 0x6E95CB39u, 0xF5636D1Cu, 0x3416033Eu,
    0x1AE73515u, 0xDB925B37u, 0x4064FD12u, 0x81119330u, 0x9A2ECF31u, 0x5B5BA113u,
    0xC0AD0736u, 0x01D86914u, 0x2F295F3Fu, 0xEE5C311Du, 0x75AA9738u, 0xB4DFF91Au,
    0x2848FB6Eu, 0xE93D954Cu, 0x72CB3369u, 0xB3BE5D4Bu, 0x9D4F6B60u, 0x5C3A0542u,
    0xC7CCA367u, 0x06B9CD45u, 0x268BB3CCu, 0xE7FEDDEEu, 0x7C087BCBu, 0xBD7D15E9u,
    0x938C23C2u, 0x52F94DE0u, 0xC90FEBC5u, 0x087A85E7u, 0x94ED8793u, 0x5598E9B1u,
    0xCE6E4F94u, 0x0F1B21B6u, 0x21EA179Du, 0xE09F79BFu, 0x7B69DF9Au, 0xBA1CB1B8u,
    0x3B0D2288u, 0xFA784CAAu, 0x618EEA8Fu, 0xA0FB84ADu, 0x8E0AB286u, 0x4F7FDCA4u,
    0xD4897A81u, 0x15FC14A3u, 0x896B16D7u, 0x481E78F5u, 0xD3E8DED0u, 0x129DB0F2u,
    0x3C6C86D9u, 0xFD19E8FBu, 0x66EF4EDEu, 0xA79A20FCu, 0x87A85E75u, 0x46DD3057u,
    0xDD2B9672u, 0x1C5EF850u, 0x32AFCE7Bu, 0xF3DAA059u, 0x682C067Cu, 0xA959685Eu,
    0x35CE6A2Au, 0xF4BB0408u, 0x6F4DA22Du, 0xAE38CC0Fu, 0x80C9FA24u, 0x41BC9406u,
    0xDA4A3223u, 0x1B3F5C01u, 0xEC348A21u, 0x2D41E403u, 0xB6B74226u, 0x77C22C04u,
    0x59331A2Fu, 0x9846740Du, 0x03B0D228u, 0xC2C5BC0Au, 0x5E52BE7Eu, 0x9F27D05Cu,
    0x04D17679u, 0xC5A4185Bu, 0xEB552E70u, 0x2A204052u, 0xB1D6E677u, 0x70A38855u,
    0x5091F6DCu, 0x91E498FEu, 0x0A123EDBu, 0xCB6750F9u, 0xE59666D2u, 0x24E308F0u,
    0xBF15AED5u, 0x7E60C0F7u, 0xE2F7C283u, 0x2382ACA1u, 0xB8740A84u, 0x790164A6u,
    0x57F0528Du, 0x96853CAFu, 0x0D739A8Au, 0xCC06F4A8u, 0x4D176798u, 0x8C6209BAu,
    0x1794AF9Fu, 0xD6E1C1BDu, 0xF810F796u, 0x396599B4u, 0xA2933F91u, 0x63E651B3u,
    0xFF7153C7u, 0x3E043DE5u, 0xA5F29BC0u, 0x6487F5E2u, 0x4A76C3C9u, 0x8B03ADEBu,
    0x10F50BCEu, 0xD18065ECu, 0xF1B21B65u, 0x30C77547u, 0xAB31D362u, 0x6A44BD40u,
    0x44B58B6Bu, 0x85C0E549u, 0x1E36436Cu, 0xDF432D4Eu, 0x43D42F3Au, 0x82A14118u,
    0x1957E73Du, 0xD822891Fu, 0xF6D3BF34u, 0x37A6D116u, 0xAC507733u, 0x6D251911u,
    0x761A4510u, 0xB76F2B32u, 0x2C998D17u, 0xEDECE335u, 0xC31DD51Eu, 0x0268BB3Cu,
    0x999E1D19u, 0x58EB733Bu, 0xC47C714Fu, 0x05091F6Du, 0x9EFFB948u, 0x5F8AD76Au,
    0x717BE141u, 0xB00E8F63u, 0x2BF82946u, 0xEA8D4764u, 0xCABF39EDu, 0x0BCA57CFu,
    0x903CF1EAu, 0x51499FC8u, 0x7FB8A9E3u, 0xBECDC7C1u, 0x253B61E4u, 0xE44E0FC6u,
    0x78D90DB2u, 0xB9AC6390u, 0x225AC5B5u, 0xE32FAB97u, 0xCDDE9DBCu, 0x0CABF39Eu,
    0x975D55BBu, 0x56283B99u, 0xD739A8A9u, 0x164CC68Bu, 0x8DBA60AEu, 0x4CCF0E8Cu,
    0x623E38A7u, 0xA34B5685u, 0x38BDF0A0u, 0xF9C89E82u, 0x655F9CF6u, 0xA42AF2D4u,
    0x3FDC54F1u, 0xFEA93AD3u, 0xD0580CF8u, 0x112D62DAu, 0x8ADBC4FFu, 0x4BAEAADDu,
    0x6B9CD454u, 0xAAE9BA76u, 0x311F1C53u, 0xF06A7271u, 0xDE9B445Au, 0x1FEE2A78u,
    0x84188C5Du, 0x456DE27Fu, 0xD9FAE00Bu, 0x188F8E29u, 0x8379280Cu, 0x420C462Eu,
    0x6CFD7005u, 0xAD881E27u, 0x367EB802u, 0xF70BD620u,
};
inline uint32_t crcFrameTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFrameTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// FenceMachine: stack interpreter, 14 opcodes, bounded by a step budget.
class FenceMachine {
public:
    enum class Op : int32_t { Add, Eq, Push, Div, Swap, Lt, Sub, Store, Not, Jz, Mul, Ret, Pop, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 10000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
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
    size_t calls_[64] = {};
    size_t sp_ = 0, cp_ = 0;
};

// SocketMachine: stack interpreter, 13 opcodes, bounded by a step budget.
class SocketMachine {
public:
    enum class Op : int32_t { Not, Call, Lt, Add, Dup, Div, Load, Ret, Eq, Pop, Store, Sub, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 1000000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Pop: --sp_; break;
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
    size_t calls_[64] = {};
    size_t sp_ = 0, cp_ = 0;
};

// FenceIndex: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class FenceIndex {
public:
    explicit FenceIndex(size_t cap = 1024) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 1347797950456590627ull) >> 33) & mask_; }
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

inline uint32_t hashChunkMixStable(const void* data, size_t n, uint32_t seed = 0x4EC56F21u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x84F71693u; k = (k << 15) | (k >> 17); k *= 0x14B953BBu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xF442FD4Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x84F71693u; t = (t << 15) | (t >> 17); t *= 0x14B953BBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PixelTree: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class PixelTree {
public:
    explicit PixelTree(size_t cap = 1024) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 8273004878442223935ull) >> 34) & mask_; }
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

// CellGrid: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class CellGrid {
public:
    explicit CellGrid(size_t cap = 256) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 7625356923318760443ull) >> 32) & mask_; }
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

// ContactAllocator: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class ContactAllocator {
public:
    explicit ContactAllocator(size_t cap = 128) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 1591027104097680753ull) >> 32) & mask_; }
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

// ShardMachine: stack interpreter, 16 opcodes, bounded by a step budget.
class ShardMachine {
public:
    enum class Op : int32_t { Dup, Load, Push, Store, Sub, Jz, Lt, Jmp, Div, Call, Eq, Ret, Add, Swap, Not, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 1000000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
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

// InputMachineDense: stack interpreter, 15 opcodes, bounded by a step budget.
class InputMachineDense {
public:
    enum class Op : int32_t { Store, Not, Jz, Mul, Jmp, Lt, Push, Call, Sub, Dup, Pop, Ret, Div, Load, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 1000000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Pop: --sp_; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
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

// LaneMachine: stack interpreter, 15 opcodes, bounded by a step budget.
class LaneMachine {
public:
    enum class Op : int32_t { Jz, Lt, Store, Not, Call, Eq, Dup, Add, Sub, Push, Div, Ret, Jmp, Swap, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 100000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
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
    size_t calls_[32] = {};
    size_t sp_ = 0, cp_ = 0;
};

} // namespace ath::script
