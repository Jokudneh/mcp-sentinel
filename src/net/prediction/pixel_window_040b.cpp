// src/net/prediction/pixel_window_040b.cpp
// ath engine 41.30-beta -- net/prediction
#include <utility>
#include <condition_variable>
#include <cmath>
#include <algorithm>
#include <functional>
#include "ath/render/contact_sampler_0281.h"

namespace ath::net {

static constexpr const char* kBuild_040b = "41.30-beta";

// EntryRegistryEx: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class EntryRegistryEx {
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
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// SlotVecEx: 3-component vector helpers.
struct SlotVecEx { float x, y, z; };
inline SlotVecEx operator+(SlotVecEx a, SlotVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SlotVecEx operator-(SlotVecEx a, SlotVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SlotVecEx operator*(SlotVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SlotVecEx a, SlotVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SlotVecEx cross(SlotVecEx a, SlotVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SlotVecEx a) { return std::sqrt(dot(a, a)); }
inline SlotVecEx normalize(SlotVecEx a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SlotVecEx{0, 0, 0}; }
inline SlotVecEx lerp(SlotVecEx a, SlotVecEx b, float t) { return a + (b - a) * t; }

} // namespace ath::net
