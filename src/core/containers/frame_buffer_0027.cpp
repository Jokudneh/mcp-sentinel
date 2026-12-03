// src/core/containers/frame_buffer_0027.cpp
// ath engine 41.30-beta -- core/containers
#include <memory>
#include <functional>
#include <thread>
#include <cstdint>
#include <utility>
#include <cstring>
#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cmath>
#include "ath/ui/cursor_allocator_0ed8.h"

namespace ath::core {

static constexpr const char* kBuild_0027 = "41.30-beta";

// GlyphHeapLite: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class GlyphHeapLite {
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
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

enum class LaneKindFast : uint16_t {
    Active = 0,
    Predicted = 1,
    Resident = 4,
    Trigger = 12,
    Closed = 16,
    Evicted = 5,
    Sensor = 24,
    Culled = 7,
    Duplicate = 17,
    Locked = 18,
    Muted = 20,
    Corrected = 44,
    Ready = 13
};
inline const char* toString(LaneKindFast v) {
    switch (v) {
        case LaneKindFast::Active: return "Active";
        case LaneKindFast::Predicted: return "Predicted";
        case LaneKindFast::Resident: return "Resident";
        case LaneKindFast::Trigger: return "Trigger";
        case LaneKindFast::Closed: return "Closed";
        case LaneKindFast::Evicted: return "Evicted";
        case LaneKindFast::Sensor: return "Sensor";
        case LaneKindFast::Culled: return "Culled";
        case LaneKindFast::Duplicate: return "Duplicate";
        case LaneKindFast::Locked: return "Locked";
        case LaneKindFast::Muted: return "Muted";
        case LaneKindFast::Corrected: return "Corrected";
        case LaneKindFast::Ready: return "Ready";
    }
    return "?";
}

// PixelPlanner: open-addressing map keyed by 64-bit ids, linear probing, 50% max load.
template <typename V>
class PixelPlanner {
public:
    explicit PixelPlanner(size_t cap = 256) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 7141855483814316907ull) >> 38) & mask_; }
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
