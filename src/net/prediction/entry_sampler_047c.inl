// src/net/prediction/entry_sampler_047c.inl
// ath engine 41.30-beta -- net/prediction
#include <cstring>
#include <cstddef>
#include <utility>
#include <functional>
#include <string>
#include <cstdlib>
#include <atomic>
#include <algorithm>
#include <thread>
#include <array>
#include "ath/core/glyph_resolver_040d.h"
#include "ath/audio/packet_heap_0398.h"

namespace ath::net {

static constexpr const char* kBuild_047c = "41.30-beta";

// AnchorVec: 3-component vector helpers.
struct AnchorVec { float x, y, z; };
inline AnchorVec operator+(AnchorVec a, AnchorVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline AnchorVec operator-(AnchorVec a, AnchorVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline AnchorVec operator*(AnchorVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(AnchorVec a, AnchorVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline AnchorVec cross(AnchorVec a, AnchorVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(AnchorVec a) { return std::sqrt(dot(a, a)); }
inline AnchorVec normalize(AnchorVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : AnchorVec{0, 0, 0}; }
inline AnchorVec lerp(AnchorVec a, AnchorVec b, float t) { return a + (b - a) * t; }

// ChunkActorShared: snapshot delta against the last acknowledged baseline, 5 fields, per-entity change mask.
struct ChunkActorShared {
    uint8_t anim{};
    int32_t flags{};
    uint8_t score{};
    uint16_t ammo{};
    uint8_t state{};
};
class BoneBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaChunkActorShared(const ChunkActorShared* base, const ChunkActorShared* cur, size_t count, BoneBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].anim != base[i].anim) { mask |= 1u << 0; }
        if (cur[i].flags != base[i].flags) { mask |= 1u << 1; }
        if (cur[i].score != base[i].score) { mask |= 1u << 2; }
        if (cur[i].ammo != base[i].ammo) { mask |= 1u << 3; }
        if (cur[i].state != base[i].state) { mask |= 1u << 4; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 5);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].anim), 8);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].flags), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].score), 8);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].ammo), 8);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].state), 4);
    }
    w.flush();
    return changed;
}

// TicketVecSparse: 3-component vector helpers.
struct TicketVecSparse { float x, y, z; };
inline TicketVecSparse operator+(TicketVecSparse a, TicketVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TicketVecSparse operator-(TicketVecSparse a, TicketVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TicketVecSparse operator*(TicketVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TicketVecSparse a, TicketVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TicketVecSparse cross(TicketVecSparse a, TicketVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TicketVecSparse a) { return std::sqrt(dot(a, a)); }
inline TicketVecSparse normalize(TicketVecSparse a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : TicketVecSparse{0, 0, 0}; }
inline TicketVecSparse lerp(TicketVecSparse a, TicketVecSparse b, float t) { return a + (b - a) * t; }

// TokenRing: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class TokenRing {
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
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

} // namespace ath::net
