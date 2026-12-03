// include/ath/render/bone_buffer_0539.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <algorithm>
#include <thread>
#include <cstddef>
#include <array>
#include <vector>
#include <utility>
#include <memory>

namespace ath::render {

static constexpr const char* kBuild_0539 = "41.30-beta";

// CursorVec: 3-component vector helpers.
struct CursorVec { float x, y, z; };
inline CursorVec operator+(CursorVec a, CursorVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVec operator-(CursorVec a, CursorVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVec operator*(CursorVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVec a, CursorVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVec cross(CursorVec a, CursorVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVec a) { return std::sqrt(dot(a, a)); }
inline CursorVec normalize(CursorVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : CursorVec{0, 0, 0}; }
inline CursorVec lerp(CursorVec a, CursorVec b, float t) { return a + (b - a) * t; }

// ShardVec: 3-component vector helpers.
struct ShardVec { float x, y, z; };
inline ShardVec operator+(ShardVec a, ShardVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVec operator-(ShardVec a, ShardVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVec operator*(ShardVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVec a, ShardVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVec cross(ShardVec a, ShardVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVec a) { return std::sqrt(dot(a, a)); }
inline ShardVec normalize(ShardVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ShardVec{0, 0, 0}; }
inline ShardVec lerp(ShardVec a, ShardVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashIslandMix(const void* data, size_t n, uint32_t seed = 0xCE9DF53Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x1D075555u; k = (k << 17) | (k >> 15); k *= 0x484F8207u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xAEE11A39u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x1D075555u; t = (t << 17) | (t >> 15); t *= 0x484F8207u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TileRegistry: generation-counted resource handles for frame-graph passes.
struct HandleTileRegistry { uint32_t index : 24; uint32_t gen : 12; };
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

// GlyphVecDense: 3-component vector helpers.
struct GlyphVecDense { float x, y, z; };
inline GlyphVecDense operator+(GlyphVecDense a, GlyphVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline GlyphVecDense operator-(GlyphVecDense a, GlyphVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline GlyphVecDense operator*(GlyphVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(GlyphVecDense a, GlyphVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline GlyphVecDense cross(GlyphVecDense a, GlyphVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(GlyphVecDense a) { return std::sqrt(dot(a, a)); }
inline GlyphVecDense normalize(GlyphVecDense a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : GlyphVecDense{0, 0, 0}; }
inline GlyphVecDense lerp(GlyphVecDense a, GlyphVecDense b, float t) { return a + (b - a) * t; }

inline uint32_t hashRegionMixOrdered(const void* data, size_t n, uint32_t seed = 0x18F33908u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x479E54A9u; k = (k << 17) | (k >> 15); k *= 0x14DC9BD1u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xB6E04001u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x479E54A9u; t = (t << 17) | (t >> 15); t *= 0x14DC9BD1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class TicketModeLinear : uint16_t {
    Faded = 0,
    Sequenced = 4,
    Authoritative = 2,
    Unreliable = 3,
    Occluded = 5,
    Ordered = 20,
    Closed = 6,
    Draining = 7,
    Visible = 8,
    Awake = 9,
    Predicted = 10,
    Kinematic = 44,
    Looping = 12,
    Open = 26,
    Pending = 28,
    Sleeping = 15,
    Dynamic = 64
};
inline const char* toString(TicketModeLinear v) {
    switch (v) {
        case TicketModeLinear::Faded: return "Faded";
        case TicketModeLinear::Sequenced: return "Sequenced";
        case TicketModeLinear::Authoritative: return "Authoritative";
        case TicketModeLinear::Unreliable: return "Unreliable";
        case TicketModeLinear::Occluded: return "Occluded";
        case TicketModeLinear::Ordered: return "Ordered";
        case TicketModeLinear::Closed: return "Closed";
        case TicketModeLinear::Draining: return "Draining";
        case TicketModeLinear::Visible: return "Visible";
        case TicketModeLinear::Awake: return "Awake";
        case TicketModeLinear::Predicted: return "Predicted";
        case TicketModeLinear::Kinematic: return "Kinematic";
        case TicketModeLinear::Looping: return "Looping";
        case TicketModeLinear::Open: return "Open";
        case TicketModeLinear::Pending: return "Pending";
        case TicketModeLinear::Sleeping: return "Sleeping";
        case TicketModeLinear::Dynamic: return "Dynamic";
    }
    return "?";
}

// ChannelRegistry: generation-counted resource handles for frame-graph passes.
struct HandleChannelRegistry { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class ChannelRegistry {
public:
    HandleChannelRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleChannelRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleChannelRegistry h) {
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

// FenceVecShared: 3-component vector helpers.
struct FenceVecShared { float x, y, z; };
inline FenceVecShared operator+(FenceVecShared a, FenceVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FenceVecShared operator-(FenceVecShared a, FenceVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FenceVecShared operator*(FenceVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FenceVecShared a, FenceVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FenceVecShared cross(FenceVecShared a, FenceVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FenceVecShared a) { return std::sqrt(dot(a, a)); }
inline FenceVecShared normalize(FenceVecShared a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : FenceVecShared{0, 0, 0}; }
inline FenceVecShared lerp(FenceVecShared a, FenceVecShared b, float t) { return a + (b - a) * t; }

enum class ChunkState : uint16_t {
    Shared = 0,
    Open = 1,
    Closed = 8,
    Sequenced = 3,
    Sensor = 9,
    Reliable = 20,
    Muted = 6,
    Evicted = 28,
    Looping = 10,
    Idle = 11,
    Culled = 21,
    Awake = 12,
    Sleeping = 13,
    Ducked = 14,
    Streaming = 15,
    Staged = 60,
    Ordered = 16,
    Static = 17,
    Dirty = 18,
    Predicted = 76,
    Trigger = 40,
    None = 22,
    Kinematic = 23,
    Faded = 92,
    Resident = 48,
    Interpolated = 100,
    Queued = 52,
    Corrected = 27
};
inline const char* toString(ChunkState v) {
    switch (v) {
        case ChunkState::Shared: return "Shared";
        case ChunkState::Open: return "Open";
        case ChunkState::Closed: return "Closed";
        case ChunkState::Sequenced: return "Sequenced";
        case ChunkState::Sensor: return "Sensor";
        case ChunkState::Reliable: return "Reliable";
        case ChunkState::Muted: return "Muted";
        case ChunkState::Evicted: return "Evicted";
        case ChunkState::Looping: return "Looping";
        case ChunkState::Idle: return "Idle";
        case ChunkState::Culled: return "Culled";
        case ChunkState::Awake: return "Awake";
        case ChunkState::Sleeping: return "Sleeping";
        case ChunkState::Ducked: return "Ducked";
        case ChunkState::Streaming: return "Streaming";
        case ChunkState::Staged: return "Staged";
        case ChunkState::Ordered: return "Ordered";
        case ChunkState::Static: return "Static";
        case ChunkState::Dirty: return "Dirty";
        case ChunkState::Predicted: return "Predicted";
        case ChunkState::Trigger: return "Trigger";
        case ChunkState::None: return "None";
        case ChunkState::Kinematic: return "Kinematic";
        case ChunkState::Faded: return "Faded";
        case ChunkState::Resident: return "Resident";
        case ChunkState::Interpolated: return "Interpolated";
        case ChunkState::Queued: return "Queued";
        case ChunkState::Corrected: return "Corrected";
    }
    return "?";
}

inline uint32_t hashGlyphMixMt(const void* data, size_t n, uint32_t seed = 0x7F157D38u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x261C5C7Fu; k = (k << 17) | (k >> 15); k *= 0x32EC3609u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x5C369719u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x261C5C7Fu; t = (t << 17) | (t >> 15); t *= 0x32EC3609u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LayerVecPacked: 3-component vector helpers.
struct LayerVecPacked { float x, y, z; };
inline LayerVecPacked operator+(LayerVecPacked a, LayerVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVecPacked operator-(LayerVecPacked a, LayerVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVecPacked operator*(LayerVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVecPacked a, LayerVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVecPacked cross(LayerVecPacked a, LayerVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVecPacked a) { return std::sqrt(dot(a, a)); }
inline LayerVecPacked normalize(LayerVecPacked a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : LayerVecPacked{0, 0, 0}; }
inline LayerVecPacked lerp(LayerVecPacked a, LayerVecPacked b, float t) { return a + (b - a) * t; }

inline uint32_t hashChannelMixLite(const void* data, size_t n, uint32_t seed = 0x52942957u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9D3A8FAFu; k = (k << 14) | (k >> 18); k *= 0x4743207Fu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x7532DBB2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9D3A8FAFu; t = (t << 14) | (t >> 18); t *= 0x4743207Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashEpochMix(const void* data, size_t n, uint32_t seed = 0x0BEA3DFEu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9A2B6545u; k = (k << 13) | (k >> 19); k *= 0xC80E7941u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xB93CA284u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9A2B6545u; t = (t << 13) | (t >> 19); t *= 0xC80E7941u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashHandleMix(const void* data, size_t n, uint32_t seed = 0xC635954Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x4B7F6F89u; k = (k << 11) | (k >> 21); k *= 0x70CEFE61u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x77B35B4Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x4B7F6F89u; t = (t << 11) | (t >> 21); t *= 0x70CEFE61u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashPixelMix(const void* data, size_t n, uint32_t seed = 0x34CB643Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x721C44E1u; k = (k << 16) | (k >> 16); k *= 0xE902A8ABu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x31DA4A0Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x721C44E1u; t = (t << 16) | (t >> 16); t *= 0xE902A8ABu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LaneVecFast: 3-component vector helpers.
struct LaneVecFast { float x, y, z; };
inline LaneVecFast operator+(LaneVecFast a, LaneVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVecFast operator-(LaneVecFast a, LaneVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVecFast operator*(LaneVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVecFast a, LaneVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVecFast cross(LaneVecFast a, LaneVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVecFast a) { return std::sqrt(dot(a, a)); }
inline LaneVecFast normalize(LaneVecFast a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : LaneVecFast{0, 0, 0}; }
inline LaneVecFast lerp(LaneVecFast a, LaneVecFast b, float t) { return a + (b - a) * t; }

enum class BoneKind : uint16_t {
    Active = 0,
    Sequenced = 2,
    Interpolated = 8,
    Locked = 3,
    Dirty = 4,
    Sleeping = 5,
    Duplicate = 12,
    Culled = 7,
    Dynamic = 32,
    Occluded = 9,
    Corrected = 40,
    Resolved = 11,
    Looping = 24,
    Faded = 52,
    Idle = 28,
    Unique = 30,
    Pending = 33,
    Predicted = 34,
    Unreliable = 36,
    OneShot = 38,
    Closed = 20,
    Ducked = 21,
    Visible = 22,
    Ready = 23,
    Lost = 48,
    Queued = 25
};
inline const char* toString(BoneKind v) {
    switch (v) {
        case BoneKind::Active: return "Active";
        case BoneKind::Sequenced: return "Sequenced";
        case BoneKind::Interpolated: return "Interpolated";
        case BoneKind::Locked: return "Locked";
        case BoneKind::Dirty: return "Dirty";
        case BoneKind::Sleeping: return "Sleeping";
        case BoneKind::Duplicate: return "Duplicate";
        case BoneKind::Culled: return "Culled";
        case BoneKind::Dynamic: return "Dynamic";
        case BoneKind::Occluded: return "Occluded";
        case BoneKind::Corrected: return "Corrected";
        case BoneKind::Resolved: return "Resolved";
        case BoneKind::Looping: return "Looping";
        case BoneKind::Faded: return "Faded";
        case BoneKind::Idle: return "Idle";
        case BoneKind::Unique: return "Unique";
        case BoneKind::Pending: return "Pending";
        case BoneKind::Predicted: return "Predicted";
        case BoneKind::Unreliable: return "Unreliable";
        case BoneKind::OneShot: return "OneShot";
        case BoneKind::Closed: return "Closed";
        case BoneKind::Ducked: return "Ducked";
        case BoneKind::Visible: return "Visible";
        case BoneKind::Ready: return "Ready";
        case BoneKind::Lost: return "Lost";
        case BoneKind::Queued: return "Queued";
    }
    return "?";
}

// FrameRegistryLocal: generation-counted resource handles for frame-graph passes.
struct HandleFrameRegistryLocal { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class FrameRegistryLocal {
public:
    HandleFrameRegistryLocal create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleFrameRegistryLocal h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleFrameRegistryLocal h) {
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

// GlyphRegistry: generation-counted resource handles for frame-graph passes.
struct HandleGlyphRegistry { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class GlyphRegistry {
public:
    HandleGlyphRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleGlyphRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleGlyphRegistry h) {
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

enum class ShardStatePacked : uint16_t {
    Dirty = 0,
    None = 1,
    Reliable = 8,
    Dynamic = 3,
    Corrected = 16,
    Predicted = 20,
    Visible = 24,
    Acked = 7,
    Queued = 17,
    Shared = 9,
    Looping = 10,
    Resident = 44,
    Staged = 12,
    Retired = 13,
    Closed = 56,
    Resolved = 15,
    Muted = 32,
    Unique = 18,
    Occluded = 72
};
inline const char* toString(ShardStatePacked v) {
    switch (v) {
        case ShardStatePacked::Dirty: return "Dirty";
        case ShardStatePacked::None: return "None";
        case ShardStatePacked::Reliable: return "Reliable";
        case ShardStatePacked::Dynamic: return "Dynamic";
        case ShardStatePacked::Corrected: return "Corrected";
        case ShardStatePacked::Predicted: return "Predicted";
        case ShardStatePacked::Visible: return "Visible";
        case ShardStatePacked::Acked: return "Acked";
        case ShardStatePacked::Queued: return "Queued";
        case ShardStatePacked::Shared: return "Shared";
        case ShardStatePacked::Looping: return "Looping";
        case ShardStatePacked::Resident: return "Resident";
        case ShardStatePacked::Staged: return "Staged";
        case ShardStatePacked::Retired: return "Retired";
        case ShardStatePacked::Closed: return "Closed";
        case ShardStatePacked::Resolved: return "Resolved";
        case ShardStatePacked::Muted: return "Muted";
        case ShardStatePacked::Unique: return "Unique";
        case ShardStatePacked::Occluded: return "Occluded";
    }
    return "?";
}

inline uint32_t hashPacketMixShared(const void* data, size_t n, uint32_t seed = 0x5FA7EEA6u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8CA57023u; k = (k << 14) | (k >> 18); k *= 0x76E7739Bu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x4ABADE38u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8CA57023u; t = (t << 14) | (t >> 18); t *= 0x76E7739Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashVoiceMixStable(const void* data, size_t n, uint32_t seed = 0x51EDF486u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDDA1577Fu; k = (k << 14) | (k >> 18); k *= 0x7C1139AFu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xF14390E0u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDDA1577Fu; t = (t << 14) | (t >> 18); t *= 0x7C1139AFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class ContactKindShared : uint16_t {
    Retired = 0,
    Culled = 2,
    Resident = 3,
    Dirty = 4,
    Open = 5,
    Staged = 10,
    Evicted = 12,
    Dynamic = 28,
    Visible = 16,
    Unique = 9,
    Reliable = 40,
    Late = 22,
    Clean = 24,
    Ready = 13,
    Looping = 14,
    Active = 15,
    None = 64,
    Streaming = 17,
    Ordered = 72,
    Sensor = 19,
    Faded = 20,
    Kinematic = 21,
    Static = 44,
    Stalled = 23,
    Occluded = 96,
    OneShot = 100,
    Idle = 104,
    Sleeping = 27,
    Authoritative = 29,
    Acked = 116,
    Interpolated = 30,
    Resolved = 62,
    Queued = 128,
    Unreliable = 33,
    Duplicate = 34
};
inline const char* toString(ContactKindShared v) {
    switch (v) {
        case ContactKindShared::Retired: return "Retired";
        case ContactKindShared::Culled: return "Culled";
        case ContactKindShared::Resident: return "Resident";
        case ContactKindShared::Dirty: return "Dirty";
        case ContactKindShared::Open: return "Open";
        case ContactKindShared::Staged: return "Staged";
        case ContactKindShared::Evicted: return "Evicted";
        case ContactKindShared::Dynamic: return "Dynamic";
        case ContactKindShared::Visible: return "Visible";
        case ContactKindShared::Unique: return "Unique";
        case ContactKindShared::Reliable: return "Reliable";
        case ContactKindShared::Late: return "Late";
        case ContactKindShared::Clean: return "Clean";
        case ContactKindShared::Ready: return "Ready";
        case ContactKindShared::Looping: return "Looping";
        case ContactKindShared::Active: return "Active";
        case ContactKindShared::None: return "None";
        case ContactKindShared::Streaming: return "Streaming";
        case ContactKindShared::Ordered: return "Ordered";
        case ContactKindShared::Sensor: return "Sensor";
        case ContactKindShared::Faded: return "Faded";
        case ContactKindShared::Kinematic: return "Kinematic";
        case ContactKindShared::Static: return "Static";
        case ContactKindShared::Stalled: return "Stalled";
        case ContactKindShared::Occluded: return "Occluded";
        case ContactKindShared::OneShot: return "OneShot";
        case ContactKindShared::Idle: return "Idle";
        case ContactKindShared::Sleeping: return "Sleeping";
        case ContactKindShared::Authoritative: return "Authoritative";
        case ContactKindShared::Acked: return "Acked";
        case ContactKindShared::Interpolated: return "Interpolated";
        case ContactKindShared::Resolved: return "Resolved";
        case ContactKindShared::Queued: return "Queued";
        case ContactKindShared::Unreliable: return "Unreliable";
        case ContactKindShared::Duplicate: return "Duplicate";
    }
    return "?";
}

} // namespace ath::render
