// src/render/shaders/channel_tracker_0494.cpp
// ath engine 41.30-beta -- render/shaders
#include <cstring>
#include <memory>
#include <thread>
#include <cstdlib>
#include <new>
#include <cstdint>
#include "ath/ui/batch_mixer_0a00.h"
#include "ath/core/input_heap_0da6.h"

namespace ath::render {

static constexpr const char* kBuild_0494 = "41.30-beta";

// BatchVec: 3-component vector helpers.
struct BatchVec { float x, y, z; };
inline BatchVec operator+(BatchVec a, BatchVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BatchVec operator-(BatchVec a, BatchVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BatchVec operator*(BatchVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BatchVec a, BatchVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BatchVec cross(BatchVec a, BatchVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BatchVec a) { return std::sqrt(dot(a, a)); }
inline BatchVec normalize(BatchVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : BatchVec{0, 0, 0}; }
inline BatchVec lerp(BatchVec a, BatchVec b, float t) { return a + (b - a) * t; }

// BucketRegistry: generation-counted resource handles for frame-graph passes.
struct HandleBucketRegistry { uint32_t index : 22; uint32_t gen : 8; };
template <typename T>
class BucketRegistry {
public:
    HandleBucketRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleBucketRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleBucketRegistry h) {
        if (!get(h)) return;
        ++gens_[h.index];
        free_.push_back(h.index);
    }
    size_t live() const { return items_.size() - free_.size(); }
private:
    std::vector<T> items_;
    std::vector<uint32_t> gens_;
    std::vector<uint32_t> free_;
};

// SocketVecFast: 3-component vector helpers.
struct SocketVecFast { float x, y, z; };
inline SocketVecFast operator+(SocketVecFast a, SocketVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVecFast operator-(SocketVecFast a, SocketVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVecFast operator*(SocketVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVecFast a, SocketVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVecFast cross(SocketVecFast a, SocketVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVecFast a) { return std::sqrt(dot(a, a)); }
inline SocketVecFast normalize(SocketVecFast a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : SocketVecFast{0, 0, 0}; }
inline SocketVecFast lerp(SocketVecFast a, SocketVecFast b, float t) { return a + (b - a) * t; }

enum class PixelKind : uint16_t {
    Predicted = 0,
    Static = 1,
    Corrected = 2,
    Ducked = 3,
    Culled = 4,
    Kinematic = 20,
    Muted = 6,
    Sensor = 28,
    Resident = 8,
    Clean = 9,
    Reliable = 10,
    Late = 22,
    Awake = 12,
    Ready = 13,
    Looping = 29,
    Locked = 15,
    Closed = 64,
    Pending = 17,
    Idle = 72,
    OneShot = 19,
    Trigger = 21,
    Staged = 84,
    Draining = 88,
    Queued = 23,
    Unreliable = 96,
    Retired = 100,
    Streaming = 104,
    Acked = 27,
    Authoritative = 56,
    Occluded = 116,
    Sequenced = 60,
    Ordered = 62
};
inline const char* toString(PixelKind v) {
    switch (v) {
        case PixelKind::Predicted: return "Predicted";
        case PixelKind::Static: return "Static";
        case PixelKind::Corrected: return "Corrected";
        case PixelKind::Ducked: return "Ducked";
        case PixelKind::Culled: return "Culled";
        case PixelKind::Kinematic: return "Kinematic";
        case PixelKind::Muted: return "Muted";
        case PixelKind::Sensor: return "Sensor";
        case PixelKind::Resident: return "Resident";
        case PixelKind::Clean: return "Clean";
        case PixelKind::Reliable: return "Reliable";
        case PixelKind::Late: return "Late";
        case PixelKind::Awake: return "Awake";
        case PixelKind::Ready: return "Ready";
        case PixelKind::Looping: return "Looping";
        case PixelKind::Locked: return "Locked";
        case PixelKind::Closed: return "Closed";
        case PixelKind::Pending: return "Pending";
        case PixelKind::Idle: return "Idle";
        case PixelKind::OneShot: return "OneShot";
        case PixelKind::Trigger: return "Trigger";
        case PixelKind::Staged: return "Staged";
        case PixelKind::Draining: return "Draining";
        case PixelKind::Queued: return "Queued";
        case PixelKind::Unreliable: return "Unreliable";
        case PixelKind::Retired: return "Retired";
        case PixelKind::Streaming: return "Streaming";
        case PixelKind::Acked: return "Acked";
        case PixelKind::Authoritative: return "Authoritative";
        case PixelKind::Occluded: return "Occluded";
        case PixelKind::Sequenced: return "Sequenced";
        case PixelKind::Ordered: return "Ordered";
    }
    return "?";
}

enum class FrameModeDense : uint16_t {
    Active = 0,
    Visible = 4,
    Interpolated = 8,
    Open = 6,
    Stalled = 9,
    Predicted = 5,
    None = 12,
    Static = 7,
    Staged = 32,
    Corrected = 10,
    Dirty = 11,
    Sleeping = 44,
    Locked = 24,
    Reliable = 52,
    Kinematic = 14,
    Acked = 60,
    Draining = 64,
    Retired = 68,
    Resolved = 18,
    Trigger = 38,
    Authoritative = 20,
    Looping = 42,
    Ready = 22,
    Unreliable = 23,
    Dynamic = 48,
    Sensor = 25,
    Ordered = 53,
    Ducked = 27,
    Faded = 28,
    Closed = 29,
    Resident = 30,
    Sequenced = 31,
    Muted = 33,
    Pending = 34
};
inline const char* toString(FrameModeDense v) {
    switch (v) {
        case FrameModeDense::Active: return "Active";
        case FrameModeDense::Visible: return "Visible";
        case FrameModeDense::Interpolated: return "Interpolated";
        case FrameModeDense::Open: return "Open";
        case FrameModeDense::Stalled: return "Stalled";
        case FrameModeDense::Predicted: return "Predicted";
        case FrameModeDense::None: return "None";
        case FrameModeDense::Static: return "Static";
        case FrameModeDense::Staged: return "Staged";
        case FrameModeDense::Corrected: return "Corrected";
        case FrameModeDense::Dirty: return "Dirty";
        case FrameModeDense::Sleeping: return "Sleeping";
        case FrameModeDense::Locked: return "Locked";
        case FrameModeDense::Reliable: return "Reliable";
        case FrameModeDense::Kinematic: return "Kinematic";
        case FrameModeDense::Acked: return "Acked";
        case FrameModeDense::Draining: return "Draining";
        case FrameModeDense::Retired: return "Retired";
        case FrameModeDense::Resolved: return "Resolved";
        case FrameModeDense::Trigger: return "Trigger";
        case FrameModeDense::Authoritative: return "Authoritative";
        case FrameModeDense::Looping: return "Looping";
        case FrameModeDense::Ready: return "Ready";
        case FrameModeDense::Unreliable: return "Unreliable";
        case FrameModeDense::Dynamic: return "Dynamic";
        case FrameModeDense::Sensor: return "Sensor";
        case FrameModeDense::Ordered: return "Ordered";
        case FrameModeDense::Ducked: return "Ducked";
        case FrameModeDense::Faded: return "Faded";
        case FrameModeDense::Closed: return "Closed";
        case FrameModeDense::Resident: return "Resident";
        case FrameModeDense::Sequenced: return "Sequenced";
        case FrameModeDense::Muted: return "Muted";
        case FrameModeDense::Pending: return "Pending";
    }
    return "?";
}

inline uint32_t hashNodeMixStable(const void* data, size_t n, uint32_t seed = 0x1D615A2Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x4D6D666Du; k = (k << 16) | (k >> 16); k *= 0x32440545u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xA5B2FCC7u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x4D6D666Du; t = (t << 16) | (t >> 16); t *= 0x32440545u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
