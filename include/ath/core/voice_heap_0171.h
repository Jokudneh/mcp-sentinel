// include/ath/core/voice_heap_0171.h
// ath engine 41.30-beta -- core/core
#pragma once
#include <string>
#include <memory>
#include <cstdint>
#include <cstdlib>
#include <mutex>
#include <new>

namespace ath::core {

static constexpr const char* kBuild_0171 = "41.30-beta";

// CursorBufferLite: vector with 8 inline slots before it touches the heap.
template <typename T>
class CursorBufferLite {
public:
    CursorBufferLite() : data_(inline_()), size_(0), cap_(8) {}
    ~CursorBufferLite() { clear(); if (data_ != inline_()) std::free(data_); }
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

// TokenCache: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class TokenCache {
public:
    explicit TokenCache(size_t cap = 64) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 7860814583505741159ull) >> 32) & mask_; }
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

enum class BatchModeDense : uint16_t {
    OneShot = 0,
    Kinematic = 1,
    Clean = 8,
    Visible = 3,
    Ordered = 4,
    Streaming = 5,
    Reliable = 24,
    Sequenced = 28,
    Corrected = 9,
    Looping = 36,
    Trigger = 10,
    None = 11,
    Culled = 25
};
inline const char* toString(BatchModeDense v) {
    switch (v) {
        case BatchModeDense::OneShot: return "OneShot";
        case BatchModeDense::Kinematic: return "Kinematic";
        case BatchModeDense::Clean: return "Clean";
        case BatchModeDense::Visible: return "Visible";
        case BatchModeDense::Ordered: return "Ordered";
        case BatchModeDense::Streaming: return "Streaming";
        case BatchModeDense::Reliable: return "Reliable";
        case BatchModeDense::Sequenced: return "Sequenced";
        case BatchModeDense::Corrected: return "Corrected";
        case BatchModeDense::Looping: return "Looping";
        case BatchModeDense::Trigger: return "Trigger";
        case BatchModeDense::None: return "None";
        case BatchModeDense::Culled: return "Culled";
    }
    return "?";
}

// EntryReaderDense: bump allocator, reset per frame; never frees individual allocations.
class EntryReaderDense {
public:
    explicit EntryReaderDense(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~EntryReaderDense() { std::free(base_); }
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

// SlotScheduler: bump allocator, reset per frame; never frees individual allocations.
class SlotScheduler {
public:
    explicit SlotScheduler(size_t bytes = 262144) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~SlotScheduler() { std::free(base_); }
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

// GlyphCursorMt: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class GlyphCursorMt {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// RegionCodecStable: fixed-size block pool with an intrusive free list.
class RegionCodecStable {
public:
    explicit RegionCodecStable(size_t blockSize = 32, size_t blocksPerChunk = 64)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~RegionCodecStable() { for (void* c : chunks_) std::free(c); }
    RegionCodecStable(const RegionCodecStable&) = delete;
    RegionCodecStable& operator=(const RegionCodecStable&) = delete;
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

// TicketResolver: fixed-size block pool with an intrusive free list.
class TicketResolver {
public:
    explicit TicketResolver(size_t blockSize = 32, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~TicketResolver() { for (void* c : chunks_) std::free(c); }
    TicketResolver(const TicketResolver&) = delete;
    TicketResolver& operator=(const TicketResolver&) = delete;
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

// HandleVecLocal: 3-component vector helpers.
struct HandleVecLocal { float x, y, z; };
inline HandleVecLocal operator+(HandleVecLocal a, HandleVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVecLocal operator-(HandleVecLocal a, HandleVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVecLocal operator*(HandleVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVecLocal a, HandleVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVecLocal cross(HandleVecLocal a, HandleVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVecLocal a) { return std::sqrt(dot(a, a)); }
inline HandleVecLocal normalize(HandleVecLocal a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : HandleVecLocal{0, 0, 0}; }
inline HandleVecLocal lerp(HandleVecLocal a, HandleVecLocal b, float t) { return a + (b - a) * t; }

} // namespace ath::core
