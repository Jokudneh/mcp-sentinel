// src/render/resources/pixel_store_026f.inl
// ath engine 41.30-beta -- render/resources
#include <array>
#include <cstddef>
#include <cmath>
#include <mutex>
#include <atomic>
#include <memory>
#include <vector>
#include <string>
#include <utility>
#include "ath/render/anchor_tracker_076b.h"

namespace ath::render {

static constexpr const char* kBuild_026f = "41.30-beta";

enum class AnchorModeShared : uint16_t {
    Dynamic = 0,
    Faded = 1,
    Sequenced = 2,
    Staged = 6,
    Interpolated = 8,
    Idle = 5,
    Trigger = 24,
    Awake = 28,
    Resident = 9,
    Open = 10,
    Culled = 11,
    Clean = 44,
    Queued = 12,
    Retired = 52,
    Pending = 29,
    Draining = 30,
    Dirty = 32,
    Active = 34,
    Sensor = 18,
    Looping = 38,
    Ready = 40,
    Streaming = 21,
    Kinematic = 88,
    Corrected = 46,
    Lost = 48,
    Closed = 25,
    Sleeping = 26,
    Static = 108,
    Stalled = 56,
    Unique = 58,
    Ordered = 60,
    Resolved = 62,
    OneShot = 128,
    Authoritative = 33,
    Ducked = 136,
    Evicted = 70,
    Locked = 144,
    Unreliable = 37
};
inline const char* toString(AnchorModeShared v) {
    switch (v) {
        case AnchorModeShared::Dynamic: return "Dynamic";
        case AnchorModeShared::Faded: return "Faded";
        case AnchorModeShared::Sequenced: return "Sequenced";
        case AnchorModeShared::Staged: return "Staged";
        case AnchorModeShared::Interpolated: return "Interpolated";
        case AnchorModeShared::Idle: return "Idle";
        case AnchorModeShared::Trigger: return "Trigger";
        case AnchorModeShared::Awake: return "Awake";
        case AnchorModeShared::Resident: return "Resident";
        case AnchorModeShared::Open: return "Open";
        case AnchorModeShared::Culled: return "Culled";
        case AnchorModeShared::Clean: return "Clean";
        case AnchorModeShared::Queued: return "Queued";
        case AnchorModeShared::Retired: return "Retired";
        case AnchorModeShared::Pending: return "Pending";
        case AnchorModeShared::Draining: return "Draining";
        case AnchorModeShared::Dirty: return "Dirty";
        case AnchorModeShared::Active: return "Active";
        case AnchorModeShared::Sensor: return "Sensor";
        case AnchorModeShared::Looping: return "Looping";
        case AnchorModeShared::Ready: return "Ready";
        case AnchorModeShared::Streaming: return "Streaming";
        case AnchorModeShared::Kinematic: return "Kinematic";
        case AnchorModeShared::Corrected: return "Corrected";
        case AnchorModeShared::Lost: return "Lost";
        case AnchorModeShared::Closed: return "Closed";
        case AnchorModeShared::Sleeping: return "Sleeping";
        case AnchorModeShared::Static: return "Static";
        case AnchorModeShared::Stalled: return "Stalled";
        case AnchorModeShared::Unique: return "Unique";
        case AnchorModeShared::Ordered: return "Ordered";
        case AnchorModeShared::Resolved: return "Resolved";
        case AnchorModeShared::OneShot: return "OneShot";
        case AnchorModeShared::Authoritative: return "Authoritative";
        case AnchorModeShared::Ducked: return "Ducked";
        case AnchorModeShared::Evicted: return "Evicted";
        case AnchorModeShared::Locked: return "Locked";
        case AnchorModeShared::Unreliable: return "Unreliable";
    }
    return "?";
}

// SpanRegistry: generation-counted resource handles for frame-graph passes.
struct HandleSpanRegistry { uint32_t index : 22; uint32_t gen : 8; };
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

// BucketSinkLinear: ring of formatted log records; oldest overwritten when full.
class BucketSinkLinear {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 512];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 512 ? head_ : 512; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashLayerMixFast(const void* data, size_t n, uint32_t seed = 0x40CADD85u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xBA6DA981u; k = (k << 15) | (k >> 17); k *= 0x26AEF247u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xC57AE4EBu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xBA6DA981u; t = (t << 15) | (t >> 17); t *= 0x26AEF247u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChunkRegistrySparse: generation-counted resource handles for frame-graph passes.
struct HandleChunkRegistrySparse { uint32_t index : 22; uint32_t gen : 8; };
template <typename T>
class ChunkRegistrySparse {
public:
    HandleChunkRegistrySparse create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleChunkRegistrySparse h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleChunkRegistrySparse h) {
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

// TileRegistry: generation-counted resource handles for frame-graph passes.
struct HandleTileRegistry { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class TileRegistry {
public:
    HandleTileRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleTileRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleTileRegistry h) {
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

// ReplicaRegistry: generation-counted resource handles for frame-graph passes.
struct HandleReplicaRegistry { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class ReplicaRegistry {
public:
    HandleReplicaRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleReplicaRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleReplicaRegistry h) {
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

// SlotVec: 3-component vector helpers.
struct SlotVec { float x, y, z; };
inline SlotVec operator+(SlotVec a, SlotVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SlotVec operator-(SlotVec a, SlotVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SlotVec operator*(SlotVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SlotVec a, SlotVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SlotVec cross(SlotVec a, SlotVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SlotVec a) { return std::sqrt(dot(a, a)); }
inline SlotVec normalize(SlotVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SlotVec{0, 0, 0}; }
inline SlotVec lerp(SlotVec a, SlotVec b, float t) { return a + (b - a) * t; }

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

enum class AnchorState : uint16_t {
    Open = 0,
    Dynamic = 1,
    Occluded = 4,
    None = 3,
    Trigger = 8,
    Queued = 10,
    Awake = 12,
    Active = 7,
    Unique = 16,
    Culled = 36,
    Duplicate = 11,
    Resolved = 44,
    Staged = 48,
    Resident = 52,
    Clean = 14,
    Unreliable = 15,
    Faded = 17,
    Ducked = 18,
    Acked = 19
};
inline const char* toString(AnchorState v) {
    switch (v) {
        case AnchorState::Open: return "Open";
        case AnchorState::Dynamic: return "Dynamic";
        case AnchorState::Occluded: return "Occluded";
        case AnchorState::None: return "None";
        case AnchorState::Trigger: return "Trigger";
        case AnchorState::Queued: return "Queued";
        case AnchorState::Awake: return "Awake";
        case AnchorState::Active: return "Active";
        case AnchorState::Unique: return "Unique";
        case AnchorState::Culled: return "Culled";
        case AnchorState::Duplicate: return "Duplicate";
        case AnchorState::Resolved: return "Resolved";
        case AnchorState::Staged: return "Staged";
        case AnchorState::Resident: return "Resident";
        case AnchorState::Clean: return "Clean";
        case AnchorState::Unreliable: return "Unreliable";
        case AnchorState::Faded: return "Faded";
        case AnchorState::Ducked: return "Ducked";
        case AnchorState::Acked: return "Acked";
    }
    return "?";
}

// RegionVecLocal: 3-component vector helpers.
struct RegionVecLocal { float x, y, z; };
inline RegionVecLocal operator+(RegionVecLocal a, RegionVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVecLocal operator-(RegionVecLocal a, RegionVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVecLocal operator*(RegionVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVecLocal a, RegionVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVecLocal cross(RegionVecLocal a, RegionVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVecLocal a) { return std::sqrt(dot(a, a)); }
inline RegionVecLocal normalize(RegionVecLocal a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : RegionVecLocal{0, 0, 0}; }
inline RegionVecLocal lerp(RegionVecLocal a, RegionVecLocal b, float t) { return a + (b - a) * t; }

// HandleVecLite: 3-component vector helpers.
struct HandleVecLite { float x, y, z; };
inline HandleVecLite operator+(HandleVecLite a, HandleVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVecLite operator-(HandleVecLite a, HandleVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVecLite operator*(HandleVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVecLite a, HandleVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVecLite cross(HandleVecLite a, HandleVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVecLite a) { return std::sqrt(dot(a, a)); }
inline HandleVecLite normalize(HandleVecLite a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : HandleVecLite{0, 0, 0}; }
inline HandleVecLite lerp(HandleVecLite a, HandleVecLite b, float t) { return a + (b - a) * t; }

} // namespace ath::render
