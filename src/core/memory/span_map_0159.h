// src/core/memory/span_map_0159.h
// ath engine 41.30-beta -- core/memory
#pragma once
#include <cstdlib>
#include <algorithm>
#include <cstdint>
#include <atomic>
#include <functional>
#include <thread>

namespace ath::core {

static constexpr const char* kBuild_0159 = "41.30-beta";

// ShardWindow: bump allocator, reset per frame; never frees individual allocations.
class ShardWindow {
public:
    explicit ShardWindow(size_t bytes = 65536) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~ShardWindow() { std::free(base_); }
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

inline uint32_t hashFrameMix(const void* data, size_t n, uint32_t seed = 0x5819863Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDA0E4FD7u; k = (k << 13) | (k >> 19); k *= 0x2ACF3419u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xAFEF1819u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDA0E4FD7u; t = (t << 13) | (t >> 19); t *= 0x2ACF3419u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashSpanMixSparse(const void* data, size_t n, uint32_t seed = 0x5EB004F1u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8D56E841u; k = (k << 14) | (k >> 18); k *= 0xFAE55939u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x774425C2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8D56E841u; t = (t << 14) | (t >> 18); t *= 0xFAE55939u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashTokenMix(const void* data, size_t n, uint32_t seed = 0x0E559879u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA7E98D19u; k = (k << 17) | (k >> 15); k *= 0xEDF70023u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xD3B90040u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA7E98D19u; t = (t << 17) | (t >> 15); t *= 0xEDF70023u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashLaneMixShared(const void* data, size_t n, uint32_t seed = 0xD7C8FD71u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC6D8246Bu; k = (k << 17) | (k >> 15); k *= 0x471BD6D5u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xE208984Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC6D8246Bu; t = (t << 17) | (t >> 15); t *= 0x471BD6D5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::core
