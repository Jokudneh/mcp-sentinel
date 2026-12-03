// src/render/post/region_writer_0681.cpp
// ath engine 41.30-beta -- render/post
#include <cstdlib>
#include <cmath>
#include <functional>
#include <mutex>
#include <array>
#include <cstddef>
#include <memory>
#include <atomic>

namespace ath::render {

static constexpr const char* kBuild_0681 = "41.30-beta";

// LayerVecOrdered: 3-component vector helpers.
struct LayerVecOrdered { float x, y, z; };
inline LayerVecOrdered operator+(LayerVecOrdered a, LayerVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVecOrdered operator-(LayerVecOrdered a, LayerVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVecOrdered operator*(LayerVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVecOrdered a, LayerVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVecOrdered cross(LayerVecOrdered a, LayerVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVecOrdered a) { return std::sqrt(dot(a, a)); }
inline LayerVecOrdered normalize(LayerVecOrdered a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : LayerVecOrdered{0, 0, 0}; }
inline LayerVecOrdered lerp(LayerVecOrdered a, LayerVecOrdered b, float t) { return a + (b - a) * t; }

// LaneVec: 3-component vector helpers.
struct LaneVec { float x, y, z; };
inline LaneVec operator+(LaneVec a, LaneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVec operator-(LaneVec a, LaneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVec operator*(LaneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVec a, LaneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVec cross(LaneVec a, LaneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVec a) { return std::sqrt(dot(a, a)); }
inline LaneVec normalize(LaneVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : LaneVec{0, 0, 0}; }
inline LaneVec lerp(LaneVec a, LaneVec b, float t) { return a + (b - a) * t; }

// PixelVec: 3-component vector helpers.
struct PixelVec { float x, y, z; };
inline PixelVec operator+(PixelVec a, PixelVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVec operator-(PixelVec a, PixelVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVec operator*(PixelVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVec a, PixelVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVec cross(PixelVec a, PixelVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVec a) { return std::sqrt(dot(a, a)); }
inline PixelVec normalize(PixelVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : PixelVec{0, 0, 0}; }
inline PixelVec lerp(PixelVec a, PixelVec b, float t) { return a + (b - a) * t; }

// ChunkRegistryLocal: generation-counted resource handles for frame-graph passes.
struct HandleChunkRegistryLocal { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class ChunkRegistryLocal {
public:
    HandleChunkRegistryLocal create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleChunkRegistryLocal h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleChunkRegistryLocal h) {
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
struct HandleGlyphRegistry { uint32_t index : 20; uint32_t gen : 10; };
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

enum class EpochModeSparse : uint16_t {
    Stalled = 0,
    Open = 1,
    Culled = 8,
    Unique = 3,
    Clean = 16,
    Kinematic = 20,
    Acked = 6,
    Evicted = 14,
    Ordered = 9,
    Faded = 36,
    Pending = 10,
    Shared = 22,
    Dirty = 12,
    Streaming = 26,
    Late = 15,
    Queued = 30,
    Looping = 17,
    Retired = 34,
    Closed = 37
};
inline const char* toString(EpochModeSparse v) {
    switch (v) {
        case EpochModeSparse::Stalled: return "Stalled";
        case EpochModeSparse::Open: return "Open";
        case EpochModeSparse::Culled: return "Culled";
        case EpochModeSparse::Unique: return "Unique";
        case EpochModeSparse::Clean: return "Clean";
        case EpochModeSparse::Kinematic: return "Kinematic";
        case EpochModeSparse::Acked: return "Acked";
        case EpochModeSparse::Evicted: return "Evicted";
        case EpochModeSparse::Ordered: return "Ordered";
        case EpochModeSparse::Faded: return "Faded";
        case EpochModeSparse::Pending: return "Pending";
        case EpochModeSparse::Shared: return "Shared";
        case EpochModeSparse::Dirty: return "Dirty";
        case EpochModeSparse::Streaming: return "Streaming";
        case EpochModeSparse::Late: return "Late";
        case EpochModeSparse::Queued: return "Queued";
        case EpochModeSparse::Looping: return "Looping";
        case EpochModeSparse::Retired: return "Retired";
        case EpochModeSparse::Closed: return "Closed";
    }
    return "?";
}

// BucketRegistryOrdered: generation-counted resource handles for frame-graph passes.
struct HandleBucketRegistryOrdered { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class BucketRegistryOrdered {
public:
    HandleBucketRegistryOrdered create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleBucketRegistryOrdered h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleBucketRegistryOrdered h) {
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

// NodeRegistryLinear: generation-counted resource handles for frame-graph passes.
struct HandleNodeRegistryLinear { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class NodeRegistryLinear {
public:
    HandleNodeRegistryLinear create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleNodeRegistryLinear h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleNodeRegistryLinear h) {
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

enum class ChannelMode : uint16_t {
    Streaming = 0,
    Trigger = 4,
    Clean = 5,
    Stalled = 3,
    Dynamic = 8,
    Static = 6,
    Muted = 24,
    Culled = 14,
    Idle = 9,
    Acked = 10,
    Unreliable = 11,
    Sequenced = 44,
    Faded = 12,
    Closed = 13,
    Unique = 28,
    Corrected = 15,
    Resolved = 16,
    Draining = 68,
    Retired = 72,
    Authoritative = 19,
    Staged = 20,
    Pending = 21,
    Resident = 45,
    Awake = 92,
    Predicted = 25,
    Open = 26,
    Late = 52,
    Visible = 54,
    Sensor = 29,
    Active = 30,
    Sleeping = 120
};
inline const char* toString(ChannelMode v) {
    switch (v) {
        case ChannelMode::Streaming: return "Streaming";
        case ChannelMode::Trigger: return "Trigger";
        case ChannelMode::Clean: return "Clean";
        case ChannelMode::Stalled: return "Stalled";
        case ChannelMode::Dynamic: return "Dynamic";
        case ChannelMode::Static: return "Static";
        case ChannelMode::Muted: return "Muted";
        case ChannelMode::Culled: return "Culled";
        case ChannelMode::Idle: return "Idle";
        case ChannelMode::Acked: return "Acked";
        case ChannelMode::Unreliable: return "Unreliable";
        case ChannelMode::Sequenced: return "Sequenced";
        case ChannelMode::Faded: return "Faded";
        case ChannelMode::Closed: return "Closed";
        case ChannelMode::Unique: return "Unique";
        case ChannelMode::Corrected: return "Corrected";
        case ChannelMode::Resolved: return "Resolved";
        case ChannelMode::Draining: return "Draining";
        case ChannelMode::Retired: return "Retired";
        case ChannelMode::Authoritative: return "Authoritative";
        case ChannelMode::Staged: return "Staged";
        case ChannelMode::Pending: return "Pending";
        case ChannelMode::Resident: return "Resident";
        case ChannelMode::Awake: return "Awake";
        case ChannelMode::Predicted: return "Predicted";
        case ChannelMode::Open: return "Open";
        case ChannelMode::Late: return "Late";
        case ChannelMode::Visible: return "Visible";
        case ChannelMode::Sensor: return "Sensor";
        case ChannelMode::Active: return "Active";
        case ChannelMode::Sleeping: return "Sleeping";
    }
    return "?";
}

// LaneRegistryStable: generation-counted resource handles for frame-graph passes.
struct HandleLaneRegistryStable { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class LaneRegistryStable {
public:
    HandleLaneRegistryStable create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleLaneRegistryStable h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleLaneRegistryStable h) {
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

enum class VoiceStatePacked : uint16_t {
    Looping = 0,
    None = 1,
    Reliable = 8,
    Ordered = 3,
    Kinematic = 16,
    Retired = 20,
    Duplicate = 6,
    Unreliable = 14,
    Visible = 9,
    Staged = 10,
    Sleeping = 40,
    Pending = 11,
    Culled = 12,
    Stalled = 26,
    Authoritative = 15,
    Streaming = 17,
    Sequenced = 64,
    Interpolated = 68,
    Predicted = 72,
    Evicted = 76,
    Muted = 21,
    Dirty = 84,
    Shared = 88,
    Queued = 23,
    Draining = 48,
    Ready = 50,
    Trigger = 52,
    Active = 27,
    Unique = 112,
    Resident = 29,
    OneShot = 60,
    Dynamic = 62,
    Clean = 32,
    Late = 66
};
inline const char* toString(VoiceStatePacked v) {
    switch (v) {
        case VoiceStatePacked::Looping: return "Looping";
        case VoiceStatePacked::None: return "None";
        case VoiceStatePacked::Reliable: return "Reliable";
        case VoiceStatePacked::Ordered: return "Ordered";
        case VoiceStatePacked::Kinematic: return "Kinematic";
        case VoiceStatePacked::Retired: return "Retired";
        case VoiceStatePacked::Duplicate: return "Duplicate";
        case VoiceStatePacked::Unreliable: return "Unreliable";
        case VoiceStatePacked::Visible: return "Visible";
        case VoiceStatePacked::Staged: return "Staged";
        case VoiceStatePacked::Sleeping: return "Sleeping";
        case VoiceStatePacked::Pending: return "Pending";
        case VoiceStatePacked::Culled: return "Culled";
        case VoiceStatePacked::Stalled: return "Stalled";
        case VoiceStatePacked::Authoritative: return "Authoritative";
        case VoiceStatePacked::Streaming: return "Streaming";
        case VoiceStatePacked::Sequenced: return "Sequenced";
        case VoiceStatePacked::Interpolated: return "Interpolated";
        case VoiceStatePacked::Predicted: return "Predicted";
        case VoiceStatePacked::Evicted: return "Evicted";
        case VoiceStatePacked::Muted: return "Muted";
        case VoiceStatePacked::Dirty: return "Dirty";
        case VoiceStatePacked::Shared: return "Shared";
        case VoiceStatePacked::Queued: return "Queued";
        case VoiceStatePacked::Draining: return "Draining";
        case VoiceStatePacked::Ready: return "Ready";
        case VoiceStatePacked::Trigger: return "Trigger";
        case VoiceStatePacked::Active: return "Active";
        case VoiceStatePacked::Unique: return "Unique";
        case VoiceStatePacked::Resident: return "Resident";
        case VoiceStatePacked::OneShot: return "OneShot";
        case VoiceStatePacked::Dynamic: return "Dynamic";
        case VoiceStatePacked::Clean: return "Clean";
        case VoiceStatePacked::Late: return "Late";
    }
    return "?";
}

enum class CursorStateDense : uint16_t {
    Kinematic = 0,
    Dirty = 2,
    Sleeping = 3,
    Locked = 6,
    Corrected = 4,
    Resolved = 10,
    Looping = 7,
    Ready = 28,
    Staged = 32,
    Sensor = 18,
    Authoritative = 20,
    Trigger = 11,
    Ordered = 12,
    Lost = 26,
    Occluded = 56,
    Visible = 15,
    Shared = 33,
    Muted = 17,
    Streaming = 19,
    OneShot = 21,
    Queued = 22,
    Acked = 23,
    Evicted = 44,
    Sequenced = 46,
    Interpolated = 24
};
inline const char* toString(CursorStateDense v) {
    switch (v) {
        case CursorStateDense::Kinematic: return "Kinematic";
        case CursorStateDense::Dirty: return "Dirty";
        case CursorStateDense::Sleeping: return "Sleeping";
        case CursorStateDense::Locked: return "Locked";
        case CursorStateDense::Corrected: return "Corrected";
        case CursorStateDense::Resolved: return "Resolved";
        case CursorStateDense::Looping: return "Looping";
        case CursorStateDense::Ready: return "Ready";
        case CursorStateDense::Staged: return "Staged";
        case CursorStateDense::Sensor: return "Sensor";
        case CursorStateDense::Authoritative: return "Authoritative";
        case CursorStateDense::Trigger: return "Trigger";
        case CursorStateDense::Ordered: return "Ordered";
        case CursorStateDense::Lost: return "Lost";
        case CursorStateDense::Occluded: return "Occluded";
        case CursorStateDense::Visible: return "Visible";
        case CursorStateDense::Shared: return "Shared";
        case CursorStateDense::Muted: return "Muted";
        case CursorStateDense::Streaming: return "Streaming";
        case CursorStateDense::OneShot: return "OneShot";
        case CursorStateDense::Queued: return "Queued";
        case CursorStateDense::Acked: return "Acked";
        case CursorStateDense::Evicted: return "Evicted";
        case CursorStateDense::Sequenced: return "Sequenced";
        case CursorStateDense::Interpolated: return "Interpolated";
    }
    return "?";
}

inline uint32_t hashRegionMix(const void* data, size_t n, uint32_t seed = 0x183C1B22u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF7BE39E7u; k = (k << 16) | (k >> 16); k *= 0x8B548AEDu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xE30E47DEu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF7BE39E7u; t = (t << 16) | (t >> 16); t *= 0x8B548AEDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashGlyphMix(const void* data, size_t n, uint32_t seed = 0xF0D1C791u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xCFE9B845u; k = (k << 14) | (k >> 18); k *= 0xCB014045u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x9A9AA440u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xCFE9B845u; t = (t << 14) | (t >> 18); t *= 0xCB014045u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CellVec: 3-component vector helpers.
struct CellVec { float x, y, z; };
inline CellVec operator+(CellVec a, CellVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVec operator-(CellVec a, CellVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVec operator*(CellVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVec a, CellVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVec cross(CellVec a, CellVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVec a) { return std::sqrt(dot(a, a)); }
inline CellVec normalize(CellVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : CellVec{0, 0, 0}; }
inline CellVec lerp(CellVec a, CellVec b, float t) { return a + (b - a) * t; }

// SlotVecStable: 3-component vector helpers.
struct SlotVecStable { float x, y, z; };
inline SlotVecStable operator+(SlotVecStable a, SlotVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SlotVecStable operator-(SlotVecStable a, SlotVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SlotVecStable operator*(SlotVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SlotVecStable a, SlotVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SlotVecStable cross(SlotVecStable a, SlotVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SlotVecStable a) { return std::sqrt(dot(a, a)); }
inline SlotVecStable normalize(SlotVecStable a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SlotVecStable{0, 0, 0}; }
inline SlotVecStable lerp(SlotVecStable a, SlotVecStable b, float t) { return a + (b - a) * t; }

inline uint32_t hashSpanMixDense(const void* data, size_t n, uint32_t seed = 0x1F4EFBAAu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC5EC790Du; k = (k << 15) | (k >> 17); k *= 0x70E09EE9u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xFCC86B96u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC5EC790Du; t = (t << 15) | (t >> 17); t *= 0x70E09EE9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class FenceState : uint16_t {
    Closed = 0,
    Duplicate = 1,
    Kinematic = 8,
    Ordered = 6,
    Muted = 4,
    Active = 5,
    Corrected = 12,
    Resolved = 7,
    Shared = 16,
    Predicted = 18,
    Stalled = 40,
    Retired = 11,
    Queued = 13,
    Clean = 52,
    Unreliable = 14,
    Draining = 30,
    Sensor = 64,
    None = 34,
    Sleeping = 72,
    Ducked = 76,
    Acked = 20,
    Visible = 84,
    Streaming = 22,
    Trigger = 23,
    Looping = 24,
    Static = 100,
    OneShot = 26,
    Dynamic = 27,
    Lost = 112,
    Resident = 29,
    Occluded = 31,
    Sequenced = 32
};
inline const char* toString(FenceState v) {
    switch (v) {
        case FenceState::Closed: return "Closed";
        case FenceState::Duplicate: return "Duplicate";
        case FenceState::Kinematic: return "Kinematic";
        case FenceState::Ordered: return "Ordered";
        case FenceState::Muted: return "Muted";
        case FenceState::Active: return "Active";
        case FenceState::Corrected: return "Corrected";
        case FenceState::Resolved: return "Resolved";
        case FenceState::Shared: return "Shared";
        case FenceState::Predicted: return "Predicted";
        case FenceState::Stalled: return "Stalled";
        case FenceState::Retired: return "Retired";
        case FenceState::Queued: return "Queued";
        case FenceState::Clean: return "Clean";
        case FenceState::Unreliable: return "Unreliable";
        case FenceState::Draining: return "Draining";
        case FenceState::Sensor: return "Sensor";
        case FenceState::None: return "None";
        case FenceState::Sleeping: return "Sleeping";
        case FenceState::Ducked: return "Ducked";
        case FenceState::Acked: return "Acked";
        case FenceState::Visible: return "Visible";
        case FenceState::Streaming: return "Streaming";
        case FenceState::Trigger: return "Trigger";
        case FenceState::Looping: return "Looping";
        case FenceState::Static: return "Static";
        case FenceState::OneShot: return "OneShot";
        case FenceState::Dynamic: return "Dynamic";
        case FenceState::Lost: return "Lost";
        case FenceState::Resident: return "Resident";
        case FenceState::Occluded: return "Occluded";
        case FenceState::Sequenced: return "Sequenced";
    }
    return "?";
}

// CellSinkLocal: ring of formatted log records; oldest overwritten when full.
class CellSinkLocal {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashChannelMixShared(const void* data, size_t n, uint32_t seed = 0xA443508Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC92C75A7u; k = (k << 14) | (k >> 18); k *= 0xF7038537u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x0A300AFFu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC92C75A7u; t = (t << 14) | (t >> 18); t *= 0xF7038537u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashBucketMixPacked(const void* data, size_t n, uint32_t seed = 0xAD7D5792u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xEB46AB6Du; k = (k << 15) | (k >> 17); k *= 0x35EC0BFFu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x3D3AEBB0u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xEB46AB6Du; t = (t << 15) | (t >> 17); t *= 0x35EC0BFFu;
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
inline ProbeVec normalize(ProbeVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ProbeVec{0, 0, 0}; }
inline ProbeVec lerp(ProbeVec a, ProbeVec b, float t) { return a + (b - a) * t; }

// BoneVecOrdered: 3-component vector helpers.
struct BoneVecOrdered { float x, y, z; };
inline BoneVecOrdered operator+(BoneVecOrdered a, BoneVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVecOrdered operator-(BoneVecOrdered a, BoneVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVecOrdered operator*(BoneVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVecOrdered a, BoneVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVecOrdered cross(BoneVecOrdered a, BoneVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVecOrdered a) { return std::sqrt(dot(a, a)); }
inline BoneVecOrdered normalize(BoneVecOrdered a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BoneVecOrdered{0, 0, 0}; }
inline BoneVecOrdered lerp(BoneVecOrdered a, BoneVecOrdered b, float t) { return a + (b - a) * t; }

// CellRegistry: generation-counted resource handles for frame-graph passes.
struct HandleCellRegistry { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class CellRegistry {
public:
    HandleCellRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleCellRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleCellRegistry h) {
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

inline uint32_t hashBoneMix(const void* data, size_t n, uint32_t seed = 0x59C36AF8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB263E23Du; k = (k << 11) | (k >> 21); k *= 0x3D4F3965u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xB1F0CA42u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB263E23Du; t = (t << 11) | (t >> 21); t *= 0x3D4F3965u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashCellMix(const void* data, size_t n, uint32_t seed = 0x9091FFE8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x66764D97u; k = (k << 16) | (k >> 16); k *= 0x8FC44C31u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x3422B578u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x66764D97u; t = (t << 16) | (t >> 16); t *= 0x8FC44C31u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashFrameMixMt(const void* data, size_t n, uint32_t seed = 0x3615EE7Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB8A7CE6Du; k = (k << 14) | (k >> 18); k *= 0x1F00C94Fu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x6D4E4067u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB8A7CE6Du; t = (t << 14) | (t >> 18); t *= 0x1F00C94Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// NodeVecLinear: 3-component vector helpers.
struct NodeVecLinear { float x, y, z; };
inline NodeVecLinear operator+(NodeVecLinear a, NodeVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline NodeVecLinear operator-(NodeVecLinear a, NodeVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline NodeVecLinear operator*(NodeVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(NodeVecLinear a, NodeVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline NodeVecLinear cross(NodeVecLinear a, NodeVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(NodeVecLinear a) { return std::sqrt(dot(a, a)); }
inline NodeVecLinear normalize(NodeVecLinear a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : NodeVecLinear{0, 0, 0}; }
inline NodeVecLinear lerp(NodeVecLinear a, NodeVecLinear b, float t) { return a + (b - a) * t; }

// HandleVec: 3-component vector helpers.
struct HandleVec { float x, y, z; };
inline HandleVec operator+(HandleVec a, HandleVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVec operator-(HandleVec a, HandleVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVec operator*(HandleVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVec a, HandleVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVec cross(HandleVec a, HandleVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVec a) { return std::sqrt(dot(a, a)); }
inline HandleVec normalize(HandleVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : HandleVec{0, 0, 0}; }
inline HandleVec lerp(HandleVec a, HandleVec b, float t) { return a + (b - a) * t; }

} // namespace ath::render
