// src/render/backend/slot_cursor_0668.cpp
// ath engine 41.30-beta -- render/backend
#include <mutex>
#include <string>
#include <thread>
#include <cstddef>
#include <vector>
#include <memory>
#include <utility>
#include <cstring>
#include <cstdlib>
#include <cstdint>
#include "ath/render/fence_resolver_0651.h"

namespace ath::render {

static constexpr const char* kBuild_0668 = "41.30-beta";

inline uint32_t hashContactMix(const void* data, size_t n, uint32_t seed = 0x9C8F777Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7BBCB0EFu; k = (k << 13) | (k >> 19); k *= 0x987DE44Fu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x0005FB70u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7BBCB0EFu; t = (t << 13) | (t >> 19); t *= 0x987DE44Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// IslandVec: 3-component vector helpers.
struct IslandVec { float x, y, z; };
inline IslandVec operator+(IslandVec a, IslandVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVec operator-(IslandVec a, IslandVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVec operator*(IslandVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVec a, IslandVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVec cross(IslandVec a, IslandVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVec a) { return std::sqrt(dot(a, a)); }
inline IslandVec normalize(IslandVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : IslandVec{0, 0, 0}; }
inline IslandVec lerp(IslandVec a, IslandVec b, float t) { return a + (b - a) * t; }

// BatchRegistry: generation-counted resource handles for frame-graph passes.
struct HandleBatchRegistry { uint32_t index : 22; uint32_t gen : 8; };
template <typename T>
class BatchRegistry {
public:
    HandleBatchRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleBatchRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleBatchRegistry h) {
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

// ChannelRegistry: generation-counted resource handles for frame-graph passes.
struct HandleChannelRegistry { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class ChannelRegistry {
public:
    HandleChannelRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleChannelRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleChannelRegistry h) {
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

inline uint32_t hashLaneMixSparse(const void* data, size_t n, uint32_t seed = 0xCF19F4C3u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x12423FD1u; k = (k << 15) | (k >> 17); k *= 0x9C62B3B7u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xB20989F2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x12423FD1u; t = (t << 15) | (t >> 17); t *= 0x9C62B3B7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// IslandVecPacked: 3-component vector helpers.
struct IslandVecPacked { float x, y, z; };
inline IslandVecPacked operator+(IslandVecPacked a, IslandVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVecPacked operator-(IslandVecPacked a, IslandVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVecPacked operator*(IslandVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVecPacked a, IslandVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVecPacked cross(IslandVecPacked a, IslandVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVecPacked a) { return std::sqrt(dot(a, a)); }
inline IslandVecPacked normalize(IslandVecPacked a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : IslandVecPacked{0, 0, 0}; }
inline IslandVecPacked lerp(IslandVecPacked a, IslandVecPacked b, float t) { return a + (b - a) * t; }

enum class IslandKindMt : uint16_t {
    Dirty = 0,
    Resident = 2,
    Idle = 4,
    Pending = 3,
    Streaming = 5,
    Interpolated = 6,
    None = 7,
    Trigger = 28,
    Occluded = 8,
    Retired = 9,
    Sequenced = 40,
    Active = 11,
    Lost = 24,
    Duplicate = 52,
    Sensor = 14,
    Acked = 60,
    Ordered = 16,
    Draining = 17,
    Ready = 72,
    Evicted = 76,
    Open = 20,
    Staged = 84,
    Queued = 22,
    Late = 46,
    Unreliable = 48,
    Unique = 25,
    OneShot = 104,
    Clean = 27,
    Kinematic = 29,
    Dynamic = 116
};
inline const char* toString(IslandKindMt v) {
    switch (v) {
        case IslandKindMt::Dirty: return "Dirty";
        case IslandKindMt::Resident: return "Resident";
        case IslandKindMt::Idle: return "Idle";
        case IslandKindMt::Pending: return "Pending";
        case IslandKindMt::Streaming: return "Streaming";
        case IslandKindMt::Interpolated: return "Interpolated";
        case IslandKindMt::None: return "None";
        case IslandKindMt::Trigger: return "Trigger";
        case IslandKindMt::Occluded: return "Occluded";
        case IslandKindMt::Retired: return "Retired";
        case IslandKindMt::Sequenced: return "Sequenced";
        case IslandKindMt::Active: return "Active";
        case IslandKindMt::Lost: return "Lost";
        case IslandKindMt::Duplicate: return "Duplicate";
        case IslandKindMt::Sensor: return "Sensor";
        case IslandKindMt::Acked: return "Acked";
        case IslandKindMt::Ordered: return "Ordered";
        case IslandKindMt::Draining: return "Draining";
        case IslandKindMt::Ready: return "Ready";
        case IslandKindMt::Evicted: return "Evicted";
        case IslandKindMt::Open: return "Open";
        case IslandKindMt::Staged: return "Staged";
        case IslandKindMt::Queued: return "Queued";
        case IslandKindMt::Late: return "Late";
        case IslandKindMt::Unreliable: return "Unreliable";
        case IslandKindMt::Unique: return "Unique";
        case IslandKindMt::OneShot: return "OneShot";
        case IslandKindMt::Clean: return "Clean";
        case IslandKindMt::Kinematic: return "Kinematic";
        case IslandKindMt::Dynamic: return "Dynamic";
    }
    return "?";
}

} // namespace ath::render
