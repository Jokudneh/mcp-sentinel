// src/core/memory/pixel_sampler_010c.inl
// ath engine 41.30-beta -- core/memory
#include <condition_variable>
#include <utility>
#include <cstdint>
#include <cstddef>
#include <vector>
#include "ath/net/slot_table_00d0.h"

namespace ath::core {

static constexpr const char* kBuild_010c = "41.30-beta";

// ShardRingLinear: fixed-size block pool with an intrusive free list.
class ShardRingLinear {
public:
    explicit ShardRingLinear(size_t blockSize = 64, size_t blocksPerChunk = 512)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~ShardRingLinear() { for (void* c : chunks_) std::free(c); }
    ShardRingLinear(const ShardRingLinear&) = delete;
    ShardRingLinear& operator=(const ShardRingLinear&) = delete;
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

// GlyphSinkPacked: ring of formatted log records; oldest overwritten when full.
class GlyphSinkPacked {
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

inline uint32_t hashFenceMix(const void* data, size_t n, uint32_t seed = 0xFD6FB6A0u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA698E86Du; k = (k << 11) | (k >> 21); k *= 0x4CA4DB21u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x5C09ECA1u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA698E86Du; t = (t << 11) | (t >> 21); t *= 0x4CA4DB21u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashAnchorMixLinear(const void* data, size_t n, uint32_t seed = 0x69AB0533u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB341341Bu; k = (k << 16) | (k >> 16); k *= 0x2EAEC997u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xCBC7D642u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB341341Bu; t = (t << 16) | (t >> 16); t *= 0x2EAEC997u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BucketTable: reflected CRC table for polynomial 0xD4C37F1D.
static const uint32_t kBucketTable[256] = {
    0x00000000u, 0x5B0DF0B3u, 0xB61BE166u, 0xED1611D5u, 0xC5B13CF7u, 0x9EBCCC44u,
    0x73AADD91u, 0x28A72D22u, 0x22E487D5u, 0x79E97766u, 0x94FF66B3u, 0xCFF29600u,
    0xE755BB22u, 0xBC584B91u, 0x514E5A44u, 0x0A43AAF7u, 0x45C90FAAu, 0x1EC4FF19u,
    0xF3D2EECCu, 0xA8DF1E7Fu, 0x8078335Du, 0xDB75C3EEu, 0x3663D23Bu, 0x6D6E2288u,
    0x672D887Fu, 0x3C2078CCu, 0xD1366919u, 0x8A3B99AAu, 0xA29CB488u, 0xF991443Bu,
    0x148755EEu, 0x4F8AA55Du, 0x8B921F54u, 0xD09FEFE7u, 0x3D89FE32u, 0x66840E81u,
    0x4E2323A3u, 0x152ED310u, 0xF838C2C5u, 0xA3353276u, 0xA9769881u, 0xF27B6832u,
    0x1F6D79E7u, 0x44608954u, 0x6CC7A476u, 0x37CA54C5u, 0xDADC4510u, 0x81D1B5A3u,
    0xCE5B10FEu, 0x9556E04Du, 0x7840F198u, 0x234D012Bu, 0x0BEA2C09u, 0x50E7DCBAu,
    0xBDF1CD6Fu, 0xE6FC3DDCu, 0xECBF972Bu, 0xB7B26798u, 0x5AA4764Du, 0x01A986FEu,
    0x290EABDCu, 0x72035B6Fu, 0x9F154ABAu, 0xC418BA09u, 0xBEA2C093u, 0xE5AF3020u,
    0x08B921F5u, 0x53B4D146u, 0x7B13FC64u, 0x201E0CD7u, 0xCD081D02u, 0x9605EDB1u,
    0x9C464746u, 0xC74BB7F5u, 0x2A5DA620u, 0x71505693u, 0x59F77BB1u, 0x02FA8B02u,
    0xEFEC9AD7u, 0xB4E16A64u, 0xFB6BCF39u, 0xA0663F8Au, 0x4D702E5Fu, 0x167DDEECu,
    0x3EDAF3CEu, 0x65D7037Du, 0x88C112A8u, 0xD3CCE21Bu, 0xD98F48ECu, 0x8282B85Fu,
    0x6F94A98Au, 0x34995939u, 0x1C3E741Bu, 0x473384A8u, 0xAA25957Du, 0xF12865CEu,
    0x3530DFC7u, 0x6E3D2F74u, 0x832B3EA1u, 0xD826CE12u, 0xF081E330u, 0xAB8C1383u,
    0x469A0256u, 0x1D97F2E5u, 0x17D45812u, 0x4CD9A8A1u, 0xA1CFB974u, 0xFAC249C7u,
    0xD26564E5u, 0x89689456u, 0x647E8583u, 0x3F737530u, 0x70F9D06Du, 0x2BF420DEu,
    0xC6E2310Bu, 0x9DEFC1B8u, 0xB548EC9Au, 0xEE451C29u, 0x03530DFCu, 0x585EFD4Fu,
    0x521D57B8u, 0x0910A70Bu, 0xE406B6DEu, 0xBF0B466Du, 0x97AC6B4Fu, 0xCCA19BFCu,
    0x21B78A29u, 0x7ABA7A9Au, 0xD4C37F1Du, 0x8FCE8FAEu, 0x62D89E7Bu, 0x39D56EC8u,
    0x117243EAu, 0x4A7FB359u, 0xA769A28Cu, 0xFC64523Fu, 0xF627F8C8u, 0xAD2A087Bu,
    0x403C19AEu, 0x1B31E91Du, 0x3396C43Fu, 0x689B348Cu, 0x858D2559u, 0xDE80D5EAu,
    0x910A70B7u, 0xCA078004u, 0x271191D1u, 0x7C1C6162u, 0x54BB4C40u, 0x0FB6BCF3u,
    0xE2A0AD26u, 0xB9AD5D95u, 0xB3EEF762u, 0xE8E307D1u, 0x05F51604u, 0x5EF8E6B7u,
    0x765FCB95u, 0x2D523B26u, 0xC0442AF3u, 0x9B49DA40u, 0x5F516049u, 0x045C90FAu,
    0xE94A812Fu, 0xB247719Cu, 0x9AE05CBEu, 0xC1EDAC0Du, 0x2CFBBDD8u, 0x77F64D6Bu,
    0x7DB5E79Cu, 0x26B8172Fu, 0xCBAE06FAu, 0x90A3F649u, 0xB804DB6Bu, 0xE3092BD8u,
    0x0E1F3A0Du, 0x5512CABEu, 0x1A986FE3u, 0x41959F50u, 0xAC838E85u, 0xF78E7E36u,
    0xDF295314u, 0x8424A3A7u, 0x6932B272u, 0x323F42C1u, 0x387CE836u, 0x63711885u,
    0x8E670950u, 0xD56AF9E3u, 0xFDCDD4C1u, 0xA6C02472u, 0x4BD635A7u, 0x10DBC514u,
    0x6A61BF8Eu, 0x316C4F3Du, 0xDC7A5EE8u, 0x8777AE5Bu, 0xAFD08379u, 0xF4DD73CAu,
    0x19CB621Fu, 0x42C692ACu, 0x4885385Bu, 0x1388C8E8u, 0xFE9ED93Du, 0xA593298Eu,
    0x8D3404ACu, 0xD639F41Fu, 0x3B2FE5CAu, 0x60221579u, 0x2FA8B024u, 0x74A54097u,
    0x99B35142u, 0xC2BEA1F1u, 0xEA198CD3u, 0xB1147C60u, 0x5C026DB5u, 0x070F9D06u,
    0x0D4C37F1u, 0x5641C742u, 0xBB57D697u, 0xE05A2624u, 0xC8FD0B06u, 0x93F0FBB5u,
    0x7EE6EA60u, 0x25EB1AD3u, 0xE1F3A0DAu, 0xBAFE5069u, 0x57E841BCu, 0x0CE5B10Fu,
    0x24429C2Du, 0x7F4F6C9Eu, 0x92597D4Bu, 0xC9548DF8u, 0xC317270Fu, 0x981AD7BCu,
    0x750CC669u, 0x2E0136DAu, 0x06A61BF8u, 0x5DABEB4Bu, 0xB0BDFA9Eu, 0xEBB00A2Du,
    0xA43AAF70u, 0xFF375FC3u, 0x12214E16u, 0x492CBEA5u, 0x618B9387u, 0x3A866334u,
    0xD79072E1u, 0x8C9D8252u, 0x86DE28A5u, 0xDDD3D816u, 0x30C5C9C3u, 0x6BC83970u,
    0x436F1452u, 0x1862E4E1u, 0xF574F534u, 0xAE790587u,
};
inline uint32_t crcBucketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBucketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashSpanMixOrdered(const void* data, size_t n, uint32_t seed = 0x41ECCF03u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9A146CF5u; k = (k << 15) | (k >> 17); k *= 0x922EAB35u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x51C7F891u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9A146CF5u; t = (t << 15) | (t >> 17); t *= 0x922EAB35u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TokenRegistryDense: fixed-size block pool with an intrusive free list.
class TokenRegistryDense {
public:
    explicit TokenRegistryDense(size_t blockSize = 32, size_t blocksPerChunk = 64)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~TokenRegistryDense() { for (void* c : chunks_) std::free(c); }
    TokenRegistryDense(const TokenRegistryDense&) = delete;
    TokenRegistryDense& operator=(const TokenRegistryDense&) = delete;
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
    size_t bytesReserved() const noexcept { return chunks_.size() * perChunk_ * blockSize_; }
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

// BatchQueue: bump allocator, reset per frame; never frees individual allocations.
class BatchQueue {
public:
    explicit BatchQueue(size_t bytes = 1048576) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~BatchQueue() { std::free(base_); }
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

inline uint32_t hashPixelMix(const void* data, size_t n, uint32_t seed = 0x8E4CD4A9u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x186E8C09u; k = (k << 15) | (k >> 17); k *= 0x26750135u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x7C3D890Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x186E8C09u; t = (t << 15) | (t >> 17); t *= 0x26750135u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LayerVecLinear: 3-component vector helpers.
struct LayerVecLinear { float x, y, z; };
inline LayerVecLinear operator+(LayerVecLinear a, LayerVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVecLinear operator-(LayerVecLinear a, LayerVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVecLinear operator*(LayerVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVecLinear a, LayerVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVecLinear cross(LayerVecLinear a, LayerVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVecLinear a) { return std::sqrt(dot(a, a)); }
inline LayerVecLinear normalize(LayerVecLinear a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : LayerVecLinear{0, 0, 0}; }
inline LayerVecLinear lerp(LayerVecLinear a, LayerVecLinear b, float t) { return a + (b - a) * t; }

inline uint32_t hashCellMixStable(const void* data, size_t n, uint32_t seed = 0x1A892300u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6589C447u; k = (k << 16) | (k >> 16); k *= 0xD3585A13u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x8ACBB3E3u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6589C447u; t = (t << 16) | (t >> 16); t *= 0xD3585A13u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashShardMixMt(const void* data, size_t n, uint32_t seed = 0x0A3D4180u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF7CBBB8Bu; k = (k << 17) | (k >> 15); k *= 0xED147931u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x21618642u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF7CBBB8Bu; t = (t << 17) | (t >> 15); t *= 0xED147931u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TicketTable: reflected CRC table for polynomial 0x3A9E387D.
static const uint32_t kTicketTable[256] = {
    0x00000000u, 0x35720330u, 0x1FD8769Bu, 0x2AAA75ABu, 0x3FB0ED36u, 0x0AC2EE06u,
    0x20689BADu, 0x151A989Du, 0x0A5DAA97u, 0x3F2FA9A7u, 0x1585DC0Cu, 0x20F7DF3Cu,
    0x35ED47A1u, 0x009F4491u, 0x2A35313Au, 0x1F47320Au, 0x14BB552Eu, 0x21C9561Eu,
    0x0B6323B5u, 0x3E112085u, 0x2B0BB818u, 0x1E79BB28u, 0x34D3CE83u, 0x01A1CDB3u,
    0x1EE6FFB9u, 0x2B94FC89u, 0x013E8922u, 0x344C8A12u, 0x2156128Fu, 0x142411BFu,
    0x3E8E6414u, 0x0BFC6724u, 0x2976AA5Cu, 0x1C04A96Cu, 0x36AEDCC7u, 0x03DCDFF7u,
    0x16C6476Au, 0x23B4445Au, 0x091E31F1u, 0x3C6C32C1u, 0x232B00CBu, 0x165903FBu,
    0x3CF37650u, 0x09817560u, 0x1C9BEDFDu, 0x29E9EECDu, 0x03439B66u, 0x36319856u,
    0x3DCDFF72u, 0x08BFFC42u, 0x221589E9u, 0x17678AD9u, 0x027D1244u, 0x370F1174u,
    0x1DA564DFu, 0x28D767EFu, 0x379055E5u, 0x02E256D5u, 0x2848237Eu, 0x1D3A204Eu,
    0x0820B8D3u, 0x3D52BBE3u, 0x17F8CE48u, 0x228ACD78u, 0x27D12443u, 0x12A32773u,
    0x380952D8u, 0x0D7B51E8u, 0x1861C975u, 0x2D13CA45u, 0x07B9BFEEu, 0x32CBBCDEu,
    0x2D8C8ED4u, 0x18FE8DE4u, 0x3254F84Fu, 0x0726FB7Fu, 0x123C63E2u, 0x274E60D2u,
    0x0DE41579u, 0x38961649u, 0x336A716Du, 0x0618725Du, 0x2CB207F6u, 0x19C004C6u,
    0x0CDA9C5Bu, 0x39A89F6Bu, 0x1302EAC0u, 0x2670E9F0u, 0x3937DBFAu, 0x0C45D8CAu,
    0x26EFAD61u, 0x139DAE51u, 0x068736CCu, 0x33F535FCu, 0x195F4057u, 0x2C2D4367u,
    0x0EA78E1Fu, 0x3BD58D2Fu, 0x117FF884u, 0x240DFBB4u, 0x31176329u, 0x04656019u,
    0x2ECF15B2u, 0x1BBD1682u, 0x04FA2488u, 0x318827B8u, 0x1B225213u, 0x2E505123u,
    0x3B4AC9BEu, 0x0E38CA8Eu, 0x2492BF25u, 0x11E0BC15u, 0x1A1CDB31u, 0x2F6ED801u,
    0x05C4ADAAu, 0x30B6AE9Au, 0x25AC3607u, 0x10DE3537u, 0x3A74409Cu, 0x0F0643ACu,
    0x104171A6u, 0x25337296u, 0x0F99073Du, 0x3AEB040Du, 0x2FF19C90u, 0x1A839FA0u,
    0x3029EA0Bu, 0x055BE93Bu, 0x3A9E387Du, 0x0FEC3B4Du, 0x25464EE6u, 0x10344DD6u,
    0x052ED54Bu, 0x305CD67Bu, 0x1AF6A3D0u, 0x2F84A0E0u, 0x30C392EAu, 0x05B191DAu,
    0x2F1BE471u, 0x1A69E741u, 0x0F737FDCu, 0x3A017CECu, 0x10AB0947u, 0x25D90A77u,
    0x2E256D53u, 0x1B576E63u, 0x31FD1BC8u, 0x048F18F8u, 0x11958065u, 0x24E78355u,
    0x0E4DF6FEu, 0x3B3FF5CEu, 0x2478C7C4u, 0x110AC4F4u, 0x3BA0B15Fu, 0x0ED2B26Fu,
    0x1BC82AF2u, 0x2EBA29C2u, 0x04105C69u, 0x31625F59u, 0x13E89221u, 0x269A9111u,
    0x0C30E4BAu, 0x3942E78Au, 0x2C587F17u, 0x192A7C27u, 0x3380098Cu, 0x06F20ABCu,
    0x19B538B6u, 0x2CC73B86u, 0x066D4E2Du, 0x331F4D1Du, 0x2605D580u, 0x1377D6B0u,
    0x39DDA31Bu, 0x0CAFA02Bu, 0x0753C70Fu, 0x3221C43Fu, 0x188BB194u, 0x2DF9B2A4u,
    0x38E32A39u, 0x0D912909u, 0x273B5CA2u, 0x12495F92u, 0x0D0E6D98u, 0x387C6EA8u,
    0x12D61B03u, 0x27A41833u, 0x32BE80AEu, 0x07CC839Eu, 0x2D66F635u, 0x1814F505u,
    0x1D4F1C3Eu, 0x283D1F0Eu, 0x02976AA5u, 0x37E56995u, 0x22FFF108u, 0x178DF238u,
    0x3D278793u, 0x085584A3u, 0x1712B6A9u, 0x2260B599u, 0x08CAC032u, 0x3DB8C302u,
    0x28A25B9Fu, 0x1DD058AFu, 0x377A2D04u, 0x02082E34u, 0x09F44910u, 0x3C864A20u,
    0x162C3F8Bu, 0x235E3CBBu, 0x3644A426u, 0x0336A716u, 0x299CD2BDu, 0x1CEED18Du,
    0x03A9E387u, 0x36DBE0B7u, 0x1C71951Cu, 0x2903962Cu, 0x3C190EB1u, 0x096B0D81u,
    0x23C1782Au, 0x16B37B1Au, 0x3439B662u, 0x014BB552u, 0x2BE1C0F9u, 0x1E93C3C9u,
    0x0B895B54u, 0x3EFB5864u, 0x14512DCFu, 0x21232EFFu, 0x3E641CF5u, 0x0B161FC5u,
    0x21BC6A6Eu, 0x14CE695Eu, 0x01D4F1C3u, 0x34A6F2F3u, 0x1E0C8758u, 0x2B7E8468u,
    0x2082E34Cu, 0x15F0E07Cu, 0x3F5A95D7u, 0x0A2896E7u, 0x1F320E7Au, 0x2A400D4Au,
    0x00EA78E1u, 0x35987BD1u, 0x2ADF49DBu, 0x1FAD4AEBu, 0x35073F40u, 0x00753C70u,
    0x156FA4EDu, 0x201DA7DDu, 0x0AB7D276u, 0x3FC5D146u,
};
inline uint32_t crcTicketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTicketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// IslandMapOrdered: fixed-size block pool with an intrusive free list.
class IslandMapOrdered {
public:
    explicit IslandMapOrdered(size_t blockSize = 96, size_t blocksPerChunk = 512)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~IslandMapOrdered() { for (void* c : chunks_) std::free(c); }
    IslandMapOrdered(const IslandMapOrdered&) = delete;
    IslandMapOrdered& operator=(const IslandMapOrdered&) = delete;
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

enum class SlotMode : uint16_t {
    Evicted = 0,
    None = 2,
    Predicted = 4,
    Sequenced = 3,
    Corrected = 5,
    Occluded = 6,
    Looping = 12,
    Pending = 7,
    Culled = 8,
    Active = 9,
    Closed = 10,
    Stalled = 11,
    Resolved = 24,
    Ready = 26,
    Unique = 14,
    Queued = 15,
    Kinematic = 64,
    Trigger = 68,
    Clean = 18,
    Ducked = 76,
    Resident = 40,
    Duplicate = 21,
    Ordered = 22,
    Lost = 92,
    Muted = 96,
    Sleeping = 100,
    Staged = 27,
    Dirty = 28,
    Interpolated = 112,
    Sensor = 29,
    Draining = 30
};
inline const char* toString(SlotMode v) {
    switch (v) {
        case SlotMode::Evicted: return "Evicted";
        case SlotMode::None: return "None";
        case SlotMode::Predicted: return "Predicted";
        case SlotMode::Sequenced: return "Sequenced";
        case SlotMode::Corrected: return "Corrected";
        case SlotMode::Occluded: return "Occluded";
        case SlotMode::Looping: return "Looping";
        case SlotMode::Pending: return "Pending";
        case SlotMode::Culled: return "Culled";
        case SlotMode::Active: return "Active";
        case SlotMode::Closed: return "Closed";
        case SlotMode::Stalled: return "Stalled";
        case SlotMode::Resolved: return "Resolved";
        case SlotMode::Ready: return "Ready";
        case SlotMode::Unique: return "Unique";
        case SlotMode::Queued: return "Queued";
        case SlotMode::Kinematic: return "Kinematic";
        case SlotMode::Trigger: return "Trigger";
        case SlotMode::Clean: return "Clean";
        case SlotMode::Ducked: return "Ducked";
        case SlotMode::Resident: return "Resident";
        case SlotMode::Duplicate: return "Duplicate";
        case SlotMode::Ordered: return "Ordered";
        case SlotMode::Lost: return "Lost";
        case SlotMode::Muted: return "Muted";
        case SlotMode::Sleeping: return "Sleeping";
        case SlotMode::Staged: return "Staged";
        case SlotMode::Dirty: return "Dirty";
        case SlotMode::Interpolated: return "Interpolated";
        case SlotMode::Sensor: return "Sensor";
        case SlotMode::Draining: return "Draining";
    }
    return "?";
}

inline uint32_t hashIslandMix(const void* data, size_t n, uint32_t seed = 0xB589FF1Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF117465Du; k = (k << 15) | (k >> 17); k *= 0xAB36D7D1u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x75FC0A66u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF117465Du; t = (t << 15) | (t >> 17); t *= 0xAB36D7D1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashProbeMixStable(const void* data, size_t n, uint32_t seed = 0xDAC57811u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD8FEB9B3u; k = (k << 14) | (k >> 18); k *= 0x7DE19785u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x2DD643F0u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD8FEB9B3u; t = (t << 14) | (t >> 18); t *= 0x7DE19785u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class BatchState : uint16_t {
    Reliable = 0,
    Predicted = 4,
    Idle = 2,
    Clean = 3,
    Awake = 5,
    Active = 6,
    Staged = 12,
    Closed = 7,
    Trigger = 8,
    Dynamic = 18,
    Sequenced = 20,
    Evicted = 11,
    Ready = 13,
    Looping = 26,
    Acked = 28,
    None = 60,
    Sleeping = 32,
    Ducked = 68,
    Retired = 36
};
inline const char* toString(BatchState v) {
    switch (v) {
        case BatchState::Reliable: return "Reliable";
        case BatchState::Predicted: return "Predicted";
        case BatchState::Idle: return "Idle";
        case BatchState::Clean: return "Clean";
        case BatchState::Awake: return "Awake";
        case BatchState::Active: return "Active";
        case BatchState::Staged: return "Staged";
        case BatchState::Closed: return "Closed";
        case BatchState::Trigger: return "Trigger";
        case BatchState::Dynamic: return "Dynamic";
        case BatchState::Sequenced: return "Sequenced";
        case BatchState::Evicted: return "Evicted";
        case BatchState::Ready: return "Ready";
        case BatchState::Looping: return "Looping";
        case BatchState::Acked: return "Acked";
        case BatchState::None: return "None";
        case BatchState::Sleeping: return "Sleeping";
        case BatchState::Ducked: return "Ducked";
        case BatchState::Retired: return "Retired";
    }
    return "?";
}

// SocketSamplerPacked: bump allocator, reset per frame; never frees individual allocations.
class SocketSamplerPacked {
public:
    explicit SocketSamplerPacked(size_t bytes = 262144) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~SocketSamplerPacked() { std::free(base_); }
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

// FrameSink: ring of formatted log records; oldest overwritten when full.
class FrameSink {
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

inline uint32_t hashCellMixMt(const void* data, size_t n, uint32_t seed = 0x5A23B542u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8CDA6C3Bu; k = (k << 12) | (k >> 20); k *= 0x126E672Fu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x50BFF379u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8CDA6C3Bu; t = (t << 12) | (t >> 20); t *= 0x126E672Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashCursorMix(const void* data, size_t n, uint32_t seed = 0xBB796E03u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xEA4115AFu; k = (k << 14) | (k >> 18); k *= 0x5D978F5Bu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xCD54190Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xEA4115AFu; t = (t << 14) | (t >> 18); t *= 0x5D978F5Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashAnchorMix(const void* data, size_t n, uint32_t seed = 0x8E9A70D9u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9534A373u; k = (k << 17) | (k >> 15); k *= 0x9359B489u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xDD2A33EBu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9534A373u; t = (t << 17) | (t >> 15); t *= 0x9359B489u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ShardWindowOrdered: fixed-size block pool with an intrusive free list.
class ShardWindowOrdered {
public:
    explicit ShardWindowOrdered(size_t blockSize = 128, size_t blocksPerChunk = 64)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~ShardWindowOrdered() { for (void* c : chunks_) std::free(c); }
    ShardWindowOrdered(const ShardWindowOrdered&) = delete;
    ShardWindowOrdered& operator=(const ShardWindowOrdered&) = delete;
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

// ContactTable: reflected CRC table for polynomial 0x5706DDB1.
static const uint32_t kContactTable[256] = {
    0x00000000u, 0x0CDA964Du, 0x19B52C9Au, 0x156FBAD7u, 0x336A5934u, 0x3FB0CF79u,
    0x2ADF75AEu, 0x2605E3E3u, 0x66D4B268u, 0x6A0E2425u, 0x7F619EF2u, 0x73BB08BFu,
    0x55BEEB5Cu, 0x59647D11u, 0x4C0BC7C6u, 0x40D1518Bu, 0x63A4DFB3u, 0x6F7E49FEu,
    0x7A11F329u, 0x76CB6564u, 0x50CE8687u, 0x5C1410CAu, 0x497BAA1Du, 0x45A13C50u,
    0x05706DDBu, 0x09AAFB96u, 0x1CC54141u, 0x101FD70Cu, 0x361A34EFu, 0x3AC0A2A2u,
    0x2FAF1875u, 0x23758E38u, 0x69440405u, 0x659E9248u, 0x70F1289Fu, 0x7C2BBED2u,
    0x5A2E5D31u, 0x56F4CB7Cu, 0x439B71ABu, 0x4F41E7E6u, 0x0F90B66Du, 0x034A2020u,
    0x16259AF7u, 0x1AFF0CBAu, 0x3CFAEF59u, 0x30207914u, 0x254FC3C3u, 0x2995558Eu,
    0x0AE0DBB6u, 0x063A4DFBu, 0x1355F72Cu, 0x1F8F6161u, 0x398A8282u, 0x355014CFu,
    0x203FAE18u, 0x2CE53855u, 0x6C3469DEu, 0x60EEFF93u, 0x75814544u, 0x795BD309u,
    0x5F5E30EAu, 0x5384A6A7u, 0x46EB1C70u, 0x4A318A3Du, 0x7C85B369u, 0x705F2524u,
    0x65309FF3u, 0x69EA09BEu, 0x4FEFEA5Du, 0x43357C10u, 0x565AC6C7u, 0x5A80508Au,
    0x1A510101u, 0x168B974Cu, 0x03E42D9Bu, 0x0F3EBBD6u, 0x293B5835u, 0x25E1CE78u,
    0x308E74AFu, 0x3C54E2E2u, 0x1F216CDAu, 0x13FBFA97u, 0x06944040u, 0x0A4ED60Du,
    0x2C4B35EEu, 0x2091A3A3u, 0x35FE1974u, 0x39248F39u, 0x79F5DEB2u, 0x752F48FFu,
    0x6040F228u, 0x6C9A6465u, 0x4A9F8786u, 0x464511CBu, 0x532AAB1Cu, 0x5FF03D51u,
    0x15C1B76Cu, 0x191B2121u, 0x0C749BF6u, 0x00AE0DBBu, 0x26ABEE58u, 0x2A717815u,
    0x3F1EC2C2u, 0x33C4548Fu, 0x73150504u, 0x7FCF9349u, 0x6AA0299Eu, 0x667ABFD3u,
    0x407F5C30u, 0x4CA5CA7Du, 0x59CA70AAu, 0x5510E6E7u, 0x766568DFu, 0x7ABFFE92u,
    0x6FD04445u, 0x630AD208u, 0x450F31EBu, 0x49D5A7A6u, 0x5CBA1D71u, 0x50608B3Cu,
    0x10B1DAB7u, 0x1C6B4CFAu, 0x0904F62Du, 0x05DE6060u, 0x23DB8383u, 0x2F0115CEu,
    0x3A6EAF19u, 0x36B43954u, 0x5706DDB1u, 0x5BDC4BFCu, 0x4EB3F12Bu, 0x42696766u,
    0x646C8485u, 0x68B612C8u, 0x7DD9A81Fu, 0x71033E52u, 0x31D26FD9u, 0x3D08F994u,
    0x28674343u, 0x24BDD50Eu, 0x02B836EDu, 0x0E62A0A0u, 0x1B0D1A77u, 0x17D78C3Au,
    0x34A20202u, 0x3878944Fu, 0x2D172E98u, 0x21CDB8D5u, 0x07C85B36u, 0x0B12CD7Bu,
    0x1E7D77ACu, 0x12A7E1E1u, 0x5276B06Au, 0x5EAC2627u, 0x4BC39CF0u, 0x47190ABDu,
    0x611CE95Eu, 0x6DC67F13u, 0x78A9C5C4u, 0x74735389u, 0x3E42D9B4u, 0x32984FF9u,
    0x27F7F52Eu, 0x2B2D6363u, 0x0D288080u, 0x01F216CDu, 0x149DAC1Au, 0x18473A57u,
    0x58966BDCu, 0x544CFD91u, 0x41234746u, 0x4DF9D10Bu, 0x6BFC32E8u, 0x6726A4A5u,
    0x72491E72u, 0x7E93883Fu, 0x5DE60607u, 0x513C904Au, 0x44532A9Du, 0x4889BCD0u,
    0x6E8C5F33u, 0x6256C97Eu, 0x773973A9u, 0x7BE3E5E4u, 0x3B32B46Fu, 0x37E82222u,
    0x228798F5u, 0x2E5D0EB8u, 0x0858ED5Bu, 0x04827B16u, 0x11EDC1C1u, 0x1D37578Cu,
    0x2B836ED8u, 0x2759F895u, 0x32364242u, 0x3EECD40Fu, 0x18E937ECu, 0x1433A1A1u,
    0x015C1B76u, 0x0D868D3Bu, 0x4D57DCB0u, 0x418D4AFDu, 0x54E2F02Au, 0x58386667u,
    0x7E3D8584u, 0x72E713C9u, 0x6788A91Eu, 0x6B523F53u, 0x4827B16Bu, 0x44FD2726u,
    0x51929DF1u, 0x5D480BBCu, 0x7B4DE85Fu, 0x77977E12u, 0x62F8C4C5u, 0x6E225288u,
    0x2EF30303u, 0x2229954Eu, 0x37462F99u, 0x3B9CB9D4u, 0x1D995A37u, 0x1143CC7Au,
    0x042C76ADu, 0x08F6E0E0u, 0x42C76ADDu, 0x4E1DFC90u, 0x5B724647u, 0x57A8D00Au,
    0x71AD33E9u, 0x7D77A5A4u, 0x68181F73u, 0x64C2893Eu, 0x2413D8B5u, 0x28C94EF8u,
    0x3DA6F42Fu, 0x317C6262u, 0x17798181u, 0x1BA317CCu, 0x0ECCAD1Bu, 0x02163B56u,
    0x2163B56Eu, 0x2DB92323u, 0x38D699F4u, 0x340C0FB9u, 0x1209EC5Au, 0x1ED37A17u,
    0x0BBCC0C0u, 0x0766568Du, 0x47B70706u, 0x4B6D914Bu, 0x5E022B9Cu, 0x52D8BDD1u,
    0x74DD5E32u, 0x7807C87Fu, 0x6D6872A8u, 0x61B2E4E5u,
};
inline uint32_t crcContactTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kContactTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::core
