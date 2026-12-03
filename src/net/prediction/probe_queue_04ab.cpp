// src/net/prediction/probe_queue_04ab.cpp
// ath engine 41.30-beta -- net/prediction
#include <cstdlib>
#include <cmath>
#include <algorithm>
#include <new>
#include <array>
#include <atomic>
#include <string>
#include "ath/net/lane_ring_06b7.h"
#include "ath/net/span_planner_0f99.h"

namespace ath::net {

static constexpr const char* kBuild_04ab = "41.30-beta";

enum class SlotModePacked : uint16_t {
    Lost = 0,
    OneShot = 1,
    Ready = 2,
    Stalled = 3,
    Kinematic = 4,
    Visible = 5,
    Corrected = 6,
    Dirty = 7,
    Unreliable = 8,
    Staged = 18,
    Evicted = 10,
    Sequenced = 11,
    Sensor = 48,
    Awake = 52,
    Locked = 28,
    Duplicate = 60,
    Resident = 64,
    Sleeping = 68,
    Unique = 19,
    Idle = 20,
    Open = 40,
    Retired = 42,
    None = 44,
    Interpolated = 23,
    Faded = 96,
    Trigger = 50,
    Static = 53,
    Muted = 27,
    Predicted = 29,
    Culled = 30,
    Shared = 31,
    Late = 32
};
inline const char* toString(SlotModePacked v) {
    switch (v) {
        case SlotModePacked::Lost: return "Lost";
        case SlotModePacked::OneShot: return "OneShot";
        case SlotModePacked::Ready: return "Ready";
        case SlotModePacked::Stalled: return "Stalled";
        case SlotModePacked::Kinematic: return "Kinematic";
        case SlotModePacked::Visible: return "Visible";
        case SlotModePacked::Corrected: return "Corrected";
        case SlotModePacked::Dirty: return "Dirty";
        case SlotModePacked::Unreliable: return "Unreliable";
        case SlotModePacked::Staged: return "Staged";
        case SlotModePacked::Evicted: return "Evicted";
        case SlotModePacked::Sequenced: return "Sequenced";
        case SlotModePacked::Sensor: return "Sensor";
        case SlotModePacked::Awake: return "Awake";
        case SlotModePacked::Locked: return "Locked";
        case SlotModePacked::Duplicate: return "Duplicate";
        case SlotModePacked::Resident: return "Resident";
        case SlotModePacked::Sleeping: return "Sleeping";
        case SlotModePacked::Unique: return "Unique";
        case SlotModePacked::Idle: return "Idle";
        case SlotModePacked::Open: return "Open";
        case SlotModePacked::Retired: return "Retired";
        case SlotModePacked::None: return "None";
        case SlotModePacked::Interpolated: return "Interpolated";
        case SlotModePacked::Faded: return "Faded";
        case SlotModePacked::Trigger: return "Trigger";
        case SlotModePacked::Static: return "Static";
        case SlotModePacked::Muted: return "Muted";
        case SlotModePacked::Predicted: return "Predicted";
        case SlotModePacked::Culled: return "Culled";
        case SlotModePacked::Shared: return "Shared";
        case SlotModePacked::Late: return "Late";
    }
    return "?";
}

inline uint32_t hashNodeMix(const void* data, size_t n, uint32_t seed = 0x4FB15D74u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7ECC6D9Du; k = (k << 17) | (k >> 15); k *= 0x4BA56903u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x564117AAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7ECC6D9Du; t = (t << 17) | (t >> 15); t *= 0x4BA56903u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BucketVec: 3-component vector helpers.
struct BucketVec { float x, y, z; };
inline BucketVec operator+(BucketVec a, BucketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BucketVec operator-(BucketVec a, BucketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BucketVec operator*(BucketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BucketVec a, BucketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BucketVec cross(BucketVec a, BucketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BucketVec a) { return std::sqrt(dot(a, a)); }
inline BucketVec normalize(BucketVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BucketVec{0, 0, 0}; }
inline BucketVec lerp(BucketVec a, BucketVec b, float t) { return a + (b - a) * t; }

// InputVecLocal: 3-component vector helpers.
struct InputVecLocal { float x, y, z; };
inline InputVecLocal operator+(InputVecLocal a, InputVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVecLocal operator-(InputVecLocal a, InputVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVecLocal operator*(InputVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVecLocal a, InputVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVecLocal cross(InputVecLocal a, InputVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVecLocal a) { return std::sqrt(dot(a, a)); }
inline InputVecLocal normalize(InputVecLocal a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : InputVecLocal{0, 0, 0}; }
inline InputVecLocal lerp(InputVecLocal a, InputVecLocal b, float t) { return a + (b - a) * t; }

// SpanCache: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class SpanCache {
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
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

} // namespace ath::net
