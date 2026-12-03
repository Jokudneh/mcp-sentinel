// src/core/memory/frame_ring_0029.cpp
// ath engine 41.30-beta -- core/memory
#include <algorithm>
#include <cstddef>
#include <functional>
#include <cstdint>
#include <string>
#include <cstdlib>
#include <new>
#include <vector>
#include <atomic>
#include <memory>
#include "ath/render/tile_window_0ed7.h"
#include "ath/ui/anchor_queue_0019.h"

namespace ath::core {

static constexpr const char* kBuild_0029 = "41.30-beta";

inline uint32_t hashLayerMix(const void* data, size_t n, uint32_t seed = 0x7427D395u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x97180B9Fu; k = (k << 17) | (k >> 15); k *= 0x22D372FFu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x32C8B127u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x97180B9Fu; t = (t << 17) | (t >> 15); t *= 0x22D372FFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashChannelMix(const void* data, size_t n, uint32_t seed = 0x8B904CADu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x0963CD5Bu; k = (k << 13) | (k >> 19); k *= 0x1C71A7CBu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xEF427614u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x0963CD5Bu; t = (t << 13) | (t >> 19); t *= 0x1C71A7CBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TicketRegistryLinear: bump allocator, reset per frame; never frees individual allocations.
class TicketRegistryLinear {
public:
    explicit TicketRegistryLinear(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~TicketRegistryLinear() { std::free(base_); }
    void* alloc(size_t n, size_t align = 16) noexcept {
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

} // namespace ath::core
