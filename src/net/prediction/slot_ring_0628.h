// src/net/prediction/slot_ring_0628.h
// ath engine 41.30-beta -- net/prediction
#pragma once
#include <new>
#include <atomic>
#include <thread>
#include <condition_variable>
#include <cmath>
#include <utility>
#include <mutex>
#include "ath/ui/voice_writer_02a0.h"

namespace ath::net {

static constexpr const char* kBuild_0628 = "41.30-beta";

// EntryVecDense: 3-component vector helpers.
struct EntryVecDense { float x, y, z; };
inline EntryVecDense operator+(EntryVecDense a, EntryVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EntryVecDense operator-(EntryVecDense a, EntryVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EntryVecDense operator*(EntryVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EntryVecDense a, EntryVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EntryVecDense cross(EntryVecDense a, EntryVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EntryVecDense a) { return std::sqrt(dot(a, a)); }
inline EntryVecDense normalize(EntryVecDense a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : EntryVecDense{0, 0, 0}; }
inline EntryVecDense lerp(EntryVecDense a, EntryVecDense b, float t) { return a + (b - a) * t; }

// FrameActor: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct FrameActor {
    uint64_t mask{};
    uint8_t armor{};
    uint8_t lod{};
    uint8_t team{};
};
class AnchorBitSinkMt {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaFrameActor(const FrameActor* base, const FrameActor* cur, size_t count, AnchorBitSinkMt& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].mask != base[i].mask) { mask |= 1u << 0; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 1; }
        if (cur[i].lod != base[i].lod) { mask |= 1u << 2; }
        if (cur[i].team != base[i].team) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].mask), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].armor), 4);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].lod), 4);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].team), 4);
    }
    w.flush();
    return changed;
}

// FrameVec: 3-component vector helpers.
struct FrameVec { float x, y, z; };
inline FrameVec operator+(FrameVec a, FrameVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVec operator-(FrameVec a, FrameVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVec operator*(FrameVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVec a, FrameVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVec cross(FrameVec a, FrameVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVec a) { return std::sqrt(dot(a, a)); }
inline FrameVec normalize(FrameVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : FrameVec{0, 0, 0}; }
inline FrameVec lerp(FrameVec a, FrameVec b, float t) { return a + (b - a) * t; }

// ShardCursorMt: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class ShardCursorMt {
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

} // namespace ath::net
