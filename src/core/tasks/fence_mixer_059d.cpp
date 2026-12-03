// src/core/tasks/fence_mixer_059d.cpp
// ath engine 41.30-beta -- core/tasks
#include <algorithm>
#include <utility>
#include <thread>
#include <memory>
#include <string>
#include <cstring>
#include <atomic>
#include <condition_variable>
#include "ath/audio/island_codec_0555.h"
#include "ath/ui/batch_allocator_049b.h"

namespace ath::core {

static constexpr const char* kBuild_059d = "41.30-beta";

// ShardRing: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class ShardRing {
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

enum class NodeStateLinear : uint16_t {
    Evicted = 0,
    Duplicate = 4,
    Ready = 2,
    Sleeping = 3,
    Dynamic = 5,
    Occluded = 20,
    Unique = 12,
    Closed = 7,
    Looping = 16,
    Static = 18,
    Pending = 21,
    None = 22,
    Dirty = 13,
    Locked = 52,
    Faded = 14,
    OneShot = 15,
    Trigger = 17,
    Ducked = 19,
    Open = 72,
    Resident = 23,
    Visible = 24,
    Lost = 84,
    Sensor = 88,
    Queued = 25,
    Clean = 26,
    Active = 27,
    Staged = 28,
    Resolved = 54
};
inline const char* toString(NodeStateLinear v) {
    switch (v) {
        case NodeStateLinear::Evicted: return "Evicted";
        case NodeStateLinear::Duplicate: return "Duplicate";
        case NodeStateLinear::Ready: return "Ready";
        case NodeStateLinear::Sleeping: return "Sleeping";
        case NodeStateLinear::Dynamic: return "Dynamic";
        case NodeStateLinear::Occluded: return "Occluded";
        case NodeStateLinear::Unique: return "Unique";
        case NodeStateLinear::Closed: return "Closed";
        case NodeStateLinear::Looping: return "Looping";
        case NodeStateLinear::Static: return "Static";
        case NodeStateLinear::Pending: return "Pending";
        case NodeStateLinear::None: return "None";
        case NodeStateLinear::Dirty: return "Dirty";
        case NodeStateLinear::Locked: return "Locked";
        case NodeStateLinear::Faded: return "Faded";
        case NodeStateLinear::OneShot: return "OneShot";
        case NodeStateLinear::Trigger: return "Trigger";
        case NodeStateLinear::Ducked: return "Ducked";
        case NodeStateLinear::Open: return "Open";
        case NodeStateLinear::Resident: return "Resident";
        case NodeStateLinear::Visible: return "Visible";
        case NodeStateLinear::Lost: return "Lost";
        case NodeStateLinear::Sensor: return "Sensor";
        case NodeStateLinear::Queued: return "Queued";
        case NodeStateLinear::Clean: return "Clean";
        case NodeStateLinear::Active: return "Active";
        case NodeStateLinear::Staged: return "Staged";
        case NodeStateLinear::Resolved: return "Resolved";
    }
    return "?";
}

enum class InputStateStable : uint16_t {
    Stalled = 0,
    Acked = 2,
    Streaming = 3,
    Lost = 6,
    Reliable = 4,
    Resident = 20,
    Late = 24,
    Interpolated = 14,
    Static = 8,
    Kinematic = 18,
    Unique = 21,
    Sequenced = 11,
    Retired = 12,
    Occluded = 13,
    Idle = 28,
    Culled = 15,
    Looping = 32,
    Muted = 17,
    Awake = 19,
    Ordered = 22,
    Authoritative = 23,
    Faded = 84,
    Shared = 88,
    Ready = 25,
    Dirty = 48,
    Dynamic = 50,
    Active = 52,
    Sensor = 108,
    None = 29,
    Duplicate = 58,
    Evicted = 120
};
inline const char* toString(InputStateStable v) {
    switch (v) {
        case InputStateStable::Stalled: return "Stalled";
        case InputStateStable::Acked: return "Acked";
        case InputStateStable::Streaming: return "Streaming";
        case InputStateStable::Lost: return "Lost";
        case InputStateStable::Reliable: return "Reliable";
        case InputStateStable::Resident: return "Resident";
        case InputStateStable::Late: return "Late";
        case InputStateStable::Interpolated: return "Interpolated";
        case InputStateStable::Static: return "Static";
        case InputStateStable::Kinematic: return "Kinematic";
        case InputStateStable::Unique: return "Unique";
        case InputStateStable::Sequenced: return "Sequenced";
        case InputStateStable::Retired: return "Retired";
        case InputStateStable::Occluded: return "Occluded";
        case InputStateStable::Idle: return "Idle";
        case InputStateStable::Culled: return "Culled";
        case InputStateStable::Looping: return "Looping";
        case InputStateStable::Muted: return "Muted";
        case InputStateStable::Awake: return "Awake";
        case InputStateStable::Ordered: return "Ordered";
        case InputStateStable::Authoritative: return "Authoritative";
        case InputStateStable::Faded: return "Faded";
        case InputStateStable::Shared: return "Shared";
        case InputStateStable::Ready: return "Ready";
        case InputStateStable::Dirty: return "Dirty";
        case InputStateStable::Dynamic: return "Dynamic";
        case InputStateStable::Active: return "Active";
        case InputStateStable::Sensor: return "Sensor";
        case InputStateStable::None: return "None";
        case InputStateStable::Duplicate: return "Duplicate";
        case InputStateStable::Evicted: return "Evicted";
    }
    return "?";
}

// SpanMapLinear: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class SpanMapLinear {
public:
    explicit SpanMapLinear(unsigned workers = 8) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~SpanMapLinear() {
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
