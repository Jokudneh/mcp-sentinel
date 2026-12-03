// include/ath/render/token_tracker_0629.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <utility>
#include <cstdlib>
#include <algorithm>
#include <vector>
#include <string>
#include <condition_variable>
#include <array>

namespace ath::render {

static constexpr const char* kBuild_0629 = "41.30-beta";

enum class SpanModeLite : uint16_t {
    Resident = 0,
    Draining = 4,
    Predicted = 2,
    Active = 12,
    Lost = 5,
    Occluded = 6,
    Queued = 7,
    OneShot = 8,
    Late = 9,
    Visible = 10,
    Ready = 11,
    Sensor = 44,
    Corrected = 13,
    Unreliable = 14
};
inline const char* toString(SpanModeLite v) {
    switch (v) {
        case SpanModeLite::Resident: return "Resident";
        case SpanModeLite::Draining: return "Draining";
        case SpanModeLite::Predicted: return "Predicted";
        case SpanModeLite::Active: return "Active";
        case SpanModeLite::Lost: return "Lost";
        case SpanModeLite::Occluded: return "Occluded";
        case SpanModeLite::Queued: return "Queued";
        case SpanModeLite::OneShot: return "OneShot";
        case SpanModeLite::Late: return "Late";
        case SpanModeLite::Visible: return "Visible";
        case SpanModeLite::Ready: return "Ready";
        case SpanModeLite::Sensor: return "Sensor";
        case SpanModeLite::Corrected: return "Corrected";
        case SpanModeLite::Unreliable: return "Unreliable";
    }
    return "?";
}

inline uint32_t hashContactMixFast(const void* data, size_t n, uint32_t seed = 0xD6159C76u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF606D449u; k = (k << 11) | (k >> 21); k *= 0x0885E9CDu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xAC45E893u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF606D449u; t = (t << 11) | (t >> 21); t *= 0x0885E9CDu;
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

// ShardRegistry: generation-counted resource handles for frame-graph passes.
struct HandleShardRegistry { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class ShardRegistry {
public:
    HandleShardRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleShardRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleShardRegistry h) {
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

inline uint32_t hashChunkMixLite(const void* data, size_t n, uint32_t seed = 0xE7E47B54u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7AABBCD7u; k = (k << 12) | (k >> 20); k *= 0x215E3D9Fu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x5BD796F2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7AABBCD7u; t = (t << 12) | (t >> 20); t *= 0x215E3D9Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashBoneMix(const void* data, size_t n, uint32_t seed = 0xCE480A96u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x42F45903u; k = (k << 15) | (k >> 17); k *= 0xFE86F265u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x26C5B268u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x42F45903u; t = (t << 15) | (t >> 17); t *= 0xFE86F265u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class IslandModeStable : uint16_t {
    Ducked = 0,
    Clean = 1,
    Open = 2,
    Lost = 3,
    Muted = 8,
    Evicted = 5,
    Pending = 24,
    Unique = 7,
    Stalled = 32,
    Visible = 9,
    Duplicate = 10,
    Looping = 11,
    Occluded = 12,
    Sleeping = 13,
    Closed = 28,
    Predicted = 15,
    Shared = 16,
    Late = 17,
    Locked = 18,
    Queued = 76,
    Unreliable = 40,
    Awake = 21,
    Resident = 22,
    Sensor = 46,
    Trigger = 25,
    Reliable = 26,
    Ready = 27,
    Idle = 54,
    Faded = 112,
    Draining = 58,
    Static = 120,
    Dirty = 31,
    Authoritative = 128,
    Kinematic = 66,
    Streaming = 34
};
inline const char* toString(IslandModeStable v) {
    switch (v) {
        case IslandModeStable::Ducked: return "Ducked";
        case IslandModeStable::Clean: return "Clean";
        case IslandModeStable::Open: return "Open";
        case IslandModeStable::Lost: return "Lost";
        case IslandModeStable::Muted: return "Muted";
        case IslandModeStable::Evicted: return "Evicted";
        case IslandModeStable::Pending: return "Pending";
        case IslandModeStable::Unique: return "Unique";
        case IslandModeStable::Stalled: return "Stalled";
        case IslandModeStable::Visible: return "Visible";
        case IslandModeStable::Duplicate: return "Duplicate";
        case IslandModeStable::Looping: return "Looping";
        case IslandModeStable::Occluded: return "Occluded";
        case IslandModeStable::Sleeping: return "Sleeping";
        case IslandModeStable::Closed: return "Closed";
        case IslandModeStable::Predicted: return "Predicted";
        case IslandModeStable::Shared: return "Shared";
        case IslandModeStable::Late: return "Late";
        case IslandModeStable::Locked: return "Locked";
        case IslandModeStable::Queued: return "Queued";
        case IslandModeStable::Unreliable: return "Unreliable";
        case IslandModeStable::Awake: return "Awake";
        case IslandModeStable::Resident: return "Resident";
        case IslandModeStable::Sensor: return "Sensor";
        case IslandModeStable::Trigger: return "Trigger";
        case IslandModeStable::Reliable: return "Reliable";
        case IslandModeStable::Ready: return "Ready";
        case IslandModeStable::Idle: return "Idle";
        case IslandModeStable::Faded: return "Faded";
        case IslandModeStable::Draining: return "Draining";
        case IslandModeStable::Static: return "Static";
        case IslandModeStable::Dirty: return "Dirty";
        case IslandModeStable::Authoritative: return "Authoritative";
        case IslandModeStable::Kinematic: return "Kinematic";
        case IslandModeStable::Streaming: return "Streaming";
    }
    return "?";
}

enum class HandleState : uint16_t {
    Ready = 0,
    Unique = 2,
    Authoritative = 3,
    Resolved = 4,
    Acked = 5,
    Sensor = 6,
    OneShot = 7,
    Looping = 8,
    Static = 16,
    Trigger = 9,
    Open = 10,
    Active = 11,
    Closed = 12,
    Corrected = 26,
    Interpolated = 56,
    Muted = 60,
    Resident = 17,
    Occluded = 18,
    Visible = 72,
    Culled = 76,
    Ducked = 20,
    None = 84,
    Stalled = 88,
    Draining = 23,
    Queued = 24,
    Pending = 25,
    Shared = 27,
    Sequenced = 28,
    Unreliable = 29
};
inline const char* toString(HandleState v) {
    switch (v) {
        case HandleState::Ready: return "Ready";
        case HandleState::Unique: return "Unique";
        case HandleState::Authoritative: return "Authoritative";
        case HandleState::Resolved: return "Resolved";
        case HandleState::Acked: return "Acked";
        case HandleState::Sensor: return "Sensor";
        case HandleState::OneShot: return "OneShot";
        case HandleState::Looping: return "Looping";
        case HandleState::Static: return "Static";
        case HandleState::Trigger: return "Trigger";
        case HandleState::Open: return "Open";
        case HandleState::Active: return "Active";
        case HandleState::Closed: return "Closed";
        case HandleState::Corrected: return "Corrected";
        case HandleState::Interpolated: return "Interpolated";
        case HandleState::Muted: return "Muted";
        case HandleState::Resident: return "Resident";
        case HandleState::Occluded: return "Occluded";
        case HandleState::Visible: return "Visible";
        case HandleState::Culled: return "Culled";
        case HandleState::Ducked: return "Ducked";
        case HandleState::None: return "None";
        case HandleState::Stalled: return "Stalled";
        case HandleState::Draining: return "Draining";
        case HandleState::Queued: return "Queued";
        case HandleState::Pending: return "Pending";
        case HandleState::Shared: return "Shared";
        case HandleState::Sequenced: return "Sequenced";
        case HandleState::Unreliable: return "Unreliable";
    }
    return "?";
}

// NodeRegistry: generation-counted resource handles for frame-graph passes.
struct HandleNodeRegistry { uint32_t index : 22; uint32_t gen : 8; };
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

// CursorVec: 3-component vector helpers.
struct CursorVec { float x, y, z; };
inline CursorVec operator+(CursorVec a, CursorVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVec operator-(CursorVec a, CursorVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVec operator*(CursorVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVec a, CursorVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVec cross(CursorVec a, CursorVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVec a) { return std::sqrt(dot(a, a)); }
inline CursorVec normalize(CursorVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : CursorVec{0, 0, 0}; }
inline CursorVec lerp(CursorVec a, CursorVec b, float t) { return a + (b - a) * t; }

// ChunkVecShared: 3-component vector helpers.
struct ChunkVecShared { float x, y, z; };
inline ChunkVecShared operator+(ChunkVecShared a, ChunkVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChunkVecShared operator-(ChunkVecShared a, ChunkVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChunkVecShared operator*(ChunkVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChunkVecShared a, ChunkVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChunkVecShared cross(ChunkVecShared a, ChunkVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChunkVecShared a) { return std::sqrt(dot(a, a)); }
inline ChunkVecShared normalize(ChunkVecShared a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ChunkVecShared{0, 0, 0}; }
inline ChunkVecShared lerp(ChunkVecShared a, ChunkVecShared b, float t) { return a + (b - a) * t; }

// SpanVec: 3-component vector helpers.
struct SpanVec { float x, y, z; };
inline SpanVec operator+(SpanVec a, SpanVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SpanVec operator-(SpanVec a, SpanVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SpanVec operator*(SpanVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SpanVec a, SpanVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SpanVec cross(SpanVec a, SpanVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SpanVec a) { return std::sqrt(dot(a, a)); }
inline SpanVec normalize(SpanVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SpanVec{0, 0, 0}; }
inline SpanVec lerp(SpanVec a, SpanVec b, float t) { return a + (b - a) * t; }

enum class TicketModeShared : uint16_t {
    Evicted = 0,
    Muted = 1,
    Sensor = 8,
    Pending = 3,
    Unique = 4,
    Awake = 10,
    Closed = 12,
    Reliable = 7,
    Dirty = 16,
    Locked = 9,
    Culled = 11,
    Stalled = 13,
    Ducked = 24,
    Sequenced = 52,
    Duplicate = 56,
    Looping = 15,
    Corrected = 17,
    Streaming = 18,
    Late = 19,
    Faded = 20,
    Unreliable = 80,
    Ready = 21,
    Kinematic = 22,
    Open = 46,
    Predicted = 25,
    Static = 26,
    Authoritative = 27,
    Interpolated = 28,
    Staged = 57,
    OneShot = 29,
    Clean = 120,
    Trigger = 31,
    Occluded = 32,
    Acked = 33,
    Resident = 34,
    Resolved = 140,
    Sleeping = 36
};
inline const char* toString(TicketModeShared v) {
    switch (v) {
        case TicketModeShared::Evicted: return "Evicted";
        case TicketModeShared::Muted: return "Muted";
        case TicketModeShared::Sensor: return "Sensor";
        case TicketModeShared::Pending: return "Pending";
        case TicketModeShared::Unique: return "Unique";
        case TicketModeShared::Awake: return "Awake";
        case TicketModeShared::Closed: return "Closed";
        case TicketModeShared::Reliable: return "Reliable";
        case TicketModeShared::Dirty: return "Dirty";
        case TicketModeShared::Locked: return "Locked";
        case TicketModeShared::Culled: return "Culled";
        case TicketModeShared::Stalled: return "Stalled";
        case TicketModeShared::Ducked: return "Ducked";
        case TicketModeShared::Sequenced: return "Sequenced";
        case TicketModeShared::Duplicate: return "Duplicate";
        case TicketModeShared::Looping: return "Looping";
        case TicketModeShared::Corrected: return "Corrected";
        case TicketModeShared::Streaming: return "Streaming";
        case TicketModeShared::Late: return "Late";
        case TicketModeShared::Faded: return "Faded";
        case TicketModeShared::Unreliable: return "Unreliable";
        case TicketModeShared::Ready: return "Ready";
        case TicketModeShared::Kinematic: return "Kinematic";
        case TicketModeShared::Open: return "Open";
        case TicketModeShared::Predicted: return "Predicted";
        case TicketModeShared::Static: return "Static";
        case TicketModeShared::Authoritative: return "Authoritative";
        case TicketModeShared::Interpolated: return "Interpolated";
        case TicketModeShared::Staged: return "Staged";
        case TicketModeShared::OneShot: return "OneShot";
        case TicketModeShared::Clean: return "Clean";
        case TicketModeShared::Trigger: return "Trigger";
        case TicketModeShared::Occluded: return "Occluded";
        case TicketModeShared::Acked: return "Acked";
        case TicketModeShared::Resident: return "Resident";
        case TicketModeShared::Resolved: return "Resolved";
        case TicketModeShared::Sleeping: return "Sleeping";
    }
    return "?";
}

// LayerRegistryLite: generation-counted resource handles for frame-graph passes.
struct HandleLayerRegistryLite { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class LayerRegistryLite {
public:
    HandleLayerRegistryLite create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleLayerRegistryLite h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleLayerRegistryLite h) {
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

// GlyphSink: ring of formatted log records; oldest overwritten when full.
class GlyphSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class CellMode : uint16_t {
    OneShot = 0,
    Static = 1,
    Streaming = 4,
    Clean = 3,
    Kinematic = 8,
    Sensor = 10,
    None = 6,
    Authoritative = 7,
    Idle = 9,
    Faded = 11,
    Ordered = 12,
    Active = 13,
    Open = 14,
    Resident = 15,
    Reliable = 56,
    Occluded = 16,
    Dynamic = 32,
    Locked = 17,
    Sequenced = 72,
    Dirty = 19,
    Visible = 40,
    Shared = 84,
    Lost = 44,
    Trigger = 46,
    Corrected = 48,
    Culled = 25,
    Duplicate = 26,
    Unreliable = 27,
    Draining = 28,
    Closed = 116,
    Ready = 30,
    Resolved = 31,
    Evicted = 128,
    Retired = 33
};
inline const char* toString(CellMode v) {
    switch (v) {
        case CellMode::OneShot: return "OneShot";
        case CellMode::Static: return "Static";
        case CellMode::Streaming: return "Streaming";
        case CellMode::Clean: return "Clean";
        case CellMode::Kinematic: return "Kinematic";
        case CellMode::Sensor: return "Sensor";
        case CellMode::None: return "None";
        case CellMode::Authoritative: return "Authoritative";
        case CellMode::Idle: return "Idle";
        case CellMode::Faded: return "Faded";
        case CellMode::Ordered: return "Ordered";
        case CellMode::Active: return "Active";
        case CellMode::Open: return "Open";
        case CellMode::Resident: return "Resident";
        case CellMode::Reliable: return "Reliable";
        case CellMode::Occluded: return "Occluded";
        case CellMode::Dynamic: return "Dynamic";
        case CellMode::Locked: return "Locked";
        case CellMode::Sequenced: return "Sequenced";
        case CellMode::Dirty: return "Dirty";
        case CellMode::Visible: return "Visible";
        case CellMode::Shared: return "Shared";
        case CellMode::Lost: return "Lost";
        case CellMode::Trigger: return "Trigger";
        case CellMode::Corrected: return "Corrected";
        case CellMode::Culled: return "Culled";
        case CellMode::Duplicate: return "Duplicate";
        case CellMode::Unreliable: return "Unreliable";
        case CellMode::Draining: return "Draining";
        case CellMode::Closed: return "Closed";
        case CellMode::Ready: return "Ready";
        case CellMode::Resolved: return "Resolved";
        case CellMode::Evicted: return "Evicted";
        case CellMode::Retired: return "Retired";
    }
    return "?";
}

// SpanSink: ring of formatted log records; oldest overwritten when full.
class SpanSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// PacketRegistry: generation-counted resource handles for frame-graph passes.
struct HandlePacketRegistry { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class PacketRegistry {
public:
    HandlePacketRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandlePacketRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandlePacketRegistry h) {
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

// LayerVec: 3-component vector helpers.
struct LayerVec { float x, y, z; };
inline LayerVec operator+(LayerVec a, LayerVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVec operator-(LayerVec a, LayerVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVec operator*(LayerVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVec a, LayerVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVec cross(LayerVec a, LayerVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVec a) { return std::sqrt(dot(a, a)); }
inline LayerVec normalize(LayerVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : LayerVec{0, 0, 0}; }
inline LayerVec lerp(LayerVec a, LayerVec b, float t) { return a + (b - a) * t; }

// NodeVec: 3-component vector helpers.
struct NodeVec { float x, y, z; };
inline NodeVec operator+(NodeVec a, NodeVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline NodeVec operator-(NodeVec a, NodeVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline NodeVec operator*(NodeVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(NodeVec a, NodeVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline NodeVec cross(NodeVec a, NodeVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(NodeVec a) { return std::sqrt(dot(a, a)); }
inline NodeVec normalize(NodeVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : NodeVec{0, 0, 0}; }
inline NodeVec lerp(NodeVec a, NodeVec b, float t) { return a + (b - a) * t; }

// ChannelTable: reflected CRC table for polynomial 0x8755F7C3.
static const uint32_t kChannelTable[256] = {
    0x00000000u, 0x5826E655u, 0xB04DCCAAu, 0xE86B2AFFu, 0x6E3076D3u, 0x36169086u,
    0xDE7DBA79u, 0x865B5C2Cu, 0xDC60EDA6u, 0x84460BF3u, 0x6C2D210Cu, 0x340BC759u,
    0xB2509B75u, 0xEA767D20u, 0x021D57DFu, 0x5A3BB18Au, 0xB66A34CBu, 0xEE4CD29Eu,
    0x0627F861u, 0x5E011E34u, 0xD85A4218u, 0x807CA44Du, 0x68178EB2u, 0x303168E7u,
    0x6A0AD96Du, 0x322C3F38u, 0xDA4715C7u, 0x8261F392u, 0x043AAFBEu, 0x5C1C49EBu,
    0xB4776314u, 0xEC518541u, 0x627F8611u, 0x3A596044u, 0xD2324ABBu, 0x8A14ACEEu,
    0x0C4FF0C2u, 0x54691697u, 0xBC023C68u, 0xE424DA3Du, 0xBE1F6BB7u, 0xE6398DE2u,
    0x0E52A71Du, 0x56744148u, 0xD02F1D64u, 0x8809FB31u, 0x6062D1CEu, 0x3844379Bu,
    0xD415B2DAu, 0x8C33548Fu, 0x64587E70u, 0x3C7E9825u, 0xBA25C409u, 0xE203225Cu,
    0x0A6808A3u, 0x524EEEF6u, 0x08755F7Cu, 0x5053B929u, 0xB83893D6u, 0xE01E7583u,
    0x664529AFu, 0x3E63CFFAu, 0xD608E505u, 0x8E2E0350u, 0xC4FF0C22u, 0x9CD9EA77u,
    0x74B2C088u, 0x2C9426DDu, 0xAACF7AF1u, 0xF2E99CA4u, 0x1A82B65Bu, 0x42A4500Eu,
    0x189FE184u, 0x40B907D1u, 0xA8D22D2Eu, 0xF0F4CB7Bu, 0x76AF9757u, 0x2E897102u,
    0xC6E25BFDu, 0x9EC4BDA8u, 0x729538E9u, 0x2AB3DEBCu, 0xC2D8F443u, 0x9AFE1216u,
    0x1CA54E3Au, 0x4483A86Fu, 0xACE88290u, 0xF4CE64C5u, 0xAEF5D54Fu, 0xF6D3331Au,
    0x1EB819E5u, 0x469EFFB0u, 0xC0C5A39Cu, 0x98E345C9u, 0x70886F36u, 0x28AE8963u,
    0xA6808A33u, 0xFEA66C66u, 0x16CD4699u, 0x4EEBA0CCu, 0xC8B0FCE0u, 0x90961AB5u,
    0x78FD304Au, 0x20DBD61Fu, 0x7AE06795u, 0x22C681C0u, 0xCAADAB3Fu, 0x928B4D6Au,
    0x14D01146u, 0x4CF6F713u, 0xA49DDDECu, 0xFCBB3BB9u, 0x10EABEF8u, 0x48CC58ADu,
    0xA0A77252u, 0xF8819407u, 0x7EDAC82Bu, 0x26FC2E7Eu, 0xCE970481u, 0x96B1E2D4u,
    0xCC8A535Eu, 0x94ACB50Bu, 0x7CC79FF4u, 0x24E179A1u, 0xA2BA258Du, 0xFA9CC3D8u,
    0x12F7E927u, 0x4AD10F72u, 0x8755F7C3u, 0xDF731196u, 0x37183B69u, 0x6F3EDD3Cu,
    0xE9658110u, 0xB1436745u, 0x59284DBAu, 0x010EABEFu, 0x5B351A65u, 0x0313FC30u,
    0xEB78D6CFu, 0xB35E309Au, 0x35056CB6u, 0x6D238AE3u, 0x8548A01Cu, 0xDD6E4649u,
    0x313FC308u, 0x6919255Du, 0x81720FA2u, 0xD954E9F7u, 0x5F0FB5DBu, 0x0729538Eu,
    0xEF427971u, 0xB7649F24u, 0xED5F2EAEu, 0xB579C8FBu, 0x5D12E204u, 0x05340451u,
    0x836F587Du, 0xDB49BE28u, 0x332294D7u, 0x6B047282u, 0xE52A71D2u, 0xBD0C9787u,
    0x5567BD78u, 0x0D415B2Du, 0x8B1A0701u, 0xD33CE154u, 0x3B57CBABu, 0x63712DFEu,
    0x394A9C74u, 0x616C7A21u, 0x890750DEu, 0xD121B68Bu, 0x577AEAA7u, 0x0F5C0CF2u,
    0xE737260Du, 0xBF11C058u, 0x53404519u, 0x0B66A34Cu, 0xE30D89B3u, 0xBB2B6FE6u,
    0x3D7033CAu, 0x6556D59Fu, 0x8D3DFF60u, 0xD51B1935u, 0x8F20A8BFu, 0xD7064EEAu,
    0x3F6D6415u, 0x674B8240u, 0xE110DE6Cu, 0xB9363839u, 0x515D12C6u, 0x097BF493u,
    0x43AAFBE1u, 0x1B8C1DB4u, 0xF3E7374Bu, 0xABC1D11Eu, 0x2D9A8D32u, 0x75BC6B67u,
    0x9DD74198u, 0xC5F1A7CDu, 0x9FCA1647u, 0xC7ECF012u, 0x2F87DAEDu, 0x77A13CB8u,
    0xF1FA6094u, 0xA9DC86C1u, 0x41B7AC3Eu, 0x19914A6Bu, 0xF5C0CF2Au, 0xADE6297Fu,
    0x458D0380u, 0x1DABE5D5u, 0x9BF0B9F9u, 0xC3D65FACu, 0x2BBD7553u, 0x739B9306u,
    0x29A0228Cu, 0x7186C4D9u, 0x99EDEE26u, 0xC1CB0873u, 0x4790545Fu, 0x1FB6B20Au,
    0xF7DD98F5u, 0xAFFB7EA0u, 0x21D57DF0u, 0x79F39BA5u, 0x9198B15Au, 0xC9BE570Fu,
    0x4FE50B23u, 0x17C3ED76u, 0xFFA8C789u, 0xA78E21DCu, 0xFDB59056u, 0xA5937603u,
    0x4DF85CFCu, 0x15DEBAA9u, 0x9385E685u, 0xCBA300D0u, 0x23C82A2Fu, 0x7BEECC7Au,
    0x97BF493Bu, 0xCF99AF6Eu, 0x27F28591u, 0x7FD463C4u, 0xF98F3FE8u, 0xA1A9D9BDu,
    0x49C2F342u, 0x11E41517u, 0x4BDFA49Du, 0x13F942C8u, 0xFB926837u, 0xA3B48E62u,
    0x25EFD24Eu, 0x7DC9341Bu, 0x95A21EE4u, 0xCD84F8B1u,
};
inline uint32_t crcChannelTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChannelTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class ChunkStateEx : uint16_t {
    Culled = 0,
    Closed = 4,
    Active = 5,
    Sleeping = 3,
    Retired = 16,
    Looping = 20,
    Ready = 24,
    Interpolated = 7,
    Unreliable = 32,
    Duplicate = 9,
    Late = 40,
    None = 11,
    Sensor = 12,
    Unique = 13
};
inline const char* toString(ChunkStateEx v) {
    switch (v) {
        case ChunkStateEx::Culled: return "Culled";
        case ChunkStateEx::Closed: return "Closed";
        case ChunkStateEx::Active: return "Active";
        case ChunkStateEx::Sleeping: return "Sleeping";
        case ChunkStateEx::Retired: return "Retired";
        case ChunkStateEx::Looping: return "Looping";
        case ChunkStateEx::Ready: return "Ready";
        case ChunkStateEx::Interpolated: return "Interpolated";
        case ChunkStateEx::Unreliable: return "Unreliable";
        case ChunkStateEx::Duplicate: return "Duplicate";
        case ChunkStateEx::Late: return "Late";
        case ChunkStateEx::None: return "None";
        case ChunkStateEx::Sensor: return "Sensor";
        case ChunkStateEx::Unique: return "Unique";
    }
    return "?";
}

} // namespace ath::render
