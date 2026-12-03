// src/script/bindings/pixel_filter_0536.cpp
// ath engine 41.30-beta -- script/bindings
#include <cstddef>
#include <cstdlib>
#include <mutex>
#include <vector>
#include <functional>
#include <condition_variable>
#include <cstdint>
#include <cmath>
#include <new>
#include <utility>
#include "ath/core/island_map_041d.h"

namespace ath::script {

static constexpr const char* kBuild_0536 = "41.30-beta";

inline uint32_t hashLayerMixSparse(const void* data, size_t n, uint32_t seed = 0x707EA000u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8EB1C4A7u; k = (k << 14) | (k >> 18); k *= 0x8D5F64A9u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xB32B62EDu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8EB1C4A7u; t = (t << 14) | (t >> 18); t *= 0x8D5F64A9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FrameTableMt: reflected CRC table for polynomial 0xAF30C109.
static const uint32_t kFrameTableMt[256] = {
    0x00000000u, 0x8894D9D5u, 0x4F4831B9u, 0xC7DCE86Cu, 0x9E906372u, 0x1604BAA7u,
    0xD1D852CBu, 0x594C8B1Eu, 0x634144F7u, 0xEBD59D22u, 0x2C09754Eu, 0xA49DAC9Bu,
    0xFDD12785u, 0x7545FE50u, 0xB299163Cu, 0x3A0DCFE9u, 0xC68289EEu, 0x4E16503Bu,
    0x89CAB857u, 0x015E6182u, 0x5812EA9Cu, 0xD0863349u, 0x175ADB25u, 0x9FCE02F0u,
    0xA5C3CD19u, 0x2D5714CCu, 0xEA8BFCA0u, 0x621F2575u, 0x3B53AE6Bu, 0xB3C777BEu,
    0x741B9FD2u, 0xFC8F4607u, 0xD36491CFu, 0x5BF0481Au, 0x9C2CA076u, 0x14B879A3u,
    0x4DF4F2BDu, 0xC5602B68u, 0x02BCC304u, 0x8A281AD1u, 0xB025D538u, 0x38B10CEDu,
    0xFF6DE481u, 0x77F93D54u, 0x2EB5B64Au, 0xA6216F9Fu, 0x61FD87F3u, 0xE9695E26u,
    0x15E61821u, 0x9D72C1F4u, 0x5AAE2998u, 0xD23AF04Du, 0x8B767B53u, 0x03E2A286u,
    0xC43E4AEAu, 0x4CAA933Fu, 0x76A75CD6u, 0xFE338503u, 0x39EF6D6Fu, 0xB17BB4BAu,
    0xE8373FA4u, 0x60A3E671u, 0xA77F0E1Du, 0x2FEBD7C8u, 0xF8A8A18Du, 0x703C7858u,
    0xB7E09034u, 0x3F7449E1u, 0x6638C2FFu, 0xEEAC1B2Au, 0x2970F346u, 0xA1E42A93u,
    0x9BE9E57Au, 0x137D3CAFu, 0xD4A1D4C3u, 0x5C350D16u, 0x05798608u, 0x8DED5FDDu,
    0x4A31B7B1u, 0xC2A56E64u, 0x3E2A2863u, 0xB6BEF1B6u, 0x716219DAu, 0xF9F6C00Fu,
    0xA0BA4B11u, 0x282E92C4u, 0xEFF27AA8u, 0x6766A37Du, 0x5D6B6C94u, 0xD5FFB541u,
    0x12235D2Du, 0x9AB784F8u, 0xC3FB0FE6u, 0x4B6FD633u, 0x8CB33E5Fu, 0x0427E78Au,
    0x2BCC3042u, 0xA358E997u, 0x648401FBu, 0xEC10D82Eu, 0xB55C5330u, 0x3DC88AE5u,
    0xFA146289u, 0x7280BB5Cu, 0x488D74B5u, 0xC019AD60u, 0x07C5450Cu, 0x8F519CD9u,
    0xD61D17C7u, 0x5E89CE12u, 0x9955267Eu, 0x11C1FFABu, 0xED4EB9ACu, 0x65DA6079u,
    0xA2068815u, 0x2A9251C0u, 0x73DEDADEu, 0xFB4A030Bu, 0x3C96EB67u, 0xB40232B2u,
    0x8E0FFD5Bu, 0x069B248Eu, 0xC147CCE2u, 0x49D31537u, 0x109F9E29u, 0x980B47FCu,
    0x5FD7AF90u, 0xD7437645u, 0xAF30C109u, 0x27A418DCu, 0xE078F0B0u, 0x68EC2965u,
    0x31A0A27Bu, 0xB9347BAEu, 0x7EE893C2u, 0xF67C4A17u, 0xCC7185FEu, 0x44E55C2Bu,
    0x8339B447u, 0x0BAD6D92u, 0x52E1E68Cu, 0xDA753F59u, 0x1DA9D735u, 0x953D0EE0u,
    0x69B248E7u, 0xE1269132u, 0x26FA795Eu, 0xAE6EA08Bu, 0xF7222B95u, 0x7FB6F240u,
    0xB86A1A2Cu, 0x30FEC3F9u, 0x0AF30C10u, 0x8267D5C5u, 0x45BB3DA9u, 0xCD2FE47Cu,
    0x94636F62u, 0x1CF7B6B7u, 0xDB2B5EDBu, 0x53BF870Eu, 0x7C5450C6u, 0xF4C08913u,
    0x331C617Fu, 0xBB88B8AAu, 0xE2C433B4u, 0x6A50EA61u, 0xAD8C020Du, 0x2518DBD8u,
    0x1F151431u, 0x9781CDE4u, 0x505D2588u, 0xD8C9FC5Du, 0x81857743u, 0x0911AE96u,
    0xCECD46FAu, 0x46599F2Fu, 0xBAD6D928u, 0x324200FDu, 0xF59EE891u, 0x7D0A3144u,
    0x2446BA5Au, 0xACD2638Fu, 0x6B0E8BE3u, 0xE39A5236u, 0xD9979DDFu, 0x5103440Au,
    0x96DFAC66u, 0x1E4B75B3u, 0x4707FEADu, 0xCF932778u, 0x084FCF14u, 0x80DB16C1u,
    0x57986084u, 0xDF0CB951u, 0x18D0513Du, 0x904488E8u, 0xC90803F6u, 0x419CDA23u,
    0x8640324Fu, 0x0ED4EB9Au, 0x34D92473u, 0xBC4DFDA6u, 0x7B9115CAu, 0xF305CC1Fu,
    0xAA494701u, 0x22DD9ED4u, 0xE50176B8u, 0x6D95AF6Du, 0x911AE96Au, 0x198E30BFu,
    0xDE52D8D3u, 0x56C60106u, 0x0F8A8A18u, 0x871E53CDu, 0x40C2BBA1u, 0xC8566274u,
    0xF25BAD9Du, 0x7ACF7448u, 0xBD139C24u, 0x358745F1u, 0x6CCBCEEFu, 0xE45F173Au,
    0x2383FF56u, 0xAB172683u, 0x84FCF14Bu, 0x0C68289Eu, 0xCBB4C0F2u, 0x43201927u,
    0x1A6C9239u, 0x92F84BECu, 0x5524A380u, 0xDDB07A55u, 0xE7BDB5BCu, 0x6F296C69u,
    0xA8F58405u, 0x20615DD0u, 0x792DD6CEu, 0xF1B90F1Bu, 0x3665E777u, 0xBEF13EA2u,
    0x427E78A5u, 0xCAEAA170u, 0x0D36491Cu, 0x85A290C9u, 0xDCEE1BD7u, 0x547AC202u,
    0x93A62A6Eu, 0x1B32F3BBu, 0x213F3C52u, 0xA9ABE587u, 0x6E770DEBu, 0xE6E3D43Eu,
    0xBFAF5F20u, 0x373B86F5u, 0xF0E76E99u, 0x7873B74Cu,
};
inline uint32_t crcFrameTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFrameTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TileAllocator: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class TileAllocator {
public:
    explicit TileAllocator(size_t cap = 128) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 3963302874137096801ull) >> 27) & mask_; }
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

// HandleMachine: stack interpreter, 12 opcodes, bounded by a step budget.
class HandleMachine {
public:
    enum class Op : int32_t { Add, Pop, Load, Push, Ret, Eq, Swap, Store, Jz, Jmp, Mul, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 1000000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Pop: --sp_; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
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

// LayerVec: 3-component vector helpers.
struct LayerVec { float x, y, z; };
inline LayerVec operator+(LayerVec a, LayerVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVec operator-(LayerVec a, LayerVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVec operator*(LayerVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVec a, LayerVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVec cross(LayerVec a, LayerVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVec a) { return std::sqrt(dot(a, a)); }
inline LayerVec normalize(LayerVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : LayerVec{0, 0, 0}; }
inline LayerVec lerp(LayerVec a, LayerVec b, float t) { return a + (b - a) * t; }

// BatchMachine: stack interpreter, 16 opcodes, bounded by a step budget.
class BatchMachine {
public:
    enum class Op : int32_t { Load, Eq, Mul, Sub, Jz, Div, Lt, Call, Push, Pop, Swap, Jmp, Store, Not, Add, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 1000000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Pop: --sp_; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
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

// IslandMachine: stack interpreter, 11 opcodes, bounded by a step budget.
class IslandMachine {
public:
    enum class Op : int32_t { Lt, Dup, Store, Div, Jmp, Add, Pop, Eq, Mul, Jz, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 10000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Pop: --sp_; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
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

// ChannelArenaDense: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class ChannelArenaDense {
public:
    explicit ChannelArenaDense(size_t cap = 64) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 4182781191100015175ull) >> 28) & mask_; }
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

// VoiceWriterLinear: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class VoiceWriterLinear {
public:
    explicit VoiceWriterLinear(size_t cap = 64) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 7317401436213589435ull) >> 34) & mask_; }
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

// BatchWindow: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class BatchWindow {
public:
    explicit BatchWindow(size_t cap = 64) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 7183243163993949737ull) >> 20) & mask_; }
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

inline uint32_t hashChannelMix(const void* data, size_t n, uint32_t seed = 0xD1B9A25Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD6E0F3ADu; k = (k << 11) | (k >> 21); k *= 0x04CBA593u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x2236B1C6u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD6E0F3ADu; t = (t << 11) | (t >> 21); t *= 0x04CBA593u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PacketTable: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class PacketTable {
public:
    explicit PacketTable(size_t cap = 256) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 7315681328244274167ull) >> 27) & mask_; }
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

inline uint32_t hashChannelMixPacked(const void* data, size_t n, uint32_t seed = 0xA62D920Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD6620DB5u; k = (k << 13) | (k >> 19); k *= 0xEE80FDB1u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x54038E69u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD6620DB5u; t = (t << 13) | (t >> 19); t *= 0xEE80FDB1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PixelMachineEx: stack interpreter, 13 opcodes, bounded by a step budget.
class PixelMachineEx {
public:
    enum class Op : int32_t { Load, Div, Add, Lt, Jz, Jmp, Not, Dup, Call, Push, Ret, Sub, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 100000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 240 ) return -2;
            switch (op) {
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Add: st_[sp_ - 2] += st_[sp_ - 1]; --sp_; break;
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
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

// LaneMachineEx: stack interpreter, 12 opcodes, bounded by a step budget.
class LaneMachineEx {
public:
    enum class Op : int32_t { Lt, Mul, Pop, Dup, Div, Call, Swap, Eq, Ret, Load, Not, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 10000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Lt: st_[sp_ - 2] = st_[sp_ - 2] < st_[sp_ - 1]; --sp_; break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Pop: --sp_; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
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

// ProbeMachine: stack interpreter, 13 opcodes, bounded by a step budget.
class ProbeMachine {
public:
    enum class Op : int32_t { Load, Call, Swap, Div, Sub, Ret, Pop, Eq, Store, Push, Jmp, Mul, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 100000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Ret: if (!cp_) return 0; pc = calls_[--cp_]; break;
            case Op::Pop: --sp_; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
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

inline uint32_t hashSlotMix(const void* data, size_t n, uint32_t seed = 0x464DC5FEu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xAFFE7F99u; k = (k << 16) | (k >> 16); k *= 0xD6E8EEC5u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x877E5B6Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xAFFE7F99u; t = (t << 16) | (t >> 16); t *= 0xD6E8EEC5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ContactMachine: stack interpreter, 16 opcodes, bounded by a step budget.
class ContactMachine {
public:
    enum class Op : int32_t { Sub, Swap, Jz, Load, Store, Not, Div, Dup, Jmp, Mul, Push, Eq, Call, Pop, Ret, Halt };
    int run(const int32_t* code, size_t len, size_t budget = 100000) {
        size_t pc = 0;
        sp_ = 0; cp_ = 0;
        while (pc < len && budget--) {
            const Op op = static_cast<Op>(code[pc++]);
            if (sp_ > 250 ) return -2;
            switch (op) {
            case Op::Sub: st_[sp_ - 2] -= st_[sp_ - 1]; --sp_; break;
            case Op::Swap: std::swap(st_[sp_ - 1], st_[sp_ - 2]); break;
            case Op::Jz: pc = st_[--sp_] == 0 ? static_cast<size_t>(code[pc]) : pc + 1; break;
            case Op::Load: st_[sp_++] = mem_[code[pc++] & 255]; break;
            case Op::Store: mem_[code[pc++] & 255] = st_[--sp_]; break;
            case Op::Not: st_[sp_ - 1] = !st_[sp_ - 1]; break;
            case Op::Div: if (!st_[sp_ - 1]) return -1; st_[sp_ - 2] /= st_[sp_ - 1]; --sp_; break;
            case Op::Dup: st_[sp_] = st_[sp_ - 1]; ++sp_; break;
            case Op::Jmp: pc = static_cast<size_t>(code[pc]); break;
            case Op::Mul: st_[sp_ - 2] *= st_[sp_ - 1]; --sp_; break;
            case Op::Push: st_[sp_++] = code[pc++]; break;
            case Op::Eq: st_[sp_ - 2] = st_[sp_ - 2] == st_[sp_ - 1]; --sp_; break;
            case Op::Call: calls_[cp_++] = pc + 1; pc = static_cast<size_t>(code[pc]); break;
            case Op::Pop: --sp_; break;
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

// HandleVecPacked: 3-component vector helpers.
struct HandleVecPacked { float x, y, z; };
inline HandleVecPacked operator+(HandleVecPacked a, HandleVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVecPacked operator-(HandleVecPacked a, HandleVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVecPacked operator*(HandleVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVecPacked a, HandleVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVecPacked cross(HandleVecPacked a, HandleVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVecPacked a) { return std::sqrt(dot(a, a)); }
inline HandleVecPacked normalize(HandleVecPacked a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : HandleVecPacked{0, 0, 0}; }
inline HandleVecPacked lerp(HandleVecPacked a, HandleVecPacked b, float t) { return a + (b - a) * t; }

} // namespace ath::script
