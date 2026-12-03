// src/core/memory/chunk_stream_0352.cpp
// ath engine 41.30-beta -- core/memory
#include <cstddef>
#include <cmath>
#include <string>
#include <cstring>
#include <condition_variable>

namespace ath::core {

static constexpr const char* kBuild_0352 = "41.30-beta";

// SlotTrackerFast: bump allocator, reset per frame; never frees individual allocations.
class SlotTrackerFast {
public:
    explicit SlotTrackerFast(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~SlotTrackerFast() { std::free(base_); }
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

inline uint32_t hashContactMixSparse(const void* data, size_t n, uint32_t seed = 0x9E0A0590u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7D262C21u; k = (k << 16) | (k >> 16); k *= 0xF4A31DEBu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x44ED1E60u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7D262C21u; t = (t << 16) | (t >> 16); t *= 0xF4A31DEBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BoneSetFast: fixed-size block pool with an intrusive free list.
class BoneSetFast {
public:
    explicit BoneSetFast(size_t blockSize = 64, size_t blocksPerChunk = 512)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~BoneSetFast() { for (void* c : chunks_) std::free(c); }
    BoneSetFast(const BoneSetFast&) = delete;
    BoneSetFast& operator=(const BoneSetFast&) = delete;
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

// PixelFilterOrdered: bump allocator, reset per frame; never frees individual allocations.
class PixelFilterOrdered {
public:
    explicit PixelFilterOrdered(size_t bytes = 262144) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~PixelFilterOrdered() { std::free(base_); }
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

// InputRingMt: bump allocator, reset per frame; never frees individual allocations.
class InputRingMt {
public:
    explicit InputRingMt(size_t bytes = 1048576) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~InputRingMt() { std::free(base_); }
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

// IslandVec: 3-component vector helpers.
struct IslandVec { float x, y, z; };
inline IslandVec operator+(IslandVec a, IslandVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVec operator-(IslandVec a, IslandVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVec operator*(IslandVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVec a, IslandVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVec cross(IslandVec a, IslandVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVec a) { return std::sqrt(dot(a, a)); }
inline IslandVec normalize(IslandVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : IslandVec{0, 0, 0}; }
inline IslandVec lerp(IslandVec a, IslandVec b, float t) { return a + (b - a) * t; }

// FrameSampler: fixed-size block pool with an intrusive free list.
class FrameSampler {
public:
    explicit FrameSampler(size_t blockSize = 96, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~FrameSampler() { for (void* c : chunks_) std::free(c); }
    FrameSampler(const FrameSampler&) = delete;
    FrameSampler& operator=(const FrameSampler&) = delete;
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

// NodeCursorEx: fixed-size block pool with an intrusive free list.
class NodeCursorEx {
public:
    explicit NodeCursorEx(size_t blockSize = 96, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~NodeCursorEx() { for (void* c : chunks_) std::free(c); }
    NodeCursorEx(const NodeCursorEx&) = delete;
    NodeCursorEx& operator=(const NodeCursorEx&) = delete;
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

inline uint32_t hashPacketMix(const void* data, size_t n, uint32_t seed = 0x290D6CA9u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3033EA07u; k = (k << 11) | (k >> 21); k *= 0x387860A9u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x2E147BE2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3033EA07u; t = (t << 11) | (t >> 21); t *= 0x387860A9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BatchCacheStable: bump allocator, reset per frame; never frees individual allocations.
class BatchCacheStable {
public:
    explicit BatchCacheStable(size_t bytes = 262144) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~BatchCacheStable() { std::free(base_); }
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

// BoneTrackerLite: fixed-size block pool with an intrusive free list.
class BoneTrackerLite {
public:
    explicit BoneTrackerLite(size_t blockSize = 64, size_t blocksPerChunk = 512)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~BoneTrackerLite() { for (void* c : chunks_) std::free(c); }
    BoneTrackerLite(const BoneTrackerLite&) = delete;
    BoneTrackerLite& operator=(const BoneTrackerLite&) = delete;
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

// EntryIndexShared: bump allocator, reset per frame; never frees individual allocations.
class EntryIndexShared {
public:
    explicit EntryIndexShared(size_t bytes = 1048576) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~EntryIndexShared() { std::free(base_); }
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

// CursorSchedulerEx: fixed-size block pool with an intrusive free list.
class CursorSchedulerEx {
public:
    explicit CursorSchedulerEx(size_t blockSize = 32, size_t blocksPerChunk = 128)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~CursorSchedulerEx() { for (void* c : chunks_) std::free(c); }
    CursorSchedulerEx(const CursorSchedulerEx&) = delete;
    CursorSchedulerEx& operator=(const CursorSchedulerEx&) = delete;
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

// SpanPoolDense: fixed-size block pool with an intrusive free list.
class SpanPoolDense {
public:
    explicit SpanPoolDense(size_t blockSize = 64, size_t blocksPerChunk = 128)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~SpanPoolDense() { for (void* c : chunks_) std::free(c); }
    SpanPoolDense(const SpanPoolDense&) = delete;
    SpanPoolDense& operator=(const SpanPoolDense&) = delete;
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

// GlyphTable: reflected CRC table for polynomial 0xEFCCB8E5.
static const uint32_t kGlyphTable[256] = {
    0x00000000u, 0x6F01053Bu, 0xDE020A76u, 0xB1030F4Du, 0x639D6527u, 0x0C9C601Cu,
    0xBD9F6F51u, 0xD29E6A6Au, 0xC73ACA4Eu, 0xA83BCF75u, 0x1938C038u, 0x7639C503u,
    0xA4A7AF69u, 0xCBA6AA52u, 0x7AA5A51Fu, 0x15A4A024u, 0x51ECE557u, 0x3EEDE06Cu,
    0x8FEEEF21u, 0xE0EFEA1Au, 0x32718070u, 0x5D70854Bu, 0xEC738A06u, 0x83728F3Du,
    0x96D62F19u, 0xF9D72A22u, 0x48D4256Fu, 0x27D52054u, 0xF54B4A3Eu, 0x9A4A4F05u,
    0x2B494048u, 0x44484573u, 0xA3D9CAAEu, 0xCCD8CF95u, 0x7DDBC0D8u, 0x12DAC5E3u,
    0xC044AF89u, 0xAF45AAB2u, 0x1E46A5FFu, 0x7147A0C4u, 0x64E300E0u, 0x0BE205DBu,
    0xBAE10A96u, 0xD5E00FADu, 0x077E65C7u, 0x687F60FCu, 0xD97C6FB1u, 0xB67D6A8Au,
    0xF2352FF9u, 0x9D342AC2u, 0x2C37258Fu, 0x433620B4u, 0x91A84ADEu, 0xFEA94FE5u,
    0x4FAA40A8u, 0x20AB4593u, 0x350FE5B7u, 0x5A0EE08Cu, 0xEB0DEFC1u, 0x840CEAFAu,
    0x56928090u, 0x399385ABu, 0x88908AE6u, 0xE7918FDDu, 0x982AE497u, 0xF72BE1ACu,
    0x4628EEE1u, 0x2929EBDAu, 0xFBB781B0u, 0x94B6848Bu, 0x25B58BC6u, 0x4AB48EFDu,
    0x5F102ED9u, 0x30112BE2u, 0x811224AFu, 0xEE132194u, 0x3C8D4BFEu, 0x538C4EC5u,
    0xE28F4188u, 0x8D8E44B3u, 0xC9C601C0u, 0xA6C704FBu, 0x17C40BB6u, 0x78C50E8Du,
    0xAA5B64E7u, 0xC55A61DCu, 0x74596E91u, 0x1B586BAAu, 0x0EFCCB8Eu, 0x61FDCEB5u,
    0xD0FEC1F8u, 0xBFFFC4C3u, 0x6D61AEA9u, 0x0260AB92u, 0xB363A4DFu, 0xDC62A1E4u,
    0x3BF32E39u, 0x54F22B02u, 0xE5F1244Fu, 0x8AF02174u, 0x586E4B1Eu, 0x376F4E25u,
    0x866C4168u, 0xE96D4453u, 0xFCC9E477u, 0x93C8E14Cu, 0x22CBEE01u, 0x4DCAEB3Au,
    0x9F548150u, 0xF055846Bu, 0x41568B26u, 0x2E578E1Du, 0x6A1FCB6Eu, 0x051ECE55u,
    0xB41DC118u, 0xDB1CC423u, 0x0982AE49u, 0x6683AB72u, 0xD780A43Fu, 0xB881A104u,
    0xAD250120u, 0xC224041Bu, 0x73270B56u, 0x1C260E6Du, 0xCEB86407u, 0xA1B9613Cu,
    0x10BA6E71u, 0x7FBB6B4Au, 0xEFCCB8E5u, 0x80CDBDDEu, 0x31CEB293u, 0x5ECFB7A8u,
    0x8C51DDC2u, 0xE350D8F9u, 0x5253D7B4u, 0x3D52D28Fu, 0x28F672ABu, 0x47F77790u,
    0xF6F478DDu, 0x99F57DE6u, 0x4B6B178Cu, 0x246A12B7u, 0x95691DFAu, 0xFA6818C1u,
    0xBE205DB2u, 0xD1215889u, 0x602257C4u, 0x0F2352FFu, 0xDDBD3895u, 0xB2BC3DAEu,
    0x03BF32E3u, 0x6CBE37D8u, 0x791A97FCu, 0x161B92C7u, 0xA7189D8Au, 0xC81998B1u,
    0x1A87F2DBu, 0x7586F7E0u, 0xC485F8ADu, 0xAB84FD96u, 0x4C15724Bu, 0x23147770u,
    0x9217783Du, 0xFD167D06u, 0x2F88176Cu, 0x40891257u, 0xF18A1D1Au, 0x9E8B1821u,
    0x8B2FB805u, 0xE42EBD3Eu, 0x552DB273u, 0x3A2CB748u, 0xE8B2DD22u, 0x87B3D819u,
    0x36B0D754u, 0x59B1D26Fu, 0x1DF9971Cu, 0x72F89227u, 0xC3FB9D6Au, 0xACFA9851u,
    0x7E64F23Bu, 0x1165F700u, 0xA066F84Du, 0xCF67FD76u, 0xDAC35D52u, 0xB5C25869u,
    0x04C15724u, 0x6BC0521Fu, 0xB95E3875u, 0xD65F3D4Eu, 0x675C3203u, 0x085D3738u,
    0x77E65C72u, 0x18E75949u, 0xA9E45604u, 0xC6E5533Fu, 0x147B3955u, 0x7B7A3C6Eu,
    0xCA793323u, 0xA5783618u, 0xB0DC963Cu, 0xDFDD9307u, 0x6EDE9C4Au, 0x01DF9971u,
    0xD341F31Bu, 0xBC40F620u, 0x0D43F96Du, 0x6242FC56u, 0x260AB925u, 0x490BBC1Eu,
    0xF808B353u, 0x9709B668u, 0x4597DC02u, 0x2A96D939u, 0x9B95D674u, 0xF494D34Fu,
    0xE130736Bu, 0x8E317650u, 0x3F32791Du, 0x50337C26u, 0x82AD164Cu, 0xEDAC1377u,
    0x5CAF1C3Au, 0x33AE1901u, 0xD43F96DCu, 0xBB3E93E7u, 0x0A3D9CAAu, 0x653C9991u,
    0xB7A2F3FBu, 0xD8A3F6C0u, 0x69A0F98Du, 0x06A1FCB6u, 0x13055C92u, 0x7C0459A9u,
    0xCD0756E4u, 0xA20653DFu, 0x709839B5u, 0x1F993C8Eu, 0xAE9A33C3u, 0xC19B36F8u,
    0x85D3738Bu, 0xEAD276B0u, 0x5BD179FDu, 0x34D07CC6u, 0xE64E16ACu, 0x894F1397u,
    0x384C1CDAu, 0x574D19E1u, 0x42E9B9C5u, 0x2DE8BCFEu, 0x9CEBB3B3u, 0xF3EAB688u,
    0x2174DCE2u, 0x4E75D9D9u, 0xFF76D694u, 0x9077D3AFu,
};
inline uint32_t crcGlyphTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kGlyphTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashAnchorMixFast(const void* data, size_t n, uint32_t seed = 0x8AE00D64u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC489E17Fu; k = (k << 13) | (k >> 19); k *= 0x507D3AF1u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xA5A2BAEBu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC489E17Fu; t = (t << 13) | (t >> 19); t *= 0x507D3AF1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TokenSet: fixed-size block pool with an intrusive free list.
class TokenSet {
public:
    explicit TokenSet(size_t blockSize = 128, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~TokenSet() { for (void* c : chunks_) std::free(c); }
    TokenSet(const TokenSet&) = delete;
    TokenSet& operator=(const TokenSet&) = delete;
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

// ChannelSinkSparse: ring of formatted log records; oldest overwritten when full.
class ChannelSinkSparse {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashCursorMixMt(const void* data, size_t n, uint32_t seed = 0x5BC03A3Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2E3EF5FDu; k = (k << 17) | (k >> 15); k *= 0x299C72F5u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x14259ED2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2E3EF5FDu; t = (t << 17) | (t >> 15); t *= 0x299C72F5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SlotSinkOrdered: ring of formatted log records; oldest overwritten when full.
class SlotSinkOrdered {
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

// InputBuffer: fixed-size block pool with an intrusive free list.
class InputBuffer {
public:
    explicit InputBuffer(size_t blockSize = 48, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~InputBuffer() { for (void* c : chunks_) std::free(c); }
    InputBuffer(const InputBuffer&) = delete;
    InputBuffer& operator=(const InputBuffer&) = delete;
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

// CursorIndexShared: bump allocator, reset per frame; never frees individual allocations.
class CursorIndexShared {
public:
    explicit CursorIndexShared(size_t bytes = 65536) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~CursorIndexShared() { std::free(base_); }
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

// NodeStreamSparse: bump allocator, reset per frame; never frees individual allocations.
class NodeStreamSparse {
public:
    explicit NodeStreamSparse(size_t bytes = 262144) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~NodeStreamSparse() { std::free(base_); }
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

// ContactPlanner: fixed-size block pool with an intrusive free list.
class ContactPlanner {
public:
    explicit ContactPlanner(size_t blockSize = 32, size_t blocksPerChunk = 64)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~ContactPlanner() { for (void* c : chunks_) std::free(c); }
    ContactPlanner(const ContactPlanner&) = delete;
    ContactPlanner& operator=(const ContactPlanner&) = delete;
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

inline uint32_t hashBucketMix(const void* data, size_t n, uint32_t seed = 0x9CC5976Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x860E1EEDu; k = (k << 16) | (k >> 16); k *= 0xB5AB960Fu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xF89861EDu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x860E1EEDu; t = (t << 16) | (t >> 16); t *= 0xB5AB960Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CellTable: bump allocator, reset per frame; never frees individual allocations.
class CellTable {
public:
    explicit CellTable(size_t bytes = 65536) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~CellTable() { std::free(base_); }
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

// IslandTableStable: reflected CRC table for polynomial 0x1683CF21.
static const uint32_t kIslandTableStable[256] = {
    0x00000000u, 0x10586F24u, 0x0DB7400Bu, 0x1DEF2F2Fu, 0x1B6E8016u, 0x0B36EF32u,
    0x16D9C01Du, 0x0681AF39u, 0x1BDA9E6Fu, 0x0B82F14Bu, 0x166DDE64u, 0x0635B140u,
    0x00B41E79u, 0x10EC715Du, 0x0D035E72u, 0x1D5B3156u, 0x1AB2A29Du, 0x0AEACDB9u,
    0x1705E296u, 0x075D8DB2u, 0x01DC228Bu, 0x11844DAFu, 0x0C6B6280u, 0x1C330DA4u,
    0x01683CF2u, 0x113053D6u, 0x0CDF7CF9u, 0x1C8713DDu, 0x1A06BCE4u, 0x0A5ED3C0u,
    0x17B1FCEFu, 0x07E993CBu, 0x1862DB79u, 0x083AB45Du, 0x15D59B72u, 0x058DF456u,
    0x030C5B6Fu, 0x1354344Bu, 0x0EBB1B64u, 0x1EE37440u, 0x03B84516u, 0x13E02A32u,
    0x0E0F051Du, 0x1E576A39u, 0x18D6C500u, 0x088EAA24u, 0x1561850Bu, 0x0539EA2Fu,
    0x02D079E4u, 0x128816C0u, 0x0F6739EFu, 0x1F3F56CBu, 0x19BEF9F2u, 0x09E696D6u,
    0x1409B9F9u, 0x0451D6DDu, 0x190AE78Bu, 0x095288AFu, 0x14BDA780u, 0x04E5C8A4u,
    0x0264679Du, 0x123C08B9u, 0x0FD32796u, 0x1F8B48B2u, 0x1DC228B1u, 0x0D9A4795u,
    0x107568BAu, 0x002D079Eu, 0x06ACA8A7u, 0x16F4C783u, 0x0B1BE8ACu, 0x1B438788u,
    0x0618B6DEu, 0x1640D9FAu, 0x0BAFF6D5u, 0x1BF799F1u, 0x1D7636C8u, 0x0D2E59ECu,
    0x10C176C3u, 0x009919E7u, 0x07708A2Cu, 0x1728E508u, 0x0AC7CA27u, 0x1A9FA503u,
    0x1C1E0A3Au, 0x0C46651Eu, 0x11A94A31u, 0x01F12515u, 0x1CAA1443u, 0x0CF27B67u,
    0x111D5448u, 0x01453B6Cu, 0x07C49455u, 0x179CFB71u, 0x0A73D45Eu, 0x1A2BBB7Au,
    0x05A0F3C8u, 0x15F89CECu, 0x0817B3C3u, 0x184FDCE7u, 0x1ECE73DEu, 0x0E961CFAu,
    0x137933D5u, 0x03215CF1u, 0x1E7A6DA7u, 0x0E220283u, 0x13CD2DACu, 0x03954288u,
    0x0514EDB1u, 0x154C8295u, 0x08A3ADBAu, 0x18FBC29Eu, 0x1F125155u, 0x0F4A3E71u,
    0x12A5115Eu, 0x02FD7E7Au, 0x047CD143u, 0x1424BE67u, 0x09CB9148u, 0x1993FE6Cu,
    0x04C8CF3Au, 0x1490A01Eu, 0x097F8F31u, 0x1927E015u, 0x1FA64F2Cu, 0x0FFE2008u,
    0x12110F27u, 0x02496003u, 0x1683CF21u, 0x06DBA005u, 0x1B348F2Au, 0x0B6CE00Eu,
    0x0DED4F37u, 0x1DB52013u, 0x005A0F3Cu, 0x10026018u, 0x0D59514Eu, 0x1D013E6Au,
    0x00EE1145u, 0x10B67E61u, 0x1637D158u, 0x066FBE7Cu, 0x1B809153u, 0x0BD8FE77u,
    0x0C316DBCu, 0x1C690298u, 0x01862DB7u, 0x11DE4293u, 0x175FEDAAu, 0x0707828Eu,
    0x1AE8ADA1u, 0x0AB0C285u, 0x17EBF3D3u, 0x07B39CF7u, 0x1A5CB3D8u, 0x0A04DCFCu,
    0x0C8573C5u, 0x1CDD1CE1u, 0x013233CEu, 0x116A5CEAu, 0x0EE11458u, 0x1EB97B7Cu,
    0x03565453u, 0x130E3B77u, 0x158F944Eu, 0x05D7FB6Au, 0x1838D445u, 0x0860BB61u,
    0x153B8A37u, 0x0563E513u, 0x188CCA3Cu, 0x08D4A518u, 0x0E550A21u, 0x1E0D6505u,
    0x03E24A2Au, 0x13BA250Eu, 0x1453B6C5u, 0x040BD9E1u, 0x19E4F6CEu, 0x09BC99EAu,
    0x0F3D36D3u, 0x1F6559F7u, 0x028A76D8u, 0x12D219FCu, 0x0F8928AAu, 0x1FD1478Eu,
    0x023E68A1u, 0x12660785u, 0x14E7A8BCu, 0x04BFC798u, 0x1950E8B7u, 0x09088793u,
    0x0B41E790u, 0x1B1988B4u, 0x06F6A79Bu, 0x16AEC8BFu, 0x102F6786u, 0x007708A2u,
    0x1D98278Du, 0x0DC048A9u, 0x109B79FFu, 0x00C316DBu, 0x1D2C39F4u, 0x0D7456D0u,
    0x0BF5F9E9u, 0x1BAD96CDu, 0x0642B9E2u, 0x161AD6C6u, 0x11F3450Du, 0x01AB2A29u,
    0x1C440506u, 0x0C1C6A22u, 0x0A9DC51Bu, 0x1AC5AA3Fu, 0x072A8510u, 0x1772EA34u,
    0x0A29DB62u, 0x1A71B446u, 0x079E9B69u, 0x17C6F44Du, 0x11475B74u, 0x011F3450u,
    0x1CF01B7Fu, 0x0CA8745Bu, 0x13233CE9u, 0x037B53CDu, 0x1E947CE2u, 0x0ECC13C6u,
    0x084DBCFFu, 0x1815D3DBu, 0x05FAFCF4u, 0x15A293D0u, 0x08F9A286u, 0x18A1CDA2u,
    0x054EE28Du, 0x15168DA9u, 0x13972290u, 0x03CF4DB4u, 0x1E20629Bu, 0x0E780DBFu,
    0x09919E74u, 0x19C9F150u, 0x0426DE7Fu, 0x147EB15Bu, 0x12FF1E62u, 0x02A77146u,
    0x1F485E69u, 0x0F10314Du, 0x124B001Bu, 0x02136F3Fu, 0x1FFC4010u, 0x0FA42F34u,
    0x0925800Du, 0x197DEF29u, 0x0492C006u, 0x14CAAF22u,
};
inline uint32_t crcIslandTableStable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kIslandTableStable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ProbeCache: bump allocator, reset per frame; never frees individual allocations.
class ProbeCache {
public:
    explicit ProbeCache(size_t bytes = 1048576) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~ProbeCache() { std::free(base_); }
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

// SlotPool: bump allocator, reset per frame; never frees individual allocations.
class SlotPool {
public:
    explicit SlotPool(size_t bytes = 262144) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~SlotPool() { std::free(base_); }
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

inline uint32_t hashGlyphMixSparse(const void* data, size_t n, uint32_t seed = 0xB0D8BF63u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x02F90731u; k = (k << 12) | (k >> 20); k *= 0x1C8B1389u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x790B3882u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x02F90731u; t = (t << 12) | (t >> 20); t *= 0x1C8B1389u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ShardHeapSparse: fixed-size block pool with an intrusive free list.
class ShardHeapSparse {
public:
    explicit ShardHeapSparse(size_t blockSize = 32, size_t blocksPerChunk = 64)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~ShardHeapSparse() { for (void* c : chunks_) std::free(c); }
    ShardHeapSparse(const ShardHeapSparse&) = delete;
    ShardHeapSparse& operator=(const ShardHeapSparse&) = delete;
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

} // namespace ath::core
