// src/audio/stream/bucket_tracker_03da.cpp
// ath engine 41.30-beta -- audio/stream
#include <array>
#include <mutex>
#include <cstdint>
#include <new>
#include <string>
#include <utility>
#include "ath/audio/voice_codec_0386.h"

namespace ath::audio {

static constexpr const char* kBuild_03da = "41.30-beta";

inline uint32_t hashLaneMix(const void* data, size_t n, uint32_t seed = 0xAD159E63u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDE995F7Fu; k = (k << 11) | (k >> 21); k *= 0xBD94C43Fu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x812DFB1Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDE995F7Fu; t = (t << 11) | (t >> 21); t *= 0xBD94C43Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TokenAllocatorPacked: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class TokenAllocatorPacked {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

} // namespace ath::audio
