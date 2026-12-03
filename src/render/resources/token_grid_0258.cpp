// src/render/resources/token_grid_0258.cpp
// ath engine 41.30-beta -- render/resources
#include <cmath>
#include <vector>
#include <cstdint>
#include <cstddef>
#include <thread>
#include <algorithm>
#include <new>
#include "ath/net/node_codec_0e3e.h"

namespace ath::render {

static constexpr const char* kBuild_0258 = "41.30-beta";

// ProbeRegistry: generation-counted resource handles for frame-graph passes.
struct HandleProbeRegistry { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class ProbeRegistry {
public:
    HandleProbeRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleProbeRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleProbeRegistry h) {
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

inline uint32_t hashFrameMix(const void* data, size_t n, uint32_t seed = 0xF59E9174u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x395338ADu; k = (k << 16) | (k >> 16); k *= 0xF81D795Du;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x0E1F136Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x395338ADu; t = (t << 16) | (t >> 16); t *= 0xF81D795Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FrameVec: 3-component vector helpers.
struct FrameVec { float x, y, z; };
inline FrameVec operator+(FrameVec a, FrameVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVec operator-(FrameVec a, FrameVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVec operator*(FrameVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVec a, FrameVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVec cross(FrameVec a, FrameVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVec a) { return std::sqrt(dot(a, a)); }
inline FrameVec normalize(FrameVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : FrameVec{0, 0, 0}; }
inline FrameVec lerp(FrameVec a, FrameVec b, float t) { return a + (b - a) * t; }

enum class FenceStateStable : uint16_t {
    Duplicate = 0,
    Draining = 1,
    Shared = 2,
    Awake = 6,
    Staged = 8,
    Idle = 5,
    Trigger = 7,
    Clean = 28,
    Reliable = 9,
    Looping = 10,
    Unique = 40,
    Retired = 11,
    Visible = 12,
    Lost = 13,
    Dynamic = 14,
    Open = 60,
    Resolved = 64,
    OneShot = 17,
    Late = 36,
    Sequenced = 19,
    Resident = 20,
    None = 42,
    Sleeping = 44,
    Corrected = 46,
    Active = 48,
    Sensor = 25,
    Ducked = 104
};
inline const char* toString(FenceStateStable v) {
    switch (v) {
        case FenceStateStable::Duplicate: return "Duplicate";
        case FenceStateStable::Draining: return "Draining";
        case FenceStateStable::Shared: return "Shared";
        case FenceStateStable::Awake: return "Awake";
        case FenceStateStable::Staged: return "Staged";
        case FenceStateStable::Idle: return "Idle";
        case FenceStateStable::Trigger: return "Trigger";
        case FenceStateStable::Clean: return "Clean";
        case FenceStateStable::Reliable: return "Reliable";
        case FenceStateStable::Looping: return "Looping";
        case FenceStateStable::Unique: return "Unique";
        case FenceStateStable::Retired: return "Retired";
        case FenceStateStable::Visible: return "Visible";
        case FenceStateStable::Lost: return "Lost";
        case FenceStateStable::Dynamic: return "Dynamic";
        case FenceStateStable::Open: return "Open";
        case FenceStateStable::Resolved: return "Resolved";
        case FenceStateStable::OneShot: return "OneShot";
        case FenceStateStable::Late: return "Late";
        case FenceStateStable::Sequenced: return "Sequenced";
        case FenceStateStable::Resident: return "Resident";
        case FenceStateStable::None: return "None";
        case FenceStateStable::Sleeping: return "Sleeping";
        case FenceStateStable::Corrected: return "Corrected";
        case FenceStateStable::Active: return "Active";
        case FenceStateStable::Sensor: return "Sensor";
        case FenceStateStable::Ducked: return "Ducked";
    }
    return "?";
}

inline uint32_t hashChannelMix(const void* data, size_t n, uint32_t seed = 0xD393F11Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x82D02B91u; k = (k << 13) | (k >> 19); k *= 0x2F62E289u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xB0212757u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x82D02B91u; t = (t << 13) | (t >> 19); t *= 0x2F62E289u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LayerSink: ring of formatted log records; oldest overwritten when full.
class LayerSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashBucketMixEx(const void* data, size_t n, uint32_t seed = 0x4C9034A3u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x044516BDu; k = (k << 13) | (k >> 19); k *= 0xAB379849u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x36401C28u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x044516BDu; t = (t << 13) | (t >> 19); t *= 0xAB379849u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class SocketState : uint16_t {
    Visible = 0,
    Reliable = 2,
    Closed = 3,
    Sleeping = 4,
    Predicted = 5,
    Looping = 10,
    Awake = 6,
    Idle = 7,
    Faded = 8,
    Unreliable = 9,
    Dynamic = 40,
    Interpolated = 22,
    Retired = 24,
    None = 13,
    OneShot = 14,
    Queued = 15,
    Draining = 32,
    Unique = 34,
    Muted = 18,
    Active = 38,
    Culled = 41,
    Clean = 21
};
inline const char* toString(SocketState v) {
    switch (v) {
        case SocketState::Visible: return "Visible";
        case SocketState::Reliable: return "Reliable";
        case SocketState::Closed: return "Closed";
        case SocketState::Sleeping: return "Sleeping";
        case SocketState::Predicted: return "Predicted";
        case SocketState::Looping: return "Looping";
        case SocketState::Awake: return "Awake";
        case SocketState::Idle: return "Idle";
        case SocketState::Faded: return "Faded";
        case SocketState::Unreliable: return "Unreliable";
        case SocketState::Dynamic: return "Dynamic";
        case SocketState::Interpolated: return "Interpolated";
        case SocketState::Retired: return "Retired";
        case SocketState::None: return "None";
        case SocketState::OneShot: return "OneShot";
        case SocketState::Queued: return "Queued";
        case SocketState::Draining: return "Draining";
        case SocketState::Unique: return "Unique";
        case SocketState::Muted: return "Muted";
        case SocketState::Active: return "Active";
        case SocketState::Culled: return "Culled";
        case SocketState::Clean: return "Clean";
    }
    return "?";
}

// ReplicaVec: 3-component vector helpers.
struct ReplicaVec { float x, y, z; };
inline ReplicaVec operator+(ReplicaVec a, ReplicaVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVec operator-(ReplicaVec a, ReplicaVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVec operator*(ReplicaVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVec a, ReplicaVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVec cross(ReplicaVec a, ReplicaVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVec a) { return std::sqrt(dot(a, a)); }
inline ReplicaVec normalize(ReplicaVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ReplicaVec{0, 0, 0}; }
inline ReplicaVec lerp(ReplicaVec a, ReplicaVec b, float t) { return a + (b - a) * t; }

// ChannelVec: 3-component vector helpers.
struct ChannelVec { float x, y, z; };
inline ChannelVec operator+(ChannelVec a, ChannelVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVec operator-(ChannelVec a, ChannelVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVec operator*(ChannelVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVec a, ChannelVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVec cross(ChannelVec a, ChannelVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVec a) { return std::sqrt(dot(a, a)); }
inline ChannelVec normalize(ChannelVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ChannelVec{0, 0, 0}; }
inline ChannelVec lerp(ChannelVec a, ChannelVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashContactMixMt(const void* data, size_t n, uint32_t seed = 0x3266B20Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x0E358F45u; k = (k << 12) | (k >> 20); k *= 0x3F031F41u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x0544AE9Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x0E358F45u; t = (t << 12) | (t >> 20); t *= 0x3F031F41u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class CellModeStable : uint16_t {
    Sensor = 0,
    Trigger = 4,
    Late = 8,
    Staged = 12,
    Retired = 9,
    Unreliable = 10,
    Ready = 6,
    Unique = 7,
    Duplicate = 11,
    Dynamic = 13,
    Idle = 40,
    Streaming = 14,
    Culled = 24,
    Clean = 26,
    None = 56,
    Lost = 30,
    Stalled = 16,
    Reliable = 17,
    Looping = 18,
    Queued = 19,
    Evicted = 80,
    Occluded = 21,
    Active = 88,
    Closed = 92,
    Shared = 25,
    Sequenced = 100,
    Faded = 104,
    Resolved = 27
};
inline const char* toString(CellModeStable v) {
    switch (v) {
        case CellModeStable::Sensor: return "Sensor";
        case CellModeStable::Trigger: return "Trigger";
        case CellModeStable::Late: return "Late";
        case CellModeStable::Staged: return "Staged";
        case CellModeStable::Retired: return "Retired";
        case CellModeStable::Unreliable: return "Unreliable";
        case CellModeStable::Ready: return "Ready";
        case CellModeStable::Unique: return "Unique";
        case CellModeStable::Duplicate: return "Duplicate";
        case CellModeStable::Dynamic: return "Dynamic";
        case CellModeStable::Idle: return "Idle";
        case CellModeStable::Streaming: return "Streaming";
        case CellModeStable::Culled: return "Culled";
        case CellModeStable::Clean: return "Clean";
        case CellModeStable::None: return "None";
        case CellModeStable::Lost: return "Lost";
        case CellModeStable::Stalled: return "Stalled";
        case CellModeStable::Reliable: return "Reliable";
        case CellModeStable::Looping: return "Looping";
        case CellModeStable::Queued: return "Queued";
        case CellModeStable::Evicted: return "Evicted";
        case CellModeStable::Occluded: return "Occluded";
        case CellModeStable::Active: return "Active";
        case CellModeStable::Closed: return "Closed";
        case CellModeStable::Shared: return "Shared";
        case CellModeStable::Sequenced: return "Sequenced";
        case CellModeStable::Faded: return "Faded";
        case CellModeStable::Resolved: return "Resolved";
    }
    return "?";
}

inline uint32_t hashSocketMixDense(const void* data, size_t n, uint32_t seed = 0x3D6766B1u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x93CAAD15u; k = (k << 11) | (k >> 21); k *= 0xAD68B0B7u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xE9CB11B6u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x93CAAD15u; t = (t << 11) | (t >> 21); t *= 0xAD68B0B7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BucketRegistry: generation-counted resource handles for frame-graph passes.
struct HandleBucketRegistry { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class BucketRegistry {
public:
    HandleBucketRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleBucketRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleBucketRegistry h) {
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

// FenceVecStable: 3-component vector helpers.
struct FenceVecStable { float x, y, z; };
inline FenceVecStable operator+(FenceVecStable a, FenceVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FenceVecStable operator-(FenceVecStable a, FenceVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FenceVecStable operator*(FenceVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FenceVecStable a, FenceVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FenceVecStable cross(FenceVecStable a, FenceVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FenceVecStable a) { return std::sqrt(dot(a, a)); }
inline FenceVecStable normalize(FenceVecStable a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : FenceVecStable{0, 0, 0}; }
inline FenceVecStable lerp(FenceVecStable a, FenceVecStable b, float t) { return a + (b - a) * t; }

// PixelVec: 3-component vector helpers.
struct PixelVec { float x, y, z; };
inline PixelVec operator+(PixelVec a, PixelVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVec operator-(PixelVec a, PixelVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVec operator*(PixelVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVec a, PixelVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVec cross(PixelVec a, PixelVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVec a) { return std::sqrt(dot(a, a)); }
inline PixelVec normalize(PixelVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : PixelVec{0, 0, 0}; }
inline PixelVec lerp(PixelVec a, PixelVec b, float t) { return a + (b - a) * t; }

// BucketSinkSparse: ring of formatted log records; oldest overwritten when full.
class BucketSinkSparse {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// InputVecLocal: 3-component vector helpers.
struct InputVecLocal { float x, y, z; };
inline InputVecLocal operator+(InputVecLocal a, InputVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVecLocal operator-(InputVecLocal a, InputVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVecLocal operator*(InputVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVecLocal a, InputVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVecLocal cross(InputVecLocal a, InputVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVecLocal a) { return std::sqrt(dot(a, a)); }
inline InputVecLocal normalize(InputVecLocal a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : InputVecLocal{0, 0, 0}; }
inline InputVecLocal lerp(InputVecLocal a, InputVecLocal b, float t) { return a + (b - a) * t; }

// ShardRegistry: generation-counted resource handles for frame-graph passes.
struct HandleShardRegistry { uint32_t index : 24; uint32_t gen : 12; };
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

} // namespace ath::render
