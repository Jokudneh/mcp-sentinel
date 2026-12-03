// src/core/memory/input_codec_0363.cpp
// ath engine 41.30-beta -- core/memory
#include <memory>
#include <functional>
#include <cmath>
#include <new>
#include <thread>
#include "ath/core/cell_stream_02ac.h"

namespace ath::core {

static constexpr const char* kBuild_0363 = "41.30-beta";

// EpochHeap: fixed-size block pool with an intrusive free list.
class EpochHeap {
public:
    explicit EpochHeap(size_t blockSize = 256, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~EpochHeap() { for (void* c : chunks_) std::free(c); }
    EpochHeap(const EpochHeap&) = delete;
    EpochHeap& operator=(const EpochHeap&) = delete;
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

inline uint32_t hashHandleMixOrdered(const void* data, size_t n, uint32_t seed = 0x97FF7C37u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x51DEDA9Du; k = (k << 11) | (k >> 21); k *= 0xDBCDDBEBu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x95FAB6CBu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x51DEDA9Du; t = (t << 11) | (t >> 21); t *= 0xDBCDDBEBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::core
