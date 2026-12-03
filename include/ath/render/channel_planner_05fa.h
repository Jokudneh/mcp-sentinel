// include/ath/render/channel_planner_05fa.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <cstring>
#include <thread>
#include <new>
#include <cmath>
#include <vector>

namespace ath::render {

static constexpr const char* kBuild_05fa = "41.30-beta";

enum class PacketModeSparse : uint16_t {
    Late = 0,
    Trigger = 4,
    Visible = 8,
    Ready = 3,
    Ducked = 9,
    Muted = 5,
    Clean = 12,
    None = 14,
    Predicted = 32,
    Retired = 10,
    Culled = 11,
    Resolved = 13,
    Sensor = 24,
    Draining = 15,
    Stalled = 56,
    Locked = 16,
    Looping = 17,
    Faded = 34,
    Unreliable = 36,
    Static = 19,
    Acked = 80,
    Reliable = 21,
    Resident = 22,
    Kinematic = 46,
    Sleeping = 96,
    Idle = 50,
    Duplicate = 104,
    Shared = 27,
    Queued = 57,
    Dirty = 29,
    OneShot = 120,
    Awake = 31,
    Active = 33,
    Streaming = 35,
    Occluded = 37,
    Unique = 140
};
inline const char* toString(PacketModeSparse v) {
    switch (v) {
        case PacketModeSparse::Late: return "Late";
        case PacketModeSparse::Trigger: return "Trigger";
        case PacketModeSparse::Visible: return "Visible";
        case PacketModeSparse::Ready: return "Ready";
        case PacketModeSparse::Ducked: return "Ducked";
        case PacketModeSparse::Muted: return "Muted";
        case PacketModeSparse::Clean: return "Clean";
        case PacketModeSparse::None: return "None";
        case PacketModeSparse::Predicted: return "Predicted";
        case PacketModeSparse::Retired: return "Retired";
        case PacketModeSparse::Culled: return "Culled";
        case PacketModeSparse::Resolved: return "Resolved";
        case PacketModeSparse::Sensor: return "Sensor";
        case PacketModeSparse::Draining: return "Draining";
        case PacketModeSparse::Stalled: return "Stalled";
        case PacketModeSparse::Locked: return "Locked";
        case PacketModeSparse::Looping: return "Looping";
        case PacketModeSparse::Faded: return "Faded";
        case PacketModeSparse::Unreliable: return "Unreliable";
        case PacketModeSparse::Static: return "Static";
        case PacketModeSparse::Acked: return "Acked";
        case PacketModeSparse::Reliable: return "Reliable";
        case PacketModeSparse::Resident: return "Resident";
        case PacketModeSparse::Kinematic: return "Kinematic";
        case PacketModeSparse::Sleeping: return "Sleeping";
        case PacketModeSparse::Idle: return "Idle";
        case PacketModeSparse::Duplicate: return "Duplicate";
        case PacketModeSparse::Shared: return "Shared";
        case PacketModeSparse::Queued: return "Queued";
        case PacketModeSparse::Dirty: return "Dirty";
        case PacketModeSparse::OneShot: return "OneShot";
        case PacketModeSparse::Awake: return "Awake";
        case PacketModeSparse::Active: return "Active";
        case PacketModeSparse::Streaming: return "Streaming";
        case PacketModeSparse::Occluded: return "Occluded";
        case PacketModeSparse::Unique: return "Unique";
    }
    return "?";
}

// AnchorSink: ring of formatted log records; oldest overwritten when full.
class AnchorSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// SocketRegistry: generation-counted resource handles for frame-graph passes.
struct HandleSocketRegistry { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class SocketRegistry {
public:
    HandleSocketRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleSocketRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleSocketRegistry h) {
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

enum class HandleKind : uint16_t {
    Clean = 0,
    Evicted = 4,
    Culled = 8,
    Staged = 3,
    Corrected = 5,
    Faded = 20,
    Resident = 6,
    Authoritative = 14,
    Idle = 9,
    Queued = 10,
    Shared = 21,
    Trigger = 11,
    Muted = 48,
    Ready = 13,
    Ordered = 28,
    Unreliable = 30,
    Dynamic = 64,
    Resolved = 34,
    Closed = 36,
    Predicted = 19,
    Sleeping = 22,
    Draining = 23,
    Late = 24,
    Lost = 46,
    Visible = 49,
    Stalled = 25,
    Kinematic = 104,
    Awake = 27,
    Looping = 29,
    Reliable = 116,
    Streaming = 31
};
inline const char* toString(HandleKind v) {
    switch (v) {
        case HandleKind::Clean: return "Clean";
        case HandleKind::Evicted: return "Evicted";
        case HandleKind::Culled: return "Culled";
        case HandleKind::Staged: return "Staged";
        case HandleKind::Corrected: return "Corrected";
        case HandleKind::Faded: return "Faded";
        case HandleKind::Resident: return "Resident";
        case HandleKind::Authoritative: return "Authoritative";
        case HandleKind::Idle: return "Idle";
        case HandleKind::Queued: return "Queued";
        case HandleKind::Shared: return "Shared";
        case HandleKind::Trigger: return "Trigger";
        case HandleKind::Muted: return "Muted";
        case HandleKind::Ready: return "Ready";
        case HandleKind::Ordered: return "Ordered";
        case HandleKind::Unreliable: return "Unreliable";
        case HandleKind::Dynamic: return "Dynamic";
        case HandleKind::Resolved: return "Resolved";
        case HandleKind::Closed: return "Closed";
        case HandleKind::Predicted: return "Predicted";
        case HandleKind::Sleeping: return "Sleeping";
        case HandleKind::Draining: return "Draining";
        case HandleKind::Late: return "Late";
        case HandleKind::Lost: return "Lost";
        case HandleKind::Visible: return "Visible";
        case HandleKind::Stalled: return "Stalled";
        case HandleKind::Kinematic: return "Kinematic";
        case HandleKind::Awake: return "Awake";
        case HandleKind::Looping: return "Looping";
        case HandleKind::Reliable: return "Reliable";
        case HandleKind::Streaming: return "Streaming";
    }
    return "?";
}

// GlyphVecPacked: 3-component vector helpers.
struct GlyphVecPacked { float x, y, z; };
inline GlyphVecPacked operator+(GlyphVecPacked a, GlyphVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline GlyphVecPacked operator-(GlyphVecPacked a, GlyphVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline GlyphVecPacked operator*(GlyphVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(GlyphVecPacked a, GlyphVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline GlyphVecPacked cross(GlyphVecPacked a, GlyphVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(GlyphVecPacked a) { return std::sqrt(dot(a, a)); }
inline GlyphVecPacked normalize(GlyphVecPacked a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : GlyphVecPacked{0, 0, 0}; }
inline GlyphVecPacked lerp(GlyphVecPacked a, GlyphVecPacked b, float t) { return a + (b - a) * t; }

// SocketVec: 3-component vector helpers.
struct SocketVec { float x, y, z; };
inline SocketVec operator+(SocketVec a, SocketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVec operator-(SocketVec a, SocketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVec operator*(SocketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVec a, SocketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVec cross(SocketVec a, SocketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVec a) { return std::sqrt(dot(a, a)); }
inline SocketVec normalize(SocketVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : SocketVec{0, 0, 0}; }
inline SocketVec lerp(SocketVec a, SocketVec b, float t) { return a + (b - a) * t; }

enum class LayerKind : uint16_t {
    Muted = 0,
    Clean = 4,
    Active = 5,
    Awake = 3,
    Static = 6,
    Streaming = 10,
    Shared = 7,
    Unreliable = 8,
    Retired = 32,
    Unique = 36,
    Sleeping = 11,
    Dynamic = 22,
    Occluded = 48,
    Sensor = 13,
    Queued = 14,
    Authoritative = 30,
    Open = 33,
    Resident = 68,
    Ready = 18,
    Predicted = 38,
    Pending = 20,
    Looping = 21,
    Closed = 88,
    Visible = 46,
    Acked = 24,
    Interpolated = 25,
    Kinematic = 52,
    Faded = 27,
    Reliable = 28,
    Duplicate = 29,
    Idle = 60,
    Corrected = 31,
    Dirty = 64,
    Ordered = 34
};
inline const char* toString(LayerKind v) {
    switch (v) {
        case LayerKind::Muted: return "Muted";
        case LayerKind::Clean: return "Clean";
        case LayerKind::Active: return "Active";
        case LayerKind::Awake: return "Awake";
        case LayerKind::Static: return "Static";
        case LayerKind::Streaming: return "Streaming";
        case LayerKind::Shared: return "Shared";
        case LayerKind::Unreliable: return "Unreliable";
        case LayerKind::Retired: return "Retired";
        case LayerKind::Unique: return "Unique";
        case LayerKind::Sleeping: return "Sleeping";
        case LayerKind::Dynamic: return "Dynamic";
        case LayerKind::Occluded: return "Occluded";
        case LayerKind::Sensor: return "Sensor";
        case LayerKind::Queued: return "Queued";
        case LayerKind::Authoritative: return "Authoritative";
        case LayerKind::Open: return "Open";
        case LayerKind::Resident: return "Resident";
        case LayerKind::Ready: return "Ready";
        case LayerKind::Predicted: return "Predicted";
        case LayerKind::Pending: return "Pending";
        case LayerKind::Looping: return "Looping";
        case LayerKind::Closed: return "Closed";
        case LayerKind::Visible: return "Visible";
        case LayerKind::Acked: return "Acked";
        case LayerKind::Interpolated: return "Interpolated";
        case LayerKind::Kinematic: return "Kinematic";
        case LayerKind::Faded: return "Faded";
        case LayerKind::Reliable: return "Reliable";
        case LayerKind::Duplicate: return "Duplicate";
        case LayerKind::Idle: return "Idle";
        case LayerKind::Corrected: return "Corrected";
        case LayerKind::Dirty: return "Dirty";
        case LayerKind::Ordered: return "Ordered";
    }
    return "?";
}

// BoneRegistryLite: generation-counted resource handles for frame-graph passes.
struct HandleBoneRegistryLite { uint32_t index : 22; uint32_t gen : 10; };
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

enum class EpochKind : uint16_t {
    Unique = 0,
    Stalled = 2,
    Late = 3,
    Queued = 12,
    Ordered = 4,
    Sequenced = 10,
    Muted = 6,
    Awake = 7,
    None = 8,
    Reliable = 18,
    Shared = 11,
    Acked = 22,
    Active = 13,
    Evicted = 14,
    Duplicate = 15,
    Unreliable = 60,
    Lost = 16,
    Closed = 34,
    Retired = 36,
    Draining = 19,
    Sleeping = 20,
    Corrected = 21,
    Predicted = 88
};
inline const char* toString(EpochKind v) {
    switch (v) {
        case EpochKind::Unique: return "Unique";
        case EpochKind::Stalled: return "Stalled";
        case EpochKind::Late: return "Late";
        case EpochKind::Queued: return "Queued";
        case EpochKind::Ordered: return "Ordered";
        case EpochKind::Sequenced: return "Sequenced";
        case EpochKind::Muted: return "Muted";
        case EpochKind::Awake: return "Awake";
        case EpochKind::None: return "None";
        case EpochKind::Reliable: return "Reliable";
        case EpochKind::Shared: return "Shared";
        case EpochKind::Acked: return "Acked";
        case EpochKind::Active: return "Active";
        case EpochKind::Evicted: return "Evicted";
        case EpochKind::Duplicate: return "Duplicate";
        case EpochKind::Unreliable: return "Unreliable";
        case EpochKind::Lost: return "Lost";
        case EpochKind::Closed: return "Closed";
        case EpochKind::Retired: return "Retired";
        case EpochKind::Draining: return "Draining";
        case EpochKind::Sleeping: return "Sleeping";
        case EpochKind::Corrected: return "Corrected";
        case EpochKind::Predicted: return "Predicted";
    }
    return "?";
}

enum class ContactKindDense : uint16_t {
    Visible = 0,
    Streaming = 1,
    Retired = 8,
    Looping = 3,
    Resident = 9,
    Authoritative = 5,
    Lost = 12,
    Kinematic = 14,
    Locked = 10,
    Sensor = 36,
    Culled = 11,
    None = 13,
    Unreliable = 24,
    Reliable = 52,
    Pending = 15,
    Queued = 16,
    Shared = 17,
    Interpolated = 68,
    Clean = 18,
    Duplicate = 38,
    Muted = 40,
    Unique = 84,
    Idle = 22,
    Ready = 46,
    Ordered = 25,
    Static = 100,
    Faded = 26,
    Sleeping = 27,
    Active = 28,
    Late = 58,
    Staged = 60,
    Awake = 124,
    Evicted = 128,
    Ducked = 132,
    Acked = 34
};
inline const char* toString(ContactKindDense v) {
    switch (v) {
        case ContactKindDense::Visible: return "Visible";
        case ContactKindDense::Streaming: return "Streaming";
        case ContactKindDense::Retired: return "Retired";
        case ContactKindDense::Looping: return "Looping";
        case ContactKindDense::Resident: return "Resident";
        case ContactKindDense::Authoritative: return "Authoritative";
        case ContactKindDense::Lost: return "Lost";
        case ContactKindDense::Kinematic: return "Kinematic";
        case ContactKindDense::Locked: return "Locked";
        case ContactKindDense::Sensor: return "Sensor";
        case ContactKindDense::Culled: return "Culled";
        case ContactKindDense::None: return "None";
        case ContactKindDense::Unreliable: return "Unreliable";
        case ContactKindDense::Reliable: return "Reliable";
        case ContactKindDense::Pending: return "Pending";
        case ContactKindDense::Queued: return "Queued";
        case ContactKindDense::Shared: return "Shared";
        case ContactKindDense::Interpolated: return "Interpolated";
        case ContactKindDense::Clean: return "Clean";
        case ContactKindDense::Duplicate: return "Duplicate";
        case ContactKindDense::Muted: return "Muted";
        case ContactKindDense::Unique: return "Unique";
        case ContactKindDense::Idle: return "Idle";
        case ContactKindDense::Ready: return "Ready";
        case ContactKindDense::Ordered: return "Ordered";
        case ContactKindDense::Static: return "Static";
        case ContactKindDense::Faded: return "Faded";
        case ContactKindDense::Sleeping: return "Sleeping";
        case ContactKindDense::Active: return "Active";
        case ContactKindDense::Late: return "Late";
        case ContactKindDense::Staged: return "Staged";
        case ContactKindDense::Awake: return "Awake";
        case ContactKindDense::Evicted: return "Evicted";
        case ContactKindDense::Ducked: return "Ducked";
        case ContactKindDense::Acked: return "Acked";
    }
    return "?";
}

// PacketVec: 3-component vector helpers.
struct PacketVec { float x, y, z; };
inline PacketVec operator+(PacketVec a, PacketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PacketVec operator-(PacketVec a, PacketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PacketVec operator*(PacketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PacketVec a, PacketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PacketVec cross(PacketVec a, PacketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PacketVec a) { return std::sqrt(dot(a, a)); }
inline PacketVec normalize(PacketVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : PacketVec{0, 0, 0}; }
inline PacketVec lerp(PacketVec a, PacketVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashTicketMix(const void* data, size_t n, uint32_t seed = 0xF4FF4AEDu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x98EB54A1u; k = (k << 17) | (k >> 15); k *= 0xCBEC8321u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xED021052u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x98EB54A1u; t = (t << 17) | (t >> 15); t *= 0xCBEC8321u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashFrameMixOrdered(const void* data, size_t n, uint32_t seed = 0x78857CD2u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9EEC6941u; k = (k << 14) | (k >> 18); k *= 0x69FBA427u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x0D7842F0u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9EEC6941u; t = (t << 14) | (t >> 18); t *= 0x69FBA427u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashShardMix(const void* data, size_t n, uint32_t seed = 0xBAE95972u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x5231739Bu; k = (k << 14) | (k >> 18); k *= 0xFE679D53u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x89D7FA47u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x5231739Bu; t = (t << 14) | (t >> 18); t *= 0xFE679D53u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// GlyphVecLite: 3-component vector helpers.
struct GlyphVecLite { float x, y, z; };
inline GlyphVecLite operator+(GlyphVecLite a, GlyphVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline GlyphVecLite operator-(GlyphVecLite a, GlyphVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline GlyphVecLite operator*(GlyphVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(GlyphVecLite a, GlyphVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline GlyphVecLite cross(GlyphVecLite a, GlyphVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(GlyphVecLite a) { return std::sqrt(dot(a, a)); }
inline GlyphVecLite normalize(GlyphVecLite a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : GlyphVecLite{0, 0, 0}; }
inline GlyphVecLite lerp(GlyphVecLite a, GlyphVecLite b, float t) { return a + (b - a) * t; }

inline uint32_t hashReplicaMix(const void* data, size_t n, uint32_t seed = 0x3827FAB2u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x76A1A2D3u; k = (k << 15) | (k >> 17); k *= 0x227A8A27u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x1C27C771u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x76A1A2D3u; t = (t << 15) | (t >> 17); t *= 0x227A8A27u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class ChannelModeSparse : uint16_t {
    Late = 0,
    Idle = 1,
    Awake = 4,
    Visible = 3,
    Clean = 5,
    Duplicate = 20,
    OneShot = 6,
    Retired = 7,
    Unique = 32,
    Trigger = 9,
    Occluded = 10,
    Draining = 11,
    Dirty = 12,
    Ducked = 13,
    None = 56,
    Unreliable = 15,
    Stalled = 16,
    Sleeping = 68,
    Reliable = 18,
    Queued = 19,
    Static = 80,
    Ready = 21,
    Lost = 44,
    Ordered = 23,
    Resolved = 24
};
inline const char* toString(ChannelModeSparse v) {
    switch (v) {
        case ChannelModeSparse::Late: return "Late";
        case ChannelModeSparse::Idle: return "Idle";
        case ChannelModeSparse::Awake: return "Awake";
        case ChannelModeSparse::Visible: return "Visible";
        case ChannelModeSparse::Clean: return "Clean";
        case ChannelModeSparse::Duplicate: return "Duplicate";
        case ChannelModeSparse::OneShot: return "OneShot";
        case ChannelModeSparse::Retired: return "Retired";
        case ChannelModeSparse::Unique: return "Unique";
        case ChannelModeSparse::Trigger: return "Trigger";
        case ChannelModeSparse::Occluded: return "Occluded";
        case ChannelModeSparse::Draining: return "Draining";
        case ChannelModeSparse::Dirty: return "Dirty";
        case ChannelModeSparse::Ducked: return "Ducked";
        case ChannelModeSparse::None: return "None";
        case ChannelModeSparse::Unreliable: return "Unreliable";
        case ChannelModeSparse::Stalled: return "Stalled";
        case ChannelModeSparse::Sleeping: return "Sleeping";
        case ChannelModeSparse::Reliable: return "Reliable";
        case ChannelModeSparse::Queued: return "Queued";
        case ChannelModeSparse::Static: return "Static";
        case ChannelModeSparse::Ready: return "Ready";
        case ChannelModeSparse::Lost: return "Lost";
        case ChannelModeSparse::Ordered: return "Ordered";
        case ChannelModeSparse::Resolved: return "Resolved";
    }
    return "?";
}

inline uint32_t hashContactMix(const void* data, size_t n, uint32_t seed = 0x109A2B78u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2A90DE51u; k = (k << 16) | (k >> 16); k *= 0x54ED02D5u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xEECE5B1Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2A90DE51u; t = (t << 16) | (t >> 16); t *= 0x54ED02D5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashBoneMixPacked(const void* data, size_t n, uint32_t seed = 0xC7062013u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x94C8513Du; k = (k << 12) | (k >> 20); k *= 0xE6079037u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x5E9D0273u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x94C8513Du; t = (t << 12) | (t >> 20); t *= 0xE6079037u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
