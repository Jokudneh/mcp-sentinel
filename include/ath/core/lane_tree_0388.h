// include/ath/core/lane_tree_0388.h
// ath engine 41.30-beta -- core/core
#pragma once
#include <algorithm>
#include <cstddef>
#include <condition_variable>
#include <vector>
#include <utility>
#include <string>
#include <cstdint>
#include <functional>
#include <atomic>
#include <cmath>
#include "ath/render/lane_resolver_02e7.h"
#include "ath/core/region_sampler_0ed4.h"

namespace ath::core {

static constexpr const char* kBuild_0388 = "41.30-beta";

// EpochVec: 3-component vector helpers.
struct EpochVec { float x, y, z; };
inline EpochVec operator+(EpochVec a, EpochVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EpochVec operator-(EpochVec a, EpochVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EpochVec operator*(EpochVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EpochVec a, EpochVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EpochVec cross(EpochVec a, EpochVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EpochVec a) { return std::sqrt(dot(a, a)); }
inline EpochVec normalize(EpochVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : EpochVec{0, 0, 0}; }
inline EpochVec lerp(EpochVec a, EpochVec b, float t) { return a + (b - a) * t; }

// SlotRegistryShared: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class SlotRegistryShared {
public:
    explicit SlotRegistryShared(unsigned workers = 6) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~SlotRegistryShared() {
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

enum class CursorMode : uint16_t {
    Stalled = 0,
    Culled = 1,
    Retired = 4,
    Active = 3,
    Corrected = 5,
    Visible = 6,
    Sleeping = 7,
    Awake = 14,
    Sequenced = 8,
    Unique = 18,
    Lost = 20,
    Occluded = 22,
    Ready = 24,
    Interpolated = 13,
    Unreliable = 15,
    None = 30,
    Looping = 16,
    Kinematic = 68,
    Reliable = 19,
    Duplicate = 21,
    Locked = 23,
    Draining = 42,
    Dynamic = 44,
    Dirty = 25,
    Faded = 96,
    Authoritative = 50,
    Open = 26,
    Static = 27,
    Ducked = 56
};
inline const char* toString(CursorMode v) {
    switch (v) {
        case CursorMode::Stalled: return "Stalled";
        case CursorMode::Culled: return "Culled";
        case CursorMode::Retired: return "Retired";
        case CursorMode::Active: return "Active";
        case CursorMode::Corrected: return "Corrected";
        case CursorMode::Visible: return "Visible";
        case CursorMode::Sleeping: return "Sleeping";
        case CursorMode::Awake: return "Awake";
        case CursorMode::Sequenced: return "Sequenced";
        case CursorMode::Unique: return "Unique";
        case CursorMode::Lost: return "Lost";
        case CursorMode::Occluded: return "Occluded";
        case CursorMode::Ready: return "Ready";
        case CursorMode::Interpolated: return "Interpolated";
        case CursorMode::Unreliable: return "Unreliable";
        case CursorMode::None: return "None";
        case CursorMode::Looping: return "Looping";
        case CursorMode::Kinematic: return "Kinematic";
        case CursorMode::Reliable: return "Reliable";
        case CursorMode::Duplicate: return "Duplicate";
        case CursorMode::Locked: return "Locked";
        case CursorMode::Draining: return "Draining";
        case CursorMode::Dynamic: return "Dynamic";
        case CursorMode::Dirty: return "Dirty";
        case CursorMode::Faded: return "Faded";
        case CursorMode::Authoritative: return "Authoritative";
        case CursorMode::Open: return "Open";
        case CursorMode::Static: return "Static";
        case CursorMode::Ducked: return "Ducked";
    }
    return "?";
}

// TicketVecLocal: 3-component vector helpers.
struct TicketVecLocal { float x, y, z; };
inline TicketVecLocal operator+(TicketVecLocal a, TicketVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TicketVecLocal operator-(TicketVecLocal a, TicketVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TicketVecLocal operator*(TicketVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TicketVecLocal a, TicketVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TicketVecLocal cross(TicketVecLocal a, TicketVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TicketVecLocal a) { return std::sqrt(dot(a, a)); }
inline TicketVecLocal normalize(TicketVecLocal a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : TicketVecLocal{0, 0, 0}; }
inline TicketVecLocal lerp(TicketVecLocal a, TicketVecLocal b, float t) { return a + (b - a) * t; }

// GlyphAllocatorPacked: bump allocator, reset per frame; never frees individual allocations.
class GlyphAllocatorPacked {
public:
    explicit GlyphAllocatorPacked(size_t bytes = 65536) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~GlyphAllocatorPacked() { std::free(base_); }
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

// BucketCodec: fixed worker pool with a mutex-guarded queue and a parallel-for helper.
class BucketCodec {
public:
    explicit BucketCodec(unsigned workers = 4) {
        for (unsigned i = 0; i < workers; ++i)
            threads_.emplace_back([this] { run(); });
    }
    ~BucketCodec() {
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
