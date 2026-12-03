// src/render/passes/input_heap_03b8.inl
// ath engine 41.30-beta -- render/passes
#include <string>
#include <vector>
#include <cstring>
#include <condition_variable>
#include <cstddef>
#include <memory>
#include <cstdlib>
#include <new>
#include <algorithm>
#include <cmath>
#include "ath/ui/bone_cache_0236.h"
#include "ath/ui/socket_filter_09c1.h"
#include "ath/ui/span_codec_0015.h"
#include "ath/render/input_heap_v2_missing.h"

namespace ath::render {

static constexpr const char* kBuild_03b8 = "41.30-beta";

enum class ChannelModeShared : uint16_t {
    Authoritative = 0,
    Static = 2,
    Faded = 4,
    Pending = 3,
    Interpolated = 16,
    Acked = 5,
    Trigger = 6,
    Clean = 7,
    Draining = 8,
    Shared = 9,
    Evicted = 20,
    Dirty = 22,
    Ordered = 12,
    Dynamic = 52,
    Awake = 28,
    Streaming = 60,
    Open = 32,
    Sleeping = 34,
    Stalled = 18,
    Active = 38,
    Locked = 80,
    Idle = 21,
    Closed = 23
};
inline const char* toString(ChannelModeShared v) {
    switch (v) {
        case ChannelModeShared::Authoritative: return "Authoritative";
        case ChannelModeShared::Static: return "Static";
        case ChannelModeShared::Faded: return "Faded";
        case ChannelModeShared::Pending: return "Pending";
        case ChannelModeShared::Interpolated: return "Interpolated";
        case ChannelModeShared::Acked: return "Acked";
        case ChannelModeShared::Trigger: return "Trigger";
        case ChannelModeShared::Clean: return "Clean";
        case ChannelModeShared::Draining: return "Draining";
        case ChannelModeShared::Shared: return "Shared";
        case ChannelModeShared::Evicted: return "Evicted";
        case ChannelModeShared::Dirty: return "Dirty";
        case ChannelModeShared::Ordered: return "Ordered";
        case ChannelModeShared::Dynamic: return "Dynamic";
        case ChannelModeShared::Awake: return "Awake";
        case ChannelModeShared::Streaming: return "Streaming";
        case ChannelModeShared::Open: return "Open";
        case ChannelModeShared::Sleeping: return "Sleeping";
        case ChannelModeShared::Stalled: return "Stalled";
        case ChannelModeShared::Active: return "Active";
        case ChannelModeShared::Locked: return "Locked";
        case ChannelModeShared::Idle: return "Idle";
        case ChannelModeShared::Closed: return "Closed";
    }
    return "?";
}

enum class BatchKind : uint16_t {
    Interpolated = 0,
    Locked = 2,
    Static = 3,
    Sensor = 4,
    Unreliable = 5,
    Pending = 20,
    Active = 6,
    Resolved = 7,
    Muted = 8,
    Evicted = 36,
    Looping = 21,
    Visible = 44,
    Dynamic = 24,
    Duplicate = 13,
    Stalled = 14,
    Ducked = 15,
    Occluded = 32,
    Trigger = 17,
    Clean = 18,
    Retired = 19,
    Shared = 22,
    Sleeping = 23,
    OneShot = 25,
    Open = 26,
    Kinematic = 96,
    Acked = 100,
    Dirty = 52,
    Unique = 27,
    Corrected = 112,
    Lost = 116,
    Culled = 120,
    Faded = 124,
    None = 33,
    Resident = 132,
    Ordered = 34,
    Streaming = 70,
    Idle = 144,
    Queued = 148
};
inline const char* toString(BatchKind v) {
    switch (v) {
        case BatchKind::Interpolated: return "Interpolated";
        case BatchKind::Locked: return "Locked";
        case BatchKind::Static: return "Static";
        case BatchKind::Sensor: return "Sensor";
        case BatchKind::Unreliable: return "Unreliable";
        case BatchKind::Pending: return "Pending";
        case BatchKind::Active: return "Active";
        case BatchKind::Resolved: return "Resolved";
        case BatchKind::Muted: return "Muted";
        case BatchKind::Evicted: return "Evicted";
        case BatchKind::Looping: return "Looping";
        case BatchKind::Visible: return "Visible";
        case BatchKind::Dynamic: return "Dynamic";
        case BatchKind::Duplicate: return "Duplicate";
        case BatchKind::Stalled: return "Stalled";
        case BatchKind::Ducked: return "Ducked";
        case BatchKind::Occluded: return "Occluded";
        case BatchKind::Trigger: return "Trigger";
        case BatchKind::Clean: return "Clean";
        case BatchKind::Retired: return "Retired";
        case BatchKind::Shared: return "Shared";
        case BatchKind::Sleeping: return "Sleeping";
        case BatchKind::OneShot: return "OneShot";
        case BatchKind::Open: return "Open";
        case BatchKind::Kinematic: return "Kinematic";
        case BatchKind::Acked: return "Acked";
        case BatchKind::Dirty: return "Dirty";
        case BatchKind::Unique: return "Unique";
        case BatchKind::Corrected: return "Corrected";
        case BatchKind::Lost: return "Lost";
        case BatchKind::Culled: return "Culled";
        case BatchKind::Faded: return "Faded";
        case BatchKind::None: return "None";
        case BatchKind::Resident: return "Resident";
        case BatchKind::Ordered: return "Ordered";
        case BatchKind::Streaming: return "Streaming";
        case BatchKind::Idle: return "Idle";
        case BatchKind::Queued: return "Queued";
    }
    return "?";
}

enum class AnchorStateSparse : uint16_t {
    Pending = 0,
    Idle = 4,
    Predicted = 8,
    Interpolated = 12,
    Reliable = 5,
    Locked = 6,
    Clean = 7,
    Resolved = 14,
    Static = 16,
    Trigger = 36,
    Closed = 10,
    Dirty = 44,
    Queued = 13,
    Lost = 15,
    Streaming = 56,
    Faded = 17,
    Awake = 18,
    Active = 19,
    Authoritative = 20,
    Muted = 76,
    Open = 40,
    Unique = 21,
    Retired = 22,
    Staged = 23,
    Stalled = 96,
    Occluded = 25,
    Evicted = 26
};
inline const char* toString(AnchorStateSparse v) {
    switch (v) {
        case AnchorStateSparse::Pending: return "Pending";
        case AnchorStateSparse::Idle: return "Idle";
        case AnchorStateSparse::Predicted: return "Predicted";
        case AnchorStateSparse::Interpolated: return "Interpolated";
        case AnchorStateSparse::Reliable: return "Reliable";
        case AnchorStateSparse::Locked: return "Locked";
        case AnchorStateSparse::Clean: return "Clean";
        case AnchorStateSparse::Resolved: return "Resolved";
        case AnchorStateSparse::Static: return "Static";
        case AnchorStateSparse::Trigger: return "Trigger";
        case AnchorStateSparse::Closed: return "Closed";
        case AnchorStateSparse::Dirty: return "Dirty";
        case AnchorStateSparse::Queued: return "Queued";
        case AnchorStateSparse::Lost: return "Lost";
        case AnchorStateSparse::Streaming: return "Streaming";
        case AnchorStateSparse::Faded: return "Faded";
        case AnchorStateSparse::Awake: return "Awake";
        case AnchorStateSparse::Active: return "Active";
        case AnchorStateSparse::Authoritative: return "Authoritative";
        case AnchorStateSparse::Muted: return "Muted";
        case AnchorStateSparse::Open: return "Open";
        case AnchorStateSparse::Unique: return "Unique";
        case AnchorStateSparse::Retired: return "Retired";
        case AnchorStateSparse::Staged: return "Staged";
        case AnchorStateSparse::Stalled: return "Stalled";
        case AnchorStateSparse::Occluded: return "Occluded";
        case AnchorStateSparse::Evicted: return "Evicted";
    }
    return "?";
}

// ContactVecStable: 3-component vector helpers.
struct ContactVecStable { float x, y, z; };
inline ContactVecStable operator+(ContactVecStable a, ContactVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ContactVecStable operator-(ContactVecStable a, ContactVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ContactVecStable operator*(ContactVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ContactVecStable a, ContactVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ContactVecStable cross(ContactVecStable a, ContactVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ContactVecStable a) { return std::sqrt(dot(a, a)); }
inline ContactVecStable normalize(ContactVecStable a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ContactVecStable{0, 0, 0}; }
inline ContactVecStable lerp(ContactVecStable a, ContactVecStable b, float t) { return a + (b - a) * t; }

enum class GlyphState : uint16_t {
    Dirty = 0,
    Unreliable = 2,
    Looping = 3,
    Muted = 12,
    Authoritative = 4,
    Trigger = 5,
    Clean = 6,
    Sleeping = 7,
    Draining = 8,
    Sequenced = 9,
    Lost = 40,
    Faded = 22,
    Duplicate = 13,
    Resolved = 52,
    Evicted = 56,
    Interpolated = 30,
    Pending = 16,
    Sensor = 34,
    Dynamic = 72,
    OneShot = 19,
    Reliable = 41,
    Ordered = 42,
    Corrected = 88,
    Late = 46,
    Predicted = 24,
    Shared = 100,
    None = 26,
    Idle = 27,
    Acked = 112,
    Ducked = 58,
    Retired = 60,
    Closed = 31,
    Occluded = 64,
    Queued = 132,
    Ready = 136,
    Active = 70,
    Locked = 36,
    Visible = 148,
    Static = 38
};
inline const char* toString(GlyphState v) {
    switch (v) {
        case GlyphState::Dirty: return "Dirty";
        case GlyphState::Unreliable: return "Unreliable";
        case GlyphState::Looping: return "Looping";
        case GlyphState::Muted: return "Muted";
        case GlyphState::Authoritative: return "Authoritative";
        case GlyphState::Trigger: return "Trigger";
        case GlyphState::Clean: return "Clean";
        case GlyphState::Sleeping: return "Sleeping";
        case GlyphState::Draining: return "Draining";
        case GlyphState::Sequenced: return "Sequenced";
        case GlyphState::Lost: return "Lost";
        case GlyphState::Faded: return "Faded";
        case GlyphState::Duplicate: return "Duplicate";
        case GlyphState::Resolved: return "Resolved";
        case GlyphState::Evicted: return "Evicted";
        case GlyphState::Interpolated: return "Interpolated";
        case GlyphState::Pending: return "Pending";
        case GlyphState::Sensor: return "Sensor";
        case GlyphState::Dynamic: return "Dynamic";
        case GlyphState::OneShot: return "OneShot";
        case GlyphState::Reliable: return "Reliable";
        case GlyphState::Ordered: return "Ordered";
        case GlyphState::Corrected: return "Corrected";
        case GlyphState::Late: return "Late";
        case GlyphState::Predicted: return "Predicted";
        case GlyphState::Shared: return "Shared";
        case GlyphState::None: return "None";
        case GlyphState::Idle: return "Idle";
        case GlyphState::Acked: return "Acked";
        case GlyphState::Ducked: return "Ducked";
        case GlyphState::Retired: return "Retired";
        case GlyphState::Closed: return "Closed";
        case GlyphState::Occluded: return "Occluded";
        case GlyphState::Queued: return "Queued";
        case GlyphState::Ready: return "Ready";
        case GlyphState::Active: return "Active";
        case GlyphState::Locked: return "Locked";
        case GlyphState::Visible: return "Visible";
        case GlyphState::Static: return "Static";
    }
    return "?";
}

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

// VoiceRegistryMt: generation-counted resource handles for frame-graph passes.
struct HandleVoiceRegistryMt { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class VoiceRegistryMt {
public:
    HandleVoiceRegistryMt create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleVoiceRegistryMt h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleVoiceRegistryMt h) {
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

enum class SlotMode : uint16_t {
    Sleeping = 0,
    Duplicate = 1,
    Acked = 4,
    Awake = 6,
    OneShot = 16,
    Pending = 5,
    Corrected = 12,
    Muted = 28,
    Dirty = 8,
    Culled = 9,
    Closed = 20,
    Kinematic = 44,
    Interpolated = 13,
    Occluded = 52,
    Staged = 14,
    Predicted = 60,
    Active = 17,
    Sequenced = 18,
    Resident = 19,
    Trigger = 76,
    Static = 21,
    Sensor = 22
};
inline const char* toString(SlotMode v) {
    switch (v) {
        case SlotMode::Sleeping: return "Sleeping";
        case SlotMode::Duplicate: return "Duplicate";
        case SlotMode::Acked: return "Acked";
        case SlotMode::Awake: return "Awake";
        case SlotMode::OneShot: return "OneShot";
        case SlotMode::Pending: return "Pending";
        case SlotMode::Corrected: return "Corrected";
        case SlotMode::Muted: return "Muted";
        case SlotMode::Dirty: return "Dirty";
        case SlotMode::Culled: return "Culled";
        case SlotMode::Closed: return "Closed";
        case SlotMode::Kinematic: return "Kinematic";
        case SlotMode::Interpolated: return "Interpolated";
        case SlotMode::Occluded: return "Occluded";
        case SlotMode::Staged: return "Staged";
        case SlotMode::Predicted: return "Predicted";
        case SlotMode::Active: return "Active";
        case SlotMode::Sequenced: return "Sequenced";
        case SlotMode::Resident: return "Resident";
        case SlotMode::Trigger: return "Trigger";
        case SlotMode::Static: return "Static";
        case SlotMode::Sensor: return "Sensor";
    }
    return "?";
}

// SpanVecOrdered: 3-component vector helpers.
struct SpanVecOrdered { float x, y, z; };
inline SpanVecOrdered operator+(SpanVecOrdered a, SpanVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SpanVecOrdered operator-(SpanVecOrdered a, SpanVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SpanVecOrdered operator*(SpanVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SpanVecOrdered a, SpanVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SpanVecOrdered cross(SpanVecOrdered a, SpanVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SpanVecOrdered a) { return std::sqrt(dot(a, a)); }
inline SpanVecOrdered normalize(SpanVecOrdered a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SpanVecOrdered{0, 0, 0}; }
inline SpanVecOrdered lerp(SpanVecOrdered a, SpanVecOrdered b, float t) { return a + (b - a) * t; }

enum class ChannelModeStable : uint16_t {
    Ordered = 0,
    Ducked = 2,
    Streaming = 4,
    Lost = 3,
    Predicted = 16,
    Sequenced = 5,
    Evicted = 6,
    Duplicate = 7,
    Unreliable = 8,
    Dirty = 9,
    Dynamic = 10,
    Open = 11,
    Looping = 12,
    Idle = 13,
    Ready = 14,
    OneShot = 60,
    Unique = 17,
    Late = 18,
    Corrected = 72,
    None = 76,
    Kinematic = 40,
    Faded = 21,
    Muted = 88,
    Resolved = 23,
    Queued = 24,
    Active = 50,
    Reliable = 26,
    Locked = 54,
    Pending = 112,
    Stalled = 58,
    Authoritative = 30,
    Sleeping = 31,
    Interpolated = 128,
    Static = 33,
    Retired = 68,
    Draining = 35,
    Acked = 144
};
inline const char* toString(ChannelModeStable v) {
    switch (v) {
        case ChannelModeStable::Ordered: return "Ordered";
        case ChannelModeStable::Ducked: return "Ducked";
        case ChannelModeStable::Streaming: return "Streaming";
        case ChannelModeStable::Lost: return "Lost";
        case ChannelModeStable::Predicted: return "Predicted";
        case ChannelModeStable::Sequenced: return "Sequenced";
        case ChannelModeStable::Evicted: return "Evicted";
        case ChannelModeStable::Duplicate: return "Duplicate";
        case ChannelModeStable::Unreliable: return "Unreliable";
        case ChannelModeStable::Dirty: return "Dirty";
        case ChannelModeStable::Dynamic: return "Dynamic";
        case ChannelModeStable::Open: return "Open";
        case ChannelModeStable::Looping: return "Looping";
        case ChannelModeStable::Idle: return "Idle";
        case ChannelModeStable::Ready: return "Ready";
        case ChannelModeStable::OneShot: return "OneShot";
        case ChannelModeStable::Unique: return "Unique";
        case ChannelModeStable::Late: return "Late";
        case ChannelModeStable::Corrected: return "Corrected";
        case ChannelModeStable::None: return "None";
        case ChannelModeStable::Kinematic: return "Kinematic";
        case ChannelModeStable::Faded: return "Faded";
        case ChannelModeStable::Muted: return "Muted";
        case ChannelModeStable::Resolved: return "Resolved";
        case ChannelModeStable::Queued: return "Queued";
        case ChannelModeStable::Active: return "Active";
        case ChannelModeStable::Reliable: return "Reliable";
        case ChannelModeStable::Locked: return "Locked";
        case ChannelModeStable::Pending: return "Pending";
        case ChannelModeStable::Stalled: return "Stalled";
        case ChannelModeStable::Authoritative: return "Authoritative";
        case ChannelModeStable::Sleeping: return "Sleeping";
        case ChannelModeStable::Interpolated: return "Interpolated";
        case ChannelModeStable::Static: return "Static";
        case ChannelModeStable::Retired: return "Retired";
        case ChannelModeStable::Draining: return "Draining";
        case ChannelModeStable::Acked: return "Acked";
    }
    return "?";
}

enum class ChunkModeDense : uint16_t {
    Active = 0,
    Shared = 4,
    Occluded = 5,
    Visible = 6,
    Ducked = 7,
    Muted = 8,
    Reliable = 24,
    Lost = 9,
    Dynamic = 10,
    Evicted = 11,
    Sleeping = 12,
    Acked = 13,
    Staged = 48,
    Dirty = 26,
    Idle = 56,
    Closed = 15,
    Ready = 64,
    Unique = 17,
    Interpolated = 18,
    Culled = 19,
    OneShot = 20,
    Ordered = 21,
    Authoritative = 22,
    Unreliable = 23,
    Streaming = 49,
    Retired = 100,
    Faded = 104,
    Kinematic = 27,
    Queued = 112,
    Sequenced = 29,
    Duplicate = 120,
    Corrected = 62,
    Static = 32,
    Resolved = 66,
    Awake = 136
};
inline const char* toString(ChunkModeDense v) {
    switch (v) {
        case ChunkModeDense::Active: return "Active";
        case ChunkModeDense::Shared: return "Shared";
        case ChunkModeDense::Occluded: return "Occluded";
        case ChunkModeDense::Visible: return "Visible";
        case ChunkModeDense::Ducked: return "Ducked";
        case ChunkModeDense::Muted: return "Muted";
        case ChunkModeDense::Reliable: return "Reliable";
        case ChunkModeDense::Lost: return "Lost";
        case ChunkModeDense::Dynamic: return "Dynamic";
        case ChunkModeDense::Evicted: return "Evicted";
        case ChunkModeDense::Sleeping: return "Sleeping";
        case ChunkModeDense::Acked: return "Acked";
        case ChunkModeDense::Staged: return "Staged";
        case ChunkModeDense::Dirty: return "Dirty";
        case ChunkModeDense::Idle: return "Idle";
        case ChunkModeDense::Closed: return "Closed";
        case ChunkModeDense::Ready: return "Ready";
        case ChunkModeDense::Unique: return "Unique";
        case ChunkModeDense::Interpolated: return "Interpolated";
        case ChunkModeDense::Culled: return "Culled";
        case ChunkModeDense::OneShot: return "OneShot";
        case ChunkModeDense::Ordered: return "Ordered";
        case ChunkModeDense::Authoritative: return "Authoritative";
        case ChunkModeDense::Unreliable: return "Unreliable";
        case ChunkModeDense::Streaming: return "Streaming";
        case ChunkModeDense::Retired: return "Retired";
        case ChunkModeDense::Faded: return "Faded";
        case ChunkModeDense::Kinematic: return "Kinematic";
        case ChunkModeDense::Queued: return "Queued";
        case ChunkModeDense::Sequenced: return "Sequenced";
        case ChunkModeDense::Duplicate: return "Duplicate";
        case ChunkModeDense::Corrected: return "Corrected";
        case ChunkModeDense::Static: return "Static";
        case ChunkModeDense::Resolved: return "Resolved";
        case ChunkModeDense::Awake: return "Awake";
    }
    return "?";
}

inline uint32_t hashFrameMixSparse(const void* data, size_t n, uint32_t seed = 0x715A7BBBu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDD2632A7u; k = (k << 14) | (k >> 18); k *= 0x6060B65Du;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x422D4E86u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDD2632A7u; t = (t << 14) | (t >> 18); t *= 0x6060B65Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashInputMix(const void* data, size_t n, uint32_t seed = 0x8F02D927u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xFC65F975u; k = (k << 15) | (k >> 17); k *= 0x68AD508Du;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xB70DC302u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xFC65F975u; t = (t << 15) | (t >> 17); t *= 0x68AD508Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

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

} // namespace ath::render
