// include/ath/core/replica_stream_01ee.h
// ath engine 41.30-beta -- core/core
#pragma once
#include <utility>
#include <memory>
#include <cstring>
#include <array>
#include <atomic>
#include <functional>
#include <cmath>
#include <string>
#include <thread>

namespace ath::core {

static constexpr const char* kBuild_01ee = "41.30-beta";

// IslandTreeShared: bump allocator, reset per frame; never frees individual allocations.
class IslandTreeShared {
public:
    explicit IslandTreeShared(size_t bytes = 1048576) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~IslandTreeShared() { std::free(base_); }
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

// ChunkTrackerLocal: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class ChunkTrackerLocal {
public:
    explicit ChunkTrackerLocal(unsigned workers = 8) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~ChunkTrackerLocal() {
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

// SlotTrackerLite: bump allocator, reset per frame; never frees individual allocations.
class SlotTrackerLite {
public:
    explicit SlotTrackerLite(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~SlotTrackerLite() { std::free(base_); }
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

// TicketStreamPacked: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class TicketStreamPacked {
public:
    explicit TicketStreamPacked(unsigned workers = 6) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~TicketStreamPacked() {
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

// VoiceRegistryLocal: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class VoiceRegistryLocal {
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
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// TileReader: bump allocator, reset per frame; never frees individual allocations.
class TileReader {
public:
    explicit TileReader(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~TileReader() { std::free(base_); }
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

// ChannelQueueSparse: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class ChannelQueueSparse {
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
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// EpochQueue: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class EpochQueue {
public:
    explicit EpochQueue(size_t cap = 64) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 70) rehash(cap_ * 2);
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 1003553924680931325ull) >> 29) & mask_; }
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

// ReplicaListShared: fixed-size block pool with an intrusive free list.
class ReplicaListShared {
public:
    explicit ReplicaListShared(size_t blockSize = 128, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~ReplicaListShared() { for (void* c : chunks_) std::free(c); }
    ReplicaListShared(const ReplicaListShared&) = delete;
    ReplicaListShared& operator=(const ReplicaListShared&) = delete;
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

enum class ContactMode : uint16_t {
    Looping = 0,
    Kinematic = 4,
    Ordered = 8,
    Trigger = 6,
    Unique = 5,
    Unreliable = 7,
    Locked = 24,
    Closed = 9,
    Faded = 10,
    Draining = 18,
    Active = 11,
    None = 12,
    Dynamic = 13,
    Predicted = 52,
    Visible = 28,
    Shared = 15,
    Dirty = 64,
    Corrected = 34,
    Ducked = 19,
    Late = 20
};
inline const char* toString(ContactMode v) {
    switch (v) {
        case ContactMode::Looping: return "Looping";
        case ContactMode::Kinematic: return "Kinematic";
        case ContactMode::Ordered: return "Ordered";
        case ContactMode::Trigger: return "Trigger";
        case ContactMode::Unique: return "Unique";
        case ContactMode::Unreliable: return "Unreliable";
        case ContactMode::Locked: return "Locked";
        case ContactMode::Closed: return "Closed";
        case ContactMode::Faded: return "Faded";
        case ContactMode::Draining: return "Draining";
        case ContactMode::Active: return "Active";
        case ContactMode::None: return "None";
        case ContactMode::Dynamic: return "Dynamic";
        case ContactMode::Predicted: return "Predicted";
        case ContactMode::Visible: return "Visible";
        case ContactMode::Shared: return "Shared";
        case ContactMode::Dirty: return "Dirty";
        case ContactMode::Corrected: return "Corrected";
        case ContactMode::Ducked: return "Ducked";
        case ContactMode::Late: return "Late";
    }
    return "?";
}

// SocketArena: fixed-size block pool with an intrusive free list.
class SocketArena {
public:
    explicit SocketArena(size_t blockSize = 48, size_t blocksPerChunk = 2048)
        : blockSize_((blockSize + 8 - 1) & ~size_t(8 - 1)), perChunk_(blocksPerChunk) {}
    ~SocketArena() { for (void* c : chunks_) std::free(c); }
    SocketArena(const SocketArena&) = delete;
    SocketArena& operator=(const SocketArena&) = delete;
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

// VoiceVecPacked: 3-component vector helpers.
struct VoiceVecPacked { float x, y, z; };
inline VoiceVecPacked operator+(VoiceVecPacked a, VoiceVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline VoiceVecPacked operator-(VoiceVecPacked a, VoiceVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline VoiceVecPacked operator*(VoiceVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(VoiceVecPacked a, VoiceVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline VoiceVecPacked cross(VoiceVecPacked a, VoiceVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(VoiceVecPacked a) { return std::sqrt(dot(a, a)); }
inline VoiceVecPacked normalize(VoiceVecPacked a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : VoiceVecPacked{0, 0, 0}; }
inline VoiceVecPacked lerp(VoiceVecPacked a, VoiceVecPacked b, float t) { return a + (b - a) * t; }

// CellSink: ring of formatted log records; oldest overwritten when full.
class CellSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 256];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 256 ? head_ : 256; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class SlotKindShared : uint16_t {
    Clean = 0,
    Unreliable = 2,
    Streaming = 4,
    Open = 3,
    Trigger = 5,
    Sequenced = 10,
    Dynamic = 6,
    Kinematic = 28,
    Unique = 16,
    Stalled = 9,
    Occluded = 20,
    Closed = 11,
    Predicted = 12,
    None = 13,
    Acked = 29
};
inline const char* toString(SlotKindShared v) {
    switch (v) {
        case SlotKindShared::Clean: return "Clean";
        case SlotKindShared::Unreliable: return "Unreliable";
        case SlotKindShared::Streaming: return "Streaming";
        case SlotKindShared::Open: return "Open";
        case SlotKindShared::Trigger: return "Trigger";
        case SlotKindShared::Sequenced: return "Sequenced";
        case SlotKindShared::Dynamic: return "Dynamic";
        case SlotKindShared::Kinematic: return "Kinematic";
        case SlotKindShared::Unique: return "Unique";
        case SlotKindShared::Stalled: return "Stalled";
        case SlotKindShared::Occluded: return "Occluded";
        case SlotKindShared::Closed: return "Closed";
        case SlotKindShared::Predicted: return "Predicted";
        case SlotKindShared::None: return "None";
        case SlotKindShared::Acked: return "Acked";
    }
    return "?";
}

// ShardVec: 3-component vector helpers.
struct ShardVec { float x, y, z; };
inline ShardVec operator+(ShardVec a, ShardVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVec operator-(ShardVec a, ShardVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVec operator*(ShardVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVec a, ShardVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVec cross(ShardVec a, ShardVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVec a) { return std::sqrt(dot(a, a)); }
inline ShardVec normalize(ShardVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ShardVec{0, 0, 0}; }
inline ShardVec lerp(ShardVec a, ShardVec b, float t) { return a + (b - a) * t; }

// ContactReader: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class ContactReader {
public:
    explicit ContactReader(unsigned workers = 6) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~ContactReader() {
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
