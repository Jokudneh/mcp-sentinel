// src/render/passes/token_resolver_0215.cpp
// ath engine 41.30-beta -- render/passes
#include <mutex>
#include <string>
#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cmath>
#include "ath/render/shard_store_00be.h"

namespace ath::render {

static constexpr const char* kBuild_0215 = "41.30-beta";

enum class VoiceModeLite : uint16_t {
    Muted = 0,
    Open = 4,
    Streaming = 2,
    Sensor = 12,
    Retired = 5,
    Dynamic = 10,
    Locked = 24,
    Shared = 7,
    Idle = 8,
    Staged = 9,
    OneShot = 11,
    Looping = 22,
    Resolved = 25,
    Authoritative = 13,
    Unique = 28,
    Static = 30,
    Dirty = 64,
    Active = 17,
    Clean = 72,
    Reliable = 19,
    Evicted = 80,
    Visible = 21,
    Ducked = 88,
    Stalled = 46,
    Sleeping = 48,
    None = 26,
    Interpolated = 27,
    Draining = 54,
    Trigger = 112,
    Duplicate = 29,
    Kinematic = 120,
    Occluded = 124,
    Faded = 32,
    Awake = 132,
    Resident = 34,
    Unreliable = 70,
    Lost = 36
};
inline const char* toString(VoiceModeLite v) {
    switch (v) {
        case VoiceModeLite::Muted: return "Muted";
        case VoiceModeLite::Open: return "Open";
        case VoiceModeLite::Streaming: return "Streaming";
        case VoiceModeLite::Sensor: return "Sensor";
        case VoiceModeLite::Retired: return "Retired";
        case VoiceModeLite::Dynamic: return "Dynamic";
        case VoiceModeLite::Locked: return "Locked";
        case VoiceModeLite::Shared: return "Shared";
        case VoiceModeLite::Idle: return "Idle";
        case VoiceModeLite::Staged: return "Staged";
        case VoiceModeLite::OneShot: return "OneShot";
        case VoiceModeLite::Looping: return "Looping";
        case VoiceModeLite::Resolved: return "Resolved";
        case VoiceModeLite::Authoritative: return "Authoritative";
        case VoiceModeLite::Unique: return "Unique";
        case VoiceModeLite::Static: return "Static";
        case VoiceModeLite::Dirty: return "Dirty";
        case VoiceModeLite::Active: return "Active";
        case VoiceModeLite::Clean: return "Clean";
        case VoiceModeLite::Reliable: return "Reliable";
        case VoiceModeLite::Evicted: return "Evicted";
        case VoiceModeLite::Visible: return "Visible";
        case VoiceModeLite::Ducked: return "Ducked";
        case VoiceModeLite::Stalled: return "Stalled";
        case VoiceModeLite::Sleeping: return "Sleeping";
        case VoiceModeLite::None: return "None";
        case VoiceModeLite::Interpolated: return "Interpolated";
        case VoiceModeLite::Draining: return "Draining";
        case VoiceModeLite::Trigger: return "Trigger";
        case VoiceModeLite::Duplicate: return "Duplicate";
        case VoiceModeLite::Kinematic: return "Kinematic";
        case VoiceModeLite::Occluded: return "Occluded";
        case VoiceModeLite::Faded: return "Faded";
        case VoiceModeLite::Awake: return "Awake";
        case VoiceModeLite::Resident: return "Resident";
        case VoiceModeLite::Unreliable: return "Unreliable";
        case VoiceModeLite::Lost: return "Lost";
    }
    return "?";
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

// CellVecLocal: 3-component vector helpers.
struct CellVecLocal { float x, y, z; };
inline CellVecLocal operator+(CellVecLocal a, CellVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVecLocal operator-(CellVecLocal a, CellVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVecLocal operator*(CellVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVecLocal a, CellVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVecLocal cross(CellVecLocal a, CellVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVecLocal a) { return std::sqrt(dot(a, a)); }
inline CellVecLocal normalize(CellVecLocal a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : CellVecLocal{0, 0, 0}; }
inline CellVecLocal lerp(CellVecLocal a, CellVecLocal b, float t) { return a + (b - a) * t; }

// NodeVecDense: 3-component vector helpers.
struct NodeVecDense { float x, y, z; };
inline NodeVecDense operator+(NodeVecDense a, NodeVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline NodeVecDense operator-(NodeVecDense a, NodeVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline NodeVecDense operator*(NodeVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(NodeVecDense a, NodeVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline NodeVecDense cross(NodeVecDense a, NodeVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(NodeVecDense a) { return std::sqrt(dot(a, a)); }
inline NodeVecDense normalize(NodeVecDense a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : NodeVecDense{0, 0, 0}; }
inline NodeVecDense lerp(NodeVecDense a, NodeVecDense b, float t) { return a + (b - a) * t; }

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

// FenceSinkShared: ring of formatted log records; oldest overwritten when full.
class FenceSinkShared {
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

enum class EpochModeLinear : uint16_t {
    Queued = 0,
    Unreliable = 4,
    Locked = 8,
    Staged = 3,
    Lost = 9,
    Open = 10,
    Ready = 6,
    Draining = 14,
    Trigger = 11,
    Ordered = 36,
    Muted = 12,
    Clean = 13,
    Sequenced = 24
};
inline const char* toString(EpochModeLinear v) {
    switch (v) {
        case EpochModeLinear::Queued: return "Queued";
        case EpochModeLinear::Unreliable: return "Unreliable";
        case EpochModeLinear::Locked: return "Locked";
        case EpochModeLinear::Staged: return "Staged";
        case EpochModeLinear::Lost: return "Lost";
        case EpochModeLinear::Open: return "Open";
        case EpochModeLinear::Ready: return "Ready";
        case EpochModeLinear::Draining: return "Draining";
        case EpochModeLinear::Trigger: return "Trigger";
        case EpochModeLinear::Ordered: return "Ordered";
        case EpochModeLinear::Muted: return "Muted";
        case EpochModeLinear::Clean: return "Clean";
        case EpochModeLinear::Sequenced: return "Sequenced";
    }
    return "?";
}

enum class ShardKind : uint16_t {
    Sequenced = 0,
    Reliable = 1,
    Awake = 2,
    Trigger = 12,
    Ordered = 4,
    Muted = 20,
    Queued = 13,
    Acked = 28,
    Closed = 8,
    Dirty = 9,
    Staged = 40,
    Static = 44,
    Locked = 14,
    Ducked = 15,
    Dynamic = 16,
    Idle = 60,
    Shared = 32,
    Culled = 34,
    Pending = 18,
    Faded = 76,
    OneShot = 21,
    Occluded = 22,
    Evicted = 45,
    Late = 23,
    Sleeping = 24,
    Lost = 100,
    Kinematic = 26,
    Unique = 108,
    Predicted = 29,
    Clean = 58,
    Draining = 61,
    Open = 31,
    Active = 33,
    None = 35,
    Resolved = 36,
    Stalled = 70,
    Interpolated = 37,
    Duplicate = 38,
    Looping = 77,
    Retired = 156
};
inline const char* toString(ShardKind v) {
    switch (v) {
        case ShardKind::Sequenced: return "Sequenced";
        case ShardKind::Reliable: return "Reliable";
        case ShardKind::Awake: return "Awake";
        case ShardKind::Trigger: return "Trigger";
        case ShardKind::Ordered: return "Ordered";
        case ShardKind::Muted: return "Muted";
        case ShardKind::Queued: return "Queued";
        case ShardKind::Acked: return "Acked";
        case ShardKind::Closed: return "Closed";
        case ShardKind::Dirty: return "Dirty";
        case ShardKind::Staged: return "Staged";
        case ShardKind::Static: return "Static";
        case ShardKind::Locked: return "Locked";
        case ShardKind::Ducked: return "Ducked";
        case ShardKind::Dynamic: return "Dynamic";
        case ShardKind::Idle: return "Idle";
        case ShardKind::Shared: return "Shared";
        case ShardKind::Culled: return "Culled";
        case ShardKind::Pending: return "Pending";
        case ShardKind::Faded: return "Faded";
        case ShardKind::OneShot: return "OneShot";
        case ShardKind::Occluded: return "Occluded";
        case ShardKind::Evicted: return "Evicted";
        case ShardKind::Late: return "Late";
        case ShardKind::Sleeping: return "Sleeping";
        case ShardKind::Lost: return "Lost";
        case ShardKind::Kinematic: return "Kinematic";
        case ShardKind::Unique: return "Unique";
        case ShardKind::Predicted: return "Predicted";
        case ShardKind::Clean: return "Clean";
        case ShardKind::Draining: return "Draining";
        case ShardKind::Open: return "Open";
        case ShardKind::Active: return "Active";
        case ShardKind::None: return "None";
        case ShardKind::Resolved: return "Resolved";
        case ShardKind::Stalled: return "Stalled";
        case ShardKind::Interpolated: return "Interpolated";
        case ShardKind::Duplicate: return "Duplicate";
        case ShardKind::Looping: return "Looping";
        case ShardKind::Retired: return "Retired";
    }
    return "?";
}

enum class SpanStateEx : uint16_t {
    Static = 0,
    None = 1,
    Culled = 2,
    Kinematic = 3,
    Authoritative = 4,
    Retired = 5,
    Duplicate = 24,
    Trigger = 28,
    Idle = 32,
    Unique = 9,
    Ducked = 10,
    Acked = 11,
    Pending = 25,
    Late = 13,
    Looping = 14,
    Staged = 15,
    Reliable = 16,
    Draining = 17,
    Locked = 36,
    Resolved = 19,
    OneShot = 40,
    Ordered = 84,
    Unreliable = 44,
    Evicted = 23,
    Sequenced = 48,
    Streaming = 26,
    Shared = 104,
    Interpolated = 54,
    Awake = 29,
    Lost = 30,
    Faded = 31,
    Resident = 33,
    Active = 34
};
inline const char* toString(SpanStateEx v) {
    switch (v) {
        case SpanStateEx::Static: return "Static";
        case SpanStateEx::None: return "None";
        case SpanStateEx::Culled: return "Culled";
        case SpanStateEx::Kinematic: return "Kinematic";
        case SpanStateEx::Authoritative: return "Authoritative";
        case SpanStateEx::Retired: return "Retired";
        case SpanStateEx::Duplicate: return "Duplicate";
        case SpanStateEx::Trigger: return "Trigger";
        case SpanStateEx::Idle: return "Idle";
        case SpanStateEx::Unique: return "Unique";
        case SpanStateEx::Ducked: return "Ducked";
        case SpanStateEx::Acked: return "Acked";
        case SpanStateEx::Pending: return "Pending";
        case SpanStateEx::Late: return "Late";
        case SpanStateEx::Looping: return "Looping";
        case SpanStateEx::Staged: return "Staged";
        case SpanStateEx::Reliable: return "Reliable";
        case SpanStateEx::Draining: return "Draining";
        case SpanStateEx::Locked: return "Locked";
        case SpanStateEx::Resolved: return "Resolved";
        case SpanStateEx::OneShot: return "OneShot";
        case SpanStateEx::Ordered: return "Ordered";
        case SpanStateEx::Unreliable: return "Unreliable";
        case SpanStateEx::Evicted: return "Evicted";
        case SpanStateEx::Sequenced: return "Sequenced";
        case SpanStateEx::Streaming: return "Streaming";
        case SpanStateEx::Shared: return "Shared";
        case SpanStateEx::Interpolated: return "Interpolated";
        case SpanStateEx::Awake: return "Awake";
        case SpanStateEx::Lost: return "Lost";
        case SpanStateEx::Faded: return "Faded";
        case SpanStateEx::Resident: return "Resident";
        case SpanStateEx::Active: return "Active";
    }
    return "?";
}

// SlotRegistry: generation-counted resource handles for frame-graph passes.
struct HandleSlotRegistry { uint32_t index : 22; uint32_t gen : 8; };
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

inline uint32_t hashShardMix(const void* data, size_t n, uint32_t seed = 0xF130FD66u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB5A32A75u; k = (k << 15) | (k >> 17); k *= 0x02F365F5u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x6F9CCCF0u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB5A32A75u; t = (t << 15) | (t >> 17); t *= 0x02F365F5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TicketVec: 3-component vector helpers.
struct TicketVec { float x, y, z; };
inline TicketVec operator+(TicketVec a, TicketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TicketVec operator-(TicketVec a, TicketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TicketVec operator*(TicketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TicketVec a, TicketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TicketVec cross(TicketVec a, TicketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TicketVec a) { return std::sqrt(dot(a, a)); }
inline TicketVec normalize(TicketVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : TicketVec{0, 0, 0}; }
inline TicketVec lerp(TicketVec a, TicketVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashSpanMixLocal(const void* data, size_t n, uint32_t seed = 0x22AC21B2u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDB34EEFFu; k = (k << 16) | (k >> 16); k *= 0x3F19B571u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x5584D3DDu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDB34EEFFu; t = (t << 16) | (t >> 16); t *= 0x3F19B571u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EpochVecEx: 3-component vector helpers.
struct EpochVecEx { float x, y, z; };
inline EpochVecEx operator+(EpochVecEx a, EpochVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EpochVecEx operator-(EpochVecEx a, EpochVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EpochVecEx operator*(EpochVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EpochVecEx a, EpochVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EpochVecEx cross(EpochVecEx a, EpochVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EpochVecEx a) { return std::sqrt(dot(a, a)); }
inline EpochVecEx normalize(EpochVecEx a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : EpochVecEx{0, 0, 0}; }
inline EpochVecEx lerp(EpochVecEx a, EpochVecEx b, float t) { return a + (b - a) * t; }

enum class TicketKindMt : uint16_t {
    Sleeping = 0,
    Pending = 1,
    Visible = 4,
    Open = 6,
    Trigger = 5,
    Idle = 7,
    Awake = 8,
    Queued = 14,
    Muted = 32,
    Stalled = 36,
    Shared = 10,
    Lost = 11,
    Reliable = 12,
    Predicted = 52,
    Looping = 56,
    Draining = 15,
    Sensor = 16,
    Closed = 34,
    Kinematic = 37,
    Staged = 76,
    Resolved = 20,
    Duplicate = 84,
    Dynamic = 22,
    Active = 92,
    Acked = 96,
    OneShot = 25,
    Sequenced = 26,
    Ordered = 54,
    Occluded = 112,
    Unique = 29,
    Evicted = 120,
    Dirty = 124,
    Authoritative = 64,
    Streaming = 33,
    Faded = 68
};
inline const char* toString(TicketKindMt v) {
    switch (v) {
        case TicketKindMt::Sleeping: return "Sleeping";
        case TicketKindMt::Pending: return "Pending";
        case TicketKindMt::Visible: return "Visible";
        case TicketKindMt::Open: return "Open";
        case TicketKindMt::Trigger: return "Trigger";
        case TicketKindMt::Idle: return "Idle";
        case TicketKindMt::Awake: return "Awake";
        case TicketKindMt::Queued: return "Queued";
        case TicketKindMt::Muted: return "Muted";
        case TicketKindMt::Stalled: return "Stalled";
        case TicketKindMt::Shared: return "Shared";
        case TicketKindMt::Lost: return "Lost";
        case TicketKindMt::Reliable: return "Reliable";
        case TicketKindMt::Predicted: return "Predicted";
        case TicketKindMt::Looping: return "Looping";
        case TicketKindMt::Draining: return "Draining";
        case TicketKindMt::Sensor: return "Sensor";
        case TicketKindMt::Closed: return "Closed";
        case TicketKindMt::Kinematic: return "Kinematic";
        case TicketKindMt::Staged: return "Staged";
        case TicketKindMt::Resolved: return "Resolved";
        case TicketKindMt::Duplicate: return "Duplicate";
        case TicketKindMt::Dynamic: return "Dynamic";
        case TicketKindMt::Active: return "Active";
        case TicketKindMt::Acked: return "Acked";
        case TicketKindMt::OneShot: return "OneShot";
        case TicketKindMt::Sequenced: return "Sequenced";
        case TicketKindMt::Ordered: return "Ordered";
        case TicketKindMt::Occluded: return "Occluded";
        case TicketKindMt::Unique: return "Unique";
        case TicketKindMt::Evicted: return "Evicted";
        case TicketKindMt::Dirty: return "Dirty";
        case TicketKindMt::Authoritative: return "Authoritative";
        case TicketKindMt::Streaming: return "Streaming";
        case TicketKindMt::Faded: return "Faded";
    }
    return "?";
}

// SlotVecSparse: 3-component vector helpers.
struct SlotVecSparse { float x, y, z; };
inline SlotVecSparse operator+(SlotVecSparse a, SlotVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SlotVecSparse operator-(SlotVecSparse a, SlotVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SlotVecSparse operator*(SlotVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SlotVecSparse a, SlotVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SlotVecSparse cross(SlotVecSparse a, SlotVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SlotVecSparse a) { return std::sqrt(dot(a, a)); }
inline SlotVecSparse normalize(SlotVecSparse a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : SlotVecSparse{0, 0, 0}; }
inline SlotVecSparse lerp(SlotVecSparse a, SlotVecSparse b, float t) { return a + (b - a) * t; }

inline uint32_t hashIslandMix(const void* data, size_t n, uint32_t seed = 0xFB475954u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA1F10A33u; k = (k << 12) | (k >> 20); k *= 0xB4FA84ABu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xC982AF49u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA1F10A33u; t = (t << 12) | (t >> 20); t *= 0xB4FA84ABu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BoneRegistryDense: generation-counted resource handles for frame-graph passes.
struct HandleBoneRegistryDense { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class BoneRegistryDense {
public:
    HandleBoneRegistryDense create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleBoneRegistryDense h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleBoneRegistryDense h) {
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

enum class BatchModeOrdered : uint16_t {
    Dirty = 0,
    Acked = 2,
    Ready = 8,
    Lost = 3,
    Sleeping = 4,
    Retired = 20,
    Queued = 24,
    Corrected = 7,
    Evicted = 9,
    Open = 18,
    Closed = 40,
    Occluded = 44,
    Resident = 12,
    Sequenced = 13,
    Locked = 28,
    Ducked = 30,
    Dynamic = 16,
    Clean = 17,
    Streaming = 19,
    Trigger = 21,
    Shared = 22,
    Static = 42,
    Predicted = 88
};
inline const char* toString(BatchModeOrdered v) {
    switch (v) {
        case BatchModeOrdered::Dirty: return "Dirty";
        case BatchModeOrdered::Acked: return "Acked";
        case BatchModeOrdered::Ready: return "Ready";
        case BatchModeOrdered::Lost: return "Lost";
        case BatchModeOrdered::Sleeping: return "Sleeping";
        case BatchModeOrdered::Retired: return "Retired";
        case BatchModeOrdered::Queued: return "Queued";
        case BatchModeOrdered::Corrected: return "Corrected";
        case BatchModeOrdered::Evicted: return "Evicted";
        case BatchModeOrdered::Open: return "Open";
        case BatchModeOrdered::Closed: return "Closed";
        case BatchModeOrdered::Occluded: return "Occluded";
        case BatchModeOrdered::Resident: return "Resident";
        case BatchModeOrdered::Sequenced: return "Sequenced";
        case BatchModeOrdered::Locked: return "Locked";
        case BatchModeOrdered::Ducked: return "Ducked";
        case BatchModeOrdered::Dynamic: return "Dynamic";
        case BatchModeOrdered::Clean: return "Clean";
        case BatchModeOrdered::Streaming: return "Streaming";
        case BatchModeOrdered::Trigger: return "Trigger";
        case BatchModeOrdered::Shared: return "Shared";
        case BatchModeOrdered::Static: return "Static";
        case BatchModeOrdered::Predicted: return "Predicted";
    }
    return "?";
}

enum class CellKindPacked : uint16_t {
    Dirty = 0,
    Duplicate = 2,
    OneShot = 3,
    Sleeping = 12,
    Reliable = 4,
    Evicted = 20,
    Visible = 13,
    Static = 7,
    Interpolated = 8,
    Unique = 18,
    Retired = 21,
    Pending = 11,
    Corrected = 48,
    Resolved = 14,
    Acked = 28,
    Draining = 15,
    Occluded = 16,
    Kinematic = 17,
    Dynamic = 19,
    Faded = 76,
    Resident = 22
};
inline const char* toString(CellKindPacked v) {
    switch (v) {
        case CellKindPacked::Dirty: return "Dirty";
        case CellKindPacked::Duplicate: return "Duplicate";
        case CellKindPacked::OneShot: return "OneShot";
        case CellKindPacked::Sleeping: return "Sleeping";
        case CellKindPacked::Reliable: return "Reliable";
        case CellKindPacked::Evicted: return "Evicted";
        case CellKindPacked::Visible: return "Visible";
        case CellKindPacked::Static: return "Static";
        case CellKindPacked::Interpolated: return "Interpolated";
        case CellKindPacked::Unique: return "Unique";
        case CellKindPacked::Retired: return "Retired";
        case CellKindPacked::Pending: return "Pending";
        case CellKindPacked::Corrected: return "Corrected";
        case CellKindPacked::Resolved: return "Resolved";
        case CellKindPacked::Acked: return "Acked";
        case CellKindPacked::Draining: return "Draining";
        case CellKindPacked::Occluded: return "Occluded";
        case CellKindPacked::Kinematic: return "Kinematic";
        case CellKindPacked::Dynamic: return "Dynamic";
        case CellKindPacked::Faded: return "Faded";
        case CellKindPacked::Resident: return "Resident";
    }
    return "?";
}

} // namespace ath::render
