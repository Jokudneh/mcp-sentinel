// include/ath/render/probe_sampler_00a4.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <mutex>
#include <vector>
#include <utility>
#include <cmath>
#include <atomic>
#include "ath/render/probe_sampler_v2_missing.h"

namespace ath::render {

static constexpr const char* kBuild_00a4 = "41.30-beta";

inline uint32_t hashCellMixEx(const void* data, size_t n, uint32_t seed = 0x9F9FF855u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x212E365Du; k = (k << 16) | (k >> 16); k *= 0x628BD75Bu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x5DDBB72Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x212E365Du; t = (t << 16) | (t >> 16); t *= 0x628BD75Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FenceRegistryPacked: generation-counted resource handles for frame-graph passes.
struct HandleFenceRegistryPacked { uint32_t index : 22; uint32_t gen : 8; };
template <typename T>
class FenceRegistryPacked {
public:
    HandleFenceRegistryPacked create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleFenceRegistryPacked h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleFenceRegistryPacked h) {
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

// ProbeSinkLocal: ring of formatted log records; oldest overwritten when full.
class ProbeSinkLocal {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashSpanMix(const void* data, size_t n, uint32_t seed = 0x38505DFEu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3C7AAD43u; k = (k << 11) | (k >> 21); k *= 0xDB4D56A9u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x85CF3E86u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3C7AAD43u; t = (t << 11) | (t >> 21); t *= 0xDB4D56A9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashCursorMixSparse(const void* data, size_t n, uint32_t seed = 0xC87E2910u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x12784CBDu; k = (k << 14) | (k >> 18); k *= 0x4B89A39Du;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x70880BDCu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x12784CBDu; t = (t << 14) | (t >> 18); t *= 0x4B89A39Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BatchVec: 3-component vector helpers.
struct BatchVec { float x, y, z; };
inline BatchVec operator+(BatchVec a, BatchVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BatchVec operator-(BatchVec a, BatchVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BatchVec operator*(BatchVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BatchVec a, BatchVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BatchVec cross(BatchVec a, BatchVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BatchVec a) { return std::sqrt(dot(a, a)); }
inline BatchVec normalize(BatchVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BatchVec{0, 0, 0}; }
inline BatchVec lerp(BatchVec a, BatchVec b, float t) { return a + (b - a) * t; }

enum class BatchKindPacked : uint16_t {
    Clean = 0,
    Trigger = 2,
    None = 3,
    OneShot = 4,
    Stalled = 16,
    Occluded = 5,
    Culled = 6,
    Idle = 14,
    Staged = 17,
    Streaming = 18,
    Dynamic = 20,
    Open = 44,
    Ready = 12,
    Resolved = 52,
    Authoritative = 15,
    Awake = 19,
    Resident = 21,
    Shared = 34,
    Lost = 36,
    Sequenced = 22,
    Evicted = 23,
    Faded = 84,
    Retired = 88,
    Sensor = 24,
    Unreliable = 25,
    Draining = 50,
    Acked = 26,
    Corrected = 54,
    Kinematic = 28,
    Ordered = 58,
    Dirty = 60,
    Unique = 31
};
inline const char* toString(BatchKindPacked v) {
    switch (v) {
        case BatchKindPacked::Clean: return "Clean";
        case BatchKindPacked::Trigger: return "Trigger";
        case BatchKindPacked::None: return "None";
        case BatchKindPacked::OneShot: return "OneShot";
        case BatchKindPacked::Stalled: return "Stalled";
        case BatchKindPacked::Occluded: return "Occluded";
        case BatchKindPacked::Culled: return "Culled";
        case BatchKindPacked::Idle: return "Idle";
        case BatchKindPacked::Staged: return "Staged";
        case BatchKindPacked::Streaming: return "Streaming";
        case BatchKindPacked::Dynamic: return "Dynamic";
        case BatchKindPacked::Open: return "Open";
        case BatchKindPacked::Ready: return "Ready";
        case BatchKindPacked::Resolved: return "Resolved";
        case BatchKindPacked::Authoritative: return "Authoritative";
        case BatchKindPacked::Awake: return "Awake";
        case BatchKindPacked::Resident: return "Resident";
        case BatchKindPacked::Shared: return "Shared";
        case BatchKindPacked::Lost: return "Lost";
        case BatchKindPacked::Sequenced: return "Sequenced";
        case BatchKindPacked::Evicted: return "Evicted";
        case BatchKindPacked::Faded: return "Faded";
        case BatchKindPacked::Retired: return "Retired";
        case BatchKindPacked::Sensor: return "Sensor";
        case BatchKindPacked::Unreliable: return "Unreliable";
        case BatchKindPacked::Draining: return "Draining";
        case BatchKindPacked::Acked: return "Acked";
        case BatchKindPacked::Corrected: return "Corrected";
        case BatchKindPacked::Kinematic: return "Kinematic";
        case BatchKindPacked::Ordered: return "Ordered";
        case BatchKindPacked::Dirty: return "Dirty";
        case BatchKindPacked::Unique: return "Unique";
    }
    return "?";
}

enum class ReplicaStateShared : uint16_t {
    Authoritative = 0,
    Pending = 2,
    Dirty = 4,
    Ordered = 6,
    Interpolated = 8,
    Active = 10,
    Resident = 12,
    Staged = 14,
    Trigger = 9,
    Clean = 36,
    Visible = 11,
    Idle = 13,
    Locked = 15,
    Sleeping = 16,
    Resolved = 17,
    Sequenced = 18,
    Kinematic = 64,
    Faded = 34,
    Corrected = 19,
    Ready = 38,
    Static = 20,
    Stalled = 21,
    OneShot = 88,
    Unreliable = 23,
    Queued = 24,
    None = 25
};
inline const char* toString(ReplicaStateShared v) {
    switch (v) {
        case ReplicaStateShared::Authoritative: return "Authoritative";
        case ReplicaStateShared::Pending: return "Pending";
        case ReplicaStateShared::Dirty: return "Dirty";
        case ReplicaStateShared::Ordered: return "Ordered";
        case ReplicaStateShared::Interpolated: return "Interpolated";
        case ReplicaStateShared::Active: return "Active";
        case ReplicaStateShared::Resident: return "Resident";
        case ReplicaStateShared::Staged: return "Staged";
        case ReplicaStateShared::Trigger: return "Trigger";
        case ReplicaStateShared::Clean: return "Clean";
        case ReplicaStateShared::Visible: return "Visible";
        case ReplicaStateShared::Idle: return "Idle";
        case ReplicaStateShared::Locked: return "Locked";
        case ReplicaStateShared::Sleeping: return "Sleeping";
        case ReplicaStateShared::Resolved: return "Resolved";
        case ReplicaStateShared::Sequenced: return "Sequenced";
        case ReplicaStateShared::Kinematic: return "Kinematic";
        case ReplicaStateShared::Faded: return "Faded";
        case ReplicaStateShared::Corrected: return "Corrected";
        case ReplicaStateShared::Ready: return "Ready";
        case ReplicaStateShared::Static: return "Static";
        case ReplicaStateShared::Stalled: return "Stalled";
        case ReplicaStateShared::OneShot: return "OneShot";
        case ReplicaStateShared::Unreliable: return "Unreliable";
        case ReplicaStateShared::Queued: return "Queued";
        case ReplicaStateShared::None: return "None";
    }
    return "?";
}

// LayerRegistryStable: generation-counted resource handles for frame-graph passes.
struct HandleLayerRegistryStable { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class LayerRegistryStable {
public:
    HandleLayerRegistryStable create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleLayerRegistryStable h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleLayerRegistryStable h) {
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

// AnchorRegistryFast: generation-counted resource handles for frame-graph passes.
struct HandleAnchorRegistryFast { uint32_t index : 22; uint32_t gen : 8; };
template <typename T>
class AnchorRegistryFast {
public:
    HandleAnchorRegistryFast create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleAnchorRegistryFast h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleAnchorRegistryFast h) {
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

enum class EpochStateLocal : uint16_t {
    Kinematic = 0,
    Authoritative = 1,
    Reliable = 2,
    Staged = 3,
    Sensor = 8,
    Closed = 20,
    Evicted = 24,
    Sleeping = 14,
    Ducked = 16,
    Pending = 18,
    Locked = 21,
    Unreliable = 11
};
inline const char* toString(EpochStateLocal v) {
    switch (v) {
        case EpochStateLocal::Kinematic: return "Kinematic";
        case EpochStateLocal::Authoritative: return "Authoritative";
        case EpochStateLocal::Reliable: return "Reliable";
        case EpochStateLocal::Staged: return "Staged";
        case EpochStateLocal::Sensor: return "Sensor";
        case EpochStateLocal::Closed: return "Closed";
        case EpochStateLocal::Evicted: return "Evicted";
        case EpochStateLocal::Sleeping: return "Sleeping";
        case EpochStateLocal::Ducked: return "Ducked";
        case EpochStateLocal::Pending: return "Pending";
        case EpochStateLocal::Locked: return "Locked";
        case EpochStateLocal::Unreliable: return "Unreliable";
    }
    return "?";
}

enum class BatchModeSparse : uint16_t {
    Visible = 0,
    OneShot = 4,
    Idle = 2,
    Sequenced = 3,
    Reliable = 5,
    Closed = 10,
    Sleeping = 12,
    None = 28,
    Retired = 8,
    Clean = 9,
    Muted = 20,
    Ducked = 22,
    Lost = 48,
    Awake = 13
};
inline const char* toString(BatchModeSparse v) {
    switch (v) {
        case BatchModeSparse::Visible: return "Visible";
        case BatchModeSparse::OneShot: return "OneShot";
        case BatchModeSparse::Idle: return "Idle";
        case BatchModeSparse::Sequenced: return "Sequenced";
        case BatchModeSparse::Reliable: return "Reliable";
        case BatchModeSparse::Closed: return "Closed";
        case BatchModeSparse::Sleeping: return "Sleeping";
        case BatchModeSparse::None: return "None";
        case BatchModeSparse::Retired: return "Retired";
        case BatchModeSparse::Clean: return "Clean";
        case BatchModeSparse::Muted: return "Muted";
        case BatchModeSparse::Ducked: return "Ducked";
        case BatchModeSparse::Lost: return "Lost";
        case BatchModeSparse::Awake: return "Awake";
    }
    return "?";
}

enum class BatchKindSparse : uint16_t {
    Unique = 0,
    Looping = 1,
    None = 2,
    Dynamic = 6,
    Pending = 8,
    Staged = 5,
    Open = 12,
    Queued = 28,
    Occluded = 32,
    Draining = 36,
    Sequenced = 10,
    Retired = 44
};
inline const char* toString(BatchKindSparse v) {
    switch (v) {
        case BatchKindSparse::Unique: return "Unique";
        case BatchKindSparse::Looping: return "Looping";
        case BatchKindSparse::None: return "None";
        case BatchKindSparse::Dynamic: return "Dynamic";
        case BatchKindSparse::Pending: return "Pending";
        case BatchKindSparse::Staged: return "Staged";
        case BatchKindSparse::Open: return "Open";
        case BatchKindSparse::Queued: return "Queued";
        case BatchKindSparse::Occluded: return "Occluded";
        case BatchKindSparse::Draining: return "Draining";
        case BatchKindSparse::Sequenced: return "Sequenced";
        case BatchKindSparse::Retired: return "Retired";
    }
    return "?";
}

enum class ChunkMode : uint16_t {
    Clean = 0,
    Static = 1,
    Locked = 8,
    Streaming = 3,
    Resident = 16,
    Looping = 5,
    Visible = 6,
    Retired = 28,
    Occluded = 32,
    Draining = 36,
    Dynamic = 20,
    Resolved = 11,
    Trigger = 12,
    Idle = 26,
    Sequenced = 14,
    Faded = 60,
    Stalled = 33,
    Staged = 17,
    Duplicate = 72,
    Kinematic = 19,
    None = 21,
    Sleeping = 22,
    Shared = 44,
    Interpolated = 23,
    Lost = 24,
    Pending = 25,
    Unreliable = 27,
    Culled = 29,
    Predicted = 56,
    Reliable = 30,
    Awake = 31,
    Authoritative = 62,
    Muted = 34,
    Evicted = 132,
    Queued = 68,
    Closed = 140,
    OneShot = 73
};
inline const char* toString(ChunkMode v) {
    switch (v) {
        case ChunkMode::Clean: return "Clean";
        case ChunkMode::Static: return "Static";
        case ChunkMode::Locked: return "Locked";
        case ChunkMode::Streaming: return "Streaming";
        case ChunkMode::Resident: return "Resident";
        case ChunkMode::Looping: return "Looping";
        case ChunkMode::Visible: return "Visible";
        case ChunkMode::Retired: return "Retired";
        case ChunkMode::Occluded: return "Occluded";
        case ChunkMode::Draining: return "Draining";
        case ChunkMode::Dynamic: return "Dynamic";
        case ChunkMode::Resolved: return "Resolved";
        case ChunkMode::Trigger: return "Trigger";
        case ChunkMode::Idle: return "Idle";
        case ChunkMode::Sequenced: return "Sequenced";
        case ChunkMode::Faded: return "Faded";
        case ChunkMode::Stalled: return "Stalled";
        case ChunkMode::Staged: return "Staged";
        case ChunkMode::Duplicate: return "Duplicate";
        case ChunkMode::Kinematic: return "Kinematic";
        case ChunkMode::None: return "None";
        case ChunkMode::Sleeping: return "Sleeping";
        case ChunkMode::Shared: return "Shared";
        case ChunkMode::Interpolated: return "Interpolated";
        case ChunkMode::Lost: return "Lost";
        case ChunkMode::Pending: return "Pending";
        case ChunkMode::Unreliable: return "Unreliable";
        case ChunkMode::Culled: return "Culled";
        case ChunkMode::Predicted: return "Predicted";
        case ChunkMode::Reliable: return "Reliable";
        case ChunkMode::Awake: return "Awake";
        case ChunkMode::Authoritative: return "Authoritative";
        case ChunkMode::Muted: return "Muted";
        case ChunkMode::Evicted: return "Evicted";
        case ChunkMode::Queued: return "Queued";
        case ChunkMode::Closed: return "Closed";
        case ChunkMode::OneShot: return "OneShot";
    }
    return "?";
}

enum class EntryKindStable : uint16_t {
    Streaming = 0,
    OneShot = 1,
    Interpolated = 8,
    Predicted = 3,
    Static = 4,
    Unreliable = 10,
    Locked = 12,
    Resolved = 7,
    Sleeping = 9,
    Ready = 11,
    Sensor = 13,
    Clean = 44,
    Ordered = 48,
    Dirty = 52,
    Awake = 14,
    Resident = 15,
    Shared = 16,
    Closed = 34,
    Staged = 18,
    Muted = 38,
    Late = 80,
    Sequenced = 84,
    Culled = 88,
    Visible = 23,
    Open = 49,
    Lost = 25,
    Draining = 104
};
inline const char* toString(EntryKindStable v) {
    switch (v) {
        case EntryKindStable::Streaming: return "Streaming";
        case EntryKindStable::OneShot: return "OneShot";
        case EntryKindStable::Interpolated: return "Interpolated";
        case EntryKindStable::Predicted: return "Predicted";
        case EntryKindStable::Static: return "Static";
        case EntryKindStable::Unreliable: return "Unreliable";
        case EntryKindStable::Locked: return "Locked";
        case EntryKindStable::Resolved: return "Resolved";
        case EntryKindStable::Sleeping: return "Sleeping";
        case EntryKindStable::Ready: return "Ready";
        case EntryKindStable::Sensor: return "Sensor";
        case EntryKindStable::Clean: return "Clean";
        case EntryKindStable::Ordered: return "Ordered";
        case EntryKindStable::Dirty: return "Dirty";
        case EntryKindStable::Awake: return "Awake";
        case EntryKindStable::Resident: return "Resident";
        case EntryKindStable::Shared: return "Shared";
        case EntryKindStable::Closed: return "Closed";
        case EntryKindStable::Staged: return "Staged";
        case EntryKindStable::Muted: return "Muted";
        case EntryKindStable::Late: return "Late";
        case EntryKindStable::Sequenced: return "Sequenced";
        case EntryKindStable::Culled: return "Culled";
        case EntryKindStable::Visible: return "Visible";
        case EntryKindStable::Open: return "Open";
        case EntryKindStable::Lost: return "Lost";
        case EntryKindStable::Draining: return "Draining";
    }
    return "?";
}

// VoiceSinkLocal: ring of formatted log records; oldest overwritten when full.
class VoiceSinkLocal {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class PixelMode : uint16_t {
    Acked = 0,
    Ducked = 4,
    OneShot = 5,
    Dirty = 3,
    Ready = 16,
    Occluded = 10,
    Clean = 12,
    Unreliable = 7,
    Kinematic = 8,
    Staged = 36,
    Sensor = 11,
    Faded = 44,
    Ordered = 48,
    Muted = 26
};
inline const char* toString(PixelMode v) {
    switch (v) {
        case PixelMode::Acked: return "Acked";
        case PixelMode::Ducked: return "Ducked";
        case PixelMode::OneShot: return "OneShot";
        case PixelMode::Dirty: return "Dirty";
        case PixelMode::Ready: return "Ready";
        case PixelMode::Occluded: return "Occluded";
        case PixelMode::Clean: return "Clean";
        case PixelMode::Unreliable: return "Unreliable";
        case PixelMode::Kinematic: return "Kinematic";
        case PixelMode::Staged: return "Staged";
        case PixelMode::Sensor: return "Sensor";
        case PixelMode::Faded: return "Faded";
        case PixelMode::Ordered: return "Ordered";
        case PixelMode::Muted: return "Muted";
    }
    return "?";
}

// CursorRegistryFast: generation-counted resource handles for frame-graph passes.
struct HandleCursorRegistryFast { uint32_t index : 22; uint32_t gen : 8; };
template <typename T>
class CursorRegistryFast {
public:
    HandleCursorRegistryFast create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleCursorRegistryFast h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleCursorRegistryFast h) {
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

enum class FrameStateShared : uint16_t {
    Sequenced = 0,
    Acked = 1,
    Open = 8,
    Active = 6,
    Authoritative = 4,
    Retired = 20,
    Locked = 12,
    Sleeping = 7,
    Stalled = 9,
    Queued = 36,
    Interpolated = 10,
    Awake = 11,
    Resolved = 48,
    Pending = 13,
    Staged = 56,
    Trigger = 15,
    Faded = 32,
    Streaming = 68,
    Clean = 37,
    Muted = 76,
    Resident = 40,
    Looping = 84,
    Shared = 88,
    Ordered = 23,
    Corrected = 96,
    Ready = 25,
    Culled = 52,
    Ducked = 27,
    Occluded = 28,
    Lost = 58,
    Unreliable = 120,
    OneShot = 31,
    Dynamic = 128,
    Predicted = 66,
    Duplicate = 34,
    Visible = 35
};
inline const char* toString(FrameStateShared v) {
    switch (v) {
        case FrameStateShared::Sequenced: return "Sequenced";
        case FrameStateShared::Acked: return "Acked";
        case FrameStateShared::Open: return "Open";
        case FrameStateShared::Active: return "Active";
        case FrameStateShared::Authoritative: return "Authoritative";
        case FrameStateShared::Retired: return "Retired";
        case FrameStateShared::Locked: return "Locked";
        case FrameStateShared::Sleeping: return "Sleeping";
        case FrameStateShared::Stalled: return "Stalled";
        case FrameStateShared::Queued: return "Queued";
        case FrameStateShared::Interpolated: return "Interpolated";
        case FrameStateShared::Awake: return "Awake";
        case FrameStateShared::Resolved: return "Resolved";
        case FrameStateShared::Pending: return "Pending";
        case FrameStateShared::Staged: return "Staged";
        case FrameStateShared::Trigger: return "Trigger";
        case FrameStateShared::Faded: return "Faded";
        case FrameStateShared::Streaming: return "Streaming";
        case FrameStateShared::Clean: return "Clean";
        case FrameStateShared::Muted: return "Muted";
        case FrameStateShared::Resident: return "Resident";
        case FrameStateShared::Looping: return "Looping";
        case FrameStateShared::Shared: return "Shared";
        case FrameStateShared::Ordered: return "Ordered";
        case FrameStateShared::Corrected: return "Corrected";
        case FrameStateShared::Ready: return "Ready";
        case FrameStateShared::Culled: return "Culled";
        case FrameStateShared::Ducked: return "Ducked";
        case FrameStateShared::Occluded: return "Occluded";
        case FrameStateShared::Lost: return "Lost";
        case FrameStateShared::Unreliable: return "Unreliable";
        case FrameStateShared::OneShot: return "OneShot";
        case FrameStateShared::Dynamic: return "Dynamic";
        case FrameStateShared::Predicted: return "Predicted";
        case FrameStateShared::Duplicate: return "Duplicate";
        case FrameStateShared::Visible: return "Visible";
    }
    return "?";
}

} // namespace ath::render
