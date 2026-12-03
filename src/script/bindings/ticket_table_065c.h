// src/script/bindings/ticket_table_065c.h
// ath engine 41.30-beta -- script/bindings
#pragma once
#include <thread>
#include <mutex>
#include <cstdint>
#include <memory>
#include <atomic>
#include <condition_variable>
#include <cmath>
#include <cstddef>
#include <functional>
#include "ath/core/anchor_pool_060c.h"
#include "ath/render/token_tracker_0629.h"

namespace ath::script {

static constexpr const char* kBuild_065c = "41.30-beta";

// ReplicaMachinePacked: stack interpreter, 15 opcodes, bounded by a step budget.
class ReplicaMachinePacked {
public:
    enum class Op : int32_t { Jmp, Swap, Eq, Jz, Div, Load, Sub, Store, Push, Add, Pop, Dup, Mul, Not, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 1000000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Pop: --sp_; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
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

// LanePool: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class LanePool {
public:
    explicit LanePool(size_t cap = 1024) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 3010223308757412657ull) >> 25) & mask_; }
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

// TileMachineSparse: stack interpreter, 16 opcodes, bounded by a step budget.
class TileMachineSparse {
public:
    enum class Op : int32_t { Jmp, Not, Mul, Dup, Pop, Load, Eq, Lt, Push, Div, Sub, Ret, Call, Swap, Jz, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 1000000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Pop: --sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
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

// SpanMachineLite: stack interpreter, 16 opcodes, bounded by a step budget.
class SpanMachineLite {
public:
    enum class Op : int32_t { Sub, Eq, Store, Lt, Push, Mul, Div, Not, Jmp, Swap, Load, Ret, Jz, Pop, Call, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 10000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Pop: --sp_; break;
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

// ProbeTable: reflected CRC table for polynomial 0x28570479.
static const uint32_t kProbeTable[256] = {
    0x00000000u, 0x3F4ABC38u, 0x2E3B7083u, 0x1171CCBBu, 0x0CD8E9F5u, 0x339255CDu,
    0x22E39976u, 0x1DA9254Eu, 0x19B1D3EAu, 0x26FB6FD2u, 0x378AA369u, 0x08C01F51u,
    0x15693A1Fu, 0x2A238627u, 0x3B524A9Cu, 0x0418F6A4u, 0x3363A7D4u, 0x0C291BECu,
    0x1D58D757u, 0x22126B6Fu, 0x3FBB4E21u, 0x00F1F219u, 0x11803EA2u, 0x2ECA829Au,
    0x2AD2743Eu, 0x1598C806u, 0x04E904BDu, 0x3BA3B885u, 0x260A9DCBu, 0x194021F3u,
    0x0831ED48u, 0x377B5170u, 0x3669475Bu, 0x0923FB63u, 0x185237D8u, 0x27188BE0u,
    0x3AB1AEAEu, 0x05FB1296u, 0x148ADE2Du, 0x2BC06215u, 0x2FD894B1u, 0x10922889u,
    0x01E3E432u, 0x3EA9580Au, 0x23007D44u, 0x1C4AC17Cu, 0x0D3B0DC7u, 0x3271B1FFu,
    0x050AE08Fu, 0x3A405CB7u, 0x2B31900Cu, 0x147B2C34u, 0x09D2097Au, 0x3698B542u,
    0x27E979F9u, 0x18A3C5C1u, 0x1CBB3365u, 0x23F18F5Du, 0x328043E6u, 0x0DCAFFDEu,
    0x1063DA90u, 0x2F2966A8u, 0x3E58AA13u, 0x0112162Bu, 0x3C7C8645u, 0x03363A7Du,
    0x1247F6C6u, 0x2D0D4AFEu, 0x30A46FB0u, 0x0FEED388u, 0x1E9F1F33u, 0x21D5A30Bu,
    0x25CD55AFu, 0x1A87E997u, 0x0BF6252Cu, 0x34BC9914u, 0x2915BC5Au, 0x165F0062u,
    0x072ECCD9u, 0x386470E1u, 0x0F1F2191u, 0x30559DA9u, 0x21245112u, 0x1E6EED2Au,
    0x03C7C864u, 0x3C8D745Cu, 0x2DFCB8E7u, 0x12B604DFu, 0x16AEF27Bu, 0x29E44E43u,
    0x389582F8u, 0x07DF3EC0u, 0x1A761B8Eu, 0x253CA7B6u, 0x344D6B0Du, 0x0B07D735u,
    0x0A15C11Eu, 0x355F7D26u, 0x242EB19Du, 0x1B640DA5u, 0x06CD28EBu, 0x398794D3u,
    0x28F65868u, 0x17BCE450u, 0x13A412F4u, 0x2CEEAECCu, 0x3D9F6277u, 0x02D5DE4Fu,
    0x1F7CFB01u, 0x20364739u, 0x31478B82u, 0x0E0D37BAu, 0x397666CAu, 0x063CDAF2u,
    0x174D1649u, 0x2807AA71u, 0x35AE8F3Fu, 0x0AE43307u, 0x1B95FFBCu, 0x24DF4384u,
    0x20C7B520u, 0x1F8D0918u, 0x0EFCC5A3u, 0x31B6799Bu, 0x2C1F5CD5u, 0x1355E0EDu,
    0x02242C56u, 0x3D6E906Eu, 0x28570479u, 0x171DB841u, 0x066C74FAu, 0x3926C8C2u,
    0x248FED8Cu, 0x1BC551B4u, 0x0AB49D0Fu, 0x35FE2137u, 0x31E6D793u, 0x0EAC6BABu,
    0x1FDDA710u, 0x20971B28u, 0x3D3E3E66u, 0x0274825Eu, 0x13054EE5u, 0x2C4FF2DDu,
    0x1B34A3ADu, 0x247E1F95u, 0x350FD32Eu, 0x0A456F16u, 0x17EC4A58u, 0x28A6F660u,
    0x39D73ADBu, 0x069D86E3u, 0x02857047u, 0x3DCFCC7Fu, 0x2CBE00C4u, 0x13F4BCFCu,
    0x0E5D99B2u, 0x3117258Au, 0x2066E931u, 0x1F2C5509u, 0x1E3E4322u, 0x2174FF1Au,
    0x300533A1u, 0x0F4F8F99u, 0x12E6AAD7u, 0x2DAC16EFu, 0x3CDDDA54u, 0x0397666Cu,
    0x078F90C8u, 0x38C52CF0u, 0x29B4E04Bu, 0x16FE5C73u, 0x0B57793Du, 0x341DC505u,
    0x256C09BEu, 0x1A26B586u, 0x2D5DE4F6u, 0x121758CEu, 0x03669475u, 0x3C2C284Du,
    0x21850D03u, 0x1ECFB13Bu, 0x0FBE7D80u, 0x30F4C1B8u, 0x34EC371Cu, 0x0BA68B24u,
    0x1AD7479Fu, 0x259DFBA7u, 0x3834DEE9u, 0x077E62D1u, 0x160FAE6Au, 0x29451252u,
    0x142B823Cu, 0x2B613E04u, 0x3A10F2BFu, 0x055A4E87u, 0x18F36BC9u, 0x27B9D7F1u,
    0x36C81B4Au, 0x0982A772u, 0x0D9A51D6u, 0x32D0EDEEu, 0x23A12155u, 0x1CEB9D6Du,
    0x0142B823u, 0x3E08041Bu, 0x2F79C8A0u, 0x10337498u, 0x274825E8u, 0x180299D0u,
    0x0973556Bu, 0x3639E953u, 0x2B90CC1Du, 0x14DA7025u, 0x05ABBC9Eu, 0x3AE100A6u,
    0x3EF9F602u, 0x01B34A3Au, 0x10C28681u, 0x2F883AB9u, 0x32211FF7u, 0x0D6BA3CFu,
    0x1C1A6F74u, 0x2350D34Cu, 0x2242C567u, 0x1D08795Fu, 0x0C79B5E4u, 0x333309DCu,
    0x2E9A2C92u, 0x11D090AAu, 0x00A15C11u, 0x3FEBE029u, 0x3BF3168Du, 0x04B9AAB5u,
    0x15C8660Eu, 0x2A82DA36u, 0x372BFF78u, 0x08614340u, 0x19108FFBu, 0x265A33C3u,
    0x112162B3u, 0x2E6BDE8Bu, 0x3F1A1230u, 0x0050AE08u, 0x1DF98B46u, 0x22B3377Eu,
    0x33C2FBC5u, 0x0C8847FDu, 0x0890B159u, 0x37DA0D61u, 0x26ABC1DAu, 0x19E17DE2u,
    0x044858ACu, 0x3B02E494u, 0x2A73282Fu, 0x15399417u,
};
inline uint32_t crcProbeTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kProbeTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ReplicaCacheDense: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class ReplicaCacheDense {
public:
    explicit ReplicaCacheDense(size_t cap = 1024) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 3459493170708890419ull) >> 28) & mask_; }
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

// InputMachine: stack interpreter, 13 opcodes, bounded by a step budget.
class InputMachine {
public:
    enum class Op : int32_t { Load, Lt, Add, Ret, Call, Not, Mul, Eq, Sub, Push, Jz, Dup, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 10000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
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

inline uint32_t hashRegionMixSparse(const void* data, size_t n, uint32_t seed = 0x50C5F164u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x89280771u; k = (k << 17) | (k >> 15); k *= 0x9BA58AB9u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x7CC630F3u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x89280771u; t = (t << 17) | (t >> 15); t *= 0x9BA58AB9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// GlyphMachine: stack interpreter, 12 opcodes, bounded by a step budget.
class GlyphMachine {
public:
    enum class Op : int32_t { Div, Store, Jz, Jmp, Load, Mul, Swap, Sub, Push, Eq, Ret, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 1000000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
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

// CursorMachineEx: stack interpreter, 12 opcodes, bounded by a step budget.
class CursorMachineEx {
public:
    enum class Op : int32_t { Swap, Ret, Dup, Add, Div, Sub, Not, Call, Mul, Load, Lt, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 1000000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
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

// HandleMachine: stack interpreter, 15 opcodes, bounded by a step budget.
class HandleMachine {
public:
    enum class Op : int32_t { Swap, Eq, Load, Add, Mul, Not, Div, Jmp, Ret, Sub, Push, Jz, Store, Call, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 10000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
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

// TicketMixerShared: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class TicketMixerShared {
public:
    explicit TicketMixerShared(size_t cap = 64) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 2310227832178734787ull) >> 21) & mask_; }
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

// BatchMachinePacked: stack interpreter, 15 opcodes, bounded by a step budget.
class BatchMachinePacked {
public:
    enum class Op : int32_t { Add, Lt, Sub, Pop, Load, Store, Jz, Mul, Jmp, Dup, Swap, Push, Div, Call, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 1000000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Pop: --sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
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

// ProbeMachine: stack interpreter, 16 opcodes, bounded by a step budget.
class ProbeMachine {
public:
    enum class Op : int32_t { Add, Sub, Call, Jz, Lt, Eq, Jmp, Pop, Ret, Div, Swap, Not, Store, Mul, Load, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 100000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Pop: --sp_; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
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

// TokenRingPacked: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class TokenRingPacked {
public:
    explicit TokenRingPacked(size_t cap = 256) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 7535376189455629575ull) >> 30) & mask_; }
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

// AnchorVec: 3-component vector helpers.
struct AnchorVec { float x, y, z; };
inline AnchorVec operator+(AnchorVec a, AnchorVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline AnchorVec operator-(AnchorVec a, AnchorVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline AnchorVec operator*(AnchorVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(AnchorVec a, AnchorVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline AnchorVec cross(AnchorVec a, AnchorVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(AnchorVec a) { return std::sqrt(dot(a, a)); }
inline AnchorVec normalize(AnchorVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : AnchorVec{0, 0, 0}; }
inline AnchorVec lerp(AnchorVec a, AnchorVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashGlyphMixSparse(const void* data, size_t n, uint32_t seed = 0x4DEC2B6Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA1CB7E71u; k = (k << 14) | (k >> 18); k *= 0xCADEAEDBu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x67ABE6D9u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA1CB7E71u; t = (t << 14) | (t >> 18); t *= 0xCADEAEDBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SpanTableStable: reflected CRC table for polynomial 0xA1A2686D.
static const uint32_t kSpanTableStable[256] = {
    0x00000000u, 0x06C8DE32u, 0x0D91BC64u, 0x0B596256u, 0x1B2378C8u, 0x1DEBA6FAu,
    0x16B2C4ACu, 0x107A1A9Eu, 0x3646F190u, 0x308E2FA2u, 0x3BD74DF4u, 0x3D1F93C6u,
    0x2D658958u, 0x2BAD576Au, 0x20F4353Cu, 0x263CEB0Eu, 0x6C8DE320u, 0x6A453D12u,
    0x611C5F44u, 0x67D48176u, 0x77AE9BE8u, 0x716645DAu, 0x7A3F278Cu, 0x7CF7F9BEu,
    0x5ACB12B0u, 0x5C03CC82u, 0x575AAED4u, 0x519270E6u, 0x41E86A78u, 0x4720B44Au,
    0x4C79D61Cu, 0x4AB1082Eu, 0xD91BC640u, 0xDFD31872u, 0xD48A7A24u, 0xD242A416u,
    0xC238BE88u, 0xC4F060BAu, 0xCFA902ECu, 0xC961DCDEu, 0xEF5D37D0u, 0xE995E9E2u,
    0xE2CC8BB4u, 0xE4045586u, 0xF47E4F18u, 0xF2B6912Au, 0xF9EFF37Cu, 0xFF272D4Eu,
    0xB5962560u, 0xB35EFB52u, 0xB8079904u, 0xBECF4736u, 0xAEB55DA8u, 0xA87D839Au,
    0xA324E1CCu, 0xA5EC3FFEu, 0x83D0D4F0u, 0x85180AC2u, 0x8E416894u, 0x8889B6A6u,
    0x98F3AC38u, 0x9E3B720Au, 0x9562105Cu, 0x93AACE6Eu, 0xF1735C5Bu, 0xF7BB8269u,
    0xFCE2E03Fu, 0xFA2A3E0Du, 0xEA502493u, 0xEC98FAA1u, 0xE7C198F7u, 0xE10946C5u,
    0xC735ADCBu, 0xC1FD73F9u, 0xCAA411AFu, 0xCC6CCF9Du, 0xDC16D503u, 0xDADE0B31u,
    0xD1876967u, 0xD74FB755u, 0x9DFEBF7Bu, 0x9B366149u, 0x906F031Fu, 0x96A7DD2Du,
    0x86DDC7B3u, 0x80151981u, 0x8B4C7BD7u, 0x8D84A5E5u, 0xABB84EEBu, 0xAD7090D9u,
    0xA629F28Fu, 0xA0E12CBDu, 0xB09B3623u, 0xB653E811u, 0xBD0A8A47u, 0xBBC25475u,
    0x28689A1Bu, 0x2EA04429u, 0x25F9267Fu, 0x2331F84Du, 0x334BE2D3u, 0x35833CE1u,
    0x3EDA5EB7u, 0x38128085u, 0x1E2E6B8Bu, 0x18E6B5B9u, 0x13BFD7EFu, 0x157709DDu,
    0x050D1343u, 0x03C5CD71u, 0x089CAF27u, 0x0E547115u, 0x44E5793Bu, 0x422DA709u,
    0x4974C55Fu, 0x4FBC1B6Du, 0x5FC601F3u, 0x590EDFC1u, 0x5257BD97u, 0x549F63A5u,
    0x72A388ABu, 0x746B5699u, 0x7F3234CFu, 0x79FAEAFDu, 0x6980F063u, 0x6F482E51u,
    0x64114C07u, 0x62D99235u, 0xA1A2686Du, 0xA76AB65Fu, 0xAC33D409u, 0xAAFB0A3Bu,
    0xBA8110A5u, 0xBC49CE97u, 0xB710ACC1u, 0xB1D872F3u, 0x97E499FDu, 0x912C47CFu,
    0x9A752599u, 0x9CBDFBABu, 0x8CC7E135u, 0x8A0F3F07u, 0x81565D51u, 0x879E8363u,
    0xCD2F8B4Du, 0xCBE7557Fu, 0xC0BE3729u, 0xC676E91Bu, 0xD60CF385u, 0xD0C42DB7u,
    0xDB9D4FE1u, 0xDD5591D3u, 0xFB697ADDu, 0xFDA1A4EFu, 0xF6F8C6B9u, 0xF030188Bu,
    0xE04A0215u, 0xE682DC27u, 0xEDDBBE71u, 0xEB136043u, 0x78B9AE2Du, 0x7E71701Fu,
    0x75281249u, 0x73E0CC7Bu, 0x639AD6E5u, 0x655208D7u, 0x6E0B6A81u, 0x68C3B4B3u,
    0x4EFF5FBDu, 0x4837818Fu, 0x436EE3D9u, 0x45A63DEBu, 0x55DC2775u, 0x5314F947u,
    0x584D9B11u, 0x5E854523u, 0x14344D0Du, 0x12FC933Fu, 0x19A5F169u, 0x1F6D2F5Bu,
    0x0F1735C5u, 0x09DFEBF7u, 0x028689A1u, 0x044E5793u, 0x2272BC9Du, 0x24BA62AFu,
    0x2FE300F9u, 0x292BDECBu, 0x3951C455u, 0x3F991A67u, 0x34C07831u, 0x3208A603u,
    0x50D13436u, 0x5619EA04u, 0x5D408852u, 0x5B885660u, 0x4BF24CFEu, 0x4D3A92CCu,
    0x4663F09Au, 0x40AB2EA8u, 0x6697C5A6u, 0x605F1B94u, 0x6B0679C2u, 0x6DCEA7F0u,
    0x7DB4BD6Eu, 0x7B7C635Cu, 0x7025010Au, 0x76EDDF38u, 0x3C5CD716u, 0x3A940924u,
    0x31CD6B72u, 0x3705B540u, 0x277FAFDEu, 0x21B771ECu, 0x2AEE13BAu, 0x2C26CD88u,
    0x0A1A2686u, 0x0CD2F8B4u, 0x078B9AE2u, 0x014344D0u, 0x11395E4Eu, 0x17F1807Cu,
    0x1CA8E22Au, 0x1A603C18u, 0x89CAF276u, 0x8F022C44u, 0x845B4E12u, 0x82939020u,
    0x92E98ABEu, 0x9421548Cu, 0x9F7836DAu, 0x99B0E8E8u, 0xBF8C03E6u, 0xB944DDD4u,
    0xB21DBF82u, 0xB4D561B0u, 0xA4AF7B2Eu, 0xA267A51Cu, 0xA93EC74Au, 0xAFF61978u,
    0xE5471156u, 0xE38FCF64u, 0xE8D6AD32u, 0xEE1E7300u, 0xFE64699Eu, 0xF8ACB7ACu,
    0xF3F5D5FAu, 0xF53D0BC8u, 0xD301E0C6u, 0xD5C93EF4u, 0xDE905CA2u, 0xD8588290u,
    0xC822980Eu, 0xCEEA463Cu, 0xC5B3246Au, 0xC37BFA58u,
};
inline uint32_t crcSpanTableStable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTableStable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ChunkTable: reflected CRC table for polynomial 0x082768ED.
static const uint32_t kChunkTable[256] = {
    0x00000000u, 0x0071E835u, 0x00E3D06Au, 0x0092385Fu, 0x01C7A0D4u, 0x01B648E1u,
    0x012470BEu, 0x0155988Bu, 0x038F41A8u, 0x03FEA99Du, 0x036C91C2u, 0x031D79F7u,
    0x0248E17Cu, 0x02390949u, 0x02AB3116u, 0x02DAD923u, 0x071E8350u, 0x076F6B65u,
    0x07FD533Au, 0x078CBB0Fu, 0x06D92384u, 0x06A8CBB1u, 0x063AF3EEu, 0x064B1BDBu,
    0x0491C2F8u, 0x04E02ACDu, 0x04721292u, 0x0403FAA7u, 0x0556622Cu, 0x05278A19u,
    0x05B5B246u, 0x05C45A73u, 0x0E3D06A0u, 0x0E4CEE95u, 0x0EDED6CAu, 0x0EAF3EFFu,
    0x0FFAA674u, 0x0F8B4E41u, 0x0F19761Eu, 0x0F689E2Bu, 0x0DB24708u, 0x0DC3AF3Du,
    0x0D519762u, 0x0D207F57u, 0x0C75E7DCu, 0x0C040FE9u, 0x0C9637B6u, 0x0CE7DF83u,
    0x092385F0u, 0x09526DC5u, 0x09C0559Au, 0x09B1BDAFu, 0x08E42524u, 0x0895CD11u,
    0x0807F54Eu, 0x08761D7Bu, 0x0AACC458u, 0x0ADD2C6Du, 0x0A4F1432u, 0x0A3EFC07u,
    0x0B6B648Cu, 0x0B1A8CB9u, 0x0B88B4E6u, 0x0BF95CD3u, 0x0C34DC9Bu, 0x0C4534AEu,
    0x0CD70CF1u, 0x0CA6E4C4u, 0x0DF37C4Fu, 0x0D82947Au, 0x0D10AC25u, 0x0D614410u,
    0x0FBB9D33u, 0x0FCA7506u, 0x0F584D59u, 0x0F29A56Cu, 0x0E7C3DE7u, 0x0E0DD5D2u,
    0x0E9FED8Du, 0x0EEE05B8u, 0x0B2A5FCBu, 0x0B5BB7FEu, 0x0BC98FA1u, 0x0BB86794u,
    0x0AEDFF1Fu, 0x0A9C172Au, 0x0A0E2F75u, 0x0A7FC740u, 0x08A51E63u, 0x08D4F656u,
    0x0846CE09u, 0x0837263Cu, 0x0962BEB7u, 0x09135682u, 0x09816EDDu, 0x09F086E8u,
    0x0209DA3Bu, 0x0278320Eu, 0x02EA0A51u, 0x029BE264u, 0x03CE7AEFu, 0x03BF92DAu,
    0x032DAA85u, 0x035C42B0u, 0x01869B93u, 0x01F773A6u, 0x01654BF9u, 0x0114A3CCu,
    0x00413B47u, 0x0030D372u, 0x00A2EB2Du, 0x00D30318u, 0x0517596Bu, 0x0566B15Eu,
    0x05F48901u, 0x05856134u, 0x04D0F9BFu, 0x04A1118Au, 0x043329D5u, 0x0442C1E0u,
    0x069818C3u, 0x06E9F0F6u, 0x067BC8A9u, 0x060A209Cu, 0x075FB817u, 0x072E5022u,
    0x07BC687Du, 0x07CD8048u, 0x082768EDu, 0x085680D8u, 0x08C4B887u, 0x08B550B2u,
    0x09E0C839u, 0x0991200Cu, 0x09031853u, 0x0972F066u, 0x0BA82945u, 0x0BD9C170u,
    0x0B4BF92Fu, 0x0B3A111Au, 0x0A6F8991u, 0x0A1E61A4u, 0x0A8C59FBu, 0x0AFDB1CEu,
    0x0F39EBBDu, 0x0F480388u, 0x0FDA3BD7u, 0x0FABD3E2u, 0x0EFE4B69u, 0x0E8FA35Cu,
    0x0E1D9B03u, 0x0E6C7336u, 0x0CB6AA15u, 0x0CC74220u, 0x0C557A7Fu, 0x0C24924Au,
    0x0D710AC1u, 0x0D00E2F4u, 0x0D92DAABu, 0x0DE3329Eu, 0x061A6E4Du, 0x066B8678u,
    0x06F9BE27u, 0x06885612u, 0x07DDCE99u, 0x07AC26ACu, 0x073E1EF3u, 0x074FF6C6u,
    0x05952FE5u, 0x05E4C7D0u, 0x0576FF8Fu, 0x050717BAu, 0x04528F31u, 0x04236704u,
    0x04B15F5Bu, 0x04C0B76Eu, 0x0104ED1Du, 0x01750528u, 0x01E73D77u, 0x0196D542u,
    0x00C34DC9u, 0x00B2A5FCu, 0x00209DA3u, 0x00517596u, 0x028BACB5u, 0x02FA4480u,
    0x02687CDFu, 0x021994EAu, 0x034C0C61u, 0x033DE454u, 0x03AFDC0Bu, 0x03DE343Eu,
    0x0413B476u, 0x04625C43u, 0x04F0641Cu, 0x04818C29u, 0x05D414A2u, 0x05A5FC97u,
    0x0537C4C8u, 0x05462CFDu, 0x079CF5DEu, 0x07ED1DEBu, 0x077F25B4u, 0x070ECD81u,
    0x065B550Au, 0x062ABD3Fu, 0x06B88560u, 0x06C96D55u, 0x030D3726u, 0x037CDF13u,
    0x03EEE74Cu, 0x039F0F79u, 0x02CA97F2u, 0x02BB7FC7u, 0x02294798u, 0x0258AFADu,
    0x0082768Eu, 0x00F39EBBu, 0x0061A6E4u, 0x00104ED1u, 0x0145D65Au, 0x01343E6Fu,
    0x01A60630u, 0x01D7EE05u, 0x0A2EB2D6u, 0x0A5F5AE3u, 0x0ACD62BCu, 0x0ABC8A89u,
    0x0BE91202u, 0x0B98FA37u, 0x0B0AC268u, 0x0B7B2A5Du, 0x09A1F37Eu, 0x09D01B4Bu,
    0x09422314u, 0x0933CB21u, 0x086653AAu, 0x0817BB9Fu, 0x088583C0u, 0x08F46BF5u,
    0x0D303186u, 0x0D41D9B3u, 0x0DD3E1ECu, 0x0DA209D9u, 0x0CF79152u, 0x0C867967u,
    0x0C144138u, 0x0C65A90Du, 0x0EBF702Eu, 0x0ECE981Bu, 0x0E5CA044u, 0x0E2D4871u,
    0x0F78D0FAu, 0x0F0938CFu, 0x0F9B0090u, 0x0FEAE8A5u,
};
inline uint32_t crcChunkTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChunkTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// FrameMachineMt: stack interpreter, 12 opcodes, bounded by a step budget.
class FrameMachineMt {
public:
    enum class Op : int32_t { Jz, Load, Div, Dup, Store, Push, Mul, Add, Jmp, Call, Not, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 10000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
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

// EntryPool: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class EntryPool {
public:
    explicit EntryPool(size_t cap = 256) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 261967276092129789ull) >> 30) & mask_; }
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
