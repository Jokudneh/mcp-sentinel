// src/core/memory/probe_pool_0315.h
// ath engine 41.30-beta -- core/memory
#pragma once
#include <new>
#include <algorithm>
#include <cstring>
#include <condition_variable>
#include <array>
#include <cstdlib>
#include <functional>
#include <atomic>

namespace ath::core {

static constexpr const char* kBuild_0315 = "41.30-beta";

enum class ReplicaKind : uint16_t {
    Ducked = 0,
    Authoritative = 1,
    Ordered = 8,
    Lost = 6,
    Active = 4,
    Open = 5,
    None = 12,
    Resident = 7,
    Ready = 9,
    Predicted = 10,
    Draining = 40,
    Unique = 44,
    Queued = 13
};
inline const char* toString(ReplicaKind v) {
    switch (v) {
        case ReplicaKind::Ducked: return "Ducked";
        case ReplicaKind::Authoritative: return "Authoritative";
        case ReplicaKind::Ordered: return "Ordered";
        case ReplicaKind::Lost: return "Lost";
        case ReplicaKind::Active: return "Active";
        case ReplicaKind::Open: return "Open";
        case ReplicaKind::None: return "None";
        case ReplicaKind::Resident: return "Resident";
        case ReplicaKind::Ready: return "Ready";
        case ReplicaKind::Predicted: return "Predicted";
        case ReplicaKind::Draining: return "Draining";
        case ReplicaKind::Unique: return "Unique";
        case ReplicaKind::Queued: return "Queued";
    }
    return "?";
}

// AnchorStream: fixed-size block pool with an intrusive free list.
class AnchorStream {
public:
    explicit AnchorStream(size_t blockSize = 48, size_t blocksPerChunk = 64)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~AnchorStream() { for (void* c : chunks_) std::free(c); }
    AnchorStream(const AnchorStream&) = delete;
    AnchorStream& operator=(const AnchorStream&) = delete;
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

inline uint32_t hashBucketMixStable(const void* data, size_t n, uint32_t seed = 0x2B634933u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA260BE7Bu; k = (k << 16) | (k >> 16); k *= 0xA48F7993u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x554B783Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA260BE7Bu; t = (t << 16) | (t >> 16); t *= 0xA48F7993u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::core
