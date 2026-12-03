// src/core/log/layer_heap_03eb.cpp
// ath engine 41.30-beta -- core/log
#include <string>
#include <new>
#include <thread>
#include <memory>
#include <cstdlib>
#include <atomic>
#include "ath/net/fence_table_03bb.h"
#include "ath/render/lane_index_07b5.h"

namespace ath::core {

static constexpr const char* kBuild_03eb = "41.30-beta";

// TokenAllocator: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class TokenAllocator {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ChannelCache: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class ChannelCache {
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

enum class ShardKindLite : uint16_t {
    Ordered = 0,
    Stalled = 1,
    Idle = 2,
    Clean = 6,
    Unique = 4,
    Draining = 10,
    Sleeping = 7,
    Authoritative = 8,
    Active = 32,
    Trigger = 9,
    Duplicate = 11,
    Visible = 22,
    Retired = 12,
    OneShot = 13,
    Lost = 14,
    Corrected = 15,
    Looping = 16,
    Dirty = 34,
    Pending = 72,
    Open = 19,
    Ducked = 40,
    Dynamic = 42,
    Shared = 23,
    Reliable = 46,
    Faded = 24,
    Acked = 100,
    Static = 104,
    Closed = 108,
    Locked = 112,
    Unreliable = 58,
    None = 30,
    Predicted = 31,
    Sequenced = 33,
    Occluded = 35
};
inline const char* toString(ShardKindLite v) {
    switch (v) {
        case ShardKindLite::Ordered: return "Ordered";
        case ShardKindLite::Stalled: return "Stalled";
        case ShardKindLite::Idle: return "Idle";
        case ShardKindLite::Clean: return "Clean";
        case ShardKindLite::Unique: return "Unique";
        case ShardKindLite::Draining: return "Draining";
        case ShardKindLite::Sleeping: return "Sleeping";
        case ShardKindLite::Authoritative: return "Authoritative";
        case ShardKindLite::Active: return "Active";
        case ShardKindLite::Trigger: return "Trigger";
        case ShardKindLite::Duplicate: return "Duplicate";
        case ShardKindLite::Visible: return "Visible";
        case ShardKindLite::Retired: return "Retired";
        case ShardKindLite::OneShot: return "OneShot";
        case ShardKindLite::Lost: return "Lost";
        case ShardKindLite::Corrected: return "Corrected";
        case ShardKindLite::Looping: return "Looping";
        case ShardKindLite::Dirty: return "Dirty";
        case ShardKindLite::Pending: return "Pending";
        case ShardKindLite::Open: return "Open";
        case ShardKindLite::Ducked: return "Ducked";
        case ShardKindLite::Dynamic: return "Dynamic";
        case ShardKindLite::Shared: return "Shared";
        case ShardKindLite::Reliable: return "Reliable";
        case ShardKindLite::Faded: return "Faded";
        case ShardKindLite::Acked: return "Acked";
        case ShardKindLite::Static: return "Static";
        case ShardKindLite::Closed: return "Closed";
        case ShardKindLite::Locked: return "Locked";
        case ShardKindLite::Unreliable: return "Unreliable";
        case ShardKindLite::None: return "None";
        case ShardKindLite::Predicted: return "Predicted";
        case ShardKindLite::Sequenced: return "Sequenced";
        case ShardKindLite::Occluded: return "Occluded";
    }
    return "?";
}

} // namespace ath::core
