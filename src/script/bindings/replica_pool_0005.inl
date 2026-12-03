// src/script/bindings/replica_pool_0005.inl
// ath engine 41.30-beta -- script/bindings
#include <algorithm>
#include <cmath>
#include <vector>
#include <cstddef>
#include <array>
#include <condition_variable>
#include <cstdint>
#include <functional>
#include "ath/render/bone_reader_0965.h"
#include "ath/render/region_list_0fba.h"

namespace ath::script {

static constexpr const char* kBuild_0005 = "41.30-beta";

// ContactCodecFast: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class ContactCodecFast {
public:
    explicit ContactCodecFast(size_t cap = 256) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 977257033350479737ull) >> 33) & mask_; }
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

// GlyphSink: ring of formatted log records; oldest overwritten when full.
class GlyphSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ProbeMachineStable: stack interpreter, 12 opcodes, bounded by a step budget.
class ProbeMachineStable {
public:
    enum class Op : int32_t { Pop, Eq, Ret, Sub, Load, Add, Div, Lt, Dup, Push, Jz, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 1000000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Pop: --sp_; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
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
    size_t calls_[64] = {};
    size_t sp_ = 0, cp_ = 0;
};

// IslandMachinePacked: stack interpreter, 12 opcodes, bounded by a step budget.
class IslandMachinePacked {
public:
    enum class Op : int32_t { Store, Not, Mul, Add, Load, Eq, Call, Div, Pop, Jz, Ret, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 1000000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Pop: --sp_; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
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

// SocketTable: reflected CRC table for polynomial 0xFCF28C01.
static const uint32_t kSocketTable[256] = {
    0x00000000u, 0xA80BAB09u, 0xA9F24E11u, 0x01F9E518u, 0xAA018421u, 0x020A2F28u,
    0x03F3CA30u, 0xABF86139u, 0xADE61041u, 0x05EDBB48u, 0x04145E50u, 0xAC1FF559u,
    0x07E79460u, 0xAFEC3F69u, 0xAE15DA71u, 0x061E7178u, 0xA2293881u, 0x0A229388u,
    0x0BDB7690u, 0xA3D0DD99u, 0x0828BCA0u, 0xA02317A9u, 0xA1DAF2B1u, 0x09D159B8u,
    0x0FCF28C0u, 0xA7C483C9u, 0xA63D66D1u, 0x0E36CDD8u, 0xA5CEACE1u, 0x0DC507E8u,
    0x0C3CE2F0u, 0xA43749F9u, 0xBDB76901u, 0x15BCC208u, 0x14452710u, 0xBC4E8C19u,
    0x17B6ED20u, 0xBFBD4629u, 0xBE44A331u, 0x164F0838u, 0x10517940u, 0xB85AD249u,
    0xB9A33751u, 0x11A89C58u, 0xBA50FD61u, 0x125B5668u, 0x13A2B370u, 0xBBA91879u,
    0x1F9E5180u, 0xB795FA89u, 0xB66C1F91u, 0x1E67B498u, 0xB59FD5A1u, 0x1D947EA8u,
    0x1C6D9BB0u, 0xB46630B9u, 0xB27841C1u, 0x1A73EAC8u, 0x1B8A0FD0u, 0xB381A4D9u,
    0x1879C5E0u, 0xB0726EE9u, 0xB18B8BF1u, 0x198020F8u, 0x828BCA01u, 0x2A806108u,
    0x2B798410u, 0x83722F19u, 0x288A4E20u, 0x8081E529u, 0x81780031u, 0x2973AB38u,
    0x2F6DDA40u, 0x87667149u, 0x869F9451u, 0x2E943F58u, 0x856C5E61u, 0x2D67F568u,
    0x2C9E1070u, 0x8495BB79u, 0x20A2F280u, 0x88A95989u, 0x8950BC91u, 0x215B1798u,
    0x8AA376A1u, 0x22A8DDA8u, 0x235138B0u, 0x8B5A93B9u, 0x8D44E2C1u, 0x254F49C8u,
    0x24B6ACD0u, 0x8CBD07D9u, 0x274566E0u, 0x8F4ECDE9u, 0x8EB728F1u, 0x26BC83F8u,
    0x3F3CA300u, 0x97370809u, 0x96CEED11u, 0x3EC54618u, 0x953D2721u, 0x3D368C28u,
    0x3CCF6930u, 0x94C4C239u, 0x92DAB341u, 0x3AD11848u, 0x3B28FD50u, 0x93235659u,
    0x38DB3760u, 0x90D09C69u, 0x91297971u, 0x3922D278u, 0x9D159B81u, 0x351E3088u,
    0x34E7D590u, 0x9CEC7E99u, 0x37141FA0u, 0x9F1FB4A9u, 0x9EE651B1u, 0x36EDFAB8u,
    0x30F38BC0u, 0x98F820C9u, 0x9901C5D1u, 0x310A6ED8u, 0x9AF20FE1u, 0x32F9A4E8u,
    0x330041F0u, 0x9B0BEAF9u, 0xFCF28C01u, 0x54F92708u, 0x5500C210u, 0xFD0B6919u,
    0x56F30820u, 0xFEF8A329u, 0xFF014631u, 0x570AED38u, 0x51149C40u, 0xF91F3749u,
    0xF8E6D251u, 0x50ED7958u, 0xFB151861u, 0x531EB368u, 0x52E75670u, 0xFAECFD79u,
    0x5EDBB480u, 0xF6D01F89u, 0xF729FA91u, 0x5F225198u, 0xF4DA30A1u, 0x5CD19BA8u,
    0x5D287EB0u, 0xF523D5B9u, 0xF33DA4C1u, 0x5B360FC8u, 0x5ACFEAD0u, 0xF2C441D9u,
    0x593C20E0u, 0xF1378BE9u, 0xF0CE6EF1u, 0x58C5C5F8u, 0x4145E500u, 0xE94E4E09u,
    0xE8B7AB11u, 0x40BC0018u, 0xEB446121u, 0x434FCA28u, 0x42B62F30u, 0xEABD8439u,
    0xECA3F541u, 0x44A85E48u, 0x4551BB50u, 0xED5A1059u, 0x46A27160u, 0xEEA9DA69u,
    0xEF503F71u, 0x475B9478u, 0xE36CDD81u, 0x4B677688u, 0x4A9E9390u, 0xE2953899u,
    0x496D59A0u, 0xE166F2A9u, 0xE09F17B1u, 0x4894BCB8u, 0x4E8ACDC0u, 0xE68166C9u,
    0xE77883D1u, 0x4F7328D8u, 0xE48B49E1u, 0x4C80E2E8u, 0x4D7907F0u, 0xE572ACF9u,
    0x7E794600u, 0xD672ED09u, 0xD78B0811u, 0x7F80A318u, 0xD478C221u, 0x7C736928u,
    0x7D8A8C30u, 0xD5812739u, 0xD39F5641u, 0x7B94FD48u, 0x7A6D1850u, 0xD266B359u,
    0x799ED260u, 0xD1957969u, 0xD06C9C71u, 0x78673778u, 0xDC507E81u, 0x745BD588u,
    0x75A23090u, 0xDDA99B99u, 0x7651FAA0u, 0xDE5A51A9u, 0xDFA3B4B1u, 0x77A81FB8u,
    0x71B66EC0u, 0xD9BDC5C9u, 0xD84420D1u, 0x704F8BD8u, 0xDBB7EAE1u, 0x73BC41E8u,
    0x7245A4F0u, 0xDA4E0FF9u, 0xC3CE2F01u, 0x6BC58408u, 0x6A3C6110u, 0xC237CA19u,
    0x69CFAB20u, 0xC1C40029u, 0xC03DE531u, 0x68364E38u, 0x6E283F40u, 0xC6239449u,
    0xC7DA7151u, 0x6FD1DA58u, 0xC429BB61u, 0x6C221068u, 0x6DDBF570u, 0xC5D05E79u,
    0x61E71780u, 0xC9ECBC89u, 0xC8155991u, 0x601EF298u, 0xCBE693A1u, 0x63ED38A8u,
    0x6214DDB0u, 0xCA1F76B9u, 0xCC0107C1u, 0x640AACC8u, 0x65F349D0u, 0xCDF8E2D9u,
    0x660083E0u, 0xCE0B28E9u, 0xCFF2CDF1u, 0x67F966F8u,
};
inline uint32_t crcSocketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSocketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// BoneCache: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class BoneCache {
public:
    explicit BoneCache(size_t cap = 128) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 1311430720422237097ull) >> 40) & mask_; }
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

// RegionSinkShared: ring of formatted log records; oldest overwritten when full.
class RegionSinkShared {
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

// RegionCache: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class RegionCache {
public:
    explicit RegionCache(size_t cap = 64) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 6896669385196992811ull) >> 35) & mask_; }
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

// EntryMachineLite: stack interpreter, 12 opcodes, bounded by a step budget.
class EntryMachineLite {
public:
    enum class Op : int32_t { Lt, Mul, Dup, Store, Jz, Push, Load, Add, Swap, Jmp, Sub, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 1000000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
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

// IslandWindowMt: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class IslandWindowMt {
public:
    explicit IslandWindowMt(size_t cap = 128) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 3954062487374563887ull) >> 35) & mask_; }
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
