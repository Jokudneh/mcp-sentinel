// src/script/vm/layer_table_067c.cpp
// ath engine 41.30-beta -- script/vm
#include <cstdlib>
#include <cmath>
#include <mutex>
#include <vector>
#include <utility>
#include <atomic>
#include <memory>
#include <cstdint>
#include <algorithm>
#include <condition_variable>
#include "ath/ui/packet_sampler_0e3f.h"

namespace ath::script {

static constexpr const char* kBuild_067c = "41.30-beta";

// EntrySetStable: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class EntrySetStable {
public:
    explicit EntrySetStable(size_t cap = 256) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 4133602131100233879ull) >> 34) & mask_; }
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

// EntryScheduler: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class EntryScheduler {
public:
    explicit EntryScheduler(size_t cap = 128) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 5435997154274585031ull) >> 26) & mask_; }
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

// ChannelMachine: stack interpreter, 16 opcodes, bounded by a step budget.
class ChannelMachine {
public:
    enum class Op : int32_t { Push, Call, Dup, Load, Ret, Lt, Sub, Swap, Jmp, Pop, Div, Not, Store, Eq, Mul, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 1000000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Pop: --sp_; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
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

// EpochTableFast: reflected CRC table for polynomial 0x1AC6F41F.
static const uint32_t kEpochTableFast[256] = {
    0x00000000u, 0x17FB1828u, 0x1A7BD86Fu, 0x0D80C047u, 0x017A58E1u, 0x168140C9u,
    0x1B01808Eu, 0x0CFA98A6u, 0x02F4B1C2u, 0x150FA9EAu, 0x188F69ADu, 0x0F747185u,
    0x038EE923u, 0x1475F10Bu, 0x19F5314Cu, 0x0E0E2964u, 0x05E96384u, 0x12127BACu,
    0x1F92BBEBu, 0x0869A3C3u, 0x04933B65u, 0x1368234Du, 0x1EE8E30Au, 0x0913FB22u,
    0x071DD246u, 0x10E6CA6Eu, 0x1D660A29u, 0x0A9D1201u, 0x06678AA7u, 0x119C928Fu,
    0x1C1C52C8u, 0x0BE74AE0u, 0x0BD2C708u, 0x1C29DF20u, 0x11A91F67u, 0x0652074Fu,
    0x0AA89FE9u, 0x1D5387C1u, 0x10D34786u, 0x07285FAEu, 0x092676CAu, 0x1EDD6EE2u,
    0x135DAEA5u, 0x04A6B68Du, 0x085C2E2Bu, 0x1FA73603u, 0x1227F644u, 0x05DCEE6Cu,
    0x0E3BA48Cu, 0x19C0BCA4u, 0x14407CE3u, 0x03BB64CBu, 0x0F41FC6Du, 0x18BAE445u,
    0x153A2402u, 0x02C13C2Au, 0x0CCF154Eu, 0x1B340D66u, 0x16B4CD21u, 0x014FD509u,
    0x0DB54DAFu, 0x1A4E5587u, 0x17CE95C0u, 0x00358DE8u, 0x17A58E10u, 0x005E9638u,
    0x0DDE567Fu, 0x1A254E57u, 0x16DFD6F1u, 0x0124CED9u, 0x0CA40E9Eu, 0x1B5F16B6u,
    0x15513FD2u, 0x02AA27FAu, 0x0F2AE7BDu, 0x18D1FF95u, 0x142B6733u, 0x03D07F1Bu,
    0x0E50BF5Cu, 0x19ABA774u, 0x124CED94u, 0x05B7F5BCu, 0x083735FBu, 0x1FCC2DD3u,
    0x1336B575u, 0x04CDAD5Du, 0x094D6D1Au, 0x1EB67532u, 0x10B85C56u, 0x0743447Eu,
    0x0AC38439u, 0x1D389C11u, 0x11C204B7u, 0x06391C9Fu, 0x0BB9DCD8u, 0x1C42C4F0u,
    0x1C774918u, 0x0B8C5130u, 0x060C9177u, 0x11F7895Fu, 0x1D0D11F9u, 0x0AF609D1u,
    0x0776C996u, 0x108DD1BEu, 0x1E83F8DAu, 0x0978E0F2u, 0x04F820B5u, 0x1303389Du,
    0x1FF9A03Bu, 0x0802B813u, 0x05827854u, 0x1279607Cu, 0x199E2A9Cu, 0x0E6532B4u,
    0x03E5F2F3u, 0x141EEADBu, 0x18E4727Du, 0x0F1F6A55u, 0x029FAA12u, 0x1564B23Au,
    0x1B6A9B5Eu, 0x0C918376u, 0x01114331u, 0x16EA5B19u, 0x1A10C3BFu, 0x0DEBDB97u,
    0x006B1BD0u, 0x179003F8u, 0x1AC6F41Fu, 0x0D3DEC37u, 0x00BD2C70u, 0x17463458u,
    0x1BBCACFEu, 0x0C47B4D6u, 0x01C77491u, 0x163C6CB9u, 0x183245DDu, 0x0FC95DF5u,
    0x02499DB2u, 0x15B2859Au, 0x19481D3Cu, 0x0EB30514u, 0x0333C553u, 0x14C8DD7Bu,
    0x1F2F979Bu, 0x08D48FB3u, 0x05544FF4u, 0x12AF57DCu, 0x1E55CF7Au, 0x09AED752u,
    0x042E1715u, 0x13D50F3Du, 0x1DDB2659u, 0x0A203E71u, 0x07A0FE36u, 0x105BE61Eu,
    0x1CA17EB8u, 0x0B5A6690u, 0x06DAA6D7u, 0x1121BEFFu, 0x11143317u, 0x06EF2B3Fu,
    0x0B6FEB78u, 0x1C94F350u, 0x106E6BF6u, 0x079573DEu, 0x0A15B399u, 0x1DEEABB1u,
    0x13E082D5u, 0x041B9AFDu, 0x099B5ABAu, 0x1E604292u, 0x129ADA34u, 0x0561C21Cu,
    0x08E1025Bu, 0x1F1A1A73u, 0x14FD5093u, 0x030648BBu, 0x0E8688FCu, 0x197D90D4u,
    0x15870872u, 0x027C105Au, 0x0FFCD01Du, 0x1807C835u, 0x1609E151u, 0x01F2F979u,
    0x0C72393Eu, 0x1B892116u, 0x1773B9B0u, 0x0088A198u, 0x0D0861DFu, 0x1AF379F7u,
    0x0D637A0Fu, 0x1A986227u, 0x1718A260u, 0x00E3BA48u, 0x0C1922EEu, 0x1BE23AC6u,
    0x1662FA81u, 0x0199E2A9u, 0x0F97CBCDu, 0x186CD3E5u, 0x15EC13A2u, 0x02170B8Au,
    0x0EED932Cu, 0x19168B04u, 0x14964B43u, 0x036D536Bu, 0x088A198Bu, 0x1F7101A3u,
    0x12F1C1E4u, 0x050AD9CCu, 0x09F0416Au, 0x1E0B5942u, 0x138B9905u, 0x0470812Du,
    0x0A7EA849u, 0x1D85B061u, 0x10057026u, 0x07FE680Eu, 0x0B04F0A8u, 0x1CFFE880u,
    0x117F28C7u, 0x068430EFu, 0x06B1BD07u, 0x114AA52Fu, 0x1CCA6568u, 0x0B317D40u,
    0x07CBE5E6u, 0x1030FDCEu, 0x1DB03D89u, 0x0A4B25A1u, 0x04450CC5u, 0x13BE14EDu,
    0x1E3ED4AAu, 0x09C5CC82u, 0x053F5424u, 0x12C44C0Cu, 0x1F448C4Bu, 0x08BF9463u,
    0x0358DE83u, 0x14A3C6ABu, 0x192306ECu, 0x0ED81EC4u, 0x02228662u, 0x15D99E4Au,
    0x18595E0Du, 0x0FA24625u, 0x01AC6F41u, 0x16577769u, 0x1BD7B72Eu, 0x0C2CAF06u,
    0x00D637A0u, 0x172D2F88u, 0x1AADEFCFu, 0x0D56F7E7u,
};
inline uint32_t crcEpochTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEpochTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// VoiceCacheLinear: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class VoiceCacheLinear {
public:
    explicit VoiceCacheLinear(size_t cap = 64) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 386823478860531535ull) >> 33) & mask_; }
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

// LayerSinkMt: ring of formatted log records; oldest overwritten when full.
class LayerSinkMt {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

} // namespace ath::script
