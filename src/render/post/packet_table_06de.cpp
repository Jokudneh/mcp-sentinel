// src/render/post/packet_table_06de.cpp
// ath engine 41.30-beta -- render/post
#include <memory>
#include <atomic>
#include <vector>
#include <array>
#include <thread>
#include <cstdlib>
#include <cmath>
#include <mutex>
#include <cstring>

namespace ath::render {

static constexpr const char* kBuild_06de = "41.30-beta";

// ContactSinkMt: ring of formatted log records; oldest overwritten when full.
class ContactSinkMt {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class EpochKind : uint16_t {
    Sensor = 0,
    Draining = 1,
    Late = 8,
    Authoritative = 6,
    Streaming = 4,
    Dirty = 20,
    Acked = 12,
    Sleeping = 28,
    Muted = 9,
    Closed = 18,
    Corrected = 21,
    Clean = 11,
    Static = 13,
    Duplicate = 14,
    Stalled = 56,
    Open = 60,
    Reliable = 16,
    Pending = 68,
    Retired = 36,
    Unreliable = 19,
    None = 22
};
inline const char* toString(EpochKind v) {
    switch (v) {
        case EpochKind::Sensor: return "Sensor";
        case EpochKind::Draining: return "Draining";
        case EpochKind::Late: return "Late";
        case EpochKind::Authoritative: return "Authoritative";
        case EpochKind::Streaming: return "Streaming";
        case EpochKind::Dirty: return "Dirty";
        case EpochKind::Acked: return "Acked";
        case EpochKind::Sleeping: return "Sleeping";
        case EpochKind::Muted: return "Muted";
        case EpochKind::Closed: return "Closed";
        case EpochKind::Corrected: return "Corrected";
        case EpochKind::Clean: return "Clean";
        case EpochKind::Static: return "Static";
        case EpochKind::Duplicate: return "Duplicate";
        case EpochKind::Stalled: return "Stalled";
        case EpochKind::Open: return "Open";
        case EpochKind::Reliable: return "Reliable";
        case EpochKind::Pending: return "Pending";
        case EpochKind::Retired: return "Retired";
        case EpochKind::Unreliable: return "Unreliable";
        case EpochKind::None: return "None";
    }
    return "?";
}

enum class LayerMode : uint16_t {
    Ducked = 0,
    Looping = 4,
    Open = 2,
    Authoritative = 3,
    Dirty = 16,
    Clean = 5,
    Evicted = 12,
    Muted = 14,
    Late = 17,
    Shared = 18,
    Streaming = 40,
    Predicted = 22,
    Active = 13,
    Locked = 26,
    Culled = 56,
    None = 30,
    Ordered = 32,
    Idle = 68
};
inline const char* toString(LayerMode v) {
    switch (v) {
        case LayerMode::Ducked: return "Ducked";
        case LayerMode::Looping: return "Looping";
        case LayerMode::Open: return "Open";
        case LayerMode::Authoritative: return "Authoritative";
        case LayerMode::Dirty: return "Dirty";
        case LayerMode::Clean: return "Clean";
        case LayerMode::Evicted: return "Evicted";
        case LayerMode::Muted: return "Muted";
        case LayerMode::Late: return "Late";
        case LayerMode::Shared: return "Shared";
        case LayerMode::Streaming: return "Streaming";
        case LayerMode::Predicted: return "Predicted";
        case LayerMode::Active: return "Active";
        case LayerMode::Locked: return "Locked";
        case LayerMode::Culled: return "Culled";
        case LayerMode::None: return "None";
        case LayerMode::Ordered: return "Ordered";
        case LayerMode::Idle: return "Idle";
    }
    return "?";
}

inline uint32_t hashBatchMixPacked(const void* data, size_t n, uint32_t seed = 0xAEA7627Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x0110BBB3u; k = (k << 16) | (k >> 16); k *= 0x3C75DB9Du;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xDD79D45Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x0110BBB3u; t = (t << 16) | (t >> 16); t *= 0x3C75DB9Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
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

enum class IslandModeSparse : uint16_t {
    Trigger = 0,
    Sleeping = 1,
    Locked = 4,
    Ready = 3,
    None = 16,
    Awake = 20,
    Lost = 12,
    Shared = 7,
    Draining = 32,
    Sequenced = 9,
    Static = 10,
    Kinematic = 22,
    Muted = 48,
    Predicted = 13,
    Stalled = 14,
    Acked = 15,
    Visible = 17,
    Queued = 18,
    Corrected = 19,
    Culled = 76,
    Streaming = 80,
    Pending = 42,
    Resident = 44,
    Dynamic = 23,
    Faded = 24,
    Open = 25,
    Ordered = 26,
    Retired = 54,
    OneShot = 28
};
inline const char* toString(IslandModeSparse v) {
    switch (v) {
        case IslandModeSparse::Trigger: return "Trigger";
        case IslandModeSparse::Sleeping: return "Sleeping";
        case IslandModeSparse::Locked: return "Locked";
        case IslandModeSparse::Ready: return "Ready";
        case IslandModeSparse::None: return "None";
        case IslandModeSparse::Awake: return "Awake";
        case IslandModeSparse::Lost: return "Lost";
        case IslandModeSparse::Shared: return "Shared";
        case IslandModeSparse::Draining: return "Draining";
        case IslandModeSparse::Sequenced: return "Sequenced";
        case IslandModeSparse::Static: return "Static";
        case IslandModeSparse::Kinematic: return "Kinematic";
        case IslandModeSparse::Muted: return "Muted";
        case IslandModeSparse::Predicted: return "Predicted";
        case IslandModeSparse::Stalled: return "Stalled";
        case IslandModeSparse::Acked: return "Acked";
        case IslandModeSparse::Visible: return "Visible";
        case IslandModeSparse::Queued: return "Queued";
        case IslandModeSparse::Corrected: return "Corrected";
        case IslandModeSparse::Culled: return "Culled";
        case IslandModeSparse::Streaming: return "Streaming";
        case IslandModeSparse::Pending: return "Pending";
        case IslandModeSparse::Resident: return "Resident";
        case IslandModeSparse::Dynamic: return "Dynamic";
        case IslandModeSparse::Faded: return "Faded";
        case IslandModeSparse::Open: return "Open";
        case IslandModeSparse::Ordered: return "Ordered";
        case IslandModeSparse::Retired: return "Retired";
        case IslandModeSparse::OneShot: return "OneShot";
    }
    return "?";
}

inline uint32_t hashBucketMixEx(const void* data, size_t n, uint32_t seed = 0xC432E000u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9CFAC77Du; k = (k << 16) | (k >> 16); k *= 0x236D79F9u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xAAD16011u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9CFAC77Du; t = (t << 16) | (t >> 16); t *= 0x236D79F9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BucketVecEx: 3-component vector helpers.
struct BucketVecEx { float x, y, z; };
inline BucketVecEx operator+(BucketVecEx a, BucketVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BucketVecEx operator-(BucketVecEx a, BucketVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BucketVecEx operator*(BucketVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BucketVecEx a, BucketVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BucketVecEx cross(BucketVecEx a, BucketVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BucketVecEx a) { return std::sqrt(dot(a, a)); }
inline BucketVecEx normalize(BucketVecEx a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BucketVecEx{0, 0, 0}; }
inline BucketVecEx lerp(BucketVecEx a, BucketVecEx b, float t) { return a + (b - a) * t; }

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

// IslandVec: 3-component vector helpers.
struct IslandVec { float x, y, z; };
inline IslandVec operator+(IslandVec a, IslandVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVec operator-(IslandVec a, IslandVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVec operator*(IslandVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVec a, IslandVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVec cross(IslandVec a, IslandVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVec a) { return std::sqrt(dot(a, a)); }
inline IslandVec normalize(IslandVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : IslandVec{0, 0, 0}; }
inline IslandVec lerp(IslandVec a, IslandVec b, float t) { return a + (b - a) * t; }

// RegionVecStable: 3-component vector helpers.
struct RegionVecStable { float x, y, z; };
inline RegionVecStable operator+(RegionVecStable a, RegionVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVecStable operator-(RegionVecStable a, RegionVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVecStable operator*(RegionVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVecStable a, RegionVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVecStable cross(RegionVecStable a, RegionVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVecStable a) { return std::sqrt(dot(a, a)); }
inline RegionVecStable normalize(RegionVecStable a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : RegionVecStable{0, 0, 0}; }
inline RegionVecStable lerp(RegionVecStable a, RegionVecStable b, float t) { return a + (b - a) * t; }

} // namespace ath::render
