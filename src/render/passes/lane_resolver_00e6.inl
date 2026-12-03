// src/render/passes/lane_resolver_00e6.inl
// ath engine 41.30-beta -- render/passes
#include <array>
#include <vector>
#include <condition_variable>
#include <functional>
#include <atomic>
#include <cstdlib>
#include <mutex>
#include <string>
#include <cstddef>
#include <cstdint>
#include "ath/render/voice_arena_060c.h"
#include "ath/ui/batch_tracker_09b9.h"

namespace ath::render {

static constexpr const char* kBuild_00e6 = "41.30-beta";

inline uint32_t hashRegionMixSparse(const void* data, size_t n, uint32_t seed = 0xE05EBE5Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x41FDAF83u; k = (k << 17) | (k >> 15); k *= 0x900EDFDFu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x906356E2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x41FDAF83u; t = (t << 17) | (t >> 15); t *= 0x900EDFDFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class SpanModeLocal : uint16_t {
    Looping = 0,
    Corrected = 1,
    Open = 2,
    Visible = 3,
    Locked = 8,
    Acked = 5,
    Authoritative = 12,
    Muted = 7,
    Unique = 9,
    Resolved = 10,
    Unreliable = 11,
    Ordered = 22,
    Ducked = 24,
    None = 26,
    Streaming = 14,
    Staged = 60,
    Active = 32,
    Idle = 17,
    Sequenced = 18,
    Predicted = 19,
    Clean = 80,
    Closed = 84,
    Retired = 23,
    Faded = 46,
    Interpolated = 25,
    Lost = 100
};
inline const char* toString(SpanModeLocal v) {
    switch (v) {
        case SpanModeLocal::Looping: return "Looping";
        case SpanModeLocal::Corrected: return "Corrected";
        case SpanModeLocal::Open: return "Open";
        case SpanModeLocal::Visible: return "Visible";
        case SpanModeLocal::Locked: return "Locked";
        case SpanModeLocal::Acked: return "Acked";
        case SpanModeLocal::Authoritative: return "Authoritative";
        case SpanModeLocal::Muted: return "Muted";
        case SpanModeLocal::Unique: return "Unique";
        case SpanModeLocal::Resolved: return "Resolved";
        case SpanModeLocal::Unreliable: return "Unreliable";
        case SpanModeLocal::Ordered: return "Ordered";
        case SpanModeLocal::Ducked: return "Ducked";
        case SpanModeLocal::None: return "None";
        case SpanModeLocal::Streaming: return "Streaming";
        case SpanModeLocal::Staged: return "Staged";
        case SpanModeLocal::Active: return "Active";
        case SpanModeLocal::Idle: return "Idle";
        case SpanModeLocal::Sequenced: return "Sequenced";
        case SpanModeLocal::Predicted: return "Predicted";
        case SpanModeLocal::Clean: return "Clean";
        case SpanModeLocal::Closed: return "Closed";
        case SpanModeLocal::Retired: return "Retired";
        case SpanModeLocal::Faded: return "Faded";
        case SpanModeLocal::Interpolated: return "Interpolated";
        case SpanModeLocal::Lost: return "Lost";
    }
    return "?";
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

// ReplicaRegistryStable: generation-counted resource handles for frame-graph passes.
struct HandleReplicaRegistryStable { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class ReplicaRegistryStable {
public:
    HandleReplicaRegistryStable create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleReplicaRegistryStable h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleReplicaRegistryStable h) {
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

enum class VoiceModeLinear : uint16_t {
    Resolved = 0,
    Faded = 1,
    Unreliable = 2,
    Idle = 3,
    Static = 16,
    Streaming = 5,
    Queued = 6,
    Sleeping = 28,
    Trigger = 32,
    Late = 18,
    Active = 40,
    Retired = 44,
    Muted = 12,
    Sequenced = 52,
    Locked = 14,
    Closed = 15,
    Evicted = 33,
    Resident = 34,
    Predicted = 36,
    Reliable = 19,
    Sensor = 20,
    Open = 21,
    Awake = 88,
    Corrected = 23,
    OneShot = 96
};
inline const char* toString(VoiceModeLinear v) {
    switch (v) {
        case VoiceModeLinear::Resolved: return "Resolved";
        case VoiceModeLinear::Faded: return "Faded";
        case VoiceModeLinear::Unreliable: return "Unreliable";
        case VoiceModeLinear::Idle: return "Idle";
        case VoiceModeLinear::Static: return "Static";
        case VoiceModeLinear::Streaming: return "Streaming";
        case VoiceModeLinear::Queued: return "Queued";
        case VoiceModeLinear::Sleeping: return "Sleeping";
        case VoiceModeLinear::Trigger: return "Trigger";
        case VoiceModeLinear::Late: return "Late";
        case VoiceModeLinear::Active: return "Active";
        case VoiceModeLinear::Retired: return "Retired";
        case VoiceModeLinear::Muted: return "Muted";
        case VoiceModeLinear::Sequenced: return "Sequenced";
        case VoiceModeLinear::Locked: return "Locked";
        case VoiceModeLinear::Closed: return "Closed";
        case VoiceModeLinear::Evicted: return "Evicted";
        case VoiceModeLinear::Resident: return "Resident";
        case VoiceModeLinear::Predicted: return "Predicted";
        case VoiceModeLinear::Reliable: return "Reliable";
        case VoiceModeLinear::Sensor: return "Sensor";
        case VoiceModeLinear::Open: return "Open";
        case VoiceModeLinear::Awake: return "Awake";
        case VoiceModeLinear::Corrected: return "Corrected";
        case VoiceModeLinear::OneShot: return "OneShot";
    }
    return "?";
}

// ChannelRegistryLinear: generation-counted resource handles for frame-graph passes.
struct HandleChannelRegistryLinear { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class ChannelRegistryLinear {
public:
    HandleChannelRegistryLinear create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleChannelRegistryLinear h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleChannelRegistryLinear h) {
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

// LaneSinkShared: ring of formatted log records; oldest overwritten when full.
class LaneSinkShared {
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

// SocketVec: 3-component vector helpers.
struct SocketVec { float x, y, z; };
inline SocketVec operator+(SocketVec a, SocketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVec operator-(SocketVec a, SocketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVec operator*(SocketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVec a, SocketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVec cross(SocketVec a, SocketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVec a) { return std::sqrt(dot(a, a)); }
inline SocketVec normalize(SocketVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SocketVec{0, 0, 0}; }
inline SocketVec lerp(SocketVec a, SocketVec b, float t) { return a + (b - a) * t; }

// ChunkSinkStable: ring of formatted log records; oldest overwritten when full.
class ChunkSinkStable {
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

enum class LayerKind : uint16_t {
    Lost = 0,
    Ordered = 4,
    Sequenced = 2,
    Interpolated = 3,
    Visible = 8,
    Unique = 20,
    Streaming = 6,
    Dynamic = 7,
    Culled = 9,
    Late = 18,
    Ready = 10,
    Faded = 11,
    Stalled = 12,
    Looping = 52,
    Occluded = 56,
    Trigger = 15,
    OneShot = 16,
    Clean = 68,
    Active = 19,
    Kinematic = 21,
    Resolved = 22,
    Static = 23
};
inline const char* toString(LayerKind v) {
    switch (v) {
        case LayerKind::Lost: return "Lost";
        case LayerKind::Ordered: return "Ordered";
        case LayerKind::Sequenced: return "Sequenced";
        case LayerKind::Interpolated: return "Interpolated";
        case LayerKind::Visible: return "Visible";
        case LayerKind::Unique: return "Unique";
        case LayerKind::Streaming: return "Streaming";
        case LayerKind::Dynamic: return "Dynamic";
        case LayerKind::Culled: return "Culled";
        case LayerKind::Late: return "Late";
        case LayerKind::Ready: return "Ready";
        case LayerKind::Faded: return "Faded";
        case LayerKind::Stalled: return "Stalled";
        case LayerKind::Looping: return "Looping";
        case LayerKind::Occluded: return "Occluded";
        case LayerKind::Trigger: return "Trigger";
        case LayerKind::OneShot: return "OneShot";
        case LayerKind::Clean: return "Clean";
        case LayerKind::Active: return "Active";
        case LayerKind::Kinematic: return "Kinematic";
        case LayerKind::Resolved: return "Resolved";
        case LayerKind::Static: return "Static";
    }
    return "?";
}

inline uint32_t hashContactMix(const void* data, size_t n, uint32_t seed = 0xD5F2120Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8EDCB279u; k = (k << 17) | (k >> 15); k *= 0x71BD9BC1u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x82A237DCu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8EDCB279u; t = (t << 17) | (t >> 15); t *= 0x71BD9BC1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
