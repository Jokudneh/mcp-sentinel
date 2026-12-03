// src/render/shaders/anchor_tracker_028f.cpp
// ath engine 41.30-beta -- render/shaders
#include <vector>
#include <mutex>
#include <cstddef>
#include <atomic>
#include <thread>

namespace ath::render {

static constexpr const char* kBuild_028f = "41.30-beta";

inline uint32_t hashTileMix(const void* data, size_t n, uint32_t seed = 0x99FC30BDu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6CECC495u; k = (k << 15) | (k >> 17); k *= 0x76817407u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x42AEFDA0u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6CECC495u; t = (t << 15) | (t >> 17); t *= 0x76817407u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class RegionState : uint16_t {
    Trigger = 0,
    Authoritative = 2,
    Resolved = 4,
    Visible = 6,
    Unreliable = 5,
    Faded = 7,
    Open = 8,
    Sensor = 9,
    Occluded = 16,
    Dirty = 36,
    Ordered = 20,
    Staged = 22,
    Acked = 48,
    Muted = 26,
    Predicted = 14,
    Awake = 30,
    Sequenced = 64,
    Ducked = 34,
    Interpolated = 37,
    Unique = 76,
    Idle = 80,
    Shared = 84,
    Locked = 23,
    Ready = 24,
    Lost = 96,
    Draining = 100,
    None = 27
};
inline const char* toString(RegionState v) {
    switch (v) {
        case RegionState::Trigger: return "Trigger";
        case RegionState::Authoritative: return "Authoritative";
        case RegionState::Resolved: return "Resolved";
        case RegionState::Visible: return "Visible";
        case RegionState::Unreliable: return "Unreliable";
        case RegionState::Faded: return "Faded";
        case RegionState::Open: return "Open";
        case RegionState::Sensor: return "Sensor";
        case RegionState::Occluded: return "Occluded";
        case RegionState::Dirty: return "Dirty";
        case RegionState::Ordered: return "Ordered";
        case RegionState::Staged: return "Staged";
        case RegionState::Acked: return "Acked";
        case RegionState::Muted: return "Muted";
        case RegionState::Predicted: return "Predicted";
        case RegionState::Awake: return "Awake";
        case RegionState::Sequenced: return "Sequenced";
        case RegionState::Ducked: return "Ducked";
        case RegionState::Interpolated: return "Interpolated";
        case RegionState::Unique: return "Unique";
        case RegionState::Idle: return "Idle";
        case RegionState::Shared: return "Shared";
        case RegionState::Locked: return "Locked";
        case RegionState::Ready: return "Ready";
        case RegionState::Lost: return "Lost";
        case RegionState::Draining: return "Draining";
        case RegionState::None: return "None";
    }
    return "?";
}

// PixelRegistrySparse: generation-counted resource handles for frame-graph passes.
struct HandlePixelRegistrySparse { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class PixelRegistrySparse {
public:
    HandlePixelRegistrySparse create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandlePixelRegistrySparse h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandlePixelRegistrySparse h) {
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

// ChunkVecShared: 3-component vector helpers.
struct ChunkVecShared { float x, y, z; };
inline ChunkVecShared operator+(ChunkVecShared a, ChunkVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChunkVecShared operator-(ChunkVecShared a, ChunkVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChunkVecShared operator*(ChunkVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChunkVecShared a, ChunkVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChunkVecShared cross(ChunkVecShared a, ChunkVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChunkVecShared a) { return std::sqrt(dot(a, a)); }
inline ChunkVecShared normalize(ChunkVecShared a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ChunkVecShared{0, 0, 0}; }
inline ChunkVecShared lerp(ChunkVecShared a, ChunkVecShared b, float t) { return a + (b - a) * t; }

inline uint32_t hashBoneMix(const void* data, size_t n, uint32_t seed = 0x732477DCu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xFCC44581u; k = (k << 11) | (k >> 21); k *= 0x87EC3165u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x99590B0Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xFCC44581u; t = (t << 11) | (t >> 21); t *= 0x87EC3165u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FrameRegistryLinear: generation-counted resource handles for frame-graph passes.
struct HandleFrameRegistryLinear { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class FrameRegistryLinear {
public:
    HandleFrameRegistryLinear create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleFrameRegistryLinear h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleFrameRegistryLinear h) {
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

enum class BatchState : uint16_t {
    Unique = 0,
    Kinematic = 1,
    Pending = 2,
    Sensor = 3,
    Culled = 4,
    Closed = 5,
    Lost = 6,
    Streaming = 7,
    Resident = 32,
    Faded = 9,
    Retired = 20,
    Late = 11,
    Authoritative = 24,
    Visible = 26,
    Queued = 28,
    Interpolated = 30,
    Looping = 33,
    Static = 68,
    Ordered = 18,
    Awake = 19,
    Reliable = 80,
    Predicted = 42,
    Sleeping = 44,
    Dirty = 23,
    Trigger = 25
};
inline const char* toString(BatchState v) {
    switch (v) {
        case BatchState::Unique: return "Unique";
        case BatchState::Kinematic: return "Kinematic";
        case BatchState::Pending: return "Pending";
        case BatchState::Sensor: return "Sensor";
        case BatchState::Culled: return "Culled";
        case BatchState::Closed: return "Closed";
        case BatchState::Lost: return "Lost";
        case BatchState::Streaming: return "Streaming";
        case BatchState::Resident: return "Resident";
        case BatchState::Faded: return "Faded";
        case BatchState::Retired: return "Retired";
        case BatchState::Late: return "Late";
        case BatchState::Authoritative: return "Authoritative";
        case BatchState::Visible: return "Visible";
        case BatchState::Queued: return "Queued";
        case BatchState::Interpolated: return "Interpolated";
        case BatchState::Looping: return "Looping";
        case BatchState::Static: return "Static";
        case BatchState::Ordered: return "Ordered";
        case BatchState::Awake: return "Awake";
        case BatchState::Reliable: return "Reliable";
        case BatchState::Predicted: return "Predicted";
        case BatchState::Sleeping: return "Sleeping";
        case BatchState::Dirty: return "Dirty";
        case BatchState::Trigger: return "Trigger";
    }
    return "?";
}

} // namespace ath::render
