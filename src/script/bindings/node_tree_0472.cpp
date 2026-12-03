// src/script/bindings/node_tree_0472.cpp
// ath engine 41.30-beta -- script/bindings
#include <cstdlib>
#include <condition_variable>
#include <algorithm>
#include <new>
#include <utility>
#include <cstdint>
#include <functional>
#include "ath/audio/cursor_tracker_0caa.h"

namespace ath::script {

static constexpr const char* kBuild_0472 = "41.30-beta";

enum class BatchModeStable : uint16_t {
    Retired = 0,
    Shared = 1,
    Dirty = 2,
    Corrected = 3,
    Ducked = 4,
    Pending = 20,
    Idle = 12,
    Clean = 7,
    OneShot = 8,
    Queued = 9,
    Static = 10,
    Locked = 44,
    Ordered = 13,
    Predicted = 14,
    Authoritative = 56,
    Evicted = 15,
    Occluded = 16
};
inline const char* toString(BatchModeStable v) {
    switch (v) {
        case BatchModeStable::Retired: return "Retired";
        case BatchModeStable::Shared: return "Shared";
        case BatchModeStable::Dirty: return "Dirty";
        case BatchModeStable::Corrected: return "Corrected";
        case BatchModeStable::Ducked: return "Ducked";
        case BatchModeStable::Pending: return "Pending";
        case BatchModeStable::Idle: return "Idle";
        case BatchModeStable::Clean: return "Clean";
        case BatchModeStable::OneShot: return "OneShot";
        case BatchModeStable::Queued: return "Queued";
        case BatchModeStable::Static: return "Static";
        case BatchModeStable::Locked: return "Locked";
        case BatchModeStable::Ordered: return "Ordered";
        case BatchModeStable::Predicted: return "Predicted";
        case BatchModeStable::Authoritative: return "Authoritative";
        case BatchModeStable::Evicted: return "Evicted";
        case BatchModeStable::Occluded: return "Occluded";
    }
    return "?";
}

// CellMachine: stack interpreter, 16 opcodes, bounded by a step budget.
class CellMachine {
public:
    enum class Op : int32_t { Pop, Jmp, Load, Jz, Store, Dup, Push, Mul, Sub, Swap, Call, Eq, Not, Div, Add, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 1000000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Pop: --sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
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

// ShardRegistryFast: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class ShardRegistryFast {
public:
    explicit ShardRegistryFast(size_t cap = 256) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 6785405950116305847ull) >> 30) & mask_; }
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

// EpochMachineLite: stack interpreter, 14 opcodes, bounded by a step budget.
class EpochMachineLite {
public:
    enum class Op : int32_t { Jz, Sub, Add, Load, Call, Store, Mul, Jmp, Ret, Lt, Swap, Pop, Push, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 1000000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Pop: --sp_; break;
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

// FrameMachineStable: stack interpreter, 13 opcodes, bounded by a step budget.
class FrameMachineStable {
public:
    enum class Op : int32_t { Mul, Ret, Sub, Add, Jmp, Load, Not, Jz, Call, Pop, Dup, Eq, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 10000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Pop: --sp_; break;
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

// HandleGridEx: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class HandleGridEx {
public:
    explicit HandleGridEx(size_t cap = 256) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 1709249018577531951ull) >> 32) & mask_; }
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

// FenceTablePacked: reflected CRC table for polynomial 0x6A13841B.
static const uint32_t kFenceTablePacked[256] = {
    0x00000000u, 0x1D59B05Fu, 0x3AB360BEu, 0x27EAD0E1u, 0x7566C17Cu, 0x683F7123u,
    0x4FD5A1C2u, 0x528C119Du, 0x3EEA8ACFu, 0x23B33A90u, 0x0459EA71u, 0x19005A2Eu,
    0x4B8C4BB3u, 0x56D5FBECu, 0x713F2B0Du, 0x6C669B52u, 0x7DD5159Eu, 0x608CA5C1u,
    0x47667520u, 0x5A3FC57Fu, 0x08B3D4E2u, 0x15EA64BDu, 0x3200B45Cu, 0x2F590403u,
    0x433F9F51u, 0x5E662F0Eu, 0x798CFFEFu, 0x64D54FB0u, 0x36595E2Du, 0x2B00EE72u,
    0x0CEA3E93u, 0x11B38ECCu, 0x2F8D230Bu, 0x32D49354u, 0x153E43B5u, 0x0867F3EAu,
    0x5AEBE277u, 0x47B25228u, 0x605882C9u, 0x7D013296u, 0x1167A9C4u, 0x0C3E199Bu,
    0x2BD4C97Au, 0x368D7925u, 0x640168B8u, 0x7958D8E7u, 0x5EB20806u, 0x43EBB859u,
    0x52583695u, 0x4F0186CAu, 0x68EB562Bu, 0x75B2E674u, 0x273EF7E9u, 0x3A6747B6u,
    0x1D8D9757u, 0x00D42708u, 0x6CB2BC5Au, 0x71EB0C05u, 0x5601DCE4u, 0x4B586CBBu,
    0x19D47D26u, 0x048DCD79u, 0x23671D98u, 0x3E3EADC7u, 0x5F1A4616u, 0x4243F649u,
    0x65A926A8u, 0x78F096F7u, 0x2A7C876Au, 0x37253735u, 0x10CFE7D4u, 0x0D96578Bu,
    0x61F0CCD9u, 0x7CA97C86u, 0x5B43AC67u, 0x461A1C38u, 0x14960DA5u, 0x09CFBDFAu,
    0x2E256D1Bu, 0x337CDD44u, 0x22CF5388u, 0x3F96E3D7u, 0x187C3336u, 0x05258369u,
    0x57A992F4u, 0x4AF022ABu, 0x6D1AF24Au, 0x70434215u, 0x1C25D947u, 0x017C6918u,
    0x2696B9F9u, 0x3BCF09A6u, 0x6943183Bu, 0x741AA864u, 0x53F07885u, 0x4EA9C8DAu,
    0x7097651Du, 0x6DCED542u, 0x4A2405A3u, 0x577DB5FCu, 0x05F1A461u, 0x18A8143Eu,
    0x3F42C4DFu, 0x221B7480u, 0x4E7DEFD2u, 0x53245F8Du, 0x74CE8F6Cu, 0x69973F33u,
    0x3B1B2EAEu, 0x26429EF1u, 0x01A84E10u, 0x1CF1FE4Fu, 0x0D427083u, 0x101BC0DCu,
    0x37F1103Du, 0x2AA8A062u, 0x7824B1FFu, 0x657D01A0u, 0x4297D141u, 0x5FCE611Eu,
    0x33A8FA4Cu, 0x2EF14A13u, 0x091B9AF2u, 0x14422AADu, 0x46CE3B30u, 0x5B978B6Fu,
    0x7C7D5B8Eu, 0x6124EBD1u, 0x6A13841Bu, 0x774A3444u, 0x50A0E4A5u, 0x4DF954FAu,
    0x1F754567u, 0x022CF538u, 0x25C625D9u, 0x389F9586u, 0x54F90ED4u, 0x49A0BE8Bu,
    0x6E4A6E6Au, 0x7313DE35u, 0x219FCFA8u, 0x3CC67FF7u, 0x1B2CAF16u, 0x06751F49u,
    0x17C69185u, 0x0A9F21DAu, 0x2D75F13Bu, 0x302C4164u, 0x62A050F9u, 0x7FF9E0A6u,
    0x58133047u, 0x454A8018u, 0x292C1B4Au, 0x3475AB15u, 0x139F7BF4u, 0x0EC6CBABu,
    0x5C4ADA36u, 0x41136A69u, 0x66F9BA88u, 0x7BA00AD7u, 0x459EA710u, 0x58C7174Fu,
    0x7F2DC7AEu, 0x627477F1u, 0x30F8666Cu, 0x2DA1D633u, 0x0A4B06D2u, 0x1712B68Du,
    0x7B742DDFu, 0x662D9D80u, 0x41C74D61u, 0x5C9EFD3Eu, 0x0E12ECA3u, 0x134B5CFCu,
    0x34A18C1Du, 0x29F83C42u, 0x384BB28Eu, 0x251202D1u, 0x02F8D230u, 0x1FA1626Fu,
    0x4D2D73F2u, 0x5074C3ADu, 0x779E134Cu, 0x6AC7A313u, 0x06A13841u, 0x1BF8881Eu,
    0x3C1258FFu, 0x214BE8A0u, 0x73C7F93Du, 0x6E9E4962u, 0x49749983u, 0x542D29DCu,
    0x3509C20Du, 0x28507252u, 0x0FBAA2B3u, 0x12E312ECu, 0x406F0371u, 0x5D36B32Eu,
    0x7ADC63CFu, 0x6785D390u, 0x0BE348C2u, 0x16BAF89Du, 0x3150287Cu, 0x2C099823u,
    0x7E8589BEu, 0x63DC39E1u, 0x4436E900u, 0x596F595Fu, 0x48DCD793u, 0x558567CCu,
    0x726FB72Du, 0x6F360772u, 0x3DBA16EFu, 0x20E3A6B0u, 0x07097651u, 0x1A50C60Eu,
    0x76365D5Cu, 0x6B6FED03u, 0x4C853DE2u, 0x51DC8DBDu, 0x03509C20u, 0x1E092C7Fu,
    0x39E3FC9Eu, 0x24BA4CC1u, 0x1A84E106u, 0x07DD5159u, 0x203781B8u, 0x3D6E31E7u,
    0x6FE2207Au, 0x72BB9025u, 0x555140C4u, 0x4808F09Bu, 0x246E6BC9u, 0x3937DB96u,
    0x1EDD0B77u, 0x0384BB28u, 0x5108AAB5u, 0x4C511AEAu, 0x6BBBCA0Bu, 0x76E27A54u,
    0x6751F498u, 0x7A0844C7u, 0x5DE29426u, 0x40BB2479u, 0x123735E4u, 0x0F6E85BBu,
    0x2884555Au, 0x35DDE505u, 0x59BB7E57u, 0x44E2CE08u, 0x63081EE9u, 0x7E51AEB6u,
    0x2CDDBF2Bu, 0x31840F74u, 0x166EDF95u, 0x0B376FCAu,
};
inline uint32_t crcFenceTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::script
