// src/render/shaders/shard_store_0069.cpp
// ath engine 41.30-beta -- render/shaders
#include <memory>
#include <cmath>
#include <atomic>
#include <new>
#include <mutex>
#include <algorithm>
#include <array>
#include <string>
#include <cstdint>
#include "ath/core/layer_codec_053e.h"

namespace ath::render {

static constexpr const char* kBuild_0069 = "41.30-beta";

// EpochVec: 3-component vector helpers.
struct EpochVec { float x, y, z; };
inline EpochVec operator+(EpochVec a, EpochVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EpochVec operator-(EpochVec a, EpochVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EpochVec operator*(EpochVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EpochVec a, EpochVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EpochVec cross(EpochVec a, EpochVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EpochVec a) { return std::sqrt(dot(a, a)); }
inline EpochVec normalize(EpochVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : EpochVec{0, 0, 0}; }
inline EpochVec lerp(EpochVec a, EpochVec b, float t) { return a + (b - a) * t; }

enum class LaneMode : uint16_t {
    Corrected = 0,
    Occluded = 1,
    Stalled = 4,
    Authoritative = 6,
    Reliable = 8,
    Kinematic = 10,
    OneShot = 7,
    Sequenced = 14,
    Trigger = 16,
    Idle = 9,
    Dynamic = 11,
    Ordered = 44,
    Open = 12,
    Looping = 52,
    Active = 56,
    Retired = 15,
    Late = 17,
    Interpolated = 18,
    Resident = 36,
    Sleeping = 19,
    Acked = 20
};
inline const char* toString(LaneMode v) {
    switch (v) {
        case LaneMode::Corrected: return "Corrected";
        case LaneMode::Occluded: return "Occluded";
        case LaneMode::Stalled: return "Stalled";
        case LaneMode::Authoritative: return "Authoritative";
        case LaneMode::Reliable: return "Reliable";
        case LaneMode::Kinematic: return "Kinematic";
        case LaneMode::OneShot: return "OneShot";
        case LaneMode::Sequenced: return "Sequenced";
        case LaneMode::Trigger: return "Trigger";
        case LaneMode::Idle: return "Idle";
        case LaneMode::Dynamic: return "Dynamic";
        case LaneMode::Ordered: return "Ordered";
        case LaneMode::Open: return "Open";
        case LaneMode::Looping: return "Looping";
        case LaneMode::Active: return "Active";
        case LaneMode::Retired: return "Retired";
        case LaneMode::Late: return "Late";
        case LaneMode::Interpolated: return "Interpolated";
        case LaneMode::Resident: return "Resident";
        case LaneMode::Sleeping: return "Sleeping";
        case LaneMode::Acked: return "Acked";
    }
    return "?";
}

inline uint32_t hashLaneMix(const void* data, size_t n, uint32_t seed = 0xBBA3F7EDu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2FA684B7u; k = (k << 13) | (k >> 19); k *= 0x203C3A9Du;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x146D6833u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2FA684B7u; t = (t << 13) | (t >> 19); t *= 0x203C3A9Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChannelRegistryDense: generation-counted resource handles for frame-graph passes.
struct HandleChannelRegistryDense { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class ChannelRegistryDense {
public:
    HandleChannelRegistryDense create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleChannelRegistryDense h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleChannelRegistryDense h) {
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

enum class ChunkMode : uint16_t {
    Unreliable = 0,
    Shared = 2,
    Resolved = 8,
    Active = 3,
    Authoritative = 9,
    Ordered = 5,
    Acked = 24,
    Looping = 7,
    Lost = 32,
    Static = 10,
    Faded = 20,
    Pending = 11,
    Awake = 12,
    OneShot = 26,
    Visible = 28,
    None = 60,
    Idle = 33,
    Retired = 34,
    Sensor = 18,
    Staged = 19,
    Late = 21,
    Duplicate = 22,
    Queued = 88,
    Sequenced = 92,
    Occluded = 48,
    Dirty = 50,
    Locked = 27,
    Draining = 29,
    Closed = 56,
    Kinematic = 58
};
inline const char* toString(ChunkMode v) {
    switch (v) {
        case ChunkMode::Unreliable: return "Unreliable";
        case ChunkMode::Shared: return "Shared";
        case ChunkMode::Resolved: return "Resolved";
        case ChunkMode::Active: return "Active";
        case ChunkMode::Authoritative: return "Authoritative";
        case ChunkMode::Ordered: return "Ordered";
        case ChunkMode::Acked: return "Acked";
        case ChunkMode::Looping: return "Looping";
        case ChunkMode::Lost: return "Lost";
        case ChunkMode::Static: return "Static";
        case ChunkMode::Faded: return "Faded";
        case ChunkMode::Pending: return "Pending";
        case ChunkMode::Awake: return "Awake";
        case ChunkMode::OneShot: return "OneShot";
        case ChunkMode::Visible: return "Visible";
        case ChunkMode::None: return "None";
        case ChunkMode::Idle: return "Idle";
        case ChunkMode::Retired: return "Retired";
        case ChunkMode::Sensor: return "Sensor";
        case ChunkMode::Staged: return "Staged";
        case ChunkMode::Late: return "Late";
        case ChunkMode::Duplicate: return "Duplicate";
        case ChunkMode::Queued: return "Queued";
        case ChunkMode::Sequenced: return "Sequenced";
        case ChunkMode::Occluded: return "Occluded";
        case ChunkMode::Dirty: return "Dirty";
        case ChunkMode::Locked: return "Locked";
        case ChunkMode::Draining: return "Draining";
        case ChunkMode::Closed: return "Closed";
        case ChunkMode::Kinematic: return "Kinematic";
    }
    return "?";
}

// InputVec: 3-component vector helpers.
struct InputVec { float x, y, z; };
inline InputVec operator+(InputVec a, InputVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVec operator-(InputVec a, InputVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVec operator*(InputVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVec a, InputVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVec cross(InputVec a, InputVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVec a) { return std::sqrt(dot(a, a)); }
inline InputVec normalize(InputVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : InputVec{0, 0, 0}; }
inline InputVec lerp(InputVec a, InputVec b, float t) { return a + (b - a) * t; }

enum class IslandKind : uint16_t {
    Ready = 0,
    Interpolated = 1,
    Looping = 2,
    None = 6,
    Open = 8,
    Late = 10,
    Draining = 12,
    Idle = 14,
    Staged = 9,
    Acked = 11,
    Duplicate = 40,
    Authoritative = 22,
    Closed = 13,
    Ordered = 15,
    Awake = 16,
    Retired = 17,
    Predicted = 18,
    Unreliable = 68,
    Sensor = 19,
    Stalled = 20,
    Locked = 80,
    Unique = 42,
    Dirty = 23,
    Streaming = 24,
    Culled = 25,
    Corrected = 100,
    Evicted = 26,
    Resident = 108,
    Sleeping = 112,
    Ducked = 29,
    Static = 120,
    Visible = 124
};
inline const char* toString(IslandKind v) {
    switch (v) {
        case IslandKind::Ready: return "Ready";
        case IslandKind::Interpolated: return "Interpolated";
        case IslandKind::Looping: return "Looping";
        case IslandKind::None: return "None";
        case IslandKind::Open: return "Open";
        case IslandKind::Late: return "Late";
        case IslandKind::Draining: return "Draining";
        case IslandKind::Idle: return "Idle";
        case IslandKind::Staged: return "Staged";
        case IslandKind::Acked: return "Acked";
        case IslandKind::Duplicate: return "Duplicate";
        case IslandKind::Authoritative: return "Authoritative";
        case IslandKind::Closed: return "Closed";
        case IslandKind::Ordered: return "Ordered";
        case IslandKind::Awake: return "Awake";
        case IslandKind::Retired: return "Retired";
        case IslandKind::Predicted: return "Predicted";
        case IslandKind::Unreliable: return "Unreliable";
        case IslandKind::Sensor: return "Sensor";
        case IslandKind::Stalled: return "Stalled";
        case IslandKind::Locked: return "Locked";
        case IslandKind::Unique: return "Unique";
        case IslandKind::Dirty: return "Dirty";
        case IslandKind::Streaming: return "Streaming";
        case IslandKind::Culled: return "Culled";
        case IslandKind::Corrected: return "Corrected";
        case IslandKind::Evicted: return "Evicted";
        case IslandKind::Resident: return "Resident";
        case IslandKind::Sleeping: return "Sleeping";
        case IslandKind::Ducked: return "Ducked";
        case IslandKind::Static: return "Static";
        case IslandKind::Visible: return "Visible";
    }
    return "?";
}

inline uint32_t hashNodeMixDense(const void* data, size_t n, uint32_t seed = 0xADF69D2Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6EDB67D7u; k = (k << 13) | (k >> 19); k *= 0xBA5AE0F1u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x89370327u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6EDB67D7u; t = (t << 13) | (t >> 19); t *= 0xBA5AE0F1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class SpanStateSparse : uint16_t {
    Authoritative = 0,
    Draining = 1,
    Static = 4,
    Visible = 6,
    OneShot = 16,
    Trigger = 20,
    Idle = 7,
    Active = 8,
    Muted = 9,
    Stalled = 18,
    Ordered = 10,
    Dirty = 11,
    Clean = 12,
    Ready = 13,
    Streaming = 14,
    Duplicate = 30,
    Open = 17,
    Pending = 34,
    Resolved = 36,
    Acked = 76,
    Ducked = 80,
    Locked = 21,
    Dynamic = 22,
    Retired = 92,
    Closed = 24
};
inline const char* toString(SpanStateSparse v) {
    switch (v) {
        case SpanStateSparse::Authoritative: return "Authoritative";
        case SpanStateSparse::Draining: return "Draining";
        case SpanStateSparse::Static: return "Static";
        case SpanStateSparse::Visible: return "Visible";
        case SpanStateSparse::OneShot: return "OneShot";
        case SpanStateSparse::Trigger: return "Trigger";
        case SpanStateSparse::Idle: return "Idle";
        case SpanStateSparse::Active: return "Active";
        case SpanStateSparse::Muted: return "Muted";
        case SpanStateSparse::Stalled: return "Stalled";
        case SpanStateSparse::Ordered: return "Ordered";
        case SpanStateSparse::Dirty: return "Dirty";
        case SpanStateSparse::Clean: return "Clean";
        case SpanStateSparse::Ready: return "Ready";
        case SpanStateSparse::Streaming: return "Streaming";
        case SpanStateSparse::Duplicate: return "Duplicate";
        case SpanStateSparse::Open: return "Open";
        case SpanStateSparse::Pending: return "Pending";
        case SpanStateSparse::Resolved: return "Resolved";
        case SpanStateSparse::Acked: return "Acked";
        case SpanStateSparse::Ducked: return "Ducked";
        case SpanStateSparse::Locked: return "Locked";
        case SpanStateSparse::Dynamic: return "Dynamic";
        case SpanStateSparse::Retired: return "Retired";
        case SpanStateSparse::Closed: return "Closed";
    }
    return "?";
}

// PixelVecSparse: 3-component vector helpers.
struct PixelVecSparse { float x, y, z; };
inline PixelVecSparse operator+(PixelVecSparse a, PixelVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVecSparse operator-(PixelVecSparse a, PixelVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVecSparse operator*(PixelVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVecSparse a, PixelVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVecSparse cross(PixelVecSparse a, PixelVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVecSparse a) { return std::sqrt(dot(a, a)); }
inline PixelVecSparse normalize(PixelVecSparse a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : PixelVecSparse{0, 0, 0}; }
inline PixelVecSparse lerp(PixelVecSparse a, PixelVecSparse b, float t) { return a + (b - a) * t; }

// LaneSink: ring of formatted log records; oldest overwritten when full.
class LaneSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashEpochMixEx(const void* data, size_t n, uint32_t seed = 0xD0145CC8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9798438Fu; k = (k << 12) | (k >> 20); k *= 0xDFDD89A7u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x7B77E853u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9798438Fu; t = (t << 12) | (t >> 20); t *= 0xDFDD89A7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// HandleVecOrdered: 3-component vector helpers.
struct HandleVecOrdered { float x, y, z; };
inline HandleVecOrdered operator+(HandleVecOrdered a, HandleVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVecOrdered operator-(HandleVecOrdered a, HandleVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVecOrdered operator*(HandleVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVecOrdered a, HandleVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVecOrdered cross(HandleVecOrdered a, HandleVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVecOrdered a) { return std::sqrt(dot(a, a)); }
inline HandleVecOrdered normalize(HandleVecOrdered a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : HandleVecOrdered{0, 0, 0}; }
inline HandleVecOrdered lerp(HandleVecOrdered a, HandleVecOrdered b, float t) { return a + (b - a) * t; }

enum class VoiceModeEx : uint16_t {
    Muted = 0,
    Acked = 1,
    Retired = 2,
    Trigger = 12,
    Interpolated = 4,
    None = 20,
    Pending = 13,
    Late = 7,
    Draining = 8,
    Stalled = 36,
    Locked = 10,
    Closed = 11,
    Looping = 48,
    Culled = 14,
    Queued = 56,
    Static = 15,
    Clean = 16,
    Evicted = 17,
    Idle = 18,
    Ready = 19,
    Active = 21
};
inline const char* toString(VoiceModeEx v) {
    switch (v) {
        case VoiceModeEx::Muted: return "Muted";
        case VoiceModeEx::Acked: return "Acked";
        case VoiceModeEx::Retired: return "Retired";
        case VoiceModeEx::Trigger: return "Trigger";
        case VoiceModeEx::Interpolated: return "Interpolated";
        case VoiceModeEx::None: return "None";
        case VoiceModeEx::Pending: return "Pending";
        case VoiceModeEx::Late: return "Late";
        case VoiceModeEx::Draining: return "Draining";
        case VoiceModeEx::Stalled: return "Stalled";
        case VoiceModeEx::Locked: return "Locked";
        case VoiceModeEx::Closed: return "Closed";
        case VoiceModeEx::Looping: return "Looping";
        case VoiceModeEx::Culled: return "Culled";
        case VoiceModeEx::Queued: return "Queued";
        case VoiceModeEx::Static: return "Static";
        case VoiceModeEx::Clean: return "Clean";
        case VoiceModeEx::Evicted: return "Evicted";
        case VoiceModeEx::Idle: return "Idle";
        case VoiceModeEx::Ready: return "Ready";
        case VoiceModeEx::Active: return "Active";
    }
    return "?";
}

inline uint32_t hashSlotMix(const void* data, size_t n, uint32_t seed = 0x5BF13CD7u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x537E912Fu; k = (k << 15) | (k >> 17); k *= 0x5A286177u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x2718BC07u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x537E912Fu; t = (t << 15) | (t >> 17); t *= 0x5A286177u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BucketVec: 3-component vector helpers.
struct BucketVec { float x, y, z; };
inline BucketVec operator+(BucketVec a, BucketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BucketVec operator-(BucketVec a, BucketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BucketVec operator*(BucketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BucketVec a, BucketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BucketVec cross(BucketVec a, BucketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BucketVec a) { return std::sqrt(dot(a, a)); }
inline BucketVec normalize(BucketVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BucketVec{0, 0, 0}; }
inline BucketVec lerp(BucketVec a, BucketVec b, float t) { return a + (b - a) * t; }

// RegionVecDense: 3-component vector helpers.
struct RegionVecDense { float x, y, z; };
inline RegionVecDense operator+(RegionVecDense a, RegionVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVecDense operator-(RegionVecDense a, RegionVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVecDense operator*(RegionVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVecDense a, RegionVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVecDense cross(RegionVecDense a, RegionVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVecDense a) { return std::sqrt(dot(a, a)); }
inline RegionVecDense normalize(RegionVecDense a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : RegionVecDense{0, 0, 0}; }
inline RegionVecDense lerp(RegionVecDense a, RegionVecDense b, float t) { return a + (b - a) * t; }

// IslandVecShared: 3-component vector helpers.
struct IslandVecShared { float x, y, z; };
inline IslandVecShared operator+(IslandVecShared a, IslandVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVecShared operator-(IslandVecShared a, IslandVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVecShared operator*(IslandVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVecShared a, IslandVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVecShared cross(IslandVecShared a, IslandVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVecShared a) { return std::sqrt(dot(a, a)); }
inline IslandVecShared normalize(IslandVecShared a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : IslandVecShared{0, 0, 0}; }
inline IslandVecShared lerp(IslandVecShared a, IslandVecShared b, float t) { return a + (b - a) * t; }

inline uint32_t hashBucketMix(const void* data, size_t n, uint32_t seed = 0x07121467u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xAB4BB979u; k = (k << 13) | (k >> 19); k *= 0xE3AAD699u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xD1241213u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xAB4BB979u; t = (t << 13) | (t >> 19); t *= 0xE3AAD699u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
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

// VoiceVecDense: 3-component vector helpers.
struct VoiceVecDense { float x, y, z; };
inline VoiceVecDense operator+(VoiceVecDense a, VoiceVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline VoiceVecDense operator-(VoiceVecDense a, VoiceVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline VoiceVecDense operator*(VoiceVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(VoiceVecDense a, VoiceVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline VoiceVecDense cross(VoiceVecDense a, VoiceVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(VoiceVecDense a) { return std::sqrt(dot(a, a)); }
inline VoiceVecDense normalize(VoiceVecDense a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : VoiceVecDense{0, 0, 0}; }
inline VoiceVecDense lerp(VoiceVecDense a, VoiceVecDense b, float t) { return a + (b - a) * t; }

inline uint32_t hashEpochMixLite(const void* data, size_t n, uint32_t seed = 0xA42C5B46u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x181FB337u; k = (k << 17) | (k >> 15); k *= 0xA18C2581u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xD2F35A4Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x181FB337u; t = (t << 17) | (t >> 15); t *= 0xA18C2581u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class ChunkKindFast : uint16_t {
    Streaming = 0,
    Draining = 2,
    Corrected = 3,
    Interpolated = 4,
    Clean = 16,
    Late = 20,
    Staged = 6,
    Resident = 7,
    Acked = 17,
    Sequenced = 18,
    Queued = 21,
    Kinematic = 11,
    Dynamic = 24,
    Static = 13,
    Looping = 14,
    Stalled = 60,
    Predicted = 32,
    Retired = 34,
    None = 19,
    Lost = 22,
    Trigger = 23,
    Awake = 25,
    Culled = 88,
    Evicted = 46,
    Idle = 48,
    Dirty = 100,
    OneShot = 26,
    Reliable = 108,
    Closed = 28,
    Occluded = 29,
    Authoritative = 61
};
inline const char* toString(ChunkKindFast v) {
    switch (v) {
        case ChunkKindFast::Streaming: return "Streaming";
        case ChunkKindFast::Draining: return "Draining";
        case ChunkKindFast::Corrected: return "Corrected";
        case ChunkKindFast::Interpolated: return "Interpolated";
        case ChunkKindFast::Clean: return "Clean";
        case ChunkKindFast::Late: return "Late";
        case ChunkKindFast::Staged: return "Staged";
        case ChunkKindFast::Resident: return "Resident";
        case ChunkKindFast::Acked: return "Acked";
        case ChunkKindFast::Sequenced: return "Sequenced";
        case ChunkKindFast::Queued: return "Queued";
        case ChunkKindFast::Kinematic: return "Kinematic";
        case ChunkKindFast::Dynamic: return "Dynamic";
        case ChunkKindFast::Static: return "Static";
        case ChunkKindFast::Looping: return "Looping";
        case ChunkKindFast::Stalled: return "Stalled";
        case ChunkKindFast::Predicted: return "Predicted";
        case ChunkKindFast::Retired: return "Retired";
        case ChunkKindFast::None: return "None";
        case ChunkKindFast::Lost: return "Lost";
        case ChunkKindFast::Trigger: return "Trigger";
        case ChunkKindFast::Awake: return "Awake";
        case ChunkKindFast::Culled: return "Culled";
        case ChunkKindFast::Evicted: return "Evicted";
        case ChunkKindFast::Idle: return "Idle";
        case ChunkKindFast::Dirty: return "Dirty";
        case ChunkKindFast::OneShot: return "OneShot";
        case ChunkKindFast::Reliable: return "Reliable";
        case ChunkKindFast::Closed: return "Closed";
        case ChunkKindFast::Occluded: return "Occluded";
        case ChunkKindFast::Authoritative: return "Authoritative";
    }
    return "?";
}

inline uint32_t hashVoiceMixDense(const void* data, size_t n, uint32_t seed = 0x8BFDFA93u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7CC0072Fu; k = (k << 11) | (k >> 21); k *= 0x6BC0D1EFu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x37689DDAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7CC0072Fu; t = (t << 11) | (t >> 21); t *= 0x6BC0D1EFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EpochRegistryStable: generation-counted resource handles for frame-graph passes.
struct HandleEpochRegistryStable { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class EpochRegistryStable {
public:
    HandleEpochRegistryStable create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleEpochRegistryStable h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleEpochRegistryStable h) {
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

// ChunkTableEx: reflected CRC table for polynomial 0xD2DC4B5B.
static const uint32_t kChunkTableEx[256] = {
    0x00000000u, 0xE9A85483u, 0x76E83FB1u, 0x9F406B32u, 0xEDD07F62u, 0x04782BE1u,
    0x9B3840D3u, 0x72901450u, 0x7E186873u, 0x97B03CF0u, 0x08F057C2u, 0xE1580341u,
    0x93C81711u, 0x7A604392u, 0xE52028A0u, 0x0C887C23u, 0xFC30D0E6u, 0x15988465u,
    0x8AD8EF57u, 0x6370BBD4u, 0x11E0AF84u, 0xF848FB07u, 0x67089035u, 0x8EA0C4B6u,
    0x8228B895u, 0x6B80EC16u, 0xF4C08724u, 0x1D68D3A7u, 0x6FF8C7F7u, 0x86509374u,
    0x1910F846u, 0xF0B8ACC5u, 0x5DD9377Bu, 0xB47163F8u, 0x2B3108CAu, 0xC2995C49u,
    0xB0094819u, 0x59A11C9Au, 0xC6E177A8u, 0x2F49232Bu, 0x23C15F08u, 0xCA690B8Bu,
    0x552960B9u, 0xBC81343Au, 0xCE11206Au, 0x27B974E9u, 0xB8F91FDBu, 0x51514B58u,
    0xA1E9E79Du, 0x4841B31Eu, 0xD701D82Cu, 0x3EA98CAFu, 0x4C3998FFu, 0xA591CC7Cu,
    0x3AD1A74Eu, 0xD379F3CDu, 0xDFF18FEEu, 0x3659DB6Du, 0xA919B05Fu, 0x40B1E4DCu,
    0x3221F08Cu, 0xDB89A40Fu, 0x44C9CF3Du, 0xAD619BBEu, 0xBBB26EF6u, 0x521A3A75u,
    0xCD5A5147u, 0x24F205C4u, 0x56621194u, 0xBFCA4517u, 0x208A2E25u, 0xC9227AA6u,
    0xC5AA0685u, 0x2C025206u, 0xB3423934u, 0x5AEA6DB7u, 0x287A79E7u, 0xC1D22D64u,
    0x5E924656u, 0xB73A12D5u, 0x4782BE10u, 0xAE2AEA93u, 0x316A81A1u, 0xD8C2D522u,
    0xAA52C172u, 0x43FA95F1u, 0xDCBAFEC3u, 0x3512AA40u, 0x399AD663u, 0xD03282E0u,
    0x4F72E9D2u, 0xA6DABD51u, 0xD44AA901u, 0x3DE2FD82u, 0xA2A296B0u, 0x4B0AC233u,
    0xE66B598Du, 0x0FC30D0Eu, 0x9083663Cu, 0x792B32BFu, 0x0BBB26EFu, 0xE213726Cu,
    0x7D53195Eu, 0x94FB4DDDu, 0x987331FEu, 0x71DB657Du, 0xEE9B0E4Fu, 0x07335ACCu,
    0x75A34E9Cu, 0x9C0B1A1Fu, 0x034B712Du, 0xEAE325AEu, 0x1A5B896Bu, 0xF3F3DDE8u,
    0x6CB3B6DAu, 0x851BE259u, 0xF78BF609u, 0x1E23A28Au, 0x8163C9B8u, 0x68CB9D3Bu,
    0x6443E118u, 0x8DEBB59Bu, 0x12ABDEA9u, 0xFB038A2Au, 0x89939E7Au, 0x603BCAF9u,
    0xFF7BA1CBu, 0x16D3F548u, 0xD2DC4B5Bu, 0x3B741FD8u, 0xA43474EAu, 0x4D9C2069u,
    0x3F0C3439u, 0xD6A460BAu, 0x49E40B88u, 0xA04C5F0Bu, 0xACC42328u, 0x456C77ABu,
    0xDA2C1C99u, 0x3384481Au, 0x41145C4Au, 0xA8BC08C9u, 0x37FC63FBu, 0xDE543778u,
    0x2EEC9BBDu, 0xC744CF3Eu, 0x5804A40Cu, 0xB1ACF08Fu, 0xC33CE4DFu, 0x2A94B05Cu,
    0xB5D4DB6Eu, 0x5C7C8FEDu, 0x50F4F3CEu, 0xB95CA74Du, 0x261CCC7Fu, 0xCFB498FCu,
    0xBD248CACu, 0x548CD82Fu, 0xCBCCB31Du, 0x2264E79Eu, 0x8F057C20u, 0x66AD28A3u,
    0xF9ED4391u, 0x10451712u, 0x62D50342u, 0x8B7D57C1u, 0x143D3CF3u, 0xFD956870u,
    0xF11D1453u, 0x18B540D0u, 0x87F52BE2u, 0x6E5D7F61u, 0x1CCD6B31u, 0xF5653FB2u,
    0x6A255480u, 0x838D0003u, 0x7335ACC6u, 0x9A9DF845u, 0x05DD9377u, 0xEC75C7F4u,
    0x9EE5D3A4u, 0x774D8727u, 0xE80DEC15u, 0x01A5B896u, 0x0D2DC4B5u, 0xE4859036u,
    0x7BC5FB04u, 0x926DAF87u, 0xE0FDBBD7u, 0x0955EF54u, 0x96158466u, 0x7FBDD0E5u,
    0x696E25ADu, 0x80C6712Eu, 0x1F861A1Cu, 0xF62E4E9Fu, 0x84BE5ACFu, 0x6D160E4Cu,
    0xF256657Eu, 0x1BFE31FDu, 0x17764DDEu, 0xFEDE195Du, 0x619E726Fu, 0x883626ECu,
    0xFAA632BCu, 0x130E663Fu, 0x8C4E0D0Du, 0x65E6598Eu, 0x955EF54Bu, 0x7CF6A1C8u,
    0xE3B6CAFAu, 0x0A1E9E79u, 0x788E8A29u, 0x9126DEAAu, 0x0E66B598u, 0xE7CEE11Bu,
    0xEB469D38u, 0x02EEC9BBu, 0x9DAEA289u, 0x7406F60Au, 0x0696E25Au, 0xEF3EB6D9u,
    0x707EDDEBu, 0x99D68968u, 0x34B712D6u, 0xDD1F4655u, 0x425F2D67u, 0xABF779E4u,
    0xD9676DB4u, 0x30CF3937u, 0xAF8F5205u, 0x46270686u, 0x4AAF7AA5u, 0xA3072E26u,
    0x3C474514u, 0xD5EF1197u, 0xA77F05C7u, 0x4ED75144u, 0xD1973A76u, 0x383F6EF5u,
    0xC887C230u, 0x212F96B3u, 0xBE6FFD81u, 0x57C7A902u, 0x2557BD52u, 0xCCFFE9D1u,
    0x53BF82E3u, 0xBA17D660u, 0xB69FAA43u, 0x5F37FEC0u, 0xC07795F2u, 0x29DFC171u,
    0x5B4FD521u, 0xB2E781A2u, 0x2DA7EA90u, 0xC40FBE13u,
};
inline uint32_t crcChunkTableEx(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChunkTableEx[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashVoiceMix(const void* data, size_t n, uint32_t seed = 0xFA3FA6C8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x4FCFA015u; k = (k << 17) | (k >> 15); k *= 0x6556B6C3u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x912F0661u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x4FCFA015u; t = (t << 17) | (t >> 15); t *= 0x6556B6C3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TokenRegistryShared: generation-counted resource handles for frame-graph passes.
struct HandleTokenRegistryShared { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class TokenRegistryShared {
public:
    HandleTokenRegistryShared create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleTokenRegistryShared h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleTokenRegistryShared h) {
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

// TokenVec: 3-component vector helpers.
struct TokenVec { float x, y, z; };
inline TokenVec operator+(TokenVec a, TokenVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TokenVec operator-(TokenVec a, TokenVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TokenVec operator*(TokenVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TokenVec a, TokenVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TokenVec cross(TokenVec a, TokenVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TokenVec a) { return std::sqrt(dot(a, a)); }
inline TokenVec normalize(TokenVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TokenVec{0, 0, 0}; }
inline TokenVec lerp(TokenVec a, TokenVec b, float t) { return a + (b - a) * t; }

enum class EntryMode : uint16_t {
    Reliable = 0,
    Looping = 2,
    Idle = 8,
    Occluded = 3,
    Trigger = 4,
    Retired = 20,
    Predicted = 6,
    Interpolated = 28,
    Dirty = 9,
    Authoritative = 10,
    Closed = 11,
    Muted = 44,
    Lost = 48,
    Locked = 26,
    Sensor = 14,
    Late = 60,
    Open = 32,
    Queued = 68,
    Ready = 18,
    Staged = 76,
    Active = 21,
    Clean = 42,
    Corrected = 88,
    Faded = 23,
    Pending = 24,
    Culled = 50,
    Ordered = 27,
    Evicted = 29,
    Visible = 30,
    Duplicate = 116,
    Awake = 61,
    Kinematic = 31,
    Unreliable = 128
};
inline const char* toString(EntryMode v) {
    switch (v) {
        case EntryMode::Reliable: return "Reliable";
        case EntryMode::Looping: return "Looping";
        case EntryMode::Idle: return "Idle";
        case EntryMode::Occluded: return "Occluded";
        case EntryMode::Trigger: return "Trigger";
        case EntryMode::Retired: return "Retired";
        case EntryMode::Predicted: return "Predicted";
        case EntryMode::Interpolated: return "Interpolated";
        case EntryMode::Dirty: return "Dirty";
        case EntryMode::Authoritative: return "Authoritative";
        case EntryMode::Closed: return "Closed";
        case EntryMode::Muted: return "Muted";
        case EntryMode::Lost: return "Lost";
        case EntryMode::Locked: return "Locked";
        case EntryMode::Sensor: return "Sensor";
        case EntryMode::Late: return "Late";
        case EntryMode::Open: return "Open";
        case EntryMode::Queued: return "Queued";
        case EntryMode::Ready: return "Ready";
        case EntryMode::Staged: return "Staged";
        case EntryMode::Active: return "Active";
        case EntryMode::Clean: return "Clean";
        case EntryMode::Corrected: return "Corrected";
        case EntryMode::Faded: return "Faded";
        case EntryMode::Pending: return "Pending";
        case EntryMode::Culled: return "Culled";
        case EntryMode::Ordered: return "Ordered";
        case EntryMode::Evicted: return "Evicted";
        case EntryMode::Visible: return "Visible";
        case EntryMode::Duplicate: return "Duplicate";
        case EntryMode::Awake: return "Awake";
        case EntryMode::Kinematic: return "Kinematic";
        case EntryMode::Unreliable: return "Unreliable";
    }
    return "?";
}

} // namespace ath::render
