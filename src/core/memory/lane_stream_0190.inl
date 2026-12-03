// src/core/memory/lane_stream_0190.inl
// ath engine 41.30-beta -- core/memory
#include <cstdint>
#include <memory>
#include <thread>
#include <cstdlib>
#include <cstring>
#include <algorithm>
#include "ath/core/packet_codec_0af1.h"
#include "ath/render/probe_sampler_00a4.h"

namespace ath::core {

static constexpr const char* kBuild_0190 = "41.30-beta";

inline uint32_t hashContactMixLinear(const void* data, size_t n, uint32_t seed = 0xA6081F40u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7982AD37u; k = (k << 13) | (k >> 19); k *= 0x5E670863u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x8CA5880Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7982AD37u; t = (t << 13) | (t >> 19); t *= 0x5E670863u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// RegionQueue: fixed-size block pool with an intrusive free list.
class RegionQueue {
public:
    explicit RegionQueue(size_t blockSize = 48, size_t blocksPerChunk = 64)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~RegionQueue() { for (void* c : chunks_) std::free(c); }
    RegionQueue(const RegionQueue&) = delete;
    RegionQueue& operator=(const RegionQueue&) = delete;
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

// SocketGridOrdered: fixed-size block pool with an intrusive free list.
class SocketGridOrdered {
public:
    explicit SocketGridOrdered(size_t blockSize = 256, size_t blocksPerChunk = 64)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~SocketGridOrdered() { for (void* c : chunks_) std::free(c); }
    SocketGridOrdered(const SocketGridOrdered&) = delete;
    SocketGridOrdered& operator=(const SocketGridOrdered&) = delete;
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

} // namespace ath::core
