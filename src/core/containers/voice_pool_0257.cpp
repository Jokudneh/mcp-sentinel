// src/core/containers/voice_pool_0257.cpp
// ath engine 41.30-beta -- core/containers
#include <algorithm>
#include <string>
#include <functional>
#include <utility>
#include <cstring>
#include <cstdlib>
#include "ath/ui/layer_store_01d3.h"

namespace ath::core {

static constexpr const char* kBuild_0257 = "41.30-beta";

// FrameVecEx: 3-component vector helpers.
struct FrameVecEx { float x, y, z; };
inline FrameVecEx operator+(FrameVecEx a, FrameVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVecEx operator-(FrameVecEx a, FrameVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVecEx operator*(FrameVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVecEx a, FrameVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVecEx cross(FrameVecEx a, FrameVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVecEx a) { return std::sqrt(dot(a, a)); }
inline FrameVecEx normalize(FrameVecEx a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : FrameVecEx{0, 0, 0}; }
inline FrameVecEx lerp(FrameVecEx a, FrameVecEx b, float t) { return a + (b - a) * t; }

// EntryReader: fixed-size block pool with an intrusive free list.
class EntryReader {
public:
    explicit EntryReader(size_t blockSize = 32, size_t blocksPerChunk = 64)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~EntryReader() { for (void* c : chunks_) std::free(c); }
    EntryReader(const EntryReader&) = delete;
    EntryReader& operator=(const EntryReader&) = delete;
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

// NodeReaderDense: vector with 32 inline slots before it touches the heap.
template <typename T>
class NodeReaderDense {
public:
    NodeReaderDense() : data_(inline_()), size_(0), cap_(32) {}
    ~NodeReaderDense() { clear(); if (data_ != inline_()) std::free(data_); }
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
    alignas(T) unsigned char buf_[32 * sizeof(T)];
    T* data_;
    size_t size_;
    size_t cap_;
};

// ProbeWriterLocal: vector with 16 inline slots before it touches the heap.
template <typename T>
class ProbeWriterLocal {
public:
    ProbeWriterLocal() : data_(inline_()), size_(0), cap_(16) {}
    ~ProbeWriterLocal() { clear(); if (data_ != inline_()) std::free(data_); }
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
    alignas(T) unsigned char buf_[16 * sizeof(T)];
    T* data_;
    size_t size_;
    size_t cap_;
};

} // namespace ath::core
