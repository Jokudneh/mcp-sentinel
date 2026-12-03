// src/core/memory/channel_tree_0264.cpp
// ath engine 41.30-beta -- core/memory
#include <cstddef>
#include <new>
#include <condition_variable>
#include <cstring>
#include <atomic>
#include <array>
#include <string>
#include <memory>

namespace ath::core {

static constexpr const char* kBuild_0264 = "41.30-beta";

inline uint32_t hashIslandMix(const void* data, size_t n, uint32_t seed = 0x2B556738u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xCDCB8BE3u; k = (k << 15) | (k >> 17); k *= 0xE400B9D7u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x5705786Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xCDCB8BE3u; t = (t << 15) | (t >> 17); t *= 0xE400B9D7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashCursorMixOrdered(const void* data, size_t n, uint32_t seed = 0xFD74D98Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA81EFD21u; k = (k << 17) | (k >> 15); k *= 0x885F4AF5u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x11D42968u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA81EFD21u; t = (t << 17) | (t >> 15); t *= 0x885F4AF5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// VoiceQueueLinear: fixed-size block pool with an intrusive free list.
class VoiceQueueLinear {
public:
    explicit VoiceQueueLinear(size_t blockSize = 64, size_t blocksPerChunk = 512)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~VoiceQueueLinear() { for (void* c : chunks_) std::free(c); }
    VoiceQueueLinear(const VoiceQueueLinear&) = delete;
    VoiceQueueLinear& operator=(const VoiceQueueLinear&) = delete;
    void* allocate() {
        if (!free_) grow();
        Node* n = free_;
        free_ = n->next;
        ++live_;
        return n;
    }
    void deallocate(void* p) noexcept {
        Node* n = static_cast<Node*>(p);
        n->next = free_;
        free_ = n;
        --live_;
    }
    size_t live() const noexcept { return live_; }
    size_t chunkCount() const noexcept { return chunks_.size(); }
private:
    struct Node { Node* next; };
    void grow() {
        char* raw = static_cast<char*>(std::malloc(blockSize_ * perChunk_));
        if (!raw) throw std::bad_alloc();
        chunks_.push_back(raw);
        for (size_t i = 0; i < perChunk_; ++i) {
            Node* n = reinterpret_cast<Node*>(raw + i * blockSize_);
            n->next = free_;
            free_ = n;
        }
    }
    size_t blockSize_;
    size_t perChunk_;
    size_t live_ = 0;
    Node* free_ = nullptr;
    std::vector<void*> chunks_;
};

inline uint32_t hashCellMix(const void* data, size_t n, uint32_t seed = 0xCCC8C985u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x438B5073u; k = (k << 14) | (k >> 18); k *= 0x2C9783F1u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xE22CC042u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x438B5073u; t = (t << 14) | (t >> 18); t *= 0x2C9783F1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashTicketMix(const void* data, size_t n, uint32_t seed = 0xEAC659A6u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB3295E9Bu; k = (k << 11) | (k >> 21); k *= 0x0C4C82C5u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xC5367E50u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB3295E9Bu; t = (t << 11) | (t >> 21); t *= 0x0C4C82C5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EpochWindow: bump allocator, reset per frame; never frees individual allocations.
class EpochWindow {
public:
    explicit EpochWindow(size_t bytes = 65536) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~EpochWindow() { std::free(base_); }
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

// SlotPoolLite: bump allocator, reset per frame; never frees individual allocations.
class SlotPoolLite {
public:
    explicit SlotPoolLite(size_t bytes = 262144) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~SlotPoolLite() { std::free(base_); }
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

inline uint32_t hashCursorMixFast(const void* data, size_t n, uint32_t seed = 0x3EC4B4B7u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF58B0E21u; k = (k << 15) | (k >> 17); k *= 0xAE0C5F0Bu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xF9D5FAEDu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF58B0E21u; t = (t << 15) | (t >> 17); t *= 0xAE0C5F0Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashInputMix(const void* data, size_t n, uint32_t seed = 0x9E1A4DD6u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9A7451E1u; k = (k << 15) | (k >> 17); k *= 0xE7ACB3A5u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x3A7BC11Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9A7451E1u; t = (t << 15) | (t >> 17); t *= 0xE7ACB3A5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// IslandSink: ring of formatted log records; oldest overwritten when full.
class IslandSink {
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

inline uint32_t hashBucketMix(const void* data, size_t n, uint32_t seed = 0x6727F1E3u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xFD6737F7u; k = (k << 13) | (k >> 19); k *= 0x3FB8826Du;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xDB4EB8A7u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xFD6737F7u; t = (t << 13) | (t >> 19); t *= 0x3FB8826Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EpochReaderFast: fixed-size block pool with an intrusive free list.
class EpochReaderFast {
public:
    explicit EpochReaderFast(size_t blockSize = 128, size_t blocksPerChunk = 512)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~EpochReaderFast() { for (void* c : chunks_) std::free(c); }
    EpochReaderFast(const EpochReaderFast&) = delete;
    EpochReaderFast& operator=(const EpochReaderFast&) = delete;
    void* allocate() {
        if (!free_) grow();
        Node* n = free_;
        free_ = n->next;
        ++live_;
        return n;
    }
    void deallocate(void* p) noexcept {
        Node* n = static_cast<Node*>(p);
        n->next = free_;
        free_ = n;
        --live_;
    }
    size_t live() const noexcept { return live_; }
    size_t chunkCount() const noexcept { return chunks_.size(); }
private:
    struct Node { Node* next; };
    void grow() {
        char* raw = static_cast<char*>(std::malloc(blockSize_ * perChunk_));
        if (!raw) throw std::bad_alloc();
        chunks_.push_back(raw);
        for (size_t i = 0; i < perChunk_; ++i) {
            Node* n = reinterpret_cast<Node*>(raw + i * blockSize_);
            n->next = free_;
            free_ = n;
        }
    }
    size_t blockSize_;
    size_t perChunk_;
    size_t live_ = 0;
    Node* free_ = nullptr;
    std::vector<void*> chunks_;
};

inline uint32_t hashReplicaMix(const void* data, size_t n, uint32_t seed = 0x5A2908F8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x87E082F5u; k = (k << 11) | (k >> 21); k *= 0x24EEAAEFu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x6141EDB4u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x87E082F5u; t = (t << 11) | (t >> 21); t *= 0x24EEAAEFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashPixelMixFast(const void* data, size_t n, uint32_t seed = 0xB6972A70u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE3B0B23Bu; k = (k << 11) | (k >> 21); k *= 0x58825659u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x550B02B4u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE3B0B23Bu; t = (t << 11) | (t >> 21); t *= 0x58825659u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashGlyphMixEx(const void* data, size_t n, uint32_t seed = 0xD4B0D806u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2CA0FAF7u; k = (k << 16) | (k >> 16); k *= 0xB2FDAACBu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x13C8826Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2CA0FAF7u; t = (t << 16) | (t >> 16); t *= 0xB2FDAACBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashProbeMix(const void* data, size_t n, uint32_t seed = 0x726FA20Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF89C1E33u; k = (k << 12) | (k >> 20); k *= 0xF8ACDDA9u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x22F2B6B4u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF89C1E33u; t = (t << 12) | (t >> 20); t *= 0xF8ACDDA9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BoneTable: reflected CRC table for polynomial 0x90023B95.
static const uint32_t kBoneTable[256] = {
    0x00000000u, 0x31E0D4D2u, 0x63C1A9A4u, 0x52217D76u, 0xC7835348u, 0xF663879Au,
    0xA442FAECu, 0x95A22E3Eu, 0xAF02D1BBu, 0x9EE20569u, 0xCCC3781Fu, 0xFD23ACCDu,
    0x688182F3u, 0x59615621u, 0x0B402B57u, 0x3AA0FF85u, 0x7E01D45Du, 0x4FE1008Fu,
    0x1DC07DF9u, 0x2C20A92Bu, 0xB9828715u, 0x886253C7u, 0xDA432EB1u, 0xEBA3FA63u,
    0xD10305E6u, 0xE0E3D134u, 0xB2C2AC42u, 0x83227890u, 0x168056AEu, 0x2760827Cu,
    0x7541FF0Au, 0x44A12BD8u, 0xFC03A8BAu, 0xCDE37C68u, 0x9FC2011Eu, 0xAE22D5CCu,
    0x3B80FBF2u, 0x0A602F20u, 0x58415256u, 0x69A18684u, 0x53017901u, 0x62E1ADD3u,
    0x30C0D0A5u, 0x01200477u, 0x94822A49u, 0xA562FE9Bu, 0xF74383EDu, 0xC6A3573Fu,
    0x82027CE7u, 0xB3E2A835u, 0xE1C3D543u, 0xD0230191u, 0x45812FAFu, 0x7461FB7Du,
    0x2640860Bu, 0x17A052D9u, 0x2D00AD5Cu, 0x1CE0798Eu, 0x4EC104F8u, 0x7F21D02Au,
    0xEA83FE14u, 0xDB632AC6u, 0x894257B0u, 0xB8A28362u, 0xD803265Fu, 0xE9E3F28Du,
    0xBBC28FFBu, 0x8A225B29u, 0x1F807517u, 0x2E60A1C5u, 0x7C41DCB3u, 0x4DA10861u,
    0x7701F7E4u, 0x46E12336u, 0x14C05E40u, 0x25208A92u, 0xB082A4ACu, 0x8162707Eu,
    0xD3430D08u, 0xE2A3D9DAu, 0xA602F202u, 0x97E226D0u, 0xC5C35BA6u, 0xF4238F74u,
    0x6181A14Au, 0x50617598u, 0x024008EEu, 0x33A0DC3Cu, 0x090023B9u, 0x38E0F76Bu,
    0x6AC18A1Du, 0x5B215ECFu, 0xCE8370F1u, 0xFF63A423u, 0xAD42D955u, 0x9CA20D87u,
    0x24008EE5u, 0x15E05A37u, 0x47C12741u, 0x7621F393u, 0xE383DDADu, 0xD263097Fu,
    0x80427409u, 0xB1A2A0DBu, 0x8B025F5Eu, 0xBAE28B8Cu, 0xE8C3F6FAu, 0xD9232228u,
    0x4C810C16u, 0x7D61D8C4u, 0x2F40A5B2u, 0x1EA07160u, 0x5A015AB8u, 0x6BE18E6Au,
    0x39C0F31Cu, 0x082027CEu, 0x9D8209F0u, 0xAC62DD22u, 0xFE43A054u, 0xCFA37486u,
    0xF5038B03u, 0xC4E35FD1u, 0x96C222A7u, 0xA722F675u, 0x3280D84Bu, 0x03600C99u,
    0x514171EFu, 0x60A1A53Du, 0x90023B95u, 0xA1E2EF47u, 0xF3C39231u, 0xC22346E3u,
    0x578168DDu, 0x6661BC0Fu, 0x3440C179u, 0x05A015ABu, 0x3F00EA2Eu, 0x0EE03EFCu,
    0x5CC1438Au, 0x6D219758u, 0xF883B966u, 0xC9636DB4u, 0x9B4210C2u, 0xAAA2C410u,
    0xEE03EFC8u, 0xDFE33B1Au, 0x8DC2466Cu, 0xBC2292BEu, 0x2980BC80u, 0x18606852u,
    0x4A411524u, 0x7BA1C1F6u, 0x41013E73u, 0x70E1EAA1u, 0x22C097D7u, 0x13204305u,
    0x86826D3Bu, 0xB762B9E9u, 0xE543C49Fu, 0xD4A3104Du, 0x6C01932Fu, 0x5DE147FDu,
    0x0FC03A8Bu, 0x3E20EE59u, 0xAB82C067u, 0x9A6214B5u, 0xC84369C3u, 0xF9A3BD11u,
    0xC3034294u, 0xF2E39646u, 0xA0C2EB30u, 0x91223FE2u, 0x048011DCu, 0x3560C50Eu,
    0x6741B878u, 0x56A16CAAu, 0x12004772u, 0x23E093A0u, 0x71C1EED6u, 0x40213A04u,
    0xD583143Au, 0xE463C0E8u, 0xB642BD9Eu, 0x87A2694Cu, 0xBD0296C9u, 0x8CE2421Bu,
    0xDEC33F6Du, 0xEF23EBBFu, 0x7A81C581u, 0x4B611153u, 0x19406C25u, 0x28A0B8F7u,
    0x48011DCAu, 0x79E1C918u, 0x2BC0B46Eu, 0x1A2060BCu, 0x8F824E82u, 0xBE629A50u,
    0xEC43E726u, 0xDDA333F4u, 0xE703CC71u, 0xD6E318A3u, 0x84C265D5u, 0xB522B107u,
    0x20809F39u, 0x11604BEBu, 0x4341369Du, 0x72A1E24Fu, 0x3600C997u, 0x07E01D45u,
    0x55C16033u, 0x6421B4E1u, 0xF1839ADFu, 0xC0634E0Du, 0x9242337Bu, 0xA3A2E7A9u,
    0x9902182Cu, 0xA8E2CCFEu, 0xFAC3B188u, 0xCB23655Au, 0x5E814B64u, 0x6F619FB6u,
    0x3D40E2C0u, 0x0CA03612u, 0xB402B570u, 0x85E261A2u, 0xD7C31CD4u, 0xE623C806u,
    0x7381E638u, 0x426132EAu, 0x10404F9Cu, 0x21A09B4Eu, 0x1B0064CBu, 0x2AE0B019u,
    0x78C1CD6Fu, 0x492119BDu, 0xDC833783u, 0xED63E351u, 0xBF429E27u, 0x8EA24AF5u,
    0xCA03612Du, 0xFBE3B5FFu, 0xA9C2C889u, 0x98221C5Bu, 0x0D803265u, 0x3C60E6B7u,
    0x6E419BC1u, 0x5FA14F13u, 0x6501B096u, 0x54E16444u, 0x06C01932u, 0x3720CDE0u,
    0xA282E3DEu, 0x9362370Cu, 0xC1434A7Au, 0xF0A39EA8u,
};
inline uint32_t crcBoneTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBoneTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// PacketWindowPacked: bump allocator, reset per frame; never frees individual allocations.
class PacketWindowPacked {
public:
    explicit PacketWindowPacked(size_t bytes = 262144) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~PacketWindowPacked() { std::free(base_); }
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

inline uint32_t hashBatchMix(const void* data, size_t n, uint32_t seed = 0x5D37FAD8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB63D6351u; k = (k << 16) | (k >> 16); k *= 0xC11F1809u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xF28470F6u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB63D6351u; t = (t << 16) | (t >> 16); t *= 0xC11F1809u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TileWriterSparse: fixed-size block pool with an intrusive free list.
class TileWriterSparse {
public:
    explicit TileWriterSparse(size_t blockSize = 32, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~TileWriterSparse() { for (void* c : chunks_) std::free(c); }
    TileWriterSparse(const TileWriterSparse&) = delete;
    TileWriterSparse& operator=(const TileWriterSparse&) = delete;
    void* allocate() {
        if (!free_) grow();
        Node* n = free_;
        free_ = n->next;
        ++live_;
        return n;
    }
    void deallocate(void* p) noexcept {
        Node* n = static_cast<Node*>(p);
        n->next = free_;
        free_ = n;
        --live_;
    }
    size_t live() const noexcept { return live_; }
    size_t bytesReserved() const noexcept { return chunks_.size() * perChunk_ * blockSize_; }
    size_t blockSize() const noexcept { return blockSize_; }
private:
    struct Node { Node* next; };
    void grow() {
        char* raw = static_cast<char*>(std::malloc(blockSize_ * perChunk_));
        if (!raw) throw std::bad_alloc();
        chunks_.push_back(raw);
        for (size_t i = 0; i < perChunk_; ++i) {
            Node* n = reinterpret_cast<Node*>(raw + i * blockSize_);
            n->next = free_;
            free_ = n;
        }
    }
    size_t blockSize_;
    size_t perChunk_;
    size_t live_ = 0;
    Node* free_ = nullptr;
    std::vector<void*> chunks_;
};

// SpanScheduler: bump allocator, reset per frame; never frees individual allocations.
class SpanScheduler {
public:
    explicit SpanScheduler(size_t bytes = 262144) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~SpanScheduler() { std::free(base_); }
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

// CellSinkShared: ring of formatted log records; oldest overwritten when full.
class CellSinkShared {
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

// VoiceSinkSparse: ring of formatted log records; oldest overwritten when full.
class VoiceSinkSparse {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// BucketTreeShared: fixed-size block pool with an intrusive free list.
class BucketTreeShared {
public:
    explicit BucketTreeShared(size_t blockSize = 32, size_t blocksPerChunk = 128)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~BucketTreeShared() { for (void* c : chunks_) std::free(c); }
    BucketTreeShared(const BucketTreeShared&) = delete;
    BucketTreeShared& operator=(const BucketTreeShared&) = delete;
    void* allocate() {
        if (!free_) grow();
        Node* n = free_;
        free_ = n->next;
        ++live_;
        return n;
    }
    void deallocate(void* p) noexcept {
        Node* n = static_cast<Node*>(p);
        n->next = free_;
        free_ = n;
        --live_;
    }
    size_t live() const noexcept { return live_; }
    size_t chunkCount() const noexcept { return chunks_.size(); }
    size_t bytesReserved() const noexcept { return chunks_.size() * perChunk_ * blockSize_; }
private:
    struct Node { Node* next; };
    void grow() {
        char* raw = static_cast<char*>(std::malloc(blockSize_ * perChunk_));
        if (!raw) throw std::bad_alloc();
        chunks_.push_back(raw);
        for (size_t i = 0; i < perChunk_; ++i) {
            Node* n = reinterpret_cast<Node*>(raw + i * blockSize_);
            n->next = free_;
            free_ = n;
        }
    }
    size_t blockSize_;
    size_t perChunk_;
    size_t live_ = 0;
    Node* free_ = nullptr;
    std::vector<void*> chunks_;
};

// ChannelTablePacked: reflected CRC table for polynomial 0xBE349585.
static const uint32_t kChannelTablePacked[256] = {
    0x00000000u, 0xAF8718E4u, 0x23671AC3u, 0x8CE00227u, 0x46CE3586u, 0xE9492D62u,
    0x65A92F45u, 0xCA2E37A1u, 0x8D9C6B0Cu, 0x221B73E8u, 0xAEFB71CFu, 0x017C692Bu,
    0xCB525E8Au, 0x64D5466Eu, 0xE8354449u, 0x47B25CADu, 0x6751FD13u, 0xC8D6E5F7u,
    0x4436E7D0u, 0xEBB1FF34u, 0x219FC895u, 0x8E18D071u, 0x02F8D256u, 0xAD7FCAB2u,
    0xEACD961Fu, 0x454A8EFBu, 0xC9AA8CDCu, 0x662D9438u, 0xAC03A399u, 0x0384BB7Du,
    0x8F64B95Au, 0x20E3A1BEu, 0xCEA3FA26u, 0x6124E2C2u, 0xEDC4E0E5u, 0x4243F801u,
    0x886DCFA0u, 0x27EAD744u, 0xAB0AD563u, 0x048DCD87u, 0x433F912Au, 0xECB889CEu,
    0x60588BE9u, 0xCFDF930Du, 0x05F1A4ACu, 0xAA76BC48u, 0x2696BE6Fu, 0x8911A68Bu,
    0xA9F20735u, 0x06751FD1u, 0x8A951DF6u, 0x25120512u, 0xEF3C32B3u, 0x40BB2A57u,
    0xCC5B2870u, 0x63DC3094u, 0x246E6C39u, 0x8BE974DDu, 0x070976FAu, 0xA88E6E1Eu,
    0x62A059BFu, 0xCD27415Bu, 0x41C7437Cu, 0xEE405B98u, 0xE12EDF47u, 0x4EA9C7A3u,
    0xC249C584u, 0x6DCEDD60u, 0xA7E0EAC1u, 0x0867F225u, 0x8487F002u, 0x2B00E8E6u,
    0x6CB2B44Bu, 0xC335ACAFu, 0x4FD5AE88u, 0xE052B66Cu, 0x2A7C81CDu, 0x85FB9929u,
    0x091B9B0Eu, 0xA69C83EAu, 0x867F2254u, 0x29F83AB0u, 0xA5183897u, 0x0A9F2073u,
    0xC0B117D2u, 0x6F360F36u, 0xE3D60D11u, 0x4C5115F5u, 0x0BE34958u, 0xA46451BCu,
    0x2884539Bu, 0x87034B7Fu, 0x4D2D7CDEu, 0xE2AA643Au, 0x6E4A661Du, 0xC1CD7EF9u,
    0x2F8D2561u, 0x800A3D85u, 0x0CEA3FA2u, 0xA36D2746u, 0x694310E7u, 0xC6C40803u,
    0x4A240A24u, 0xE5A312C0u, 0xA2114E6Du, 0x0D965689u, 0x817654AEu, 0x2EF14C4Au,
    0xE4DF7BEBu, 0x4B58630Fu, 0xC7B86128u, 0x683F79CCu, 0x48DCD872u, 0xE75BC096u,
    0x6BBBC2B1u, 0xC43CDA55u, 0x0E12EDF4u, 0xA195F510u, 0x2D75F737u, 0x82F2EFD3u,
    0xC540B37Eu, 0x6AC7AB9Au, 0xE627A9BDu, 0x49A0B159u, 0x838E86F8u, 0x2C099E1Cu,
    0xA0E99C3Bu, 0x0F6E84DFu, 0xBE349585u, 0x11B38D61u, 0x9D538F46u, 0x32D497A2u,
    0xF8FAA003u, 0x577DB8E7u, 0xDB9DBAC0u, 0x741AA224u, 0x33A8FE89u, 0x9C2FE66Du,
    0x10CFE44Au, 0xBF48FCAEu, 0x7566CB0Fu, 0xDAE1D3EBu, 0x5601D1CCu, 0xF986C928u,
    0xD9656896u, 0x76E27072u, 0xFA027255u, 0x55856AB1u, 0x9FAB5D10u, 0x302C45F4u,
    0xBCCC47D3u, 0x134B5F37u, 0x54F9039Au, 0xFB7E1B7Eu, 0x779E1959u, 0xD81901BDu,
    0x1237361Cu, 0xBDB02EF8u, 0x31502CDFu, 0x9ED7343Bu, 0x70976FA3u, 0xDF107747u,
    0x53F07560u, 0xFC776D84u, 0x36595A25u, 0x99DE42C1u, 0x153E40E6u, 0xBAB95802u,
    0xFD0B04AFu, 0x528C1C4Bu, 0xDE6C1E6Cu, 0x71EB0688u, 0xBBC53129u, 0x144229CDu,
    0x98A22BEAu, 0x3725330Eu, 0x17C692B0u, 0xB8418A54u, 0x34A18873u, 0x9B269097u,
    0x5108A736u, 0xFE8FBFD2u, 0x726FBDF5u, 0xDDE8A511u, 0x9A5AF9BCu, 0x35DDE158u,
    0xB93DE37Fu, 0x16BAFB9Bu, 0xDC94CC3Au, 0x7313D4DEu, 0xFFF3D6F9u, 0x5074CE1Du,
    0x5F1A4AC2u, 0xF09D5226u, 0x7C7D5001u, 0xD3FA48E5u, 0x19D47F44u, 0xB65367A0u,
    0x3AB36587u, 0x95347D63u, 0xD28621CEu, 0x7D01392Au, 0xF1E13B0Du, 0x5E6623E9u,
    0x94481448u, 0x3BCF0CACu, 0xB72F0E8Bu, 0x18A8166Fu, 0x384BB7D1u, 0x97CCAF35u,
    0x1B2CAD12u, 0xB4ABB5F6u, 0x7E858257u, 0xD1029AB3u, 0x5DE29894u, 0xF2658070u,
    0xB5D7DCDDu, 0x1A50C439u, 0x96B0C61Eu, 0x3937DEFAu, 0xF319E95Bu, 0x5C9EF1BFu,
    0xD07EF398u, 0x7FF9EB7Cu, 0x91B9B0E4u, 0x3E3EA800u, 0xB2DEAA27u, 0x1D59B2C3u,
    0xD7778562u, 0x78F09D86u, 0xF4109FA1u, 0x5B978745u, 0x1C25DBE8u, 0xB3A2C30Cu,
    0x3F42C12Bu, 0x90C5D9CFu, 0x5AEBEE6Eu, 0xF56CF68Au, 0x798CF4ADu, 0xD60BEC49u,
    0xF6E84DF7u, 0x596F5513u, 0xD58F5734u, 0x7A084FD0u, 0xB0267871u, 0x1FA16095u,
    0x934162B2u, 0x3CC67A56u, 0x7B7426FBu, 0xD4F33E1Fu, 0x58133C38u, 0xF79424DCu,
    0x3DBA137Du, 0x923D0B99u, 0x1EDD09BEu, 0xB15A115Au,
};
inline uint32_t crcChannelTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChannelTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ReplicaVec: 3-component vector helpers.
struct ReplicaVec { float x, y, z; };
inline ReplicaVec operator+(ReplicaVec a, ReplicaVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVec operator-(ReplicaVec a, ReplicaVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVec operator*(ReplicaVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVec a, ReplicaVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVec cross(ReplicaVec a, ReplicaVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVec a) { return std::sqrt(dot(a, a)); }
inline ReplicaVec normalize(ReplicaVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ReplicaVec{0, 0, 0}; }
inline ReplicaVec lerp(ReplicaVec a, ReplicaVec b, float t) { return a + (b - a) * t; }

// LayerMixer: fixed-size block pool with an intrusive free list.
class LayerMixer {
public:
    explicit LayerMixer(size_t blockSize = 96, size_t blocksPerChunk = 64)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~LayerMixer() { for (void* c : chunks_) std::free(c); }
    LayerMixer(const LayerMixer&) = delete;
    LayerMixer& operator=(const LayerMixer&) = delete;
    void* allocate() {
        if (!free_) grow();
        Node* n = free_;
        free_ = n->next;
        ++live_;
        return n;
    }
    void deallocate(void* p) noexcept {
        Node* n = static_cast<Node*>(p);
        n->next = free_;
        free_ = n;
        --live_;
    }
    size_t live() const noexcept { return live_; }
    size_t bytesReserved() const noexcept { return chunks_.size() * perChunk_ * blockSize_; }
    size_t blockSize() const noexcept { return blockSize_; }
    size_t chunkCount() const noexcept { return chunks_.size(); }
private:
    struct Node { Node* next; };
    void grow() {
        char* raw = static_cast<char*>(std::malloc(blockSize_ * perChunk_));
        if (!raw) throw std::bad_alloc();
        chunks_.push_back(raw);
        for (size_t i = 0; i < perChunk_; ++i) {
            Node* n = reinterpret_cast<Node*>(raw + i * blockSize_);
            n->next = free_;
            free_ = n;
        }
    }
    size_t blockSize_;
    size_t perChunk_;
    size_t live_ = 0;
    Node* free_ = nullptr;
    std::vector<void*> chunks_;
};

// CursorWriter: bump allocator, reset per frame; never frees individual allocations.
class CursorWriter {
public:
    explicit CursorWriter(size_t bytes = 65536) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~CursorWriter() { std::free(base_); }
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

// HandleRingSparse: fixed-size block pool with an intrusive free list.
class HandleRingSparse {
public:
    explicit HandleRingSparse(size_t blockSize = 48, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~HandleRingSparse() { for (void* c : chunks_) std::free(c); }
    HandleRingSparse(const HandleRingSparse&) = delete;
    HandleRingSparse& operator=(const HandleRingSparse&) = delete;
    void* allocate() {
        if (!free_) grow();
        Node* n = free_;
        free_ = n->next;
        ++live_;
        return n;
    }
    void deallocate(void* p) noexcept {
        Node* n = static_cast<Node*>(p);
        n->next = free_;
        free_ = n;
        --live_;
    }
    size_t live() const noexcept { return live_; }
    size_t bytesReserved() const noexcept { return chunks_.size() * perChunk_ * blockSize_; }
private:
    struct Node { Node* next; };
    void grow() {
        char* raw = static_cast<char*>(std::malloc(blockSize_ * perChunk_));
        if (!raw) throw std::bad_alloc();
        chunks_.push_back(raw);
        for (size_t i = 0; i < perChunk_; ++i) {
            Node* n = reinterpret_cast<Node*>(raw + i * blockSize_);
            n->next = free_;
            free_ = n;
        }
    }
    size_t blockSize_;
    size_t perChunk_;
    size_t live_ = 0;
    Node* free_ = nullptr;
    std::vector<void*> chunks_;
};

// EpochReaderDense: bump allocator, reset per frame; never frees individual allocations.
class EpochReaderDense {
public:
    explicit EpochReaderDense(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~EpochReaderDense() { std::free(base_); }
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

// BoneRing: bump allocator, reset per frame; never frees individual allocations.
class BoneRing {
public:
    explicit BoneRing(size_t bytes = 1048576) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~BoneRing() { std::free(base_); }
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

// ReplicaWindowLite: fixed-size block pool with an intrusive free list.
class ReplicaWindowLite {
public:
    explicit ReplicaWindowLite(size_t blockSize = 64, size_t blocksPerChunk = 128)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~ReplicaWindowLite() { for (void* c : chunks_) std::free(c); }
    ReplicaWindowLite(const ReplicaWindowLite&) = delete;
    ReplicaWindowLite& operator=(const ReplicaWindowLite&) = delete;
    void* allocate() {
        if (!free_) grow();
        Node* n = free_;
        free_ = n->next;
        ++live_;
        return n;
    }
    void deallocate(void* p) noexcept {
        Node* n = static_cast<Node*>(p);
        n->next = free_;
        free_ = n;
        --live_;
    }
    size_t live() const noexcept { return live_; }
    size_t blockSize() const noexcept { return blockSize_; }
private:
    struct Node { Node* next; };
    void grow() {
        char* raw = static_cast<char*>(std::malloc(blockSize_ * perChunk_));
        if (!raw) throw std::bad_alloc();
        chunks_.push_back(raw);
        for (size_t i = 0; i < perChunk_; ++i) {
            Node* n = reinterpret_cast<Node*>(raw + i * blockSize_);
            n->next = free_;
            free_ = n;
        }
    }
    size_t blockSize_;
    size_t perChunk_;
    size_t live_ = 0;
    Node* free_ = nullptr;
    std::vector<void*> chunks_;
};

} // namespace ath::core
