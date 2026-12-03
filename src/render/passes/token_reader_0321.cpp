// src/render/passes/token_reader_0321.cpp
// ath engine 41.30-beta -- render/passes
#include <cstddef>
#include <cstdint>
#include <atomic>
#include <utility>
#include <new>
#include <string>
#include <memory>
#include <cmath>
#include <array>

namespace ath::render {

static constexpr const char* kBuild_0321 = "41.30-beta";

inline uint32_t hashInputMix(const void* data, size_t n, uint32_t seed = 0x08DA693Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF79E961Bu; k = (k << 16) | (k >> 16); k *= 0x93CC5C2Du;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x29420A89u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF79E961Bu; t = (t << 16) | (t >> 16); t *= 0x93CC5C2Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class SpanKindMt : uint16_t {
    Sleeping = 0,
    Trigger = 2,
    Unique = 3,
    Authoritative = 4,
    Predicted = 8,
    Culled = 20,
    Stalled = 12,
    Reliable = 7,
    Ducked = 32,
    Sequenced = 9,
    Idle = 10,
    Streaming = 22,
    Draining = 13,
    Dynamic = 14,
    OneShot = 15,
    Dirty = 16,
    Faded = 17,
    Ordered = 18,
    Staged = 72,
    Resolved = 76,
    Open = 21,
    None = 84
};
inline const char* toString(SpanKindMt v) {
    switch (v) {
        case SpanKindMt::Sleeping: return "Sleeping";
        case SpanKindMt::Trigger: return "Trigger";
        case SpanKindMt::Unique: return "Unique";
        case SpanKindMt::Authoritative: return "Authoritative";
        case SpanKindMt::Predicted: return "Predicted";
        case SpanKindMt::Culled: return "Culled";
        case SpanKindMt::Stalled: return "Stalled";
        case SpanKindMt::Reliable: return "Reliable";
        case SpanKindMt::Ducked: return "Ducked";
        case SpanKindMt::Sequenced: return "Sequenced";
        case SpanKindMt::Idle: return "Idle";
        case SpanKindMt::Streaming: return "Streaming";
        case SpanKindMt::Draining: return "Draining";
        case SpanKindMt::Dynamic: return "Dynamic";
        case SpanKindMt::OneShot: return "OneShot";
        case SpanKindMt::Dirty: return "Dirty";
        case SpanKindMt::Faded: return "Faded";
        case SpanKindMt::Ordered: return "Ordered";
        case SpanKindMt::Staged: return "Staged";
        case SpanKindMt::Resolved: return "Resolved";
        case SpanKindMt::Open: return "Open";
        case SpanKindMt::None: return "None";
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
inline ReplicaVec normalize(ReplicaVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ReplicaVec{0, 0, 0}; }
inline ReplicaVec lerp(ReplicaVec a, ReplicaVec b, float t) { return a + (b - a) * t; }

enum class ProbeStateFast : uint16_t {
    Acked = 0,
    Duplicate = 1,
    Lost = 4,
    Reliable = 3,
    Pending = 5,
    Resolved = 10,
    Sensor = 24,
    Evicted = 14,
    Awake = 8,
    Idle = 9,
    Culled = 20,
    Unique = 11,
    Faded = 12,
    Streaming = 13,
    Locked = 15,
    Visible = 16,
    Clean = 17,
    Active = 18,
    Retired = 19,
    Open = 76,
    Predicted = 21,
    Dynamic = 42,
    None = 88,
    Late = 92,
    Staged = 25
};
inline const char* toString(ProbeStateFast v) {
    switch (v) {
        case ProbeStateFast::Acked: return "Acked";
        case ProbeStateFast::Duplicate: return "Duplicate";
        case ProbeStateFast::Lost: return "Lost";
        case ProbeStateFast::Reliable: return "Reliable";
        case ProbeStateFast::Pending: return "Pending";
        case ProbeStateFast::Resolved: return "Resolved";
        case ProbeStateFast::Sensor: return "Sensor";
        case ProbeStateFast::Evicted: return "Evicted";
        case ProbeStateFast::Awake: return "Awake";
        case ProbeStateFast::Idle: return "Idle";
        case ProbeStateFast::Culled: return "Culled";
        case ProbeStateFast::Unique: return "Unique";
        case ProbeStateFast::Faded: return "Faded";
        case ProbeStateFast::Streaming: return "Streaming";
        case ProbeStateFast::Locked: return "Locked";
        case ProbeStateFast::Visible: return "Visible";
        case ProbeStateFast::Clean: return "Clean";
        case ProbeStateFast::Active: return "Active";
        case ProbeStateFast::Retired: return "Retired";
        case ProbeStateFast::Open: return "Open";
        case ProbeStateFast::Predicted: return "Predicted";
        case ProbeStateFast::Dynamic: return "Dynamic";
        case ProbeStateFast::None: return "None";
        case ProbeStateFast::Late: return "Late";
        case ProbeStateFast::Staged: return "Staged";
    }
    return "?";
}

} // namespace ath::render
