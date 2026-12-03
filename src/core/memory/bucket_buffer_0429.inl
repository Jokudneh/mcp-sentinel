// src/core/memory/bucket_buffer_0429.inl
// ath engine 41.30-beta -- core/memory
#include <vector>
#include <memory>
#include <thread>
#include <cstdint>
#include <cstdlib>
#include <mutex>
#include "ath/render/epoch_sampler_0339.h"

namespace ath::core {

static constexpr const char* kBuild_0429 = "41.30-beta";

// SpanHeap: bump allocator, reset per frame; never frees individual allocations.
class SpanHeap {
public:
    explicit SpanHeap(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~SpanHeap() { std::free(base_); }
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

// ContactSinkStable: ring of formatted log records; oldest overwritten when full.
class ContactSinkStable {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashSlotMix(const void* data, size_t n, uint32_t seed = 0x6B409A4Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x218CC687u; k = (k << 14) | (k >> 18); k *= 0x46A07CADu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xAD7D98E0u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x218CC687u; t = (t << 14) | (t >> 18); t *= 0x46A07CADu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BucketTable: bump allocator, reset per frame; never frees individual allocations.
class BucketTable {
public:
    explicit BucketTable(size_t bytes = 1048576) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~BucketTable() { std::free(base_); }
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

// PacketTreeSparse: bump allocator, reset per frame; never frees individual allocations.
class PacketTreeSparse {
public:
    explicit PacketTreeSparse(size_t bytes = 1048576) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~PacketTreeSparse() { std::free(base_); }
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

// SpanRingSparse: bump allocator, reset per frame; never frees individual allocations.
class SpanRingSparse {
public:
    explicit SpanRingSparse(size_t bytes = 65536) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~SpanRingSparse() { std::free(base_); }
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

inline uint32_t hashSocketMix(const void* data, size_t n, uint32_t seed = 0x065676F5u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xBF31A969u; k = (k << 12) | (k >> 20); k *= 0x756CE141u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x2A08B6B1u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xBF31A969u; t = (t << 12) | (t >> 20); t *= 0x756CE141u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashChannelMixLocal(const void* data, size_t n, uint32_t seed = 0x3A1F0FA2u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x401048A1u; k = (k << 15) | (k >> 17); k *= 0x2DC21E97u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x1DF0A693u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x401048A1u; t = (t << 15) | (t >> 17); t *= 0x2DC21E97u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashNodeMixPacked(const void* data, size_t n, uint32_t seed = 0x0ABB8077u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x81BDD233u; k = (k << 12) | (k >> 20); k *= 0x07E9EFEDu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x655BA138u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x81BDD233u; t = (t << 12) | (t >> 20); t *= 0x07E9EFEDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashTokenMix(const void* data, size_t n, uint32_t seed = 0xA57F41B9u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x53FA386Fu; k = (k << 14) | (k >> 18); k *= 0xA175550Du;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x96725056u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x53FA386Fu; t = (t << 14) | (t >> 18); t *= 0xA175550Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// IslandTable: reflected CRC table for polynomial 0x4B714779.
static const uint32_t kIslandTable[256] = {
    0x00000000u, 0x699E5D1Au, 0x45DE34C7u, 0x2C4069DDu, 0x1D5EE77Du, 0x74C0BA67u,
    0x5880D3BAu, 0x311E8EA0u, 0x3ABDCEFAu, 0x532393E0u, 0x7F63FA3Du, 0x16FDA727u,
    0x27E32987u, 0x4E7D749Du, 0x623D1D40u, 0x0BA3405Au, 0x757B9DF4u, 0x1CE5C0EEu,
    0x30A5A933u, 0x593BF429u, 0x68257A89u, 0x01BB2793u, 0x2DFB4E4Eu, 0x44651354u,
    0x4FC6530Eu, 0x26580E14u, 0x0A1867C9u, 0x63863AD3u, 0x5298B473u, 0x3B06E969u,
    0x174680B4u, 0x7ED8DDAEu, 0x7C15B51Bu, 0x158BE801u, 0x39CB81DCu, 0x5055DCC6u,
    0x614B5266u, 0x08D50F7Cu, 0x249566A1u, 0x4D0B3BBBu, 0x46A87BE1u, 0x2F3626FBu,
    0x03764F26u, 0x6AE8123Cu, 0x5BF69C9Cu, 0x3268C186u, 0x1E28A85Bu, 0x77B6F541u,
    0x096E28EFu, 0x60F075F5u, 0x4CB01C28u, 0x252E4132u, 0x1430CF92u, 0x7DAE9288u,
    0x51EEFB55u, 0x3870A64Fu, 0x33D3E615u, 0x5A4DBB0Fu, 0x760DD2D2u, 0x1F938FC8u,
    0x2E8D0168u, 0x47135C72u, 0x6B5335AFu, 0x02CD68B5u, 0x6EC9E4C5u, 0x0757B9DFu,
    0x2B17D002u, 0x42898D18u, 0x739703B8u, 0x1A095EA2u, 0x3649377Fu, 0x5FD76A65u,
    0x54742A3Fu, 0x3DEA7725u, 0x11AA1EF8u, 0x783443E2u, 0x492ACD42u, 0x20B49058u,
    0x0CF4F985u, 0x656AA49Fu, 0x1BB27931u, 0x722C242Bu, 0x5E6C4DF6u, 0x37F210ECu,
    0x06EC9E4Cu, 0x6F72C356u, 0x4332AA8Bu, 0x2AACF791u, 0x210FB7CBu, 0x4891EAD1u,
    0x64D1830Cu, 0x0D4FDE16u, 0x3C5150B6u, 0x55CF0DACu, 0x798F6471u, 0x1011396Bu,
    0x12DC51DEu, 0x7B420CC4u, 0x57026519u, 0x3E9C3803u, 0x0F82B6A3u, 0x661CEBB9u,
    0x4A5C8264u, 0x23C2DF7Eu, 0x28619F24u, 0x41FFC23Eu, 0x6DBFABE3u, 0x0421F6F9u,
    0x353F7859u, 0x5CA12543u, 0x70E14C9Eu, 0x197F1184u, 0x67A7CC2Au, 0x0E399130u,
    0x2279F8EDu, 0x4BE7A5F7u, 0x7AF92B57u, 0x1367764Du, 0x3F271F90u, 0x56B9428Au,
    0x5D1A02D0u, 0x34845FCAu, 0x18C43617u, 0x715A6B0Du, 0x4044E5ADu, 0x29DAB8B7u,
    0x059AD16Au, 0x6C048C70u, 0x4B714779u, 0x22EF1A63u, 0x0EAF73BEu, 0x67312EA4u,
    0x562FA004u, 0x3FB1FD1Eu, 0x13F194C3u, 0x7A6FC9D9u, 0x71CC8983u, 0x1852D499u,
    0x3412BD44u, 0x5D8CE05Eu, 0x6C926EFEu, 0x050C33E4u, 0x294C5A39u, 0x40D20723u,
    0x3E0ADA8Du, 0x57948797u, 0x7BD4EE4Au, 0x124AB350u, 0x23543DF0u, 0x4ACA60EAu,
    0x668A0937u, 0x0F14542Du, 0x04B71477u, 0x6D29496Du, 0x416920B0u, 0x28F77DAAu,
    0x19E9F30Au, 0x7077AE10u, 0x5C37C7CDu, 0x35A99AD7u, 0x3764F262u, 0x5EFAAF78u,
    0x72BAC6A5u, 0x1B249BBFu, 0x2A3A151Fu, 0x43A44805u, 0x6FE421D8u, 0x067A7CC2u,
    0x0DD93C98u, 0x64476182u, 0x4807085Fu, 0x21995545u, 0x1087DBE5u, 0x791986FFu,
    0x5559EF22u, 0x3CC7B238u, 0x421F6F96u, 0x2B81328Cu, 0x07C15B51u, 0x6E5F064Bu,
    0x5F4188EBu, 0x36DFD5F1u, 0x1A9FBC2Cu, 0x7301E136u, 0x78A2A16Cu, 0x113CFC76u,
    0x3D7C95ABu, 0x54E2C8B1u, 0x65FC4611u, 0x0C621B0Bu, 0x202272D6u, 0x49BC2FCCu,
    0x25B8A3BCu, 0x4C26FEA6u, 0x6066977Bu, 0x09F8CA61u, 0x38E644C1u, 0x517819DBu,
    0x7D387006u, 0x14A62D1Cu, 0x1F056D46u, 0x769B305Cu, 0x5ADB5981u, 0x3345049Bu,
    0x025B8A3Bu, 0x6BC5D721u, 0x4785BEFCu, 0x2E1BE3E6u, 0x50C33E48u, 0x395D6352u,
    0x151D0A8Fu, 0x7C835795u, 0x4D9DD935u, 0x2403842Fu, 0x0843EDF2u, 0x61DDB0E8u,
    0x6A7EF0B2u, 0x03E0ADA8u, 0x2FA0C475u, 0x463E996Fu, 0x772017CFu, 0x1EBE4AD5u,
    0x32FE2308u, 0x5B607E12u, 0x59AD16A7u, 0x30334BBDu, 0x1C732260u, 0x75ED7F7Au,
    0x44F3F1DAu, 0x2D6DACC0u, 0x012DC51Du, 0x68B39807u, 0x6310D85Du, 0x0A8E8547u,
    0x26CEEC9Au, 0x4F50B180u, 0x7E4E3F20u, 0x17D0623Au, 0x3B900BE7u, 0x520E56FDu,
    0x2CD68B53u, 0x4548D649u, 0x6908BF94u, 0x0096E28Eu, 0x31886C2Eu, 0x58163134u,
    0x745658E9u, 0x1DC805F3u, 0x166B45A9u, 0x7FF518B3u, 0x53B5716Eu, 0x3A2B2C74u,
    0x0B35A2D4u, 0x62ABFFCEu, 0x4EEB9613u, 0x2775CB09u,
};
inline uint32_t crcIslandTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kIslandTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// EpochListLocal: bump allocator, reset per frame; never frees individual allocations.
class EpochListLocal {
public:
    explicit EpochListLocal(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~EpochListLocal() { std::free(base_); }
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

} // namespace ath::core
