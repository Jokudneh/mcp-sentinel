// include/ath/render/span_list_05b6.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <cstddef>
#include <memory>
#include <condition_variable>
#include <cstdlib>
#include <mutex>

namespace ath::render {

static constexpr const char* kBuild_05b6 = "41.30-beta";

// SlotRegistry: generation-counted resource handles for frame-graph passes.
struct HandleSlotRegistry { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class SlotRegistry {
public:
    HandleSlotRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleSlotRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleSlotRegistry h) {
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

enum class EntryStateSparse : uint16_t {
    Muted = 0,
    Evicted = 1,
    Corrected = 4,
    Queued = 3,
    Sleeping = 5,
    Resident = 10,
    Late = 12,
    Sensor = 28,
    Duplicate = 32,
    Retired = 18,
    Closed = 20,
    Streaming = 11,
    Awake = 48,
    Ready = 26,
    Idle = 14,
    Dynamic = 15,
    OneShot = 64,
    Culled = 17,
    Locked = 36,
    Unreliable = 19,
    Active = 80,
    Looping = 42,
    Draining = 44,
    Reliable = 23,
    Kinematic = 49,
    Unique = 50,
    Faded = 27
};
inline const char* toString(EntryStateSparse v) {
    switch (v) {
        case EntryStateSparse::Muted: return "Muted";
        case EntryStateSparse::Evicted: return "Evicted";
        case EntryStateSparse::Corrected: return "Corrected";
        case EntryStateSparse::Queued: return "Queued";
        case EntryStateSparse::Sleeping: return "Sleeping";
        case EntryStateSparse::Resident: return "Resident";
        case EntryStateSparse::Late: return "Late";
        case EntryStateSparse::Sensor: return "Sensor";
        case EntryStateSparse::Duplicate: return "Duplicate";
        case EntryStateSparse::Retired: return "Retired";
        case EntryStateSparse::Closed: return "Closed";
        case EntryStateSparse::Streaming: return "Streaming";
        case EntryStateSparse::Awake: return "Awake";
        case EntryStateSparse::Ready: return "Ready";
        case EntryStateSparse::Idle: return "Idle";
        case EntryStateSparse::Dynamic: return "Dynamic";
        case EntryStateSparse::OneShot: return "OneShot";
        case EntryStateSparse::Culled: return "Culled";
        case EntryStateSparse::Locked: return "Locked";
        case EntryStateSparse::Unreliable: return "Unreliable";
        case EntryStateSparse::Active: return "Active";
        case EntryStateSparse::Looping: return "Looping";
        case EntryStateSparse::Draining: return "Draining";
        case EntryStateSparse::Reliable: return "Reliable";
        case EntryStateSparse::Kinematic: return "Kinematic";
        case EntryStateSparse::Unique: return "Unique";
        case EntryStateSparse::Faded: return "Faded";
    }
    return "?";
}

enum class ShardStateOrdered : uint16_t {
    OneShot = 0,
    Closed = 1,
    Trigger = 8,
    Staged = 12,
    Ready = 4,
    Interpolated = 5,
    Sleeping = 13,
    None = 7,
    Draining = 16,
    Lost = 9,
    Dynamic = 20,
    Ordered = 11,
    Kinematic = 24,
    Occluded = 26,
    Sensor = 28,
    Sequenced = 15,
    Acked = 32,
    Predicted = 17,
    Stalled = 18,
    Unique = 38,
    Visible = 40,
    Open = 84,
    Locked = 22,
    Pending = 46,
    Reliable = 25,
    Retired = 100,
    Shared = 27,
    Idle = 29,
    Active = 30
};
inline const char* toString(ShardStateOrdered v) {
    switch (v) {
        case ShardStateOrdered::OneShot: return "OneShot";
        case ShardStateOrdered::Closed: return "Closed";
        case ShardStateOrdered::Trigger: return "Trigger";
        case ShardStateOrdered::Staged: return "Staged";
        case ShardStateOrdered::Ready: return "Ready";
        case ShardStateOrdered::Interpolated: return "Interpolated";
        case ShardStateOrdered::Sleeping: return "Sleeping";
        case ShardStateOrdered::None: return "None";
        case ShardStateOrdered::Draining: return "Draining";
        case ShardStateOrdered::Lost: return "Lost";
        case ShardStateOrdered::Dynamic: return "Dynamic";
        case ShardStateOrdered::Ordered: return "Ordered";
        case ShardStateOrdered::Kinematic: return "Kinematic";
        case ShardStateOrdered::Occluded: return "Occluded";
        case ShardStateOrdered::Sensor: return "Sensor";
        case ShardStateOrdered::Sequenced: return "Sequenced";
        case ShardStateOrdered::Acked: return "Acked";
        case ShardStateOrdered::Predicted: return "Predicted";
        case ShardStateOrdered::Stalled: return "Stalled";
        case ShardStateOrdered::Unique: return "Unique";
        case ShardStateOrdered::Visible: return "Visible";
        case ShardStateOrdered::Open: return "Open";
        case ShardStateOrdered::Locked: return "Locked";
        case ShardStateOrdered::Pending: return "Pending";
        case ShardStateOrdered::Reliable: return "Reliable";
        case ShardStateOrdered::Retired: return "Retired";
        case ShardStateOrdered::Shared: return "Shared";
        case ShardStateOrdered::Idle: return "Idle";
        case ShardStateOrdered::Active: return "Active";
    }
    return "?";
}

inline uint32_t hashContactMixLocal(const void* data, size_t n, uint32_t seed = 0x9500EC76u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB1F55F21u; k = (k << 16) | (k >> 16); k *= 0x4F5D62E7u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xD7CD0FE8u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB1F55F21u; t = (t << 16) | (t >> 16); t *= 0x4F5D62E7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// InputVecSparse: 3-component vector helpers.
struct InputVecSparse { float x, y, z; };
inline InputVecSparse operator+(InputVecSparse a, InputVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVecSparse operator-(InputVecSparse a, InputVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVecSparse operator*(InputVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVecSparse a, InputVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVecSparse cross(InputVecSparse a, InputVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVecSparse a) { return std::sqrt(dot(a, a)); }
inline InputVecSparse normalize(InputVecSparse a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : InputVecSparse{0, 0, 0}; }
inline InputVecSparse lerp(InputVecSparse a, InputVecSparse b, float t) { return a + (b - a) * t; }

// HandleVecEx: 3-component vector helpers.
struct HandleVecEx { float x, y, z; };
inline HandleVecEx operator+(HandleVecEx a, HandleVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVecEx operator-(HandleVecEx a, HandleVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVecEx operator*(HandleVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVecEx a, HandleVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVecEx cross(HandleVecEx a, HandleVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVecEx a) { return std::sqrt(dot(a, a)); }
inline HandleVecEx normalize(HandleVecEx a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : HandleVecEx{0, 0, 0}; }
inline HandleVecEx lerp(HandleVecEx a, HandleVecEx b, float t) { return a + (b - a) * t; }

// GlyphVec: 3-component vector helpers.
struct GlyphVec { float x, y, z; };
inline GlyphVec operator+(GlyphVec a, GlyphVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline GlyphVec operator-(GlyphVec a, GlyphVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline GlyphVec operator*(GlyphVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(GlyphVec a, GlyphVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline GlyphVec cross(GlyphVec a, GlyphVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(GlyphVec a) { return std::sqrt(dot(a, a)); }
inline GlyphVec normalize(GlyphVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : GlyphVec{0, 0, 0}; }
inline GlyphVec lerp(GlyphVec a, GlyphVec b, float t) { return a + (b - a) * t; }

// GlyphRegistry: generation-counted resource handles for frame-graph passes.
struct HandleGlyphRegistry { uint32_t index : 22; uint32_t gen : 10; };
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

enum class FrameKindMt : uint16_t {
    Lost = 0,
    Static = 1,
    Acked = 2,
    Active = 6,
    Idle = 8,
    Sequenced = 5,
    Predicted = 24,
    Faded = 7,
    Kinematic = 32,
    Unreliable = 9,
    Duplicate = 10,
    Late = 11,
    None = 25,
    Interpolated = 52,
    Reliable = 14,
    Clean = 30,
    Shared = 64,
    Evicted = 68,
    Retired = 72,
    Resolved = 38,
    Staged = 40,
    Dirty = 42,
    Trigger = 44,
    OneShot = 23,
    Dynamic = 48,
    Closed = 50,
    Awake = 26,
    Sensor = 27,
    Sleeping = 56,
    Ready = 58,
    Visible = 31,
    Culled = 62,
    Draining = 65,
    Streaming = 33,
    Ducked = 69,
    Open = 35,
    Looping = 36
};
inline const char* toString(FrameKindMt v) {
    switch (v) {
        case FrameKindMt::Lost: return "Lost";
        case FrameKindMt::Static: return "Static";
        case FrameKindMt::Acked: return "Acked";
        case FrameKindMt::Active: return "Active";
        case FrameKindMt::Idle: return "Idle";
        case FrameKindMt::Sequenced: return "Sequenced";
        case FrameKindMt::Predicted: return "Predicted";
        case FrameKindMt::Faded: return "Faded";
        case FrameKindMt::Kinematic: return "Kinematic";
        case FrameKindMt::Unreliable: return "Unreliable";
        case FrameKindMt::Duplicate: return "Duplicate";
        case FrameKindMt::Late: return "Late";
        case FrameKindMt::None: return "None";
        case FrameKindMt::Interpolated: return "Interpolated";
        case FrameKindMt::Reliable: return "Reliable";
        case FrameKindMt::Clean: return "Clean";
        case FrameKindMt::Shared: return "Shared";
        case FrameKindMt::Evicted: return "Evicted";
        case FrameKindMt::Retired: return "Retired";
        case FrameKindMt::Resolved: return "Resolved";
        case FrameKindMt::Staged: return "Staged";
        case FrameKindMt::Dirty: return "Dirty";
        case FrameKindMt::Trigger: return "Trigger";
        case FrameKindMt::OneShot: return "OneShot";
        case FrameKindMt::Dynamic: return "Dynamic";
        case FrameKindMt::Closed: return "Closed";
        case FrameKindMt::Awake: return "Awake";
        case FrameKindMt::Sensor: return "Sensor";
        case FrameKindMt::Sleeping: return "Sleeping";
        case FrameKindMt::Ready: return "Ready";
        case FrameKindMt::Visible: return "Visible";
        case FrameKindMt::Culled: return "Culled";
        case FrameKindMt::Draining: return "Draining";
        case FrameKindMt::Streaming: return "Streaming";
        case FrameKindMt::Ducked: return "Ducked";
        case FrameKindMt::Open: return "Open";
        case FrameKindMt::Looping: return "Looping";
    }
    return "?";
}

} // namespace ath::render
