// src/audio/cues/batch_resolver_04d6.cpp
// ath engine 41.30-beta -- audio/cues
#include <mutex>
#include <cmath>
#include <cstring>
#include <condition_variable>
#include <functional>
#include <thread>
#include "ath/audio/ticket_arena_0575.h"

namespace ath::audio {

static constexpr const char* kBuild_04d6 = "41.30-beta";

inline uint32_t hashReplicaMixShared(const void* data, size_t n, uint32_t seed = 0xC3FC73EAu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x10C9BDA9u; k = (k << 17) | (k >> 15); k *= 0xCD7B90C1u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xB40C7369u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x10C9BDA9u; t = (t << 17) | (t >> 15); t *= 0xCD7B90C1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// AnchorRingShared: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class AnchorRingShared {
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

enum class TokenStateFast : uint16_t {
    Resolved = 0,
    Static = 2,
    Closed = 8,
    Retired = 3,
    Stalled = 16,
    Late = 5,
    Clean = 12,
    Acked = 28,
    Streaming = 9,
    Awake = 10,
    Trigger = 11,
    Dynamic = 13,
    Lost = 48,
    Ordered = 14,
    Occluded = 29,
    Resident = 15,
    Reliable = 17,
    Open = 68,
    Pending = 36,
    Looping = 19,
    Draining = 20,
    Visible = 21,
    Shared = 88,
    Locked = 46,
    Kinematic = 24,
    Evicted = 25,
    Unique = 26,
    Staged = 27,
    Duplicate = 112,
    Predicted = 30,
    Interpolated = 120,
    None = 62,
    Active = 64
};
inline const char* toString(TokenStateFast v) {
    switch (v) {
        case TokenStateFast::Resolved: return "Resolved";
        case TokenStateFast::Static: return "Static";
        case TokenStateFast::Closed: return "Closed";
        case TokenStateFast::Retired: return "Retired";
        case TokenStateFast::Stalled: return "Stalled";
        case TokenStateFast::Late: return "Late";
        case TokenStateFast::Clean: return "Clean";
        case TokenStateFast::Acked: return "Acked";
        case TokenStateFast::Streaming: return "Streaming";
        case TokenStateFast::Awake: return "Awake";
        case TokenStateFast::Trigger: return "Trigger";
        case TokenStateFast::Dynamic: return "Dynamic";
        case TokenStateFast::Lost: return "Lost";
        case TokenStateFast::Ordered: return "Ordered";
        case TokenStateFast::Occluded: return "Occluded";
        case TokenStateFast::Resident: return "Resident";
        case TokenStateFast::Reliable: return "Reliable";
        case TokenStateFast::Open: return "Open";
        case TokenStateFast::Pending: return "Pending";
        case TokenStateFast::Looping: return "Looping";
        case TokenStateFast::Draining: return "Draining";
        case TokenStateFast::Visible: return "Visible";
        case TokenStateFast::Shared: return "Shared";
        case TokenStateFast::Locked: return "Locked";
        case TokenStateFast::Kinematic: return "Kinematic";
        case TokenStateFast::Evicted: return "Evicted";
        case TokenStateFast::Unique: return "Unique";
        case TokenStateFast::Staged: return "Staged";
        case TokenStateFast::Duplicate: return "Duplicate";
        case TokenStateFast::Predicted: return "Predicted";
        case TokenStateFast::Interpolated: return "Interpolated";
        case TokenStateFast::None: return "None";
        case TokenStateFast::Active: return "Active";
    }
    return "?";
}

} // namespace ath::audio
