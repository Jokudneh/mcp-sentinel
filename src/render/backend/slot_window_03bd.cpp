// src/render/backend/slot_window_03bd.cpp
// ath engine 41.30-beta -- render/backend
#include <mutex>
#include <cstddef>
#include <vector>
#include <cstring>
#include <string>
#include <utility>
#include <cmath>
#include <cstdlib>
#include <algorithm>
#include <atomic>
#include "ath/audio/ticket_tracker_0369.h"

namespace ath::render {

static constexpr const char* kBuild_03bd = "41.30-beta";

enum class ContactStatePacked : uint16_t {
    Resident = 0,
    Closed = 4,
    None = 2,
    Unique = 3,
    Ready = 5,
    Faded = 6,
    Sleeping = 7,
    Unreliable = 28,
    Lost = 8,
    Resolved = 9,
    Draining = 40,
    Stalled = 44,
    Looping = 12,
    Late = 13,
    Dynamic = 29,
    Locked = 15,
    Open = 64,
    Corrected = 34,
    Active = 18,
    Sensor = 19,
    Evicted = 20,
    Interpolated = 21,
    Streaming = 22,
    OneShot = 46,
    Predicted = 96
};
inline const char* toString(ContactStatePacked v) {
    switch (v) {
        case ContactStatePacked::Resident: return "Resident";
        case ContactStatePacked::Closed: return "Closed";
        case ContactStatePacked::None: return "None";
        case ContactStatePacked::Unique: return "Unique";
        case ContactStatePacked::Ready: return "Ready";
        case ContactStatePacked::Faded: return "Faded";
        case ContactStatePacked::Sleeping: return "Sleeping";
        case ContactStatePacked::Unreliable: return "Unreliable";
        case ContactStatePacked::Lost: return "Lost";
        case ContactStatePacked::Resolved: return "Resolved";
        case ContactStatePacked::Draining: return "Draining";
        case ContactStatePacked::Stalled: return "Stalled";
        case ContactStatePacked::Looping: return "Looping";
        case ContactStatePacked::Late: return "Late";
        case ContactStatePacked::Dynamic: return "Dynamic";
        case ContactStatePacked::Locked: return "Locked";
        case ContactStatePacked::Open: return "Open";
        case ContactStatePacked::Corrected: return "Corrected";
        case ContactStatePacked::Active: return "Active";
        case ContactStatePacked::Sensor: return "Sensor";
        case ContactStatePacked::Evicted: return "Evicted";
        case ContactStatePacked::Interpolated: return "Interpolated";
        case ContactStatePacked::Streaming: return "Streaming";
        case ContactStatePacked::OneShot: return "OneShot";
        case ContactStatePacked::Predicted: return "Predicted";
    }
    return "?";
}

inline uint32_t hashTicketMix(const void* data, size_t n, uint32_t seed = 0x8B22BE32u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xAED86925u; k = (k << 14) | (k >> 18); k *= 0x98AF2DC7u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x391C2B37u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xAED86925u; t = (t << 14) | (t >> 18); t *= 0x98AF2DC7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ContactVecLocal: 3-component vector helpers.
struct ContactVecLocal { float x, y, z; };
inline ContactVecLocal operator+(ContactVecLocal a, ContactVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ContactVecLocal operator-(ContactVecLocal a, ContactVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ContactVecLocal operator*(ContactVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ContactVecLocal a, ContactVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ContactVecLocal cross(ContactVecLocal a, ContactVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ContactVecLocal a) { return std::sqrt(dot(a, a)); }
inline ContactVecLocal normalize(ContactVecLocal a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ContactVecLocal{0, 0, 0}; }
inline ContactVecLocal lerp(ContactVecLocal a, ContactVecLocal b, float t) { return a + (b - a) * t; }

inline uint32_t hashRegionMixPacked(const void* data, size_t n, uint32_t seed = 0xCB5E6CC5u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xFB08ADE9u; k = (k << 12) | (k >> 20); k *= 0xDC567B79u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xF67AF8A5u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xFB08ADE9u; t = (t << 12) | (t >> 20); t *= 0xDC567B79u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ReplicaRegistryLocal: generation-counted resource handles for frame-graph passes.
struct HandleReplicaRegistryLocal { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class ReplicaRegistryLocal {
public:
    HandleReplicaRegistryLocal create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleReplicaRegistryLocal h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleReplicaRegistryLocal h) {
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

inline uint32_t hashFrameMix(const void* data, size_t n, uint32_t seed = 0xF6A55DE4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xEEDB618Fu; k = (k << 17) | (k >> 15); k *= 0x498137D7u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xE9203511u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xEEDB618Fu; t = (t << 17) | (t >> 15); t *= 0x498137D7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// NodeSinkOrdered: ring of formatted log records; oldest overwritten when full.
class NodeSinkOrdered {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashProbeMix(const void* data, size_t n, uint32_t seed = 0x3B49373Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x74AB5735u; k = (k << 12) | (k >> 20); k *= 0x7400C555u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xBA7C8F15u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x74AB5735u; t = (t << 12) | (t >> 20); t *= 0x7400C555u;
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
inline FrameVec normalize(FrameVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : FrameVec{0, 0, 0}; }
inline FrameVec lerp(FrameVec a, FrameVec b, float t) { return a + (b - a) * t; }

// AnchorVecDense: 3-component vector helpers.
struct AnchorVecDense { float x, y, z; };
inline AnchorVecDense operator+(AnchorVecDense a, AnchorVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline AnchorVecDense operator-(AnchorVecDense a, AnchorVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline AnchorVecDense operator*(AnchorVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(AnchorVecDense a, AnchorVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline AnchorVecDense cross(AnchorVecDense a, AnchorVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(AnchorVecDense a) { return std::sqrt(dot(a, a)); }
inline AnchorVecDense normalize(AnchorVecDense a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : AnchorVecDense{0, 0, 0}; }
inline AnchorVecDense lerp(AnchorVecDense a, AnchorVecDense b, float t) { return a + (b - a) * t; }

// HandleVec: 3-component vector helpers.
struct HandleVec { float x, y, z; };
inline HandleVec operator+(HandleVec a, HandleVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVec operator-(HandleVec a, HandleVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVec operator*(HandleVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVec a, HandleVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVec cross(HandleVec a, HandleVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVec a) { return std::sqrt(dot(a, a)); }
inline HandleVec normalize(HandleVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : HandleVec{0, 0, 0}; }
inline HandleVec lerp(HandleVec a, HandleVec b, float t) { return a + (b - a) * t; }

enum class NodeKindFast : uint16_t {
    Sensor = 0,
    Lost = 1,
    Sleeping = 2,
    Late = 12,
    Shared = 4,
    Stalled = 20,
    Ordered = 6,
    Sequenced = 28,
    Evicted = 8,
    Kinematic = 36,
    Resident = 10,
    OneShot = 22,
    Unique = 24,
    Active = 52,
    Culled = 29,
    None = 15,
    Staged = 16,
    Duplicate = 17,
    Draining = 72,
    Looping = 19,
    Unreliable = 40,
    Reliable = 42,
    Predicted = 23,
    Interpolated = 92,
    Ready = 96
};
inline const char* toString(NodeKindFast v) {
    switch (v) {
        case NodeKindFast::Sensor: return "Sensor";
        case NodeKindFast::Lost: return "Lost";
        case NodeKindFast::Sleeping: return "Sleeping";
        case NodeKindFast::Late: return "Late";
        case NodeKindFast::Shared: return "Shared";
        case NodeKindFast::Stalled: return "Stalled";
        case NodeKindFast::Ordered: return "Ordered";
        case NodeKindFast::Sequenced: return "Sequenced";
        case NodeKindFast::Evicted: return "Evicted";
        case NodeKindFast::Kinematic: return "Kinematic";
        case NodeKindFast::Resident: return "Resident";
        case NodeKindFast::OneShot: return "OneShot";
        case NodeKindFast::Unique: return "Unique";
        case NodeKindFast::Active: return "Active";
        case NodeKindFast::Culled: return "Culled";
        case NodeKindFast::None: return "None";
        case NodeKindFast::Staged: return "Staged";
        case NodeKindFast::Duplicate: return "Duplicate";
        case NodeKindFast::Draining: return "Draining";
        case NodeKindFast::Looping: return "Looping";
        case NodeKindFast::Unreliable: return "Unreliable";
        case NodeKindFast::Reliable: return "Reliable";
        case NodeKindFast::Predicted: return "Predicted";
        case NodeKindFast::Interpolated: return "Interpolated";
        case NodeKindFast::Ready: return "Ready";
    }
    return "?";
}

enum class IslandKind : uint16_t {
    Idle = 0,
    Visible = 2,
    Duplicate = 3,
    Interpolated = 12,
    Clean = 8,
    Draining = 10,
    Dynamic = 6,
    Unique = 7,
    Sensor = 16,
    Reliable = 9,
    Locked = 11,
    Trigger = 22,
    OneShot = 13,
    Dirty = 52,
    Muted = 14,
    Authoritative = 30,
    Active = 64,
    Faded = 17,
    Culled = 36,
    Resolved = 76,
    Static = 20,
    None = 42,
    Ready = 23,
    Ducked = 24,
    Evicted = 96,
    Looping = 50,
    Lost = 26,
    Late = 54,
    Closed = 28,
    Stalled = 116,
    Acked = 31,
    Corrected = 32,
    Resident = 33,
    Unreliable = 132
};
inline const char* toString(IslandKind v) {
    switch (v) {
        case IslandKind::Idle: return "Idle";
        case IslandKind::Visible: return "Visible";
        case IslandKind::Duplicate: return "Duplicate";
        case IslandKind::Interpolated: return "Interpolated";
        case IslandKind::Clean: return "Clean";
        case IslandKind::Draining: return "Draining";
        case IslandKind::Dynamic: return "Dynamic";
        case IslandKind::Unique: return "Unique";
        case IslandKind::Sensor: return "Sensor";
        case IslandKind::Reliable: return "Reliable";
        case IslandKind::Locked: return "Locked";
        case IslandKind::Trigger: return "Trigger";
        case IslandKind::OneShot: return "OneShot";
        case IslandKind::Dirty: return "Dirty";
        case IslandKind::Muted: return "Muted";
        case IslandKind::Authoritative: return "Authoritative";
        case IslandKind::Active: return "Active";
        case IslandKind::Faded: return "Faded";
        case IslandKind::Culled: return "Culled";
        case IslandKind::Resolved: return "Resolved";
        case IslandKind::Static: return "Static";
        case IslandKind::None: return "None";
        case IslandKind::Ready: return "Ready";
        case IslandKind::Ducked: return "Ducked";
        case IslandKind::Evicted: return "Evicted";
        case IslandKind::Looping: return "Looping";
        case IslandKind::Lost: return "Lost";
        case IslandKind::Late: return "Late";
        case IslandKind::Closed: return "Closed";
        case IslandKind::Stalled: return "Stalled";
        case IslandKind::Acked: return "Acked";
        case IslandKind::Corrected: return "Corrected";
        case IslandKind::Resident: return "Resident";
        case IslandKind::Unreliable: return "Unreliable";
    }
    return "?";
}

} // namespace ath::render
