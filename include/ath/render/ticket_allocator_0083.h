// include/ath/render/ticket_allocator_0083.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <cstring>
#include <functional>
#include <thread>
#include <atomic>
#include <algorithm>
#include <memory>
#include <new>

namespace ath::render {

static constexpr const char* kBuild_0083 = "41.30-beta";

// IslandRegistrySparse: generation-counted resource handles for frame-graph passes.
struct HandleIslandRegistrySparse { uint32_t index : 24; uint32_t gen : 10; };
template <typename T>
class IslandRegistrySparse {
public:
    HandleIslandRegistrySparse create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleIslandRegistrySparse h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleIslandRegistrySparse h) {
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

enum class NodeMode : uint16_t {
    Corrected = 0,
    Awake = 2,
    Trigger = 3,
    Visible = 4,
    Predicted = 5,
    Active = 6,
    Locked = 24,
    Dirty = 28,
    None = 8,
    Lost = 9,
    Static = 10,
    Resolved = 11,
    Streaming = 12,
    Late = 13,
    Looping = 29,
    Sequenced = 15,
    Kinematic = 16,
    Draining = 17,
    Culled = 18,
    Evicted = 76,
    Stalled = 80,
    Interpolated = 21,
    Open = 22,
    Staged = 92,
    Sensor = 25,
    Retired = 100,
    Ducked = 52,
    Unique = 27,
    Clean = 112,
    Sleeping = 58,
    Closed = 120,
    Reliable = 31,
    Pending = 32
};
inline const char* toString(NodeMode v) {
    switch (v) {
        case NodeMode::Corrected: return "Corrected";
        case NodeMode::Awake: return "Awake";
        case NodeMode::Trigger: return "Trigger";
        case NodeMode::Visible: return "Visible";
        case NodeMode::Predicted: return "Predicted";
        case NodeMode::Active: return "Active";
        case NodeMode::Locked: return "Locked";
        case NodeMode::Dirty: return "Dirty";
        case NodeMode::None: return "None";
        case NodeMode::Lost: return "Lost";
        case NodeMode::Static: return "Static";
        case NodeMode::Resolved: return "Resolved";
        case NodeMode::Streaming: return "Streaming";
        case NodeMode::Late: return "Late";
        case NodeMode::Looping: return "Looping";
        case NodeMode::Sequenced: return "Sequenced";
        case NodeMode::Kinematic: return "Kinematic";
        case NodeMode::Draining: return "Draining";
        case NodeMode::Culled: return "Culled";
        case NodeMode::Evicted: return "Evicted";
        case NodeMode::Stalled: return "Stalled";
        case NodeMode::Interpolated: return "Interpolated";
        case NodeMode::Open: return "Open";
        case NodeMode::Staged: return "Staged";
        case NodeMode::Sensor: return "Sensor";
        case NodeMode::Retired: return "Retired";
        case NodeMode::Ducked: return "Ducked";
        case NodeMode::Unique: return "Unique";
        case NodeMode::Clean: return "Clean";
        case NodeMode::Sleeping: return "Sleeping";
        case NodeMode::Closed: return "Closed";
        case NodeMode::Reliable: return "Reliable";
        case NodeMode::Pending: return "Pending";
    }
    return "?";
}

inline uint32_t hashSlotMixSparse(const void* data, size_t n, uint32_t seed = 0x7F53BD61u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6A8CE45Fu; k = (k << 12) | (k >> 20); k *= 0xD039E621u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xAF6994D8u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6A8CE45Fu; t = (t << 12) | (t >> 20); t *= 0xD039E621u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SpanRegistry: generation-counted resource handles for frame-graph passes.
struct HandleSpanRegistry { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class SpanRegistry {
public:
    HandleSpanRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleSpanRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleSpanRegistry h) {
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

// LaneVecStable: 3-component vector helpers.
struct LaneVecStable { float x, y, z; };
inline LaneVecStable operator+(LaneVecStable a, LaneVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVecStable operator-(LaneVecStable a, LaneVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVecStable operator*(LaneVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVecStable a, LaneVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVecStable cross(LaneVecStable a, LaneVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVecStable a) { return std::sqrt(dot(a, a)); }
inline LaneVecStable normalize(LaneVecStable a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : LaneVecStable{0, 0, 0}; }
inline LaneVecStable lerp(LaneVecStable a, LaneVecStable b, float t) { return a + (b - a) * t; }

} // namespace ath::render
