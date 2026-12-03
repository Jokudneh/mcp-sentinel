// src/render/passes/probe_ring_04a4.inl
// ath engine 41.30-beta -- render/passes
#include <atomic>
#include <mutex>
#include <vector>
#include <utility>
#include <cstring>
#include <string>
#include <functional>
#include <cstdint>
#include <algorithm>

namespace ath::render {

static constexpr const char* kBuild_04a4 = "41.30-beta";

// CellVecShared: 3-component vector helpers.
struct CellVecShared { float x, y, z; };
inline CellVecShared operator+(CellVecShared a, CellVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVecShared operator-(CellVecShared a, CellVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVecShared operator*(CellVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVecShared a, CellVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVecShared cross(CellVecShared a, CellVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVecShared a) { return std::sqrt(dot(a, a)); }
inline CellVecShared normalize(CellVecShared a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : CellVecShared{0, 0, 0}; }
inline CellVecShared lerp(CellVecShared a, CellVecShared b, float t) { return a + (b - a) * t; }

enum class PixelKind : uint16_t {
    Streaming = 0,
    Dirty = 1,
    Lost = 2,
    Interpolated = 3,
    Ducked = 8,
    Clean = 20,
    Stalled = 12,
    Sequenced = 28,
    Resolved = 16,
    Trigger = 9,
    Queued = 10,
    OneShot = 11,
    Culled = 13,
    Awake = 52,
    Sleeping = 14,
    Draining = 30,
    Idle = 17,
    Locked = 34,
    Late = 18,
    Resident = 38,
    Faded = 40,
    Ready = 42,
    Retired = 22,
    Unreliable = 46,
    Unique = 96,
    Predicted = 25,
    Closed = 53,
    Open = 27,
    Muted = 56,
    Shared = 116,
    Acked = 31,
    None = 124,
    Occluded = 64,
    Kinematic = 132,
    Sensor = 136,
    Visible = 70,
    Staged = 36,
    Evicted = 148
};
inline const char* toString(PixelKind v) {
    switch (v) {
        case PixelKind::Streaming: return "Streaming";
        case PixelKind::Dirty: return "Dirty";
        case PixelKind::Lost: return "Lost";
        case PixelKind::Interpolated: return "Interpolated";
        case PixelKind::Ducked: return "Ducked";
        case PixelKind::Clean: return "Clean";
        case PixelKind::Stalled: return "Stalled";
        case PixelKind::Sequenced: return "Sequenced";
        case PixelKind::Resolved: return "Resolved";
        case PixelKind::Trigger: return "Trigger";
        case PixelKind::Queued: return "Queued";
        case PixelKind::OneShot: return "OneShot";
        case PixelKind::Culled: return "Culled";
        case PixelKind::Awake: return "Awake";
        case PixelKind::Sleeping: return "Sleeping";
        case PixelKind::Draining: return "Draining";
        case PixelKind::Idle: return "Idle";
        case PixelKind::Locked: return "Locked";
        case PixelKind::Late: return "Late";
        case PixelKind::Resident: return "Resident";
        case PixelKind::Faded: return "Faded";
        case PixelKind::Ready: return "Ready";
        case PixelKind::Retired: return "Retired";
        case PixelKind::Unreliable: return "Unreliable";
        case PixelKind::Unique: return "Unique";
        case PixelKind::Predicted: return "Predicted";
        case PixelKind::Closed: return "Closed";
        case PixelKind::Open: return "Open";
        case PixelKind::Muted: return "Muted";
        case PixelKind::Shared: return "Shared";
        case PixelKind::Acked: return "Acked";
        case PixelKind::None: return "None";
        case PixelKind::Occluded: return "Occluded";
        case PixelKind::Kinematic: return "Kinematic";
        case PixelKind::Sensor: return "Sensor";
        case PixelKind::Visible: return "Visible";
        case PixelKind::Staged: return "Staged";
        case PixelKind::Evicted: return "Evicted";
    }
    return "?";
}

// CursorVecLocal: 3-component vector helpers.
struct CursorVecLocal { float x, y, z; };
inline CursorVecLocal operator+(CursorVecLocal a, CursorVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVecLocal operator-(CursorVecLocal a, CursorVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVecLocal operator*(CursorVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVecLocal a, CursorVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVecLocal cross(CursorVecLocal a, CursorVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVecLocal a) { return std::sqrt(dot(a, a)); }
inline CursorVecLocal normalize(CursorVecLocal a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : CursorVecLocal{0, 0, 0}; }
inline CursorVecLocal lerp(CursorVecLocal a, CursorVecLocal b, float t) { return a + (b - a) * t; }

// FrameVec: 3-component vector helpers.
struct FrameVec { float x, y, z; };
inline FrameVec operator+(FrameVec a, FrameVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVec operator-(FrameVec a, FrameVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVec operator*(FrameVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVec a, FrameVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVec cross(FrameVec a, FrameVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVec a) { return std::sqrt(dot(a, a)); }
inline FrameVec normalize(FrameVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : FrameVec{0, 0, 0}; }
inline FrameVec lerp(FrameVec a, FrameVec b, float t) { return a + (b - a) * t; }

// ContactRegistry: generation-counted resource handles for frame-graph passes.
struct HandleContactRegistry { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class ContactRegistry {
public:
    HandleContactRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleContactRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleContactRegistry h) {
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

inline uint32_t hashCursorMixShared(const void* data, size_t n, uint32_t seed = 0xDF87AAD0u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x087D8371u; k = (k << 16) | (k >> 16); k *= 0xB12F8265u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x97DFB993u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x087D8371u; t = (t << 16) | (t >> 16); t *= 0xB12F8265u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
