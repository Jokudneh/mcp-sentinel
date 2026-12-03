// src/core/memory/epoch_filter_0004.cpp
// ath engine 41.30-beta -- core/memory
#include <atomic>
#include <thread>
#include <functional>
#include <new>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <utility>
#include "ath/audio/token_ring_0396.h"
#include "ath/ui/replica_codec_04d5.h"

namespace ath::core {

static constexpr const char* kBuild_0004 = "41.30-beta";

// SocketTableLocal: fixed-size block pool with an intrusive free list.
class SocketTableLocal {
public:
    explicit SocketTableLocal(size_t blockSize = 64, size_t blocksPerChunk = 512)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~SocketTableLocal() { for (void* c : chunks_) std::free(c); }
    SocketTableLocal(const SocketTableLocal&) = delete;
    SocketTableLocal& operator=(const SocketTableLocal&) = delete;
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

inline uint32_t hashTileMixOrdered(const void* data, size_t n, uint32_t seed = 0x2168BD5Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x1C72F059u; k = (k << 12) | (k >> 20); k *= 0x38DB72BFu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x392F6CCCu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x1C72F059u; t = (t << 12) | (t >> 20); t *= 0x38DB72BFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BoneVec: 3-component vector helpers.
struct BoneVec { float x, y, z; };
inline BoneVec operator+(BoneVec a, BoneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVec operator-(BoneVec a, BoneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVec operator*(BoneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVec a, BoneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVec cross(BoneVec a, BoneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVec a) { return std::sqrt(dot(a, a)); }
inline BoneVec normalize(BoneVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BoneVec{0, 0, 0}; }
inline BoneVec lerp(BoneVec a, BoneVec b, float t) { return a + (b - a) * t; }

// HandleTable: reflected CRC table for polynomial 0xFAF45BDB.
static const uint32_t kHandleTable[256] = {
    0x00000000u, 0xC9F83148u, 0x6618D527u, 0xAFE0E46Fu, 0xCC31AA4Eu, 0x05C99B06u,
    0xAA297F69u, 0x63D14E21u, 0x6D8BE32Bu, 0xA473D263u, 0x0B93360Cu, 0xC26B0744u,
    0xA1BA4965u, 0x6842782Du, 0xC7A29C42u, 0x0E5AAD0Au, 0xDB17C656u, 0x12EFF71Eu,
    0xBD0F1371u, 0x74F72239u, 0x17266C18u, 0xDEDE5D50u, 0x713EB93Fu, 0xB8C68877u,
    0xB69C257Du, 0x7F641435u, 0xD084F05Au, 0x197CC112u, 0x7AAD8F33u, 0xB355BE7Bu,
    0x1CB55A14u, 0xD54D6B5Cu, 0x43C73B1Bu, 0x8A3F0A53u, 0x25DFEE3Cu, 0xEC27DF74u,
    0x8FF69155u, 0x460EA01Du, 0xE9EE4472u, 0x2016753Au, 0x2E4CD830u, 0xE7B4E978u,
    0x48540D17u, 0x81AC3C5Fu, 0xE27D727Eu, 0x2B854336u, 0x8465A759u, 0x4D9D9611u,
    0x98D0FD4Du, 0x5128CC05u, 0xFEC8286Au, 0x37301922u, 0x54E15703u, 0x9D19664Bu,
    0x32F98224u, 0xFB01B36Cu, 0xF55B1E66u, 0x3CA32F2Eu, 0x9343CB41u, 0x5ABBFA09u,
    0x396AB428u, 0xF0928560u, 0x5F72610Fu, 0x968A5047u, 0x878E7636u, 0x4E76477Eu,
    0xE196A311u, 0x286E9259u, 0x4BBFDC78u, 0x8247ED30u, 0x2DA7095Fu, 0xE45F3817u,
    0xEA05951Du, 0x23FDA455u, 0x8C1D403Au, 0x45E57172u, 0x26343F53u, 0xEFCC0E1Bu,
    0x402CEA74u, 0x89D4DB3Cu, 0x5C99B060u, 0x95618128u, 0x3A816547u, 0xF379540Fu,
    0x90A81A2Eu, 0x59502B66u, 0xF6B0CF09u, 0x3F48FE41u, 0x3112534Bu, 0xF8EA6203u,
    0x570A866Cu, 0x9EF2B724u, 0xFD23F905u, 0x34DBC84Du, 0x9B3B2C22u, 0x52C31D6Au,
    0xC4494D2Du, 0x0DB17C65u, 0xA251980Au, 0x6BA9A942u, 0x0878E763u, 0xC180D62Bu,
    0x6E603244u, 0xA798030Cu, 0xA9C2AE06u, 0x603A9F4Eu, 0xCFDA7B21u, 0x06224A69u,
    0x65F30448u, 0xAC0B3500u, 0x03EBD16Fu, 0xCA13E027u, 0x1F5E8B7Bu, 0xD6A6BA33u,
    0x79465E5Cu, 0xB0BE6F14u, 0xD36F2135u, 0x1A97107Du, 0xB577F412u, 0x7C8FC55Au,
    0x72D56850u, 0xBB2D5918u, 0x14CDBD77u, 0xDD358C3Fu, 0xBEE4C21Eu, 0x771CF356u,
    0xD8FC1739u, 0x11042671u, 0xFAF45BDBu, 0x330C6A93u, 0x9CEC8EFCu, 0x5514BFB4u,
    0x36C5F195u, 0xFF3DC0DDu, 0x50DD24B2u, 0x992515FAu, 0x977FB8F0u, 0x5E8789B8u,
    0xF1676DD7u, 0x389F5C9Fu, 0x5B4E12BEu, 0x92B623F6u, 0x3D56C799u, 0xF4AEF6D1u,
    0x21E39D8Du, 0xE81BACC5u, 0x47FB48AAu, 0x8E0379E2u, 0xEDD237C3u, 0x242A068Bu,
    0x8BCAE2E4u, 0x4232D3ACu, 0x4C687EA6u, 0x85904FEEu, 0x2A70AB81u, 0xE3889AC9u,
    0x8059D4E8u, 0x49A1E5A0u, 0xE64101CFu, 0x2FB93087u, 0xB93360C0u, 0x70CB5188u,
    0xDF2BB5E7u, 0x16D384AFu, 0x7502CA8Eu, 0xBCFAFBC6u, 0x131A1FA9u, 0xDAE22EE1u,
    0xD4B883EBu, 0x1D40B2A3u, 0xB2A056CCu, 0x7B586784u, 0x188929A5u, 0xD17118EDu,
    0x7E91FC82u, 0xB769CDCAu, 0x6224A696u, 0xABDC97DEu, 0x043C73B1u, 0xCDC442F9u,
    0xAE150CD8u, 0x67ED3D90u, 0xC80DD9FFu, 0x01F5E8B7u, 0x0FAF45BDu, 0xC65774F5u,
    0x69B7909Au, 0xA04FA1D2u, 0xC39EEFF3u, 0x0A66DEBBu, 0xA5863AD4u, 0x6C7E0B9Cu,
    0x7D7A2DEDu, 0xB4821CA5u, 0x1B62F8CAu, 0xD29AC982u, 0xB14B87A3u, 0x78B3B6EBu,
    0xD7535284u, 0x1EAB63CCu, 0x10F1CEC6u, 0xD909FF8Eu, 0x76E91BE1u, 0xBF112AA9u,
    0xDCC06488u, 0x153855C0u, 0xBAD8B1AFu, 0x732080E7u, 0xA66DEBBBu, 0x6F95DAF3u,
    0xC0753E9Cu, 0x098D0FD4u, 0x6A5C41F5u, 0xA3A470BDu, 0x0C4494D2u, 0xC5BCA59Au,
    0xCBE60890u, 0x021E39D8u, 0xADFEDDB7u, 0x6406ECFFu, 0x07D7A2DEu, 0xCE2F9396u,
    0x61CF77F9u, 0xA83746B1u, 0x3EBD16F6u, 0xF74527BEu, 0x58A5C3D1u, 0x915DF299u,
    0xF28CBCB8u, 0x3B748DF0u, 0x9494699Fu, 0x5D6C58D7u, 0x5336F5DDu, 0x9ACEC495u,
    0x352E20FAu, 0xFCD611B2u, 0x9F075F93u, 0x56FF6EDBu, 0xF91F8AB4u, 0x30E7BBFCu,
    0xE5AAD0A0u, 0x2C52E1E8u, 0x83B20587u, 0x4A4A34CFu, 0x299B7AEEu, 0xE0634BA6u,
    0x4F83AFC9u, 0x867B9E81u, 0x8821338Bu, 0x41D902C3u, 0xEE39E6ACu, 0x27C1D7E4u,
    0x441099C5u, 0x8DE8A88Du, 0x22084CE2u, 0xEBF07DAAu,
};
inline uint32_t crcHandleTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kHandleTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// InputList: bump allocator, reset per frame; never frees individual allocations.
class InputList {
public:
    explicit InputList(size_t bytes = 262144) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~InputList() { std::free(base_); }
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

// ChannelTree: bump allocator, reset per frame; never frees individual allocations.
class ChannelTree {
public:
    explicit ChannelTree(size_t bytes = 1048576) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~ChannelTree() { std::free(base_); }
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

// ProbeSetDense: fixed-size block pool with an intrusive free list.
class ProbeSetDense {
public:
    explicit ProbeSetDense(size_t blockSize = 128, size_t blocksPerChunk = 128)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~ProbeSetDense() { for (void* c : chunks_) std::free(c); }
    ProbeSetDense(const ProbeSetDense&) = delete;
    ProbeSetDense& operator=(const ProbeSetDense&) = delete;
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

enum class ChunkModeEx : uint16_t {
    Evicted = 0,
    Staged = 1,
    Authoritative = 4,
    Culled = 3,
    Static = 5,
    Faded = 10,
    Ordered = 6,
    Unreliable = 14,
    OneShot = 8,
    Active = 18,
    Duplicate = 40,
    Muted = 11,
    Unique = 48,
    Queued = 13,
    Dirty = 28,
    Sleeping = 15,
    Awake = 16,
    Interpolated = 17,
    Pending = 72,
    Dynamic = 38,
    Retired = 20,
    Idle = 84,
    Sensor = 44,
    None = 23,
    Corrected = 24,
    Late = 50,
    Lost = 52,
    Closed = 108
};
inline const char* toString(ChunkModeEx v) {
    switch (v) {
        case ChunkModeEx::Evicted: return "Evicted";
        case ChunkModeEx::Staged: return "Staged";
        case ChunkModeEx::Authoritative: return "Authoritative";
        case ChunkModeEx::Culled: return "Culled";
        case ChunkModeEx::Static: return "Static";
        case ChunkModeEx::Faded: return "Faded";
        case ChunkModeEx::Ordered: return "Ordered";
        case ChunkModeEx::Unreliable: return "Unreliable";
        case ChunkModeEx::OneShot: return "OneShot";
        case ChunkModeEx::Active: return "Active";
        case ChunkModeEx::Duplicate: return "Duplicate";
        case ChunkModeEx::Muted: return "Muted";
        case ChunkModeEx::Unique: return "Unique";
        case ChunkModeEx::Queued: return "Queued";
        case ChunkModeEx::Dirty: return "Dirty";
        case ChunkModeEx::Sleeping: return "Sleeping";
        case ChunkModeEx::Awake: return "Awake";
        case ChunkModeEx::Interpolated: return "Interpolated";
        case ChunkModeEx::Pending: return "Pending";
        case ChunkModeEx::Dynamic: return "Dynamic";
        case ChunkModeEx::Retired: return "Retired";
        case ChunkModeEx::Idle: return "Idle";
        case ChunkModeEx::Sensor: return "Sensor";
        case ChunkModeEx::None: return "None";
        case ChunkModeEx::Corrected: return "Corrected";
        case ChunkModeEx::Late: return "Late";
        case ChunkModeEx::Lost: return "Lost";
        case ChunkModeEx::Closed: return "Closed";
    }
    return "?";
}

// NodeRing: fixed-size block pool with an intrusive free list.
class NodeRing {
public:
    explicit NodeRing(size_t blockSize = 48, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~NodeRing() { for (void* c : chunks_) std::free(c); }
    NodeRing(const NodeRing&) = delete;
    NodeRing& operator=(const NodeRing&) = delete;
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

// InputTable: fixed-size block pool with an intrusive free list.
class InputTable {
public:
    explicit InputTable(size_t blockSize = 96, size_t blocksPerChunk = 64)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~InputTable() { for (void* c : chunks_) std::free(c); }
    InputTable(const InputTable&) = delete;
    InputTable& operator=(const InputTable&) = delete;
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

inline uint32_t hashVoiceMixLocal(const void* data, size_t n, uint32_t seed = 0x25000D8Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE7C309B7u; k = (k << 12) | (k >> 20); k *= 0xB29D91C1u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x150D52B2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE7C309B7u; t = (t << 12) | (t >> 20); t *= 0xB29D91C1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BatchStreamFast: fixed-size block pool with an intrusive free list.
class BatchStreamFast {
public:
    explicit BatchStreamFast(size_t blockSize = 128, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~BatchStreamFast() { for (void* c : chunks_) std::free(c); }
    BatchStreamFast(const BatchStreamFast&) = delete;
    BatchStreamFast& operator=(const BatchStreamFast&) = delete;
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

// InputMixerDense: bump allocator, reset per frame; never frees individual allocations.
class InputMixerDense {
public:
    explicit InputMixerDense(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~InputMixerDense() { std::free(base_); }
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

inline uint32_t hashIslandMix(const void* data, size_t n, uint32_t seed = 0xBB114E05u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x00668953u; k = (k << 12) | (k >> 20); k *= 0x14BA30EDu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x89F2DB4Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x00668953u; t = (t << 12) | (t >> 20); t *= 0x14BA30EDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SocketReader: bump allocator, reset per frame; never frees individual allocations.
class SocketReader {
public:
    explicit SocketReader(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~SocketReader() { std::free(base_); }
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

inline uint32_t hashReplicaMixPacked(const void* data, size_t n, uint32_t seed = 0x2F2C4E59u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF84AA6B3u; k = (k << 12) | (k >> 20); k *= 0x64567A61u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x3E41A0CBu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF84AA6B3u; t = (t << 12) | (t >> 20); t *= 0x64567A61u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FrameQueue: bump allocator, reset per frame; never frees individual allocations.
class FrameQueue {
public:
    explicit FrameQueue(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~FrameQueue() { std::free(base_); }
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

enum class ContactModeSparse : uint16_t {
    Sensor = 0,
    Interpolated = 2,
    Occluded = 3,
    Streaming = 6,
    Reliable = 16,
    Static = 20,
    Duplicate = 7,
    Looping = 8,
    Resident = 32,
    Authoritative = 18,
    Evicted = 40,
    Locked = 11,
    OneShot = 24,
    Active = 13,
    Trigger = 14,
    Acked = 60,
    Ordered = 33,
    Clean = 17,
    Late = 19,
    Unreliable = 38,
    Dirty = 80,
    Faded = 21,
    Unique = 22,
    Lost = 92,
    Predicted = 25
};
inline const char* toString(ContactModeSparse v) {
    switch (v) {
        case ContactModeSparse::Sensor: return "Sensor";
        case ContactModeSparse::Interpolated: return "Interpolated";
        case ContactModeSparse::Occluded: return "Occluded";
        case ContactModeSparse::Streaming: return "Streaming";
        case ContactModeSparse::Reliable: return "Reliable";
        case ContactModeSparse::Static: return "Static";
        case ContactModeSparse::Duplicate: return "Duplicate";
        case ContactModeSparse::Looping: return "Looping";
        case ContactModeSparse::Resident: return "Resident";
        case ContactModeSparse::Authoritative: return "Authoritative";
        case ContactModeSparse::Evicted: return "Evicted";
        case ContactModeSparse::Locked: return "Locked";
        case ContactModeSparse::OneShot: return "OneShot";
        case ContactModeSparse::Active: return "Active";
        case ContactModeSparse::Trigger: return "Trigger";
        case ContactModeSparse::Acked: return "Acked";
        case ContactModeSparse::Ordered: return "Ordered";
        case ContactModeSparse::Clean: return "Clean";
        case ContactModeSparse::Late: return "Late";
        case ContactModeSparse::Unreliable: return "Unreliable";
        case ContactModeSparse::Dirty: return "Dirty";
        case ContactModeSparse::Faded: return "Faded";
        case ContactModeSparse::Unique: return "Unique";
        case ContactModeSparse::Lost: return "Lost";
        case ContactModeSparse::Predicted: return "Predicted";
    }
    return "?";
}

} // namespace ath::core
