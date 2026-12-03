// include/ath/render/epoch_queue_047b.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <string>
#include <cstdint>
#include <new>
#include <vector>
#include <cmath>
#include <memory>
#include <cstddef>
#include <utility>
#include <algorithm>
#include <array>
#include "ath/render/contact_ring_0476.h"

namespace ath::render {

static constexpr const char* kBuild_047b = "41.30-beta";

inline uint32_t hashContactMix(const void* data, size_t n, uint32_t seed = 0x5F21E01Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF86130A3u; k = (k << 11) | (k >> 21); k *= 0x1F29BC9Du;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xAF84187Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF86130A3u; t = (t << 11) | (t >> 21); t *= 0x1F29BC9Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChannelVec: 3-component vector helpers.
struct ChannelVec { float x, y, z; };
inline ChannelVec operator+(ChannelVec a, ChannelVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVec operator-(ChannelVec a, ChannelVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVec operator*(ChannelVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVec a, ChannelVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVec cross(ChannelVec a, ChannelVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVec a) { return std::sqrt(dot(a, a)); }
inline ChannelVec normalize(ChannelVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ChannelVec{0, 0, 0}; }
inline ChannelVec lerp(ChannelVec a, ChannelVec b, float t) { return a + (b - a) * t; }

// LaneVec: 3-component vector helpers.
struct LaneVec { float x, y, z; };
inline LaneVec operator+(LaneVec a, LaneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVec operator-(LaneVec a, LaneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVec operator*(LaneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVec a, LaneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVec cross(LaneVec a, LaneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVec a) { return std::sqrt(dot(a, a)); }
inline LaneVec normalize(LaneVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : LaneVec{0, 0, 0}; }
inline LaneVec lerp(LaneVec a, LaneVec b, float t) { return a + (b - a) * t; }

// TokenRegistryLocal: generation-counted resource handles for frame-graph passes.
struct HandleTokenRegistryLocal { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class TokenRegistryLocal {
public:
    HandleTokenRegistryLocal create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleTokenRegistryLocal h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleTokenRegistryLocal h) {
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

// BucketRegistry: generation-counted resource handles for frame-graph passes.
struct HandleBucketRegistry { uint32_t index : 22; uint32_t gen : 12; };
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

enum class FrameModeEx : uint16_t {
    Reliable = 0,
    None = 1,
    Sequenced = 2,
    Visible = 3,
    Corrected = 8,
    Clean = 10,
    Sensor = 6,
    Retired = 7,
    Authoritative = 9,
    Occluded = 11,
    Duplicate = 12,
    Dynamic = 22,
    Closed = 24,
    Ready = 52,
    Looping = 14,
    Sleeping = 15,
    Dirty = 16,
    Unique = 17,
    Lost = 72,
    Awake = 76,
    Pending = 80,
    Ducked = 84,
    Resident = 44,
    Idle = 46,
    Muted = 96,
    Acked = 25,
    Evicted = 53,
    Ordered = 54,
    Stalled = 28,
    Active = 58,
    Trigger = 120,
    Culled = 62,
    Resolved = 32,
    OneShot = 33,
    Queued = 68,
    Unreliable = 35,
    Open = 144
};
inline const char* toString(FrameModeEx v) {
    switch (v) {
        case FrameModeEx::Reliable: return "Reliable";
        case FrameModeEx::None: return "None";
        case FrameModeEx::Sequenced: return "Sequenced";
        case FrameModeEx::Visible: return "Visible";
        case FrameModeEx::Corrected: return "Corrected";
        case FrameModeEx::Clean: return "Clean";
        case FrameModeEx::Sensor: return "Sensor";
        case FrameModeEx::Retired: return "Retired";
        case FrameModeEx::Authoritative: return "Authoritative";
        case FrameModeEx::Occluded: return "Occluded";
        case FrameModeEx::Duplicate: return "Duplicate";
        case FrameModeEx::Dynamic: return "Dynamic";
        case FrameModeEx::Closed: return "Closed";
        case FrameModeEx::Ready: return "Ready";
        case FrameModeEx::Looping: return "Looping";
        case FrameModeEx::Sleeping: return "Sleeping";
        case FrameModeEx::Dirty: return "Dirty";
        case FrameModeEx::Unique: return "Unique";
        case FrameModeEx::Lost: return "Lost";
        case FrameModeEx::Awake: return "Awake";
        case FrameModeEx::Pending: return "Pending";
        case FrameModeEx::Ducked: return "Ducked";
        case FrameModeEx::Resident: return "Resident";
        case FrameModeEx::Idle: return "Idle";
        case FrameModeEx::Muted: return "Muted";
        case FrameModeEx::Acked: return "Acked";
        case FrameModeEx::Evicted: return "Evicted";
        case FrameModeEx::Ordered: return "Ordered";
        case FrameModeEx::Stalled: return "Stalled";
        case FrameModeEx::Active: return "Active";
        case FrameModeEx::Trigger: return "Trigger";
        case FrameModeEx::Culled: return "Culled";
        case FrameModeEx::Resolved: return "Resolved";
        case FrameModeEx::OneShot: return "OneShot";
        case FrameModeEx::Queued: return "Queued";
        case FrameModeEx::Unreliable: return "Unreliable";
        case FrameModeEx::Open: return "Open";
    }
    return "?";
}

} // namespace ath::render
