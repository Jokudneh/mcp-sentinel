// src/core/memory/packet_map_0382.cpp
// ath engine 41.30-beta -- core/memory
#include <thread>
#include <cstdlib>
#include <cstddef>
#include <utility>
#include <memory>
#include <atomic>

namespace ath::core {

static constexpr const char* kBuild_0382 = "41.30-beta";

// CellVecLite: 3-component vector helpers.
struct CellVecLite { float x, y, z; };
inline CellVecLite operator+(CellVecLite a, CellVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVecLite operator-(CellVecLite a, CellVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVecLite operator*(CellVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVecLite a, CellVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVecLite cross(CellVecLite a, CellVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVecLite a) { return std::sqrt(dot(a, a)); }
inline CellVecLite normalize(CellVecLite a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : CellVecLite{0, 0, 0}; }
inline CellVecLite lerp(CellVecLite a, CellVecLite b, float t) { return a + (b - a) * t; }

// CellRing: fixed-size block pool with an intrusive free list.
class CellRing {
public:
    explicit CellRing(size_t blockSize = 256, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~CellRing() { for (void* c : chunks_) std::free(c); }
    CellRing(const CellRing&) = delete;
    CellRing& operator=(const CellRing&) = delete;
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

// ShardHeapOrdered: fixed-size block pool with an intrusive free list.
class ShardHeapOrdered {
public:
    explicit ShardHeapOrdered(size_t blockSize = 96, size_t blocksPerChunk = 512)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~ShardHeapOrdered() { for (void* c : chunks_) std::free(c); }
    ShardHeapOrdered(const ShardHeapOrdered&) = delete;
    ShardHeapOrdered& operator=(const ShardHeapOrdered&) = delete;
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

// AnchorTableShared: reflected CRC table for polynomial 0x9E2A7F03.
static const uint32_t kAnchorTableShared[256] = {
    0x00000000u, 0xC85C5590u, 0xACEC5527u, 0x64B000B7u, 0x658C5449u, 0xADD001D9u,
    0xC960016Eu, 0x013C54FEu, 0xCB18A892u, 0x0344FD02u, 0x67F4FDB5u, 0xAFA8A825u,
    0xAE94FCDBu, 0x66C8A94Bu, 0x0278A9FCu, 0xCA24FC6Cu, 0xAA65AF23u, 0x6239FAB3u,
    0x0689FA04u, 0xCED5AF94u, 0xCFE9FB6Au, 0x07B5AEFAu, 0x6305AE4Du, 0xAB59FBDDu,
    0x617D07B1u, 0xA9215221u, 0xCD915296u, 0x05CD0706u, 0x04F153F8u, 0xCCAD0668u,
    0xA81D06DFu, 0x6041534Fu, 0x689FA041u, 0xA0C3F5D1u, 0xC473F566u, 0x0C2FA0F6u,
    0x0D13F408u, 0xC54FA198u, 0xA1FFA12Fu, 0x69A3F4BFu, 0xA38708D3u, 0x6BDB5D43u,
    0x0F6B5DF4u, 0xC7370864u, 0xC60B5C9Au, 0x0E57090Au, 0x6AE709BDu, 0xA2BB5C2Du,
    0xC2FA0F62u, 0x0AA65AF2u, 0x6E165A45u, 0xA64A0FD5u, 0xA7765B2Bu, 0x6F2A0EBBu,
    0x0B9A0E0Cu, 0xC3C65B9Cu, 0x09E2A7F0u, 0xC1BEF260u, 0xA50EF2D7u, 0x6D52A747u,
    0x6C6EF3B9u, 0xA432A629u, 0xC082A69Eu, 0x08DEF30Eu, 0xD13F4082u, 0x19631512u,
    0x7DD315A5u, 0xB58F4035u, 0xB4B314CBu, 0x7CEF415Bu, 0x185F41ECu, 0xD003147Cu,
    0x1A27E810u, 0xD27BBD80u, 0xB6CBBD37u, 0x7E97E8A7u, 0x7FABBC59u, 0xB7F7E9C9u,
    0xD347E97Eu, 0x1B1BBCEEu, 0x7B5AEFA1u, 0xB306BA31u, 0xD7B6BA86u, 0x1FEAEF16u,
    0x1ED6BBE8u, 0xD68AEE78u, 0xB23AEECFu, 0x7A66BB5Fu, 0xB0424733u, 0x781E12A3u,
    0x1CAE1214u, 0xD4F24784u, 0xD5CE137Au, 0x1D9246EAu, 0x7922465Du, 0xB17E13CDu,
    0xB9A0E0C3u, 0x71FCB553u, 0x154CB5E4u, 0xDD10E074u, 0xDC2CB48Au, 0x1470E11Au,
    0x70C0E1ADu, 0xB89CB43Du, 0x72B84851u, 0xBAE41DC1u, 0xDE541D76u, 0x160848E6u,
    0x17341C18u, 0xDF684988u, 0xBBD8493Fu, 0x73841CAFu, 0x13C54FE0u, 0xDB991A70u,
    0xBF291AC7u, 0x77754F57u, 0x76491BA9u, 0xBE154E39u, 0xDAA54E8Eu, 0x12F91B1Eu,
    0xD8DDE772u, 0x1081B2E2u, 0x7431B255u, 0xBC6DE7C5u, 0xBD51B33Bu, 0x750DE6ABu,
    0x11BDE61Cu, 0xD9E1B38Cu, 0x9E2A7F03u, 0x56762A93u, 0x32C62A24u, 0xFA9A7FB4u,
    0xFBA62B4Au, 0x33FA7EDAu, 0x574A7E6Du, 0x9F162BFDu, 0x5532D791u, 0x9D6E8201u,
    0xF9DE82B6u, 0x3182D726u, 0x30BE83D8u, 0xF8E2D648u, 0x9C52D6FFu, 0x540E836Fu,
    0x344FD020u, 0xFC1385B0u, 0x98A38507u, 0x50FFD097u, 0x51C38469u, 0x999FD1F9u,
    0xFD2FD14Eu, 0x357384DEu, 0xFF5778B2u, 0x370B2D22u, 0x53BB2D95u, 0x9BE77805u,
    0x9ADB2CFBu, 0x5287796Bu, 0x363779DCu, 0xFE6B2C4Cu, 0xF6B5DF42u, 0x3EE98AD2u,
    0x5A598A65u, 0x9205DFF5u, 0x93398B0Bu, 0x5B65DE9Bu, 0x3FD5DE2Cu, 0xF7898BBCu,
    0x3DAD77D0u, 0xF5F12240u, 0x914122F7u, 0x591D7767u, 0x58212399u, 0x907D7609u,
    0xF4CD76BEu, 0x3C91232Eu, 0x5CD07061u, 0x948C25F1u, 0xF03C2546u, 0x386070D6u,
    0x395C2428u, 0xF10071B8u, 0x95B0710Fu, 0x5DEC249Fu, 0x97C8D8F3u, 0x5F948D63u,
    0x3B248DD4u, 0xF378D844u, 0xF2448CBAu, 0x3A18D92Au, 0x5EA8D99Du, 0x96F48C0Du,
    0x4F153F81u, 0x87496A11u, 0xE3F96AA6u, 0x2BA53F36u, 0x2A996BC8u, 0xE2C53E58u,
    0x86753EEFu, 0x4E296B7Fu, 0x840D9713u, 0x4C51C283u, 0x28E1C234u, 0xE0BD97A4u,
    0xE181C35Au, 0x29DD96CAu, 0x4D6D967Du, 0x8531C3EDu, 0xE57090A2u, 0x2D2CC532u,
    0x499CC585u, 0x81C09015u, 0x80FCC4EBu, 0x48A0917Bu, 0x2C1091CCu, 0xE44CC45Cu,
    0x2E683830u, 0xE6346DA0u, 0x82846D17u, 0x4AD83887u, 0x4BE46C79u, 0x83B839E9u,
    0xE708395Eu, 0x2F546CCEu, 0x278A9FC0u, 0xEFD6CA50u, 0x8B66CAE7u, 0x433A9F77u,
    0x4206CB89u, 0x8A5A9E19u, 0xEEEA9EAEu, 0x26B6CB3Eu, 0xEC923752u, 0x24CE62C2u,
    0x407E6275u, 0x882237E5u, 0x891E631Bu, 0x4142368Bu, 0x25F2363Cu, 0xEDAE63ACu,
    0x8DEF30E3u, 0x45B36573u, 0x210365C4u, 0xE95F3054u, 0xE86364AAu, 0x203F313Au,
    0x448F318Du, 0x8CD3641Du, 0x46F79871u, 0x8EABCDE1u, 0xEA1BCD56u, 0x224798C6u,
    0x237BCC38u, 0xEB2799A8u, 0x8F97991Fu, 0x47CBCC8Fu,
};
inline uint32_t crcAnchorTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kAnchorTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TileHeap: bump allocator, reset per frame; never frees individual allocations.
class TileHeap {
public:
    explicit TileHeap(size_t bytes = 1048576) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~TileHeap() { std::free(base_); }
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

// BoneSchedulerLinear: bump allocator, reset per frame; never frees individual allocations.
class BoneSchedulerLinear {
public:
    explicit BoneSchedulerLinear(size_t bytes = 65536) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~BoneSchedulerLinear() { std::free(base_); }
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

inline uint32_t hashPacketMix(const void* data, size_t n, uint32_t seed = 0x17670EFEu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF42DBB0Fu; k = (k << 16) | (k >> 16); k *= 0xB5B8339Du;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x8263CC37u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF42DBB0Fu; t = (t << 16) | (t >> 16); t *= 0xB5B8339Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ProbeVec: 3-component vector helpers.
struct ProbeVec { float x, y, z; };
inline ProbeVec operator+(ProbeVec a, ProbeVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ProbeVec operator-(ProbeVec a, ProbeVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ProbeVec operator*(ProbeVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ProbeVec a, ProbeVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ProbeVec cross(ProbeVec a, ProbeVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ProbeVec a) { return std::sqrt(dot(a, a)); }
inline ProbeVec normalize(ProbeVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ProbeVec{0, 0, 0}; }
inline ProbeVec lerp(ProbeVec a, ProbeVec b, float t) { return a + (b - a) * t; }

// AnchorListLocal: fixed-size block pool with an intrusive free list.
class AnchorListLocal {
public:
    explicit AnchorListLocal(size_t blockSize = 256, size_t blocksPerChunk = 512)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~AnchorListLocal() { for (void* c : chunks_) std::free(c); }
    AnchorListLocal(const AnchorListLocal&) = delete;
    AnchorListLocal& operator=(const AnchorListLocal&) = delete;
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

inline uint32_t hashTokenMix(const void* data, size_t n, uint32_t seed = 0x7159A0C2u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3268FBFDu; k = (k << 15) | (k >> 17); k *= 0x6563F28Fu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xFC649CA9u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3268FBFDu; t = (t << 15) | (t >> 17); t *= 0x6563F28Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FrameResolverLite: fixed-size block pool with an intrusive free list.
class FrameResolverLite {
public:
    explicit FrameResolverLite(size_t blockSize = 32, size_t blocksPerChunk = 128)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~FrameResolverLite() { for (void* c : chunks_) std::free(c); }
    FrameResolverLite(const FrameResolverLite&) = delete;
    FrameResolverLite& operator=(const FrameResolverLite&) = delete;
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

// ChannelTableMt: reflected CRC table for polynomial 0x2352D80F.
static const uint32_t kChannelTableMt[256] = {
    0x00000000u, 0x19B634D4u, 0x336C69A8u, 0x2ADA5D7Cu, 0x207D634Fu, 0x39CB579Bu,
    0x13110AE7u, 0x0AA73E33u, 0x065F7681u, 0x1FE94255u, 0x35331F29u, 0x2C852BFDu,
    0x262215CEu, 0x3F94211Au, 0x154E7C66u, 0x0CF848B2u, 0x0CBEED02u, 0x1508D9D6u,
    0x3FD284AAu, 0x2664B07Eu, 0x2CC38E4Du, 0x3575BA99u, 0x1FAFE7E5u, 0x0619D331u,
    0x0AE19B83u, 0x1357AF57u, 0x398DF22Bu, 0x203BC6FFu, 0x2A9CF8CCu, 0x332ACC18u,
    0x19F09164u, 0x0046A5B0u, 0x197DDA04u, 0x00CBEED0u, 0x2A11B3ACu, 0x33A78778u,
    0x3900B94Bu, 0x20B68D9Fu, 0x0A6CD0E3u, 0x13DAE437u, 0x1F22AC85u, 0x06949851u,
    0x2C4EC52Du, 0x35F8F1F9u, 0x3F5FCFCAu, 0x26E9FB1Eu, 0x0C33A662u, 0x158592B6u,
    0x15C33706u, 0x0C7503D2u, 0x26AF5EAEu, 0x3F196A7Au, 0x35BE5449u, 0x2C08609Du,
    0x06D23DE1u, 0x1F640935u, 0x139C4187u, 0x0A2A7553u, 0x20F0282Fu, 0x39461CFBu,
    0x33E122C8u, 0x2A57161Cu, 0x008D4B60u, 0x193B7FB4u, 0x32FBB408u, 0x2B4D80DCu,
    0x0197DDA0u, 0x1821E974u, 0x1286D747u, 0x0B30E393u, 0x21EABEEFu, 0x385C8A3Bu,
    0x34A4C289u, 0x2D12F65Du, 0x07C8AB21u, 0x1E7E9FF5u, 0x14D9A1C6u, 0x0D6F9512u,
    0x27B5C86Eu, 0x3E03FCBAu, 0x3E45590Au, 0x27F36DDEu, 0x0D2930A2u, 0x149F0476u,
    0x1E383A45u, 0x078E0E91u, 0x2D5453EDu, 0x34E26739u, 0x381A2F8Bu, 0x21AC1B5Fu,
    0x0B764623u, 0x12C072F7u, 0x18674CC4u, 0x01D17810u, 0x2B0B256Cu, 0x32BD11B8u,
    0x2B866E0Cu, 0x32305AD8u, 0x18EA07A4u, 0x015C3370u, 0x0BFB0D43u, 0x124D3997u,
    0x389764EBu, 0x2121503Fu, 0x2DD9188Du, 0x346F2C59u, 0x1EB57125u, 0x070345F1u,
    0x0DA47BC2u, 0x14124F16u, 0x3EC8126Au, 0x277E26BEu, 0x2738830Eu, 0x3E8EB7DAu,
    0x1454EAA6u, 0x0DE2DE72u, 0x0745E041u, 0x1EF3D495u, 0x342989E9u, 0x2D9FBD3Du,
    0x2167F58Fu, 0x38D1C15Bu, 0x120B9C27u, 0x0BBDA8F3u, 0x011A96C0u, 0x18ACA214u,
    0x3276FF68u, 0x2BC0CBBCu, 0x2352D80Fu, 0x3AE4ECDBu, 0x103EB1A7u, 0x09888573u,
    0x032FBB40u, 0x1A998F94u, 0x3043D2E8u, 0x29F5E63Cu, 0x250DAE8Eu, 0x3CBB9A5Au,
    0x1661C726u, 0x0FD7F3F2u, 0x0570CDC1u, 0x1CC6F915u, 0x361CA469u, 0x2FAA90BDu,
    0x2FEC350Du, 0x365A01D9u, 0x1C805CA5u, 0x05366871u, 0x0F915642u, 0x16276296u,
    0x3CFD3FEAu, 0x254B0B3Eu, 0x29B3438Cu, 0x30057758u, 0x1ADF2A24u, 0x03691EF0u,
    0x09CE20C3u, 0x10781417u, 0x3AA2496Bu, 0x23147DBFu, 0x3A2F020Bu, 0x239936DFu,
    0x09436BA3u, 0x10F55F77u, 0x1A526144u, 0x03E45590u, 0x293E08ECu, 0x30883C38u,
    0x3C70748Au, 0x25C6405Eu, 0x0F1C1D22u, 0x16AA29F6u, 0x1C0D17C5u, 0x05BB2311u,
    0x2F617E6Du, 0x36D74AB9u, 0x3691EF09u, 0x2F27DBDDu, 0x05FD86A1u, 0x1C4BB275u,
    0x16EC8C46u, 0x0F5AB892u, 0x2580E5EEu, 0x3C36D13Au, 0x30CE9988u, 0x2978AD5Cu,
    0x03A2F020u, 0x1A14C4F4u, 0x10B3FAC7u, 0x0905CE13u, 0x23DF936Fu, 0x3A69A7BBu,
    0x11A96C07u, 0x081F58D3u, 0x22C505AFu, 0x3B73317Bu, 0x31D40F48u, 0x28623B9Cu,
    0x02B866E0u, 0x1B0E5234u, 0x17F61A86u, 0x0E402E52u, 0x249A732Eu, 0x3D2C47FAu,
    0x378B79C9u, 0x2E3D4D1Du, 0x04E71061u, 0x1D5124B5u, 0x1D178105u, 0x04A1B5D1u,
    0x2E7BE8ADu, 0x37CDDC79u, 0x3D6AE24Au, 0x24DCD69Eu, 0x0E068BE2u, 0x17B0BF36u,
    0x1B48F784u, 0x02FEC350u, 0x28249E2Cu, 0x3192AAF8u, 0x3B3594CBu, 0x2283A01Fu,
    0x0859FD63u, 0x11EFC9B7u, 0x08D4B603u, 0x116282D7u, 0x3BB8DFABu, 0x220EEB7Fu,
    0x28A9D54Cu, 0x311FE198u, 0x1BC5BCE4u, 0x02738830u, 0x0E8BC082u, 0x173DF456u,
    0x3DE7A92Au, 0x24519DFEu, 0x2EF6A3CDu, 0x37409719u, 0x1D9ACA65u, 0x042CFEB1u,
    0x046A5B01u, 0x1DDC6FD5u, 0x370632A9u, 0x2EB0067Du, 0x2417384Eu, 0x3DA10C9Au,
    0x177B51E6u, 0x0ECD6532u, 0x02352D80u, 0x1B831954u, 0x31594428u, 0x28EF70FCu,
    0x22484ECFu, 0x3BFE7A1Bu, 0x11242767u, 0x089213B3u,
};
inline uint32_t crcChannelTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChannelTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::core
