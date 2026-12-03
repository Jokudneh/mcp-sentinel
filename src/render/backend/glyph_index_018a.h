// src/render/backend/glyph_index_018a.h
// ath engine 41.30-beta -- render/backend
#pragma once
#include <mutex>
#include <cmath>
#include <memory>
#include <vector>
#include <algorithm>

namespace ath::render {

static constexpr const char* kBuild_018a = "41.30-beta";

enum class InputStateStable : uint16_t {
    Staged = 0,
    Reliable = 1,
    Trigger = 4,
    Sequenced = 12,
    Acked = 5,
    Evicted = 10,
    Occluded = 13,
    Active = 7,
    Kinematic = 8,
    Looping = 9,
    Clean = 11,
    Interpolated = 14,
    Idle = 24,
    Duplicate = 15,
    Sensor = 16,
    Draining = 17,
    Sleeping = 18,
    Unique = 68,
    Dirty = 72,
    Stalled = 76,
    Queued = 40,
    Resident = 21,
    Visible = 88,
    Culled = 92,
    Ready = 96,
    Locked = 50,
    Closed = 52,
    Authoritative = 54,
    Ducked = 28,
    Open = 29,
    Late = 60,
    OneShot = 62,
    None = 32,
    Resolved = 33,
    Unreliable = 136,
    Static = 140,
    Corrected = 144,
    Faded = 74,
    Shared = 152,
    Dynamic = 39
};
inline const char* toString(InputStateStable v) {
    switch (v) {
        case InputStateStable::Staged: return "Staged";
        case InputStateStable::Reliable: return "Reliable";
        case InputStateStable::Trigger: return "Trigger";
        case InputStateStable::Sequenced: return "Sequenced";
        case InputStateStable::Acked: return "Acked";
        case InputStateStable::Evicted: return "Evicted";
        case InputStateStable::Occluded: return "Occluded";
        case InputStateStable::Active: return "Active";
        case InputStateStable::Kinematic: return "Kinematic";
        case InputStateStable::Looping: return "Looping";
        case InputStateStable::Clean: return "Clean";
        case InputStateStable::Interpolated: return "Interpolated";
        case InputStateStable::Idle: return "Idle";
        case InputStateStable::Duplicate: return "Duplicate";
        case InputStateStable::Sensor: return "Sensor";
        case InputStateStable::Draining: return "Draining";
        case InputStateStable::Sleeping: return "Sleeping";
        case InputStateStable::Unique: return "Unique";
        case InputStateStable::Dirty: return "Dirty";
        case InputStateStable::Stalled: return "Stalled";
        case InputStateStable::Queued: return "Queued";
        case InputStateStable::Resident: return "Resident";
        case InputStateStable::Visible: return "Visible";
        case InputStateStable::Culled: return "Culled";
        case InputStateStable::Ready: return "Ready";
        case InputStateStable::Locked: return "Locked";
        case InputStateStable::Closed: return "Closed";
        case InputStateStable::Authoritative: return "Authoritative";
        case InputStateStable::Ducked: return "Ducked";
        case InputStateStable::Open: return "Open";
        case InputStateStable::Late: return "Late";
        case InputStateStable::OneShot: return "OneShot";
        case InputStateStable::None: return "None";
        case InputStateStable::Resolved: return "Resolved";
        case InputStateStable::Unreliable: return "Unreliable";
        case InputStateStable::Static: return "Static";
        case InputStateStable::Corrected: return "Corrected";
        case InputStateStable::Faded: return "Faded";
        case InputStateStable::Shared: return "Shared";
        case InputStateStable::Dynamic: return "Dynamic";
    }
    return "?";
}

// SocketRegistry: generation-counted resource handles for frame-graph passes.
struct HandleSocketRegistry { uint32_t index : 24; uint32_t gen : 12; };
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

enum class EntryKind : uint16_t {
    Open = 0,
    Kinematic = 1,
    Dirty = 2,
    Resolved = 6,
    Static = 4,
    Muted = 20,
    Sensor = 7,
    Visible = 14,
    Trigger = 8,
    Queued = 9,
    Pending = 21,
    Unreliable = 22,
    OneShot = 24,
    Lost = 13,
    Shared = 15,
    Reliable = 16,
    Acked = 64,
    None = 17
};
inline const char* toString(EntryKind v) {
    switch (v) {
        case EntryKind::Open: return "Open";
        case EntryKind::Kinematic: return "Kinematic";
        case EntryKind::Dirty: return "Dirty";
        case EntryKind::Resolved: return "Resolved";
        case EntryKind::Static: return "Static";
        case EntryKind::Muted: return "Muted";
        case EntryKind::Sensor: return "Sensor";
        case EntryKind::Visible: return "Visible";
        case EntryKind::Trigger: return "Trigger";
        case EntryKind::Queued: return "Queued";
        case EntryKind::Pending: return "Pending";
        case EntryKind::Unreliable: return "Unreliable";
        case EntryKind::OneShot: return "OneShot";
        case EntryKind::Lost: return "Lost";
        case EntryKind::Shared: return "Shared";
        case EntryKind::Reliable: return "Reliable";
        case EntryKind::Acked: return "Acked";
        case EntryKind::None: return "None";
    }
    return "?";
}

// SpanVecPacked: 3-component vector helpers.
struct SpanVecPacked { float x, y, z; };
inline SpanVecPacked operator+(SpanVecPacked a, SpanVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SpanVecPacked operator-(SpanVecPacked a, SpanVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SpanVecPacked operator*(SpanVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SpanVecPacked a, SpanVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SpanVecPacked cross(SpanVecPacked a, SpanVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SpanVecPacked a) { return std::sqrt(dot(a, a)); }
inline SpanVecPacked normalize(SpanVecPacked a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : SpanVecPacked{0, 0, 0}; }
inline SpanVecPacked lerp(SpanVecPacked a, SpanVecPacked b, float t) { return a + (b - a) * t; }

enum class ShardModeEx : uint16_t {
    Predicted = 0,
    Faded = 2,
    Awake = 8,
    Idle = 3,
    Unique = 9,
    Acked = 5,
    Ordered = 6,
    Sensor = 7,
    Clean = 10,
    Draining = 18,
    Looping = 20,
    OneShot = 11,
    Closed = 12,
    Culled = 26,
    Shared = 14,
    Streaming = 60,
    Open = 32
};
inline const char* toString(ShardModeEx v) {
    switch (v) {
        case ShardModeEx::Predicted: return "Predicted";
        case ShardModeEx::Faded: return "Faded";
        case ShardModeEx::Awake: return "Awake";
        case ShardModeEx::Idle: return "Idle";
        case ShardModeEx::Unique: return "Unique";
        case ShardModeEx::Acked: return "Acked";
        case ShardModeEx::Ordered: return "Ordered";
        case ShardModeEx::Sensor: return "Sensor";
        case ShardModeEx::Clean: return "Clean";
        case ShardModeEx::Draining: return "Draining";
        case ShardModeEx::Looping: return "Looping";
        case ShardModeEx::OneShot: return "OneShot";
        case ShardModeEx::Closed: return "Closed";
        case ShardModeEx::Culled: return "Culled";
        case ShardModeEx::Shared: return "Shared";
        case ShardModeEx::Streaming: return "Streaming";
        case ShardModeEx::Open: return "Open";
    }
    return "?";
}

enum class ShardModeDense : uint16_t {
    Predicted = 0,
    Sleeping = 2,
    Dirty = 4,
    Occluded = 12,
    Duplicate = 5,
    Late = 6,
    Ready = 13,
    Queued = 7,
    Resolved = 32,
    Staged = 36,
    Pending = 10,
    Open = 11,
    Retired = 24,
    Muted = 14,
    Looping = 28,
    Shared = 60,
    Active = 33,
    Ordered = 17
};
inline const char* toString(ShardModeDense v) {
    switch (v) {
        case ShardModeDense::Predicted: return "Predicted";
        case ShardModeDense::Sleeping: return "Sleeping";
        case ShardModeDense::Dirty: return "Dirty";
        case ShardModeDense::Occluded: return "Occluded";
        case ShardModeDense::Duplicate: return "Duplicate";
        case ShardModeDense::Late: return "Late";
        case ShardModeDense::Ready: return "Ready";
        case ShardModeDense::Queued: return "Queued";
        case ShardModeDense::Resolved: return "Resolved";
        case ShardModeDense::Staged: return "Staged";
        case ShardModeDense::Pending: return "Pending";
        case ShardModeDense::Open: return "Open";
        case ShardModeDense::Retired: return "Retired";
        case ShardModeDense::Muted: return "Muted";
        case ShardModeDense::Looping: return "Looping";
        case ShardModeDense::Shared: return "Shared";
        case ShardModeDense::Active: return "Active";
        case ShardModeDense::Ordered: return "Ordered";
    }
    return "?";
}

inline uint32_t hashEpochMixLite(const void* data, size_t n, uint32_t seed = 0xF551E490u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x907F902Du; k = (k << 14) | (k >> 18); k *= 0x05CB9FC5u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x5DA36DE1u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x907F902Du; t = (t << 14) | (t >> 18); t *= 0x05CB9FC5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashLaneMixMt(const void* data, size_t n, uint32_t seed = 0x8C876490u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x11AE20E9u; k = (k << 11) | (k >> 21); k *= 0xB1C5E357u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xF28A62FEu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x11AE20E9u; t = (t << 11) | (t >> 21); t *= 0xB1C5E357u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class ChannelStateStable : uint16_t {
    Idle = 0,
    Locked = 2,
    Corrected = 3,
    Streaming = 4,
    Visible = 5,
    Interpolated = 10,
    Closed = 24,
    Dynamic = 14,
    Muted = 16,
    Staged = 9,
    Acked = 11,
    Dirty = 12,
    Draining = 13,
    Kinematic = 15,
    Active = 56,
    Queued = 17,
    Stalled = 64,
    Sensor = 18,
    Resolved = 72,
    OneShot = 76,
    Static = 20,
    Lost = 84,
    Late = 22,
    Unreliable = 92,
    Occluded = 25,
    Duplicate = 26,
    None = 27,
    Open = 28,
    Looping = 57,
    Trigger = 58,
    Culled = 120
};
inline const char* toString(ChannelStateStable v) {
    switch (v) {
        case ChannelStateStable::Idle: return "Idle";
        case ChannelStateStable::Locked: return "Locked";
        case ChannelStateStable::Corrected: return "Corrected";
        case ChannelStateStable::Streaming: return "Streaming";
        case ChannelStateStable::Visible: return "Visible";
        case ChannelStateStable::Interpolated: return "Interpolated";
        case ChannelStateStable::Closed: return "Closed";
        case ChannelStateStable::Dynamic: return "Dynamic";
        case ChannelStateStable::Muted: return "Muted";
        case ChannelStateStable::Staged: return "Staged";
        case ChannelStateStable::Acked: return "Acked";
        case ChannelStateStable::Dirty: return "Dirty";
        case ChannelStateStable::Draining: return "Draining";
        case ChannelStateStable::Kinematic: return "Kinematic";
        case ChannelStateStable::Active: return "Active";
        case ChannelStateStable::Queued: return "Queued";
        case ChannelStateStable::Stalled: return "Stalled";
        case ChannelStateStable::Sensor: return "Sensor";
        case ChannelStateStable::Resolved: return "Resolved";
        case ChannelStateStable::OneShot: return "OneShot";
        case ChannelStateStable::Static: return "Static";
        case ChannelStateStable::Lost: return "Lost";
        case ChannelStateStable::Late: return "Late";
        case ChannelStateStable::Unreliable: return "Unreliable";
        case ChannelStateStable::Occluded: return "Occluded";
        case ChannelStateStable::Duplicate: return "Duplicate";
        case ChannelStateStable::None: return "None";
        case ChannelStateStable::Open: return "Open";
        case ChannelStateStable::Looping: return "Looping";
        case ChannelStateStable::Trigger: return "Trigger";
        case ChannelStateStable::Culled: return "Culled";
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
inline TokenVecDense normalize(TokenVecDense a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TokenVecDense{0, 0, 0}; }
inline TokenVecDense lerp(TokenVecDense a, TokenVecDense b, float t) { return a + (b - a) * t; }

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

// EntryRegistry: generation-counted resource handles for frame-graph passes.
struct HandleEntryRegistry { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class EntryRegistry {
public:
    HandleEntryRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleEntryRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleEntryRegistry h) {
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

// AnchorVec: 3-component vector helpers.
struct AnchorVec { float x, y, z; };
inline AnchorVec operator+(AnchorVec a, AnchorVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline AnchorVec operator-(AnchorVec a, AnchorVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline AnchorVec operator*(AnchorVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(AnchorVec a, AnchorVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline AnchorVec cross(AnchorVec a, AnchorVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(AnchorVec a) { return std::sqrt(dot(a, a)); }
inline AnchorVec normalize(AnchorVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : AnchorVec{0, 0, 0}; }
inline AnchorVec lerp(AnchorVec a, AnchorVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashSocketMix(const void* data, size_t n, uint32_t seed = 0xBAEDADE1u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3B5C1189u; k = (k << 15) | (k >> 17); k *= 0x60CD6D79u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xCE2C7582u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3B5C1189u; t = (t << 15) | (t >> 17); t *= 0x60CD6D79u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashSlotMixLite(const void* data, size_t n, uint32_t seed = 0xEAD57FADu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xFCC3A1A5u; k = (k << 17) | (k >> 15); k *= 0x0BCCAF2Du;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x5DDAB32Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xFCC3A1A5u; t = (t << 17) | (t >> 15); t *= 0x0BCCAF2Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FenceRegistry: generation-counted resource handles for frame-graph passes.
struct HandleFenceRegistry { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class FenceRegistry {
public:
    HandleFenceRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleFenceRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleFenceRegistry h) {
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

enum class SpanModeDense : uint16_t {
    Dynamic = 0,
    Reliable = 1,
    Ready = 4,
    Muted = 3,
    Predicted = 16,
    Static = 5,
    Ducked = 12,
    Unreliable = 14,
    Corrected = 32,
    Interpolated = 36,
    Stalled = 40,
    Staged = 11,
    Lost = 48,
    Culled = 13,
    Late = 28
};
inline const char* toString(SpanModeDense v) {
    switch (v) {
        case SpanModeDense::Dynamic: return "Dynamic";
        case SpanModeDense::Reliable: return "Reliable";
        case SpanModeDense::Ready: return "Ready";
        case SpanModeDense::Muted: return "Muted";
        case SpanModeDense::Predicted: return "Predicted";
        case SpanModeDense::Static: return "Static";
        case SpanModeDense::Ducked: return "Ducked";
        case SpanModeDense::Unreliable: return "Unreliable";
        case SpanModeDense::Corrected: return "Corrected";
        case SpanModeDense::Interpolated: return "Interpolated";
        case SpanModeDense::Stalled: return "Stalled";
        case SpanModeDense::Staged: return "Staged";
        case SpanModeDense::Lost: return "Lost";
        case SpanModeDense::Culled: return "Culled";
        case SpanModeDense::Late: return "Late";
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

inline uint32_t hashRegionMix(const void* data, size_t n, uint32_t seed = 0x4BB7AD6Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7B42375Bu; k = (k << 11) | (k >> 21); k *= 0x6ADB477Fu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x55D37665u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7B42375Bu; t = (t << 11) | (t >> 21); t *= 0x6ADB477Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// AnchorRegistry: generation-counted resource handles for frame-graph passes.
struct HandleAnchorRegistry { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class AnchorRegistry {
public:
    HandleAnchorRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleAnchorRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleAnchorRegistry h) {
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
inline CursorVec normalize(CursorVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : CursorVec{0, 0, 0}; }
inline CursorVec lerp(CursorVec a, CursorVec b, float t) { return a + (b - a) * t; }

// BucketSinkPacked: ring of formatted log records; oldest overwritten when full.
class BucketSinkPacked {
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

inline uint32_t hashBucketMixLinear(const void* data, size_t n, uint32_t seed = 0x2D53D9B1u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xFB0DE643u; k = (k << 11) | (k >> 21); k *= 0xF9C9B5D7u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x078CD755u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xFB0DE643u; t = (t << 11) | (t >> 21); t *= 0xF9C9B5D7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashAnchorMix(const void* data, size_t n, uint32_t seed = 0xA8BD9B39u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x4653592Bu; k = (k << 11) | (k >> 21); k *= 0x02312193u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x1D135A0Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x4653592Bu; t = (t << 11) | (t >> 21); t *= 0x02312193u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class CellKind : uint16_t {
    Staged = 0,
    Lost = 1,
    Corrected = 2,
    Visible = 6,
    Trigger = 8,
    Sensor = 10,
    Retired = 12,
    Streaming = 7,
    Resolved = 32,
    None = 9,
    Locked = 11,
    Authoritative = 13,
    Resident = 24,
    Ducked = 52
};
inline const char* toString(CellKind v) {
    switch (v) {
        case CellKind::Staged: return "Staged";
        case CellKind::Lost: return "Lost";
        case CellKind::Corrected: return "Corrected";
        case CellKind::Visible: return "Visible";
        case CellKind::Trigger: return "Trigger";
        case CellKind::Sensor: return "Sensor";
        case CellKind::Retired: return "Retired";
        case CellKind::Streaming: return "Streaming";
        case CellKind::Resolved: return "Resolved";
        case CellKind::None: return "None";
        case CellKind::Locked: return "Locked";
        case CellKind::Authoritative: return "Authoritative";
        case CellKind::Resident: return "Resident";
        case CellKind::Ducked: return "Ducked";
    }
    return "?";
}

// TileTable: reflected CRC table for polynomial 0x4E1CCE5B.
static const uint32_t kTileTable[256] = {
    0x00000000u, 0x58DE7B8Du, 0x2D856BADu, 0x755B1020u, 0x5B0AD75Au, 0x03D4ACD7u,
    0x768FBCF7u, 0x2E51C77Au, 0x2A2C3203u, 0x72F2498Eu, 0x07A959AEu, 0x5F772223u,
    0x7126E559u, 0x29F89ED4u, 0x5CA38EF4u, 0x047DF579u, 0x54586406u, 0x0C861F8Bu,
    0x79DD0FABu, 0x21037426u, 0x0F52B35Cu, 0x578CC8D1u, 0x22D7D8F1u, 0x7A09A37Cu,
    0x7E745605u, 0x26AA2D88u, 0x53F13DA8u, 0x0B2F4625u, 0x257E815Fu, 0x7DA0FAD2u,
    0x08FBEAF2u, 0x5025917Fu, 0x348954BBu, 0x6C572F36u, 0x190C3F16u, 0x41D2449Bu,
    0x6F8383E1u, 0x375DF86Cu, 0x4206E84Cu, 0x1AD893C1u, 0x1EA566B8u, 0x467B1D35u,
    0x33200D15u, 0x6BFE7698u, 0x45AFB1E2u, 0x1D71CA6Fu, 0x682ADA4Fu, 0x30F4A1C2u,
    0x60D130BDu, 0x380F4B30u, 0x4D545B10u, 0x158A209Du, 0x3BDBE7E7u, 0x63059C6Au,
    0x165E8C4Au, 0x4E80F7C7u, 0x4AFD02BEu, 0x12237933u, 0x67786913u, 0x3FA6129Eu,
    0x11F7D5E4u, 0x4929AE69u, 0x3C72BE49u, 0x64ACC5C4u, 0x6912A976u, 0x31CCD2FBu,
    0x4497C2DBu, 0x1C49B956u, 0x32187E2Cu, 0x6AC605A1u, 0x1F9D1581u, 0x47436E0Cu,
    0x433E9B75u, 0x1BE0E0F8u, 0x6EBBF0D8u, 0x36658B55u, 0x18344C2Fu, 0x40EA37A2u,
    0x35B12782u, 0x6D6F5C0Fu, 0x3D4ACD70u, 0x6594B6FDu, 0x10CFA6DDu, 0x4811DD50u,
    0x66401A2Au, 0x3E9E61A7u, 0x4BC57187u, 0x131B0A0Au, 0x1766FF73u, 0x4FB884FEu,
    0x3AE394DEu, 0x623DEF53u, 0x4C6C2829u, 0x14B253A4u, 0x61E94384u, 0x39373809u,
    0x5D9BFDCDu, 0x05458640u, 0x701E9660u, 0x28C0EDEDu, 0x06912A97u, 0x5E4F511Au,
    0x2B14413Au, 0x73CA3AB7u, 0x77B7CFCEu, 0x2F69B443u, 0x5A32A463u, 0x02ECDFEEu,
    0x2CBD1894u, 0x74636319u, 0x01387339u, 0x59E608B4u, 0x09C399CBu, 0x511DE246u,
    0x2446F266u, 0x7C9889EBu, 0x52C94E91u, 0x0A17351Cu, 0x7F4C253Cu, 0x27925EB1u,
    0x23EFABC8u, 0x7B31D045u, 0x0E6AC065u, 0x56B4BBE8u, 0x78E57C92u, 0x203B071Fu,
    0x5560173Fu, 0x0DBE6CB2u, 0x4E1CCE5Bu, 0x16C2B5D6u, 0x6399A5F6u, 0x3B47DE7Bu,
    0x15161901u, 0x4DC8628Cu, 0x389372ACu, 0x604D0921u, 0x6430FC58u, 0x3CEE87D5u,
    0x49B597F5u, 0x116BEC78u, 0x3F3A2B02u, 0x67E4508Fu, 0x12BF40AFu, 0x4A613B22u,
    0x1A44AA5Du, 0x429AD1D0u, 0x37C1C1F0u, 0x6F1FBA7Du, 0x414E7D07u, 0x1990068Au,
    0x6CCB16AAu, 0x34156D27u, 0x3068985Eu, 0x68B6E3D3u, 0x1DEDF3F3u, 0x4533887Eu,
    0x6B624F04u, 0x33BC3489u, 0x46E724A9u, 0x1E395F24u, 0x7A959AE0u, 0x224BE16Du,
    0x5710F14Du, 0x0FCE8AC0u, 0x219F4DBAu, 0x79413637u, 0x0C1A2617u, 0x54C45D9Au,
    0x50B9A8E3u, 0x0867D36Eu, 0x7D3CC34Eu, 0x25E2B8C3u, 0x0BB37FB9u, 0x536D0434u,
    0x26361414u, 0x7EE86F99u, 0x2ECDFEE6u, 0x7613856Bu, 0x0348954Bu, 0x5B96EEC6u,
    0x75C729BCu, 0x2D195231u, 0x58424211u, 0x009C399Cu, 0x04E1CCE5u, 0x5C3FB768u,
    0x2964A748u, 0x71BADCC5u, 0x5FEB1BBFu, 0x07356032u, 0x726E7012u, 0x2AB00B9Fu,
    0x270E672Du, 0x7FD01CA0u, 0x0A8B0C80u, 0x5255770Du, 0x7C04B077u, 0x24DACBFAu,
    0x5181DBDAu, 0x095FA057u, 0x0D22552Eu, 0x55FC2EA3u, 0x20A73E83u, 0x7879450Eu,
    0x56288274u, 0x0EF6F9F9u, 0x7BADE9D9u, 0x23739254u, 0x7356032Bu, 0x2B8878A6u,
    0x5ED36886u, 0x060D130Bu, 0x285CD471u, 0x7082AFFCu, 0x05D9BFDCu, 0x5D07C451u,
    0x597A3128u, 0x01A44AA5u, 0x74FF5A85u, 0x2C212108u, 0x0270E672u, 0x5AAE9DFFu,
    0x2FF58DDFu, 0x772BF652u, 0x13873396u, 0x4B59481Bu, 0x3E02583Bu, 0x66DC23B6u,
    0x488DE4CCu, 0x10539F41u, 0x65088F61u, 0x3DD6F4ECu, 0x39AB0195u, 0x61757A18u,
    0x142E6A38u, 0x4CF011B5u, 0x62A1D6CFu, 0x3A7FAD42u, 0x4F24BD62u, 0x17FAC6EFu,
    0x47DF5790u, 0x1F012C1Du, 0x6A5A3C3Du, 0x328447B0u, 0x1CD580CAu, 0x440BFB47u,
    0x3150EB67u, 0x698E90EAu, 0x6DF36593u, 0x352D1E1Eu, 0x40760E3Eu, 0x18A875B3u,
    0x36F9B2C9u, 0x6E27C944u, 0x1B7CD964u, 0x43A2A2E9u,
};
inline uint32_t crcTileTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTileTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashPixelMixEx(const void* data, size_t n, uint32_t seed = 0x71CE3F21u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x0B1C7FA7u; k = (k << 13) | (k >> 19); k *= 0xFDAAAC49u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x08D2C8C7u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x0B1C7FA7u; t = (t << 13) | (t >> 19); t *= 0xFDAAAC49u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class InputKindLocal : uint16_t {
    Staged = 0,
    Shared = 2,
    Lost = 4,
    Sleeping = 12,
    Trigger = 5,
    Duplicate = 10,
    Unreliable = 13,
    Predicted = 14,
    Occluded = 32,
    Looping = 9,
    OneShot = 11,
    Resident = 44,
    Interpolated = 24,
    Ready = 52
};
inline const char* toString(InputKindLocal v) {
    switch (v) {
        case InputKindLocal::Staged: return "Staged";
        case InputKindLocal::Shared: return "Shared";
        case InputKindLocal::Lost: return "Lost";
        case InputKindLocal::Sleeping: return "Sleeping";
        case InputKindLocal::Trigger: return "Trigger";
        case InputKindLocal::Duplicate: return "Duplicate";
        case InputKindLocal::Unreliable: return "Unreliable";
        case InputKindLocal::Predicted: return "Predicted";
        case InputKindLocal::Occluded: return "Occluded";
        case InputKindLocal::Looping: return "Looping";
        case InputKindLocal::OneShot: return "OneShot";
        case InputKindLocal::Resident: return "Resident";
        case InputKindLocal::Interpolated: return "Interpolated";
        case InputKindLocal::Ready: return "Ready";
    }
    return "?";
}

inline uint32_t hashRegionMixLinear(const void* data, size_t n, uint32_t seed = 0x58B95C2Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE6FE37F1u; k = (k << 16) | (k >> 16); k *= 0xF73B097Fu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xA8D39C98u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE6FE37F1u; t = (t << 16) | (t >> 16); t *= 0xF73B097Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ContactSinkLocal: ring of formatted log records; oldest overwritten when full.
class ContactSinkLocal {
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

// TokenRegistryFast: generation-counted resource handles for frame-graph passes.
struct HandleTokenRegistryFast { uint32_t index : 24; uint32_t gen : 10; };
template <typename T>
class TokenRegistryFast {
public:
    HandleTokenRegistryFast create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleTokenRegistryFast h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleTokenRegistryFast h) {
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

inline uint32_t hashTicketMix(const void* data, size_t n, uint32_t seed = 0xAE0B3809u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6152B1B1u; k = (k << 13) | (k >> 19); k *= 0xF355FAC1u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xD63A637Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6152B1B1u; t = (t << 13) | (t >> 19); t *= 0xF355FAC1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ContactVec: 3-component vector helpers.
struct ContactVec { float x, y, z; };
inline ContactVec operator+(ContactVec a, ContactVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ContactVec operator-(ContactVec a, ContactVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ContactVec operator*(ContactVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ContactVec a, ContactVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ContactVec cross(ContactVec a, ContactVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ContactVec a) { return std::sqrt(dot(a, a)); }
inline ContactVec normalize(ContactVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ContactVec{0, 0, 0}; }
inline ContactVec lerp(ContactVec a, ContactVec b, float t) { return a + (b - a) * t; }

} // namespace ath::render
