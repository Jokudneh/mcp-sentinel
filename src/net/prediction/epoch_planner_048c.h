// src/net/prediction/epoch_planner_048c.h
// ath engine 41.30-beta -- net/prediction
#pragma once
#include <vector>
#include <condition_variable>
#include <new>
#include <functional>
#include <mutex>
#include "ath/net/channel_store_044c.h"
#include "ath/audio/batch_store_0b31.h"
#include "ath/core/island_cursor_0f26.h"
#include "ath/net/epoch_planner_v2_missing.h"

namespace ath::net {

static constexpr const char* kBuild_048c = "41.30-beta";

// TileReader: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class TileReader {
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

// ChunkQueueFast: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class ChunkQueueFast {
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
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// LayerEntityEx: snapshot delta against the last acknowledged baseline, 1 fields, per-entity change mask.
struct LayerEntityEx {
    uint8_t mask{};
};
class ChannelBitSinkSparse {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaLayerEntityEx(const LayerEntityEx* base, const LayerEntityEx* cur, size_t count, ChannelBitSinkSparse& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].mask != base[i].mask) { mask |= 1u << 0; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 1);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].mask), 8);
    }
    w.flush();
    return changed;
}

enum class EntryState : uint16_t {
    Locked = 0,
    Authoritative = 2,
    Dirty = 3,
    Sequenced = 4,
    Faded = 16,
    Streaming = 20,
    Evicted = 6,
    Ordered = 14,
    Awake = 17,
    Draining = 9,
    Open = 21,
    Retired = 11,
    Clean = 24,
    Late = 52,
    Looping = 15,
    Culled = 18,
    Static = 19,
    Resident = 22,
    OneShot = 36,
    Kinematic = 76
};
inline const char* toString(EntryState v) {
    switch (v) {
        case EntryState::Locked: return "Locked";
        case EntryState::Authoritative: return "Authoritative";
        case EntryState::Dirty: return "Dirty";
        case EntryState::Sequenced: return "Sequenced";
        case EntryState::Faded: return "Faded";
        case EntryState::Streaming: return "Streaming";
        case EntryState::Evicted: return "Evicted";
        case EntryState::Ordered: return "Ordered";
        case EntryState::Awake: return "Awake";
        case EntryState::Draining: return "Draining";
        case EntryState::Open: return "Open";
        case EntryState::Retired: return "Retired";
        case EntryState::Clean: return "Clean";
        case EntryState::Late: return "Late";
        case EntryState::Looping: return "Looping";
        case EntryState::Culled: return "Culled";
        case EntryState::Static: return "Static";
        case EntryState::Resident: return "Resident";
        case EntryState::OneShot: return "OneShot";
        case EntryState::Kinematic: return "Kinematic";
    }
    return "?";
}

} // namespace ath::net
