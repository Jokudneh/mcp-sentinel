// include/ath/render/contact_ring_0476.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <memory>
#include <string>
#include <new>
#include <cstring>
#include <vector>
#include <thread>
#include <array>
#include <cmath>
#include "ath/core/node_window_0edb.h"
#include "ath/core/channel_codec_0f04.h"

namespace ath::render {

static constexpr const char* kBuild_0476 = "41.30-beta";

enum class EntryModeDense : uint16_t {
    Muted = 0,
    Late = 1,
    Streaming = 2,
    Staged = 12,
    Predicted = 4,
    OneShot = 5,
    Occluded = 24,
    Static = 28,
    Queued = 32,
    Corrected = 18,
    Unique = 10,
    Interpolated = 22,
    Lost = 13,
    Stalled = 14,
    Ordered = 29,
    Sleeping = 15,
    Faded = 16,
    Draining = 34,
    Shared = 36,
    None = 38,
    Dirty = 40,
    Idle = 42,
    Sequenced = 88,
    Sensor = 23,
    Closed = 25,
    Pending = 26,
    Kinematic = 104,
    Looping = 108
};
inline const char* toString(EntryModeDense v) {
    switch (v) {
        case EntryModeDense::Muted: return "Muted";
        case EntryModeDense::Late: return "Late";
        case EntryModeDense::Streaming: return "Streaming";
        case EntryModeDense::Staged: return "Staged";
        case EntryModeDense::Predicted: return "Predicted";
        case EntryModeDense::OneShot: return "OneShot";
        case EntryModeDense::Occluded: return "Occluded";
        case EntryModeDense::Static: return "Static";
        case EntryModeDense::Queued: return "Queued";
        case EntryModeDense::Corrected: return "Corrected";
        case EntryModeDense::Unique: return "Unique";
        case EntryModeDense::Interpolated: return "Interpolated";
        case EntryModeDense::Lost: return "Lost";
        case EntryModeDense::Stalled: return "Stalled";
        case EntryModeDense::Ordered: return "Ordered";
        case EntryModeDense::Sleeping: return "Sleeping";
        case EntryModeDense::Faded: return "Faded";
        case EntryModeDense::Draining: return "Draining";
        case EntryModeDense::Shared: return "Shared";
        case EntryModeDense::None: return "None";
        case EntryModeDense::Dirty: return "Dirty";
        case EntryModeDense::Idle: return "Idle";
        case EntryModeDense::Sequenced: return "Sequenced";
        case EntryModeDense::Sensor: return "Sensor";
        case EntryModeDense::Closed: return "Closed";
        case EntryModeDense::Pending: return "Pending";
        case EntryModeDense::Kinematic: return "Kinematic";
        case EntryModeDense::Looping: return "Looping";
    }
    return "?";
}

inline uint32_t hashEntryMixOrdered(const void* data, size_t n, uint32_t seed = 0xDBE802B6u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF971D287u; k = (k << 15) | (k >> 17); k *= 0x72759887u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xC7017DC0u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF971D287u; t = (t << 15) | (t >> 17); t *= 0x72759887u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashCellMix(const void* data, size_t n, uint32_t seed = 0x5D840798u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3FB8590Fu; k = (k << 15) | (k >> 17); k *= 0x33022809u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x6C677249u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3FB8590Fu; t = (t << 15) | (t >> 17); t *= 0x33022809u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class TicketModeOrdered : uint16_t {
    Locked = 0,
    Predicted = 1,
    Interpolated = 2,
    Awake = 3,
    Queued = 8,
    Ready = 5,
    Ducked = 12,
    Duplicate = 14,
    Dynamic = 32,
    Lost = 36,
    Evicted = 10,
    Sensor = 22,
    Corrected = 13,
    Acked = 52,
    Stalled = 15,
    Resolved = 16,
    None = 17,
    Authoritative = 18,
    Draining = 19
};
inline const char* toString(TicketModeOrdered v) {
    switch (v) {
        case TicketModeOrdered::Locked: return "Locked";
        case TicketModeOrdered::Predicted: return "Predicted";
        case TicketModeOrdered::Interpolated: return "Interpolated";
        case TicketModeOrdered::Awake: return "Awake";
        case TicketModeOrdered::Queued: return "Queued";
        case TicketModeOrdered::Ready: return "Ready";
        case TicketModeOrdered::Ducked: return "Ducked";
        case TicketModeOrdered::Duplicate: return "Duplicate";
        case TicketModeOrdered::Dynamic: return "Dynamic";
        case TicketModeOrdered::Lost: return "Lost";
        case TicketModeOrdered::Evicted: return "Evicted";
        case TicketModeOrdered::Sensor: return "Sensor";
        case TicketModeOrdered::Corrected: return "Corrected";
        case TicketModeOrdered::Acked: return "Acked";
        case TicketModeOrdered::Stalled: return "Stalled";
        case TicketModeOrdered::Resolved: return "Resolved";
        case TicketModeOrdered::None: return "None";
        case TicketModeOrdered::Authoritative: return "Authoritative";
        case TicketModeOrdered::Draining: return "Draining";
    }
    return "?";
}

// GlyphRegistryPacked: generation-counted resource handles for frame-graph passes.
struct HandleGlyphRegistryPacked { uint32_t index : 24; uint32_t gen : 8; };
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

inline uint32_t hashTicketMixLocal(const void* data, size_t n, uint32_t seed = 0x98357566u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9BF9A747u; k = (k << 14) | (k >> 18); k *= 0xF1437B8Fu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x0778DC94u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9BF9A747u; t = (t << 14) | (t >> 18); t *= 0xF1437B8Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ProbeVec: 3-component vector helpers.
struct ProbeVec { float x, y, z; };
inline ProbeVec operator+(ProbeVec a, ProbeVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ProbeVec operator-(ProbeVec a, ProbeVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ProbeVec operator*(ProbeVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ProbeVec a, ProbeVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ProbeVec cross(ProbeVec a, ProbeVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ProbeVec a) { return std::sqrt(dot(a, a)); }
inline ProbeVec normalize(ProbeVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ProbeVec{0, 0, 0}; }
inline ProbeVec lerp(ProbeVec a, ProbeVec b, float t) { return a + (b - a) * t; }

// ReplicaRegistryStable: generation-counted resource handles for frame-graph passes.
struct HandleReplicaRegistryStable { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class ReplicaRegistryStable {
public:
    HandleReplicaRegistryStable create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleReplicaRegistryStable h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleReplicaRegistryStable h) {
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

// EntryRegistryDense: generation-counted resource handles for frame-graph passes.
struct HandleEntryRegistryDense { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class EntryRegistryDense {
public:
    HandleEntryRegistryDense create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleEntryRegistryDense h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleEntryRegistryDense h) {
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

inline uint32_t hashBucketMixMt(const void* data, size_t n, uint32_t seed = 0xFFF98CDEu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB15F9493u; k = (k << 15) | (k >> 17); k *= 0x3F6A6759u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x55EBC7ADu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB15F9493u; t = (t << 15) | (t >> 17); t *= 0x3F6A6759u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ReplicaVecStable: 3-component vector helpers.
struct ReplicaVecStable { float x, y, z; };
inline ReplicaVecStable operator+(ReplicaVecStable a, ReplicaVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVecStable operator-(ReplicaVecStable a, ReplicaVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVecStable operator*(ReplicaVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVecStable a, ReplicaVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVecStable cross(ReplicaVecStable a, ReplicaVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVecStable a) { return std::sqrt(dot(a, a)); }
inline ReplicaVecStable normalize(ReplicaVecStable a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ReplicaVecStable{0, 0, 0}; }
inline ReplicaVecStable lerp(ReplicaVecStable a, ReplicaVecStable b, float t) { return a + (b - a) * t; }

// BatchVecOrdered: 3-component vector helpers.
struct BatchVecOrdered { float x, y, z; };
inline BatchVecOrdered operator+(BatchVecOrdered a, BatchVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BatchVecOrdered operator-(BatchVecOrdered a, BatchVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BatchVecOrdered operator*(BatchVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BatchVecOrdered a, BatchVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BatchVecOrdered cross(BatchVecOrdered a, BatchVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BatchVecOrdered a) { return std::sqrt(dot(a, a)); }
inline BatchVecOrdered normalize(BatchVecOrdered a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BatchVecOrdered{0, 0, 0}; }
inline BatchVecOrdered lerp(BatchVecOrdered a, BatchVecOrdered b, float t) { return a + (b - a) * t; }

inline uint32_t hashBoneMix(const void* data, size_t n, uint32_t seed = 0x72C5E1CFu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x73CDAF43u; k = (k << 16) | (k >> 16); k *= 0xFBA0C089u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x44BA19BCu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x73CDAF43u; t = (t << 16) | (t >> 16); t *= 0xFBA0C089u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashContactMixLite(const void* data, size_t n, uint32_t seed = 0xEEA1F74Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x15789A13u; k = (k << 16) | (k >> 16); k *= 0x68D80A79u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x88D1294Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x15789A13u; t = (t << 16) | (t >> 16); t *= 0x68D80A79u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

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

enum class GlyphModeOrdered : uint16_t {
    Ordered = 0,
    Predicted = 1,
    Pending = 2,
    Faded = 3,
    Closed = 4,
    Unique = 20,
    Kinematic = 6,
    Ducked = 14,
    Trigger = 8,
    Locked = 36,
    Dynamic = 10,
    None = 11,
    Awake = 48,
    Reliable = 52
};
inline const char* toString(GlyphModeOrdered v) {
    switch (v) {
        case GlyphModeOrdered::Ordered: return "Ordered";
        case GlyphModeOrdered::Predicted: return "Predicted";
        case GlyphModeOrdered::Pending: return "Pending";
        case GlyphModeOrdered::Faded: return "Faded";
        case GlyphModeOrdered::Closed: return "Closed";
        case GlyphModeOrdered::Unique: return "Unique";
        case GlyphModeOrdered::Kinematic: return "Kinematic";
        case GlyphModeOrdered::Ducked: return "Ducked";
        case GlyphModeOrdered::Trigger: return "Trigger";
        case GlyphModeOrdered::Locked: return "Locked";
        case GlyphModeOrdered::Dynamic: return "Dynamic";
        case GlyphModeOrdered::None: return "None";
        case GlyphModeOrdered::Awake: return "Awake";
        case GlyphModeOrdered::Reliable: return "Reliable";
    }
    return "?";
}

enum class HandleMode : uint16_t {
    Unique = 0,
    Visible = 1,
    Resident = 2,
    Retired = 3,
    None = 8,
    Looping = 5,
    Resolved = 6,
    Closed = 7,
    Awake = 9,
    Trigger = 36,
    Duplicate = 20,
    Static = 22,
    Late = 48,
    Sleeping = 13,
    Locked = 56,
    Corrected = 15,
    Interpolated = 16,
    Shared = 68,
    Sequenced = 72,
    Sensor = 38,
    Ducked = 21,
    Pending = 84,
    OneShot = 23,
    Staged = 92
};
inline const char* toString(HandleMode v) {
    switch (v) {
        case HandleMode::Unique: return "Unique";
        case HandleMode::Visible: return "Visible";
        case HandleMode::Resident: return "Resident";
        case HandleMode::Retired: return "Retired";
        case HandleMode::None: return "None";
        case HandleMode::Looping: return "Looping";
        case HandleMode::Resolved: return "Resolved";
        case HandleMode::Closed: return "Closed";
        case HandleMode::Awake: return "Awake";
        case HandleMode::Trigger: return "Trigger";
        case HandleMode::Duplicate: return "Duplicate";
        case HandleMode::Static: return "Static";
        case HandleMode::Late: return "Late";
        case HandleMode::Sleeping: return "Sleeping";
        case HandleMode::Locked: return "Locked";
        case HandleMode::Corrected: return "Corrected";
        case HandleMode::Interpolated: return "Interpolated";
        case HandleMode::Shared: return "Shared";
        case HandleMode::Sequenced: return "Sequenced";
        case HandleMode::Sensor: return "Sensor";
        case HandleMode::Ducked: return "Ducked";
        case HandleMode::Pending: return "Pending";
        case HandleMode::OneShot: return "OneShot";
        case HandleMode::Staged: return "Staged";
    }
    return "?";
}

inline uint32_t hashTileMixLocal(const void* data, size_t n, uint32_t seed = 0xE9B4C298u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x5AA7CEEBu; k = (k << 11) | (k >> 21); k *= 0xD3F7ADC5u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xE877AB68u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x5AA7CEEBu; t = (t << 11) | (t >> 21); t *= 0xD3F7ADC5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashEpochMixShared(const void* data, size_t n, uint32_t seed = 0x6FA425EBu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x237C83D7u; k = (k << 14) | (k >> 18); k *= 0x6C174035u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x6AD42D79u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x237C83D7u; t = (t << 14) | (t >> 18); t *= 0x6C174035u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChunkTable: reflected CRC table for polynomial 0xE49118F7.
static const uint32_t kChunkTable[256] = {
    0x00000000u, 0x6C81C937u, 0xD903926Eu, 0xB5825B59u, 0x7B251533u, 0x17A4DC04u,
    0xA226875Du, 0xCEA74E6Au, 0xF64A2A66u, 0x9ACBE351u, 0x2F49B808u, 0x43C8713Fu,
    0x8D6F3F55u, 0xE1EEF662u, 0x546CAD3Bu, 0x38ED640Cu, 0x25B66523u, 0x4937AC14u,
    0xFCB5F74Du, 0x90343E7Au, 0x5E937010u, 0x3212B927u, 0x8790E27Eu, 0xEB112B49u,
    0xD3FC4F45u, 0xBF7D8672u, 0x0AFFDD2Bu, 0x667E141Cu, 0xA8D95A76u, 0xC4589341u,
    0x71DAC818u, 0x1D5B012Fu, 0x4B6CCA46u, 0x27ED0371u, 0x926F5828u, 0xFEEE911Fu,
    0x3049DF75u, 0x5CC81642u, 0xE94A4D1Bu, 0x85CB842Cu, 0xBD26E020u, 0xD1A72917u,
    0x6425724Eu, 0x08A4BB79u, 0xC603F513u, 0xAA823C24u, 0x1F00677Du, 0x7381AE4Au,
    0x6EDAAF65u, 0x025B6652u, 0xB7D93D0Bu, 0xDB58F43Cu, 0x15FFBA56u, 0x797E7361u,
    0xCCFC2838u, 0xA07DE10Fu, 0x98908503u, 0xF4114C34u, 0x4193176Du, 0x2D12DE5Au,
    0xE3B59030u, 0x8F345907u, 0x3AB6025Eu, 0x5637CB69u, 0x96D9948Cu, 0xFA585DBBu,
    0x4FDA06E2u, 0x235BCFD5u, 0xEDFC81BFu, 0x817D4888u, 0x34FF13D1u, 0x587EDAE6u,
    0x6093BEEAu, 0x0C1277DDu, 0xB9902C84u, 0xD511E5B3u, 0x1BB6ABD9u, 0x773762EEu,
    0xC2B539B7u, 0xAE34F080u, 0xB36FF1AFu, 0xDFEE3898u, 0x6A6C63C1u, 0x06EDAAF6u,
    0xC84AE49Cu, 0xA4CB2DABu, 0x114976F2u, 0x7DC8BFC5u, 0x4525DBC9u, 0x29A412FEu,
    0x9C2649A7u, 0xF0A78090u, 0x3E00CEFAu, 0x528107CDu, 0xE7035C94u, 0x8B8295A3u,
    0xDDB55ECAu, 0xB13497FDu, 0x04B6CCA4u, 0x68370593u, 0xA6904BF9u, 0xCA1182CEu,
    0x7F93D997u, 0x131210A0u, 0x2BFF74ACu, 0x477EBD9Bu, 0xF2FCE6C2u, 0x9E7D2FF5u,
    0x50DA619Fu, 0x3C5BA8A8u, 0x89D9F3F1u, 0xE5583AC6u, 0xF8033BE9u, 0x9482F2DEu,
    0x2100A987u, 0x4D8160B0u, 0x83262EDAu, 0xEFA7E7EDu, 0x5A25BCB4u, 0x36A47583u,
    0x0E49118Fu, 0x62C8D8B8u, 0xD74A83E1u, 0xBBCB4AD6u, 0x756C04BCu, 0x19EDCD8Bu,
    0xAC6F96D2u, 0xC0EE5FE5u, 0xE49118F7u, 0x8810D1C0u, 0x3D928A99u, 0x511343AEu,
    0x9FB40DC4u, 0xF335C4F3u, 0x46B79FAAu, 0x2A36569Du, 0x12DB3291u, 0x7E5AFBA6u,
    0xCBD8A0FFu, 0xA75969C8u, 0x69FE27A2u, 0x057FEE95u, 0xB0FDB5CCu, 0xDC7C7CFBu,
    0xC1277DD4u, 0xADA6B4E3u, 0x1824EFBAu, 0x74A5268Du, 0xBA0268E7u, 0xD683A1D0u,
    0x6301FA89u, 0x0F8033BEu, 0x376D57B2u, 0x5BEC9E85u, 0xEE6EC5DCu, 0x82EF0CEBu,
    0x4C484281u, 0x20C98BB6u, 0x954BD0EFu, 0xF9CA19D8u, 0xAFFDD2B1u, 0xC37C1B86u,
    0x76FE40DFu, 0x1A7F89E8u, 0xD4D8C782u, 0xB8590EB5u, 0x0DDB55ECu, 0x615A9CDBu,
    0x59B7F8D7u, 0x353631E0u, 0x80B46AB9u, 0xEC35A38Eu, 0x2292EDE4u, 0x4E1324D3u,
    0xFB917F8Au, 0x9710B6BDu, 0x8A4BB792u, 0xE6CA7EA5u, 0x534825FCu, 0x3FC9ECCBu,
    0xF16EA2A1u, 0x9DEF6B96u, 0x286D30CFu, 0x44ECF9F8u, 0x7C019DF4u, 0x108054C3u,
    0xA5020F9Au, 0xC983C6ADu, 0x072488C7u, 0x6BA541F0u, 0xDE271AA9u, 0xB2A6D39Eu,
    0x72488C7Bu, 0x1EC9454Cu, 0xAB4B1E15u, 0xC7CAD722u, 0x096D9948u, 0x65EC507Fu,
    0xD06E0B26u, 0xBCEFC211u, 0x8402A61Du, 0xE8836F2Au, 0x5D013473u, 0x3180FD44u,
    0xFF27B32Eu, 0x93A67A19u, 0x26242140u, 0x4AA5E877u, 0x57FEE958u, 0x3B7F206Fu,
    0x8EFD7B36u, 0xE27CB201u, 0x2CDBFC6Bu, 0x405A355Cu, 0xF5D86E05u, 0x9959A732u,
    0xA1B4C33Eu, 0xCD350A09u, 0x78B75150u, 0x14369867u, 0xDA91D60Du, 0xB6101F3Au,
    0x03924463u, 0x6F138D54u, 0x3924463Du, 0x55A58F0Au, 0xE027D453u, 0x8CA61D64u,
    0x4201530Eu, 0x2E809A39u, 0x9B02C160u, 0xF7830857u, 0xCF6E6C5Bu, 0xA3EFA56Cu,
    0x166DFE35u, 0x7AEC3702u, 0xB44B7968u, 0xD8CAB05Fu, 0x6D48EB06u, 0x01C92231u,
    0x1C92231Eu, 0x7013EA29u, 0xC591B170u, 0xA9107847u, 0x67B7362Du, 0x0B36FF1Au,
    0xBEB4A443u, 0xD2356D74u, 0xEAD80978u, 0x8659C04Fu, 0x33DB9B16u, 0x5F5A5221u,
    0x91FD1C4Bu, 0xFD7CD57Cu, 0x48FE8E25u, 0x247F4712u,
};
inline uint32_t crcChunkTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChunkTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class ProbeModeStable : uint16_t {
    Staged = 0,
    Dynamic = 4,
    Occluded = 5,
    Open = 6,
    Lost = 7,
    Trigger = 8,
    Draining = 9,
    Unreliable = 28,
    Ducked = 32,
    Visible = 36,
    Predicted = 10,
    Ordered = 44,
    Interpolated = 48,
    Acked = 26,
    Shared = 14,
    Sensor = 30,
    Locked = 16,
    Sequenced = 17,
    Duplicate = 18,
    Reliable = 19,
    Looping = 80,
    Active = 84,
    Dirty = 45,
    Queued = 23,
    Static = 96,
    Idle = 25,
    Awake = 104,
    Late = 108,
    Ready = 112,
    Stalled = 29,
    Unique = 31,
    Faded = 33,
    Retired = 34,
    None = 132,
    Clean = 35,
    Resolved = 70,
    Resident = 72,
    Closed = 37
};
inline const char* toString(ProbeModeStable v) {
    switch (v) {
        case ProbeModeStable::Staged: return "Staged";
        case ProbeModeStable::Dynamic: return "Dynamic";
        case ProbeModeStable::Occluded: return "Occluded";
        case ProbeModeStable::Open: return "Open";
        case ProbeModeStable::Lost: return "Lost";
        case ProbeModeStable::Trigger: return "Trigger";
        case ProbeModeStable::Draining: return "Draining";
        case ProbeModeStable::Unreliable: return "Unreliable";
        case ProbeModeStable::Ducked: return "Ducked";
        case ProbeModeStable::Visible: return "Visible";
        case ProbeModeStable::Predicted: return "Predicted";
        case ProbeModeStable::Ordered: return "Ordered";
        case ProbeModeStable::Interpolated: return "Interpolated";
        case ProbeModeStable::Acked: return "Acked";
        case ProbeModeStable::Shared: return "Shared";
        case ProbeModeStable::Sensor: return "Sensor";
        case ProbeModeStable::Locked: return "Locked";
        case ProbeModeStable::Sequenced: return "Sequenced";
        case ProbeModeStable::Duplicate: return "Duplicate";
        case ProbeModeStable::Reliable: return "Reliable";
        case ProbeModeStable::Looping: return "Looping";
        case ProbeModeStable::Active: return "Active";
        case ProbeModeStable::Dirty: return "Dirty";
        case ProbeModeStable::Queued: return "Queued";
        case ProbeModeStable::Static: return "Static";
        case ProbeModeStable::Idle: return "Idle";
        case ProbeModeStable::Awake: return "Awake";
        case ProbeModeStable::Late: return "Late";
        case ProbeModeStable::Ready: return "Ready";
        case ProbeModeStable::Stalled: return "Stalled";
        case ProbeModeStable::Unique: return "Unique";
        case ProbeModeStable::Faded: return "Faded";
        case ProbeModeStable::Retired: return "Retired";
        case ProbeModeStable::None: return "None";
        case ProbeModeStable::Clean: return "Clean";
        case ProbeModeStable::Resolved: return "Resolved";
        case ProbeModeStable::Resident: return "Resident";
        case ProbeModeStable::Closed: return "Closed";
    }
    return "?";
}

inline uint32_t hashPacketMix(const void* data, size_t n, uint32_t seed = 0x8C79F7A3u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x1E8BB3D9u; k = (k << 13) | (k >> 19); k *= 0x912BD2E5u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x30DA260Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x1E8BB3D9u; t = (t << 13) | (t >> 19); t *= 0x912BD2E5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
