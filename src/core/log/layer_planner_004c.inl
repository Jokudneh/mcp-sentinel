// src/core/log/layer_planner_004c.inl
// ath engine 41.30-beta -- core/log
#include <thread>
#include <cstdlib>
#include <utility>
#include <memory>
#include <new>
#include <algorithm>
#include <cstddef>
#include <array>
#include <cstdint>
#include "ath/render/shard_sampler_0e8c.h"

namespace ath::core {

static constexpr const char* kBuild_004c = "41.30-beta";

// NodePlanner: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class NodePlanner {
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
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// FenceVecEx: 3-component vector helpers.
struct FenceVecEx { float x, y, z; };
inline FenceVecEx operator+(FenceVecEx a, FenceVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FenceVecEx operator-(FenceVecEx a, FenceVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FenceVecEx operator*(FenceVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FenceVecEx a, FenceVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FenceVecEx cross(FenceVecEx a, FenceVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FenceVecEx a) { return std::sqrt(dot(a, a)); }
inline FenceVecEx normalize(FenceVecEx a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : FenceVecEx{0, 0, 0}; }
inline FenceVecEx lerp(FenceVecEx a, FenceVecEx b, float t) { return a + (b - a) * t; }

// HandleSinkLinear: ring of formatted log records; oldest overwritten when full.
class HandleSinkLinear {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 256];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 256 ? head_ : 256; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// EpochSinkShared: ring of formatted log records; oldest overwritten when full.
class EpochSinkShared {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ReplicaReader: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class ReplicaReader {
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
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// IslandQueueEx: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class IslandQueueEx {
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
    bool empty() const noexcept { return size() == 0; }
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ChannelSink: ring of formatted log records; oldest overwritten when full.
class ChannelSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 256];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 256 ? head_ : 256; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// LayerQueue: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class LayerQueue {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// FenceQueue: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class FenceQueue {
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
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// LayerReaderLocal: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class LayerReaderLocal {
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
    bool full() const noexcept { return size() == Capacity; }
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// RegionSinkShared: ring of formatted log records; oldest overwritten when full.
class RegionSinkShared {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// CursorRing: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class CursorRing {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

inline uint32_t hashFrameMix(const void* data, size_t n, uint32_t seed = 0x74FABF07u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x0FD5783Fu; k = (k << 17) | (k >> 15); k *= 0x516CBA8Du;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xBE5134CEu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x0FD5783Fu; t = (t << 17) | (t >> 15); t *= 0x516CBA8Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChannelAllocatorMt: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class ChannelAllocatorMt {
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
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ContactCursorSparse: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class ContactCursorSparse {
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
    bool full() const noexcept { return size() == Capacity; }
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// EpochSink: ring of formatted log records; oldest overwritten when full.
class EpochSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 256];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 256 ? head_ : 256; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// AnchorResolver: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class AnchorResolver {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// RegionTableShared: reflected CRC table for polynomial 0xA6E577AD.
static const uint32_t kRegionTableShared[256] = {
    0x00000000u, 0xA0040321u, 0x0DC2E919u, 0xADC6EA38u, 0x1B85D232u, 0xBB81D113u,
    0x16473B2Bu, 0xB643380Au, 0x370BA464u, 0x970FA745u, 0x3AC94D7Du, 0x9ACD4E5Cu,
    0x2C8E7656u, 0x8C8A7577u, 0x214C9F4Fu, 0x81489C6Eu, 0x6E1748C8u, 0xCE134BE9u,
    0x63D5A1D1u, 0xC3D1A2F0u, 0x75929AFAu, 0xD59699DBu, 0x785073E3u, 0xD85470C2u,
    0x591CECACu, 0xF918EF8Du, 0x54DE05B5u, 0xF4DA0694u, 0x42993E9Eu, 0xE29D3DBFu,
    0x4F5BD787u, 0xEF5FD4A6u, 0xDC2E9190u, 0x7C2A92B1u, 0xD1EC7889u, 0x71E87BA8u,
    0xC7AB43A2u, 0x67AF4083u, 0xCA69AABBu, 0x6A6DA99Au, 0xEB2535F4u, 0x4B2136D5u,
    0xE6E7DCEDu, 0x46E3DFCCu, 0xF0A0E7C6u, 0x50A4E4E7u, 0xFD620EDFu, 0x5D660DFEu,
    0xB239D958u, 0x123DDA79u, 0xBFFB3041u, 0x1FFF3360u, 0xA9BC0B6Au, 0x09B8084Bu,
    0xA47EE273u, 0x047AE152u, 0x85327D3Cu, 0x25367E1Du, 0x88F09425u, 0x28F49704u,
    0x9EB7AF0Eu, 0x3EB3AC2Fu, 0x93754617u, 0x33714536u, 0xF597CC7Bu, 0x5593CF5Au,
    0xF8552562u, 0x58512643u, 0xEE121E49u, 0x4E161D68u, 0xE3D0F750u, 0x43D4F471u,
    0xC29C681Fu, 0x62986B3Eu, 0xCF5E8106u, 0x6F5A8227u, 0xD919BA2Du, 0x791DB90Cu,
    0xD4DB5334u, 0x74DF5015u, 0x9B8084B3u, 0x3B848792u, 0x96426DAAu, 0x36466E8Bu,
    0x80055681u, 0x200155A0u, 0x8DC7BF98u, 0x2DC3BCB9u, 0xAC8B20D7u, 0x0C8F23F6u,
    0xA149C9CEu, 0x014DCAEFu, 0xB70EF2E5u, 0x170AF1C4u, 0xBACC1BFCu, 0x1AC818DDu,
    0x29B95DEBu, 0x89BD5ECAu, 0x247BB4F2u, 0x847FB7D3u, 0x323C8FD9u, 0x92388CF8u,
    0x3FFE66C0u, 0x9FFA65E1u, 0x1EB2F98Fu, 0xBEB6FAAEu, 0x13701096u, 0xB37413B7u,
    0x05372BBDu, 0xA533289Cu, 0x08F5C2A4u, 0xA8F1C185u, 0x47AE1523u, 0xE7AA1602u,
    0x4A6CFC3Au, 0xEA68FF1Bu, 0x5C2BC711u, 0xFC2FC430u, 0x51E92E08u, 0xF1ED2D29u,
    0x70A5B147u, 0xD0A1B266u, 0x7D67585Eu, 0xDD635B7Fu, 0x6B206375u, 0xCB246054u,
    0x66E28A6Cu, 0xC6E6894Du, 0xA6E577ADu, 0x06E1748Cu, 0xAB279EB4u, 0x0B239D95u,
    0xBD60A59Fu, 0x1D64A6BEu, 0xB0A24C86u, 0x10A64FA7u, 0x91EED3C9u, 0x31EAD0E8u,
    0x9C2C3AD0u, 0x3C2839F1u, 0x8A6B01FBu, 0x2A6F02DAu, 0x87A9E8E2u, 0x27ADEBC3u,
    0xC8F23F65u, 0x68F63C44u, 0xC530D67Cu, 0x6534D55Du, 0xD377ED57u, 0x7373EE76u,
    0xDEB5044Eu, 0x7EB1076Fu, 0xFFF99B01u, 0x5FFD9820u, 0xF23B7218u, 0x523F7139u,
    0xE47C4933u, 0x44784A12u, 0xE9BEA02Au, 0x49BAA30Bu, 0x7ACBE63Du, 0xDACFE51Cu,
    0x77090F24u, 0xD70D0C05u, 0x614E340Fu, 0xC14A372Eu, 0x6C8CDD16u, 0xCC88DE37u,
    0x4DC04259u, 0xEDC44178u, 0x4002AB40u, 0xE006A861u, 0x5645906Bu, 0xF641934Au,
    0x5B877972u, 0xFB837A53u, 0x14DCAEF5u, 0xB4D8ADD4u, 0x191E47ECu, 0xB91A44CDu,
    0x0F597CC7u, 0xAF5D7FE6u, 0x029B95DEu, 0xA29F96FFu, 0x23D70A91u, 0x83D309B0u,
    0x2E15E388u, 0x8E11E0A9u, 0x3852D8A3u, 0x9856DB82u, 0x359031BAu, 0x9594329Bu,
    0x5372BBD6u, 0xF376B8F7u, 0x5EB052CFu, 0xFEB451EEu, 0x48F769E4u, 0xE8F36AC5u,
    0x453580FDu, 0xE53183DCu, 0x64791FB2u, 0xC47D1C93u, 0x69BBF6ABu, 0xC9BFF58Au,
    0x7FFCCD80u, 0xDFF8CEA1u, 0x723E2499u, 0xD23A27B8u, 0x3D65F31Eu, 0x9D61F03Fu,
    0x30A71A07u, 0x90A31926u, 0x26E0212Cu, 0x86E4220Du, 0x2B22C835u, 0x8B26CB14u,
    0x0A6E577Au, 0xAA6A545Bu, 0x07ACBE63u, 0xA7A8BD42u, 0x11EB8548u, 0xB1EF8669u,
    0x1C296C51u, 0xBC2D6F70u, 0x8F5C2A46u, 0x2F582967u, 0x829EC35Fu, 0x229AC07Eu,
    0x94D9F874u, 0x34DDFB55u, 0x991B116Du, 0x391F124Cu, 0xB8578E22u, 0x18538D03u,
    0xB595673Bu, 0x1591641Au, 0xA3D25C10u, 0x03D65F31u, 0xAE10B509u, 0x0E14B628u,
    0xE14B628Eu, 0x414F61AFu, 0xEC898B97u, 0x4C8D88B6u, 0xFACEB0BCu, 0x5ACAB39Du,
    0xF70C59A5u, 0x57085A84u, 0xD640C6EAu, 0x7644C5CBu, 0xDB822FF3u, 0x7B862CD2u,
    0xCDC514D8u, 0x6DC117F9u, 0xC007FDC1u, 0x6003FEE0u,
};
inline uint32_t crcRegionTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kRegionTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// AnchorRing: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class AnchorRing {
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
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// BatchResolverSparse: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class BatchResolverSparse {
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

// ChunkListShared: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class ChunkListShared {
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
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// SlotTableEx: reflected CRC table for polynomial 0x6AD0A4AF.
static const uint32_t kSlotTableEx[256] = {
    0x00000000u, 0x1BCACAF0u, 0x379595E0u, 0x2C5F5F10u, 0x6F2B2BC0u, 0x74E1E130u,
    0x58BEBE20u, 0x437474D0u, 0x0BF71EDFu, 0x103DD42Fu, 0x3C628B3Fu, 0x27A841CFu,
    0x64DC351Fu, 0x7F16FFEFu, 0x5349A0FFu, 0x48836A0Fu, 0x17EE3DBEu, 0x0C24F74Eu,
    0x207BA85Eu, 0x3BB162AEu, 0x78C5167Eu, 0x630FDC8Eu, 0x4F50839Eu, 0x549A496Eu,
    0x1C192361u, 0x07D3E991u, 0x2B8CB681u, 0x30467C71u, 0x733208A1u, 0x68F8C251u,
    0x44A79D41u, 0x5F6D57B1u, 0x2FDC7B7Cu, 0x3416B18Cu, 0x1849EE9Cu, 0x0383246Cu,
    0x40F750BCu, 0x5B3D9A4Cu, 0x7762C55Cu, 0x6CA80FACu, 0x242B65A3u, 0x3FE1AF53u,
    0x13BEF043u, 0x08743AB3u, 0x4B004E63u, 0x50CA8493u, 0x7C95DB83u, 0x675F1173u,
    0x383246C2u, 0x23F88C32u, 0x0FA7D322u, 0x146D19D2u, 0x57196D02u, 0x4CD3A7F2u,
    0x608CF8E2u, 0x7B463212u, 0x33C5581Du, 0x280F92EDu, 0x0450CDFDu, 0x1F9A070Du,
    0x5CEE73DDu, 0x4724B92Du, 0x6B7BE63Du, 0x70B12CCDu, 0x5FB8F6F8u, 0x44723C08u,
    0x682D6318u, 0x73E7A9E8u, 0x3093DD38u, 0x2B5917C8u, 0x070648D8u, 0x1CCC8228u,
    0x544FE827u, 0x4F8522D7u, 0x63DA7DC7u, 0x7810B737u, 0x3B64C3E7u, 0x20AE0917u,
    0x0CF15607u, 0x173B9CF7u, 0x4856CB46u, 0x539C01B6u, 0x7FC35EA6u, 0x64099456u,
    0x277DE086u, 0x3CB72A76u, 0x10E87566u, 0x0B22BF96u, 0x43A1D599u, 0x586B1F69u,
    0x74344079u, 0x6FFE8A89u, 0x2C8AFE59u, 0x374034A9u, 0x1B1F6BB9u, 0x00D5A149u,
    0x70648D84u, 0x6BAE4774u, 0x47F11864u, 0x5C3BD294u, 0x1F4FA644u, 0x04856CB4u,
    0x28DA33A4u, 0x3310F954u, 0x7B93935Bu, 0x605959ABu, 0x4C0606BBu, 0x57CCCC4Bu,
    0x14B8B89Bu, 0x0F72726Bu, 0x232D2D7Bu, 0x38E7E78Bu, 0x678AB03Au, 0x7C407ACAu,
    0x501F25DAu, 0x4BD5EF2Au, 0x08A19BFAu, 0x136B510Au, 0x3F340E1Au, 0x24FEC4EAu,
    0x6C7DAEE5u, 0x77B76415u, 0x5BE83B05u, 0x4022F1F5u, 0x03568525u, 0x189C4FD5u,
    0x34C310C5u, 0x2F09DA35u, 0x6AD0A4AFu, 0x711A6E5Fu, 0x5D45314Fu, 0x468FFBBFu,
    0x05FB8F6Fu, 0x1E31459Fu, 0x326E1A8Fu, 0x29A4D07Fu, 0x6127BA70u, 0x7AED7080u,
    0x56B22F90u, 0x4D78E560u, 0x0E0C91B0u, 0x15C65B40u, 0x39990450u, 0x2253CEA0u,
    0x7D3E9911u, 0x66F453E1u, 0x4AAB0CF1u, 0x5161C601u, 0x1215B2D1u, 0x09DF7821u,
    0x25802731u, 0x3E4AEDC1u, 0x76C987CEu, 0x6D034D3Eu, 0x415C122Eu, 0x5A96D8DEu,
    0x19E2AC0Eu, 0x022866FEu, 0x2E7739EEu, 0x35BDF31Eu, 0x450CDFD3u, 0x5EC61523u,
    0x72994A33u, 0x695380C3u, 0x2A27F413u, 0x31ED3EE3u, 0x1DB261F3u, 0x0678AB03u,
    0x4EFBC10Cu, 0x55310BFCu, 0x796E54ECu, 0x62A49E1Cu, 0x21D0EACCu, 0x3A1A203Cu,
    0x16457F2Cu, 0x0D8FB5DCu, 0x52E2E26Du, 0x4928289Du, 0x6577778Du, 0x7EBDBD7Du,
    0x3DC9C9ADu, 0x2603035Du, 0x0A5C5C4Du, 0x119696BDu, 0x5915FCB2u, 0x42DF3642u,
    0x6E806952u, 0x754AA3A2u, 0x363ED772u, 0x2DF41D82u, 0x01AB4292u, 0x1A618862u,
    0x35685257u, 0x2EA298A7u, 0x02FDC7B7u, 0x19370D47u, 0x5A437997u, 0x4189B367u,
    0x6DD6EC77u, 0x761C2687u, 0x3E9F4C88u, 0x25558678u, 0x090AD968u, 0x12C01398u,
    0x51B46748u, 0x4A7EADB8u, 0x6621F2A8u, 0x7DEB3858u, 0x22866FE9u, 0x394CA519u,
    0x1513FA09u, 0x0ED930F9u, 0x4DAD4429u, 0x56678ED9u, 0x7A38D1C9u, 0x61F21B39u,
    0x29717136u, 0x32BBBBC6u, 0x1EE4E4D6u, 0x052E2E26u, 0x465A5AF6u, 0x5D909006u,
    0x71CFCF16u, 0x6A0505E6u, 0x1AB4292Bu, 0x017EE3DBu, 0x2D21BCCBu, 0x36EB763Bu,
    0x759F02EBu, 0x6E55C81Bu, 0x420A970Bu, 0x59C05DFBu, 0x114337F4u, 0x0A89FD04u,
    0x26D6A214u, 0x3D1C68E4u, 0x7E681C34u, 0x65A2D6C4u, 0x49FD89D4u, 0x52374324u,
    0x0D5A1495u, 0x1690DE65u, 0x3ACF8175u, 0x21054B85u, 0x62713F55u, 0x79BBF5A5u,
    0x55E4AAB5u, 0x4E2E6045u, 0x06AD0A4Au, 0x1D67C0BAu, 0x31389FAAu, 0x2AF2555Au,
    0x6986218Au, 0x724CEB7Au, 0x5E13B46Au, 0x45D97E9Au,
};
inline uint32_t crcSlotTableEx(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSlotTableEx[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TicketSinkSparse: ring of formatted log records; oldest overwritten when full.
class TicketSinkSparse {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 256];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 256 ? head_ : 256; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// NodeTreeLite: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class NodeTreeLite {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// BatchGrid: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class BatchGrid {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
    bool full() const noexcept { return size() == Capacity; }
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// BatchTableLinear: reflected CRC table for polynomial 0x8B0AD17D.
static const uint32_t kBatchTableLinear[256] = {
    0x00000000u, 0xAEAA0D4Eu, 0x4B41B867u, 0xE5EBB529u, 0x968370CEu, 0x38297D80u,
    0xDDC2C8A9u, 0x7368C5E7u, 0x3B134367u, 0x95B94E29u, 0x7052FB00u, 0xDEF8F64Eu,
    0xAD9033A9u, 0x033A3EE7u, 0xE6D18BCEu, 0x487B8680u, 0x762686CEu, 0xD88C8B80u,
    0x3D673EA9u, 0x93CD33E7u, 0xE0A5F600u, 0x4E0FFB4Eu, 0xABE44E67u, 0x054E4329u,
    0x4D35C5A9u, 0xE39FC8E7u, 0x06747DCEu, 0xA8DE7080u, 0xDBB6B567u, 0x751CB829u,
    0x90F70D00u, 0x3E5D004Eu, 0xEC4D0D9Cu, 0x42E700D2u, 0xA70CB5FBu, 0x09A6B8B5u,
    0x7ACE7D52u, 0xD464701Cu, 0x318FC535u, 0x9F25C87Bu, 0xD75E4EFBu, 0x79F443B5u,
    0x9C1FF69Cu, 0x32B5FBD2u, 0x41DD3E35u, 0xEF77337Bu, 0x0A9C8652u, 0xA4368B1Cu,
    0x9A6B8B52u, 0x34C1861Cu, 0xD12A3335u, 0x7F803E7Bu, 0x0CE8FB9Cu, 0xA242F6D2u,
    0x47A943FBu, 0xE9034EB5u, 0xA178C835u, 0x0FD2C57Bu, 0xEA397052u, 0x44937D1Cu,
    0x37FBB8FBu, 0x9951B5B5u, 0x7CBA009Cu, 0xD2100DD2u, 0xCE8FB9C3u, 0x6025B48Du,
    0x85CE01A4u, 0x2B640CEAu, 0x580CC90Du, 0xF6A6C443u, 0x134D716Au, 0xBDE77C24u,
    0xF59CFAA4u, 0x5B36F7EAu, 0xBEDD42C3u, 0x10774F8Du, 0x631F8A6Au, 0xCDB58724u,
    0x285E320Du, 0x86F43F43u, 0xB8A93F0Du, 0x16033243u, 0xF3E8876Au, 0x5D428A24u,
    0x2E2A4FC3u, 0x8080428Du, 0x656BF7A4u, 0xCBC1FAEAu, 0x83BA7C6Au, 0x2D107124u,
    0xC8FBC40Du, 0x6651C943u, 0x15390CA4u, 0xBB9301EAu, 0x5E78B4C3u, 0xF0D2B98Du,
    0x22C2B45Fu, 0x8C68B911u, 0x69830C38u, 0xC7290176u, 0xB441C491u, 0x1AEBC9DFu,
    0xFF007CF6u, 0x51AA71B8u, 0x19D1F738u, 0xB77BFA76u, 0x52904F5Fu, 0xFC3A4211u,
    0x8F5287F6u, 0x21F88AB8u, 0xC4133F91u, 0x6AB932DFu, 0x54E43291u, 0xFA4E3FDFu,
    0x1FA58AF6u, 0xB10F87B8u, 0xC267425Fu, 0x6CCD4F11u, 0x8926FA38u, 0x278CF776u,
    0x6FF771F6u, 0xC15D7CB8u, 0x24B6C991u, 0x8A1CC4DFu, 0xF9740138u, 0x57DE0C76u,
    0xB235B95Fu, 0x1C9FB411u, 0x8B0AD17Du, 0x25A0DC33u, 0xC04B691Au, 0x6EE16454u,
    0x1D89A1B3u, 0xB323ACFDu, 0x56C819D4u, 0xF862149Au, 0xB019921Au, 0x1EB39F54u,
    0xFB582A7Du, 0x55F22733u, 0x269AE2D4u, 0x8830EF9Au, 0x6DDB5AB3u, 0xC37157FDu,
    0xFD2C57B3u, 0x53865AFDu, 0xB66DEFD4u, 0x18C7E29Au, 0x6BAF277Du, 0xC5052A33u,
    0x20EE9F1Au, 0x8E449254u, 0xC63F14D4u, 0x6895199Au, 0x8D7EACB3u, 0x23D4A1FDu,
    0x50BC641Au, 0xFE166954u, 0x1BFDDC7Du, 0xB557D133u, 0x6747DCE1u, 0xC9EDD1AFu,
    0x2C066486u, 0x82AC69C8u, 0xF1C4AC2Fu, 0x5F6EA161u, 0xBA851448u, 0x142F1906u,
    0x5C549F86u, 0xF2FE92C8u, 0x171527E1u, 0xB9BF2AAFu, 0xCAD7EF48u, 0x647DE206u,
    0x8196572Fu, 0x2F3C5A61u, 0x11615A2Fu, 0xBFCB5761u, 0x5A20E248u, 0xF48AEF06u,
    0x87E22AE1u, 0x294827AFu, 0xCCA39286u, 0x62099FC8u, 0x2A721948u, 0x84D81406u,
    0x6133A12Fu, 0xCF99AC61u, 0xBCF16986u, 0x125B64C8u, 0xF7B0D1E1u, 0x591ADCAFu,
    0x458568BEu, 0xEB2F65F0u, 0x0EC4D0D9u, 0xA06EDD97u, 0xD3061870u, 0x7DAC153Eu,
    0x9847A017u, 0x36EDAD59u, 0x7E962BD9u, 0xD03C2697u, 0x35D793BEu, 0x9B7D9EF0u,
    0xE8155B17u, 0x46BF5659u, 0xA354E370u, 0x0DFEEE3Eu, 0x33A3EE70u, 0x9D09E33Eu,
    0x78E25617u, 0xD6485B59u, 0xA5209EBEu, 0x0B8A93F0u, 0xEE6126D9u, 0x40CB2B97u,
    0x08B0AD17u, 0xA61AA059u, 0x43F11570u, 0xED5B183Eu, 0x9E33DDD9u, 0x3099D097u,
    0xD57265BEu, 0x7BD868F0u, 0xA9C86522u, 0x0762686Cu, 0xE289DD45u, 0x4C23D00Bu,
    0x3F4B15ECu, 0x91E118A2u, 0x740AAD8Bu, 0xDAA0A0C5u, 0x92DB2645u, 0x3C712B0Bu,
    0xD99A9E22u, 0x7730936Cu, 0x0458568Bu, 0xAAF25BC5u, 0x4F19EEECu, 0xE1B3E3A2u,
    0xDFEEE3ECu, 0x7144EEA2u, 0x94AF5B8Bu, 0x3A0556C5u, 0x496D9322u, 0xE7C79E6Cu,
    0x022C2B45u, 0xAC86260Bu, 0xE4FDA08Bu, 0x4A57ADC5u, 0xAFBC18ECu, 0x011615A2u,
    0x727ED045u, 0xDCD4DD0Bu, 0x393F6822u, 0x9795656Cu,
};
inline uint32_t crcBatchTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBatchTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::core
