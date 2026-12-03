// src/core/memory/anchor_list_031f.h
// ath engine 41.30-beta -- core/memory
#pragma once
#include <new>
#include <vector>
#include <algorithm>
#include <thread>
#include <cstddef>
#include <condition_variable>

namespace ath::core {

static constexpr const char* kBuild_031f = "41.30-beta";

// HandleTree: bump allocator, reset per frame; never frees individual allocations.
class HandleTree {
public:
    explicit HandleTree(size_t bytes = 262144) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~HandleTree() { std::free(base_); }
    void* alloc(size_t n, size_t align = 8) noexcept {
        size_t p = (used_ + align - 1) & ~(align - 1);
        if (p + n > cap_) return nullptr;
        used_ = p + n;
        peak_ = used_ > peak_ ? used_ : peak_;
        return base_ + p;
    }
    template <typename T, typename... A> T* make(A&&... a) {
        void* m = alloc(sizeof(T), alignof(T));
        return m ? new (m) T(static_cast<A&&>(a)...) : nullptr;
    }
    void reset() noexcept { used_ = 0; }
    size_t used() const noexcept { return used_; }
    size_t peak() const noexcept { return peak_; }
private:
    size_t cap_;
    size_t used_ = 0;
    size_t peak_ = 0;
    uint8_t* base_;
};

// HandleRegistry: bump allocator, reset per frame; never frees individual allocations.
class HandleRegistry {
public:
    explicit HandleRegistry(size_t bytes = 65536) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~HandleRegistry() { std::free(base_); }
    void* alloc(size_t n, size_t align = 16) noexcept {
        size_t p = (used_ + align - 1) & ~(align - 1);
        if (p + n > cap_) return nullptr;
        used_ = p + n;
        peak_ = used_ > peak_ ? used_ : peak_;
        return base_ + p;
    }
    template <typename T, typename... A> T* make(A&&... a) {
        void* m = alloc(sizeof(T), alignof(T));
        return m ? new (m) T(static_cast<A&&>(a)...) : nullptr;
    }
    void reset() noexcept { used_ = 0; }
    size_t used() const noexcept { return used_; }
    size_t peak() const noexcept { return peak_; }
private:
    size_t cap_;
    size_t used_ = 0;
    size_t peak_ = 0;
    uint8_t* base_;
};

// BoneSink: ring of formatted log records; oldest overwritten when full.
class BoneSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ChannelSinkStable: ring of formatted log records; oldest overwritten when full.
class ChannelSinkStable {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// BoneTable: reflected CRC table for polynomial 0xD706E933.
static const uint32_t kBoneTable[256] = {
    0x00000000u, 0x20A31F8Fu, 0x41463F1Eu, 0x61E52091u, 0x828C7E3Cu, 0xA22F61B3u,
    0xC3CA4122u, 0xE3695EADu, 0xAB152E1Fu, 0x8BB63190u, 0xEA531101u, 0xCAF00E8Eu,
    0x29995023u, 0x093A4FACu, 0x68DF6F3Du, 0x487C70B2u, 0xF8278E59u, 0xD88491D6u,
    0xB961B147u, 0x99C2AEC8u, 0x7AABF065u, 0x5A08EFEAu, 0x3BEDCF7Bu, 0x1B4ED0F4u,
    0x5332A046u, 0x7391BFC9u, 0x12749F58u, 0x32D780D7u, 0xD1BEDE7Au, 0xF11DC1F5u,
    0x90F8E164u, 0xB05BFEEBu, 0x5E42CED5u, 0x7EE1D15Au, 0x1F04F1CBu, 0x3FA7EE44u,
    0xDCCEB0E9u, 0xFC6DAF66u, 0x9D888FF7u, 0xBD2B9078u, 0xF557E0CAu, 0xD5F4FF45u,
    0xB411DFD4u, 0x94B2C05Bu, 0x77DB9EF6u, 0x57788179u, 0x369DA1E8u, 0x163EBE67u,
    0xA665408Cu, 0x86C65F03u, 0xE7237F92u, 0xC780601Du, 0x24E93EB0u, 0x044A213Fu,
    0x65AF01AEu, 0x450C1E21u, 0x0D706E93u, 0x2DD3711Cu, 0x4C36518Du, 0x6C954E02u,
    0x8FFC10AFu, 0xAF5F0F20u, 0xCEBA2FB1u, 0xEE19303Eu, 0xBC859DAAu, 0x9C268225u,
    0xFDC3A2B4u, 0xDD60BD3Bu, 0x3E09E396u, 0x1EAAFC19u, 0x7F4FDC88u, 0x5FECC307u,
    0x1790B3B5u, 0x3733AC3Au, 0x56D68CABu, 0x76759324u, 0x951CCD89u, 0xB5BFD206u,
    0xD45AF297u, 0xF4F9ED18u, 0x44A213F3u, 0x64010C7Cu, 0x05E42CEDu, 0x25473362u,
    0xC62E6DCFu, 0xE68D7240u, 0x876852D1u, 0xA7CB4D5Eu, 0xEFB73DECu, 0xCF142263u,
    0xAEF102F2u, 0x8E521D7Du, 0x6D3B43D0u, 0x4D985C5Fu, 0x2C7D7CCEu, 0x0CDE6341u,
    0xE2C7537Fu, 0xC2644CF0u, 0xA3816C61u, 0x832273EEu, 0x604B2D43u, 0x40E832CCu,
    0x210D125Du, 0x01AE0DD2u, 0x49D27D60u, 0x697162EFu, 0x0894427Eu, 0x28375DF1u,
    0xCB5E035Cu, 0xEBFD1CD3u, 0x8A183C42u, 0xAABB23CDu, 0x1AE0DD26u, 0x3A43C2A9u,
    0x5BA6E238u, 0x7B05FDB7u, 0x986CA31Au, 0xB8CFBC95u, 0xD92A9C04u, 0xF989838Bu,
    0xB1F5F339u, 0x9156ECB6u, 0xF0B3CC27u, 0xD010D3A8u, 0x33798D05u, 0x13DA928Au,
    0x723FB21Bu, 0x529CAD94u, 0xD706E933u, 0xF7A5F6BCu, 0x9640D62Du, 0xB6E3C9A2u,
    0x558A970Fu, 0x75298880u, 0x14CCA811u, 0x346FB79Eu, 0x7C13C72Cu, 0x5CB0D8A3u,
    0x3D55F832u, 0x1DF6E7BDu, 0xFE9FB910u, 0xDE3CA69Fu, 0xBFD9860Eu, 0x9F7A9981u,
    0x2F21676Au, 0x0F8278E5u, 0x6E675874u, 0x4EC447FBu, 0xADAD1956u, 0x8D0E06D9u,
    0xECEB2648u, 0xCC4839C7u, 0x84344975u, 0xA49756FAu, 0xC572766Bu, 0xE5D169E4u,
    0x06B83749u, 0x261B28C6u, 0x47FE0857u, 0x675D17D8u, 0x894427E6u, 0xA9E73869u,
    0xC80218F8u, 0xE8A10777u, 0x0BC859DAu, 0x2B6B4655u, 0x4A8E66C4u, 0x6A2D794Bu,
    0x225109F9u, 0x02F21676u, 0x631736E7u, 0x43B42968u, 0xA0DD77C5u, 0x807E684Au,
    0xE19B48DBu, 0xC1385754u, 0x7163A9BFu, 0x51C0B630u, 0x302596A1u, 0x1086892Eu,
    0xF3EFD783u, 0xD34CC80Cu, 0xB2A9E89Du, 0x920AF712u, 0xDA7687A0u, 0xFAD5982Fu,
    0x9B30B8BEu, 0xBB93A731u, 0x58FAF99Cu, 0x7859E613u, 0x19BCC682u, 0x391FD90Du,
    0x6B837499u, 0x4B206B16u, 0x2AC54B87u, 0x0A665408u, 0xE90F0AA5u, 0xC9AC152Au,
    0xA84935BBu, 0x88EA2A34u, 0xC0965A86u, 0xE0354509u, 0x81D06598u, 0xA1737A17u,
    0x421A24BAu, 0x62B93B35u, 0x035C1BA4u, 0x23FF042Bu, 0x93A4FAC0u, 0xB307E54Fu,
    0xD2E2C5DEu, 0xF241DA51u, 0x112884FCu, 0x318B9B73u, 0x506EBBE2u, 0x70CDA46Du,
    0x38B1D4DFu, 0x1812CB50u, 0x79F7EBC1u, 0x5954F44Eu, 0xBA3DAAE3u, 0x9A9EB56Cu,
    0xFB7B95FDu, 0xDBD88A72u, 0x35C1BA4Cu, 0x1562A5C3u, 0x74878552u, 0x54249ADDu,
    0xB74DC470u, 0x97EEDBFFu, 0xF60BFB6Eu, 0xD6A8E4E1u, 0x9ED49453u, 0xBE778BDCu,
    0xDF92AB4Du, 0xFF31B4C2u, 0x1C58EA6Fu, 0x3CFBF5E0u, 0x5D1ED571u, 0x7DBDCAFEu,
    0xCDE63415u, 0xED452B9Au, 0x8CA00B0Bu, 0xAC031484u, 0x4F6A4A29u, 0x6FC955A6u,
    0x0E2C7537u, 0x2E8F6AB8u, 0x66F31A0Au, 0x46500585u, 0x27B52514u, 0x07163A9Bu,
    0xE47F6436u, 0xC4DC7BB9u, 0xA5395B28u, 0x859A44A7u,
};
inline uint32_t crcBoneTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBoneTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::core
