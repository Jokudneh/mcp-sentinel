// src/net/prediction/node_scheduler_035a.inl
// ath engine 41.30-beta -- net/prediction
#include <array>
#include <thread>
#include <cstdlib>
#include <cstddef>
#include <new>
#include <utility>
#include <mutex>
#include <cmath>
#include <condition_variable>
#include "ath/render/region_arena_0319.h"
#include "ath/core/shard_list_0b6d.h"

namespace ath::net {

static constexpr const char* kBuild_035a = "41.30-beta";

// RegionActorOrdered: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct RegionActorOrdered {
    uint32_t mask{};
    uint8_t ammo{};
    int32_t flags{};
    uint16_t score{};
    uint8_t team{};
    uint32_t entityId{};
};
class ProbeBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaRegionActorOrdered(const RegionActorOrdered* base, const RegionActorOrdered* cur, size_t count, ProbeBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].mask != base[i].mask) { mask |= 1u << 0; }
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 1; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 2; }
        if (cur[i].score != base[i].score) { mask |= 1u << 3; }
        if (cur[i].team != base[i].team) { mask |= 1u << 4; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].mask), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].ammo), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].flags), 16);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].score), 4);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].team), 4);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].entityId), 8);
    }
    w.flush();
    return changed;
}

enum class CellMode : uint16_t {
    Trigger = 0,
    Pending = 4,
    None = 5,
    Reliable = 12,
    Queued = 8,
    Draining = 20,
    Awake = 24,
    Ready = 7,
    Duplicate = 16,
    Culled = 9,
    Ordered = 10,
    Dirty = 22,
    Unique = 13,
    Clean = 14,
    Static = 15,
    Evicted = 17,
    Locked = 18,
    Kinematic = 19,
    Lost = 21
};
inline const char* toString(CellMode v) {
    switch (v) {
        case CellMode::Trigger: return "Trigger";
        case CellMode::Pending: return "Pending";
        case CellMode::None: return "None";
        case CellMode::Reliable: return "Reliable";
        case CellMode::Queued: return "Queued";
        case CellMode::Draining: return "Draining";
        case CellMode::Awake: return "Awake";
        case CellMode::Ready: return "Ready";
        case CellMode::Duplicate: return "Duplicate";
        case CellMode::Culled: return "Culled";
        case CellMode::Ordered: return "Ordered";
        case CellMode::Dirty: return "Dirty";
        case CellMode::Unique: return "Unique";
        case CellMode::Clean: return "Clean";
        case CellMode::Static: return "Static";
        case CellMode::Evicted: return "Evicted";
        case CellMode::Locked: return "Locked";
        case CellMode::Kinematic: return "Kinematic";
        case CellMode::Lost: return "Lost";
    }
    return "?";
}

// SlotArenaPacked: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class SlotArenaPacked {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// EpochEntity: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct EpochEntity {
    uint8_t seq{};
    int32_t ping{};
    uint16_t health{};
    uint32_t anim{};
    int32_t state{};
};
class SlotBitSinkSparse {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaEpochEntity(const EpochEntity* base, const EpochEntity* cur, size_t count, SlotBitSinkSparse& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].seq != base[i].seq) { mask |= 1u << 0; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 1; }
        if (cur[i].health != base[i].health) { mask |= 1u << 2; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 3; }
        if (cur[i].state != base[i].state) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].seq), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].ping), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].health), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].anim), 16);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].state), 16);
    }
    w.flush();
    return changed;
}

// NodeFilter: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class NodeFilter {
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

// LaneVec: 3-component vector helpers.
struct LaneVec { float x, y, z; };
inline LaneVec operator+(LaneVec a, LaneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVec operator-(LaneVec a, LaneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVec operator*(LaneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVec a, LaneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVec cross(LaneVec a, LaneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVec a) { return std::sqrt(dot(a, a)); }
inline LaneVec normalize(LaneVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : LaneVec{0, 0, 0}; }
inline LaneVec lerp(LaneVec a, LaneVec b, float t) { return a + (b - a) * t; }

} // namespace ath::net
