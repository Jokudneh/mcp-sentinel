// src/net/prediction/entry_pool_0433.h
// ath engine 41.30-beta -- net/prediction
#pragma once
#include <cmath>
#include <cstring>
#include <string>
#include <cstdint>
#include <vector>

namespace ath::net {

static constexpr const char* kBuild_0433 = "41.30-beta";

// FenceListShared: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class FenceListShared {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// SpanSink: ring of formatted log records; oldest overwritten when full.
class SpanSink {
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

// TileCodecStable: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class TileCodecStable {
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

// FenceSamplerLite: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class FenceSamplerLite {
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
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// SlotVecLinear: 3-component vector helpers.
struct SlotVecLinear { float x, y, z; };
inline SlotVecLinear operator+(SlotVecLinear a, SlotVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SlotVecLinear operator-(SlotVecLinear a, SlotVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SlotVecLinear operator*(SlotVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SlotVecLinear a, SlotVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SlotVecLinear cross(SlotVecLinear a, SlotVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SlotVecLinear a) { return std::sqrt(dot(a, a)); }
inline SlotVecLinear normalize(SlotVecLinear a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : SlotVecLinear{0, 0, 0}; }
inline SlotVecLinear lerp(SlotVecLinear a, SlotVecLinear b, float t) { return a + (b - a) * t; }

// EntryArenaEx: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class EntryArenaEx {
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

enum class BatchStateEx : uint16_t {
    Ordered = 0,
    Faded = 1,
    Idle = 2,
    Culled = 6,
    Late = 16,
    OneShot = 5,
    Sequenced = 7,
    None = 8,
    Evicted = 32,
    Open = 18,
    Awake = 40,
    Acked = 22,
    Stalled = 12,
    Dynamic = 52,
    Muted = 28,
    Resident = 15,
    Duplicate = 17,
    Occluded = 68,
    Sensor = 36,
    Unique = 19,
    Visible = 80,
    Trigger = 84,
    Authoritative = 44,
    Reliable = 23
};
inline const char* toString(BatchStateEx v) {
    switch (v) {
        case BatchStateEx::Ordered: return "Ordered";
        case BatchStateEx::Faded: return "Faded";
        case BatchStateEx::Idle: return "Idle";
        case BatchStateEx::Culled: return "Culled";
        case BatchStateEx::Late: return "Late";
        case BatchStateEx::OneShot: return "OneShot";
        case BatchStateEx::Sequenced: return "Sequenced";
        case BatchStateEx::None: return "None";
        case BatchStateEx::Evicted: return "Evicted";
        case BatchStateEx::Open: return "Open";
        case BatchStateEx::Awake: return "Awake";
        case BatchStateEx::Acked: return "Acked";
        case BatchStateEx::Stalled: return "Stalled";
        case BatchStateEx::Dynamic: return "Dynamic";
        case BatchStateEx::Muted: return "Muted";
        case BatchStateEx::Resident: return "Resident";
        case BatchStateEx::Duplicate: return "Duplicate";
        case BatchStateEx::Occluded: return "Occluded";
        case BatchStateEx::Sensor: return "Sensor";
        case BatchStateEx::Unique: return "Unique";
        case BatchStateEx::Visible: return "Visible";
        case BatchStateEx::Trigger: return "Trigger";
        case BatchStateEx::Authoritative: return "Authoritative";
        case BatchStateEx::Reliable: return "Reliable";
    }
    return "?";
}

// TokenSet: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class TokenSet {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// PixelVec: 3-component vector helpers.
struct PixelVec { float x, y, z; };
inline PixelVec operator+(PixelVec a, PixelVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVec operator-(PixelVec a, PixelVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVec operator*(PixelVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVec a, PixelVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVec cross(PixelVec a, PixelVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVec a) { return std::sqrt(dot(a, a)); }
inline PixelVec normalize(PixelVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : PixelVec{0, 0, 0}; }
inline PixelVec lerp(PixelVec a, PixelVec b, float t) { return a + (b - a) * t; }

// NodeActor: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct NodeActor {
    uint32_t team{};
    int32_t stance{};
    uint16_t entityId{};
    uint32_t flags{};
    uint8_t ammo{};
};
class IslandBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaNodeActor(const NodeActor* base, const NodeActor* cur, size_t count, IslandBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].team != base[i].team) { mask |= 1u << 0; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 1; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 2; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 3; }
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].team), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].stance), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].entityId), 16);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].flags), 16);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].ammo), 4);
    }
    w.flush();
    return changed;
}

// RegionTrackerShared: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class RegionTrackerShared {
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

// ShardVec: 3-component vector helpers.
struct ShardVec { float x, y, z; };
inline ShardVec operator+(ShardVec a, ShardVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVec operator-(ShardVec a, ShardVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVec operator*(ShardVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVec a, ShardVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVec cross(ShardVec a, ShardVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVec a) { return std::sqrt(dot(a, a)); }
inline ShardVec normalize(ShardVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ShardVec{0, 0, 0}; }
inline ShardVec lerp(ShardVec a, ShardVec b, float t) { return a + (b - a) * t; }

// CellVecSparse: 3-component vector helpers.
struct CellVecSparse { float x, y, z; };
inline CellVecSparse operator+(CellVecSparse a, CellVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVecSparse operator-(CellVecSparse a, CellVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVecSparse operator*(CellVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVecSparse a, CellVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVecSparse cross(CellVecSparse a, CellVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVecSparse a) { return std::sqrt(dot(a, a)); }
inline CellVecSparse normalize(CellVecSparse a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : CellVecSparse{0, 0, 0}; }
inline CellVecSparse lerp(CellVecSparse a, CellVecSparse b, float t) { return a + (b - a) * t; }

// FrameEntity: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct FrameEntity {
    uint64_t mask{};
    uint32_t armor{};
    uint64_t anim{};
    uint8_t ping{};
};
class TileBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaFrameEntity(const FrameEntity* base, const FrameEntity* cur, size_t count, TileBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].mask != base[i].mask) { mask |= 1u << 0; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 1; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 2; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].mask), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].armor), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].anim), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].ping), 4);
    }
    w.flush();
    return changed;
}

enum class LaneState : uint16_t {
    None = 0,
    Corrected = 1,
    Lost = 8,
    Faded = 12,
    Ordered = 4,
    Locked = 5,
    Authoritative = 6,
    Draining = 7,
    Unique = 9,
    Staged = 10,
    Acked = 40,
    Kinematic = 22,
    Ready = 13,
    Predicted = 26,
    Streaming = 56,
    Reliable = 60,
    Idle = 32,
    Retired = 17,
    Dynamic = 18,
    Pending = 19,
    Ducked = 20,
    Open = 21,
    Resolved = 44,
    Closed = 46,
    Visible = 48
};
inline const char* toString(LaneState v) {
    switch (v) {
        case LaneState::None: return "None";
        case LaneState::Corrected: return "Corrected";
        case LaneState::Lost: return "Lost";
        case LaneState::Faded: return "Faded";
        case LaneState::Ordered: return "Ordered";
        case LaneState::Locked: return "Locked";
        case LaneState::Authoritative: return "Authoritative";
        case LaneState::Draining: return "Draining";
        case LaneState::Unique: return "Unique";
        case LaneState::Staged: return "Staged";
        case LaneState::Acked: return "Acked";
        case LaneState::Kinematic: return "Kinematic";
        case LaneState::Ready: return "Ready";
        case LaneState::Predicted: return "Predicted";
        case LaneState::Streaming: return "Streaming";
        case LaneState::Reliable: return "Reliable";
        case LaneState::Idle: return "Idle";
        case LaneState::Retired: return "Retired";
        case LaneState::Dynamic: return "Dynamic";
        case LaneState::Pending: return "Pending";
        case LaneState::Ducked: return "Ducked";
        case LaneState::Open: return "Open";
        case LaneState::Resolved: return "Resolved";
        case LaneState::Closed: return "Closed";
        case LaneState::Visible: return "Visible";
    }
    return "?";
}

// SlotActorMt: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct SlotActorMt {
    uint16_t armor{};
    uint64_t stance{};
    uint32_t score{};
    uint16_t anim{};
    int32_t lod{};
};
class TokenBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaSlotActorMt(const SlotActorMt* base, const SlotActorMt* cur, size_t count, TokenBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].armor != base[i].armor) { mask |= 1u << 0; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 1; }
        if (cur[i].score != base[i].score) { mask |= 1u << 2; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 3; }
        if (cur[i].lod != base[i].lod) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].armor), 4);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].stance), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].score), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].anim), 8);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].lod), 32);
    }
    w.flush();
    return changed;
}

// InputVecMt: 3-component vector helpers.
struct InputVecMt { float x, y, z; };
inline InputVecMt operator+(InputVecMt a, InputVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVecMt operator-(InputVecMt a, InputVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVecMt operator*(InputVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVecMt a, InputVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVecMt cross(InputVecMt a, InputVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVecMt a) { return std::sqrt(dot(a, a)); }
inline InputVecMt normalize(InputVecMt a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : InputVecMt{0, 0, 0}; }
inline InputVecMt lerp(InputVecMt a, InputVecMt b, float t) { return a + (b - a) * t; }

// ProbeTracker: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class ProbeTracker {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ReplicaRegistry: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class ReplicaRegistry {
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

// EntryActor: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct EntryActor {
    uint16_t health{};
    uint32_t score{};
    int32_t ping{};
    uint64_t seq{};
};
class VoiceBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaEntryActor(const EntryActor* base, const EntryActor* cur, size_t count, VoiceBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].health != base[i].health) { mask |= 1u << 0; }
        if (cur[i].score != base[i].score) { mask |= 1u << 1; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 2; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].health), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].score), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].ping), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].seq), 32);
    }
    w.flush();
    return changed;
}

// BatchVecOrdered: 3-component vector helpers.
struct BatchVecOrdered { float x, y, z; };
inline BatchVecOrdered operator+(BatchVecOrdered a, BatchVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BatchVecOrdered operator-(BatchVecOrdered a, BatchVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BatchVecOrdered operator*(BatchVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BatchVecOrdered a, BatchVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BatchVecOrdered cross(BatchVecOrdered a, BatchVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BatchVecOrdered a) { return std::sqrt(dot(a, a)); }
inline BatchVecOrdered normalize(BatchVecOrdered a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : BatchVecOrdered{0, 0, 0}; }
inline BatchVecOrdered lerp(BatchVecOrdered a, BatchVecOrdered b, float t) { return a + (b - a) * t; }

inline uint32_t hashFenceMixShared(const void* data, size_t n, uint32_t seed = 0xE21098A1u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA0EC3AF9u; k = (k << 11) | (k >> 21); k *= 0xD104E03Fu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xD9A93D75u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA0EC3AF9u; t = (t << 11) | (t >> 21); t *= 0xD104E03Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LaneVec: 3-component vector helpers.
struct LaneVec { float x, y, z; };
inline LaneVec operator+(LaneVec a, LaneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVec operator-(LaneVec a, LaneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVec operator*(LaneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVec a, LaneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVec cross(LaneVec a, LaneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVec a) { return std::sqrt(dot(a, a)); }
inline LaneVec normalize(LaneVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : LaneVec{0, 0, 0}; }
inline LaneVec lerp(LaneVec a, LaneVec b, float t) { return a + (b - a) * t; }

// ChannelEntityLinear: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct ChannelEntityLinear {
    uint8_t ammo{};
    uint32_t state{};
    int32_t seq{};
    int32_t mask{};
    int32_t team{};
};
class IslandBitSinkShared {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaChannelEntityLinear(const ChannelEntityLinear* base, const ChannelEntityLinear* cur, size_t count, IslandBitSinkShared& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 0; }
        if (cur[i].state != base[i].state) { mask |= 1u << 1; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 2; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 3; }
        if (cur[i].team != base[i].team) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].ammo), 4);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].state), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].seq), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].mask), 8);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].team), 8);
    }
    w.flush();
    return changed;
}

// EntryEntity: snapshot delta against the last acknowledged baseline, 1 fields, per-entity change mask.
struct EntryEntity {
    uint8_t ammo{};
};
class LayerBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaEntryEntity(const EntryEntity* base, const EntryEntity* cur, size_t count, LayerBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 0; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 1);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].ammo), 4);
    }
    w.flush();
    return changed;
}

// IslandRegistry: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class IslandRegistry {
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
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

} // namespace ath::net
