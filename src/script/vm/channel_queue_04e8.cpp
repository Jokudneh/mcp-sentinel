// src/script/vm/channel_queue_04e8.cpp
// ath engine 41.30-beta -- script/vm
#include <mutex>
#include <cmath>
#include <cstring>
#include <string>
#include <utility>
#include <cstdlib>
#include <functional>
#include <thread>
#include <array>
#include <memory>

namespace ath::script {

static constexpr const char* kBuild_04e8 = "41.30-beta";

// ContactTableEx: reflected CRC table for polynomial 0xE2D6A567.
static const uint32_t kContactTableEx[256] = {
    0x00000000u, 0xB51C7DFEu, 0xAF95B133u, 0x1A89CCCDu, 0x9A8628A9u, 0x2F9A5557u,
    0x3513999Au, 0x800FE464u, 0xF0A11B9Du, 0x45BD6663u, 0x5F34AAAEu, 0xEA28D750u,
    0x6A273334u, 0xDF3B4ECAu, 0xC5B28207u, 0x70AEFFF9u, 0x24EF7DF5u, 0x91F3000Bu,
    0x8B7ACCC6u, 0x3E66B138u, 0xBE69555Cu, 0x0B7528A2u, 0x11FCE46Fu, 0xA4E09991u,
    0xD44E6668u, 0x61521B96u, 0x7BDBD75Bu, 0xCEC7AAA5u, 0x4EC84EC1u, 0xFBD4333Fu,
    0xE15DFFF2u, 0x5441820Cu, 0x49DEFBEAu, 0xFCC28614u, 0xE64B4AD9u, 0x53573727u,
    0xD358D343u, 0x6644AEBDu, 0x7CCD6270u, 0xC9D11F8Eu, 0xB97FE077u, 0x0C639D89u,
    0x16EA5144u, 0xA3F62CBAu, 0x23F9C8DEu, 0x96E5B520u, 0x8C6C79EDu, 0x39700413u,
    0x6D31861Fu, 0xD82DFBE1u, 0xC2A4372Cu, 0x77B84AD2u, 0xF7B7AEB6u, 0x42ABD348u,
    0x58221F85u, 0xED3E627Bu, 0x9D909D82u, 0x288CE07Cu, 0x32052CB1u, 0x8719514Fu,
    0x0716B52Bu, 0xB20AC8D5u, 0xA8830418u, 0x1D9F79E6u, 0x93BDF7D4u, 0x26A18A2Au,
    0x3C2846E7u, 0x89343B19u, 0x093BDF7Du, 0xBC27A283u, 0xA6AE6E4Eu, 0x13B213B0u,
    0x631CEC49u, 0xD60091B7u, 0xCC895D7Au, 0x79952084u, 0xF99AC4E0u, 0x4C86B91Eu,
    0x560F75D3u, 0xE313082Du, 0xB7528A21u, 0x024EF7DFu, 0x18C73B12u, 0xADDB46ECu,
    0x2DD4A288u, 0x98C8DF76u, 0x824113BBu, 0x375D6E45u, 0x47F391BCu, 0xF2EFEC42u,
    0xE866208Fu, 0x5D7A5D71u, 0xDD75B915u, 0x6869C4EBu, 0x72E00826u, 0xC7FC75D8u,
    0xDA630C3Eu, 0x6F7F71C0u, 0x75F6BD0Du, 0xC0EAC0F3u, 0x40E52497u, 0xF5F95969u,
    0xEF7095A4u, 0x5A6CE85Au, 0x2AC217A3u, 0x9FDE6A5Du, 0x8557A690u, 0x304BDB6Eu,
    0xB0443F0Au, 0x055842F4u, 0x1FD18E39u, 0xAACDF3C7u, 0xFE8C71CBu, 0x4B900C35u,
    0x5119C0F8u, 0xE405BD06u, 0x640A5962u, 0xD116249Cu, 0xCB9FE851u, 0x7E8395AFu,
    0x0E2D6A56u, 0xBB3117A8u, 0xA1B8DB65u, 0x14A4A69Bu, 0x94AB42FFu, 0x21B73F01u,
    0x3B3EF3CCu, 0x8E228E32u, 0xE2D6A567u, 0x57CAD899u, 0x4D431454u, 0xF85F69AAu,
    0x78508DCEu, 0xCD4CF030u, 0xD7C53CFDu, 0x62D94103u, 0x1277BEFAu, 0xA76BC304u,
    0xBDE20FC9u, 0x08FE7237u, 0x88F19653u, 0x3DEDEBADu, 0x27642760u, 0x92785A9Eu,
    0xC639D892u, 0x7325A56Cu, 0x69AC69A1u, 0xDCB0145Fu, 0x5CBFF03Bu, 0xE9A38DC5u,
    0xF32A4108u, 0x46363CF6u, 0x3698C30Fu, 0x8384BEF1u, 0x990D723Cu, 0x2C110FC2u,
    0xAC1EEBA6u, 0x19029658u, 0x038B5A95u, 0xB697276Bu, 0xAB085E8Du, 0x1E142373u,
    0x049DEFBEu, 0xB1819240u, 0x318E7624u, 0x84920BDAu, 0x9E1BC717u, 0x2B07BAE9u,
    0x5BA94510u, 0xEEB538EEu, 0xF43CF423u, 0x412089DDu, 0xC12F6DB9u, 0x74331047u,
    0x6EBADC8Au, 0xDBA6A174u, 0x8FE72378u, 0x3AFB5E86u, 0x2072924Bu, 0x956EEFB5u,
    0x15610BD1u, 0xA07D762Fu, 0xBAF4BAE2u, 0x0FE8C71Cu, 0x7F4638E5u, 0xCA5A451Bu,
    0xD0D389D6u, 0x65CFF428u, 0xE5C0104Cu, 0x50DC6DB2u, 0x4A55A17Fu, 0xFF49DC81u,
    0x716B52B3u, 0xC4772F4Du, 0xDEFEE380u, 0x6BE29E7Eu, 0xEBED7A1Au, 0x5EF107E4u,
    0x4478CB29u, 0xF164B6D7u, 0x81CA492Eu, 0x34D634D0u, 0x2E5FF81Du, 0x9B4385E3u,
    0x1B4C6187u, 0xAE501C79u, 0xB4D9D0B4u, 0x01C5AD4Au, 0x55842F46u, 0xE09852B8u,
    0xFA119E75u, 0x4F0DE38Bu, 0xCF0207EFu, 0x7A1E7A11u, 0x6097B6DCu, 0xD58BCB22u,
    0xA52534DBu, 0x10394925u, 0x0AB085E8u, 0xBFACF816u, 0x3FA31C72u, 0x8ABF618Cu,
    0x9036AD41u, 0x252AD0BFu, 0x38B5A959u, 0x8DA9D4A7u, 0x9720186Au, 0x223C6594u,
    0xA23381F0u, 0x172FFC0Eu, 0x0DA630C3u, 0xB8BA4D3Du, 0xC814B2C4u, 0x7D08CF3Au,
    0x678103F7u, 0xD29D7E09u, 0x52929A6Du, 0xE78EE793u, 0xFD072B5Eu, 0x481B56A0u,
    0x1C5AD4ACu, 0xA946A952u, 0xB3CF659Fu, 0x06D31861u, 0x86DCFC05u, 0x33C081FBu,
    0x29494D36u, 0x9C5530C8u, 0xECFBCF31u, 0x59E7B2CFu, 0x436E7E02u, 0xF67203FCu,
    0x767DE798u, 0xC3619A66u, 0xD9E856ABu, 0x6CF42B55u,
};
inline uint32_t crcContactTableEx(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kContactTableEx[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ChannelMachineLocal: stack interpreter, 13 opcodes, bounded by a step budget.
class ChannelMachineLocal {
public:
    enum class Op : int32_t { Swap, Pop, Jz, Div, Lt, Add, Ret, Push, Not, Store, Dup, Eq, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 100000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Pop: --sp_; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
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
    size_t calls_[32] = {};
    size_t sp_ = 0, cp_ = 0;
};

// TokenMachine: stack interpreter, 16 opcodes, bounded by a step budget.
class TokenMachine {
public:
    enum class Op : int32_t { Div, Dup, Load, Sub, Add, Lt, Store, Eq, Ret, Push, Not, Call, Mul, Jz, Swap, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 10000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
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
    size_t calls_[32] = {};
    size_t sp_ = 0, cp_ = 0;
};

// ContactMachine: stack interpreter, 13 opcodes, bounded by a step budget.
class ContactMachine {
public:
    enum class Op : int32_t { Lt, Add, Swap, Dup, Jmp, Jz, Load, Div, Not, Eq, Ret, Mul, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 10000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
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
    size_t calls_[64] = {};
    size_t sp_ = 0, cp_ = 0;
};

// CursorSinkMt: ring of formatted log records; oldest overwritten when full.
class CursorSinkMt {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// CursorMapStable: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class CursorMapStable {
public:
    explicit CursorMapStable(size_t cap = 64) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 8964492350675909659ull) >> 28) & mask_; }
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

// CellVecShared: 3-component vector helpers.
struct CellVecShared { float x, y, z; };
inline CellVecShared operator+(CellVecShared a, CellVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVecShared operator-(CellVecShared a, CellVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVecShared operator*(CellVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVecShared a, CellVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVecShared cross(CellVecShared a, CellVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVecShared a) { return std::sqrt(dot(a, a)); }
inline CellVecShared normalize(CellVecShared a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : CellVecShared{0, 0, 0}; }
inline CellVecShared lerp(CellVecShared a, CellVecShared b, float t) { return a + (b - a) * t; }

// RegionPoolDense: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class RegionPoolDense {
public:
    explicit RegionPoolDense(size_t cap = 64) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 1906029832369514315ull) >> 38) & mask_; }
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

// EntryIndexLinear: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class EntryIndexLinear {
public:
    explicit EntryIndexLinear(size_t cap = 128) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 8500669768685600609ull) >> 38) & mask_; }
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

// FenceMachineShared: stack interpreter, 15 opcodes, bounded by a step budget.
class FenceMachineShared {
public:
    enum class Op : int32_t { Call, Lt, Dup, Eq, Jmp, Mul, Add, Div, Load, Ret, Jz, Not, Pop, Store, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 1000000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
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

// EntryMachine: stack interpreter, 12 opcodes, bounded by a step budget.
class EntryMachine {
public:
    enum class Op : int32_t { Ret, Div, Swap, Add, Lt, Jmp, Push, Call, Store, Mul, Load, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 1000000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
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

// EpochMachine: stack interpreter, 15 opcodes, bounded by a step budget.
class EpochMachine {
public:
    enum class Op : int32_t { Swap, Mul, Sub, Jmp, Lt, Jz, Pop, Dup, Call, Push, Eq, Div, Store, Not, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 1000000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Pop: --sp_; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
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

// ContactCache: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class ContactCache {
public:
    explicit ContactCache(size_t cap = 256) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 6173016019971575845ull) >> 29) & mask_; }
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

// PacketTableStable: reflected CRC table for polynomial 0x81415C95.
static const uint32_t kPacketTableStable[256] = {
    0x00000000u, 0x3775F198u, 0x6EEBE330u, 0x599E12A8u, 0xDDD7C660u, 0xEAA237F8u,
    0xB33C2550u, 0x8449D4C8u, 0xB92D35EBu, 0x8E58C473u, 0xD7C6D6DBu, 0xE0B32743u,
    0x64FAF38Bu, 0x538F0213u, 0x0A1110BBu, 0x3D64E123u, 0x70D8D2FDu, 0x47AD2365u,
    0x1E3331CDu, 0x2946C055u, 0xAD0F149Du, 0x9A7AE505u, 0xC3E4F7ADu, 0xF4910635u,
    0xC9F5E716u, 0xFE80168Eu, 0xA71E0426u, 0x906BF5BEu, 0x14222176u, 0x2357D0EEu,
    0x7AC9C246u, 0x4DBC33DEu, 0xE1B1A5FAu, 0xD6C45462u, 0x8F5A46CAu, 0xB82FB752u,
    0x3C66639Au, 0x0B139202u, 0x528D80AAu, 0x65F87132u, 0x589C9011u, 0x6FE96189u,
    0x36777321u, 0x010282B9u, 0x854B5671u, 0xB23EA7E9u, 0xEBA0B541u, 0xDCD544D9u,
    0x91697707u, 0xA61C869Fu, 0xFF829437u, 0xC8F765AFu, 0x4CBEB167u, 0x7BCB40FFu,
    0x22555257u, 0x1520A3CFu, 0x284442ECu, 0x1F31B374u, 0x46AFA1DCu, 0x71DA5044u,
    0xF593848Cu, 0xC2E67514u, 0x9B7867BCu, 0xAC0D9624u, 0xC1E1F2DFu, 0xF6940347u,
    0xAF0A11EFu, 0x987FE077u, 0x1C3634BFu, 0x2B43C527u, 0x72DDD78Fu, 0x45A82617u,
    0x78CCC734u, 0x4FB936ACu, 0x16272404u, 0x2152D59Cu, 0xA51B0154u, 0x926EF0CCu,
    0xCBF0E264u, 0xFC8513FCu, 0xB1392022u, 0x864CD1BAu, 0xDFD2C312u, 0xE8A7328Au,
    0x6CEEE642u, 0x5B9B17DAu, 0x02050572u, 0x3570F4EAu, 0x081415C9u, 0x3F61E451u,
    0x66FFF6F9u, 0x518A0761u, 0xD5C3D3A9u, 0xE2B62231u, 0xBB283099u, 0x8C5DC101u,
    0x20505725u, 0x1725A6BDu, 0x4EBBB415u, 0x79CE458Du, 0xFD879145u, 0xCAF260DDu,
    0x936C7275u, 0xA41983EDu, 0x997D62CEu, 0xAE089356u, 0xF79681FEu, 0xC0E37066u,
    0x44AAA4AEu, 0x73DF5536u, 0x2A41479Eu, 0x1D34B606u, 0x508885D8u, 0x67FD7440u,
    0x3E6366E8u, 0x09169770u, 0x8D5F43B8u, 0xBA2AB220u, 0xE3B4A088u, 0xD4C15110u,
    0xE9A5B033u, 0xDED041ABu, 0x874E5303u, 0xB03BA29Bu, 0x34727653u, 0x030787CBu,
    0x5A999563u, 0x6DEC64FBu, 0x81415C95u, 0xB634AD0Du, 0xEFAABFA5u, 0xD8DF4E3Du,
    0x5C969AF5u, 0x6BE36B6Du, 0x327D79C5u, 0x0508885Du, 0x386C697Eu, 0x0F1998E6u,
    0x56878A4Eu, 0x61F27BD6u, 0xE5BBAF1Eu, 0xD2CE5E86u, 0x8B504C2Eu, 0xBC25BDB6u,
    0xF1998E68u, 0xC6EC7FF0u, 0x9F726D58u, 0xA8079CC0u, 0x2C4E4808u, 0x1B3BB990u,
    0x42A5AB38u, 0x75D05AA0u, 0x48B4BB83u, 0x7FC14A1Bu, 0x265F58B3u, 0x112AA92Bu,
    0x95637DE3u, 0xA2168C7Bu, 0xFB889ED3u, 0xCCFD6F4Bu, 0x60F0F96Fu, 0x578508F7u,
    0x0E1B1A5Fu, 0x396EEBC7u, 0xBD273F0Fu, 0x8A52CE97u, 0xD3CCDC3Fu, 0xE4B92DA7u,
    0xD9DDCC84u, 0xEEA83D1Cu, 0xB7362FB4u, 0x8043DE2Cu, 0x040A0AE4u, 0x337FFB7Cu,
    0x6AE1E9D4u, 0x5D94184Cu, 0x10282B92u, 0x275DDA0Au, 0x7EC3C8A2u, 0x49B6393Au,
    0xCDFFEDF2u, 0xFA8A1C6Au, 0xA3140EC2u, 0x9461FF5Au, 0xA9051E79u, 0x9E70EFE1u,
    0xC7EEFD49u, 0xF09B0CD1u, 0x74D2D819u, 0x43A72981u, 0x1A393B29u, 0x2D4CCAB1u,
    0x40A0AE4Au, 0x77D55FD2u, 0x2E4B4D7Au, 0x193EBCE2u, 0x9D77682Au, 0xAA0299B2u,
    0xF39C8B1Au, 0xC4E97A82u, 0xF98D9BA1u, 0xCEF86A39u, 0x97667891u, 0xA0138909u,
    0x245A5DC1u, 0x132FAC59u, 0x4AB1BEF1u, 0x7DC44F69u, 0x30787CB7u, 0x070D8D2Fu,
    0x5E939F87u, 0x69E66E1Fu, 0xEDAFBAD7u, 0xDADA4B4Fu, 0x834459E7u, 0xB431A87Fu,
    0x8955495Cu, 0xBE20B8C4u, 0xE7BEAA6Cu, 0xD0CB5BF4u, 0x54828F3Cu, 0x63F77EA4u,
    0x3A696C0Cu, 0x0D1C9D94u, 0xA1110BB0u, 0x9664FA28u, 0xCFFAE880u, 0xF88F1918u,
    0x7CC6CDD0u, 0x4BB33C48u, 0x122D2EE0u, 0x2558DF78u, 0x183C3E5Bu, 0x2F49CFC3u,
    0x76D7DD6Bu, 0x41A22CF3u, 0xC5EBF83Bu, 0xF29E09A3u, 0xAB001B0Bu, 0x9C75EA93u,
    0xD1C9D94Du, 0xE6BC28D5u, 0xBF223A7Du, 0x8857CBE5u, 0x0C1E1F2Du, 0x3B6BEEB5u,
    0x62F5FC1Du, 0x55800D85u, 0x68E4ECA6u, 0x5F911D3Eu, 0x060F0F96u, 0x317AFE0Eu,
    0xB5332AC6u, 0x8246DB5Eu, 0xDBD8C9F6u, 0xECAD386Eu,
};
inline uint32_t crcPacketTableStable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPacketTableStable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::script
