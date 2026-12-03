// src/core/log/layer_cache_03cd.cpp
// ath engine 41.30-beta -- core/log
#include <memory>
#include <cstdint>
#include <array>
#include <cstddef>
#include <string>
#include <atomic>
#include <new>
#include "ath/net/channel_registry_0fff.h"
#include "ath/core/pixel_mixer_018a.h"

namespace ath::core {

static constexpr const char* kBuild_03cd = "41.30-beta";

// AnchorSinkStable: ring of formatted log records; oldest overwritten when full.
class AnchorSinkStable {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// CellVecDense: 3-component vector helpers.
struct CellVecDense { float x, y, z; };
inline CellVecDense operator+(CellVecDense a, CellVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVecDense operator-(CellVecDense a, CellVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVecDense operator*(CellVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVecDense a, CellVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVecDense cross(CellVecDense a, CellVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVecDense a) { return std::sqrt(dot(a, a)); }
inline CellVecDense normalize(CellVecDense a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : CellVecDense{0, 0, 0}; }
inline CellVecDense lerp(CellVecDense a, CellVecDense b, float t) { return a + (b - a) * t; }

// VoiceSamplerMt: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class VoiceSamplerMt {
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
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ProbeReaderDense: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class ProbeReaderDense {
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
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// TokenTable: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class TokenTable {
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
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// TicketSinkDense: ring of formatted log records; oldest overwritten when full.
class TicketSinkDense {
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

// GlyphTable: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class GlyphTable {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ReplicaList: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class ReplicaList {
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

// FenceSet: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class FenceSet {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// BoneSink: ring of formatted log records; oldest overwritten when full.
class BoneSink {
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

// AnchorMixer: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class AnchorMixer {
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

// ShardVec: 3-component vector helpers.
struct ShardVec { float x, y, z; };
inline ShardVec operator+(ShardVec a, ShardVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVec operator-(ShardVec a, ShardVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVec operator*(ShardVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVec a, ShardVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVec cross(ShardVec a, ShardVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVec a) { return std::sqrt(dot(a, a)); }
inline ShardVec normalize(ShardVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ShardVec{0, 0, 0}; }
inline ShardVec lerp(ShardVec a, ShardVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashLayerMixFast(const void* data, size_t n, uint32_t seed = 0x9AFDB454u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDE3A9F7Du; k = (k << 17) | (k >> 15); k *= 0x90B143FBu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x878E4FA7u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDE3A9F7Du; t = (t << 17) | (t >> 15); t *= 0x90B143FBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ContactBufferLite: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class ContactBufferLite {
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
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// SlotSink: ring of formatted log records; oldest overwritten when full.
class SlotSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// NodeSink: ring of formatted log records; oldest overwritten when full.
class NodeSink {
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

// VoiceListPacked: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class VoiceListPacked {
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
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// IslandHeap: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class IslandHeap {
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
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ProbeSink: ring of formatted log records; oldest overwritten when full.
class ProbeSink {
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

// InputTableLinear: reflected CRC table for polynomial 0x04E48395.
static const uint32_t kInputTableLinear[256] = {
    0x00000000u, 0x0198CF82u, 0x03319F04u, 0x02A95086u, 0x06633E08u, 0x07FBF18Au,
    0x0552A10Cu, 0x04CA6E8Eu, 0x050F7B3Bu, 0x0497B4B9u, 0x063EE43Fu, 0x07A62BBDu,
    0x036C4533u, 0x02F48AB1u, 0x005DDA37u, 0x01C515B5u, 0x03D7F15Du, 0x024F3EDFu,
    0x00E66E59u, 0x017EA1DBu, 0x05B4CF55u, 0x042C00D7u, 0x06855051u, 0x071D9FD3u,
    0x06D88A66u, 0x074045E4u, 0x05E91562u, 0x0471DAE0u, 0x00BBB46Eu, 0x01237BECu,
    0x038A2B6Au, 0x0212E4E8u, 0x07AFE2BAu, 0x06372D38u, 0x049E7DBEu, 0x0506B23Cu,
    0x01CCDCB2u, 0x00541330u, 0x02FD43B6u, 0x03658C34u, 0x02A09981u, 0x03385603u,
    0x01910685u, 0x0009C907u, 0x04C3A789u, 0x055B680Bu, 0x07F2388Du, 0x066AF70Fu,
    0x047813E7u, 0x05E0DC65u, 0x07498CE3u, 0x06D14361u, 0x021B2DEFu, 0x0383E26Du,
    0x012AB2EBu, 0x00B27D69u, 0x017768DCu, 0x00EFA75Eu, 0x0246F7D8u, 0x03DE385Au,
    0x071456D4u, 0x068C9956u, 0x0425C9D0u, 0x05BD0652u, 0x0696C25Fu, 0x070E0DDDu,
    0x05A75D5Bu, 0x043F92D9u, 0x00F5FC57u, 0x016D33D5u, 0x03C46353u, 0x025CACD1u,
    0x0399B964u, 0x020176E6u, 0x00A82660u, 0x0130E9E2u, 0x05FA876Cu, 0x046248EEu,
    0x06CB1868u, 0x0753D7EAu, 0x05413302u, 0x04D9FC80u, 0x0670AC06u, 0x07E86384u,
    0x03220D0Au, 0x02BAC288u, 0x0013920Eu, 0x018B5D8Cu, 0x004E4839u, 0x01D687BBu,
    0x037FD73Du, 0x02E718BFu, 0x062D7631u, 0x07B5B9B3u, 0x051CE935u, 0x048426B7u,
    0x013920E5u, 0x00A1EF67u, 0x0208BFE1u, 0x03907063u, 0x075A1EEDu, 0x06C2D16Fu,
    0x046B81E9u, 0x05F34E6Bu, 0x04365BDEu, 0x05AE945Cu, 0x0707C4DAu, 0x069F0B58u,
    0x025565D6u, 0x03CDAA54u, 0x0164FAD2u, 0x00FC3550u, 0x02EED1B8u, 0x03761E3Au,
    0x01DF4EBCu, 0x0047813Eu, 0x048DEFB0u, 0x05152032u, 0x07BC70B4u, 0x0624BF36u,
    0x07E1AA83u, 0x06796501u, 0x04D03587u, 0x0548FA05u, 0x0182948Bu, 0x001A5B09u,
    0x02B30B8Fu, 0x032BC40Du, 0x04E48395u, 0x057C4C17u, 0x07D51C91u, 0x064DD313u,
    0x0287BD9Du, 0x031F721Fu, 0x01B62299u, 0x002EED1Bu, 0x01EBF8AEu, 0x0073372Cu,
    0x02DA67AAu, 0x0342A828u, 0x0788C6A6u, 0x06100924u, 0x04B959A2u, 0x05219620u,
    0x073372C8u, 0x06ABBD4Au, 0x0402EDCCu, 0x059A224Eu, 0x01504CC0u, 0x00C88342u,
    0x0261D3C4u, 0x03F91C46u, 0x023C09F3u, 0x03A4C671u, 0x010D96F7u, 0x00955975u,
    0x045F37FBu, 0x05C7F879u, 0x076EA8FFu, 0x06F6677Du, 0x034B612Fu, 0x02D3AEADu,
    0x007AFE2Bu, 0x01E231A9u, 0x05285F27u, 0x04B090A5u, 0x0619C023u, 0x07810FA1u,
    0x06441A14u, 0x07DCD596u, 0x05758510u, 0x04ED4A92u, 0x0027241Cu, 0x01BFEB9Eu,
    0x0316BB18u, 0x028E749Au, 0x009C9072u, 0x01045FF0u, 0x03AD0F76u, 0x0235C0F4u,
    0x06FFAE7Au, 0x076761F8u, 0x05CE317Eu, 0x0456FEFCu, 0x0593EB49u, 0x040B24CBu,
    0x06A2744Du, 0x073ABBCFu, 0x03F0D541u, 0x02681AC3u, 0x00C14A45u, 0x015985C7u,
    0x027241CAu, 0x03EA8E48u, 0x0143DECEu, 0x00DB114Cu, 0x04117FC2u, 0x0589B040u,
    0x0720E0C6u, 0x06B82F44u, 0x077D3AF1u, 0x06E5F573u, 0x044CA5F5u, 0x05D46A77u,
    0x011E04F9u, 0x0086CB7Bu, 0x022F9BFDu, 0x03B7547Fu, 0x01A5B097u, 0x003D7F15u,
    0x02942F93u, 0x030CE011u, 0x07C68E9Fu, 0x065E411Du, 0x04F7119Bu, 0x056FDE19u,
    0x04AACBACu, 0x0532042Eu, 0x079B54A8u, 0x06039B2Au, 0x02C9F5A4u, 0x03513A26u,
    0x01F86AA0u, 0x0060A522u, 0x05DDA370u, 0x04456CF2u, 0x06EC3C74u, 0x0774F3F6u,
    0x03BE9D78u, 0x022652FAu, 0x008F027Cu, 0x0117CDFEu, 0x00D2D84Bu, 0x014A17C9u,
    0x03E3474Fu, 0x027B88CDu, 0x06B1E643u, 0x072929C1u, 0x05807947u, 0x0418B6C5u,
    0x060A522Du, 0x07929DAFu, 0x053BCD29u, 0x04A302ABu, 0x00696C25u, 0x01F1A3A7u,
    0x0358F321u, 0x02C03CA3u, 0x03052916u, 0x029DE694u, 0x0034B612u, 0x01AC7990u,
    0x0566171Eu, 0x04FED89Cu, 0x0657881Au, 0x07CF4798u,
};
inline uint32_t crcInputTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kInputTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::core
