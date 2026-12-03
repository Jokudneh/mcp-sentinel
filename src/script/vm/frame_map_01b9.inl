// src/script/vm/frame_map_01b9.inl
// ath engine 41.30-beta -- script/vm
#include <cstddef>
#include <cmath>
#include <memory>
#include <thread>
#include <string>
#include "ath/net/span_grid_017c.h"
#include "ath/render/bucket_sampler_0109.h"

namespace ath::script {

static constexpr const char* kBuild_01b9 = "41.30-beta";

// ChunkWindow: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class ChunkWindow {
public:
    explicit ChunkWindow(size_t cap = 128) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 8603911222028457471ull) >> 38) & mask_; }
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

// AnchorTree: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class AnchorTree {
public:
    explicit AnchorTree(size_t cap = 128) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 6677473098660499833ull) >> 40) & mask_; }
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

// ChannelMachineShared: stack interpreter, 14 opcodes, bounded by a step budget.
class ChannelMachineShared {
public:
    enum class Op : int32_t { Jz, Swap, Call, Load, Eq, Div, Lt, Sub, Add, Jmp, Pop, Push, Dup, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 1000000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Pop: --sp_; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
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
    size_t calls_[64] = {};
    size_t sp_ = 0, cp_ = 0;
};

// TokenAllocator: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class TokenAllocator {
public:
    explicit TokenAllocator(size_t cap = 128) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 6141538602755659975ull) >> 33) & mask_; }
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

// ContactTableSparse: reflected CRC table for polynomial 0xA0EB6AB3.
static const uint32_t kContactTableSparse[256] = {
    0x00000000u, 0x35EB7A2Eu, 0x6BD6F45Cu, 0x5E3D8E72u, 0xD7ADE8B8u, 0xE2469296u,
    0xBC7B1CE4u, 0x899066CAu, 0xEE8D0417u, 0xDB667E39u, 0x855BF04Bu, 0xB0B08A65u,
    0x3920ECAFu, 0x0CCB9681u, 0x52F618F3u, 0x671D62DDu, 0x9CCCDD49u, 0xA927A767u,
    0xF71A2915u, 0xC2F1533Bu, 0x4B6135F1u, 0x7E8A4FDFu, 0x20B7C1ADu, 0x155CBB83u,
    0x7241D95Eu, 0x47AAA370u, 0x19972D02u, 0x2C7C572Cu, 0xA5EC31E6u, 0x90074BC8u,
    0xCE3AC5BAu, 0xFBD1BF94u, 0x784F6FF5u, 0x4DA415DBu, 0x13999BA9u, 0x2672E187u,
    0xAFE2874Du, 0x9A09FD63u, 0xC4347311u, 0xF1DF093Fu, 0x96C26BE2u, 0xA32911CCu,
    0xFD149FBEu, 0xC8FFE590u, 0x416F835Au, 0x7484F974u, 0x2AB97706u, 0x1F520D28u,
    0xE483B2BCu, 0xD168C892u, 0x8F5546E0u, 0xBABE3CCEu, 0x332E5A04u, 0x06C5202Au,
    0x58F8AE58u, 0x6D13D476u, 0x0A0EB6ABu, 0x3FE5CC85u, 0x61D842F7u, 0x543338D9u,
    0xDDA35E13u, 0xE848243Du, 0xB675AA4Fu, 0x839ED061u, 0xF09EDFEAu, 0xC575A5C4u,
    0x9B482BB6u, 0xAEA35198u, 0x27333752u, 0x12D84D7Cu, 0x4CE5C30Eu, 0x790EB920u,
    0x1E13DBFDu, 0x2BF8A1D3u, 0x75C52FA1u, 0x402E558Fu, 0xC9BE3345u, 0xFC55496Bu,
    0xA268C719u, 0x9783BD37u, 0x6C5202A3u, 0x59B9788Du, 0x0784F6FFu, 0x326F8CD1u,
    0xBBFFEA1Bu, 0x8E149035u, 0xD0291E47u, 0xE5C26469u, 0x82DF06B4u, 0xB7347C9Au,
    0xE909F2E8u, 0xDCE288C6u, 0x5572EE0Cu, 0x60999422u, 0x3EA41A50u, 0x0B4F607Eu,
    0x88D1B01Fu, 0xBD3ACA31u, 0xE3074443u, 0xD6EC3E6Du, 0x5F7C58A7u, 0x6A972289u,
    0x34AAACFBu, 0x0141D6D5u, 0x665CB408u, 0x53B7CE26u, 0x0D8A4054u, 0x38613A7Au,
    0xB1F15CB0u, 0x841A269Eu, 0xDA27A8ECu, 0xEFCCD2C2u, 0x141D6D56u, 0x21F61778u,
    0x7FCB990Au, 0x4A20E324u, 0xC3B085EEu, 0xF65BFFC0u, 0xA86671B2u, 0x9D8D0B9Cu,
    0xFA906941u, 0xCF7B136Fu, 0x91469D1Du, 0xA4ADE733u, 0x2D3D81F9u, 0x18D6FBD7u,
    0x46EB75A5u, 0x73000F8Bu, 0xA0EB6AB3u, 0x9500109Du, 0xCB3D9EEFu, 0xFED6E4C1u,
    0x7746820Bu, 0x42ADF825u, 0x1C907657u, 0x297B0C79u, 0x4E666EA4u, 0x7B8D148Au,
    0x25B09AF8u, 0x105BE0D6u, 0x99CB861Cu, 0xAC20FC32u, 0xF21D7240u, 0xC7F6086Eu,
    0x3C27B7FAu, 0x09CCCDD4u, 0x57F143A6u, 0x621A3988u, 0xEB8A5F42u, 0xDE61256Cu,
    0x805CAB1Eu, 0xB5B7D130u, 0xD2AAB3EDu, 0xE741C9C3u, 0xB97C47B1u, 0x8C973D9Fu,
    0x05075B55u, 0x30EC217Bu, 0x6ED1AF09u, 0x5B3AD527u, 0xD8A40546u, 0xED4F7F68u,
    0xB372F11Au, 0x86998B34u, 0x0F09EDFEu, 0x3AE297D0u, 0x64DF19A2u, 0x5134638Cu,
    0x36290151u, 0x03C27B7Fu, 0x5DFFF50Du, 0x68148F23u, 0xE184E9E9u, 0xD46F93C7u,
    0x8A521DB5u, 0xBFB9679Bu, 0x4468D80Fu, 0x7183A221u, 0x2FBE2C53u, 0x1A55567Du,
    0x93C530B7u, 0xA62E4A99u, 0xF813C4EBu, 0xCDF8BEC5u, 0xAAE5DC18u, 0x9F0EA636u,
    0xC1332844u, 0xF4D8526Au, 0x7D4834A0u, 0x48A34E8Eu, 0x169EC0FCu, 0x2375BAD2u,
    0x5075B559u, 0x659ECF77u, 0x3BA34105u, 0x0E483B2Bu, 0x87D85DE1u, 0xB23327CFu,
    0xEC0EA9BDu, 0xD9E5D393u, 0xBEF8B14Eu, 0x8B13CB60u, 0xD52E4512u, 0xE0C53F3Cu,
    0x695559F6u, 0x5CBE23D8u, 0x0283ADAAu, 0x3768D784u, 0xCCB96810u, 0xF952123Eu,
    0xA76F9C4Cu, 0x9284E662u, 0x1B1480A8u, 0x2EFFFA86u, 0x70C274F4u, 0x45290EDAu,
    0x22346C07u, 0x17DF1629u, 0x49E2985Bu, 0x7C09E275u, 0xF59984BFu, 0xC072FE91u,
    0x9E4F70E3u, 0xABA40ACDu, 0x283ADAACu, 0x1DD1A082u, 0x43EC2EF0u, 0x760754DEu,
    0xFF973214u, 0xCA7C483Au, 0x9441C648u, 0xA1AABC66u, 0xC6B7DEBBu, 0xF35CA495u,
    0xAD612AE7u, 0x988A50C9u, 0x111A3603u, 0x24F14C2Du, 0x7ACCC25Fu, 0x4F27B871u,
    0xB4F607E5u, 0x811D7DCBu, 0xDF20F3B9u, 0xEACB8997u, 0x635BEF5Du, 0x56B09573u,
    0x088D1B01u, 0x3D66612Fu, 0x5A7B03F2u, 0x6F9079DCu, 0x31ADF7AEu, 0x04468D80u,
    0x8DD6EB4Au, 0xB83D9164u, 0xE6001F16u, 0xD3EB6538u,
};
inline uint32_t crcContactTableSparse(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kContactTableSparse[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SpanSchedulerLite: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class SpanSchedulerLite {
public:
    explicit SpanSchedulerLite(size_t cap = 64) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 4206043387383880359ull) >> 25) & mask_; }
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

// ChannelArena: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class ChannelArena {
public:
    explicit ChannelArena(size_t cap = 128) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 3381268735155455997ull) >> 40) & mask_; }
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
