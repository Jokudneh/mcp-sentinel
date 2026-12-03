// src/net/prediction/voice_map_06c6.cpp
// ath engine 41.30-beta -- net/prediction
#include <cstdint>
#include <condition_variable>
#include <atomic>
#include <string>
#include <thread>
#include <vector>
#include <utility>
#include <cstddef>
#include <cmath>
#include <mutex>

namespace ath::net {

static constexpr const char* kBuild_06c6 = "41.30-beta";

// TileQueue: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class TileQueue {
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

// PixelSinkSparse: ring of formatted log records; oldest overwritten when full.
class PixelSinkSparse {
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

// PacketMixer: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class PacketMixer {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ContactActorEx: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct ContactActorEx {
    int32_t score{};
    int32_t state{};
    uint32_t entityId{};
    uint64_t lod{};
};
class HandleBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaContactActorEx(const ContactActorEx* base, const ContactActorEx* cur, size_t count, HandleBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].score != base[i].score) { mask |= 1u << 0; }
        if (cur[i].state != base[i].state) { mask |= 1u << 1; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 2; }
        if (cur[i].lod != base[i].lod) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].score), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].state), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].entityId), 16);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].lod), 32);
    }
    w.flush();
    return changed;
}

// ProbeVecLinear: 3-component vector helpers.
struct ProbeVecLinear { float x, y, z; };
inline ProbeVecLinear operator+(ProbeVecLinear a, ProbeVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ProbeVecLinear operator-(ProbeVecLinear a, ProbeVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ProbeVecLinear operator*(ProbeVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ProbeVecLinear a, ProbeVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ProbeVecLinear cross(ProbeVecLinear a, ProbeVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ProbeVecLinear a) { return std::sqrt(dot(a, a)); }
inline ProbeVecLinear normalize(ProbeVecLinear a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ProbeVecLinear{0, 0, 0}; }
inline ProbeVecLinear lerp(ProbeVecLinear a, ProbeVecLinear b, float t) { return a + (b - a) * t; }

// FenceActor: snapshot delta against the last acknowledged baseline, 3 fields, per-entity change mask.
struct FenceActor {
    int32_t score{};
    int32_t flags{};
    uint16_t weapon{};
};
class FenceBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaFenceActor(const FenceActor* base, const FenceActor* cur, size_t count, FenceBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].score != base[i].score) { mask |= 1u << 0; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 1; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 2; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 3);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].score), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].flags), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].weapon), 16);
    }
    w.flush();
    return changed;
}

// NodeActorSparse: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct NodeActorSparse {
    int32_t armor{};
    uint32_t seq{};
    int32_t stance{};
    uint16_t ping{};
};
class TokenBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaNodeActorSparse(const NodeActorSparse* base, const NodeActorSparse* cur, size_t count, TokenBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].armor != base[i].armor) { mask |= 1u << 0; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 1; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 2; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].armor), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].seq), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].stance), 16);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].ping), 8);
    }
    w.flush();
    return changed;
}

// BucketVecLinear: 3-component vector helpers.
struct BucketVecLinear { float x, y, z; };
inline BucketVecLinear operator+(BucketVecLinear a, BucketVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BucketVecLinear operator-(BucketVecLinear a, BucketVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BucketVecLinear operator*(BucketVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BucketVecLinear a, BucketVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BucketVecLinear cross(BucketVecLinear a, BucketVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BucketVecLinear a) { return std::sqrt(dot(a, a)); }
inline BucketVecLinear normalize(BucketVecLinear a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BucketVecLinear{0, 0, 0}; }
inline BucketVecLinear lerp(BucketVecLinear a, BucketVecLinear b, float t) { return a + (b - a) * t; }

// IslandVec: 3-component vector helpers.
struct IslandVec { float x, y, z; };
inline IslandVec operator+(IslandVec a, IslandVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVec operator-(IslandVec a, IslandVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVec operator*(IslandVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVec a, IslandVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVec cross(IslandVec a, IslandVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVec a) { return std::sqrt(dot(a, a)); }
inline IslandVec normalize(IslandVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : IslandVec{0, 0, 0}; }
inline IslandVec lerp(IslandVec a, IslandVec b, float t) { return a + (b - a) * t; }

// SocketActorStable: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct SocketActorStable {
    uint8_t health{};
    uint8_t team{};
    uint64_t stance{};
    int32_t ammo{};
    uint32_t lod{};
};
class SlotBitSinkStable {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaSocketActorStable(const SocketActorStable* base, const SocketActorStable* cur, size_t count, SlotBitSinkStable& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].health != base[i].health) { mask |= 1u << 0; }
        if (cur[i].team != base[i].team) { mask |= 1u << 1; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 2; }
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 3; }
        if (cur[i].lod != base[i].lod) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].health), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].team), 4);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].stance), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].ammo), 8);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].lod), 16);
    }
    w.flush();
    return changed;
}

// TokenVecEx: 3-component vector helpers.
struct TokenVecEx { float x, y, z; };
inline TokenVecEx operator+(TokenVecEx a, TokenVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TokenVecEx operator-(TokenVecEx a, TokenVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TokenVecEx operator*(TokenVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TokenVecEx a, TokenVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TokenVecEx cross(TokenVecEx a, TokenVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TokenVecEx a) { return std::sqrt(dot(a, a)); }
inline TokenVecEx normalize(TokenVecEx a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : TokenVecEx{0, 0, 0}; }
inline TokenVecEx lerp(TokenVecEx a, TokenVecEx b, float t) { return a + (b - a) * t; }

// PacketEntity: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct PacketEntity {
    uint64_t anim{};
    uint64_t entityId{};
    uint8_t seq{};
    uint32_t flags{};
    int32_t tick{};
};
class BucketBitSinkStable {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaPacketEntity(const PacketEntity* base, const PacketEntity* cur, size_t count, BucketBitSinkStable& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].anim != base[i].anim) { mask |= 1u << 0; }
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 1; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 2; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 3; }
        if (cur[i].tick != base[i].tick) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].anim), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].entityId), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].seq), 4);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].flags), 32);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].tick), 32);
    }
    w.flush();
    return changed;
}

// BatchVecPacked: 3-component vector helpers.
struct BatchVecPacked { float x, y, z; };
inline BatchVecPacked operator+(BatchVecPacked a, BatchVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BatchVecPacked operator-(BatchVecPacked a, BatchVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BatchVecPacked operator*(BatchVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BatchVecPacked a, BatchVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BatchVecPacked cross(BatchVecPacked a, BatchVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BatchVecPacked a) { return std::sqrt(dot(a, a)); }
inline BatchVecPacked normalize(BatchVecPacked a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BatchVecPacked{0, 0, 0}; }
inline BatchVecPacked lerp(BatchVecPacked a, BatchVecPacked b, float t) { return a + (b - a) * t; }

// LayerVec: 3-component vector helpers.
struct LayerVec { float x, y, z; };
inline LayerVec operator+(LayerVec a, LayerVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVec operator-(LayerVec a, LayerVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVec operator*(LayerVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVec a, LayerVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVec cross(LayerVec a, LayerVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVec a) { return std::sqrt(dot(a, a)); }
inline LayerVec normalize(LayerVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : LayerVec{0, 0, 0}; }
inline LayerVec lerp(LayerVec a, LayerVec b, float t) { return a + (b - a) * t; }

// ReplicaEntityEx: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct ReplicaEntityEx {
    uint64_t health{};
    uint16_t mask{};
    uint64_t ammo{};
    uint8_t armor{};
};
class RegionBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaReplicaEntityEx(const ReplicaEntityEx* base, const ReplicaEntityEx* cur, size_t count, RegionBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].health != base[i].health) { mask |= 1u << 0; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 1; }
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 2; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].health), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].mask), 4);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].ammo), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].armor), 4);
    }
    w.flush();
    return changed;
}

// TicketStreamSparse: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class TicketStreamSparse {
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
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// PacketVec: 3-component vector helpers.
struct PacketVec { float x, y, z; };
inline PacketVec operator+(PacketVec a, PacketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PacketVec operator-(PacketVec a, PacketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PacketVec operator*(PacketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PacketVec a, PacketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PacketVec cross(PacketVec a, PacketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PacketVec a) { return std::sqrt(dot(a, a)); }
inline PacketVec normalize(PacketVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : PacketVec{0, 0, 0}; }
inline PacketVec lerp(PacketVec a, PacketVec b, float t) { return a + (b - a) * t; }

// EpochVec: 3-component vector helpers.
struct EpochVec { float x, y, z; };
inline EpochVec operator+(EpochVec a, EpochVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EpochVec operator-(EpochVec a, EpochVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EpochVec operator*(EpochVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EpochVec a, EpochVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EpochVec cross(EpochVec a, EpochVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EpochVec a) { return std::sqrt(dot(a, a)); }
inline EpochVec normalize(EpochVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : EpochVec{0, 0, 0}; }
inline EpochVec lerp(EpochVec a, EpochVec b, float t) { return a + (b - a) * t; }

// PixelTable: reflected CRC table for polynomial 0xBA2D6211.
static const uint32_t kPixelTable[256] = {
    0x00000000u, 0x47BC4F37u, 0x8F789E6Eu, 0xC8C4D159u, 0x6AABF8FFu, 0x2D17B7C8u,
    0xE5D36691u, 0xA26F29A6u, 0xD557F1FEu, 0x92EBBEC9u, 0x5A2F6F90u, 0x1D9320A7u,
    0xBFFC0901u, 0xF8404636u, 0x3084976Fu, 0x7738D858u, 0xDEF527DFu, 0x994968E8u,
    0x518DB9B1u, 0x1631F686u, 0xB45EDF20u, 0xF3E29017u, 0x3B26414Eu, 0x7C9A0E79u,
    0x0BA2D621u, 0x4C1E9916u, 0x84DA484Fu, 0xC3660778u, 0x61092EDEu, 0x26B561E9u,
    0xEE71B0B0u, 0xA9CDFF87u, 0xC9B08B9Du, 0x8E0CC4AAu, 0x46C815F3u, 0x01745AC4u,
    0xA31B7362u, 0xE4A73C55u, 0x2C63ED0Cu, 0x6BDFA23Bu, 0x1CE77A63u, 0x5B5B3554u,
    0x939FE40Du, 0xD423AB3Au, 0x764C829Cu, 0x31F0CDABu, 0xF9341CF2u, 0xBE8853C5u,
    0x1745AC42u, 0x50F9E375u, 0x983D322Cu, 0xDF817D1Bu, 0x7DEE54BDu, 0x3A521B8Au,
    0xF296CAD3u, 0xB52A85E4u, 0xC2125DBCu, 0x85AE128Bu, 0x4D6AC3D2u, 0x0AD68CE5u,
    0xA8B9A543u, 0xEF05EA74u, 0x27C13B2Du, 0x607D741Au, 0xE73BD319u, 0xA0879C2Eu,
    0x68434D77u, 0x2FFF0240u, 0x8D902BE6u, 0xCA2C64D1u, 0x02E8B588u, 0x4554FABFu,
    0x326C22E7u, 0x75D06DD0u, 0xBD14BC89u, 0xFAA8F3BEu, 0x58C7DA18u, 0x1F7B952Fu,
    0xD7BF4476u, 0x90030B41u, 0x39CEF4C6u, 0x7E72BBF1u, 0xB6B66AA8u, 0xF10A259Fu,
    0x53650C39u, 0x14D9430Eu, 0xDC1D9257u, 0x9BA1DD60u, 0xEC990538u, 0xAB254A0Fu,
    0x63E19B56u, 0x245DD461u, 0x8632FDC7u, 0xC18EB2F0u, 0x094A63A9u, 0x4EF62C9Eu,
    0x2E8B5884u, 0x693717B3u, 0xA1F3C6EAu, 0xE64F89DDu, 0x4420A07Bu, 0x039CEF4Cu,
    0xCB583E15u, 0x8CE47122u, 0xFBDCA97Au, 0xBC60E64Du, 0x74A43714u, 0x33187823u,
    0x91775185u, 0xD6CB1EB2u, 0x1E0FCFEBu, 0x59B380DCu, 0xF07E7F5Bu, 0xB7C2306Cu,
    0x7F06E135u, 0x38BAAE02u, 0x9AD587A4u, 0xDD69C893u, 0x15AD19CAu, 0x521156FDu,
    0x25298EA5u, 0x6295C192u, 0xAA5110CBu, 0xEDED5FFCu, 0x4F82765Au, 0x083E396Du,
    0xC0FAE834u, 0x8746A703u, 0xBA2D6211u, 0xFD912D26u, 0x3555FC7Fu, 0x72E9B348u,
    0xD0869AEEu, 0x973AD5D9u, 0x5FFE0480u, 0x18424BB7u, 0x6F7A93EFu, 0x28C6DCD8u,
    0xE0020D81u, 0xA7BE42B6u, 0x05D16B10u, 0x426D2427u, 0x8AA9F57Eu, 0xCD15BA49u,
    0x64D845CEu, 0x23640AF9u, 0xEBA0DBA0u, 0xAC1C9497u, 0x0E73BD31u, 0x49CFF206u,
    0x810B235Fu, 0xC6B76C68u, 0xB18FB430u, 0xF633FB07u, 0x3EF72A5Eu, 0x794B6569u,
    0xDB244CCFu, 0x9C9803F8u, 0x545CD2A1u, 0x13E09D96u, 0x739DE98Cu, 0x3421A6BBu,
    0xFCE577E2u, 0xBB5938D5u, 0x19361173u, 0x5E8A5E44u, 0x964E8F1Du, 0xD1F2C02Au,
    0xA6CA1872u, 0xE1765745u, 0x29B2861Cu, 0x6E0EC92Bu, 0xCC61E08Du, 0x8BDDAFBAu,
    0x43197EE3u, 0x04A531D4u, 0xAD68CE53u, 0xEAD48164u, 0x2210503Du, 0x65AC1F0Au,
    0xC7C336ACu, 0x807F799Bu, 0x48BBA8C2u, 0x0F07E7F5u, 0x783F3FADu, 0x3F83709Au,
    0xF747A1C3u, 0xB0FBEEF4u, 0x1294C752u, 0x55288865u, 0x9DEC593Cu, 0xDA50160Bu,
    0x5D16B108u, 0x1AAAFE3Fu, 0xD26E2F66u, 0x95D26051u, 0x37BD49F7u, 0x700106C0u,
    0xB8C5D799u, 0xFF7998AEu, 0x884140F6u, 0xCFFD0FC1u, 0x0739DE98u, 0x408591AFu,
    0xE2EAB809u, 0xA556F73Eu, 0x6D922667u, 0x2A2E6950u, 0x83E396D7u, 0xC45FD9E0u,
    0x0C9B08B9u, 0x4B27478Eu, 0xE9486E28u, 0xAEF4211Fu, 0x6630F046u, 0x218CBF71u,
    0x56B46729u, 0x1108281Eu, 0xD9CCF947u, 0x9E70B670u, 0x3C1F9FD6u, 0x7BA3D0E1u,
    0xB36701B8u, 0xF4DB4E8Fu, 0x94A63A95u, 0xD31A75A2u, 0x1BDEA4FBu, 0x5C62EBCCu,
    0xFE0DC26Au, 0xB9B18D5Du, 0x71755C04u, 0x36C91333u, 0x41F1CB6Bu, 0x064D845Cu,
    0xCE895505u, 0x89351A32u, 0x2B5A3394u, 0x6CE67CA3u, 0xA422ADFAu, 0xE39EE2CDu,
    0x4A531D4Au, 0x0DEF527Du, 0xC52B8324u, 0x8297CC13u, 0x20F8E5B5u, 0x6744AA82u,
    0xAF807BDBu, 0xE83C34ECu, 0x9F04ECB4u, 0xD8B8A383u, 0x107C72DAu, 0x57C03DEDu,
    0xF5AF144Bu, 0xB2135B7Cu, 0x7AD78A25u, 0x3D6BC512u,
};
inline uint32_t crcPixelTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPixelTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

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

// LayerVecOrdered: 3-component vector helpers.
struct LayerVecOrdered { float x, y, z; };
inline LayerVecOrdered operator+(LayerVecOrdered a, LayerVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVecOrdered operator-(LayerVecOrdered a, LayerVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVecOrdered operator*(LayerVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVecOrdered a, LayerVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVecOrdered cross(LayerVecOrdered a, LayerVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVecOrdered a) { return std::sqrt(dot(a, a)); }
inline LayerVecOrdered normalize(LayerVecOrdered a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : LayerVecOrdered{0, 0, 0}; }
inline LayerVecOrdered lerp(LayerVecOrdered a, LayerVecOrdered b, float t) { return a + (b - a) * t; }

// ChannelVecFast: 3-component vector helpers.
struct ChannelVecFast { float x, y, z; };
inline ChannelVecFast operator+(ChannelVecFast a, ChannelVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVecFast operator-(ChannelVecFast a, ChannelVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVecFast operator*(ChannelVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVecFast a, ChannelVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVecFast cross(ChannelVecFast a, ChannelVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVecFast a) { return std::sqrt(dot(a, a)); }
inline ChannelVecFast normalize(ChannelVecFast a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ChannelVecFast{0, 0, 0}; }
inline ChannelVecFast lerp(ChannelVecFast a, ChannelVecFast b, float t) { return a + (b - a) * t; }

// EntrySamplerDense: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class EntrySamplerDense {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// TicketEntityEx: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct TicketEntityEx {
    uint64_t tick{};
    uint16_t stance{};
    uint32_t lod{};
    uint16_t score{};
    uint64_t ammo{};
    uint32_t weapon{};
};
class LaneBitSinkDense {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaTicketEntityEx(const TicketEntityEx* base, const TicketEntityEx* cur, size_t count, LaneBitSinkDense& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].tick != base[i].tick) { mask |= 1u << 0; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 1; }
        if (cur[i].lod != base[i].lod) { mask |= 1u << 2; }
        if (cur[i].score != base[i].score) { mask |= 1u << 3; }
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 4; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].tick), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].stance), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].lod), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].score), 8);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].ammo), 32);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].weapon), 8);
    }
    w.flush();
    return changed;
}

// PacketVecLocal: 3-component vector helpers.
struct PacketVecLocal { float x, y, z; };
inline PacketVecLocal operator+(PacketVecLocal a, PacketVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PacketVecLocal operator-(PacketVecLocal a, PacketVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PacketVecLocal operator*(PacketVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PacketVecLocal a, PacketVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PacketVecLocal cross(PacketVecLocal a, PacketVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PacketVecLocal a) { return std::sqrt(dot(a, a)); }
inline PacketVecLocal normalize(PacketVecLocal a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : PacketVecLocal{0, 0, 0}; }
inline PacketVecLocal lerp(PacketVecLocal a, PacketVecLocal b, float t) { return a + (b - a) * t; }

// EpochVecOrdered: 3-component vector helpers.
struct EpochVecOrdered { float x, y, z; };
inline EpochVecOrdered operator+(EpochVecOrdered a, EpochVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EpochVecOrdered operator-(EpochVecOrdered a, EpochVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EpochVecOrdered operator*(EpochVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EpochVecOrdered a, EpochVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EpochVecOrdered cross(EpochVecOrdered a, EpochVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EpochVecOrdered a) { return std::sqrt(dot(a, a)); }
inline EpochVecOrdered normalize(EpochVecOrdered a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : EpochVecOrdered{0, 0, 0}; }
inline EpochVecOrdered lerp(EpochVecOrdered a, EpochVecOrdered b, float t) { return a + (b - a) * t; }

// InputVecFast: 3-component vector helpers.
struct InputVecFast { float x, y, z; };
inline InputVecFast operator+(InputVecFast a, InputVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVecFast operator-(InputVecFast a, InputVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVecFast operator*(InputVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVecFast a, InputVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVecFast cross(InputVecFast a, InputVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVecFast a) { return std::sqrt(dot(a, a)); }
inline InputVecFast normalize(InputVecFast a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : InputVecFast{0, 0, 0}; }
inline InputVecFast lerp(InputVecFast a, InputVecFast b, float t) { return a + (b - a) * t; }

// RegionTable: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class RegionTable {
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
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

inline uint32_t hashFrameMix(const void* data, size_t n, uint32_t seed = 0xB194C605u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x44C879C5u; k = (k << 15) | (k >> 17); k *= 0xDC5F7DBDu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x8EE18942u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x44C879C5u; t = (t << 15) | (t >> 17); t *= 0xDC5F7DBDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FenceSink: ring of formatted log records; oldest overwritten when full.
class FenceSink {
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

} // namespace ath::net
