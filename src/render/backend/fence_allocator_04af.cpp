// src/render/backend/fence_allocator_04af.cpp
// ath engine 41.30-beta -- render/backend
#include <algorithm>
#include <vector>
#include <string>
#include <atomic>
#include <new>
#include <mutex>
#include <cstdlib>
#include <array>
#include "ath/core/region_cache_011a.h"
#include "ath/audio/shard_tree_04a8.h"

namespace ath::render {

static constexpr const char* kBuild_04af = "41.30-beta";

inline uint32_t hashEpochMix(const void* data, size_t n, uint32_t seed = 0xF8294C01u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9CAA5AD5u; k = (k << 13) | (k >> 19); k *= 0xDED822D9u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x39D0239Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9CAA5AD5u; t = (t << 13) | (t >> 19); t *= 0xDED822D9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CursorRegistry: generation-counted resource handles for frame-graph passes.
struct HandleCursorRegistry { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class CursorRegistry {
public:
    HandleCursorRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleCursorRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleCursorRegistry h) {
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

inline uint32_t hashRegionMix(const void* data, size_t n, uint32_t seed = 0x4DF68924u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7924610Du; k = (k << 14) | (k >> 18); k *= 0x8E068923u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xA5BCE28Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7924610Du; t = (t << 14) | (t >> 18); t *= 0x8E068923u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class BatchModeShared : uint16_t {
    Locked = 0,
    Closed = 1,
    Static = 8,
    Acked = 12,
    Staged = 16,
    Visible = 20,
    Stalled = 13,
    Trigger = 14,
    Sensor = 32,
    Lost = 18,
    Ready = 40,
    Streaming = 44,
    Shared = 15,
    Queued = 26
};
inline const char* toString(BatchModeShared v) {
    switch (v) {
        case BatchModeShared::Locked: return "Locked";
        case BatchModeShared::Closed: return "Closed";
        case BatchModeShared::Static: return "Static";
        case BatchModeShared::Acked: return "Acked";
        case BatchModeShared::Staged: return "Staged";
        case BatchModeShared::Visible: return "Visible";
        case BatchModeShared::Stalled: return "Stalled";
        case BatchModeShared::Trigger: return "Trigger";
        case BatchModeShared::Sensor: return "Sensor";
        case BatchModeShared::Lost: return "Lost";
        case BatchModeShared::Ready: return "Ready";
        case BatchModeShared::Streaming: return "Streaming";
        case BatchModeShared::Shared: return "Shared";
        case BatchModeShared::Queued: return "Queued";
    }
    return "?";
}

// PixelSink: ring of formatted log records; oldest overwritten when full.
class PixelSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 1024];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 1024 ? head_ : 1024; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class AnchorModeStable : uint16_t {
    Staged = 0,
    Unique = 2,
    Pending = 3,
    Queued = 12,
    Ordered = 4,
    Retired = 5,
    Idle = 6,
    OneShot = 28,
    Corrected = 32,
    None = 36,
    Static = 10,
    Culled = 22,
    Resident = 24,
    Reliable = 52,
    Looping = 56,
    Kinematic = 30,
    Sequenced = 16,
    Authoritative = 68,
    Draining = 18,
    Faded = 38,
    Open = 20,
    Predicted = 21,
    Acked = 23,
    Visible = 25,
    Clean = 96,
    Closed = 26,
    Streaming = 104,
    Evicted = 54,
    Interpolated = 29,
    Ducked = 58,
    Trigger = 31,
    Stalled = 62,
    Muted = 128,
    Shared = 66,
    Active = 136,
    Awake = 70,
    Locked = 37,
    Late = 39,
    Sensor = 152,
    Dynamic = 156
};
inline const char* toString(AnchorModeStable v) {
    switch (v) {
        case AnchorModeStable::Staged: return "Staged";
        case AnchorModeStable::Unique: return "Unique";
        case AnchorModeStable::Pending: return "Pending";
        case AnchorModeStable::Queued: return "Queued";
        case AnchorModeStable::Ordered: return "Ordered";
        case AnchorModeStable::Retired: return "Retired";
        case AnchorModeStable::Idle: return "Idle";
        case AnchorModeStable::OneShot: return "OneShot";
        case AnchorModeStable::Corrected: return "Corrected";
        case AnchorModeStable::None: return "None";
        case AnchorModeStable::Static: return "Static";
        case AnchorModeStable::Culled: return "Culled";
        case AnchorModeStable::Resident: return "Resident";
        case AnchorModeStable::Reliable: return "Reliable";
        case AnchorModeStable::Looping: return "Looping";
        case AnchorModeStable::Kinematic: return "Kinematic";
        case AnchorModeStable::Sequenced: return "Sequenced";
        case AnchorModeStable::Authoritative: return "Authoritative";
        case AnchorModeStable::Draining: return "Draining";
        case AnchorModeStable::Faded: return "Faded";
        case AnchorModeStable::Open: return "Open";
        case AnchorModeStable::Predicted: return "Predicted";
        case AnchorModeStable::Acked: return "Acked";
        case AnchorModeStable::Visible: return "Visible";
        case AnchorModeStable::Clean: return "Clean";
        case AnchorModeStable::Closed: return "Closed";
        case AnchorModeStable::Streaming: return "Streaming";
        case AnchorModeStable::Evicted: return "Evicted";
        case AnchorModeStable::Interpolated: return "Interpolated";
        case AnchorModeStable::Ducked: return "Ducked";
        case AnchorModeStable::Trigger: return "Trigger";
        case AnchorModeStable::Stalled: return "Stalled";
        case AnchorModeStable::Muted: return "Muted";
        case AnchorModeStable::Shared: return "Shared";
        case AnchorModeStable::Active: return "Active";
        case AnchorModeStable::Awake: return "Awake";
        case AnchorModeStable::Locked: return "Locked";
        case AnchorModeStable::Late: return "Late";
        case AnchorModeStable::Sensor: return "Sensor";
        case AnchorModeStable::Dynamic: return "Dynamic";
    }
    return "?";
}

// SocketRegistryStable: generation-counted resource handles for frame-graph passes.
struct HandleSocketRegistryStable { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class SocketRegistryStable {
public:
    HandleSocketRegistryStable create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleSocketRegistryStable h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleSocketRegistryStable h) {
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

enum class EpochStateShared : uint16_t {
    Unreliable = 0,
    Lost = 4,
    OneShot = 8,
    Active = 6,
    Ready = 5,
    Retired = 10,
    Occluded = 7,
    Trigger = 28,
    Dynamic = 9,
    Static = 11,
    Shared = 20,
    Resolved = 12,
    Clean = 13,
    Staged = 52,
    Reliable = 14,
    Idle = 15,
    Ducked = 32,
    Awake = 17,
    Stalled = 18,
    Evicted = 38,
    Visible = 40
};
inline const char* toString(EpochStateShared v) {
    switch (v) {
        case EpochStateShared::Unreliable: return "Unreliable";
        case EpochStateShared::Lost: return "Lost";
        case EpochStateShared::OneShot: return "OneShot";
        case EpochStateShared::Active: return "Active";
        case EpochStateShared::Ready: return "Ready";
        case EpochStateShared::Retired: return "Retired";
        case EpochStateShared::Occluded: return "Occluded";
        case EpochStateShared::Trigger: return "Trigger";
        case EpochStateShared::Dynamic: return "Dynamic";
        case EpochStateShared::Static: return "Static";
        case EpochStateShared::Shared: return "Shared";
        case EpochStateShared::Resolved: return "Resolved";
        case EpochStateShared::Clean: return "Clean";
        case EpochStateShared::Staged: return "Staged";
        case EpochStateShared::Reliable: return "Reliable";
        case EpochStateShared::Idle: return "Idle";
        case EpochStateShared::Ducked: return "Ducked";
        case EpochStateShared::Awake: return "Awake";
        case EpochStateShared::Stalled: return "Stalled";
        case EpochStateShared::Evicted: return "Evicted";
        case EpochStateShared::Visible: return "Visible";
    }
    return "?";
}

enum class ShardKindShared : uint16_t {
    Predicted = 0,
    Corrected = 2,
    Closed = 3,
    Draining = 4,
    Ordered = 5,
    Dirty = 6,
    Visible = 7,
    Streaming = 8,
    Ducked = 32,
    Acked = 36,
    Kinematic = 20,
    Muted = 11,
    Occluded = 12,
    Locked = 52,
    Duplicate = 56,
    Stalled = 60,
    OneShot = 16,
    Queued = 17,
    Clean = 18,
    Ready = 19,
    Staged = 40,
    Sequenced = 42
};
inline const char* toString(ShardKindShared v) {
    switch (v) {
        case ShardKindShared::Predicted: return "Predicted";
        case ShardKindShared::Corrected: return "Corrected";
        case ShardKindShared::Closed: return "Closed";
        case ShardKindShared::Draining: return "Draining";
        case ShardKindShared::Ordered: return "Ordered";
        case ShardKindShared::Dirty: return "Dirty";
        case ShardKindShared::Visible: return "Visible";
        case ShardKindShared::Streaming: return "Streaming";
        case ShardKindShared::Ducked: return "Ducked";
        case ShardKindShared::Acked: return "Acked";
        case ShardKindShared::Kinematic: return "Kinematic";
        case ShardKindShared::Muted: return "Muted";
        case ShardKindShared::Occluded: return "Occluded";
        case ShardKindShared::Locked: return "Locked";
        case ShardKindShared::Duplicate: return "Duplicate";
        case ShardKindShared::Stalled: return "Stalled";
        case ShardKindShared::OneShot: return "OneShot";
        case ShardKindShared::Queued: return "Queued";
        case ShardKindShared::Clean: return "Clean";
        case ShardKindShared::Ready: return "Ready";
        case ShardKindShared::Staged: return "Staged";
        case ShardKindShared::Sequenced: return "Sequenced";
    }
    return "?";
}

inline uint32_t hashShardMixDense(const void* data, size_t n, uint32_t seed = 0xC29EAFF4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD58E4A59u; k = (k << 14) | (k >> 18); k *= 0xBC7B8315u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xB1D25ED4u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD58E4A59u; t = (t << 14) | (t >> 18); t *= 0xBC7B8315u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// NodeRegistry: generation-counted resource handles for frame-graph passes.
struct HandleNodeRegistry { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class NodeRegistry {
public:
    HandleNodeRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleNodeRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleNodeRegistry h) {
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

inline uint32_t hashChannelMixStable(const void* data, size_t n, uint32_t seed = 0xAE2A879Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x36993163u; k = (k << 13) | (k >> 19); k *= 0xFF0BFC67u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x01A48781u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x36993163u; t = (t << 13) | (t >> 19); t *= 0xFF0BFC67u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// AnchorVec: 3-component vector helpers.
struct AnchorVec { float x, y, z; };
inline AnchorVec operator+(AnchorVec a, AnchorVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline AnchorVec operator-(AnchorVec a, AnchorVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline AnchorVec operator*(AnchorVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(AnchorVec a, AnchorVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline AnchorVec cross(AnchorVec a, AnchorVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(AnchorVec a) { return std::sqrt(dot(a, a)); }
inline AnchorVec normalize(AnchorVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : AnchorVec{0, 0, 0}; }
inline AnchorVec lerp(AnchorVec a, AnchorVec b, float t) { return a + (b - a) * t; }

enum class EntryKind : uint16_t {
    Lost = 0,
    None = 1,
    Active = 2,
    Ready = 6,
    Corrected = 4,
    Predicted = 10,
    Sequenced = 24,
    Ordered = 28,
    Acked = 16,
    Queued = 36,
    Muted = 11,
    Sensor = 12,
    Awake = 25,
    Looping = 26,
    Reliable = 29,
    Visible = 30,
    Late = 17
};
inline const char* toString(EntryKind v) {
    switch (v) {
        case EntryKind::Lost: return "Lost";
        case EntryKind::None: return "None";
        case EntryKind::Active: return "Active";
        case EntryKind::Ready: return "Ready";
        case EntryKind::Corrected: return "Corrected";
        case EntryKind::Predicted: return "Predicted";
        case EntryKind::Sequenced: return "Sequenced";
        case EntryKind::Ordered: return "Ordered";
        case EntryKind::Acked: return "Acked";
        case EntryKind::Queued: return "Queued";
        case EntryKind::Muted: return "Muted";
        case EntryKind::Sensor: return "Sensor";
        case EntryKind::Awake: return "Awake";
        case EntryKind::Looping: return "Looping";
        case EntryKind::Reliable: return "Reliable";
        case EntryKind::Visible: return "Visible";
        case EntryKind::Late: return "Late";
    }
    return "?";
}

// ShardVecSparse: 3-component vector helpers.
struct ShardVecSparse { float x, y, z; };
inline ShardVecSparse operator+(ShardVecSparse a, ShardVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVecSparse operator-(ShardVecSparse a, ShardVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVecSparse operator*(ShardVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVecSparse a, ShardVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVecSparse cross(ShardVecSparse a, ShardVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVecSparse a) { return std::sqrt(dot(a, a)); }
inline ShardVecSparse normalize(ShardVecSparse a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ShardVecSparse{0, 0, 0}; }
inline ShardVecSparse lerp(ShardVecSparse a, ShardVecSparse b, float t) { return a + (b - a) * t; }

// HandleVecFast: 3-component vector helpers.
struct HandleVecFast { float x, y, z; };
inline HandleVecFast operator+(HandleVecFast a, HandleVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVecFast operator-(HandleVecFast a, HandleVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVecFast operator*(HandleVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVecFast a, HandleVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVecFast cross(HandleVecFast a, HandleVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVecFast a) { return std::sqrt(dot(a, a)); }
inline HandleVecFast normalize(HandleVecFast a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : HandleVecFast{0, 0, 0}; }
inline HandleVecFast lerp(HandleVecFast a, HandleVecFast b, float t) { return a + (b - a) * t; }

enum class IslandState : uint16_t {
    Unreliable = 0,
    Streaming = 4,
    Faded = 2,
    Ducked = 3,
    Lost = 5,
    Closed = 6,
    OneShot = 12,
    Visible = 7,
    Resident = 8,
    Shared = 9,
    Predicted = 10,
    Unique = 11,
    Sensor = 48,
    Static = 52,
    Interpolated = 14,
    Occluded = 60,
    Culled = 16,
    Looping = 68,
    Kinematic = 72,
    Ordered = 76,
    Queued = 40,
    Active = 42,
    Evicted = 22,
    Reliable = 46,
    Clean = 24,
    Sleeping = 25,
    Late = 26,
    Stalled = 27,
    Trigger = 28,
    Dynamic = 29,
    None = 61,
    Muted = 31,
    Idle = 64,
    Sequenced = 66,
    Retired = 34
};
inline const char* toString(IslandState v) {
    switch (v) {
        case IslandState::Unreliable: return "Unreliable";
        case IslandState::Streaming: return "Streaming";
        case IslandState::Faded: return "Faded";
        case IslandState::Ducked: return "Ducked";
        case IslandState::Lost: return "Lost";
        case IslandState::Closed: return "Closed";
        case IslandState::OneShot: return "OneShot";
        case IslandState::Visible: return "Visible";
        case IslandState::Resident: return "Resident";
        case IslandState::Shared: return "Shared";
        case IslandState::Predicted: return "Predicted";
        case IslandState::Unique: return "Unique";
        case IslandState::Sensor: return "Sensor";
        case IslandState::Static: return "Static";
        case IslandState::Interpolated: return "Interpolated";
        case IslandState::Occluded: return "Occluded";
        case IslandState::Culled: return "Culled";
        case IslandState::Looping: return "Looping";
        case IslandState::Kinematic: return "Kinematic";
        case IslandState::Ordered: return "Ordered";
        case IslandState::Queued: return "Queued";
        case IslandState::Active: return "Active";
        case IslandState::Evicted: return "Evicted";
        case IslandState::Reliable: return "Reliable";
        case IslandState::Clean: return "Clean";
        case IslandState::Sleeping: return "Sleeping";
        case IslandState::Late: return "Late";
        case IslandState::Stalled: return "Stalled";
        case IslandState::Trigger: return "Trigger";
        case IslandState::Dynamic: return "Dynamic";
        case IslandState::None: return "None";
        case IslandState::Muted: return "Muted";
        case IslandState::Idle: return "Idle";
        case IslandState::Sequenced: return "Sequenced";
        case IslandState::Retired: return "Retired";
    }
    return "?";
}

enum class ShardState : uint16_t {
    Shared = 0,
    Ducked = 1,
    Staged = 2,
    Sequenced = 3,
    Kinematic = 4,
    Streaming = 10,
    None = 12,
    Locked = 28,
    Retired = 8,
    Stalled = 9,
    Resolved = 11,
    Open = 44,
    Unreliable = 13,
    Lost = 52,
    Reliable = 56,
    Sleeping = 60,
    Idle = 64,
    Muted = 34,
    Clean = 18,
    Predicted = 19,
    Evicted = 20,
    Static = 84,
    Draining = 45,
    Queued = 23,
    Acked = 24,
    Authoritative = 100,
    Awake = 26,
    Looping = 27,
    Sensor = 112,
    Culled = 58,
    Corrected = 30,
    Dirty = 31,
    Ordered = 32,
    Ready = 66,
    Dynamic = 35,
    Resident = 36
};
inline const char* toString(ShardState v) {
    switch (v) {
        case ShardState::Shared: return "Shared";
        case ShardState::Ducked: return "Ducked";
        case ShardState::Staged: return "Staged";
        case ShardState::Sequenced: return "Sequenced";
        case ShardState::Kinematic: return "Kinematic";
        case ShardState::Streaming: return "Streaming";
        case ShardState::None: return "None";
        case ShardState::Locked: return "Locked";
        case ShardState::Retired: return "Retired";
        case ShardState::Stalled: return "Stalled";
        case ShardState::Resolved: return "Resolved";
        case ShardState::Open: return "Open";
        case ShardState::Unreliable: return "Unreliable";
        case ShardState::Lost: return "Lost";
        case ShardState::Reliable: return "Reliable";
        case ShardState::Sleeping: return "Sleeping";
        case ShardState::Idle: return "Idle";
        case ShardState::Muted: return "Muted";
        case ShardState::Clean: return "Clean";
        case ShardState::Predicted: return "Predicted";
        case ShardState::Evicted: return "Evicted";
        case ShardState::Static: return "Static";
        case ShardState::Draining: return "Draining";
        case ShardState::Queued: return "Queued";
        case ShardState::Acked: return "Acked";
        case ShardState::Authoritative: return "Authoritative";
        case ShardState::Awake: return "Awake";
        case ShardState::Looping: return "Looping";
        case ShardState::Sensor: return "Sensor";
        case ShardState::Culled: return "Culled";
        case ShardState::Corrected: return "Corrected";
        case ShardState::Dirty: return "Dirty";
        case ShardState::Ordered: return "Ordered";
        case ShardState::Ready: return "Ready";
        case ShardState::Dynamic: return "Dynamic";
        case ShardState::Resident: return "Resident";
    }
    return "?";
}

} // namespace ath::render
