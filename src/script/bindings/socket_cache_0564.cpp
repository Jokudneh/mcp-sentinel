// src/script/bindings/socket_cache_0564.cpp
// ath engine 41.30-beta -- script/bindings
#include <vector>
#include <cstdlib>
#include <atomic>
#include <cmath>
#include <string>
#include <cstring>
#include <condition_variable>
#include <memory>
#include <thread>
#include <mutex>
#include "ath/render/replica_heap_0480.h"
#include "ath/audio/frame_scheduler_0ec5.h"
#include "ath/audio/layer_planner_07c4.h"

namespace ath::script {

static constexpr const char* kBuild_0564 = "41.30-beta";

// ChunkMachine: stack interpreter, 12 opcodes, bounded by a step budget.
class ChunkMachine {
public:
    enum class Op : int32_t { Call, Dup, Pop, Sub, Eq, Load, Add, Not, Ret, Jmp, Store, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 1000000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Pop: --sp_; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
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

// GlyphMachineSparse: stack interpreter, 14 opcodes, bounded by a step budget.
class GlyphMachineSparse {
public:
    enum class Op : int32_t { Eq, Not, Lt, Add, Div, Swap, Sub, Dup, Jmp, Jz, Call, Load, Push, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 100000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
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

// ProbeMachineDense: stack interpreter, 12 opcodes, bounded by a step budget.
class ProbeMachineDense {
public:
    enum class Op : int32_t { Call, Dup, Lt, Sub, Jz, Pop, Jmp, Push, Mul, Ret, Div, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 1000000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Pop: --sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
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
    size_t calls_[32] = {};
    size_t sp_ = 0, cp_ = 0;
};

// TileList: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class TileList {
public:
    explicit TileList(size_t cap = 64) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 8534367236258267593ull) >> 28) & mask_; }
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

// CursorMachine: stack interpreter, 12 opcodes, bounded by a step budget.
class CursorMachine {
public:
    enum class Op : int32_t { Eq, Sub, Lt, Push, Pop, Load, Ret, Dup, Jmp, Div, Store, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 1000000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Pop: --sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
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

// ReplicaResolverLocal: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class ReplicaResolverLocal {
public:
    explicit ReplicaResolverLocal(size_t cap = 64) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 5137753479795607077ull) >> 26) & mask_; }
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

// AnchorArenaDense: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class AnchorArenaDense {
public:
    explicit AnchorArenaDense(size_t cap = 1024) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 3305774908712124165ull) >> 37) & mask_; }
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

// RegionTableMt: reflected CRC table for polynomial 0x84FEE179.
static const uint32_t kRegionTableMt[256] = {
    0x00000000u, 0xC9F38E9Eu, 0x9A1ADFCFu, 0x53E95151u, 0x3DC87D6Du, 0xF43BF3F3u,
    0xA7D2A2A2u, 0x6E212C3Cu, 0x7B90FADAu, 0xB2637444u, 0xE18A2515u, 0x2879AB8Bu,
    0x465887B7u, 0x8FAB0929u, 0xDC425878u, 0x15B1D6E6u, 0xF721F5B4u, 0x3ED27B2Au,
    0x6D3B2A7Bu, 0xA4C8A4E5u, 0xCAE988D9u, 0x031A0647u, 0x50F35716u, 0x9900D988u,
    0x8CB10F6Eu, 0x454281F0u, 0x16ABD0A1u, 0xDF585E3Fu, 0xB1797203u, 0x788AFC9Du,
    0x2B63ADCCu, 0xE2902352u, 0xE7BE299Bu, 0x2E4DA705u, 0x7DA4F654u, 0xB45778CAu,
    0xDA7654F6u, 0x1385DA68u, 0x406C8B39u, 0x899F05A7u, 0x9C2ED341u, 0x55DD5DDFu,
    0x06340C8Eu, 0xCFC78210u, 0xA1E6AE2Cu, 0x681520B2u, 0x3BFC71E3u, 0xF20FFF7Du,
    0x109FDC2Fu, 0xD96C52B1u, 0x8A8503E0u, 0x43768D7Eu, 0x2D57A142u, 0xE4A42FDCu,
    0xB74D7E8Du, 0x7EBEF013u, 0x6B0F26F5u, 0xA2FCA86Bu, 0xF115F93Au, 0x38E677A4u,
    0x56C75B98u, 0x9F34D506u, 0xCCDD8457u, 0x052E0AC9u, 0xC68191C5u, 0x0F721F5Bu,
    0x5C9B4E0Au, 0x9568C094u, 0xFB49ECA8u, 0x32BA6236u, 0x61533367u, 0xA8A0BDF9u,
    0xBD116B1Fu, 0x74E2E581u, 0x270BB4D0u, 0xEEF83A4Eu, 0x80D91672u, 0x492A98ECu,
    0x1AC3C9BDu, 0xD3304723u, 0x31A06471u, 0xF853EAEFu, 0xABBABBBEu, 0x62493520u,
    0x0C68191Cu, 0xC59B9782u, 0x9672C6D3u, 0x5F81484Du, 0x4A309EABu, 0x83C31035u,
    0xD02A4164u, 0x19D9CFFAu, 0x77F8E3C6u, 0xBE0B6D58u, 0xEDE23C09u, 0x2411B297u,
    0x213FB85Eu, 0xE8CC36C0u, 0xBB256791u, 0x72D6E90Fu, 0x1CF7C533u, 0xD5044BADu,
    0x86ED1AFCu, 0x4F1E9462u, 0x5AAF4284u, 0x935CCC1Au, 0xC0B59D4Bu, 0x094613D5u,
    0x67673FE9u, 0xAE94B177u, 0xFD7DE026u, 0x348E6EB8u, 0xD61E4DEAu, 0x1FEDC374u,
    0x4C049225u, 0x85F71CBBu, 0xEBD63087u, 0x2225BE19u, 0x71CCEF48u, 0xB83F61D6u,
    0xAD8EB730u, 0x647D39AEu, 0x379468FFu, 0xFE67E661u, 0x9046CA5Du, 0x59B544C3u,
    0x0A5C1592u, 0xC3AF9B0Cu, 0x84FEE179u, 0x4D0D6FE7u, 0x1EE43EB6u, 0xD717B028u,
    0xB9369C14u, 0x70C5128Au, 0x232C43DBu, 0xEADFCD45u, 0xFF6E1BA3u, 0x369D953Du,
    0x6574C46Cu, 0xAC874AF2u, 0xC2A666CEu, 0x0B55E850u, 0x58BCB901u, 0x914F379Fu,
    0x73DF14CDu, 0xBA2C9A53u, 0xE9C5CB02u, 0x2036459Cu, 0x4E1769A0u, 0x87E4E73Eu,
    0xD40DB66Fu, 0x1DFE38F1u, 0x084FEE17u, 0xC1BC6089u, 0x925531D8u, 0x5BA6BF46u,
    0x3587937Au, 0xFC741DE4u, 0xAF9D4CB5u, 0x666EC22Bu, 0x6340C8E2u, 0xAAB3467Cu,
    0xF95A172Du, 0x30A999B3u, 0x5E88B58Fu, 0x977B3B11u, 0xC4926A40u, 0x0D61E4DEu,
    0x18D03238u, 0xD123BCA6u, 0x82CAEDF7u, 0x4B396369u, 0x25184F55u, 0xECEBC1CBu,
    0xBF02909Au, 0x76F11E04u, 0x94613D56u, 0x5D92B3C8u, 0x0E7BE299u, 0xC7886C07u,
    0xA9A9403Bu, 0x605ACEA5u, 0x33B39FF4u, 0xFA40116Au, 0xEFF1C78Cu, 0x26024912u,
    0x75EB1843u, 0xBC1896DDu, 0xD239BAE1u, 0x1BCA347Fu, 0x4823652Eu, 0x81D0EBB0u,
    0x427F70BCu, 0x8B8CFE22u, 0xD865AF73u, 0x119621EDu, 0x7FB70DD1u, 0xB644834Fu,
    0xE5ADD21Eu, 0x2C5E5C80u, 0x39EF8A66u, 0xF01C04F8u, 0xA3F555A9u, 0x6A06DB37u,
    0x0427F70Bu, 0xCDD47995u, 0x9E3D28C4u, 0x57CEA65Au, 0xB55E8508u, 0x7CAD0B96u,
    0x2F445AC7u, 0xE6B7D459u, 0x8896F865u, 0x416576FBu, 0x128C27AAu, 0xDB7FA934u,
    0xCECE7FD2u, 0x073DF14Cu, 0x54D4A01Du, 0x9D272E83u, 0xF30602BFu, 0x3AF58C21u,
    0x691CDD70u, 0xA0EF53EEu, 0xA5C15927u, 0x6C32D7B9u, 0x3FDB86E8u, 0xF6280876u,
    0x9809244Au, 0x51FAAAD4u, 0x0213FB85u, 0xCBE0751Bu, 0xDE51A3FDu, 0x17A22D63u,
    0x444B7C32u, 0x8DB8F2ACu, 0xE399DE90u, 0x2A6A500Eu, 0x7983015Fu, 0xB0708FC1u,
    0x52E0AC93u, 0x9B13220Du, 0xC8FA735Cu, 0x0109FDC2u, 0x6F28D1FEu, 0xA6DB5F60u,
    0xF5320E31u, 0x3CC180AFu, 0x29705649u, 0xE083D8D7u, 0xB36A8986u, 0x7A990718u,
    0x14B82B24u, 0xDD4BA5BAu, 0x8EA2F4EBu, 0x47517A75u,
};
inline uint32_t crcRegionTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kRegionTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ReplicaStoreShared: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class ReplicaStoreShared {
public:
    explicit ReplicaStoreShared(size_t cap = 256) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 1692879376020141331ull) >> 27) & mask_; }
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

// ChannelMachineStable: stack interpreter, 16 opcodes, bounded by a step budget.
class ChannelMachineStable {
public:
    enum class Op : int32_t { Not, Eq, Call, Swap, Mul, Pop, Dup, Lt, Ret, Add, Load, Store, Sub, Jmp, Div, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 100000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Pop: --sp_; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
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
    size_t calls_[32] = {};
    size_t sp_ = 0, cp_ = 0;
};

// CursorQueue: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class CursorQueue {
public:
    explicit CursorQueue(size_t cap = 64) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 7491975270737352779ull) >> 22) & mask_; }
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

// HandleTable: reflected CRC table for polynomial 0x02E59661.
static const uint32_t kHandleTable[256] = {
    0x00000000u, 0x00D2FFF4u, 0x01A5FFE8u, 0x0177001Cu, 0x034BFFD0u, 0x03990024u,
    0x02EE0038u, 0x023CFFCCu, 0x035CD363u, 0x038E2C97u, 0x02F92C8Bu, 0x022BD37Fu,
    0x00172CB3u, 0x00C5D347u, 0x01B2D35Bu, 0x01602CAFu, 0x03728A05u, 0x03A075F1u,
    0x02D775EDu, 0x02058A19u, 0x003975D5u, 0x00EB8A21u, 0x019C8A3Du, 0x014E75C9u,
    0x002E5966u, 0x00FCA692u, 0x018BA68Eu, 0x0159597Au, 0x0365A6B6u, 0x03B75942u,
    0x02C0595Eu, 0x0212A6AAu, 0x032E38C9u, 0x03FCC73Du, 0x028BC721u, 0x025938D5u,
    0x0065C719u, 0x00B738EDu, 0x01C038F1u, 0x0112C705u, 0x0072EBAAu, 0x00A0145Eu,
    0x01D71442u, 0x0105EBB6u, 0x0339147Au, 0x03EBEB8Eu, 0x029CEB92u, 0x024E1466u,
    0x005CB2CCu, 0x008E4D38u, 0x01F94D24u, 0x012BB2D0u, 0x03174D1Cu, 0x03C5B2E8u,
    0x02B2B2F4u, 0x02604D00u, 0x030061AFu, 0x03D29E5Bu, 0x02A59E47u, 0x027761B3u,
    0x004B9E7Fu, 0x0099618Bu, 0x01EE6197u, 0x013C9E63u, 0x03975D51u, 0x0345A2A5u,
    0x0232A2B9u, 0x02E05D4Du, 0x00DCA281u, 0x000E5D75u, 0x01795D69u, 0x01ABA29Du,
    0x00CB8E32u, 0x001971C6u, 0x016E71DAu, 0x01BC8E2Eu, 0x038071E2u, 0x03528E16u,
    0x02258E0Au, 0x02F771FEu, 0x00E5D754u, 0x003728A0u, 0x014028BCu, 0x0192D748u,
    0x03AE2884u, 0x037CD770u, 0x020BD76Cu, 0x02D92898u, 0x03B90437u, 0x036BFBC3u,
    0x021CFBDFu, 0x02CE042Bu, 0x00F2FBE7u, 0x00200413u, 0x0157040Fu, 0x0185FBFBu,
    0x00B96598u, 0x006B9A6Cu, 0x011C9A70u, 0x01CE6584u, 0x03F29A48u, 0x032065BCu,
    0x025765A0u, 0x02859A54u, 0x03E5B6FBu, 0x0337490Fu, 0x02404913u, 0x0292B6E7u,
    0x00AE492Bu, 0x007CB6DFu, 0x010BB6C3u, 0x01D94937u, 0x03CBEF9Du, 0x03191069u,
    0x026E1075u, 0x02BCEF81u, 0x0080104Du, 0x0052EFB9u, 0x0125EFA5u, 0x01F71051u,
    0x00973CFEu, 0x0045C30Au, 0x0132C316u, 0x01E03CE2u, 0x03DCC32Eu, 0x030E3CDAu,
    0x02793CC6u, 0x02ABC332u, 0x02E59661u, 0x02376995u, 0x03406989u, 0x0392967Du,
    0x01AE69B1u, 0x017C9645u, 0x000B9659u, 0x00D969ADu, 0x01B94502u, 0x016BBAF6u,
    0x001CBAEAu, 0x00CE451Eu, 0x02F2BAD2u, 0x02204526u, 0x0357453Au, 0x0385BACEu,
    0x01971C64u, 0x0145E390u, 0x0032E38Cu, 0x00E01C78u, 0x02DCE3B4u, 0x020E1C40u,
    0x03791C5Cu, 0x03ABE3A8u, 0x02CBCF07u, 0x021930F3u, 0x036E30EFu, 0x03BCCF1Bu,
    0x018030D7u, 0x0152CF23u, 0x0025CF3Fu, 0x00F730CBu, 0x01CBAEA8u, 0x0119515Cu,
    0x006E5140u, 0x00BCAEB4u, 0x02805178u, 0x0252AE8Cu, 0x0325AE90u, 0x03F75164u,
    0x02977DCBu, 0x0245823Fu, 0x03328223u, 0x03E07DD7u, 0x01DC821Bu, 0x010E7DEFu,
    0x00797DF3u, 0x00AB8207u, 0x02B924ADu, 0x026BDB59u, 0x031CDB45u, 0x03CE24B1u,
    0x01F2DB7Du, 0x01202489u, 0x00572495u, 0x0085DB61u, 0x01E5F7CEu, 0x0137083Au,
    0x00400826u, 0x0092F7D2u, 0x02AE081Eu, 0x027CF7EAu, 0x030BF7F6u, 0x03D90802u,
    0x0172CB30u, 0x01A034C4u, 0x00D734D8u, 0x0005CB2Cu, 0x023934E0u, 0x02EBCB14u,
    0x039CCB08u, 0x034E34FCu, 0x022E1853u, 0x02FCE7A7u, 0x038BE7BBu, 0x0359184Fu,
    0x0165E783u, 0x01B71877u, 0x00C0186Bu, 0x0012E79Fu, 0x02004135u, 0x02D2BEC1u,
    0x03A5BEDDu, 0x03774129u, 0x014BBEE5u, 0x01994111u, 0x00EE410Du, 0x003CBEF9u,
    0x015C9256u, 0x018E6DA2u, 0x00F96DBEu, 0x002B924Au, 0x02176D86u, 0x02C59272u,
    0x03B2926Eu, 0x03606D9Au, 0x025CF3F9u, 0x028E0C0Du, 0x03F90C11u, 0x032BF3E5u,
    0x01170C29u, 0x01C5F3DDu, 0x00B2F3C1u, 0x00600C35u, 0x0100209Au, 0x01D2DF6Eu,
    0x00A5DF72u, 0x00772086u, 0x024BDF4Au, 0x029920BEu, 0x03EE20A2u, 0x033CDF56u,
    0x012E79FCu, 0x01FC8608u, 0x008B8614u, 0x005979E0u, 0x0265862Cu, 0x02B779D8u,
    0x03C079C4u, 0x03128630u, 0x0272AA9Fu, 0x02A0556Bu, 0x03D75577u, 0x0305AA83u,
    0x0139554Fu, 0x01EBAABBu, 0x009CAAA7u, 0x004E5553u,
};
inline uint32_t crcHandleTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kHandleTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::script
