// src/core/log/socket_list_0265.h
// ath engine 41.30-beta -- core/log
#pragma once
#include <algorithm>
#include <utility>
#include <condition_variable>
#include <mutex>
#include <memory>
#include <cstring>
#include <thread>
#include <cstdint>

namespace ath::core {

static constexpr const char* kBuild_0265 = "41.30-beta";

inline uint32_t hashGlyphMixOrdered(const void* data, size_t n, uint32_t seed = 0x2DC96B41u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE666F28Du; k = (k << 12) | (k >> 20); k *= 0x24F22581u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x1E2A493Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE666F28Du; t = (t << 12) | (t >> 20); t *= 0x24F22581u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// AnchorSinkStable: ring of formatted log records; oldest overwritten when full.
class AnchorSinkStable {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 1024];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 1024 ? head_ : 1024; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// NodeWriter: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class NodeWriter {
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
    bool empty() const noexcept { return size() == 0; }
    static constexpr uint32_t capacity() noexcept { return Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// CursorSinkStable: ring of formatted log records; oldest overwritten when full.
class CursorSinkStable {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 512];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 512 ? head_ : 512; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ShardSet: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class ShardSet {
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
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

enum class BucketKindLocal : uint16_t {
    Idle = 0,
    Shared = 2,
    Reliable = 4,
    Culled = 3,
    Dynamic = 16,
    None = 10,
    Evicted = 6,
    Interpolated = 14,
    Lost = 32,
    Ready = 9,
    Unreliable = 11,
    Open = 12,
    Looping = 13,
    Unique = 26,
    Sequenced = 15,
    Draining = 60,
    Ordered = 64,
    Acked = 17,
    Dirty = 18,
    Closed = 76,
    Duplicate = 40,
    Faded = 42,
    OneShot = 22,
    Locked = 23,
    Late = 48,
    Sleeping = 25,
    Stalled = 104,
    Ducked = 27,
    Corrected = 28,
    Resident = 58,
    Active = 61,
    Staged = 31
};
inline const char* toString(BucketKindLocal v) {
    switch (v) {
        case BucketKindLocal::Idle: return "Idle";
        case BucketKindLocal::Shared: return "Shared";
        case BucketKindLocal::Reliable: return "Reliable";
        case BucketKindLocal::Culled: return "Culled";
        case BucketKindLocal::Dynamic: return "Dynamic";
        case BucketKindLocal::None: return "None";
        case BucketKindLocal::Evicted: return "Evicted";
        case BucketKindLocal::Interpolated: return "Interpolated";
        case BucketKindLocal::Lost: return "Lost";
        case BucketKindLocal::Ready: return "Ready";
        case BucketKindLocal::Unreliable: return "Unreliable";
        case BucketKindLocal::Open: return "Open";
        case BucketKindLocal::Looping: return "Looping";
        case BucketKindLocal::Unique: return "Unique";
        case BucketKindLocal::Sequenced: return "Sequenced";
        case BucketKindLocal::Draining: return "Draining";
        case BucketKindLocal::Ordered: return "Ordered";
        case BucketKindLocal::Acked: return "Acked";
        case BucketKindLocal::Dirty: return "Dirty";
        case BucketKindLocal::Closed: return "Closed";
        case BucketKindLocal::Duplicate: return "Duplicate";
        case BucketKindLocal::Faded: return "Faded";
        case BucketKindLocal::OneShot: return "OneShot";
        case BucketKindLocal::Locked: return "Locked";
        case BucketKindLocal::Late: return "Late";
        case BucketKindLocal::Sleeping: return "Sleeping";
        case BucketKindLocal::Stalled: return "Stalled";
        case BucketKindLocal::Ducked: return "Ducked";
        case BucketKindLocal::Corrected: return "Corrected";
        case BucketKindLocal::Resident: return "Resident";
        case BucketKindLocal::Active: return "Active";
        case BucketKindLocal::Staged: return "Staged";
    }
    return "?";
}

// EntrySinkMt: ring of formatted log records; oldest overwritten when full.
class EntrySinkMt {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 1024];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 1024 ? head_ : 1024; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// FenceRing: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class FenceRing {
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
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

} // namespace ath::core
