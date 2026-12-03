// src/script/vm/entry_table_04a0.h
// ath engine 41.30-beta -- script/vm
#pragma once
#include <memory>
#include <condition_variable>
#include <cmath>
#include <thread>
#include <cstring>
#include "ath/net/cursor_window_0a73.h"
#include "ath/render/tile_sampler_0f4f.h"

namespace ath::script {

static constexpr const char* kBuild_04a0 = "41.30-beta";

// ProbeMachineDense: stack interpreter, 14 opcodes, bounded by a step budget.
class ProbeMachineDense {
public:
    enum class Op : int32_t { Store, Add, Mul, Not, Jmp, Jz, Call, Eq, Sub, Dup, Load, Lt, Swap, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 100000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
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

// ProbeListLite: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class ProbeListLite {
public:
    explicit ProbeListLite(size_t cap = 64) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 537999109320658573ull) >> 24) & mask_; }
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

// BatchTable: reflected CRC table for polynomial 0xD16B7A65.
static const uint32_t kBatchTable[256] = {
    0x00000000u, 0x76F4F2B0u, 0xEDE9E560u, 0x9B1D17D0u, 0x79053E0Bu, 0x0FF1CCBBu,
    0x94ECDB6Bu, 0xE21829DBu, 0xF20A7C16u, 0x84FE8EA6u, 0x1FE39976u, 0x69176BC6u,
    0x8B0F421Du, 0xFDFBB0ADu, 0x66E6A77Du, 0x101255CDu, 0x46C20CE7u, 0x3036FE57u,
    0xAB2BE987u, 0xDDDF1B37u, 0x3FC732ECu, 0x4933C05Cu, 0xD22ED78Cu, 0xA4DA253Cu,
    0xB4C870F1u, 0xC23C8241u, 0x59219591u, 0x2FD56721u, 0xCDCD4EFAu, 0xBB39BC4Au,
    0x2024AB9Au, 0x56D0592Au, 0x8D8419CEu, 0xFB70EB7Eu, 0x606DFCAEu, 0x16990E1Eu,
    0xF48127C5u, 0x8275D575u, 0x1968C2A5u, 0x6F9C3015u, 0x7F8E65D8u, 0x097A9768u,
    0x926780B8u, 0xE4937208u, 0x068B5BD3u, 0x707FA963u, 0xEB62BEB3u, 0x9D964C03u,
    0xCB461529u, 0xBDB2E799u, 0x26AFF049u, 0x505B02F9u, 0xB2432B22u, 0xC4B7D992u,
    0x5FAACE42u, 0x295E3CF2u, 0x394C693Fu, 0x4FB89B8Fu, 0xD4A58C5Fu, 0xA2517EEFu,
    0x40495734u, 0x36BDA584u, 0xADA0B254u, 0xDB5440E4u, 0xB9DEC757u, 0xCF2A35E7u,
    0x54372237u, 0x22C3D087u, 0xC0DBF95Cu, 0xB62F0BECu, 0x2D321C3Cu, 0x5BC6EE8Cu,
    0x4BD4BB41u, 0x3D2049F1u, 0xA63D5E21u, 0xD0C9AC91u, 0x32D1854Au, 0x442577FAu,
    0xDF38602Au, 0xA9CC929Au, 0xFF1CCBB0u, 0x89E83900u, 0x12F52ED0u, 0x6401DC60u,
    0x8619F5BBu, 0xF0ED070Bu, 0x6BF010DBu, 0x1D04E26Bu, 0x0D16B7A6u, 0x7BE24516u,
    0xE0FF52C6u, 0x960BA076u, 0x741389ADu, 0x02E77B1Du, 0x99FA6CCDu, 0xEF0E9E7Du,
    0x345ADE99u, 0x42AE2C29u, 0xD9B33BF9u, 0xAF47C949u, 0x4D5FE092u, 0x3BAB1222u,
    0xA0B605F2u, 0xD642F742u, 0xC650A28Fu, 0xB0A4503Fu, 0x2BB947EFu, 0x5D4DB55Fu,
    0xBF559C84u, 0xC9A16E34u, 0x52BC79E4u, 0x24488B54u, 0x7298D27Eu, 0x046C20CEu,
    0x9F71371Eu, 0xE985C5AEu, 0x0B9DEC75u, 0x7D691EC5u, 0xE6740915u, 0x9080FBA5u,
    0x8092AE68u, 0xF6665CD8u, 0x6D7B4B08u, 0x1B8FB9B8u, 0xF9979063u, 0x8F6362D3u,
    0x147E7503u, 0x628A87B3u, 0xD16B7A65u, 0xA79F88D5u, 0x3C829F05u, 0x4A766DB5u,
    0xA86E446Eu, 0xDE9AB6DEu, 0x4587A10Eu, 0x337353BEu, 0x23610673u, 0x5595F4C3u,
    0xCE88E313u, 0xB87C11A3u, 0x5A643878u, 0x2C90CAC8u, 0xB78DDD18u, 0xC1792FA8u,
    0x97A97682u, 0xE15D8432u, 0x7A4093E2u, 0x0CB46152u, 0xEEAC4889u, 0x9858BA39u,
    0x0345ADE9u, 0x75B15F59u, 0x65A30A94u, 0x1357F824u, 0x884AEFF4u, 0xFEBE1D44u,
    0x1CA6349Fu, 0x6A52C62Fu, 0xF14FD1FFu, 0x87BB234Fu, 0x5CEF63ABu, 0x2A1B911Bu,
    0xB10686CBu, 0xC7F2747Bu, 0x25EA5DA0u, 0x531EAF10u, 0xC803B8C0u, 0xBEF74A70u,
    0xAEE51FBDu, 0xD811ED0Du, 0x430CFADDu, 0x35F8086Du, 0xD7E021B6u, 0xA114D306u,
    0x3A09C4D6u, 0x4CFD3666u, 0x1A2D6F4Cu, 0x6CD99DFCu, 0xF7C48A2Cu, 0x8130789Cu,
    0x63285147u, 0x15DCA3F7u, 0x8EC1B427u, 0xF8354697u, 0xE827135Au, 0x9ED3E1EAu,
    0x05CEF63Au, 0x733A048Au, 0x91222D51u, 0xE7D6DFE1u, 0x7CCBC831u, 0x0A3F3A81u,
    0x68B5BD32u, 0x1E414F82u, 0x855C5852u, 0xF3A8AAE2u, 0x11B08339u, 0x67447189u,
    0xFC596659u, 0x8AAD94E9u, 0x9ABFC124u, 0xEC4B3394u, 0x77562444u, 0x01A2D6F4u,
    0xE3BAFF2Fu, 0x954E0D9Fu, 0x0E531A4Fu, 0x78A7E8FFu, 0x2E77B1D5u, 0x58834365u,
    0xC39E54B5u, 0xB56AA605u, 0x57728FDEu, 0x21867D6Eu, 0xBA9B6ABEu, 0xCC6F980Eu,
    0xDC7DCDC3u, 0xAA893F73u, 0x319428A3u, 0x4760DA13u, 0xA578F3C8u, 0xD38C0178u,
    0x489116A8u, 0x3E65E418u, 0xE531A4FCu, 0x93C5564Cu, 0x08D8419Cu, 0x7E2CB32Cu,
    0x9C349AF7u, 0xEAC06847u, 0x71DD7F97u, 0x07298D27u, 0x173BD8EAu, 0x61CF2A5Au,
    0xFAD23D8Au, 0x8C26CF3Au, 0x6E3EE6E1u, 0x18CA1451u, 0x83D70381u, 0xF523F131u,
    0xA3F3A81Bu, 0xD5075AABu, 0x4E1A4D7Bu, 0x38EEBFCBu, 0xDAF69610u, 0xAC0264A0u,
    0x371F7370u, 0x41EB81C0u, 0x51F9D40Du, 0x270D26BDu, 0xBC10316Du, 0xCAE4C3DDu,
    0x28FCEA06u, 0x5E0818B6u, 0xC5150F66u, 0xB3E1FDD6u,
};
inline uint32_t crcBatchTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBatchTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ShardTable: reflected CRC table for polynomial 0x91193BA5.
static const uint32_t kShardTable[256] = {
    0x00000000u, 0xCC581E47u, 0xBA824BC5u, 0x76DA5582u, 0x5736E0C1u, 0x9B6EFE86u,
    0xEDB4AB04u, 0x21ECB543u, 0xAE6DC182u, 0x6235DFC5u, 0x14EF8A47u, 0xD8B79400u,
    0xF95B2143u, 0x35033F04u, 0x43D96A86u, 0x8F8174C1u, 0x7EE9F44Fu, 0xB2B1EA08u,
    0xC46BBF8Au, 0x0833A1CDu, 0x29DF148Eu, 0xE5870AC9u, 0x935D5F4Bu, 0x5F05410Cu,
    0xD08435CDu, 0x1CDC2B8Au, 0x6A067E08u, 0xA65E604Fu, 0x87B2D50Cu, 0x4BEACB4Bu,
    0x3D309EC9u, 0xF168808Eu, 0xFDD3E89Eu, 0x318BF6D9u, 0x4751A35Bu, 0x8B09BD1Cu,
    0xAAE5085Fu, 0x66BD1618u, 0x1067439Au, 0xDC3F5DDDu, 0x53BE291Cu, 0x9FE6375Bu,
    0xE93C62D9u, 0x25647C9Eu, 0x0488C9DDu, 0xC8D0D79Au, 0xBE0A8218u, 0x72529C5Fu,
    0x833A1CD1u, 0x4F620296u, 0x39B85714u, 0xF5E04953u, 0xD40CFC10u, 0x1854E257u,
    0x6E8EB7D5u, 0xA2D6A992u, 0x2D57DD53u, 0xE10FC314u, 0x97D59696u, 0x5B8D88D1u,
    0x7A613D92u, 0xB63923D5u, 0xC0E37657u, 0x0CBB6810u, 0xD995A677u, 0x15CDB830u,
    0x6317EDB2u, 0xAF4FF3F5u, 0x8EA346B6u, 0x42FB58F1u, 0x34210D73u, 0xF8791334u,
    0x77F867F5u, 0xBBA079B2u, 0xCD7A2C30u, 0x01223277u, 0x20CE8734u, 0xEC969973u,
    0x9A4CCCF1u, 0x5614D2B6u, 0xA77C5238u, 0x6B244C7Fu, 0x1DFE19FDu, 0xD1A607BAu,
    0xF04AB2F9u, 0x3C12ACBEu, 0x4AC8F93Cu, 0x8690E77Bu, 0x091193BAu, 0xC5498DFDu,
    0xB393D87Fu, 0x7FCBC638u, 0x5E27737Bu, 0x927F6D3Cu, 0xE4A538BEu, 0x28FD26F9u,
    0x24464EE9u, 0xE81E50AEu, 0x9EC4052Cu, 0x529C1B6Bu, 0x7370AE28u, 0xBF28B06Fu,
    0xC9F2E5EDu, 0x05AAFBAAu, 0x8A2B8F6Bu, 0x4673912Cu, 0x30A9C4AEu, 0xFCF1DAE9u,
    0xDD1D6FAAu, 0x114571EDu, 0x679F246Fu, 0xABC73A28u, 0x5AAFBAA6u, 0x96F7A4E1u,
    0xE02DF163u, 0x2C75EF24u, 0x0D995A67u, 0xC1C14420u, 0xB71B11A2u, 0x7B430FE5u,
    0xF4C27B24u, 0x389A6563u, 0x4E4030E1u, 0x82182EA6u, 0xA3F49BE5u, 0x6FAC85A2u,
    0x1976D020u, 0xD52ECE67u, 0x91193BA5u, 0x5D4125E2u, 0x2B9B7060u, 0xE7C36E27u,
    0xC62FDB64u, 0x0A77C523u, 0x7CAD90A1u, 0xB0F58EE6u, 0x3F74FA27u, 0xF32CE460u,
    0x85F6B1E2u, 0x49AEAFA5u, 0x68421AE6u, 0xA41A04A1u, 0xD2C05123u, 0x1E984F64u,
    0xEFF0CFEAu, 0x23A8D1ADu, 0x5572842Fu, 0x992A9A68u, 0xB8C62F2Bu, 0x749E316Cu,
    0x024464EEu, 0xCE1C7AA9u, 0x419D0E68u, 0x8DC5102Fu, 0xFB1F45ADu, 0x37475BEAu,
    0x16ABEEA9u, 0xDAF3F0EEu, 0xAC29A56Cu, 0x6071BB2Bu, 0x6CCAD33Bu, 0xA092CD7Cu,
    0xD64898FEu, 0x1A1086B9u, 0x3BFC33FAu, 0xF7A42DBDu, 0x817E783Fu, 0x4D266678u,
    0xC2A712B9u, 0x0EFF0CFEu, 0x7825597Cu, 0xB47D473Bu, 0x9591F278u, 0x59C9EC3Fu,
    0x2F13B9BDu, 0xE34BA7FAu, 0x12232774u, 0xDE7B3933u, 0xA8A16CB1u, 0x64F972F6u,
    0x4515C7B5u, 0x894DD9F2u, 0xFF978C70u, 0x33CF9237u, 0xBC4EE6F6u, 0x7016F8B1u,
    0x06CCAD33u, 0xCA94B374u, 0xEB780637u, 0x27201870u, 0x51FA4DF2u, 0x9DA253B5u,
    0x488C9DD2u, 0x84D48395u, 0xF20ED617u, 0x3E56C850u, 0x1FBA7D13u, 0xD3E26354u,
    0xA53836D6u, 0x69602891u, 0xE6E15C50u, 0x2AB94217u, 0x5C631795u, 0x903B09D2u,
    0xB1D7BC91u, 0x7D8FA2D6u, 0x0B55F754u, 0xC70DE913u, 0x3665699Du, 0xFA3D77DAu,
    0x8CE72258u, 0x40BF3C1Fu, 0x6153895Cu, 0xAD0B971Bu, 0xDBD1C299u, 0x1789DCDEu,
    0x9808A81Fu, 0x5450B658u, 0x228AE3DAu, 0xEED2FD9Du, 0xCF3E48DEu, 0x03665699u,
    0x75BC031Bu, 0xB9E41D5Cu, 0xB55F754Cu, 0x79076B0Bu, 0x0FDD3E89u, 0xC38520CEu,
    0xE269958Du, 0x2E318BCAu, 0x58EBDE48u, 0x94B3C00Fu, 0x1B32B4CEu, 0xD76AAA89u,
    0xA1B0FF0Bu, 0x6DE8E14Cu, 0x4C04540Fu, 0x805C4A48u, 0xF6861FCAu, 0x3ADE018Du,
    0xCBB68103u, 0x07EE9F44u, 0x7134CAC6u, 0xBD6CD481u, 0x9C8061C2u, 0x50D87F85u,
    0x26022A07u, 0xEA5A3440u, 0x65DB4081u, 0xA9835EC6u, 0xDF590B44u, 0x13011503u,
    0x32EDA040u, 0xFEB5BE07u, 0x886FEB85u, 0x4437F5C2u,
};
inline uint32_t crcShardTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kShardTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// BucketMapDense: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class BucketMapDense {
public:
    explicit BucketMapDense(size_t cap = 1024) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 1755238370377857175ull) >> 24) & mask_; }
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
