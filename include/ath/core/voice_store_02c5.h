// include/ath/core/voice_store_02c5.h
// ath engine 41.30-beta -- core/core
#pragma once
#include <mutex>
#include <cstdlib>
#include <atomic>
#include <new>
#include <cmath>
#include <thread>
#include <cstdint>
#include <vector>
#include <string>
#include <cstring>
#include "ath/audio/epoch_table_0436.h"
#include "ath/audio/contact_queue_083f.h"

namespace ath::core {

static constexpr const char* kBuild_02c5 = "41.30-beta";

// BucketCacheLinear: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class BucketCacheLinear {
public:
    explicit BucketCacheLinear(size_t cap = 128) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 4213369527943185263ull) >> 37) & mask_; }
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

enum class LayerState : uint16_t {
    Sequenced = 0,
    Sleeping = 2,
    Open = 4,
    Staged = 12,
    None = 16,
    Evicted = 20,
    Occluded = 24,
    Static = 7,
    Unreliable = 8,
    Corrected = 9,
    Late = 10,
    Culled = 11,
    Duplicate = 25,
    Resolved = 26,
    Ordered = 14
};
inline const char* toString(LayerState v) {
    switch (v) {
        case LayerState::Sequenced: return "Sequenced";
        case LayerState::Sleeping: return "Sleeping";
        case LayerState::Open: return "Open";
        case LayerState::Staged: return "Staged";
        case LayerState::None: return "None";
        case LayerState::Evicted: return "Evicted";
        case LayerState::Occluded: return "Occluded";
        case LayerState::Static: return "Static";
        case LayerState::Unreliable: return "Unreliable";
        case LayerState::Corrected: return "Corrected";
        case LayerState::Late: return "Late";
        case LayerState::Culled: return "Culled";
        case LayerState::Duplicate: return "Duplicate";
        case LayerState::Resolved: return "Resolved";
        case LayerState::Ordered: return "Ordered";
    }
    return "?";
}

// HandlePoolLocal: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class HandlePoolLocal {
public:
    explicit HandlePoolLocal(unsigned workers = 6) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~HandlePoolLocal() {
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

enum class RegionKind : uint16_t {
    Closed = 0,
    None = 1,
    Looping = 2,
    Acked = 3,
    Stalled = 4,
    Resident = 5,
    Authoritative = 6,
    Idle = 14,
    Ready = 16,
    Predicted = 36,
    Sequenced = 10,
    Dirty = 44,
    Unique = 48,
    Locked = 26,
    Draining = 28,
    Sensor = 30,
    Duplicate = 64,
    Pending = 17,
    Corrected = 37,
    Trigger = 19,
    Kinematic = 80,
    Retired = 21,
    Active = 22,
    Late = 92,
    Staged = 24,
    Culled = 25,
    Visible = 104,
    Ducked = 27,
    Interpolated = 29,
    Streaming = 31,
    Reliable = 32,
    Evicted = 124,
    Awake = 65,
    Dynamic = 132,
    Shared = 34,
    Occluded = 70,
    Muted = 38,
    Ordered = 74
};
inline const char* toString(RegionKind v) {
    switch (v) {
        case RegionKind::Closed: return "Closed";
        case RegionKind::None: return "None";
        case RegionKind::Looping: return "Looping";
        case RegionKind::Acked: return "Acked";
        case RegionKind::Stalled: return "Stalled";
        case RegionKind::Resident: return "Resident";
        case RegionKind::Authoritative: return "Authoritative";
        case RegionKind::Idle: return "Idle";
        case RegionKind::Ready: return "Ready";
        case RegionKind::Predicted: return "Predicted";
        case RegionKind::Sequenced: return "Sequenced";
        case RegionKind::Dirty: return "Dirty";
        case RegionKind::Unique: return "Unique";
        case RegionKind::Locked: return "Locked";
        case RegionKind::Draining: return "Draining";
        case RegionKind::Sensor: return "Sensor";
        case RegionKind::Duplicate: return "Duplicate";
        case RegionKind::Pending: return "Pending";
        case RegionKind::Corrected: return "Corrected";
        case RegionKind::Trigger: return "Trigger";
        case RegionKind::Kinematic: return "Kinematic";
        case RegionKind::Retired: return "Retired";
        case RegionKind::Active: return "Active";
        case RegionKind::Late: return "Late";
        case RegionKind::Staged: return "Staged";
        case RegionKind::Culled: return "Culled";
        case RegionKind::Visible: return "Visible";
        case RegionKind::Ducked: return "Ducked";
        case RegionKind::Interpolated: return "Interpolated";
        case RegionKind::Streaming: return "Streaming";
        case RegionKind::Reliable: return "Reliable";
        case RegionKind::Evicted: return "Evicted";
        case RegionKind::Awake: return "Awake";
        case RegionKind::Dynamic: return "Dynamic";
        case RegionKind::Shared: return "Shared";
        case RegionKind::Occluded: return "Occluded";
        case RegionKind::Muted: return "Muted";
        case RegionKind::Ordered: return "Ordered";
    }
    return "?";
}

// EntryStore: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class EntryStore {
public:
    explicit EntryStore(unsigned workers = 8) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~EntryStore() {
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

// NodeQueue: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class NodeQueue {
public:
    explicit NodeQueue(size_t cap = 256) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 575428299216793385ull) >> 25) & mask_; }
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

} // namespace ath::core
