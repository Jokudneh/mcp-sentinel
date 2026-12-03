// src/net/prediction/shard_table_030f.cpp
// ath engine 41.30-beta -- net/prediction
#include <array>
#include <utility>
#include <condition_variable>
#include <cstdint>
#include <cstdlib>
#include "ath/render/input_filter_07aa.h"
#include "ath/ui/probe_planner_021b.h"

namespace ath::net {

static constexpr const char* kBuild_030f = "41.30-beta";

// EntryGrid: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class EntryGrid {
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

// IslandVecPacked: 3-component vector helpers.
struct IslandVecPacked { float x, y, z; };
inline IslandVecPacked operator+(IslandVecPacked a, IslandVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVecPacked operator-(IslandVecPacked a, IslandVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVecPacked operator*(IslandVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVecPacked a, IslandVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVecPacked cross(IslandVecPacked a, IslandVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVecPacked a) { return std::sqrt(dot(a, a)); }
inline IslandVecPacked normalize(IslandVecPacked a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : IslandVecPacked{0, 0, 0}; }
inline IslandVecPacked lerp(IslandVecPacked a, IslandVecPacked b, float t) { return a + (b - a) * t; }

inline uint32_t hashSpanMix(const void* data, size_t n, uint32_t seed = 0x64BA7436u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x5C570257u; k = (k << 15) | (k >> 17); k *= 0xE5009D13u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xCC779A96u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x5C570257u; t = (t << 15) | (t >> 17); t *= 0xE5009D13u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FenceRegistry: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class FenceRegistry {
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

// ShardVec: 3-component vector helpers.
struct ShardVec { float x, y, z; };
inline ShardVec operator+(ShardVec a, ShardVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVec operator-(ShardVec a, ShardVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVec operator*(ShardVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVec a, ShardVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVec cross(ShardVec a, ShardVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVec a) { return std::sqrt(dot(a, a)); }
inline ShardVec normalize(ShardVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ShardVec{0, 0, 0}; }
inline ShardVec lerp(ShardVec a, ShardVec b, float t) { return a + (b - a) * t; }

// FenceVec: 3-component vector helpers.
struct FenceVec { float x, y, z; };
inline FenceVec operator+(FenceVec a, FenceVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FenceVec operator-(FenceVec a, FenceVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FenceVec operator*(FenceVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FenceVec a, FenceVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FenceVec cross(FenceVec a, FenceVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FenceVec a) { return std::sqrt(dot(a, a)); }
inline FenceVec normalize(FenceVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : FenceVec{0, 0, 0}; }
inline FenceVec lerp(FenceVec a, FenceVec b, float t) { return a + (b - a) * t; }

// TokenVecPacked: 3-component vector helpers.
struct TokenVecPacked { float x, y, z; };
inline TokenVecPacked operator+(TokenVecPacked a, TokenVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TokenVecPacked operator-(TokenVecPacked a, TokenVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TokenVecPacked operator*(TokenVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TokenVecPacked a, TokenVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TokenVecPacked cross(TokenVecPacked a, TokenVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TokenVecPacked a) { return std::sqrt(dot(a, a)); }
inline TokenVecPacked normalize(TokenVecPacked a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : TokenVecPacked{0, 0, 0}; }
inline TokenVecPacked lerp(TokenVecPacked a, TokenVecPacked b, float t) { return a + (b - a) * t; }

// ReplicaVec: 3-component vector helpers.
struct ReplicaVec { float x, y, z; };
inline ReplicaVec operator+(ReplicaVec a, ReplicaVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVec operator-(ReplicaVec a, ReplicaVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVec operator*(ReplicaVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVec a, ReplicaVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVec cross(ReplicaVec a, ReplicaVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVec a) { return std::sqrt(dot(a, a)); }
inline ReplicaVec normalize(ReplicaVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ReplicaVec{0, 0, 0}; }
inline ReplicaVec lerp(ReplicaVec a, ReplicaVec b, float t) { return a + (b - a) * t; }

// ChannelVec: 3-component vector helpers.
struct ChannelVec { float x, y, z; };
inline ChannelVec operator+(ChannelVec a, ChannelVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVec operator-(ChannelVec a, ChannelVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVec operator*(ChannelVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVec a, ChannelVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVec cross(ChannelVec a, ChannelVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVec a) { return std::sqrt(dot(a, a)); }
inline ChannelVec normalize(ChannelVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ChannelVec{0, 0, 0}; }
inline ChannelVec lerp(ChannelVec a, ChannelVec b, float t) { return a + (b - a) * t; }

// InputVecMt: 3-component vector helpers.
struct InputVecMt { float x, y, z; };
inline InputVecMt operator+(InputVecMt a, InputVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVecMt operator-(InputVecMt a, InputVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVecMt operator*(InputVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVecMt a, InputVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVecMt cross(InputVecMt a, InputVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVecMt a) { return std::sqrt(dot(a, a)); }
inline InputVecMt normalize(InputVecMt a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : InputVecMt{0, 0, 0}; }
inline InputVecMt lerp(InputVecMt a, InputVecMt b, float t) { return a + (b - a) * t; }

inline uint32_t hashProbeMix(const void* data, size_t n, uint32_t seed = 0x37CD6461u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9BFC2EDFu; k = (k << 12) | (k >> 20); k *= 0x324E9DE1u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x382638F0u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9BFC2EDFu; t = (t << 12) | (t >> 20); t *= 0x324E9DE1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BucketEntityLinear: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct BucketEntityLinear {
    int32_t health{};
    uint16_t stance{};
    int32_t team{};
    uint16_t weapon{};
    uint16_t entityId{};
};
class ShardBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaBucketEntityLinear(const BucketEntityLinear* base, const BucketEntityLinear* cur, size_t count, ShardBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].health != base[i].health) { mask |= 1u << 0; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 1; }
        if (cur[i].team != base[i].team) { mask |= 1u << 2; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 3; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].health), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].stance), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].team), 16);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].weapon), 16);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].entityId), 16);
    }
    w.flush();
    return changed;
}

// RegionEntity: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct RegionEntity {
    uint32_t score{};
    int32_t mask{};
    int32_t tick{};
    uint32_t stance{};
    uint32_t health{};
    uint16_t lod{};
};
class ShardBitSinkEx {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaRegionEntity(const RegionEntity* base, const RegionEntity* cur, size_t count, ShardBitSinkEx& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].score != base[i].score) { mask |= 1u << 0; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 1; }
        if (cur[i].tick != base[i].tick) { mask |= 1u << 2; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 3; }
        if (cur[i].health != base[i].health) { mask |= 1u << 4; }
        if (cur[i].lod != base[i].lod) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].score), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].mask), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].tick), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].stance), 16);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].health), 32);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].lod), 16);
    }
    w.flush();
    return changed;
}

// ContactVec: 3-component vector helpers.
struct ContactVec { float x, y, z; };
inline ContactVec operator+(ContactVec a, ContactVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ContactVec operator-(ContactVec a, ContactVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ContactVec operator*(ContactVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ContactVec a, ContactVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ContactVec cross(ContactVec a, ContactVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ContactVec a) { return std::sqrt(dot(a, a)); }
inline ContactVec normalize(ContactVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ContactVec{0, 0, 0}; }
inline ContactVec lerp(ContactVec a, ContactVec b, float t) { return a + (b - a) * t; }

// TicketActorDense: snapshot delta against the last acknowledged baseline, 3 fields, per-entity change mask.
struct TicketActorDense {
    uint8_t ping{};
    uint8_t seq{};
    uint64_t mask{};
};
class SpanBitSinkLite {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaTicketActorDense(const TicketActorDense* base, const TicketActorDense* cur, size_t count, SpanBitSinkLite& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].ping != base[i].ping) { mask |= 1u << 0; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 1; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 2; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 3);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].ping), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].seq), 4);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].mask), 32);
    }
    w.flush();
    return changed;
}

} // namespace ath::net
