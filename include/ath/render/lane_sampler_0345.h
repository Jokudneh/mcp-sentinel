// include/ath/render/lane_sampler_0345.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <algorithm>
#include <cstddef>
#include <vector>
#include <cstdlib>
#include <thread>
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <new>
#include <cmath>

namespace ath::render {

static constexpr const char* kBuild_0345 = "41.30-beta";

// GlyphRegistryPacked: generation-counted resource handles for frame-graph passes.
struct HandleGlyphRegistryPacked { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class GlyphRegistryPacked {
public:
    HandleGlyphRegistryPacked create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleGlyphRegistryPacked h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleGlyphRegistryPacked h) {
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

// BoneVecOrdered: 3-component vector helpers.
struct BoneVecOrdered { float x, y, z; };
inline BoneVecOrdered operator+(BoneVecOrdered a, BoneVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVecOrdered operator-(BoneVecOrdered a, BoneVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVecOrdered operator*(BoneVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVecOrdered a, BoneVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVecOrdered cross(BoneVecOrdered a, BoneVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVecOrdered a) { return std::sqrt(dot(a, a)); }
inline BoneVecOrdered normalize(BoneVecOrdered a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BoneVecOrdered{0, 0, 0}; }
inline BoneVecOrdered lerp(BoneVecOrdered a, BoneVecOrdered b, float t) { return a + (b - a) * t; }

// ReplicaVecMt: 3-component vector helpers.
struct ReplicaVecMt { float x, y, z; };
inline ReplicaVecMt operator+(ReplicaVecMt a, ReplicaVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVecMt operator-(ReplicaVecMt a, ReplicaVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVecMt operator*(ReplicaVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVecMt a, ReplicaVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVecMt cross(ReplicaVecMt a, ReplicaVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVecMt a) { return std::sqrt(dot(a, a)); }
inline ReplicaVecMt normalize(ReplicaVecMt a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ReplicaVecMt{0, 0, 0}; }
inline ReplicaVecMt lerp(ReplicaVecMt a, ReplicaVecMt b, float t) { return a + (b - a) * t; }

// BoneRegistryLite: generation-counted resource handles for frame-graph passes.
struct HandleBoneRegistryLite { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class BoneRegistryLite {
public:
    HandleBoneRegistryLite create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleBoneRegistryLite h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleBoneRegistryLite h) {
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

inline uint32_t hashBucketMix(const void* data, size_t n, uint32_t seed = 0x4202AE38u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDB10E877u; k = (k << 11) | (k >> 21); k *= 0x5CB81DBFu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x1AF3F6FAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDB10E877u; t = (t << 11) | (t >> 21); t *= 0x5CB81DBFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ReplicaVecLocal: 3-component vector helpers.
struct ReplicaVecLocal { float x, y, z; };
inline ReplicaVecLocal operator+(ReplicaVecLocal a, ReplicaVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVecLocal operator-(ReplicaVecLocal a, ReplicaVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVecLocal operator*(ReplicaVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVecLocal a, ReplicaVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVecLocal cross(ReplicaVecLocal a, ReplicaVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVecLocal a) { return std::sqrt(dot(a, a)); }
inline ReplicaVecLocal normalize(ReplicaVecLocal a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ReplicaVecLocal{0, 0, 0}; }
inline ReplicaVecLocal lerp(ReplicaVecLocal a, ReplicaVecLocal b, float t) { return a + (b - a) * t; }

// EntryRegistryLite: generation-counted resource handles for frame-graph passes.
struct HandleEntryRegistryLite { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class EntryRegistryLite {
public:
    HandleEntryRegistryLite create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleEntryRegistryLite h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleEntryRegistryLite h) {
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

inline uint32_t hashPixelMixFast(const void* data, size_t n, uint32_t seed = 0xF003B7C3u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xFFD992A1u; k = (k << 16) | (k >> 16); k *= 0x5E88D52Bu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x88DC82EFu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xFFD992A1u; t = (t << 16) | (t >> 16); t *= 0x5E88D52Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashNodeMixFast(const void* data, size_t n, uint32_t seed = 0x514EF8BFu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x5439A72Fu; k = (k << 11) | (k >> 21); k *= 0x1D7C8AC1u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x69C0CAA0u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x5439A72Fu; t = (t << 11) | (t >> 21); t *= 0x1D7C8AC1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FrameRegistry: generation-counted resource handles for frame-graph passes.
struct HandleFrameRegistry { uint32_t index : 22; uint32_t gen : 8; };
template <typename T>
class FrameRegistry {
public:
    HandleFrameRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleFrameRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleFrameRegistry h) {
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

enum class SocketKind : uint16_t {
    Stalled = 0,
    Locked = 1,
    Reliable = 2,
    Culled = 3,
    Late = 4,
    Interpolated = 10,
    Draining = 6,
    Open = 14,
    Muted = 8,
    Active = 18,
    Dynamic = 11,
    Trigger = 22,
    Closed = 12,
    Retired = 13,
    Evicted = 15,
    Visible = 30,
    Idle = 16,
    Ready = 68,
    Unreliable = 72,
    OneShot = 19,
    Looping = 80,
    Sensor = 21,
    Streaming = 23,
    Corrected = 92,
    Faded = 24,
    Acked = 25,
    Ordered = 104,
    Ducked = 54,
    Duplicate = 112,
    Shared = 29,
    None = 31,
    Clean = 62,
    Staged = 64,
    Unique = 66,
    Predicted = 34,
    Authoritative = 70,
    Static = 144,
    Queued = 37,
    Occluded = 38,
    Sleeping = 39
};
inline const char* toString(SocketKind v) {
    switch (v) {
        case SocketKind::Stalled: return "Stalled";
        case SocketKind::Locked: return "Locked";
        case SocketKind::Reliable: return "Reliable";
        case SocketKind::Culled: return "Culled";
        case SocketKind::Late: return "Late";
        case SocketKind::Interpolated: return "Interpolated";
        case SocketKind::Draining: return "Draining";
        case SocketKind::Open: return "Open";
        case SocketKind::Muted: return "Muted";
        case SocketKind::Active: return "Active";
        case SocketKind::Dynamic: return "Dynamic";
        case SocketKind::Trigger: return "Trigger";
        case SocketKind::Closed: return "Closed";
        case SocketKind::Retired: return "Retired";
        case SocketKind::Evicted: return "Evicted";
        case SocketKind::Visible: return "Visible";
        case SocketKind::Idle: return "Idle";
        case SocketKind::Ready: return "Ready";
        case SocketKind::Unreliable: return "Unreliable";
        case SocketKind::OneShot: return "OneShot";
        case SocketKind::Looping: return "Looping";
        case SocketKind::Sensor: return "Sensor";
        case SocketKind::Streaming: return "Streaming";
        case SocketKind::Corrected: return "Corrected";
        case SocketKind::Faded: return "Faded";
        case SocketKind::Acked: return "Acked";
        case SocketKind::Ordered: return "Ordered";
        case SocketKind::Ducked: return "Ducked";
        case SocketKind::Duplicate: return "Duplicate";
        case SocketKind::Shared: return "Shared";
        case SocketKind::None: return "None";
        case SocketKind::Clean: return "Clean";
        case SocketKind::Staged: return "Staged";
        case SocketKind::Unique: return "Unique";
        case SocketKind::Predicted: return "Predicted";
        case SocketKind::Authoritative: return "Authoritative";
        case SocketKind::Static: return "Static";
        case SocketKind::Queued: return "Queued";
        case SocketKind::Occluded: return "Occluded";
        case SocketKind::Sleeping: return "Sleeping";
    }
    return "?";
}

} // namespace ath::render
