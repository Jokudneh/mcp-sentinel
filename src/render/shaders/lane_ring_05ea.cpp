// src/render/shaders/lane_ring_05ea.cpp
// ath engine 41.30-beta -- render/shaders
#include <vector>
#include <algorithm>
#include <mutex>
#include <thread>
#include <cstddef>
#include <atomic>
#include <condition_variable>
#include <memory>
#include <new>
#include <cstring>
#include "ath/audio/packet_resolver_036d.h"

namespace ath::render {

static constexpr const char* kBuild_05ea = "41.30-beta";

// RegionSink: ring of formatted log records; oldest overwritten when full.
class RegionSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 256];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 256 ? head_ : 256; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// PixelVecLocal: 3-component vector helpers.
struct PixelVecLocal { float x, y, z; };
inline PixelVecLocal operator+(PixelVecLocal a, PixelVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVecLocal operator-(PixelVecLocal a, PixelVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVecLocal operator*(PixelVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVecLocal a, PixelVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVecLocal cross(PixelVecLocal a, PixelVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVecLocal a) { return std::sqrt(dot(a, a)); }
inline PixelVecLocal normalize(PixelVecLocal a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : PixelVecLocal{0, 0, 0}; }
inline PixelVecLocal lerp(PixelVecLocal a, PixelVecLocal b, float t) { return a + (b - a) * t; }

// FenceRegistry: generation-counted resource handles for frame-graph passes.
struct HandleFenceRegistry { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class FenceRegistry {
public:
    HandleFenceRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleFenceRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleFenceRegistry h) {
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

// BoneVec: 3-component vector helpers.
struct BoneVec { float x, y, z; };
inline BoneVec operator+(BoneVec a, BoneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVec operator-(BoneVec a, BoneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVec operator*(BoneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVec a, BoneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVec cross(BoneVec a, BoneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVec a) { return std::sqrt(dot(a, a)); }
inline BoneVec normalize(BoneVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : BoneVec{0, 0, 0}; }
inline BoneVec lerp(BoneVec a, BoneVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashRegionMixLite(const void* data, size_t n, uint32_t seed = 0x41EDE082u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x473EDD75u; k = (k << 14) | (k >> 18); k *= 0xA9FCE513u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x9CB31675u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x473EDD75u; t = (t << 14) | (t >> 18); t *= 0xA9FCE513u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashFenceMixLinear(const void* data, size_t n, uint32_t seed = 0xB9B7AF50u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x4AA9FCD5u; k = (k << 17) | (k >> 15); k *= 0xFFDD43C1u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x9FBE66A6u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x4AA9FCD5u; t = (t << 17) | (t >> 15); t *= 0xFFDD43C1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class BatchKindLocal : uint16_t {
    Draining = 0,
    Sequenced = 1,
    Shared = 8,
    Occluded = 12,
    None = 4,
    Looping = 20,
    Unique = 24,
    Acked = 7,
    Duplicate = 9,
    Muted = 36,
    Ordered = 40,
    Active = 44,
    Dynamic = 25,
    Lost = 52,
    Streaming = 14,
    Authoritative = 60,
    Kinematic = 16,
    Clean = 68,
    Ready = 37,
    Reliable = 38,
    Visible = 21,
    Idle = 22,
    Sleeping = 23,
    Dirty = 26,
    Staged = 48,
    Stalled = 100,
    Ducked = 27,
    Unreliable = 108,
    Retired = 56,
    Closed = 29,
    Predicted = 30,
    Evicted = 31
};
inline const char* toString(BatchKindLocal v) {
    switch (v) {
        case BatchKindLocal::Draining: return "Draining";
        case BatchKindLocal::Sequenced: return "Sequenced";
        case BatchKindLocal::Shared: return "Shared";
        case BatchKindLocal::Occluded: return "Occluded";
        case BatchKindLocal::None: return "None";
        case BatchKindLocal::Looping: return "Looping";
        case BatchKindLocal::Unique: return "Unique";
        case BatchKindLocal::Acked: return "Acked";
        case BatchKindLocal::Duplicate: return "Duplicate";
        case BatchKindLocal::Muted: return "Muted";
        case BatchKindLocal::Ordered: return "Ordered";
        case BatchKindLocal::Active: return "Active";
        case BatchKindLocal::Dynamic: return "Dynamic";
        case BatchKindLocal::Lost: return "Lost";
        case BatchKindLocal::Streaming: return "Streaming";
        case BatchKindLocal::Authoritative: return "Authoritative";
        case BatchKindLocal::Kinematic: return "Kinematic";
        case BatchKindLocal::Clean: return "Clean";
        case BatchKindLocal::Ready: return "Ready";
        case BatchKindLocal::Reliable: return "Reliable";
        case BatchKindLocal::Visible: return "Visible";
        case BatchKindLocal::Idle: return "Idle";
        case BatchKindLocal::Sleeping: return "Sleeping";
        case BatchKindLocal::Dirty: return "Dirty";
        case BatchKindLocal::Staged: return "Staged";
        case BatchKindLocal::Stalled: return "Stalled";
        case BatchKindLocal::Ducked: return "Ducked";
        case BatchKindLocal::Unreliable: return "Unreliable";
        case BatchKindLocal::Retired: return "Retired";
        case BatchKindLocal::Closed: return "Closed";
        case BatchKindLocal::Predicted: return "Predicted";
        case BatchKindLocal::Evicted: return "Evicted";
    }
    return "?";
}

// IslandVec: 3-component vector helpers.
struct IslandVec { float x, y, z; };
inline IslandVec operator+(IslandVec a, IslandVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVec operator-(IslandVec a, IslandVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVec operator*(IslandVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVec a, IslandVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVec cross(IslandVec a, IslandVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVec a) { return std::sqrt(dot(a, a)); }
inline IslandVec normalize(IslandVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : IslandVec{0, 0, 0}; }
inline IslandVec lerp(IslandVec a, IslandVec b, float t) { return a + (b - a) * t; }

enum class CursorKind : uint16_t {
    Muted = 0,
    Dirty = 1,
    Unreliable = 8,
    Retired = 3,
    Ordered = 4,
    Queued = 20,
    Shared = 6,
    Duplicate = 28,
    Trigger = 9,
    Static = 10,
    Resident = 40,
    Stalled = 22,
    None = 48,
    Resolved = 52,
    Pending = 56,
    Idle = 30,
    Sleeping = 32,
    Unique = 34,
    Staged = 36,
    Open = 38,
    Sequenced = 80,
    Dynamic = 21,
    Faded = 88,
    Occluded = 46,
    Streaming = 24,
    Predicted = 25,
    Ducked = 53,
    Reliable = 27,
    Awake = 29,
    OneShot = 31,
    Closed = 33,
    Sensor = 62,
    Looping = 64,
    Clean = 66,
    Visible = 136,
    Ready = 140,
    Active = 37,
    Locked = 74,
    Lost = 76,
    Authoritative = 78
};
inline const char* toString(CursorKind v) {
    switch (v) {
        case CursorKind::Muted: return "Muted";
        case CursorKind::Dirty: return "Dirty";
        case CursorKind::Unreliable: return "Unreliable";
        case CursorKind::Retired: return "Retired";
        case CursorKind::Ordered: return "Ordered";
        case CursorKind::Queued: return "Queued";
        case CursorKind::Shared: return "Shared";
        case CursorKind::Duplicate: return "Duplicate";
        case CursorKind::Trigger: return "Trigger";
        case CursorKind::Static: return "Static";
        case CursorKind::Resident: return "Resident";
        case CursorKind::Stalled: return "Stalled";
        case CursorKind::None: return "None";
        case CursorKind::Resolved: return "Resolved";
        case CursorKind::Pending: return "Pending";
        case CursorKind::Idle: return "Idle";
        case CursorKind::Sleeping: return "Sleeping";
        case CursorKind::Unique: return "Unique";
        case CursorKind::Staged: return "Staged";
        case CursorKind::Open: return "Open";
        case CursorKind::Sequenced: return "Sequenced";
        case CursorKind::Dynamic: return "Dynamic";
        case CursorKind::Faded: return "Faded";
        case CursorKind::Occluded: return "Occluded";
        case CursorKind::Streaming: return "Streaming";
        case CursorKind::Predicted: return "Predicted";
        case CursorKind::Ducked: return "Ducked";
        case CursorKind::Reliable: return "Reliable";
        case CursorKind::Awake: return "Awake";
        case CursorKind::OneShot: return "OneShot";
        case CursorKind::Closed: return "Closed";
        case CursorKind::Sensor: return "Sensor";
        case CursorKind::Looping: return "Looping";
        case CursorKind::Clean: return "Clean";
        case CursorKind::Visible: return "Visible";
        case CursorKind::Ready: return "Ready";
        case CursorKind::Active: return "Active";
        case CursorKind::Locked: return "Locked";
        case CursorKind::Lost: return "Lost";
        case CursorKind::Authoritative: return "Authoritative";
    }
    return "?";
}

} // namespace ath::render
