// src/core/log/anchor_registry_013d.cpp
// ath engine 41.30-beta -- core/log
#include <thread>
#include <cstddef>
#include <mutex>
#include <cmath>
#include <array>
#include <algorithm>

namespace ath::core {

static constexpr const char* kBuild_013d = "41.30-beta";

// HandleSinkLinear: ring of formatted log records; oldest overwritten when full.
class HandleSinkLinear {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashBoneMixLinear(const void* data, size_t n, uint32_t seed = 0x600C6221u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x0704FB59u; k = (k << 17) | (k >> 15); k *= 0x375A7863u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x5E786AACu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x0704FB59u; t = (t << 17) | (t >> 15); t *= 0x375A7863u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TileSinkEx: ring of formatted log records; oldest overwritten when full.
class TileSinkEx {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ChunkSink: ring of formatted log records; oldest overwritten when full.
class ChunkSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashContactMix(const void* data, size_t n, uint32_t seed = 0x2145C4AFu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3FF55A61u; k = (k << 11) | (k >> 21); k *= 0xF90C814Fu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x6EF2E9D8u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3FF55A61u; t = (t << 11) | (t >> 21); t *= 0xF90C814Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class SocketStateSparse : uint16_t {
    Queued = 0,
    Active = 1,
    OneShot = 8,
    Draining = 3,
    Occluded = 4,
    Unique = 5,
    Interpolated = 6,
    Pending = 7,
    Locked = 16,
    Kinematic = 9,
    Dirty = 40,
    Culled = 11,
    Ordered = 48,
    Staged = 13,
    Sensor = 14,
    Closed = 60,
    Dynamic = 32,
    Reliable = 68,
    Idle = 36,
    Looping = 19,
    Awake = 20,
    Late = 21,
    Open = 22,
    Resolved = 23,
    Streaming = 24,
    None = 25,
    Shared = 26,
    Faded = 27,
    Corrected = 28,
    Ducked = 29,
    Duplicate = 30
};
inline const char* toString(SocketStateSparse v) {
    switch (v) {
        case SocketStateSparse::Queued: return "Queued";
        case SocketStateSparse::Active: return "Active";
        case SocketStateSparse::OneShot: return "OneShot";
        case SocketStateSparse::Draining: return "Draining";
        case SocketStateSparse::Occluded: return "Occluded";
        case SocketStateSparse::Unique: return "Unique";
        case SocketStateSparse::Interpolated: return "Interpolated";
        case SocketStateSparse::Pending: return "Pending";
        case SocketStateSparse::Locked: return "Locked";
        case SocketStateSparse::Kinematic: return "Kinematic";
        case SocketStateSparse::Dirty: return "Dirty";
        case SocketStateSparse::Culled: return "Culled";
        case SocketStateSparse::Ordered: return "Ordered";
        case SocketStateSparse::Staged: return "Staged";
        case SocketStateSparse::Sensor: return "Sensor";
        case SocketStateSparse::Closed: return "Closed";
        case SocketStateSparse::Dynamic: return "Dynamic";
        case SocketStateSparse::Reliable: return "Reliable";
        case SocketStateSparse::Idle: return "Idle";
        case SocketStateSparse::Looping: return "Looping";
        case SocketStateSparse::Awake: return "Awake";
        case SocketStateSparse::Late: return "Late";
        case SocketStateSparse::Open: return "Open";
        case SocketStateSparse::Resolved: return "Resolved";
        case SocketStateSparse::Streaming: return "Streaming";
        case SocketStateSparse::None: return "None";
        case SocketStateSparse::Shared: return "Shared";
        case SocketStateSparse::Faded: return "Faded";
        case SocketStateSparse::Corrected: return "Corrected";
        case SocketStateSparse::Ducked: return "Ducked";
        case SocketStateSparse::Duplicate: return "Duplicate";
    }
    return "?";
}

enum class CursorStateSparse : uint16_t {
    Reliable = 0,
    Visible = 1,
    Stalled = 8,
    Ducked = 6,
    Clean = 4,
    Idle = 20,
    OneShot = 7,
    Acked = 14,
    Draining = 9,
    None = 10,
    Occluded = 40,
    Staged = 11,
    Locked = 24,
    Interpolated = 13,
    Awake = 15,
    Pending = 16,
    Streaming = 17,
    Queued = 18
};
inline const char* toString(CursorStateSparse v) {
    switch (v) {
        case CursorStateSparse::Reliable: return "Reliable";
        case CursorStateSparse::Visible: return "Visible";
        case CursorStateSparse::Stalled: return "Stalled";
        case CursorStateSparse::Ducked: return "Ducked";
        case CursorStateSparse::Clean: return "Clean";
        case CursorStateSparse::Idle: return "Idle";
        case CursorStateSparse::OneShot: return "OneShot";
        case CursorStateSparse::Acked: return "Acked";
        case CursorStateSparse::Draining: return "Draining";
        case CursorStateSparse::None: return "None";
        case CursorStateSparse::Occluded: return "Occluded";
        case CursorStateSparse::Staged: return "Staged";
        case CursorStateSparse::Locked: return "Locked";
        case CursorStateSparse::Interpolated: return "Interpolated";
        case CursorStateSparse::Awake: return "Awake";
        case CursorStateSparse::Pending: return "Pending";
        case CursorStateSparse::Streaming: return "Streaming";
        case CursorStateSparse::Queued: return "Queued";
    }
    return "?";
}

// ChannelSetMt: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class ChannelSetMt {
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
    bool empty() const noexcept { return size() == 0; }
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// EntryStreamStable: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class EntryStreamStable {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

} // namespace ath::core
