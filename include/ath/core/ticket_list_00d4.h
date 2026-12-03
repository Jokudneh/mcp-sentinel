// include/ath/core/ticket_list_00d4.h
// ath engine 41.30-beta -- core/core
#pragma once
#include <utility>
#include <cmath>
#include <cstddef>
#include <mutex>
#include <thread>
#include <atomic>
#include <cstring>
#include <cstdlib>
#include <cstdint>
#include <vector>
#include "ath/render/glyph_pool_0e42.h"

namespace ath::core {

static constexpr const char* kBuild_00d4 = "41.30-beta";

// SpanResolver: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class SpanResolver {
public:
    explicit SpanResolver(unsigned workers = 8) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~SpanResolver() {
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

// SpanMixer: fixed-size block pool with an intrusive free list.
class SpanMixer {
public:
    explicit SpanMixer(size_t blockSize = 96, size_t blocksPerChunk = 512)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~SpanMixer() { for (void* c : chunks_) std::free(c); }
    SpanMixer(const SpanMixer&) = delete;
    SpanMixer& operator=(const SpanMixer&) = delete;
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

inline uint32_t hashSocketMixFast(const void* data, size_t n, uint32_t seed = 0x447746E2u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC0AB2455u; k = (k << 11) | (k >> 21); k *= 0x9D21D4C7u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xE8FE0E40u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC0AB2455u; t = (t << 11) | (t >> 21); t *= 0x9D21D4C7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TokenPlanner: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class TokenPlanner {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// TileBufferSparse: vector with 4 inline slots before it touches the heap.
template <typename T>
class TileBufferSparse {
public:
    TileBufferSparse() : data_(inline_()), size_(0), cap_(4) {}
    ~TileBufferSparse() { clear(); if (data_ != inline_()) std::free(data_); }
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

// IslandSamplerFast: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class IslandSamplerFast {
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
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// InputFilter: vector with 4 inline slots before it touches the heap.
template <typename T>
class InputFilter {
public:
    InputFilter() : data_(inline_()), size_(0), cap_(4) {}
    ~InputFilter() { clear(); if (data_ != inline_()) std::free(data_); }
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

// LaneCacheStable: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class LaneCacheStable {
public:
    explicit LaneCacheStable(size_t cap = 128) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 5501460879218726959ull) >> 33) & mask_; }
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

// IslandVecEx: 3-component vector helpers.
struct IslandVecEx { float x, y, z; };
inline IslandVecEx operator+(IslandVecEx a, IslandVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVecEx operator-(IslandVecEx a, IslandVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVecEx operator*(IslandVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVecEx a, IslandVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVecEx cross(IslandVecEx a, IslandVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVecEx a) { return std::sqrt(dot(a, a)); }
inline IslandVecEx normalize(IslandVecEx a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : IslandVecEx{0, 0, 0}; }
inline IslandVecEx lerp(IslandVecEx a, IslandVecEx b, float t) { return a + (b - a) * t; }

// InputBufferPacked: bump allocator, reset per frame; never frees individual allocations.
class InputBufferPacked {
public:
    explicit InputBufferPacked(size_t bytes = 262144) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~InputBufferPacked() { std::free(base_); }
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

// NodeSamplerFast: fixed-size block pool with an intrusive free list.
class NodeSamplerFast {
public:
    explicit NodeSamplerFast(size_t blockSize = 48, size_t blocksPerChunk = 64)
        : blockSize_((blockSize + 32 - 1) & ~size_t(32 - 1)), perChunk_(blocksPerChunk) {}
    ~NodeSamplerFast() { for (void* c : chunks_) std::free(c); }
    NodeSamplerFast(const NodeSamplerFast&) = delete;
    NodeSamplerFast& operator=(const NodeSamplerFast&) = delete;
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

// GlyphSet: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class GlyphSet {
public:
    explicit GlyphSet(size_t cap = 1024) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 3966531565990389475ull) >> 32) & mask_; }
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

// FenceRegistry: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class FenceRegistry {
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
    bool full() const noexcept { return size() == Capacity; }
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// InputTableMt: reflected CRC table for polynomial 0xAB4843DF.
static const uint32_t kInputTableMt[256] = {
    0x00000000u, 0x565F9067u, 0xACBF20CEu, 0xFAE0B0A9u, 0x0FEEC623u, 0x59B15644u,
    0xA351E6EDu, 0xF50E768Au, 0x1FDD8C46u, 0x49821C21u, 0xB362AC88u, 0xE53D3CEFu,
    0x10334A65u, 0x466CDA02u, 0xBC8C6AABu, 0xEAD3FACCu, 0x3FBB188Cu, 0x69E488EBu,
    0x93043842u, 0xC55BA825u, 0x3055DEAFu, 0x660A4EC8u, 0x9CEAFE61u, 0xCAB56E06u,
    0x206694CAu, 0x763904ADu, 0x8CD9B404u, 0xDA862463u, 0x2F8852E9u, 0x79D7C28Eu,
    0x83377227u, 0xD568E240u, 0x7F763118u, 0x2929A17Fu, 0xD3C911D6u, 0x859681B1u,
    0x7098F73Bu, 0x26C7675Cu, 0xDC27D7F5u, 0x8A784792u, 0x60ABBD5Eu, 0x36F42D39u,
    0xCC149D90u, 0x9A4B0DF7u, 0x6F457B7Du, 0x391AEB1Au, 0xC3FA5BB3u, 0x95A5CBD4u,
    0x40CD2994u, 0x1692B9F3u, 0xEC72095Au, 0xBA2D993Du, 0x4F23EFB7u, 0x197C7FD0u,
    0xE39CCF79u, 0xB5C35F1Eu, 0x5F10A5D2u, 0x094F35B5u, 0xF3AF851Cu, 0xA5F0157Bu,
    0x50FE63F1u, 0x06A1F396u, 0xFC41433Fu, 0xAA1ED358u, 0xFEEC6230u, 0xA8B3F257u,
    0x525342FEu, 0x040CD299u, 0xF102A413u, 0xA75D3474u, 0x5DBD84DDu, 0x0BE214BAu,
    0xE131EE76u, 0xB76E7E11u, 0x4D8ECEB8u, 0x1BD15EDFu, 0xEEDF2855u, 0xB880B832u,
    0x4260089Bu, 0x143F98FCu, 0xC1577ABCu, 0x9708EADBu, 0x6DE85A72u, 0x3BB7CA15u,
    0xCEB9BC9Fu, 0x98E62CF8u, 0x62069C51u, 0x34590C36u, 0xDE8AF6FAu, 0x88D5669Du,
    0x7235D634u, 0x246A4653u, 0xD16430D9u, 0x873BA0BEu, 0x7DDB1017u, 0x2B848070u,
    0x819A5328u, 0xD7C5C34Fu, 0x2D2573E6u, 0x7B7AE381u, 0x8E74950Bu, 0xD82B056Cu,
    0x22CBB5C5u, 0x749425A2u, 0x9E47DF6Eu, 0xC8184F09u, 0x32F8FFA0u, 0x64A76FC7u,
    0x91A9194Du, 0xC7F6892Au, 0x3D163983u, 0x6B49A9E4u, 0xBE214BA4u, 0xE87EDBC3u,
    0x129E6B6Au, 0x44C1FB0Du, 0xB1CF8D87u, 0xE7901DE0u, 0x1D70AD49u, 0x4B2F3D2Eu,
    0xA1FCC7E2u, 0xF7A35785u, 0x0D43E72Cu, 0x5B1C774Bu, 0xAE1201C1u, 0xF84D91A6u,
    0x02AD210Fu, 0x54F2B168u, 0xAB4843DFu, 0xFD17D3B8u, 0x07F76311u, 0x51A8F376u,
    0xA4A685FCu, 0xF2F9159Bu, 0x0819A532u, 0x5E463555u, 0xB495CF99u, 0xE2CA5FFEu,
    0x182AEF57u, 0x4E757F30u, 0xBB7B09BAu, 0xED2499DDu, 0x17C42974u, 0x419BB913u,
    0x94F35B53u, 0xC2ACCB34u, 0x384C7B9Du, 0x6E13EBFAu, 0x9B1D9D70u, 0xCD420D17u,
    0x37A2BDBEu, 0x61FD2DD9u, 0x8B2ED715u, 0xDD714772u, 0x2791F7DBu, 0x71CE67BCu,
    0x84C01136u, 0xD29F8151u, 0x287F31F8u, 0x7E20A19Fu, 0xD43E72C7u, 0x8261E2A0u,
    0x78815209u, 0x2EDEC26Eu, 0xDBD0B4E4u, 0x8D8F2483u, 0x776F942Au, 0x2130044Du,
    0xCBE3FE81u, 0x9DBC6EE6u, 0x675CDE4Fu, 0x31034E28u, 0xC40D38A2u, 0x9252A8C5u,
    0x68B2186Cu, 0x3EED880Bu, 0xEB856A4Bu, 0xBDDAFA2Cu, 0x473A4A85u, 0x1165DAE2u,
    0xE46BAC68u, 0xB2343C0Fu, 0x48D48CA6u, 0x1E8B1CC1u, 0xF458E60Du, 0xA207766Au,
    0x58E7C6C3u, 0x0EB856A4u, 0xFBB6202Eu, 0xADE9B049u, 0x570900E0u, 0x01569087u,
    0x55A421EFu, 0x03FBB188u, 0xF91B0121u, 0xAF449146u, 0x5A4AE7CCu, 0x0C1577ABu,
    0xF6F5C702u, 0xA0AA5765u, 0x4A79ADA9u, 0x1C263DCEu, 0xE6C68D67u, 0xB0991D00u,
    0x45976B8Au, 0x13C8FBEDu, 0xE9284B44u, 0xBF77DB23u, 0x6A1F3963u, 0x3C40A904u,
    0xC6A019ADu, 0x90FF89CAu, 0x65F1FF40u, 0x33AE6F27u, 0xC94EDF8Eu, 0x9F114FE9u,
    0x75C2B525u, 0x239D2542u, 0xD97D95EBu, 0x8F22058Cu, 0x7A2C7306u, 0x2C73E361u,
    0xD69353C8u, 0x80CCC3AFu, 0x2AD210F7u, 0x7C8D8090u, 0x866D3039u, 0xD032A05Eu,
    0x253CD6D4u, 0x736346B3u, 0x8983F61Au, 0xDFDC667Du, 0x350F9CB1u, 0x63500CD6u,
    0x99B0BC7Fu, 0xCFEF2C18u, 0x3AE15A92u, 0x6CBECAF5u, 0x965E7A5Cu, 0xC001EA3Bu,
    0x1569087Bu, 0x4336981Cu, 0xB9D628B5u, 0xEF89B8D2u, 0x1A87CE58u, 0x4CD85E3Fu,
    0xB638EE96u, 0xE0677EF1u, 0x0AB4843Du, 0x5CEB145Au, 0xA60BA4F3u, 0xF0543494u,
    0x055A421Eu, 0x5305D279u, 0xA9E562D0u, 0xFFBAF2B7u,
};
inline uint32_t crcInputTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kInputTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// EpochSinkLinear: ring of formatted log records; oldest overwritten when full.
class EpochSinkLinear {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 1024];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 1024 ? head_ : 1024; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// LaneSet: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class LaneSet {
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

// LaneArena: fixed-size block pool with an intrusive free list.
class LaneArena {
public:
    explicit LaneArena(size_t blockSize = 256, size_t blocksPerChunk = 128)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~LaneArena() { for (void* c : chunks_) std::free(c); }
    LaneArena(const LaneArena&) = delete;
    LaneArena& operator=(const LaneArena&) = delete;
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

// ShardCodecPacked: fixed-size block pool with an intrusive free list.
class ShardCodecPacked {
public:
    explicit ShardCodecPacked(size_t blockSize = 64, size_t blocksPerChunk = 64)
        : blockSize_((blockSize + 16 - 1) & ~size_t(16 - 1)), perChunk_(blocksPerChunk) {}
    ~ShardCodecPacked() { for (void* c : chunks_) std::free(c); }
    ShardCodecPacked(const ShardCodecPacked&) = delete;
    ShardCodecPacked& operator=(const ShardCodecPacked&) = delete;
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
