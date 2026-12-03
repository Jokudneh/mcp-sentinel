// src/core/memory/lane_tree_0362.cpp
// ath engine 41.30-beta -- core/memory
#include <cstdlib>
#include <array>
#include <cstdint>
#include <cstddef>
#include <utility>
#include <new>
#include <string>

namespace ath::core {

static constexpr const char* kBuild_0362 = "41.30-beta";

inline uint32_t hashSocketMix(const void* data, size_t n, uint32_t seed = 0x9CDECA3Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3DA98337u; k = (k << 17) | (k >> 15); k *= 0xF0B50F0Du;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x1F591C56u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3DA98337u; t = (t << 17) | (t >> 15); t *= 0xF0B50F0Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ShardFilterDense: fixed-size block pool with an intrusive free list.
class ShardFilterDense {
public:
    explicit ShardFilterDense(size_t blockSize = 48, size_t blocksPerChunk = 64)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~ShardFilterDense() { for (void* c : chunks_) std::free(c); }
    ShardFilterDense(const ShardFilterDense&) = delete;
    ShardFilterDense& operator=(const ShardFilterDense&) = delete;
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
    size_t chunkCount() const noexcept { return chunks_.size(); }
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

inline uint32_t hashShardMixMt(const void* data, size_t n, uint32_t seed = 0xCF3F60EAu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x1C518489u; k = (k << 17) | (k >> 15); k *= 0xFB5C7DB1u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xCD158AAEu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x1C518489u; t = (t << 17) | (t >> 15); t *= 0xFB5C7DB1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashNodeMixShared(const void* data, size_t n, uint32_t seed = 0x5C806DDFu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x91055289u; k = (k << 11) | (k >> 21); k *= 0x937AE08Du;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x7DB37DE3u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x91055289u; t = (t << 11) | (t >> 21); t *= 0x937AE08Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PacketResolverLinear: bump allocator, reset per frame; never frees individual allocations.
class PacketResolverLinear {
public:
    explicit PacketResolverLinear(size_t bytes = 262144) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~PacketResolverLinear() { std::free(base_); }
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

// ProbeTrackerLinear: bump allocator, reset per frame; never frees individual allocations.
class ProbeTrackerLinear {
public:
    explicit ProbeTrackerLinear(size_t bytes = 1048576) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~ProbeTrackerLinear() { std::free(base_); }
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

// VoiceTable: fixed-size block pool with an intrusive free list.
class VoiceTable {
public:
    explicit VoiceTable(size_t blockSize = 32, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~VoiceTable() { for (void* c : chunks_) std::free(c); }
    VoiceTable(const VoiceTable&) = delete;
    VoiceTable& operator=(const VoiceTable&) = delete;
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
    size_t chunkCount() const noexcept { return chunks_.size(); }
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

// SlotTablePacked: reflected CRC table for polynomial 0x3364FA15.
static const uint32_t kSlotTablePacked[256] = {
    0x00000000u, 0x0B85DC0Bu, 0x170BB816u, 0x1C8E641Du, 0x2E17702Cu, 0x2592AC27u,
    0x391CC83Au, 0x32991431u, 0x3AE71473u, 0x3162C878u, 0x2DECAC65u, 0x2669706Eu,
    0x14F0645Fu, 0x1F75B854u, 0x03FBDC49u, 0x087E0042u, 0x1307DCCDu, 0x188200C6u,
    0x040C64DBu, 0x0F89B8D0u, 0x3D10ACE1u, 0x369570EAu, 0x2A1B14F7u, 0x219EC8FCu,
    0x29E0C8BEu, 0x226514B5u, 0x3EEB70A8u, 0x356EACA3u, 0x07F7B892u, 0x0C726499u,
    0x10FC0084u, 0x1B79DC8Fu, 0x260FB99Au, 0x2D8A6591u, 0x3104018Cu, 0x3A81DD87u,
    0x0818C9B6u, 0x039D15BDu, 0x1F1371A0u, 0x1496ADABu, 0x1CE8ADE9u, 0x176D71E2u,
    0x0BE315FFu, 0x0066C9F4u, 0x32FFDDC5u, 0x397A01CEu, 0x25F465D3u, 0x2E71B9D8u,
    0x35086557u, 0x3E8DB95Cu, 0x2203DD41u, 0x2986014Au, 0x1B1F157Bu, 0x109AC970u,
    0x0C14AD6Du, 0x07917166u, 0x0FEF7124u, 0x046AAD2Fu, 0x18E4C932u, 0x13611539u,
    0x21F80108u, 0x2A7DDD03u, 0x36F3B91Eu, 0x3D766515u, 0x2AD6871Fu, 0x21535B14u,
    0x3DDD3F09u, 0x3658E302u, 0x04C1F733u, 0x0F442B38u, 0x13CA4F25u, 0x184F932Eu,
    0x1031936Cu, 0x1BB44F67u, 0x073A2B7Au, 0x0CBFF771u, 0x3E26E340u, 0x35A33F4Bu,
    0x292D5B56u, 0x22A8875Du, 0x39D15BD2u, 0x325487D9u, 0x2EDAE3C4u, 0x255F3FCFu,
    0x17C62BFEu, 0x1C43F7F5u, 0x00CD93E8u, 0x0B484FE3u, 0x03364FA1u, 0x08B393AAu,
    0x143DF7B7u, 0x1FB82BBCu, 0x2D213F8Du, 0x26A4E386u, 0x3A2A879Bu, 0x31AF5B90u,
    0x0CD93E85u, 0x075CE28Eu, 0x1BD28693u, 0x10575A98u, 0x22CE4EA9u, 0x294B92A2u,
    0x35C5F6BFu, 0x3E402AB4u, 0x363E2AF6u, 0x3DBBF6FDu, 0x213592E0u, 0x2AB04EEBu,
    0x18295ADAu, 0x13AC86D1u, 0x0F22E2CCu, 0x04A73EC7u, 0x1FDEE248u, 0x145B3E43u,
    0x08D55A5Eu, 0x03508655u, 0x31C99264u, 0x3A4C4E6Fu, 0x26C22A72u, 0x2D47F679u,
    0x2539F63Bu, 0x2EBC2A30u, 0x32324E2Du, 0x39B79226u, 0x0B2E8617u, 0x00AB5A1Cu,
    0x1C253E01u, 0x17A0E20Au, 0x3364FA15u, 0x38E1261Eu, 0x246F4203u, 0x2FEA9E08u,
    0x1D738A39u, 0x16F65632u, 0x0A78322Fu, 0x01FDEE24u, 0x0983EE66u, 0x0206326Du,
    0x1E885670u, 0x150D8A7Bu, 0x27949E4Au, 0x2C114241u, 0x309F265Cu, 0x3B1AFA57u,
    0x206326D8u, 0x2BE6FAD3u, 0x37689ECEu, 0x3CED42C5u, 0x0E7456F4u, 0x05F18AFFu,
    0x197FEEE2u, 0x12FA32E9u, 0x1A8432ABu, 0x1101EEA0u, 0x0D8F8ABDu, 0x060A56B6u,
    0x34934287u, 0x3F169E8Cu, 0x2398FA91u, 0x281D269Au, 0x156B438Fu, 0x1EEE9F84u,
    0x0260FB99u, 0x09E52792u, 0x3B7C33A3u, 0x30F9EFA8u, 0x2C778BB5u, 0x27F257BEu,
    0x2F8C57FCu, 0x24098BF7u, 0x3887EFEAu, 0x330233E1u, 0x019B27D0u, 0x0A1EFBDBu,
    0x16909FC6u, 0x1D1543CDu, 0x066C9F42u, 0x0DE94349u, 0x11672754u, 0x1AE2FB5Fu,
    0x287BEF6Eu, 0x23FE3365u, 0x3F705778u, 0x34F58B73u, 0x3C8B8B31u, 0x370E573Au,
    0x2B803327u, 0x2005EF2Cu, 0x129CFB1Du, 0x19192716u, 0x0597430Bu, 0x0E129F00u,
    0x19B27D0Au, 0x1237A101u, 0x0EB9C51Cu, 0x053C1917u, 0x37A50D26u, 0x3C20D12Du,
    0x20AEB530u, 0x2B2B693Bu, 0x23556979u, 0x28D0B572u, 0x345ED16Fu, 0x3FDB0D64u,
    0x0D421955u, 0x06C7C55Eu, 0x1A49A143u, 0x11CC7D48u, 0x0AB5A1C7u, 0x01307DCCu,
    0x1DBE19D1u, 0x163BC5DAu, 0x24A2D1EBu, 0x2F270DE0u, 0x33A969FDu, 0x382CB5F6u,
    0x3052B5B4u, 0x3BD769BFu, 0x27590DA2u, 0x2CDCD1A9u, 0x1E45C598u, 0x15C01993u,
    0x094E7D8Eu, 0x02CBA185u, 0x3FBDC490u, 0x3438189Bu, 0x28B67C86u, 0x2333A08Du,
    0x11AAB4BCu, 0x1A2F68B7u, 0x06A10CAAu, 0x0D24D0A1u, 0x055AD0E3u, 0x0EDF0CE8u,
    0x125168F5u, 0x19D4B4FEu, 0x2B4DA0CFu, 0x20C87CC4u, 0x3C4618D9u, 0x37C3C4D2u,
    0x2CBA185Du, 0x273FC456u, 0x3BB1A04Bu, 0x30347C40u, 0x02AD6871u, 0x0928B47Au,
    0x15A6D067u, 0x1E230C6Cu, 0x165D0C2Eu, 0x1DD8D025u, 0x0156B438u, 0x0AD36833u,
    0x384A7C02u, 0x33CFA009u, 0x2F41C414u, 0x24C4181Fu,
};
inline uint32_t crcSlotTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSlotTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::core
