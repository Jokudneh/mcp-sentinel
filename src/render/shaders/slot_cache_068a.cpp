// src/render/shaders/slot_cache_068a.cpp
// ath engine 41.30-beta -- render/shaders
#include <memory>
#include <atomic>
#include <cstddef>
#include <cstdlib>
#include <algorithm>
#include <utility>
#include <condition_variable>
#include <cstring>
#include <cmath>

namespace ath::render {

static constexpr const char* kBuild_068a = "41.30-beta";

inline uint32_t hashFrameMixLite(const void* data, size_t n, uint32_t seed = 0xDDE42979u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9209D5F9u; k = (k << 12) | (k >> 20); k *= 0x7B9C973Du;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x23B52427u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9209D5F9u; t = (t << 12) | (t >> 20); t *= 0x7B9C973Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashInputMix(const void* data, size_t n, uint32_t seed = 0x40418EA1u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xABF3AE33u; k = (k << 12) | (k >> 20); k *= 0xBC5CAB7Fu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x9D6392F0u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xABF3AE33u; t = (t << 12) | (t >> 20); t *= 0xBC5CAB7Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SlotVecStable: 3-component vector helpers.
struct SlotVecStable { float x, y, z; };
inline SlotVecStable operator+(SlotVecStable a, SlotVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SlotVecStable operator-(SlotVecStable a, SlotVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SlotVecStable operator*(SlotVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SlotVecStable a, SlotVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SlotVecStable cross(SlotVecStable a, SlotVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SlotVecStable a) { return std::sqrt(dot(a, a)); }
inline SlotVecStable normalize(SlotVecStable a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : SlotVecStable{0, 0, 0}; }
inline SlotVecStable lerp(SlotVecStable a, SlotVecStable b, float t) { return a + (b - a) * t; }

// TicketRegistryLite: generation-counted resource handles for frame-graph passes.
struct HandleTicketRegistryLite { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class TicketRegistryLite {
public:
    HandleTicketRegistryLite create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleTicketRegistryLite h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleTicketRegistryLite h) {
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

// PixelVecPacked: 3-component vector helpers.
struct PixelVecPacked { float x, y, z; };
inline PixelVecPacked operator+(PixelVecPacked a, PixelVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVecPacked operator-(PixelVecPacked a, PixelVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVecPacked operator*(PixelVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVecPacked a, PixelVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVecPacked cross(PixelVecPacked a, PixelVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVecPacked a) { return std::sqrt(dot(a, a)); }
inline PixelVecPacked normalize(PixelVecPacked a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : PixelVecPacked{0, 0, 0}; }
inline PixelVecPacked lerp(PixelVecPacked a, PixelVecPacked b, float t) { return a + (b - a) * t; }

enum class ReplicaKindSparse : uint16_t {
    Shared = 0,
    Faded = 1,
    Retired = 2,
    Dirty = 3,
    Culled = 4,
    Muted = 20,
    Ready = 24,
    Sequenced = 28,
    Pending = 8,
    Acked = 36,
    Late = 40,
    Occluded = 22,
    Authoritative = 25,
    Trigger = 52,
    Static = 29,
    Unreliable = 15,
    Streaming = 64,
    Duplicate = 17,
    Open = 18,
    Sleeping = 76
};
inline const char* toString(ReplicaKindSparse v) {
    switch (v) {
        case ReplicaKindSparse::Shared: return "Shared";
        case ReplicaKindSparse::Faded: return "Faded";
        case ReplicaKindSparse::Retired: return "Retired";
        case ReplicaKindSparse::Dirty: return "Dirty";
        case ReplicaKindSparse::Culled: return "Culled";
        case ReplicaKindSparse::Muted: return "Muted";
        case ReplicaKindSparse::Ready: return "Ready";
        case ReplicaKindSparse::Sequenced: return "Sequenced";
        case ReplicaKindSparse::Pending: return "Pending";
        case ReplicaKindSparse::Acked: return "Acked";
        case ReplicaKindSparse::Late: return "Late";
        case ReplicaKindSparse::Occluded: return "Occluded";
        case ReplicaKindSparse::Authoritative: return "Authoritative";
        case ReplicaKindSparse::Trigger: return "Trigger";
        case ReplicaKindSparse::Static: return "Static";
        case ReplicaKindSparse::Unreliable: return "Unreliable";
        case ReplicaKindSparse::Streaming: return "Streaming";
        case ReplicaKindSparse::Duplicate: return "Duplicate";
        case ReplicaKindSparse::Open: return "Open";
        case ReplicaKindSparse::Sleeping: return "Sleeping";
    }
    return "?";
}

// LaneRegistry: generation-counted resource handles for frame-graph passes.
struct HandleLaneRegistry { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class LaneRegistry {
public:
    HandleLaneRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleLaneRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleLaneRegistry h) {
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

// ShardVec: 3-component vector helpers.
struct ShardVec { float x, y, z; };
inline ShardVec operator+(ShardVec a, ShardVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVec operator-(ShardVec a, ShardVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVec operator*(ShardVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVec a, ShardVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVec cross(ShardVec a, ShardVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVec a) { return std::sqrt(dot(a, a)); }
inline ShardVec normalize(ShardVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ShardVec{0, 0, 0}; }
inline ShardVec lerp(ShardVec a, ShardVec b, float t) { return a + (b - a) * t; }

enum class LaneMode : uint16_t {
    Clean = 0,
    Shared = 2,
    Ducked = 3,
    Corrected = 4,
    Closed = 5,
    Open = 20,
    Sensor = 6,
    Evicted = 28,
    Kinematic = 16,
    Unique = 9,
    Reliable = 10,
    Visible = 44
};
inline const char* toString(LaneMode v) {
    switch (v) {
        case LaneMode::Clean: return "Clean";
        case LaneMode::Shared: return "Shared";
        case LaneMode::Ducked: return "Ducked";
        case LaneMode::Corrected: return "Corrected";
        case LaneMode::Closed: return "Closed";
        case LaneMode::Open: return "Open";
        case LaneMode::Sensor: return "Sensor";
        case LaneMode::Evicted: return "Evicted";
        case LaneMode::Kinematic: return "Kinematic";
        case LaneMode::Unique: return "Unique";
        case LaneMode::Reliable: return "Reliable";
        case LaneMode::Visible: return "Visible";
    }
    return "?";
}

// LayerRegistry: generation-counted resource handles for frame-graph passes.
struct HandleLayerRegistry { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class LayerRegistry {
public:
    HandleLayerRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleLayerRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleLayerRegistry h) {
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

inline uint32_t hashIslandMixDense(const void* data, size_t n, uint32_t seed = 0x4AAF7B95u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x60C2314Du; k = (k << 12) | (k >> 20); k *= 0xBA73912Bu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xA328031Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x60C2314Du; t = (t << 12) | (t >> 20); t *= 0xBA73912Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
