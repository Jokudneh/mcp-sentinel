// src/script/vm/slot_cache_0303.cpp
// ath engine 41.30-beta -- script/vm
#include <atomic>
#include <functional>
#include <cmath>
#include <cstring>
#include <condition_variable>
#include <memory>
#include <new>
#include <mutex>
#include <string>
#include <cstddef>
#include "ath/render/cursor_index_0be9.h"
#include "ath/net/cell_arena_052a.h"

namespace ath::script {

static constexpr const char* kBuild_0303 = "41.30-beta";

// TicketFilterSparse: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class TicketFilterSparse {
public:
    explicit TicketFilterSparse(size_t cap = 64) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 1962695148007029153ull) >> 28) & mask_; }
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

// AnchorSink: ring of formatted log records; oldest overwritten when full.
class AnchorSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 1024];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 1024 ? head_ : 1024; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ProbeMachineEx: stack interpreter, 13 opcodes, bounded by a step budget.
class ProbeMachineEx {
public:
    enum class Op : int32_t { Eq, Store, Not, Pop, Ret, Mul, Load, Add, Swap, Sub, Jmp, Lt, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 1000000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Pop: --sp_; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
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

// GlyphTableShared: reflected CRC table for polynomial 0xDA61AE0B.
static const uint32_t kGlyphTableShared[256] = {
    0x00000000u, 0xD51AF10Fu, 0x1EF6BE09u, 0xCBEC4F06u, 0x3DED7C12u, 0xE8F78D1Du,
    0x231BC21Bu, 0xF6013314u, 0x7BDAF824u, 0xAEC0092Bu, 0x652C462Du, 0xB036B722u,
    0x46378436u, 0x932D7539u, 0x58C13A3Fu, 0x8DDBCB30u, 0xF7B5F048u, 0x22AF0147u,
    0xE9434E41u, 0x3C59BF4Eu, 0xCA588C5Au, 0x1F427D55u, 0xD4AE3253u, 0x01B4C35Cu,
    0x8C6F086Cu, 0x5975F963u, 0x9299B665u, 0x4783476Au, 0xB182747Eu, 0x64988571u,
    0xAF74CA77u, 0x7A6E3B78u, 0x5BA8BC87u, 0x8EB24D88u, 0x455E028Eu, 0x9044F381u,
    0x6645C095u, 0xB35F319Au, 0x78B37E9Cu, 0xADA98F93u, 0x207244A3u, 0xF568B5ACu,
    0x3E84FAAAu, 0xEB9E0BA5u, 0x1D9F38B1u, 0xC885C9BEu, 0x036986B8u, 0xD67377B7u,
    0xAC1D4CCFu, 0x7907BDC0u, 0xB2EBF2C6u, 0x67F103C9u, 0x91F030DDu, 0x44EAC1D2u,
    0x8F068ED4u, 0x5A1C7FDBu, 0xD7C7B4EBu, 0x02DD45E4u, 0xC9310AE2u, 0x1C2BFBEDu,
    0xEA2AC8F9u, 0x3F3039F6u, 0xF4DC76F0u, 0x21C687FFu, 0xB751790Eu, 0x624B8801u,
    0xA9A7C707u, 0x7CBD3608u, 0x8ABC051Cu, 0x5FA6F413u, 0x944ABB15u, 0x41504A1Au,
    0xCC8B812Au, 0x19917025u, 0xD27D3F23u, 0x0767CE2Cu, 0xF166FD38u, 0x247C0C37u,
    0xEF904331u, 0x3A8AB23Eu, 0x40E48946u, 0x95FE7849u, 0x5E12374Fu, 0x8B08C640u,
    0x7D09F554u, 0xA813045Bu, 0x63FF4B5Du, 0xB6E5BA52u, 0x3B3E7162u, 0xEE24806Du,
    0x25C8CF6Bu, 0xF0D23E64u, 0x06D30D70u, 0xD3C9FC7Fu, 0x1825B379u, 0xCD3F4276u,
    0xECF9C589u, 0x39E33486u, 0xF20F7B80u, 0x27158A8Fu, 0xD114B99Bu, 0x040E4894u,
    0xCFE20792u, 0x1AF8F69Du, 0x97233DADu, 0x4239CCA2u, 0x89D583A4u, 0x5CCF72ABu,
    0xAACE41BFu, 0x7FD4B0B0u, 0xB438FFB6u, 0x61220EB9u, 0x1B4C35C1u, 0xCE56C4CEu,
    0x05BA8BC8u, 0xD0A07AC7u, 0x26A149D3u, 0xF3BBB8DCu, 0x3857F7DAu, 0xED4D06D5u,
    0x6096CDE5u, 0xB58C3CEAu, 0x7E6073ECu, 0xAB7A82E3u, 0x5D7BB1F7u, 0x886140F8u,
    0x438D0FFEu, 0x9697FEF1u, 0xDA61AE0Bu, 0x0F7B5F04u, 0xC4971002u, 0x118DE10Du,
    0xE78CD219u, 0x32962316u, 0xF97A6C10u, 0x2C609D1Fu, 0xA1BB562Fu, 0x74A1A720u,
    0xBF4DE826u, 0x6A571929u, 0x9C562A3Du, 0x494CDB32u, 0x82A09434u, 0x57BA653Bu,
    0x2DD45E43u, 0xF8CEAF4Cu, 0x3322E04Au, 0xE6381145u, 0x10392251u, 0xC523D35Eu,
    0x0ECF9C58u, 0xDBD56D57u, 0x560EA667u, 0x83145768u, 0x48F8186Eu, 0x9DE2E961u,
    0x6BE3DA75u, 0xBEF92B7Au, 0x7515647Cu, 0xA00F9573u, 0x81C9128Cu, 0x54D3E383u,
    0x9F3FAC85u, 0x4A255D8Au, 0xBC246E9Eu, 0x693E9F91u, 0xA2D2D097u, 0x77C82198u,
    0xFA13EAA8u, 0x2F091BA7u, 0xE4E554A1u, 0x31FFA5AEu, 0xC7FE96BAu, 0x12E467B5u,
    0xD90828B3u, 0x0C12D9BCu, 0x767CE2C4u, 0xA36613CBu, 0x688A5CCDu, 0xBD90ADC2u,
    0x4B919ED6u, 0x9E8B6FD9u, 0x556720DFu, 0x807DD1D0u, 0x0DA61AE0u, 0xD8BCEBEFu,
    0x1350A4E9u, 0xC64A55E6u, 0x304B66F2u, 0xE55197FDu, 0x2EBDD8FBu, 0xFBA729F4u,
    0x6D30D705u, 0xB82A260Au, 0x73C6690Cu, 0xA6DC9803u, 0x50DDAB17u, 0x85C75A18u,
    0x4E2B151Eu, 0x9B31E411u, 0x16EA2F21u, 0xC3F0DE2Eu, 0x081C9128u, 0xDD066027u,
    0x2B075333u, 0xFE1DA23Cu, 0x35F1ED3Au, 0xE0EB1C35u, 0x9A85274Du, 0x4F9FD642u,
    0x84739944u, 0x5169684Bu, 0xA7685B5Fu, 0x7272AA50u, 0xB99EE556u, 0x6C841459u,
    0xE15FDF69u, 0x34452E66u, 0xFFA96160u, 0x2AB3906Fu, 0xDCB2A37Bu, 0x09A85274u,
    0xC2441D72u, 0x175EEC7Du, 0x36986B82u, 0xE3829A8Du, 0x286ED58Bu, 0xFD742484u,
    0x0B751790u, 0xDE6FE69Fu, 0x1583A999u, 0xC0995896u, 0x4D4293A6u, 0x985862A9u,
    0x53B42DAFu, 0x86AEDCA0u, 0x70AFEFB4u, 0xA5B51EBBu, 0x6E5951BDu, 0xBB43A0B2u,
    0xC12D9BCAu, 0x14376AC5u, 0xDFDB25C3u, 0x0AC1D4CCu, 0xFCC0E7D8u, 0x29DA16D7u,
    0xE23659D1u, 0x372CA8DEu, 0xBAF763EEu, 0x6FED92E1u, 0xA401DDE7u, 0x711B2CE8u,
    0x871A1FFCu, 0x5200EEF3u, 0x99ECA1F5u, 0x4CF650FAu,
};
inline uint32_t crcGlyphTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kGlyphTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::script
