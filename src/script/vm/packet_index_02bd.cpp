// src/script/vm/packet_index_02bd.cpp
// ath engine 41.30-beta -- script/vm
#include <vector>
#include <functional>
#include <cstring>
#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include "ath/audio/layer_scheduler_0230.h"

namespace ath::script {

static constexpr const char* kBuild_02bd = "41.30-beta";

// NodeTableShared: reflected CRC table for polynomial 0xB8945B3F.
static const uint32_t kNodeTableShared[256] = {
    0x00000000u, 0xBB0722E5u, 0x0726F3B5u, 0xBC21D150u, 0x0E4DE76Au, 0xB54AC58Fu,
    0x096B14DFu, 0xB26C363Au, 0x1C9BCED4u, 0xA79CEC31u, 0x1BBD3D61u, 0xA0BA1F84u,
    0x12D629BEu, 0xA9D10B5Bu, 0x15F0DA0Bu, 0xAEF7F8EEu, 0x39379DA8u, 0x8230BF4Du,
    0x3E116E1Du, 0x85164CF8u, 0x377A7AC2u, 0x8C7D5827u, 0x305C8977u, 0x8B5BAB92u,
    0x25AC537Cu, 0x9EAB7199u, 0x228AA0C9u, 0x998D822Cu, 0x2BE1B416u, 0x90E696F3u,
    0x2CC747A3u, 0x97C06546u, 0x726F3B50u, 0xC96819B5u, 0x7549C8E5u, 0xCE4EEA00u,
    0x7C22DC3Au, 0xC725FEDFu, 0x7B042F8Fu, 0xC0030D6Au, 0x6EF4F584u, 0xD5F3D761u,
    0x69D20631u, 0xD2D524D4u, 0x60B912EEu, 0xDBBE300Bu, 0x679FE15Bu, 0xDC98C3BEu,
    0x4B58A6F8u, 0xF05F841Du, 0x4C7E554Du, 0xF77977A8u, 0x45154192u, 0xFE126377u,
    0x4233B227u, 0xF93490C2u, 0x57C3682Cu, 0xECC44AC9u, 0x50E59B99u, 0xEBE2B97Cu,
    0x598E8F46u, 0xE289ADA3u, 0x5EA87CF3u, 0xE5AF5E16u, 0xE4DE76A0u, 0x5FD95445u,
    0xE3F88515u, 0x58FFA7F0u, 0xEA9391CAu, 0x5194B32Fu, 0xEDB5627Fu, 0x56B2409Au,
    0xF845B874u, 0x43429A91u, 0xFF634BC1u, 0x44646924u, 0xF6085F1Eu, 0x4D0F7DFBu,
    0xF12EACABu, 0x4A298E4Eu, 0xDDE9EB08u, 0x66EEC9EDu, 0xDACF18BDu, 0x61C83A58u,
    0xD3A40C62u, 0x68A32E87u, 0xD482FFD7u, 0x6F85DD32u, 0xC17225DCu, 0x7A750739u,
    0xC654D669u, 0x7D53F48Cu, 0xCF3FC2B6u, 0x7438E053u, 0xC8193103u, 0x731E13E6u,
    0x96B14DF0u, 0x2DB66F15u, 0x9197BE45u, 0x2A909CA0u, 0x98FCAA9Au, 0x23FB887Fu,
    0x9FDA592Fu, 0x24DD7BCAu, 0x8A2A8324u, 0x312DA1C1u, 0x8D0C7091u, 0x360B5274u,
    0x8467644Eu, 0x3F6046ABu, 0x834197FBu, 0x3846B51Eu, 0xAF86D058u, 0x1481F2BDu,
    0xA8A023EDu, 0x13A70108u, 0xA1CB3732u, 0x1ACC15D7u, 0xA6EDC487u, 0x1DEAE662u,
    0xB31D1E8Cu, 0x081A3C69u, 0xB43BED39u, 0x0F3CCFDCu, 0xBD50F9E6u, 0x0657DB03u,
    0xBA760A53u, 0x017128B6u, 0xB8945B3Fu, 0x039379DAu, 0xBFB2A88Au, 0x04B58A6Fu,
    0xB6D9BC55u, 0x0DDE9EB0u, 0xB1FF4FE0u, 0x0AF86D05u, 0xA40F95EBu, 0x1F08B70Eu,
    0xA329665Eu, 0x182E44BBu, 0xAA427281u, 0x11455064u, 0xAD648134u, 0x1663A3D1u,
    0x81A3C697u, 0x3AA4E472u, 0x86853522u, 0x3D8217C7u, 0x8FEE21FDu, 0x34E90318u,
    0x88C8D248u, 0x33CFF0ADu, 0x9D380843u, 0x263F2AA6u, 0x9A1EFBF6u, 0x2119D913u,
    0x9375EF29u, 0x2872CDCCu, 0x94531C9Cu, 0x2F543E79u, 0xCAFB606Fu, 0x71FC428Au,
    0xCDDD93DAu, 0x76DAB13Fu, 0xC4B68705u, 0x7FB1A5E0u, 0xC39074B0u, 0x78975655u,
    0xD660AEBBu, 0x6D678C5Eu, 0xD1465D0Eu, 0x6A417FEBu, 0xD82D49D1u, 0x632A6B34u,
    0xDF0BBA64u, 0x640C9881u, 0xF3CCFDC7u, 0x48CBDF22u, 0xF4EA0E72u, 0x4FED2C97u,
    0xFD811AADu, 0x46863848u, 0xFAA7E918u, 0x41A0CBFDu, 0xEF573313u, 0x545011F6u,
    0xE871C0A6u, 0x5376E243u, 0xE11AD479u, 0x5A1DF69Cu, 0xE63C27CCu, 0x5D3B0529u,
    0x5C4A2D9Fu, 0xE74D0F7Au, 0x5B6CDE2Au, 0xE06BFCCFu, 0x5207CAF5u, 0xE900E810u,
    0x55213940u, 0xEE261BA5u, 0x40D1E34Bu, 0xFBD6C1AEu, 0x47F710FEu, 0xFCF0321Bu,
    0x4E9C0421u, 0xF59B26C4u, 0x49BAF794u, 0xF2BDD571u, 0x657DB037u, 0xDE7A92D2u,
    0x625B4382u, 0xD95C6167u, 0x6B30575Du, 0xD03775B8u, 0x6C16A4E8u, 0xD711860Du,
    0x79E67EE3u, 0xC2E15C06u, 0x7EC08D56u, 0xC5C7AFB3u, 0x77AB9989u, 0xCCACBB6Cu,
    0x708D6A3Cu, 0xCB8A48D9u, 0x2E2516CFu, 0x9522342Au, 0x2903E57Au, 0x9204C79Fu,
    0x2068F1A5u, 0x9B6FD340u, 0x274E0210u, 0x9C4920F5u, 0x32BED81Bu, 0x89B9FAFEu,
    0x35982BAEu, 0x8E9F094Bu, 0x3CF33F71u, 0x87F41D94u, 0x3BD5CCC4u, 0x80D2EE21u,
    0x17128B67u, 0xAC15A982u, 0x103478D2u, 0xAB335A37u, 0x195F6C0Du, 0xA2584EE8u,
    0x1E799FB8u, 0xA57EBD5Du, 0x0B8945B3u, 0xB08E6756u, 0x0CAFB606u, 0xB7A894E3u,
    0x05C4A2D9u, 0xBEC3803Cu, 0x02E2516Cu, 0xB9E57389u,
};
inline uint32_t crcNodeTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kNodeTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SocketMachine: stack interpreter, 12 opcodes, bounded by a step budget.
class SocketMachine {
public:
    enum class Op : int32_t { Not, Lt, Div, Jmp, Dup, Ret, Store, Eq, Jz, Push, Add, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 1000000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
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
    size_t calls_[64] = {};
    size_t sp_ = 0, cp_ = 0;
};

// TokenMachine: stack interpreter, 15 opcodes, bounded by a step budget.
class TokenMachine {
public:
    enum class Op : int32_t { Load, Sub, Jz, Mul, Swap, Not, Store, Add, Call, Ret, Pop, Div, Push, Eq, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 10000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Pop: --sp_; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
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

// RegionMachineStable: stack interpreter, 11 opcodes, bounded by a step budget.
class RegionMachineStable {
public:
    enum class Op : int32_t { Call, Pop, Sub, Jz, Load, Lt, Not, Dup, Mul, Add, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 100000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Pop: --sp_; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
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

inline uint32_t hashPacketMix(const void* data, size_t n, uint32_t seed = 0x1BCEEE42u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2952E743u; k = (k << 12) | (k >> 20); k *= 0xA553944Bu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x58F714C7u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2952E743u; t = (t << 12) | (t >> 20); t *= 0xA553944Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChannelCursorFast: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class ChannelCursorFast {
public:
    explicit ChannelCursorFast(size_t cap = 64) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 8206561744828824745ull) >> 21) & mask_; }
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

// CellMachineDense: stack interpreter, 11 opcodes, bounded by a step budget.
class CellMachineDense {
public:
    enum class Op : int32_t { Dup, Sub, Load, Swap, Lt, Ret, Eq, Jmp, Store, Not, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 100000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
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

// EntryMachineSparse: stack interpreter, 14 opcodes, bounded by a step budget.
class EntryMachineSparse {
public:
    enum class Op : int32_t { Pop, Lt, Dup, Not, Store, Eq, Ret, Div, Swap, Jz, Push, Load, Sub, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 1000000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Pop: --sp_; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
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

} // namespace ath::script
