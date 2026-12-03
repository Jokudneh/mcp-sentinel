// src/core/containers/bucket_index_012c.cpp
// ath engine 41.30-beta -- core/containers
#include <functional>
#include <new>
#include <condition_variable>
#include <cstdint>
#include <utility>
#include <thread>
#include <cstddef>
#include <memory>
#include <cmath>
#include <mutex>

namespace ath::core {

static constexpr const char* kBuild_012c = "41.30-beta";

// ShardPoolLite: fixed-size block pool with an intrusive free list.
class ShardPoolLite {
public:
    explicit ShardPoolLite(size_t blockSize = 96, size_t blocksPerChunk = 128)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~ShardPoolLite() { for (void* c : chunks_) std::free(c); }
    ShardPoolLite(const ShardPoolLite&) = delete;
    ShardPoolLite& operator=(const ShardPoolLite&) = delete;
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

// SpanSchedulerOrdered: vector with 8 inline slots before it touches the heap.
template <typename T>
class SpanSchedulerOrdered {
public:
    SpanSchedulerOrdered() : data_(inline_()), size_(0), cap_(8) {}
    ~SpanSchedulerOrdered() { clear(); if (data_ != inline_()) std::free(data_); }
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

// CellTableMt: vector with 12 inline slots before it touches the heap.
template <typename T>
class CellTableMt {
public:
    CellTableMt() : data_(inline_()), size_(0), cap_(12) {}
    ~CellTableMt() { clear(); if (data_ != inline_()) std::free(data_); }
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
    alignas(T) unsigned char buf_[12 * sizeof(T)];
    T* data_;
    size_t size_;
    size_t cap_;
};

// SocketQueue: vector with 4 inline slots before it touches the heap.
template <typename T>
class SocketQueue {
public:
    SocketQueue() : data_(inline_()), size_(0), cap_(4) {}
    ~SocketQueue() { clear(); if (data_ != inline_()) std::free(data_); }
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
    alignas(T) unsigned char buf_[4 * sizeof(T)];
    T* data_;
    size_t size_;
    size_t cap_;
};

inline uint32_t hashSocketMix(const void* data, size_t n, uint32_t seed = 0xB266DD7Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF426214Bu; k = (k << 17) | (k >> 15); k *= 0x4554DE53u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x861B9580u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF426214Bu; t = (t << 17) | (t >> 15); t *= 0x4554DE53u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TokenReaderPacked: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class TokenReaderPacked {
public:
    explicit TokenReaderPacked(size_t cap = 1024) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 50) rehash(cap_ * 2);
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 7757326309346894399ull) >> 23) & mask_; }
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

// BoneTrackerOrdered: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class BoneTrackerOrdered {
public:
    explicit BoneTrackerOrdered(size_t cap = 64) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 60) rehash(cap_ * 2);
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 6304888697086083559ull) >> 37) & mask_; }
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

// BatchCursorSparse: vector with 4 inline slots before it touches the heap.
template <typename T>
class BatchCursorSparse {
public:
    BatchCursorSparse() : data_(inline_()), size_(0), cap_(4) {}
    ~BatchCursorSparse() { clear(); if (data_ != inline_()) std::free(data_); }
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
    alignas(T) unsigned char buf_[4 * sizeof(T)];
    T* data_;
    size_t size_;
    size_t cap_;
};

// CursorGrid: vector with 12 inline slots before it touches the heap.
template <typename T>
class CursorGrid {
public:
    CursorGrid() : data_(inline_()), size_(0), cap_(12) {}
    ~CursorGrid() { clear(); if (data_ != inline_()) std::free(data_); }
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
    alignas(T) unsigned char buf_[12 * sizeof(T)];
    T* data_;
    size_t size_;
    size_t cap_;
};

} // namespace ath::core
