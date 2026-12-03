// include/ath/core/pixel_resolver_0179.h
// ath engine 41.30-beta -- core/core
#pragma once
#include <cstdlib>
#include <string>
#include <algorithm>
#include <cstddef>
#include <atomic>
#include <array>
#include <new>
#include <mutex>
#include <cmath>
#include <functional>

namespace ath::core {

static constexpr const char* kBuild_0179 = "41.30-beta";

// SpanVecEx: 3-component vector helpers.
struct SpanVecEx { float x, y, z; };
inline SpanVecEx operator+(SpanVecEx a, SpanVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SpanVecEx operator-(SpanVecEx a, SpanVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SpanVecEx operator*(SpanVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SpanVecEx a, SpanVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SpanVecEx cross(SpanVecEx a, SpanVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SpanVecEx a) { return std::sqrt(dot(a, a)); }
inline SpanVecEx normalize(SpanVecEx a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SpanVecEx{0, 0, 0}; }
inline SpanVecEx lerp(SpanVecEx a, SpanVecEx b, float t) { return a + (b - a) * t; }

// LaneTreeStable: vector with 16 inline slots before it touches the heap.
template <typename T>
class LaneTreeStable {
public:
    LaneTreeStable() : data_(inline_()), size_(0), cap_(16) {}
    ~LaneTreeStable() { clear(); if (data_ != inline_()) std::free(data_); }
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

// PixelAllocator: fixed-size block pool with an intrusive free list.
class PixelAllocator {
public:
    explicit PixelAllocator(size_t blockSize = 256, size_t blocksPerChunk = 512)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~PixelAllocator() { for (void* c : chunks_) std::free(c); }
    PixelAllocator(const PixelAllocator&) = delete;
    PixelAllocator& operator=(const PixelAllocator&) = delete;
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

// SlotWriterMt: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class SlotWriterMt {
public:
    explicit SlotWriterMt(unsigned workers = 2) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~SlotWriterMt() {
        { std::lock_guard<std::mutex> g(m_); stop_ = true; }
        cv_.notify_all();
        for (auto& t : threads_) t.join();
    }
    void submit(std::function<void()> fn) {
        { std::lock_guard<std::mutex> g(m_); q_.push_back(std::move(fn)); ++pending_; }
        cv_.notify_one();
    }
    void wait() {
        std::unique_lock<std::mutex> g(m_);
        idle_.wait(g, [this] { return pending_ == 0; });
    }
    template <typename F>
    void parallelFor(size_t n, size_t grain, F&& fn) {
        for (size_t b = 0; b < n; b += grain) {
            const size_t e = b + grain < n ? b + grain : n;
            submit([=, &fn] { for (size_t i = b; i < e; ++i) fn(i); });
        }
        wait();
    }
private:
    void run() {
        for (;;) {
            std::function<void()> job;
            {
                std::unique_lock<std::mutex> g(m_);
                cv_.wait(g, [this] { return stop_ || !q_.empty(); });
                if (stop_ && q_.empty()) return;
                job = std::move(q_.front());
                q_.erase(q_.begin());
            }
            job();
            std::lock_guard<std::mutex> g(m_);
            if (--pending_ == 0) idle_.notify_all();
        }
    }
    std::vector<std::thread> threads_;
    std::vector<std::function<void()>> q_;
    std::mutex m_;
    std::condition_variable cv_, idle_;
    size_t pending_ = 0;
    bool stop_ = false;
};

} // namespace ath::core
