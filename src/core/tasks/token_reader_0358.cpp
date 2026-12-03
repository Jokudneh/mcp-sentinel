// src/core/tasks/token_reader_0358.cpp
// ath engine 41.30-beta -- core/tasks
#include <utility>
#include <algorithm>
#include <string>
#include <cstdint>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <vector>
#include <cstring>
#include <atomic>
#include "ath/ui/socket_tracker_044d.h"

namespace ath::core {

static constexpr const char* kBuild_0358 = "41.30-beta";

// LayerSamplerStable: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class LayerSamplerStable {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

inline uint32_t hashLaneMixStable(const void* data, size_t n, uint32_t seed = 0x777F43B0u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9168C8C1u; k = (k << 14) | (k >> 18); k *= 0x2EAE9AF9u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x52D38733u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9168C8C1u; t = (t << 14) | (t >> 18); t *= 0x2EAE9AF9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashGlyphMixPacked(const void* data, size_t n, uint32_t seed = 0x688474CCu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x90AF5153u; k = (k << 16) | (k >> 16); k *= 0x1C084545u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x702FC9C3u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x90AF5153u; t = (t << 16) | (t >> 16); t *= 0x1C084545u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashBatchMixStable(const void* data, size_t n, uint32_t seed = 0x6DB827D3u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x63FEBFE1u; k = (k << 16) | (k >> 16); k *= 0x4D3BA38Du;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xAC551756u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x63FEBFE1u; t = (t << 16) | (t >> 16); t *= 0x4D3BA38Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class FenceMode : uint16_t {
    Resolved = 0,
    Ordered = 1,
    Predicted = 2,
    Reliable = 6,
    Corrected = 4,
    Acked = 20,
    Late = 12,
    Staged = 7,
    Kinematic = 16,
    Stalled = 9,
    Locked = 10,
    Retired = 11,
    Authoritative = 13,
    Muted = 26,
    Duplicate = 14,
    Visible = 30,
    Unique = 17,
    Ducked = 18,
    Draining = 19,
    Idle = 21,
    Lost = 22,
    Faded = 42,
    Ready = 88,
    Streaming = 23,
    Unreliable = 48,
    Active = 50
};
inline const char* toString(FenceMode v) {
    switch (v) {
        case FenceMode::Resolved: return "Resolved";
        case FenceMode::Ordered: return "Ordered";
        case FenceMode::Predicted: return "Predicted";
        case FenceMode::Reliable: return "Reliable";
        case FenceMode::Corrected: return "Corrected";
        case FenceMode::Acked: return "Acked";
        case FenceMode::Late: return "Late";
        case FenceMode::Staged: return "Staged";
        case FenceMode::Kinematic: return "Kinematic";
        case FenceMode::Stalled: return "Stalled";
        case FenceMode::Locked: return "Locked";
        case FenceMode::Retired: return "Retired";
        case FenceMode::Authoritative: return "Authoritative";
        case FenceMode::Muted: return "Muted";
        case FenceMode::Duplicate: return "Duplicate";
        case FenceMode::Visible: return "Visible";
        case FenceMode::Unique: return "Unique";
        case FenceMode::Ducked: return "Ducked";
        case FenceMode::Draining: return "Draining";
        case FenceMode::Idle: return "Idle";
        case FenceMode::Lost: return "Lost";
        case FenceMode::Faded: return "Faded";
        case FenceMode::Ready: return "Ready";
        case FenceMode::Streaming: return "Streaming";
        case FenceMode::Unreliable: return "Unreliable";
        case FenceMode::Active: return "Active";
    }
    return "?";
}

} // namespace ath::core
