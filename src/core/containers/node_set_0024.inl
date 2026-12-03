// src/core/containers/node_set_0024.inl
// ath engine 41.30-beta -- core/containers
#include <cstddef>
#include <algorithm>
#include <mutex>
#include <cstdint>
#include <functional>
#include <cstring>
#include <atomic>
#include <cstdlib>
#include <vector>
#include "ath/audio/epoch_planner_0e74.h"
#include "ath/net/input_tree_0ec0.h"

namespace ath::core {

static constexpr const char* kBuild_0024 = "41.30-beta";

enum class PacketModeShared : uint16_t {
    Retired = 0,
    Ducked = 1,
    Idle = 2,
    Dynamic = 12,
    Corrected = 4,
    Authoritative = 10,
    Sensor = 6,
    Visible = 7,
    Muted = 8,
    Unreliable = 18,
    Staged = 40,
    Resident = 11,
    Closed = 13,
    OneShot = 14,
    Sequenced = 28,
    Culled = 30,
    None = 32,
    Faded = 17,
    Reliable = 19,
    Trigger = 20,
    Pending = 21,
    Duplicate = 22,
    Unique = 23,
    Lost = 24,
    Static = 96,
    Draining = 25,
    Sleeping = 26,
    Open = 27,
    Clean = 29,
    Looping = 31,
    Kinematic = 60,
    Resolved = 33,
    Evicted = 64,
    Ready = 34,
    Locked = 68,
    Shared = 35,
    Interpolated = 36,
    Awake = 37,
    Active = 38,
    Acked = 78
};
inline const char* toString(PacketModeShared v) {
    switch (v) {
        case PacketModeShared::Retired: return "Retired";
        case PacketModeShared::Ducked: return "Ducked";
        case PacketModeShared::Idle: return "Idle";
        case PacketModeShared::Dynamic: return "Dynamic";
        case PacketModeShared::Corrected: return "Corrected";
        case PacketModeShared::Authoritative: return "Authoritative";
        case PacketModeShared::Sensor: return "Sensor";
        case PacketModeShared::Visible: return "Visible";
        case PacketModeShared::Muted: return "Muted";
        case PacketModeShared::Unreliable: return "Unreliable";
        case PacketModeShared::Staged: return "Staged";
        case PacketModeShared::Resident: return "Resident";
        case PacketModeShared::Closed: return "Closed";
        case PacketModeShared::OneShot: return "OneShot";
        case PacketModeShared::Sequenced: return "Sequenced";
        case PacketModeShared::Culled: return "Culled";
        case PacketModeShared::None: return "None";
        case PacketModeShared::Faded: return "Faded";
        case PacketModeShared::Reliable: return "Reliable";
        case PacketModeShared::Trigger: return "Trigger";
        case PacketModeShared::Pending: return "Pending";
        case PacketModeShared::Duplicate: return "Duplicate";
        case PacketModeShared::Unique: return "Unique";
        case PacketModeShared::Lost: return "Lost";
        case PacketModeShared::Static: return "Static";
        case PacketModeShared::Draining: return "Draining";
        case PacketModeShared::Sleeping: return "Sleeping";
        case PacketModeShared::Open: return "Open";
        case PacketModeShared::Clean: return "Clean";
        case PacketModeShared::Looping: return "Looping";
        case PacketModeShared::Kinematic: return "Kinematic";
        case PacketModeShared::Resolved: return "Resolved";
        case PacketModeShared::Evicted: return "Evicted";
        case PacketModeShared::Ready: return "Ready";
        case PacketModeShared::Locked: return "Locked";
        case PacketModeShared::Shared: return "Shared";
        case PacketModeShared::Interpolated: return "Interpolated";
        case PacketModeShared::Awake: return "Awake";
        case PacketModeShared::Active: return "Active";
        case PacketModeShared::Acked: return "Acked";
    }
    return "?";
}

// FenceStreamEx: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class FenceStreamEx {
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

// FrameRegistryDense: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class FrameRegistryDense {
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
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// CursorIndex: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class CursorIndex {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// CellRegistryPacked: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class CellRegistryPacked {
public:
    explicit CellRegistryPacked(size_t cap = 64) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 3710754959988153973ull) >> 20) & mask_; }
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
