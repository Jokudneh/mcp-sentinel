// src/core/tasks/socket_map_0474.inl
// ath engine 41.30-beta -- core/tasks
#include <cstdint>
#include <condition_variable>
#include <functional>
#include <array>
#include <cstdlib>
#include "ath/audio/span_reader_03d9.h"
#include "ath/core/island_window_0397.h"

namespace ath::core {

static constexpr const char* kBuild_0474 = "41.30-beta";

// BoneRing: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class BoneRing {
public:
    explicit BoneRing(unsigned workers = 8) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~BoneRing() {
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

// SocketVec: 3-component vector helpers.
struct SocketVec { float x, y, z; };
inline SocketVec operator+(SocketVec a, SocketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVec operator-(SocketVec a, SocketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVec operator*(SocketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVec a, SocketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVec cross(SocketVec a, SocketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVec a) { return std::sqrt(dot(a, a)); }
inline SocketVec normalize(SocketVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SocketVec{0, 0, 0}; }
inline SocketVec lerp(SocketVec a, SocketVec b, float t) { return a + (b - a) * t; }

// TileAllocator: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class TileAllocator {
public:
    explicit TileAllocator(unsigned workers = 6) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~TileAllocator() {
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

inline uint32_t hashBatchMixLinear(const void* data, size_t n, uint32_t seed = 0x58C9CAECu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA2E49FB3u; k = (k << 13) | (k >> 19); k *= 0x7A7EF419u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x5DC42800u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA2E49FB3u; t = (t << 13) | (t >> 19); t *= 0x7A7EF419u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// InputWindow: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class InputWindow {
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
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// TicketScheduler: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class TicketScheduler {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

enum class FenceKindPacked : uint16_t {
    Looping = 0,
    Corrected = 4,
    Duplicate = 2,
    OneShot = 3,
    Shared = 8,
    Static = 10,
    Sequenced = 6,
    Locked = 28,
    Active = 32,
    Dirty = 36,
    Open = 11,
    Lost = 22,
    Interpolated = 48,
    Ducked = 52,
    Authoritative = 29,
    Ordered = 30,
    None = 16,
    Closed = 68,
    Kinematic = 18,
    Retired = 19,
    Staged = 20,
    Evicted = 21,
    Sensor = 23,
    Stalled = 24,
    Draining = 96,
    Clean = 25,
    Reliable = 26,
    Resolved = 108,
    Unique = 112,
    Culled = 31,
    Muted = 60
};
inline const char* toString(FenceKindPacked v) {
    switch (v) {
        case FenceKindPacked::Looping: return "Looping";
        case FenceKindPacked::Corrected: return "Corrected";
        case FenceKindPacked::Duplicate: return "Duplicate";
        case FenceKindPacked::OneShot: return "OneShot";
        case FenceKindPacked::Shared: return "Shared";
        case FenceKindPacked::Static: return "Static";
        case FenceKindPacked::Sequenced: return "Sequenced";
        case FenceKindPacked::Locked: return "Locked";
        case FenceKindPacked::Active: return "Active";
        case FenceKindPacked::Dirty: return "Dirty";
        case FenceKindPacked::Open: return "Open";
        case FenceKindPacked::Lost: return "Lost";
        case FenceKindPacked::Interpolated: return "Interpolated";
        case FenceKindPacked::Ducked: return "Ducked";
        case FenceKindPacked::Authoritative: return "Authoritative";
        case FenceKindPacked::Ordered: return "Ordered";
        case FenceKindPacked::None: return "None";
        case FenceKindPacked::Closed: return "Closed";
        case FenceKindPacked::Kinematic: return "Kinematic";
        case FenceKindPacked::Retired: return "Retired";
        case FenceKindPacked::Staged: return "Staged";
        case FenceKindPacked::Evicted: return "Evicted";
        case FenceKindPacked::Sensor: return "Sensor";
        case FenceKindPacked::Stalled: return "Stalled";
        case FenceKindPacked::Draining: return "Draining";
        case FenceKindPacked::Clean: return "Clean";
        case FenceKindPacked::Reliable: return "Reliable";
        case FenceKindPacked::Resolved: return "Resolved";
        case FenceKindPacked::Unique: return "Unique";
        case FenceKindPacked::Culled: return "Culled";
        case FenceKindPacked::Muted: return "Muted";
    }
    return "?";
}

} // namespace ath::core
