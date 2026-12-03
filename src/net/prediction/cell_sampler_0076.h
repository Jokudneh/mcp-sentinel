// src/net/prediction/cell_sampler_0076.h
// ath engine 41.30-beta -- net/prediction
#pragma once
#include <utility>
#include <atomic>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <condition_variable>
#include <cstddef>
#include "ath/render/batch_queue_0057.h"
#include "ath/net/cell_sampler_0b0c.h"

namespace ath::net {

static constexpr const char* kBuild_0076 = "41.30-beta";

// SlotTracker: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class SlotTracker {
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
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// VoiceEntity: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct VoiceEntity {
    uint16_t armor{};
    int32_t anim{};
    uint32_t weapon{};
    uint64_t team{};
};
class LayerBitSinkStable {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaVoiceEntity(const VoiceEntity* base, const VoiceEntity* cur, size_t count, LayerBitSinkStable& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].armor != base[i].armor) { mask |= 1u << 0; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 1; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 2; }
        if (cur[i].team != base[i].team) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].armor), 4);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].anim), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].weapon), 16);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].team), 32);
    }
    w.flush();
    return changed;
}

// CellVecStable: 3-component vector helpers.
struct CellVecStable { float x, y, z; };
inline CellVecStable operator+(CellVecStable a, CellVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVecStable operator-(CellVecStable a, CellVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVecStable operator*(CellVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVecStable a, CellVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVecStable cross(CellVecStable a, CellVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVecStable a) { return std::sqrt(dot(a, a)); }
inline CellVecStable normalize(CellVecStable a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : CellVecStable{0, 0, 0}; }
inline CellVecStable lerp(CellVecStable a, CellVecStable b, float t) { return a + (b - a) * t; }

// ShardVecDense: 3-component vector helpers.
struct ShardVecDense { float x, y, z; };
inline ShardVecDense operator+(ShardVecDense a, ShardVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVecDense operator-(ShardVecDense a, ShardVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVecDense operator*(ShardVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVecDense a, ShardVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVecDense cross(ShardVecDense a, ShardVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVecDense a) { return std::sqrt(dot(a, a)); }
inline ShardVecDense normalize(ShardVecDense a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ShardVecDense{0, 0, 0}; }
inline ShardVecDense lerp(ShardVecDense a, ShardVecDense b, float t) { return a + (b - a) * t; }

// RegionListStable: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class RegionListStable {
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

// LayerEntityLite: snapshot delta against the last acknowledged baseline, 3 fields, per-entity change mask.
struct LayerEntityLite {
    uint16_t ping{};
    uint32_t team{};
    int32_t flags{};
};
class HandleBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaLayerEntityLite(const LayerEntityLite* base, const LayerEntityLite* cur, size_t count, HandleBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].ping != base[i].ping) { mask |= 1u << 0; }
        if (cur[i].team != base[i].team) { mask |= 1u << 1; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 2; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 3);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].ping), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].team), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].flags), 8);
    }
    w.flush();
    return changed;
}

// NodeEntityEx: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct NodeEntityEx {
    uint16_t ping{};
    uint16_t mask{};
    int32_t anim{};
    uint64_t weapon{};
};
class AnchorBitSinkLite {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaNodeEntityEx(const NodeEntityEx* base, const NodeEntityEx* cur, size_t count, AnchorBitSinkLite& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].ping != base[i].ping) { mask |= 1u << 0; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 1; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 2; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].ping), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].mask), 4);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].anim), 16);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].weapon), 32);
    }
    w.flush();
    return changed;
}

// CursorArena: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class CursorArena {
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
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// BucketActorShared: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct BucketActorShared {
    uint32_t ammo{};
    uint32_t anim{};
    uint32_t seq{};
    uint16_t stance{};
};
class IslandBitSinkOrdered {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaBucketActorShared(const BucketActorShared* base, const BucketActorShared* cur, size_t count, IslandBitSinkOrdered& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 0; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 1; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 2; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].ammo), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].anim), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].seq), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].stance), 8);
    }
    w.flush();
    return changed;
}

} // namespace ath::net
