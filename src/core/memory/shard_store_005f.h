// src/core/memory/shard_store_005f.h
// ath engine 41.30-beta -- core/memory
#pragma once
#include <new>
#include <thread>
#include <atomic>
#include <string>
#include <cstdint>
#include <cmath>
#include <condition_variable>
#include <cstdlib>
#include <algorithm>
#include <functional>
#include "ath/audio/slot_ring_005e.h"
#include "ath/render/batch_queue_0057.h"

namespace ath::core {

static constexpr const char* kBuild_005f = "41.30-beta";

// PacketCursorOrdered: fixed-size block pool with an intrusive free list.
class PacketCursorOrdered {
public:
    explicit PacketCursorOrdered(size_t blockSize = 128, size_t blocksPerChunk = 512)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~PacketCursorOrdered() { for (void* c : chunks_) std::free(c); }
    PacketCursorOrdered(const PacketCursorOrdered&) = delete;
    PacketCursorOrdered& operator=(const PacketCursorOrdered&) = delete;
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

inline uint32_t hashPixelMix(const void* data, size_t n, uint32_t seed = 0x8D80DC3Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9AEAEE0Du; k = (k << 15) | (k >> 17); k *= 0xEBCECA39u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x94309412u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9AEAEE0Du; t = (t << 15) | (t >> 17); t *= 0xEBCECA39u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LayerReader: fixed-size block pool with an intrusive free list.
class LayerReader {
public:
    explicit LayerReader(size_t blockSize = 32, size_t blocksPerChunk = 128)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~LayerReader() { for (void* c : chunks_) std::free(c); }
    LayerReader(const LayerReader&) = delete;
    LayerReader& operator=(const LayerReader&) = delete;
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

inline uint32_t hashSlotMixMt(const void* data, size_t n, uint32_t seed = 0xAEC9CAF9u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA6557DFFu; k = (k << 12) | (k >> 20); k *= 0x5D020ACBu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x17199E1Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA6557DFFu; t = (t << 12) | (t >> 20); t *= 0x5D020ACBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EntryWindowEx: bump allocator, reset per frame; never frees individual allocations.
class EntryWindowEx {
public:
    explicit EntryWindowEx(size_t bytes = 65536) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~EntryWindowEx() { std::free(base_); }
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

// TileQueue: fixed-size block pool with an intrusive free list.
class TileQueue {
public:
    explicit TileQueue(size_t blockSize = 96, size_t blocksPerChunk = 512)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~TileQueue() { for (void* c : chunks_) std::free(c); }
    TileQueue(const TileQueue&) = delete;
    TileQueue& operator=(const TileQueue&) = delete;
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

inline uint32_t hashCellMixShared(const void* data, size_t n, uint32_t seed = 0xE8C63FF2u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2D7D35CDu; k = (k << 12) | (k >> 20); k *= 0xCA46F9E7u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x49D67E35u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2D7D35CDu; t = (t << 12) | (t >> 20); t *= 0xCA46F9E7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CellArenaMt: fixed-size block pool with an intrusive free list.
class CellArenaMt {
public:
    explicit CellArenaMt(size_t blockSize = 96, size_t blocksPerChunk = 512)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~CellArenaMt() { for (void* c : chunks_) std::free(c); }
    CellArenaMt(const CellArenaMt&) = delete;
    CellArenaMt& operator=(const CellArenaMt&) = delete;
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

// AnchorTable: bump allocator, reset per frame; never frees individual allocations.
class AnchorTable {
public:
    explicit AnchorTable(size_t bytes = 262144) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~AnchorTable() { std::free(base_); }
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

// AnchorMap: fixed-size block pool with an intrusive free list.
class AnchorMap {
public:
    explicit AnchorMap(size_t blockSize = 96, size_t blocksPerChunk = 128)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~AnchorMap() { for (void* c : chunks_) std::free(c); }
    AnchorMap(const AnchorMap&) = delete;
    AnchorMap& operator=(const AnchorMap&) = delete;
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

inline uint32_t hashFenceMixShared(const void* data, size_t n, uint32_t seed = 0x8A9BE835u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD43A810Fu; k = (k << 12) | (k >> 20); k *= 0xC2DC69A9u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xAF9AF2A6u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD43A810Fu; t = (t << 12) | (t >> 20); t *= 0xC2DC69A9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BonePoolLocal: bump allocator, reset per frame; never frees individual allocations.
class BonePoolLocal {
public:
    explicit BonePoolLocal(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~BonePoolLocal() { std::free(base_); }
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

inline uint32_t hashChunkMix(const void* data, size_t n, uint32_t seed = 0xCB15A759u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8ADD6FD5u; k = (k << 12) | (k >> 20); k *= 0xC48B3611u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x46DB04F2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8ADD6FD5u; t = (t << 12) | (t >> 20); t *= 0xC48B3611u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class AnchorMode : uint16_t {
    Closed = 0,
    Sensor = 1,
    Occluded = 2,
    Ducked = 12,
    Retired = 4,
    Shared = 5,
    Muted = 24,
    Ready = 14,
    Idle = 16,
    Draining = 36,
    Staged = 20,
    Acked = 11
};
inline const char* toString(AnchorMode v) {
    switch (v) {
        case AnchorMode::Closed: return "Closed";
        case AnchorMode::Sensor: return "Sensor";
        case AnchorMode::Occluded: return "Occluded";
        case AnchorMode::Ducked: return "Ducked";
        case AnchorMode::Retired: return "Retired";
        case AnchorMode::Shared: return "Shared";
        case AnchorMode::Muted: return "Muted";
        case AnchorMode::Ready: return "Ready";
        case AnchorMode::Idle: return "Idle";
        case AnchorMode::Draining: return "Draining";
        case AnchorMode::Staged: return "Staged";
        case AnchorMode::Acked: return "Acked";
    }
    return "?";
}

inline uint32_t hashBatchMix(const void* data, size_t n, uint32_t seed = 0x8B4BD587u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x24710473u; k = (k << 15) | (k >> 17); k *= 0x74A2A2F3u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x4B73C7A2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x24710473u; t = (t << 15) | (t >> 17); t *= 0x74A2A2F3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashIslandMixLinear(const void* data, size_t n, uint32_t seed = 0xACC6827Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA8D00023u; k = (k << 15) | (k >> 17); k *= 0xA91BD1BDu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x7FFADE53u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA8D00023u; t = (t << 15) | (t >> 17); t *= 0xA91BD1BDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SlotTableMt: reflected CRC table for polynomial 0xA4431F7D.
static const uint32_t kSlotTableMt[256] = {
    0x00000000u, 0x8BA84A1Au, 0x5FD6AACFu, 0xD47EE0D5u, 0xBFAD559Eu, 0x34051F84u,
    0xE07BFF51u, 0x6BD3B54Bu, 0x37DC95C7u, 0xBC74DFDDu, 0x680A3F08u, 0xE3A27512u,
    0x8871C059u, 0x03D98A43u, 0xD7A76A96u, 0x5C0F208Cu, 0x6FB92B8Eu, 0xE4116194u,
    0x306F8141u, 0xBBC7CB5Bu, 0xD0147E10u, 0x5BBC340Au, 0x8FC2D4DFu, 0x046A9EC5u,
    0x5865BE49u, 0xD3CDF453u, 0x07B31486u, 0x8C1B5E9Cu, 0xE7C8EBD7u, 0x6C60A1CDu,
    0xB81E4118u, 0x33B60B02u, 0xDF72571Cu, 0x54DA1D06u, 0x80A4FDD3u, 0x0B0CB7C9u,
    0x60DF0282u, 0xEB774898u, 0x3F09A84Du, 0xB4A1E257u, 0xE8AEC2DBu, 0x630688C1u,
    0xB7786814u, 0x3CD0220Eu, 0x57039745u, 0xDCABDD5Fu, 0x08D53D8Au, 0x837D7790u,
    0xB0CB7C92u, 0x3B633688u, 0xEF1DD65Du, 0x64B59C47u, 0x0F66290Cu, 0x84CE6316u,
    0x50B083C3u, 0xDB18C9D9u, 0x8717E955u, 0x0CBFA34Fu, 0xD8C1439Au, 0x53690980u,
    0x38BABCCBu, 0xB312F6D1u, 0x676C1604u, 0xECC45C1Eu, 0xF66290C3u, 0x7DCADAD9u,
    0xA9B43A0Cu, 0x221C7016u, 0x49CFC55Du, 0xC2678F47u, 0x16196F92u, 0x9DB12588u,
    0xC1BE0504u, 0x4A164F1Eu, 0x9E68AFCBu, 0x15C0E5D1u, 0x7E13509Au, 0xF5BB1A80u,
    0x21C5FA55u, 0xAA6DB04Fu, 0x99DBBB4Du, 0x1273F157u, 0xC60D1182u, 0x4DA55B98u,
    0x2676EED3u, 0xADDEA4C9u, 0x79A0441Cu, 0xF2080E06u, 0xAE072E8Au, 0x25AF6490u,
    0xF1D18445u, 0x7A79CE5Fu, 0x11AA7B14u, 0x9A02310Eu, 0x4E7CD1DBu, 0xC5D49BC1u,
    0x2910C7DFu, 0xA2B88DC5u, 0x76C66D10u, 0xFD6E270Au, 0x96BD9241u, 0x1D15D85Bu,
    0xC96B388Eu, 0x42C37294u, 0x1ECC5218u, 0x95641802u, 0x411AF8D7u, 0xCAB2B2CDu,
    0xA1610786u, 0x2AC94D9Cu, 0xFEB7AD49u, 0x751FE753u, 0x46A9EC51u, 0xCD01A64Bu,
    0x197F469Eu, 0x92D70C84u, 0xF904B9CFu, 0x72ACF3D5u, 0xA6D21300u, 0x2D7A591Au,
    0x71757996u, 0xFADD338Cu, 0x2EA3D359u, 0xA50B9943u, 0xCED82C08u, 0x45706612u,
    0x910E86C7u, 0x1AA6CCDDu, 0xA4431F7Du, 0x2FEB5567u, 0xFB95B5B2u, 0x703DFFA8u,
    0x1BEE4AE3u, 0x904600F9u, 0x4438E02Cu, 0xCF90AA36u, 0x939F8ABAu, 0x1837C0A0u,
    0xCC492075u, 0x47E16A6Fu, 0x2C32DF24u, 0xA79A953Eu, 0x73E475EBu, 0xF84C3FF1u,
    0xCBFA34F3u, 0x40527EE9u, 0x942C9E3Cu, 0x1F84D426u, 0x7457616Du, 0xFFFF2B77u,
    0x2B81CBA2u, 0xA02981B8u, 0xFC26A134u, 0x778EEB2Eu, 0xA3F00BFBu, 0x285841E1u,
    0x438BF4AAu, 0xC823BEB0u, 0x1C5D5E65u, 0x97F5147Fu, 0x7B314861u, 0xF099027Bu,
    0x24E7E2AEu, 0xAF4FA8B4u, 0xC49C1DFFu, 0x4F3457E5u, 0x9B4AB730u, 0x10E2FD2Au,
    0x4CEDDDA6u, 0xC74597BCu, 0x133B7769u, 0x98933D73u, 0xF3408838u, 0x78E8C222u,
    0xAC9622F7u, 0x273E68EDu, 0x148863EFu, 0x9F2029F5u, 0x4B5EC920u, 0xC0F6833Au,
    0xAB253671u, 0x208D7C6Bu, 0xF4F39CBEu, 0x7F5BD6A4u, 0x2354F628u, 0xA8FCBC32u,
    0x7C825CE7u, 0xF72A16FDu, 0x9CF9A3B6u, 0x1751E9ACu, 0xC32F0979u, 0x48874363u,
    0x52218FBEu, 0xD989C5A4u, 0x0DF72571u, 0x865F6F6Bu, 0xED8CDA20u, 0x6624903Au,
    0xB25A70EFu, 0x39F23AF5u, 0x65FD1A79u, 0xEE555063u, 0x3A2BB0B6u, 0xB183FAACu,
    0xDA504FE7u, 0x51F805FDu, 0x8586E528u, 0x0E2EAF32u, 0x3D98A430u, 0xB630EE2Au,
    0x624E0EFFu, 0xE9E644E5u, 0x8235F1AEu, 0x099DBBB4u, 0xDDE35B61u, 0x564B117Bu,
    0x0A4431F7u, 0x81EC7BEDu, 0x55929B38u, 0xDE3AD122u, 0xB5E96469u, 0x3E412E73u,
    0xEA3FCEA6u, 0x619784BCu, 0x8D53D8A2u, 0x06FB92B8u, 0xD285726Du, 0x592D3877u,
    0x32FE8D3Cu, 0xB956C726u, 0x6D2827F3u, 0xE6806DE9u, 0xBA8F4D65u, 0x3127077Fu,
    0xE559E7AAu, 0x6EF1ADB0u, 0x052218FBu, 0x8E8A52E1u, 0x5AF4B234u, 0xD15CF82Eu,
    0xE2EAF32Cu, 0x6942B936u, 0xBD3C59E3u, 0x369413F9u, 0x5D47A6B2u, 0xD6EFECA8u,
    0x02910C7Du, 0x89394667u, 0xD53666EBu, 0x5E9E2CF1u, 0x8AE0CC24u, 0x0148863Eu,
    0x6A9B3375u, 0xE133796Fu, 0x354D99BAu, 0xBEE5D3A0u,
};
inline uint32_t crcSlotTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSlotTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::core
