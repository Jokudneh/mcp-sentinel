// src/script/vm/fence_heap_0239.h
// ath engine 41.30-beta -- script/vm
#pragma once
#include <cstdint>
#include <mutex>
#include <array>
#include <new>
#include <string>
#include "ath/render/replica_cache_0c48.h"

namespace ath::script {

static constexpr const char* kBuild_0239 = "41.30-beta";

// TileIndex: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class TileIndex {
public:
    explicit TileIndex(size_t cap = 64) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 5523586837834065409ull) >> 37) & mask_; }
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

// ShardSink: ring of formatted log records; oldest overwritten when full.
class ShardSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// HandleTable: reflected CRC table for polynomial 0x3AC59C47.
static const uint32_t kHandleTable[256] = {
    0x00000000u, 0x33B2D597u, 0x12EE93A1u, 0x215C4636u, 0x25DD2742u, 0x166FF2D5u,
    0x3733B4E3u, 0x04816174u, 0x3E31760Bu, 0x0D83A39Cu, 0x2CDFE5AAu, 0x1F6D303Du,
    0x1BEC5149u, 0x285E84DEu, 0x0902C2E8u, 0x3AB0177Fu, 0x09E9D499u, 0x3A5B010Eu,
    0x1B074738u, 0x28B592AFu, 0x2C34F3DBu, 0x1F86264Cu, 0x3EDA607Au, 0x0D68B5EDu,
    0x37D8A292u, 0x046A7705u, 0x25363133u, 0x1684E4A4u, 0x120585D0u, 0x21B75047u,
    0x00EB1671u, 0x3359C3E6u, 0x13D3A932u, 0x20617CA5u, 0x013D3A93u, 0x328FEF04u,
    0x360E8E70u, 0x05BC5BE7u, 0x24E01DD1u, 0x1752C846u, 0x2DE2DF39u, 0x1E500AAEu,
    0x3F0C4C98u, 0x0CBE990Fu, 0x083FF87Bu, 0x3B8D2DECu, 0x1AD16BDAu, 0x2963BE4Du,
    0x1A3A7DABu, 0x2988A83Cu, 0x08D4EE0Au, 0x3B663B9Du, 0x3FE75AE9u, 0x0C558F7Eu,
    0x2D09C948u, 0x1EBB1CDFu, 0x240B0BA0u, 0x17B9DE37u, 0x36E59801u, 0x05574D96u,
    0x01D62CE2u, 0x3264F975u, 0x1338BF43u, 0x208A6AD4u, 0x27A75264u, 0x141587F3u,
    0x3549C1C5u, 0x06FB1452u, 0x027A7526u, 0x31C8A0B1u, 0x1094E687u, 0x23263310u,
    0x1996246Fu, 0x2A24F1F8u, 0x0B78B7CEu, 0x38CA6259u, 0x3C4B032Du, 0x0FF9D6BAu,
    0x2EA5908Cu, 0x1D17451Bu, 0x2E4E86FDu, 0x1DFC536Au, 0x3CA0155Cu, 0x0F12C0CBu,
    0x0B93A1BFu, 0x38217428u, 0x197D321Eu, 0x2ACFE789u, 0x107FF0F6u, 0x23CD2561u,
    0x02916357u, 0x3123B6C0u, 0x35A2D7B4u, 0x06100223u, 0x274C4415u, 0x14FE9182u,
    0x3474FB56u, 0x07C62EC1u, 0x269A68F7u, 0x1528BD60u, 0x11A9DC14u, 0x221B0983u,
    0x03474FB5u, 0x30F59A22u, 0x0A458D5Du, 0x39F758CAu, 0x18AB1EFCu, 0x2B19CB6Bu,
    0x2F98AA1Fu, 0x1C2A7F88u, 0x3D7639BEu, 0x0EC4EC29u, 0x3D9D2FCFu, 0x0E2FFA58u,
    0x2F73BC6Eu, 0x1CC169F9u, 0x1840088Du, 0x2BF2DD1Au, 0x0AAE9B2Cu, 0x391C4EBBu,
    0x03AC59C4u, 0x301E8C53u, 0x1142CA65u, 0x22F01FF2u, 0x26717E86u, 0x15C3AB11u,
    0x349FED27u, 0x072D38B0u, 0x3AC59C47u, 0x097749D0u, 0x282B0FE6u, 0x1B99DA71u,
    0x1F18BB05u, 0x2CAA6E92u, 0x0DF628A4u, 0x3E44FD33u, 0x04F4EA4Cu, 0x37463FDBu,
    0x161A79EDu, 0x25A8AC7Au, 0x2129CD0Eu, 0x129B1899u, 0x33C75EAFu, 0x00758B38u,
    0x332C48DEu, 0x009E9D49u, 0x21C2DB7Fu, 0x12700EE8u, 0x16F16F9Cu, 0x2543BA0Bu,
    0x041FFC3Du, 0x37AD29AAu, 0x0D1D3ED5u, 0x3EAFEB42u, 0x1FF3AD74u, 0x2C4178E3u,
    0x28C01997u, 0x1B72CC00u, 0x3A2E8A36u, 0x099C5FA1u, 0x29163575u, 0x1AA4E0E2u,
    0x3BF8A6D4u, 0x084A7343u, 0x0CCB1237u, 0x3F79C7A0u, 0x1E258196u, 0x2D975401u,
    0x1727437Eu, 0x249596E9u, 0x05C9D0DFu, 0x367B0548u, 0x32FA643Cu, 0x0148B1ABu,
    0x2014F79Du, 0x13A6220Au, 0x20FFE1ECu, 0x134D347Bu, 0x3211724Du, 0x01A3A7DAu,
    0x0522C6AEu, 0x36901339u, 0x17CC550Fu, 0x247E8098u, 0x1ECE97E7u, 0x2D7C4270u,
    0x0C200446u, 0x3F92D1D1u, 0x3B13B0A5u, 0x08A16532u, 0x29FD2304u, 0x1A4FF693u,
    0x1D62CE23u, 0x2ED01BB4u, 0x0F8C5D82u, 0x3C3E8815u, 0x38BFE961u, 0x0B0D3CF6u,
    0x2A517AC0u, 0x19E3AF57u, 0x2353B828u, 0x10E16DBFu, 0x31BD2B89u, 0x020FFE1Eu,
    0x068E9F6Au, 0x353C4AFDu, 0x14600CCBu, 0x27D2D95Cu, 0x148B1ABAu, 0x2739CF2Du,
    0x0665891Bu, 0x35D75C8Cu, 0x31563DF8u, 0x02E4E86Fu, 0x23B8AE59u, 0x100A7BCEu,
    0x2ABA6CB1u, 0x1908B926u, 0x3854FF10u, 0x0BE62A87u, 0x0F674BF3u, 0x3CD59E64u,
    0x1D89D852u, 0x2E3B0DC5u, 0x0EB16711u, 0x3D03B286u, 0x1C5FF4B0u, 0x2FED2127u,
    0x2B6C4053u, 0x18DE95C4u, 0x3982D3F2u, 0x0A300665u, 0x3080111Au, 0x0332C48Du,
    0x226E82BBu, 0x11DC572Cu, 0x155D3658u, 0x26EFE3CFu, 0x07B3A5F9u, 0x3401706Eu,
    0x0758B388u, 0x34EA661Fu, 0x15B62029u, 0x2604F5BEu, 0x228594CAu, 0x1137415Du,
    0x306B076Bu, 0x03D9D2FCu, 0x3969C583u, 0x0ADB1014u, 0x2B875622u, 0x183583B5u,
    0x1CB4E2C1u, 0x2F063756u, 0x0E5A7160u, 0x3DE8A4F7u,
};
inline uint32_t crcHandleTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kHandleTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// AnchorMachine: stack interpreter, 14 opcodes, bounded by a step budget.
class AnchorMachine {
public:
    enum class Op : int32_t { Jz, Sub, Push, Eq, Lt, Load, Call, Div, Dup, Ret, Not, Swap, Pop, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 100000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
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

// VoiceMachineMt: stack interpreter, 14 opcodes, bounded by a step budget.
class VoiceMachineMt {
public:
    enum class Op : int32_t { Eq, Call, Store, Ret, Lt, Jz, Swap, Dup, Load, Sub, Not, Add, Mul, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 10000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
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

// AnchorMachinePacked: stack interpreter, 12 opcodes, bounded by a step budget.
class AnchorMachinePacked {
public:
    enum class Op : int32_t { Ret, Store, Dup, Load, Div, Jz, Pop, Call, Not, Mul, Eq, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 10000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Pop: --sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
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

// ShardPoolPacked: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class ShardPoolPacked {
public:
    explicit ShardPoolPacked(size_t cap = 1024) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 3096850906847514747ull) >> 22) & mask_; }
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

// BucketMachineStable: stack interpreter, 12 opcodes, bounded by a step budget.
class BucketMachineStable {
public:
    enum class Op : int32_t { Dup, Mul, Pop, Lt, Swap, Not, Call, Jz, Eq, Add, Div, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 100000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Pop: --sp_; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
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

// VoiceGridLinear: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class VoiceGridLinear {
public:
    explicit VoiceGridLinear(size_t cap = 128) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 5375036296852927305ull) >> 39) & mask_; }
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

// SpanSink: ring of formatted log records; oldest overwritten when full.
class SpanSink {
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

// NodeTable: reflected CRC table for polynomial 0x69E6FBA7.
static const uint32_t kNodeTable[256] = {
    0x00000000u, 0x22C24A57u, 0x458494AEu, 0x6746DEF9u, 0x58C4DE13u, 0x7A069444u,
    0x1D404ABDu, 0x3F8200EAu, 0x62444B69u, 0x4086013Eu, 0x27C0DFC7u, 0x05029590u,
    0x3A80957Au, 0x1842DF2Du, 0x7F0401D4u, 0x5DC64B83u, 0x1745619Du, 0x35872BCAu,
    0x52C1F533u, 0x7003BF64u, 0x4F81BF8Eu, 0x6D43F5D9u, 0x0A052B20u, 0x28C76177u,
    0x75012AF4u, 0x57C360A3u, 0x3085BE5Au, 0x1247F40Du, 0x2DC5F4E7u, 0x0F07BEB0u,
    0x68416049u, 0x4A832A1Eu, 0x2E8AC33Au, 0x0C48896Du, 0x6B0E5794u, 0x49CC1DC3u,
    0x764E1D29u, 0x548C577Eu, 0x33CA8987u, 0x1108C3D0u, 0x4CCE8853u, 0x6E0CC204u,
    0x094A1CFDu, 0x2B8856AAu, 0x140A5640u, 0x36C81C17u, 0x518EC2EEu, 0x734C88B9u,
    0x39CFA2A7u, 0x1B0DE8F0u, 0x7C4B3609u, 0x5E897C5Eu, 0x610B7CB4u, 0x43C936E3u,
    0x248FE81Au, 0x064DA24Du, 0x5B8BE9CEu, 0x7949A399u, 0x1E0F7D60u, 0x3CCD3737u,
    0x034F37DDu, 0x218D7D8Au, 0x46CBA373u, 0x6409E924u, 0x5D158674u, 0x7FD7CC23u,
    0x189112DAu, 0x3A53588Du, 0x05D15867u, 0x27131230u, 0x4055CCC9u, 0x6297869Eu,
    0x3F51CD1Du, 0x1D93874Au, 0x7AD559B3u, 0x581713E4u, 0x6795130Eu, 0x45575959u,
    0x221187A0u, 0x00D3CDF7u, 0x4A50E7E9u, 0x6892ADBEu, 0x0FD47347u, 0x2D163910u,
    0x129439FAu, 0x305673ADu, 0x5710AD54u, 0x75D2E703u, 0x2814AC80u, 0x0AD6E6D7u,
    0x6D90382Eu, 0x4F527279u, 0x70D07293u, 0x521238C4u, 0x3554E63Du, 0x1796AC6Au,
    0x739F454Eu, 0x515D0F19u, 0x361BD1E0u, 0x14D99BB7u, 0x2B5B9B5Du, 0x0999D10Au,
    0x6EDF0FF3u, 0x4C1D45A4u, 0x11DB0E27u, 0x33194470u, 0x545F9A89u, 0x769DD0DEu,
    0x491FD034u, 0x6BDD9A63u, 0x0C9B449Au, 0x2E590ECDu, 0x64DA24D3u, 0x46186E84u,
    0x215EB07Du, 0x039CFA2Au, 0x3C1EFAC0u, 0x1EDCB097u, 0x799A6E6Eu, 0x5B582439u,
    0x069E6FBAu, 0x245C25EDu, 0x431AFB14u, 0x61D8B143u, 0x5E5AB1A9u, 0x7C98FBFEu,
    0x1BDE2507u, 0x391C6F50u, 0x69E6FBA7u, 0x4B24B1F0u, 0x2C626F09u, 0x0EA0255Eu,
    0x312225B4u, 0x13E06FE3u, 0x74A6B11Au, 0x5664FB4Du, 0x0BA2B0CEu, 0x2960FA99u,
    0x4E262460u, 0x6CE46E37u, 0x53666EDDu, 0x71A4248Au, 0x16E2FA73u, 0x3420B024u,
    0x7EA39A3Au, 0x5C61D06Du, 0x3B270E94u, 0x19E544C3u, 0x26674429u, 0x04A50E7Eu,
    0x63E3D087u, 0x41219AD0u, 0x1CE7D153u, 0x3E259B04u, 0x596345FDu, 0x7BA10FAAu,
    0x44230F40u, 0x66E14517u, 0x01A79BEEu, 0x2365D1B9u, 0x476C389Du, 0x65AE72CAu,
    0x02E8AC33u, 0x202AE664u, 0x1FA8E68Eu, 0x3D6AACD9u, 0x5A2C7220u, 0x78EE3877u,
    0x252873F4u, 0x07EA39A3u, 0x60ACE75Au, 0x426EAD0Du, 0x7DECADE7u, 0x5F2EE7B0u,
    0x38683949u, 0x1AAA731Eu, 0x50295900u, 0x72EB1357u, 0x15ADCDAEu, 0x376F87F9u,
    0x08ED8713u, 0x2A2FCD44u, 0x4D6913BDu, 0x6FAB59EAu, 0x326D1269u, 0x10AF583Eu,
    0x77E986C7u, 0x552BCC90u, 0x6AA9CC7Au, 0x486B862Du, 0x2F2D58D4u, 0x0DEF1283u,
    0x34F37DD3u, 0x16313784u, 0x7177E97Du, 0x53B5A32Au, 0x6C37A3C0u, 0x4EF5E997u,
    0x29B3376Eu, 0x0B717D39u, 0x56B736BAu, 0x74757CEDu, 0x1333A214u, 0x31F1E843u,
    0x0E73E8A9u, 0x2CB1A2FEu, 0x4BF77C07u, 0x69353650u, 0x23B61C4Eu, 0x01745619u,
    0x663288E0u, 0x44F0C2B7u, 0x7B72C25Du, 0x59B0880Au, 0x3EF656F3u, 0x1C341CA4u,
    0x41F25727u, 0x63301D70u, 0x0476C389u, 0x26B489DEu, 0x19368934u, 0x3BF4C363u,
    0x5CB21D9Au, 0x7E7057CDu, 0x1A79BEE9u, 0x38BBF4BEu, 0x5FFD2A47u, 0x7D3F6010u,
    0x42BD60FAu, 0x607F2AADu, 0x0739F454u, 0x25FBBE03u, 0x783DF580u, 0x5AFFBFD7u,
    0x3DB9612Eu, 0x1F7B2B79u, 0x20F92B93u, 0x023B61C4u, 0x657DBF3Du, 0x47BFF56Au,
    0x0D3CDF74u, 0x2FFE9523u, 0x48B84BDAu, 0x6A7A018Du, 0x55F80167u, 0x773A4B30u,
    0x107C95C9u, 0x32BEDF9Eu, 0x6F78941Du, 0x4DBADE4Au, 0x2AFC00B3u, 0x083E4AE4u,
    0x37BC4A0Eu, 0x157E0059u, 0x7238DEA0u, 0x50FA94F7u,
};
inline uint32_t crcNodeTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kNodeTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::script
