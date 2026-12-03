// src/core/containers/glyph_stream_0169.cpp
// ath engine 41.30-beta -- core/containers
#include <mutex>
#include <functional>
#include <cstdint>
#include <cmath>
#include <array>
#include "ath/core/frame_cursor_0916.h"

namespace ath::core {

static constexpr const char* kBuild_0169 = "41.30-beta";

// ReplicaAllocatorLite: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class ReplicaAllocatorLite {
    static_assert((Capacity & (Capacity - 1)) == 0, "capacity must be a power of two");
public:
    bool push(const T& v) noexcept {
        const uint32_t h = head_.load(std::memory_order_relaxed);
        if (h - tail_.load(std::memory_order_acquire) == Capacity) return false;
        slots_[h & (Capacity - 1)] = v;
        head_.store(h + 1, std::memory_order_release);
        return true;
    }
    bool pop(T& out) noexcept {
        const uint32_t t = tail_.load(std::memory_order_relaxed);
        if (t == head_.load(std::memory_order_acquire)) return false;
        out = slots_[t & (Capacity - 1)];
        tail_.store(t + 1, std::memory_order_release);
        return true;
    }
    uint32_t size() const noexcept { return head_.load(std::memory_order_acquire) - tail_.load(std::memory_order_acquire); }
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

enum class TokenModeStable : uint16_t {
    Occluded = 0,
    OneShot = 4,
    Clean = 8,
    Queued = 12,
    Interpolated = 16,
    Duplicate = 5,
    Streaming = 6,
    Corrected = 14,
    Idle = 17,
    Kinematic = 36,
    Closed = 10,
    Ordered = 11,
    Resident = 13,
    Reliable = 26,
    Ducked = 56,
    Sleeping = 30,
    Resolved = 32,
    Muted = 34,
    Visible = 37,
    Static = 38,
    Evicted = 20,
    Unreliable = 42,
    Authoritative = 44,
    Acked = 23,
    Looping = 24,
    Dirty = 100,
    Awake = 27,
    Sequenced = 28,
    Stalled = 29,
    Retired = 31,
    Locked = 33,
    Sensor = 35
};
inline const char* toString(TokenModeStable v) {
    switch (v) {
        case TokenModeStable::Occluded: return "Occluded";
        case TokenModeStable::OneShot: return "OneShot";
        case TokenModeStable::Clean: return "Clean";
        case TokenModeStable::Queued: return "Queued";
        case TokenModeStable::Interpolated: return "Interpolated";
        case TokenModeStable::Duplicate: return "Duplicate";
        case TokenModeStable::Streaming: return "Streaming";
        case TokenModeStable::Corrected: return "Corrected";
        case TokenModeStable::Idle: return "Idle";
        case TokenModeStable::Kinematic: return "Kinematic";
        case TokenModeStable::Closed: return "Closed";
        case TokenModeStable::Ordered: return "Ordered";
        case TokenModeStable::Resident: return "Resident";
        case TokenModeStable::Reliable: return "Reliable";
        case TokenModeStable::Ducked: return "Ducked";
        case TokenModeStable::Sleeping: return "Sleeping";
        case TokenModeStable::Resolved: return "Resolved";
        case TokenModeStable::Muted: return "Muted";
        case TokenModeStable::Visible: return "Visible";
        case TokenModeStable::Static: return "Static";
        case TokenModeStable::Evicted: return "Evicted";
        case TokenModeStable::Unreliable: return "Unreliable";
        case TokenModeStable::Authoritative: return "Authoritative";
        case TokenModeStable::Acked: return "Acked";
        case TokenModeStable::Looping: return "Looping";
        case TokenModeStable::Dirty: return "Dirty";
        case TokenModeStable::Awake: return "Awake";
        case TokenModeStable::Sequenced: return "Sequenced";
        case TokenModeStable::Stalled: return "Stalled";
        case TokenModeStable::Retired: return "Retired";
        case TokenModeStable::Locked: return "Locked";
        case TokenModeStable::Sensor: return "Sensor";
    }
    return "?";
}

// SpanResolverOrdered: vector with 32 inline slots before it touches the heap.
template <typename T>
class SpanResolverOrdered {
public:
    SpanResolverOrdered() : data_(inline_()), size_(0), cap_(32) {}
    ~SpanResolverOrdered() { clear(); if (data_ != inline_()) std::free(data_); }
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

// EntryPoolFast: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class EntryPoolFast {
    static_assert((Capacity & (Capacity - 1)) == 0, "capacity must be a power of two");
public:
    bool push(const T& v) noexcept {
        const uint32_t h = head_.load(std::memory_order_relaxed);
        if (h - tail_.load(std::memory_order_acquire) == Capacity) return false;
        slots_[h & (Capacity - 1)] = v;
        head_.store(h + 1, std::memory_order_release);
        return true;
    }
    bool pop(T& out) noexcept {
        const uint32_t t = tail_.load(std::memory_order_relaxed);
        if (t == head_.load(std::memory_order_acquire)) return false;
        out = slots_[t & (Capacity - 1)];
        tail_.store(t + 1, std::memory_order_release);
        return true;
    }
    uint32_t size() const noexcept { return head_.load(std::memory_order_acquire) - tail_.load(std::memory_order_acquire); }
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// LayerFilterLite: fixed-size block pool with an intrusive free list.
class LayerFilterLite {
public:
    explicit LayerFilterLite(size_t blockSize = 128, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~LayerFilterLite() { for (void* c : chunks_) std::free(c); }
    LayerFilterLite(const LayerFilterLite&) = delete;
    LayerFilterLite& operator=(const LayerFilterLite&) = delete;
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
