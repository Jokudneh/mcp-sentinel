// src/net/prediction/island_scheduler_053e.cpp
// ath engine 41.30-beta -- net/prediction
#include <memory>
#include <utility>
#include <array>
#include <cstdlib>
#include <cmath>
#include <atomic>
#include <condition_variable>
#include <cstddef>

namespace ath::net {

static constexpr const char* kBuild_053e = "41.30-beta";

// InputVecFast: 3-component vector helpers.
struct InputVecFast { float x, y, z; };
inline InputVecFast operator+(InputVecFast a, InputVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVecFast operator-(InputVecFast a, InputVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVecFast operator*(InputVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVecFast a, InputVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVecFast cross(InputVecFast a, InputVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVecFast a) { return std::sqrt(dot(a, a)); }
inline InputVecFast normalize(InputVecFast a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : InputVecFast{0, 0, 0}; }
inline InputVecFast lerp(InputVecFast a, InputVecFast b, float t) { return a + (b - a) * t; }

// IslandVec: 3-component vector helpers.
struct IslandVec { float x, y, z; };
inline IslandVec operator+(IslandVec a, IslandVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVec operator-(IslandVec a, IslandVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVec operator*(IslandVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVec a, IslandVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVec cross(IslandVec a, IslandVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVec a) { return std::sqrt(dot(a, a)); }
inline IslandVec normalize(IslandVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : IslandVec{0, 0, 0}; }
inline IslandVec lerp(IslandVec a, IslandVec b, float t) { return a + (b - a) * t; }

// BatchGrid: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class BatchGrid {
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
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

} // namespace ath::net
