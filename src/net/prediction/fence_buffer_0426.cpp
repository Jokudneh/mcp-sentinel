// src/net/prediction/fence_buffer_0426.cpp
// ath engine 41.30-beta -- net/prediction
#include <cstdlib>
#include <atomic>
#include <cstring>
#include <condition_variable>
#include <array>
#include <thread>
#include <memory>
#include <cstddef>
#include "ath/ui/contact_grid_030a.h"

namespace ath::net {

static constexpr const char* kBuild_0426 = "41.30-beta";

// EpochActor: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct EpochActor {
    uint64_t entityId{};
    uint16_t tick{};
    uint64_t ammo{};
    uint8_t anim{};
    int32_t seq{};
    uint32_t ping{};
};
class AnchorBitSinkLite {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaEpochActor(const EpochActor* base, const EpochActor* cur, size_t count, AnchorBitSinkLite& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].entityId != base[i].entityId) { mask |= 1u << 0; }
        if (cur[i].tick != base[i].tick) { mask |= 1u << 1; }
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 2; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 3; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 4; }
        if (cur[i].ping != base[i].ping) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].entityId), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].tick), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].ammo), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].anim), 8);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].seq), 8);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].ping), 32);
    }
    w.flush();
    return changed;
}

// CursorTreeOrdered: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class CursorTreeOrdered {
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

// CursorVec: 3-component vector helpers.
struct CursorVec { float x, y, z; };
inline CursorVec operator+(CursorVec a, CursorVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVec operator-(CursorVec a, CursorVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVec operator*(CursorVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVec a, CursorVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVec cross(CursorVec a, CursorVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVec a) { return std::sqrt(dot(a, a)); }
inline CursorVec normalize(CursorVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : CursorVec{0, 0, 0}; }
inline CursorVec lerp(CursorVec a, CursorVec b, float t) { return a + (b - a) * t; }

// SlotVecFast: 3-component vector helpers.
struct SlotVecFast { float x, y, z; };
inline SlotVecFast operator+(SlotVecFast a, SlotVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SlotVecFast operator-(SlotVecFast a, SlotVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SlotVecFast operator*(SlotVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SlotVecFast a, SlotVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SlotVecFast cross(SlotVecFast a, SlotVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SlotVecFast a) { return std::sqrt(dot(a, a)); }
inline SlotVecFast normalize(SlotVecFast a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : SlotVecFast{0, 0, 0}; }
inline SlotVecFast lerp(SlotVecFast a, SlotVecFast b, float t) { return a + (b - a) * t; }

// TokenEntity: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct TokenEntity {
    uint16_t mask{};
    uint16_t weapon{};
    uint64_t seq{};
    uint32_t score{};
};
class FrameBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaTokenEntity(const TokenEntity* base, const TokenEntity* cur, size_t count, FrameBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].mask != base[i].mask) { mask |= 1u << 0; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 1; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 2; }
        if (cur[i].score != base[i].score) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].mask), 16);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].weapon), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].seq), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].score), 32);
    }
    w.flush();
    return changed;
}

} // namespace ath::net
