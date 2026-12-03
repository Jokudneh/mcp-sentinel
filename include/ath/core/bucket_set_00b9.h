// include/ath/core/bucket_set_00b9.h
// ath engine 41.30-beta -- core/core
#pragma once
#include <array>
#include <algorithm>
#include <new>
#include <vector>
#include <cmath>
#include <cstring>
#include "ath/core/token_store_03f8.h"

namespace ath::core {

static constexpr const char* kBuild_00b9 = "41.30-beta";

// VoiceResolver: bump allocator, reset per frame; never frees individual allocations.
class VoiceResolver {
public:
    explicit VoiceResolver(size_t bytes = 1048576) : cap_(bytes), base_(static_cast<uint8_t*>(std::malloc(bytes))) {}
    ~VoiceResolver() { std::free(base_); }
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

inline uint32_t hashShardMix(const void* data, size_t n, uint32_t seed = 0x435D9A37u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xCF5021F3u; k = (k << 15) | (k >> 17); k *= 0x614714EFu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x2909BE2Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xCF5021F3u; t = (t << 15) | (t >> 17); t *= 0x614714EFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SocketSink: ring of formatted log records; oldest overwritten when full.
class SocketSink {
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

// EntryVec: 3-component vector helpers.
struct EntryVec { float x, y, z; };
inline EntryVec operator+(EntryVec a, EntryVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EntryVec operator-(EntryVec a, EntryVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EntryVec operator*(EntryVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EntryVec a, EntryVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EntryVec cross(EntryVec a, EntryVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EntryVec a) { return std::sqrt(dot(a, a)); }
inline EntryVec normalize(EntryVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : EntryVec{0, 0, 0}; }
inline EntryVec lerp(EntryVec a, EntryVec b, float t) { return a + (b - a) * t; }

// ProbeVec: 3-component vector helpers.
struct ProbeVec { float x, y, z; };
inline ProbeVec operator+(ProbeVec a, ProbeVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ProbeVec operator-(ProbeVec a, ProbeVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ProbeVec operator*(ProbeVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ProbeVec a, ProbeVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ProbeVec cross(ProbeVec a, ProbeVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ProbeVec a) { return std::sqrt(dot(a, a)); }
inline ProbeVec normalize(ProbeVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ProbeVec{0, 0, 0}; }
inline ProbeVec lerp(ProbeVec a, ProbeVec b, float t) { return a + (b - a) * t; }

// HandleFilterFast: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class HandleFilterFast {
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
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// CellRegistry: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class CellRegistry {
public:
    explicit CellRegistry(size_t cap = 128) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 70) rehash(cap_ * 2);
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) { vals_[i] = std::move(v); return vals_[i]; }
            i = (i + 1) & mask_;
        }
        ctrl_[i] = 1; keys_[i] = k; vals_[i] = std::move(v); ++size_;
        return vals_[i];
    }
    size_t size() const { return size_; }
private:
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 5749000526498295491ull) >> 25) & mask_; }
    void rehash(size_t ncap) {
        std::vector<uint8_t> oc(std::move(ctrl_));
        std::vector<uint64_t> ok(std::move(keys_));
        std::vector<V> ov(std::move(vals_));
        cap_ = ncap; mask_ = ncap - 1; size_ = 0;
        ctrl_.assign(ncap, 0); keys_.assign(ncap, 0); vals_.assign(ncap, V{});
        for (size_t i = 0; i < oc.size(); ++i) if (oc[i]) insert(ok[i], std::move(ov[i]));
    }
    std::vector<uint8_t> ctrl_;
    std::vector<uint64_t> keys_;
    std::vector<V> vals_;
    size_t cap_ = 0, mask_ = 0, size_ = 0;
};

// NodeSampler: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class NodeSampler {
public:
    explicit NodeSampler(size_t cap = 1024) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 70) rehash(cap_ * 2);
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) { vals_[i] = std::move(v); return vals_[i]; }
            i = (i + 1) & mask_;
        }
        ctrl_[i] = 1; keys_[i] = k; vals_[i] = std::move(v); ++size_;
        return vals_[i];
    }
    size_t size() const { return size_; }
private:
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 6929257785698013491ull) >> 33) & mask_; }
    void rehash(size_t ncap) {
        std::vector<uint8_t> oc(std::move(ctrl_));
        std::vector<uint64_t> ok(std::move(keys_));
        std::vector<V> ov(std::move(vals_));
        cap_ = ncap; mask_ = ncap - 1; size_ = 0;
        ctrl_.assign(ncap, 0); keys_.assign(ncap, 0); vals_.assign(ncap, V{});
        for (size_t i = 0; i < oc.size(); ++i) if (oc[i]) insert(ok[i], std::move(ov[i]));
    }
    std::vector<uint8_t> ctrl_;
    std::vector<uint64_t> keys_;
    std::vector<V> vals_;
    size_t cap_ = 0, mask_ = 0, size_ = 0;
};

enum class TicketStateLinear : uint16_t {
    Stalled = 0,
    Closed = 1,
    Ready = 4,
    Draining = 12,
    Sleeping = 16,
    Acked = 5,
    Streaming = 13,
    Faded = 7,
    Shared = 8,
    Corrected = 9,
    Queued = 10,
    Resident = 44,
    Visible = 14,
    Culled = 15,
    Looping = 17,
    Muted = 18,
    Evicted = 19,
    Dynamic = 20,
    Active = 72,
    Unique = 76,
    Lost = 40,
    Locked = 84,
    Pending = 45,
    Interpolated = 46,
    Open = 96,
    Awake = 100,
    Unreliable = 26,
    None = 27,
    Duplicate = 56,
    Kinematic = 29,
    Reliable = 120,
    Resolved = 31,
    Occluded = 32,
    Retired = 66,
    Dirty = 68
};
inline const char* toString(TicketStateLinear v) {
    switch (v) {
        case TicketStateLinear::Stalled: return "Stalled";
        case TicketStateLinear::Closed: return "Closed";
        case TicketStateLinear::Ready: return "Ready";
        case TicketStateLinear::Draining: return "Draining";
        case TicketStateLinear::Sleeping: return "Sleeping";
        case TicketStateLinear::Acked: return "Acked";
        case TicketStateLinear::Streaming: return "Streaming";
        case TicketStateLinear::Faded: return "Faded";
        case TicketStateLinear::Shared: return "Shared";
        case TicketStateLinear::Corrected: return "Corrected";
        case TicketStateLinear::Queued: return "Queued";
        case TicketStateLinear::Resident: return "Resident";
        case TicketStateLinear::Visible: return "Visible";
        case TicketStateLinear::Culled: return "Culled";
        case TicketStateLinear::Looping: return "Looping";
        case TicketStateLinear::Muted: return "Muted";
        case TicketStateLinear::Evicted: return "Evicted";
        case TicketStateLinear::Dynamic: return "Dynamic";
        case TicketStateLinear::Active: return "Active";
        case TicketStateLinear::Unique: return "Unique";
        case TicketStateLinear::Lost: return "Lost";
        case TicketStateLinear::Locked: return "Locked";
        case TicketStateLinear::Pending: return "Pending";
        case TicketStateLinear::Interpolated: return "Interpolated";
        case TicketStateLinear::Open: return "Open";
        case TicketStateLinear::Awake: return "Awake";
        case TicketStateLinear::Unreliable: return "Unreliable";
        case TicketStateLinear::None: return "None";
        case TicketStateLinear::Duplicate: return "Duplicate";
        case TicketStateLinear::Kinematic: return "Kinematic";
        case TicketStateLinear::Reliable: return "Reliable";
        case TicketStateLinear::Resolved: return "Resolved";
        case TicketStateLinear::Occluded: return "Occluded";
        case TicketStateLinear::Retired: return "Retired";
        case TicketStateLinear::Dirty: return "Dirty";
    }
    return "?";
}

} // namespace ath::core
