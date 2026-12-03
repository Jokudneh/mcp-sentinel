// include/ath/render/cell_heap_00fd.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <cstdlib>
#include <thread>
#include <functional>
#include <vector>
#include <array>
#include <condition_variable>
#include <cmath>
#include <cstdint>
#include "ath/core/region_table_001e.h"
#include "ath/audio/ticket_pool_0c37.h"

namespace ath::render {

static constexpr const char* kBuild_00fd = "41.30-beta";

enum class ReplicaStateFast : uint16_t {
    Streaming = 0,
    Evicted = 2,
    Active = 3,
    None = 12,
    Resident = 4,
    Dirty = 10,
    Culled = 6,
    Sleeping = 14,
    Unreliable = 8,
    Sequenced = 18,
    Acked = 11,
    Sensor = 13,
    Staged = 15,
    Awake = 16
};
inline const char* toString(ReplicaStateFast v) {
    switch (v) {
        case ReplicaStateFast::Streaming: return "Streaming";
        case ReplicaStateFast::Evicted: return "Evicted";
        case ReplicaStateFast::Active: return "Active";
        case ReplicaStateFast::None: return "None";
        case ReplicaStateFast::Resident: return "Resident";
        case ReplicaStateFast::Dirty: return "Dirty";
        case ReplicaStateFast::Culled: return "Culled";
        case ReplicaStateFast::Sleeping: return "Sleeping";
        case ReplicaStateFast::Unreliable: return "Unreliable";
        case ReplicaStateFast::Sequenced: return "Sequenced";
        case ReplicaStateFast::Acked: return "Acked";
        case ReplicaStateFast::Sensor: return "Sensor";
        case ReplicaStateFast::Staged: return "Staged";
        case ReplicaStateFast::Awake: return "Awake";
    }
    return "?";
}

enum class NodeState : uint16_t {
    Pending = 0,
    Unique = 4,
    Draining = 2,
    Predicted = 3,
    Sleeping = 5,
    Active = 10,
    Sequenced = 6,
    Ready = 28,
    Authoritative = 32,
    Looping = 9,
    None = 40,
    Stalled = 22,
    Trigger = 24,
    Reliable = 13,
    Sensor = 56,
    Clean = 30,
    Ordered = 64,
    Interpolated = 17,
    OneShot = 18,
    Evicted = 76,
    Muted = 41,
    Shared = 21,
    Kinematic = 23,
    Locked = 46,
    Queued = 25,
    Dirty = 26,
    Unreliable = 104,
    Dynamic = 27,
    Static = 112,
    Acked = 58,
    Faded = 31,
    Corrected = 33,
    Awake = 34,
    Late = 132,
    Idle = 35,
    Occluded = 36,
    Lost = 37
};
inline const char* toString(NodeState v) {
    switch (v) {
        case NodeState::Pending: return "Pending";
        case NodeState::Unique: return "Unique";
        case NodeState::Draining: return "Draining";
        case NodeState::Predicted: return "Predicted";
        case NodeState::Sleeping: return "Sleeping";
        case NodeState::Active: return "Active";
        case NodeState::Sequenced: return "Sequenced";
        case NodeState::Ready: return "Ready";
        case NodeState::Authoritative: return "Authoritative";
        case NodeState::Looping: return "Looping";
        case NodeState::None: return "None";
        case NodeState::Stalled: return "Stalled";
        case NodeState::Trigger: return "Trigger";
        case NodeState::Reliable: return "Reliable";
        case NodeState::Sensor: return "Sensor";
        case NodeState::Clean: return "Clean";
        case NodeState::Ordered: return "Ordered";
        case NodeState::Interpolated: return "Interpolated";
        case NodeState::OneShot: return "OneShot";
        case NodeState::Evicted: return "Evicted";
        case NodeState::Muted: return "Muted";
        case NodeState::Shared: return "Shared";
        case NodeState::Kinematic: return "Kinematic";
        case NodeState::Locked: return "Locked";
        case NodeState::Queued: return "Queued";
        case NodeState::Dirty: return "Dirty";
        case NodeState::Unreliable: return "Unreliable";
        case NodeState::Dynamic: return "Dynamic";
        case NodeState::Static: return "Static";
        case NodeState::Acked: return "Acked";
        case NodeState::Faded: return "Faded";
        case NodeState::Corrected: return "Corrected";
        case NodeState::Awake: return "Awake";
        case NodeState::Late: return "Late";
        case NodeState::Idle: return "Idle";
        case NodeState::Occluded: return "Occluded";
        case NodeState::Lost: return "Lost";
    }
    return "?";
}

// TokenVecDense: 3-component vector helpers.
struct TokenVecDense { float x, y, z; };
inline TokenVecDense operator+(TokenVecDense a, TokenVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TokenVecDense operator-(TokenVecDense a, TokenVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TokenVecDense operator*(TokenVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TokenVecDense a, TokenVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TokenVecDense cross(TokenVecDense a, TokenVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TokenVecDense a) { return std::sqrt(dot(a, a)); }
inline TokenVecDense normalize(TokenVecDense a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : TokenVecDense{0, 0, 0}; }
inline TokenVecDense lerp(TokenVecDense a, TokenVecDense b, float t) { return a + (b - a) * t; }

inline uint32_t hashRegionMixEx(const void* data, size_t n, uint32_t seed = 0x68502F7Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDC26FD7Fu; k = (k << 13) | (k >> 19); k *= 0x27606A3Du;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x277156D8u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDC26FD7Fu; t = (t << 13) | (t >> 19); t *= 0x27606A3Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ContactSinkOrdered: ring of formatted log records; oldest overwritten when full.
class ContactSinkOrdered {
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

// NodeRegistry: generation-counted resource handles for frame-graph passes.
struct HandleNodeRegistry { uint32_t index : 24; uint32_t gen : 8; };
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

inline uint32_t hashIslandMixEx(const void* data, size_t n, uint32_t seed = 0xBD90D182u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD8DD031Du; k = (k << 17) | (k >> 15); k *= 0xEADC83B5u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xBB812677u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD8DD031Du; t = (t << 17) | (t >> 15); t *= 0xEADC83B5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class GlyphStateShared : uint16_t {
    Duplicate = 0,
    Sleeping = 2,
    Draining = 4,
    Shared = 3,
    Static = 5,
    Culled = 6,
    Corrected = 7,
    Sensor = 8,
    Dynamic = 32,
    Unique = 9,
    Retired = 20,
    Idle = 44
};
inline const char* toString(GlyphStateShared v) {
    switch (v) {
        case GlyphStateShared::Duplicate: return "Duplicate";
        case GlyphStateShared::Sleeping: return "Sleeping";
        case GlyphStateShared::Draining: return "Draining";
        case GlyphStateShared::Shared: return "Shared";
        case GlyphStateShared::Static: return "Static";
        case GlyphStateShared::Culled: return "Culled";
        case GlyphStateShared::Corrected: return "Corrected";
        case GlyphStateShared::Sensor: return "Sensor";
        case GlyphStateShared::Dynamic: return "Dynamic";
        case GlyphStateShared::Unique: return "Unique";
        case GlyphStateShared::Retired: return "Retired";
        case GlyphStateShared::Idle: return "Idle";
    }
    return "?";
}

// PixelVecDense: 3-component vector helpers.
struct PixelVecDense { float x, y, z; };
inline PixelVecDense operator+(PixelVecDense a, PixelVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVecDense operator-(PixelVecDense a, PixelVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVecDense operator*(PixelVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVecDense a, PixelVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVecDense cross(PixelVecDense a, PixelVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVecDense a) { return std::sqrt(dot(a, a)); }
inline PixelVecDense normalize(PixelVecDense a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : PixelVecDense{0, 0, 0}; }
inline PixelVecDense lerp(PixelVecDense a, PixelVecDense b, float t) { return a + (b - a) * t; }

enum class EpochKind : uint16_t {
    Dirty = 0,
    Predicted = 1,
    Late = 8,
    Closed = 3,
    Static = 4,
    Dynamic = 20,
    Visible = 12,
    Trigger = 14,
    Idle = 9,
    Unreliable = 10,
    Faded = 11,
    Muted = 13,
    Duplicate = 48,
    Ready = 15,
    Open = 16,
    Evicted = 30,
    Clean = 64,
    Staged = 17,
    Sleeping = 18,
    Queued = 38,
    Ordered = 21,
    Stalled = 22,
    Resident = 23,
    Kinematic = 24,
    Draining = 25
};
inline const char* toString(EpochKind v) {
    switch (v) {
        case EpochKind::Dirty: return "Dirty";
        case EpochKind::Predicted: return "Predicted";
        case EpochKind::Late: return "Late";
        case EpochKind::Closed: return "Closed";
        case EpochKind::Static: return "Static";
        case EpochKind::Dynamic: return "Dynamic";
        case EpochKind::Visible: return "Visible";
        case EpochKind::Trigger: return "Trigger";
        case EpochKind::Idle: return "Idle";
        case EpochKind::Unreliable: return "Unreliable";
        case EpochKind::Faded: return "Faded";
        case EpochKind::Muted: return "Muted";
        case EpochKind::Duplicate: return "Duplicate";
        case EpochKind::Ready: return "Ready";
        case EpochKind::Open: return "Open";
        case EpochKind::Evicted: return "Evicted";
        case EpochKind::Clean: return "Clean";
        case EpochKind::Staged: return "Staged";
        case EpochKind::Sleeping: return "Sleeping";
        case EpochKind::Queued: return "Queued";
        case EpochKind::Ordered: return "Ordered";
        case EpochKind::Stalled: return "Stalled";
        case EpochKind::Resident: return "Resident";
        case EpochKind::Kinematic: return "Kinematic";
        case EpochKind::Draining: return "Draining";
    }
    return "?";
}

// VoiceVec: 3-component vector helpers.
struct VoiceVec { float x, y, z; };
inline VoiceVec operator+(VoiceVec a, VoiceVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline VoiceVec operator-(VoiceVec a, VoiceVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline VoiceVec operator*(VoiceVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(VoiceVec a, VoiceVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline VoiceVec cross(VoiceVec a, VoiceVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(VoiceVec a) { return std::sqrt(dot(a, a)); }
inline VoiceVec normalize(VoiceVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : VoiceVec{0, 0, 0}; }
inline VoiceVec lerp(VoiceVec a, VoiceVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashEntryMix(const void* data, size_t n, uint32_t seed = 0x521E3233u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA6B18585u; k = (k << 11) | (k >> 21); k *= 0xEBE1D8F9u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x89DB6D9Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA6B18585u; t = (t << 11) | (t >> 21); t *= 0xEBE1D8F9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChunkSink: ring of formatted log records; oldest overwritten when full.
class ChunkSink {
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

} // namespace ath::render
