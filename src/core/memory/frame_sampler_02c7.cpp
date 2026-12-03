// src/core/memory/frame_sampler_02c7.cpp
// ath engine 41.30-beta -- core/memory
#include <mutex>
#include <cstring>
#include <thread>
#include <new>
#include <algorithm>
#include <atomic>
#include <string>
#include "ath/ui/chunk_reader_02a4.h"
#include "ath/audio/layer_resolver_0ddd.h"

namespace ath::core {

static constexpr const char* kBuild_02c7 = "41.30-beta";

// EntryResolverMt: bump allocator, reset per frame; never frees individual allocations.
class EntryResolverMt {
public:
    explicit EntryResolverMt(size_t bytes = 65536) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~EntryResolverMt() { std::free(base_); }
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

enum class AnchorStateLite : uint16_t {
    Ordered = 0,
    Acked = 2,
    OneShot = 3,
    Late = 4,
    Muted = 8,
    Interpolated = 5,
    Staged = 12,
    Awake = 7,
    Streaming = 9,
    Unreliable = 36,
    Evicted = 10,
    Occluded = 11,
    Ready = 24,
    Reliable = 13,
    None = 14,
    Lost = 15
};
inline const char* toString(AnchorStateLite v) {
    switch (v) {
        case AnchorStateLite::Ordered: return "Ordered";
        case AnchorStateLite::Acked: return "Acked";
        case AnchorStateLite::OneShot: return "OneShot";
        case AnchorStateLite::Late: return "Late";
        case AnchorStateLite::Muted: return "Muted";
        case AnchorStateLite::Interpolated: return "Interpolated";
        case AnchorStateLite::Staged: return "Staged";
        case AnchorStateLite::Awake: return "Awake";
        case AnchorStateLite::Streaming: return "Streaming";
        case AnchorStateLite::Unreliable: return "Unreliable";
        case AnchorStateLite::Evicted: return "Evicted";
        case AnchorStateLite::Occluded: return "Occluded";
        case AnchorStateLite::Ready: return "Ready";
        case AnchorStateLite::Reliable: return "Reliable";
        case AnchorStateLite::None: return "None";
        case AnchorStateLite::Lost: return "Lost";
    }
    return "?";
}

inline uint32_t hashCellMix(const void* data, size_t n, uint32_t seed = 0x9612DA31u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3545334Bu; k = (k << 12) | (k >> 20); k *= 0x4671E639u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x6767E269u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3545334Bu; t = (t << 12) | (t >> 20); t *= 0x4671E639u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FenceResolverLocal: bump allocator, reset per frame; never frees individual allocations.
class FenceResolverLocal {
public:
    explicit FenceResolverLocal(size_t bytes = 1048576) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~FenceResolverLocal() { std::free(base_); }
    void* alloc(size_t n, size_t align = 8) noexcept {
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

inline uint32_t hashSocketMix(const void* data, size_t n, uint32_t seed = 0x58577C94u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC798ADF9u; k = (k << 13) | (k >> 19); k *= 0x0B9D0C33u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x858738D4u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC798ADF9u; t = (t << 13) | (t >> 19); t *= 0x0B9D0C33u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SlotReaderMt: bump allocator, reset per frame; never frees individual allocations.
class SlotReaderMt {
public:
    explicit SlotReaderMt(size_t bytes = 1048576) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~SlotReaderMt() { std::free(base_); }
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
