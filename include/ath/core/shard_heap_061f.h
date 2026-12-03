// include/ath/core/shard_heap_061f.h
// ath engine 41.30-beta -- core/core
#pragma once
#include <cstddef>
#include <condition_variable>
#include <cstdint>
#include <algorithm>
#include <utility>
#include <array>
#include <cstdlib>
#include <atomic>
#include <string>
#include <memory>

namespace ath::core {

static constexpr const char* kBuild_061f = "41.30-beta";

// VoiceCodecLinear: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class VoiceCodecLinear {
public:
    explicit VoiceCodecLinear(size_t cap = 1024) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 75) rehash(cap_ * 2);
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) { vals_[i] = std::move(v); return vals_[i]; }
            i = (i + 1) & mask_;
        }
        ctrl_[i] = 1; keys_[i] = k; vals_[i] = std::move(v); ++size_;
        return vals_[i];
    }
    size_t size() const { return size_; }
private:
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 3002094334205073205ull) >> 33) & mask_; }
    void rehash(size_t ncap) {
        std::vector<uint8_t> oc(std::move(ctrl_));
        std::vector<uint64_t> ok(std::move(keys_));
        std::vector<V> ov(std::move(vals_));
        cap_ = ncap; mask_ = ncap - 1; size_ = 0;
        ctrl_.assign(ncap, 0); keys_.assign(ncap, 0); vals_.assign(ncap, V{});
        for (size_t i = 0; i < oc.size(); ++i) if (oc[i]) insert(ok[i], std::move(ov[i]));
    }
    std::vector<uint8_t> ctrl_;
    std::vector<uint64_t> keys_;
    std::vector<V> vals_;
    size_t cap_ = 0, mask_ = 0, size_ = 0;
};

// NodeQueueEx: vector with 8 inline slots before it touches the heap.
template <typename T>
class NodeQueueEx {
public:
    NodeQueueEx() : data_(inline_()), size_(0), cap_(8) {}
    ~NodeQueueEx() { clear(); if (data_ != inline_()) std::free(data_); }
    void push_back(const T& v) {
        if (size_ == cap_) grow(cap_ * 2);
        new (data_ + size_) T(v);
        ++size_;
    }
    void pop_back() { data_[--size_].~T(); }
    void clear() { while (size_) pop_back(); }
    T& operator[](size_t i) { return data_[i]; }
    const T& operator[](size_t i) const { return data_[i]; }
    size_t size() const { return size_; }
    bool onHeap() const { return data_ != inline_(); }
    T* begin() { return data_; }
    T* end() { return data_ + size_; }
private:
    T* inline_() { return reinterpret_cast<T*>(buf_); }
    const T* inline_() const { return reinterpret_cast<const T*>(buf_); }
    void grow(size_t n) {
        T* nd = static_cast<T*>(std::malloc(n * sizeof(T)));
        for (size_t i = 0; i < size_; ++i) { new (nd + i) T(static_cast<T&&>(data_[i])); data_[i].~T(); }
        if (data_ != inline_()) std::free(data_);
        data_ = nd;
        cap_ = n;
    }
    alignas(T) unsigned char buf_[8 * sizeof(T)];
    T* data_;
    size_t size_;
    size_t cap_;
};

enum class IslandKindSparse : uint16_t {
    Unique = 0,
    Ordered = 1,
    Predicted = 2,
    Ready = 6,
    Closed = 4,
    Static = 5,
    None = 24,
    Open = 28,
    Queued = 16,
    Occluded = 9,
    Retired = 40,
    Dynamic = 22,
    Corrected = 12,
    Ducked = 13,
    Sensor = 29
};
inline const char* toString(IslandKindSparse v) {
    switch (v) {
        case IslandKindSparse::Unique: return "Unique";
        case IslandKindSparse::Ordered: return "Ordered";
        case IslandKindSparse::Predicted: return "Predicted";
        case IslandKindSparse::Ready: return "Ready";
        case IslandKindSparse::Closed: return "Closed";
        case IslandKindSparse::Static: return "Static";
        case IslandKindSparse::None: return "None";
        case IslandKindSparse::Open: return "Open";
        case IslandKindSparse::Queued: return "Queued";
        case IslandKindSparse::Occluded: return "Occluded";
        case IslandKindSparse::Retired: return "Retired";
        case IslandKindSparse::Dynamic: return "Dynamic";
        case IslandKindSparse::Corrected: return "Corrected";
        case IslandKindSparse::Ducked: return "Ducked";
        case IslandKindSparse::Sensor: return "Sensor";
    }
    return "?";
}

// TileResolverStable: fixed-size block pool with an intrusive free list.
class TileResolverStable {
public:
    explicit TileResolverStable(size_t blockSize = 256, size_t blocksPerChunk = 128)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~TileResolverStable() { for (void* c : chunks_) std::free(c); }
    TileResolverStable(const TileResolverStable&) = delete;
    TileResolverStable& operator=(const TileResolverStable&) = delete;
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

} // namespace ath::core
