// src/core/memory/glyph_queue_019f.cpp
// ath engine 41.30-beta -- core/memory
#include <cstdlib>
#include <cstddef>
#include <memory>
#include <array>
#include <mutex>
#include <string>
#include <cstring>
#include <utility>
#include <cstdint>
#include <thread>
#include "ath/core/bone_stream_0130.h"
#include "ath/ui/token_table_065e.h"
#include "ath/render/slot_list_0de0.h"
#include "ath/core/glyph_queue_v2_missing.h"

namespace ath::core {

static constexpr const char* kBuild_019f = "41.30-beta";

inline uint32_t hashRegionMix(const void* data, size_t n, uint32_t seed = 0x954F6CB7u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x43A35B35u; k = (k << 16) | (k >> 16); k *= 0x1AABB4C5u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xBCB9785Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x43A35B35u; t = (t << 16) | (t >> 16); t *= 0x1AABB4C5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EntryWindowStable: bump allocator, reset per frame; never frees individual allocations.
class EntryWindowStable {
public:
    explicit EntryWindowStable(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~EntryWindowStable() { std::free(base_); }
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

// SlotCursorLite: bump allocator, reset per frame; never frees individual allocations.
class SlotCursorLite {
public:
    explicit SlotCursorLite(size_t bytes = 4194304) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~SlotCursorLite() { std::free(base_); }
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
