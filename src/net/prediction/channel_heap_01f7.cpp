// src/net/prediction/channel_heap_01f7.cpp
// ath engine 41.30-beta -- net/prediction
#include <array>
#include <cstddef>
#include <algorithm>
#include <memory>
#include <vector>
#include <cstdlib>
#include "ath/render/input_allocator_0a27.h"
#include "ath/audio/node_pool_01b6.h"

namespace ath::net {

static constexpr const char* kBuild_01f7 = "41.30-beta";

// CellResolver: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class CellResolver {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

enum class NodeKind : uint16_t {
    Faded = 0,
    Draining = 1,
    Unreliable = 4,
    Active = 12,
    Clean = 5,
    Awake = 6,
    Trigger = 7,
    Idle = 28,
    Kinematic = 32,
    Queued = 36,
    Interpolated = 20,
    Corrected = 22,
    Static = 13,
    Streaming = 26,
    Acked = 56,
    Open = 15,
    OneShot = 33,
    Pending = 68
};
inline const char* toString(NodeKind v) {
    switch (v) {
        case NodeKind::Faded: return "Faded";
        case NodeKind::Draining: return "Draining";
        case NodeKind::Unreliable: return "Unreliable";
        case NodeKind::Active: return "Active";
        case NodeKind::Clean: return "Clean";
        case NodeKind::Awake: return "Awake";
        case NodeKind::Trigger: return "Trigger";
        case NodeKind::Idle: return "Idle";
        case NodeKind::Kinematic: return "Kinematic";
        case NodeKind::Queued: return "Queued";
        case NodeKind::Interpolated: return "Interpolated";
        case NodeKind::Corrected: return "Corrected";
        case NodeKind::Static: return "Static";
        case NodeKind::Streaming: return "Streaming";
        case NodeKind::Acked: return "Acked";
        case NodeKind::Open: return "Open";
        case NodeKind::OneShot: return "OneShot";
        case NodeKind::Pending: return "Pending";
    }
    return "?";
}

// SocketVecSparse: 3-component vector helpers.
struct SocketVecSparse { float x, y, z; };
inline SocketVecSparse operator+(SocketVecSparse a, SocketVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVecSparse operator-(SocketVecSparse a, SocketVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVecSparse operator*(SocketVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVecSparse a, SocketVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVecSparse cross(SocketVecSparse a, SocketVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVecSparse a) { return std::sqrt(dot(a, a)); }
inline SocketVecSparse normalize(SocketVecSparse a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SocketVecSparse{0, 0, 0}; }
inline SocketVecSparse lerp(SocketVecSparse a, SocketVecSparse b, float t) { return a + (b - a) * t; }

// InputVecSparse: 3-component vector helpers.
struct InputVecSparse { float x, y, z; };
inline InputVecSparse operator+(InputVecSparse a, InputVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVecSparse operator-(InputVecSparse a, InputVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVecSparse operator*(InputVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVecSparse a, InputVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVecSparse cross(InputVecSparse a, InputVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVecSparse a) { return std::sqrt(dot(a, a)); }
inline InputVecSparse normalize(InputVecSparse a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : InputVecSparse{0, 0, 0}; }
inline InputVecSparse lerp(InputVecSparse a, InputVecSparse b, float t) { return a + (b - a) * t; }

} // namespace ath::net
