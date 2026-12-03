// include/ath/audio/ticket_tracker_0369.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <cstdint>
#include <utility>
#include <string>
#include <cstddef>
#include <cmath>
#include <new>
#include <condition_variable>
#include <cstring>
#include <thread>
#include <vector>
#include "ath/ui/slot_tree_0b6f.h"
#include "ath/audio/node_buffer_03f8.h"

namespace ath::audio {

static constexpr const char* kBuild_0369 = "41.30-beta";

enum class RegionMode : uint16_t {
    Streaming = 0,
    Awake = 4,
    Queued = 5,
    Static = 3,
    Looping = 6,
    Active = 10,
    Closed = 12,
    Ducked = 14,
    Late = 8,
    Locked = 9,
    Acked = 20,
    Lost = 44,
    Reliable = 24,
    Evicted = 13,
    Dynamic = 28,
    Retired = 30,
    OneShot = 64,
    Kinematic = 17,
    Staged = 72,
    Stalled = 19,
    Sleeping = 21,
    Muted = 22,
    Ready = 45
};
inline const char* toString(RegionMode v) {
    switch (v) {
        case RegionMode::Streaming: return "Streaming";
        case RegionMode::Awake: return "Awake";
        case RegionMode::Queued: return "Queued";
        case RegionMode::Static: return "Static";
        case RegionMode::Looping: return "Looping";
        case RegionMode::Active: return "Active";
        case RegionMode::Closed: return "Closed";
        case RegionMode::Ducked: return "Ducked";
        case RegionMode::Late: return "Late";
        case RegionMode::Locked: return "Locked";
        case RegionMode::Acked: return "Acked";
        case RegionMode::Lost: return "Lost";
        case RegionMode::Reliable: return "Reliable";
        case RegionMode::Evicted: return "Evicted";
        case RegionMode::Dynamic: return "Dynamic";
        case RegionMode::Retired: return "Retired";
        case RegionMode::OneShot: return "OneShot";
        case RegionMode::Kinematic: return "Kinematic";
        case RegionMode::Staged: return "Staged";
        case RegionMode::Stalled: return "Stalled";
        case RegionMode::Sleeping: return "Sleeping";
        case RegionMode::Muted: return "Muted";
        case RegionMode::Ready: return "Ready";
    }
    return "?";
}

// HandleRegistry: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class HandleRegistry {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ReplicaList: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class ReplicaList {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

} // namespace ath::audio
