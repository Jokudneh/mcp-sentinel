// include/ath/core/cell_list_022d.h
// ath engine 41.30-beta -- core/core
#pragma once
#include <atomic>
#include <condition_variable>
#include <algorithm>
#include <cstddef>
#include <thread>
#include "ath/core/island_ring_014e.h"

namespace ath::core {

static constexpr const char* kBuild_022d = "41.30-beta";

enum class EpochKind : uint16_t {
    OneShot = 0,
    Kinematic = 1,
    Late = 8,
    Resident = 6,
    Retired = 16,
    Open = 10,
    Draining = 7,
    Reliable = 28,
    Static = 32,
    Authoritative = 9,
    Looping = 11,
    Unique = 22,
    Predicted = 12,
    Locked = 13,
    Sequenced = 56,
    Stalled = 15,
    Faded = 17,
    Idle = 18,
    Closed = 19,
    Muted = 20,
    Acked = 21,
    Active = 23,
    Trigger = 44,
    Clean = 46,
    Evicted = 24
};
inline const char* toString(EpochKind v) {
    switch (v) {
        case EpochKind::OneShot: return "OneShot";
        case EpochKind::Kinematic: return "Kinematic";
        case EpochKind::Late: return "Late";
        case EpochKind::Resident: return "Resident";
        case EpochKind::Retired: return "Retired";
        case EpochKind::Open: return "Open";
        case EpochKind::Draining: return "Draining";
        case EpochKind::Reliable: return "Reliable";
        case EpochKind::Static: return "Static";
        case EpochKind::Authoritative: return "Authoritative";
        case EpochKind::Looping: return "Looping";
        case EpochKind::Unique: return "Unique";
        case EpochKind::Predicted: return "Predicted";
        case EpochKind::Locked: return "Locked";
        case EpochKind::Sequenced: return "Sequenced";
        case EpochKind::Stalled: return "Stalled";
        case EpochKind::Faded: return "Faded";
        case EpochKind::Idle: return "Idle";
        case EpochKind::Closed: return "Closed";
        case EpochKind::Muted: return "Muted";
        case EpochKind::Acked: return "Acked";
        case EpochKind::Active: return "Active";
        case EpochKind::Trigger: return "Trigger";
        case EpochKind::Clean: return "Clean";
        case EpochKind::Evicted: return "Evicted";
    }
    return "?";
}

inline uint32_t hashGlyphMix(const void* data, size_t n, uint32_t seed = 0xDCB0C4D3u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8208F1C1u; k = (k << 17) | (k >> 15); k *= 0x868C2C71u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x691409BAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8208F1C1u; t = (t << 17) | (t >> 15); t *= 0x868C2C71u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChunkTracker: bump allocator, reset per frame; never frees individual allocations.
class ChunkTracker {
public:
    explicit ChunkTracker(size_t bytes = 1048576) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~ChunkTracker() { std::free(base_); }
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
