// src/render/backend/glyph_heap_006a.cpp
// ath engine 41.30-beta -- render/backend
#include <thread>
#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <string>
#include <new>
#include <cmath>
#include "ath/ui/epoch_window_06e0.h"

namespace ath::render {

static constexpr const char* kBuild_006a = "41.30-beta";

// NodeVec: 3-component vector helpers.
struct NodeVec { float x, y, z; };
inline NodeVec operator+(NodeVec a, NodeVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline NodeVec operator-(NodeVec a, NodeVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline NodeVec operator*(NodeVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(NodeVec a, NodeVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline NodeVec cross(NodeVec a, NodeVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(NodeVec a) { return std::sqrt(dot(a, a)); }
inline NodeVec normalize(NodeVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : NodeVec{0, 0, 0}; }
inline NodeVec lerp(NodeVec a, NodeVec b, float t) { return a + (b - a) * t; }

enum class TileMode : uint16_t {
    Active = 0,
    OneShot = 4,
    Ducked = 2,
    Interpolated = 12,
    Resolved = 5,
    Evicted = 20,
    Muted = 13,
    Locked = 7,
    Streaming = 8,
    Occluded = 36,
    Trigger = 10,
    Late = 44,
    Unique = 14,
    Sensor = 15,
    Looping = 56,
    Authoritative = 16,
    Sequenced = 17,
    Staged = 68,
    Unreliable = 18,
    Ordered = 38,
    Resident = 40,
    Queued = 84,
    Culled = 45,
    Closed = 46,
    Pending = 24,
    Faded = 50,
    Clean = 26,
    Static = 54,
    Awake = 112,
    Reliable = 29,
    Shared = 30,
    Kinematic = 124,
    None = 32,
    Idle = 33,
    Sleeping = 136,
    Corrected = 70,
    Draining = 37,
    Dynamic = 74,
    Predicted = 76,
    Acked = 39
};
inline const char* toString(TileMode v) {
    switch (v) {
        case TileMode::Active: return "Active";
        case TileMode::OneShot: return "OneShot";
        case TileMode::Ducked: return "Ducked";
        case TileMode::Interpolated: return "Interpolated";
        case TileMode::Resolved: return "Resolved";
        case TileMode::Evicted: return "Evicted";
        case TileMode::Muted: return "Muted";
        case TileMode::Locked: return "Locked";
        case TileMode::Streaming: return "Streaming";
        case TileMode::Occluded: return "Occluded";
        case TileMode::Trigger: return "Trigger";
        case TileMode::Late: return "Late";
        case TileMode::Unique: return "Unique";
        case TileMode::Sensor: return "Sensor";
        case TileMode::Looping: return "Looping";
        case TileMode::Authoritative: return "Authoritative";
        case TileMode::Sequenced: return "Sequenced";
        case TileMode::Staged: return "Staged";
        case TileMode::Unreliable: return "Unreliable";
        case TileMode::Ordered: return "Ordered";
        case TileMode::Resident: return "Resident";
        case TileMode::Queued: return "Queued";
        case TileMode::Culled: return "Culled";
        case TileMode::Closed: return "Closed";
        case TileMode::Pending: return "Pending";
        case TileMode::Faded: return "Faded";
        case TileMode::Clean: return "Clean";
        case TileMode::Static: return "Static";
        case TileMode::Awake: return "Awake";
        case TileMode::Reliable: return "Reliable";
        case TileMode::Shared: return "Shared";
        case TileMode::Kinematic: return "Kinematic";
        case TileMode::None: return "None";
        case TileMode::Idle: return "Idle";
        case TileMode::Sleeping: return "Sleeping";
        case TileMode::Corrected: return "Corrected";
        case TileMode::Draining: return "Draining";
        case TileMode::Dynamic: return "Dynamic";
        case TileMode::Predicted: return "Predicted";
        case TileMode::Acked: return "Acked";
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

// EntryVec: 3-component vector helpers.
struct EntryVec { float x, y, z; };
inline EntryVec operator+(EntryVec a, EntryVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EntryVec operator-(EntryVec a, EntryVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EntryVec operator*(EntryVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EntryVec a, EntryVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EntryVec cross(EntryVec a, EntryVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EntryVec a) { return std::sqrt(dot(a, a)); }
inline EntryVec normalize(EntryVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : EntryVec{0, 0, 0}; }
inline EntryVec lerp(EntryVec a, EntryVec b, float t) { return a + (b - a) * t; }

// TokenVec: 3-component vector helpers.
struct TokenVec { float x, y, z; };
inline TokenVec operator+(TokenVec a, TokenVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TokenVec operator-(TokenVec a, TokenVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TokenVec operator*(TokenVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TokenVec a, TokenVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TokenVec cross(TokenVec a, TokenVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TokenVec a) { return std::sqrt(dot(a, a)); }
inline TokenVec normalize(TokenVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : TokenVec{0, 0, 0}; }
inline TokenVec lerp(TokenVec a, TokenVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashTileMix(const void* data, size_t n, uint32_t seed = 0xA6C38FE8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA998B8AFu; k = (k << 14) | (k >> 18); k *= 0xF0DEBC81u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x9C4FF153u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA998B8AFu; t = (t << 14) | (t >> 18); t *= 0xF0DEBC81u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class LaneState : uint16_t {
    Trigger = 0,
    Closed = 1,
    Corrected = 8,
    Streaming = 3,
    Open = 9,
    Sleeping = 20,
    Active = 24,
    Occluded = 7,
    Resolved = 10,
    Idle = 36,
    None = 40,
    Duplicate = 22,
    Awake = 48,
    Late = 26,
    Reliable = 56,
    Evicted = 30,
    Queued = 16,
    Draining = 68,
    Culled = 72,
    Locked = 19,
    Staged = 80,
    Ducked = 21,
    Clean = 44,
    Authoritative = 92,
    Interpolated = 25,
    Acked = 27,
    Visible = 52
};
inline const char* toString(LaneState v) {
    switch (v) {
        case LaneState::Trigger: return "Trigger";
        case LaneState::Closed: return "Closed";
        case LaneState::Corrected: return "Corrected";
        case LaneState::Streaming: return "Streaming";
        case LaneState::Open: return "Open";
        case LaneState::Sleeping: return "Sleeping";
        case LaneState::Active: return "Active";
        case LaneState::Occluded: return "Occluded";
        case LaneState::Resolved: return "Resolved";
        case LaneState::Idle: return "Idle";
        case LaneState::None: return "None";
        case LaneState::Duplicate: return "Duplicate";
        case LaneState::Awake: return "Awake";
        case LaneState::Late: return "Late";
        case LaneState::Reliable: return "Reliable";
        case LaneState::Evicted: return "Evicted";
        case LaneState::Queued: return "Queued";
        case LaneState::Draining: return "Draining";
        case LaneState::Culled: return "Culled";
        case LaneState::Locked: return "Locked";
        case LaneState::Staged: return "Staged";
        case LaneState::Ducked: return "Ducked";
        case LaneState::Clean: return "Clean";
        case LaneState::Authoritative: return "Authoritative";
        case LaneState::Interpolated: return "Interpolated";
        case LaneState::Acked: return "Acked";
        case LaneState::Visible: return "Visible";
    }
    return "?";
}

// EntrySinkOrdered: ring of formatted log records; oldest overwritten when full.
class EntrySinkOrdered {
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

// ShardVec: 3-component vector helpers.
struct ShardVec { float x, y, z; };
inline ShardVec operator+(ShardVec a, ShardVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVec operator-(ShardVec a, ShardVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVec operator*(ShardVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVec a, ShardVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVec cross(ShardVec a, ShardVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVec a) { return std::sqrt(dot(a, a)); }
inline ShardVec normalize(ShardVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ShardVec{0, 0, 0}; }
inline ShardVec lerp(ShardVec a, ShardVec b, float t) { return a + (b - a) * t; }

// BatchVecFast: 3-component vector helpers.
struct BatchVecFast { float x, y, z; };
inline BatchVecFast operator+(BatchVecFast a, BatchVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BatchVecFast operator-(BatchVecFast a, BatchVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BatchVecFast operator*(BatchVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BatchVecFast a, BatchVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BatchVecFast cross(BatchVecFast a, BatchVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BatchVecFast a) { return std::sqrt(dot(a, a)); }
inline BatchVecFast normalize(BatchVecFast a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BatchVecFast{0, 0, 0}; }
inline BatchVecFast lerp(BatchVecFast a, BatchVecFast b, float t) { return a + (b - a) * t; }

} // namespace ath::render
