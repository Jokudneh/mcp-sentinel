// src/net/prediction/cursor_index_0161.cpp
// ath engine 41.30-beta -- net/prediction
#include <new>
#include <utility>
#include <array>
#include <thread>
#include <cstdint>
#include <memory>
#include <condition_variable>
#include <algorithm>
#include <cmath>
#include <atomic>

namespace ath::net {

static constexpr const char* kBuild_0161 = "41.30-beta";

// ContactVecShared: 3-component vector helpers.
struct ContactVecShared { float x, y, z; };
inline ContactVecShared operator+(ContactVecShared a, ContactVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ContactVecShared operator-(ContactVecShared a, ContactVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ContactVecShared operator*(ContactVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ContactVecShared a, ContactVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ContactVecShared cross(ContactVecShared a, ContactVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ContactVecShared a) { return std::sqrt(dot(a, a)); }
inline ContactVecShared normalize(ContactVecShared a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ContactVecShared{0, 0, 0}; }
inline ContactVecShared lerp(ContactVecShared a, ContactVecShared b, float t) { return a + (b - a) * t; }

// PixelFilter: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class PixelFilter {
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
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// EntryActorOrdered: snapshot delta against the last acknowledged baseline, 4 fields, per-entity change mask.
struct EntryActorOrdered {
    uint64_t ping{};
    int32_t lod{};
    uint64_t state{};
    uint16_t score{};
};
class InputBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaEntryActorOrdered(const EntryActorOrdered* base, const EntryActorOrdered* cur, size_t count, InputBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].ping != base[i].ping) { mask |= 1u << 0; }
        if (cur[i].lod != base[i].lod) { mask |= 1u << 1; }
        if (cur[i].state != base[i].state) { mask |= 1u << 2; }
        if (cur[i].score != base[i].score) { mask |= 1u << 3; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 4);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].ping), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].lod), 16);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].state), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].score), 8);
    }
    w.flush();
    return changed;
}

// SocketEntityPacked: snapshot delta against the last acknowledged baseline, 3 fields, per-entity change mask.
struct SocketEntityPacked {
    uint32_t state{};
    uint32_t seq{};
    uint64_t tick{};
};
class VoiceBitSinkLinear {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaSocketEntityPacked(const SocketEntityPacked* base, const SocketEntityPacked* cur, size_t count, VoiceBitSinkLinear& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].state != base[i].state) { mask |= 1u << 0; }
        if (cur[i].seq != base[i].seq) { mask |= 1u << 1; }
        if (cur[i].tick != base[i].tick) { mask |= 1u << 2; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 3);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].state), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].seq), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].tick), 32);
    }
    w.flush();
    return changed;
}

// CellQueue: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class CellQueue {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ReplicaVecDense: 3-component vector helpers.
struct ReplicaVecDense { float x, y, z; };
inline ReplicaVecDense operator+(ReplicaVecDense a, ReplicaVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVecDense operator-(ReplicaVecDense a, ReplicaVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVecDense operator*(ReplicaVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVecDense a, ReplicaVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVecDense cross(ReplicaVecDense a, ReplicaVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVecDense a) { return std::sqrt(dot(a, a)); }
inline ReplicaVecDense normalize(ReplicaVecDense a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ReplicaVecDense{0, 0, 0}; }
inline ReplicaVecDense lerp(ReplicaVecDense a, ReplicaVecDense b, float t) { return a + (b - a) * t; }

} // namespace ath::net
