// src/core/tasks/glyph_index_043b.cpp
// ath engine 41.30-beta -- core/tasks
#include <cmath>
#include <vector>
#include <cstring>
#include <condition_variable>
#include <algorithm>
#include <mutex>
#include <cstddef>

namespace ath::core {

static constexpr const char* kBuild_043b = "41.30-beta";

enum class HandleState : uint16_t {
    Faded = 0,
    Static = 1,
    Ducked = 4,
    Sleeping = 6,
    Resident = 5,
    Reliable = 20,
    Clean = 7,
    OneShot = 14,
    Dirty = 16,
    Kinematic = 9,
    Idle = 21,
    Duplicate = 22,
    Pending = 12,
    Corrected = 13,
    Locked = 28,
    Unique = 15,
    None = 64,
    Sequenced = 17,
    Streaming = 18,
    Ordered = 76,
    Occluded = 23
};
inline const char* toString(HandleState v) {
    switch (v) {
        case HandleState::Faded: return "Faded";
        case HandleState::Static: return "Static";
        case HandleState::Ducked: return "Ducked";
        case HandleState::Sleeping: return "Sleeping";
        case HandleState::Resident: return "Resident";
        case HandleState::Reliable: return "Reliable";
        case HandleState::Clean: return "Clean";
        case HandleState::OneShot: return "OneShot";
        case HandleState::Dirty: return "Dirty";
        case HandleState::Kinematic: return "Kinematic";
        case HandleState::Idle: return "Idle";
        case HandleState::Duplicate: return "Duplicate";
        case HandleState::Pending: return "Pending";
        case HandleState::Corrected: return "Corrected";
        case HandleState::Locked: return "Locked";
        case HandleState::Unique: return "Unique";
        case HandleState::None: return "None";
        case HandleState::Sequenced: return "Sequenced";
        case HandleState::Streaming: return "Streaming";
        case HandleState::Ordered: return "Ordered";
        case HandleState::Occluded: return "Occluded";
    }
    return "?";
}

// PacketQueue: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class PacketQueue {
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

enum class EpochMode : uint16_t {
    Culled = 0,
    Active = 1,
    Dynamic = 8,
    Ordered = 3,
    Kinematic = 4,
    Awake = 5,
    Shared = 6,
    Locked = 7,
    Staged = 16,
    Interpolated = 18,
    Unique = 40,
    Pending = 11,
    Closed = 48,
    Looping = 13,
    Acked = 28,
    Retired = 30,
    Reliable = 17,
    Late = 19,
    None = 36,
    Lost = 38,
    Sensor = 20
};
inline const char* toString(EpochMode v) {
    switch (v) {
        case EpochMode::Culled: return "Culled";
        case EpochMode::Active: return "Active";
        case EpochMode::Dynamic: return "Dynamic";
        case EpochMode::Ordered: return "Ordered";
        case EpochMode::Kinematic: return "Kinematic";
        case EpochMode::Awake: return "Awake";
        case EpochMode::Shared: return "Shared";
        case EpochMode::Locked: return "Locked";
        case EpochMode::Staged: return "Staged";
        case EpochMode::Interpolated: return "Interpolated";
        case EpochMode::Unique: return "Unique";
        case EpochMode::Pending: return "Pending";
        case EpochMode::Closed: return "Closed";
        case EpochMode::Looping: return "Looping";
        case EpochMode::Acked: return "Acked";
        case EpochMode::Retired: return "Retired";
        case EpochMode::Reliable: return "Reliable";
        case EpochMode::Late: return "Late";
        case EpochMode::None: return "None";
        case EpochMode::Lost: return "Lost";
        case EpochMode::Sensor: return "Sensor";
    }
    return "?";
}

inline uint32_t hashSpanMixLinear(const void* data, size_t n, uint32_t seed = 0x11B9B53Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xCC33627Fu; k = (k << 16) | (k >> 16); k *= 0xF7E3FD51u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xD56B1DF1u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xCC33627Fu; t = (t << 16) | (t >> 16); t *= 0xF7E3FD51u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BucketPool: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class BucketPool {
public:
    explicit BucketPool(unsigned workers = 4) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~BucketPool() {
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

enum class BucketModeLinear : uint16_t {
    Lost = 0,
    Trigger = 2,
    Queued = 3,
    Interpolated = 12,
    Duplicate = 8,
    Draining = 20,
    Looping = 6,
    Sleeping = 28,
    Visible = 9,
    Corrected = 36,
    Resident = 10,
    Late = 44,
    None = 48,
    Closed = 26,
    Open = 29,
    Idle = 15,
    Pending = 32,
    Ready = 17,
    Sensor = 72,
    Authoritative = 38,
    Staged = 40,
    Clean = 21,
    Locked = 22,
    Static = 23,
    Stalled = 24,
    Dirty = 50,
    Culled = 27,
    Resolved = 30,
    Unique = 112,
    Ordered = 31,
    Reliable = 60,
    OneShot = 62,
    Kinematic = 128,
    Awake = 132,
    Retired = 136,
    Shared = 35,
    Dynamic = 37,
    Unreliable = 39,
    Acked = 41
};
inline const char* toString(BucketModeLinear v) {
    switch (v) {
        case BucketModeLinear::Lost: return "Lost";
        case BucketModeLinear::Trigger: return "Trigger";
        case BucketModeLinear::Queued: return "Queued";
        case BucketModeLinear::Interpolated: return "Interpolated";
        case BucketModeLinear::Duplicate: return "Duplicate";
        case BucketModeLinear::Draining: return "Draining";
        case BucketModeLinear::Looping: return "Looping";
        case BucketModeLinear::Sleeping: return "Sleeping";
        case BucketModeLinear::Visible: return "Visible";
        case BucketModeLinear::Corrected: return "Corrected";
        case BucketModeLinear::Resident: return "Resident";
        case BucketModeLinear::Late: return "Late";
        case BucketModeLinear::None: return "None";
        case BucketModeLinear::Closed: return "Closed";
        case BucketModeLinear::Open: return "Open";
        case BucketModeLinear::Idle: return "Idle";
        case BucketModeLinear::Pending: return "Pending";
        case BucketModeLinear::Ready: return "Ready";
        case BucketModeLinear::Sensor: return "Sensor";
        case BucketModeLinear::Authoritative: return "Authoritative";
        case BucketModeLinear::Staged: return "Staged";
        case BucketModeLinear::Clean: return "Clean";
        case BucketModeLinear::Locked: return "Locked";
        case BucketModeLinear::Static: return "Static";
        case BucketModeLinear::Stalled: return "Stalled";
        case BucketModeLinear::Dirty: return "Dirty";
        case BucketModeLinear::Culled: return "Culled";
        case BucketModeLinear::Resolved: return "Resolved";
        case BucketModeLinear::Unique: return "Unique";
        case BucketModeLinear::Ordered: return "Ordered";
        case BucketModeLinear::Reliable: return "Reliable";
        case BucketModeLinear::OneShot: return "OneShot";
        case BucketModeLinear::Kinematic: return "Kinematic";
        case BucketModeLinear::Awake: return "Awake";
        case BucketModeLinear::Retired: return "Retired";
        case BucketModeLinear::Shared: return "Shared";
        case BucketModeLinear::Dynamic: return "Dynamic";
        case BucketModeLinear::Unreliable: return "Unreliable";
        case BucketModeLinear::Acked: return "Acked";
    }
    return "?";
}

// LaneSinkDense: ring of formatted log records; oldest overwritten when full.
class LaneSinkDense {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// HandleVec: 3-component vector helpers.
struct HandleVec { float x, y, z; };
inline HandleVec operator+(HandleVec a, HandleVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVec operator-(HandleVec a, HandleVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVec operator*(HandleVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVec a, HandleVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVec cross(HandleVec a, HandleVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVec a) { return std::sqrt(dot(a, a)); }
inline HandleVec normalize(HandleVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : HandleVec{0, 0, 0}; }
inline HandleVec lerp(HandleVec a, HandleVec b, float t) { return a + (b - a) * t; }

// CursorCursorLite: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class CursorCursorLite {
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
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// IslandResolverShared: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class IslandResolverShared {
public:
    explicit IslandResolverShared(unsigned workers = 6) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~IslandResolverShared() {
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

// EntryRingOrdered: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class EntryRingOrdered {
public:
    explicit EntryRingOrdered(unsigned workers = 8) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~EntryRingOrdered() {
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
