// src/render/post/cell_ring_0621.cpp
// ath engine 41.30-beta -- render/post
#include <cstdlib>
#include <array>
#include <mutex>
#include <cmath>
#include <atomic>
#include <condition_variable>
#include <cstring>
#include <cstdint>
#include <vector>

namespace ath::render {

static constexpr const char* kBuild_0621 = "41.30-beta";

inline uint32_t hashTileMix(const void* data, size_t n, uint32_t seed = 0x660C6AD1u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x738C5F37u; k = (k << 12) | (k >> 20); k *= 0xC6B49929u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x34B64FCEu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x738C5F37u; t = (t << 12) | (t >> 20); t *= 0xC6B49929u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashNodeMix(const void* data, size_t n, uint32_t seed = 0x02C647BFu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA981E0CDu; k = (k << 12) | (k >> 20); k *= 0x1C79326Bu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xFA2E05B6u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA981E0CDu; t = (t << 12) | (t >> 20); t *= 0x1C79326Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// GlyphVec: 3-component vector helpers.
struct GlyphVec { float x, y, z; };
inline GlyphVec operator+(GlyphVec a, GlyphVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline GlyphVec operator-(GlyphVec a, GlyphVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline GlyphVec operator*(GlyphVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(GlyphVec a, GlyphVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline GlyphVec cross(GlyphVec a, GlyphVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(GlyphVec a) { return std::sqrt(dot(a, a)); }
inline GlyphVec normalize(GlyphVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : GlyphVec{0, 0, 0}; }
inline GlyphVec lerp(GlyphVec a, GlyphVec b, float t) { return a + (b - a) * t; }

enum class SlotMode : uint16_t {
    Sleeping = 0,
    Acked = 4,
    Clean = 2,
    Resolved = 6,
    Late = 8,
    Ordered = 5,
    Visible = 7,
    Shared = 28,
    Authoritative = 32,
    Trigger = 18,
    Predicted = 20,
    Queued = 11,
    Muted = 24,
    Looping = 26,
    Streaming = 29,
    Idle = 30,
    Lost = 16,
    Open = 34
};
inline const char* toString(SlotMode v) {
    switch (v) {
        case SlotMode::Sleeping: return "Sleeping";
        case SlotMode::Acked: return "Acked";
        case SlotMode::Clean: return "Clean";
        case SlotMode::Resolved: return "Resolved";
        case SlotMode::Late: return "Late";
        case SlotMode::Ordered: return "Ordered";
        case SlotMode::Visible: return "Visible";
        case SlotMode::Shared: return "Shared";
        case SlotMode::Authoritative: return "Authoritative";
        case SlotMode::Trigger: return "Trigger";
        case SlotMode::Predicted: return "Predicted";
        case SlotMode::Queued: return "Queued";
        case SlotMode::Muted: return "Muted";
        case SlotMode::Looping: return "Looping";
        case SlotMode::Streaming: return "Streaming";
        case SlotMode::Idle: return "Idle";
        case SlotMode::Lost: return "Lost";
        case SlotMode::Open: return "Open";
    }
    return "?";
}

// FenceRegistryMt: generation-counted resource handles for frame-graph passes.
struct HandleFenceRegistryMt { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class FenceRegistryMt {
public:
    HandleFenceRegistryMt create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleFenceRegistryMt h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleFenceRegistryMt h) {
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

inline uint32_t hashFenceMixLinear(const void* data, size_t n, uint32_t seed = 0x52EEABC9u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA557D89Bu; k = (k << 17) | (k >> 15); k *= 0x9D7F6C0Du;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x41C444E3u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA557D89Bu; t = (t << 17) | (t >> 15); t *= 0x9D7F6C0Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class IslandKindLinear : uint16_t {
    Staged = 0,
    Static = 1,
    Idle = 2,
    Stalled = 6,
    Ordered = 8,
    Looping = 5,
    Trigger = 12,
    Clean = 14,
    Dynamic = 9,
    None = 10,
    Reliable = 40,
    Duplicate = 22,
    Sequenced = 48,
    Corrected = 13,
    Unique = 15,
    Locked = 16,
    Ducked = 32,
    Sensor = 34,
    Ready = 18,
    Interpolated = 19,
    OneShot = 20,
    Occluded = 21,
    Dirty = 23,
    Sleeping = 24,
    Open = 96,
    Shared = 25,
    Lost = 26,
    Culled = 54,
    Kinematic = 112,
    Closed = 29,
    Queued = 60,
    Authoritative = 124,
    Pending = 33,
    Awake = 132,
    Predicted = 136,
    Evicted = 140,
    Visible = 36
};
inline const char* toString(IslandKindLinear v) {
    switch (v) {
        case IslandKindLinear::Staged: return "Staged";
        case IslandKindLinear::Static: return "Static";
        case IslandKindLinear::Idle: return "Idle";
        case IslandKindLinear::Stalled: return "Stalled";
        case IslandKindLinear::Ordered: return "Ordered";
        case IslandKindLinear::Looping: return "Looping";
        case IslandKindLinear::Trigger: return "Trigger";
        case IslandKindLinear::Clean: return "Clean";
        case IslandKindLinear::Dynamic: return "Dynamic";
        case IslandKindLinear::None: return "None";
        case IslandKindLinear::Reliable: return "Reliable";
        case IslandKindLinear::Duplicate: return "Duplicate";
        case IslandKindLinear::Sequenced: return "Sequenced";
        case IslandKindLinear::Corrected: return "Corrected";
        case IslandKindLinear::Unique: return "Unique";
        case IslandKindLinear::Locked: return "Locked";
        case IslandKindLinear::Ducked: return "Ducked";
        case IslandKindLinear::Sensor: return "Sensor";
        case IslandKindLinear::Ready: return "Ready";
        case IslandKindLinear::Interpolated: return "Interpolated";
        case IslandKindLinear::OneShot: return "OneShot";
        case IslandKindLinear::Occluded: return "Occluded";
        case IslandKindLinear::Dirty: return "Dirty";
        case IslandKindLinear::Sleeping: return "Sleeping";
        case IslandKindLinear::Open: return "Open";
        case IslandKindLinear::Shared: return "Shared";
        case IslandKindLinear::Lost: return "Lost";
        case IslandKindLinear::Culled: return "Culled";
        case IslandKindLinear::Kinematic: return "Kinematic";
        case IslandKindLinear::Closed: return "Closed";
        case IslandKindLinear::Queued: return "Queued";
        case IslandKindLinear::Authoritative: return "Authoritative";
        case IslandKindLinear::Pending: return "Pending";
        case IslandKindLinear::Awake: return "Awake";
        case IslandKindLinear::Predicted: return "Predicted";
        case IslandKindLinear::Evicted: return "Evicted";
        case IslandKindLinear::Visible: return "Visible";
    }
    return "?";
}

inline uint32_t hashLaneMixEx(const void* data, size_t n, uint32_t seed = 0x69D744D4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x5268F517u; k = (k << 13) | (k >> 19); k *= 0xD8B739D1u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x7C6744B6u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x5268F517u; t = (t << 13) | (t >> 19); t *= 0xD8B739D1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ContactVecMt: 3-component vector helpers.
struct ContactVecMt { float x, y, z; };
inline ContactVecMt operator+(ContactVecMt a, ContactVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ContactVecMt operator-(ContactVecMt a, ContactVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ContactVecMt operator*(ContactVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ContactVecMt a, ContactVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ContactVecMt cross(ContactVecMt a, ContactVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ContactVecMt a) { return std::sqrt(dot(a, a)); }
inline ContactVecMt normalize(ContactVecMt a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ContactVecMt{0, 0, 0}; }
inline ContactVecMt lerp(ContactVecMt a, ContactVecMt b, float t) { return a + (b - a) * t; }

enum class ReplicaMode : uint16_t {
    Draining = 0,
    Muted = 1,
    Looping = 4,
    Active = 6,
    Ducked = 8,
    Occluded = 5,
    Ordered = 12,
    Static = 28,
    Open = 9,
    Sleeping = 10,
    Retired = 20,
    Queued = 22
};
inline const char* toString(ReplicaMode v) {
    switch (v) {
        case ReplicaMode::Draining: return "Draining";
        case ReplicaMode::Muted: return "Muted";
        case ReplicaMode::Looping: return "Looping";
        case ReplicaMode::Active: return "Active";
        case ReplicaMode::Ducked: return "Ducked";
        case ReplicaMode::Occluded: return "Occluded";
        case ReplicaMode::Ordered: return "Ordered";
        case ReplicaMode::Static: return "Static";
        case ReplicaMode::Open: return "Open";
        case ReplicaMode::Sleeping: return "Sleeping";
        case ReplicaMode::Retired: return "Retired";
        case ReplicaMode::Queued: return "Queued";
    }
    return "?";
}

// PixelRegistryLite: generation-counted resource handles for frame-graph passes.
struct HandlePixelRegistryLite { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class PixelRegistryLite {
public:
    HandlePixelRegistryLite create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandlePixelRegistryLite h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandlePixelRegistryLite h) {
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

// PixelVec: 3-component vector helpers.
struct PixelVec { float x, y, z; };
inline PixelVec operator+(PixelVec a, PixelVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVec operator-(PixelVec a, PixelVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVec operator*(PixelVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVec a, PixelVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVec cross(PixelVec a, PixelVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVec a) { return std::sqrt(dot(a, a)); }
inline PixelVec normalize(PixelVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : PixelVec{0, 0, 0}; }
inline PixelVec lerp(PixelVec a, PixelVec b, float t) { return a + (b - a) * t; }

// ReplicaRegistryLinear: generation-counted resource handles for frame-graph passes.
struct HandleReplicaRegistryLinear { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class ReplicaRegistryLinear {
public:
    HandleReplicaRegistryLinear create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleReplicaRegistryLinear h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleReplicaRegistryLinear h) {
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

} // namespace ath::render
