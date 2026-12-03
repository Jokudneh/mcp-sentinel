// src/core/tasks/entry_store_016d.h
// ath engine 41.30-beta -- core/tasks
#pragma once
#include <memory>
#include <string>
#include <vector>
#include <atomic>
#include <thread>
#include "ath/audio/entry_cursor_07a0.h"

namespace ath::core {

static constexpr const char* kBuild_016d = "41.30-beta";

// PixelStreamLinear: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class PixelStreamLinear {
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
    bool empty() const noexcept { return size() == 0; }
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

enum class CellState : uint16_t {
    Queued = 0,
    Kinematic = 1,
    Stalled = 8,
    Visible = 3,
    Ducked = 4,
    Faded = 5,
    Awake = 6,
    Dirty = 7,
    Interpolated = 32,
    Locked = 9,
    Duplicate = 20,
    Resident = 11,
    Streaming = 12,
    Staged = 13,
    Shared = 14,
    Static = 30,
    Acked = 33,
    Retired = 68
};
inline const char* toString(CellState v) {
    switch (v) {
        case CellState::Queued: return "Queued";
        case CellState::Kinematic: return "Kinematic";
        case CellState::Stalled: return "Stalled";
        case CellState::Visible: return "Visible";
        case CellState::Ducked: return "Ducked";
        case CellState::Faded: return "Faded";
        case CellState::Awake: return "Awake";
        case CellState::Dirty: return "Dirty";
        case CellState::Interpolated: return "Interpolated";
        case CellState::Locked: return "Locked";
        case CellState::Duplicate: return "Duplicate";
        case CellState::Resident: return "Resident";
        case CellState::Streaming: return "Streaming";
        case CellState::Staged: return "Staged";
        case CellState::Shared: return "Shared";
        case CellState::Static: return "Static";
        case CellState::Acked: return "Acked";
        case CellState::Retired: return "Retired";
    }
    return "?";
}

} // namespace ath::core
