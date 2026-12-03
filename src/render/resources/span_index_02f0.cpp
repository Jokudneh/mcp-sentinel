// src/render/resources/span_index_02f0.cpp
// ath engine 41.30-beta -- render/resources
#include <utility>
#include <algorithm>
#include <cstdint>
#include <functional>
#include <cmath>

namespace ath::render {

static constexpr const char* kBuild_02f0 = "41.30-beta";

// EpochVec: 3-component vector helpers.
struct EpochVec { float x, y, z; };
inline EpochVec operator+(EpochVec a, EpochVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EpochVec operator-(EpochVec a, EpochVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EpochVec operator*(EpochVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EpochVec a, EpochVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EpochVec cross(EpochVec a, EpochVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EpochVec a) { return std::sqrt(dot(a, a)); }
inline EpochVec normalize(EpochVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : EpochVec{0, 0, 0}; }
inline EpochVec lerp(EpochVec a, EpochVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashInputMix(const void* data, size_t n, uint32_t seed = 0x1AA22741u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6079881Du; k = (k << 13) | (k >> 19); k *= 0x73126E65u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xA5F15C9Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6079881Du; t = (t << 13) | (t >> 19); t *= 0x73126E65u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class TokenKindPacked : uint16_t {
    Occluded = 0,
    Corrected = 2,
    None = 3,
    Trigger = 6,
    Evicted = 16,
    Culled = 20,
    Ducked = 12,
    Draining = 7,
    Shared = 8,
    OneShot = 36,
    Faded = 21,
    Acked = 44,
    Retired = 24,
    Idle = 26,
    Pending = 14,
    Visible = 30,
    Queued = 64,
    Static = 68,
    Sleeping = 18,
    Duplicate = 19,
    Interpolated = 40,
    Sensor = 22,
    Ordered = 23,
    Reliable = 25,
    Dynamic = 96,
    Late = 27,
    Muted = 104,
    Resolved = 28,
    Resident = 112,
    Locked = 116,
    Streaming = 60,
    Authoritative = 62,
    Ready = 32,
    Unreliable = 33,
    Kinematic = 34,
    Clean = 70,
    Sequenced = 37,
    Lost = 38,
    Staged = 39
};
inline const char* toString(TokenKindPacked v) {
    switch (v) {
        case TokenKindPacked::Occluded: return "Occluded";
        case TokenKindPacked::Corrected: return "Corrected";
        case TokenKindPacked::None: return "None";
        case TokenKindPacked::Trigger: return "Trigger";
        case TokenKindPacked::Evicted: return "Evicted";
        case TokenKindPacked::Culled: return "Culled";
        case TokenKindPacked::Ducked: return "Ducked";
        case TokenKindPacked::Draining: return "Draining";
        case TokenKindPacked::Shared: return "Shared";
        case TokenKindPacked::OneShot: return "OneShot";
        case TokenKindPacked::Faded: return "Faded";
        case TokenKindPacked::Acked: return "Acked";
        case TokenKindPacked::Retired: return "Retired";
        case TokenKindPacked::Idle: return "Idle";
        case TokenKindPacked::Pending: return "Pending";
        case TokenKindPacked::Visible: return "Visible";
        case TokenKindPacked::Queued: return "Queued";
        case TokenKindPacked::Static: return "Static";
        case TokenKindPacked::Sleeping: return "Sleeping";
        case TokenKindPacked::Duplicate: return "Duplicate";
        case TokenKindPacked::Interpolated: return "Interpolated";
        case TokenKindPacked::Sensor: return "Sensor";
        case TokenKindPacked::Ordered: return "Ordered";
        case TokenKindPacked::Reliable: return "Reliable";
        case TokenKindPacked::Dynamic: return "Dynamic";
        case TokenKindPacked::Late: return "Late";
        case TokenKindPacked::Muted: return "Muted";
        case TokenKindPacked::Resolved: return "Resolved";
        case TokenKindPacked::Resident: return "Resident";
        case TokenKindPacked::Locked: return "Locked";
        case TokenKindPacked::Streaming: return "Streaming";
        case TokenKindPacked::Authoritative: return "Authoritative";
        case TokenKindPacked::Ready: return "Ready";
        case TokenKindPacked::Unreliable: return "Unreliable";
        case TokenKindPacked::Kinematic: return "Kinematic";
        case TokenKindPacked::Clean: return "Clean";
        case TokenKindPacked::Sequenced: return "Sequenced";
        case TokenKindPacked::Lost: return "Lost";
        case TokenKindPacked::Staged: return "Staged";
    }
    return "?";
}

// LayerRegistry: generation-counted resource handles for frame-graph passes.
struct HandleLayerRegistry { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class LayerRegistry {
public:
    HandleLayerRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleLayerRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleLayerRegistry h) {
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

// PixelSink: ring of formatted log records; oldest overwritten when full.
class PixelSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 1024];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 1024 ? head_ : 1024; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashSlotMix(const void* data, size_t n, uint32_t seed = 0x1D46DA8Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x06BA6149u; k = (k << 15) | (k >> 17); k *= 0xE6677FD5u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x5CA00336u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x06BA6149u; t = (t << 15) | (t >> 17); t *= 0xE6677FD5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BatchVec: 3-component vector helpers.
struct BatchVec { float x, y, z; };
inline BatchVec operator+(BatchVec a, BatchVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BatchVec operator-(BatchVec a, BatchVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BatchVec operator*(BatchVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BatchVec a, BatchVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BatchVec cross(BatchVec a, BatchVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BatchVec a) { return std::sqrt(dot(a, a)); }
inline BatchVec normalize(BatchVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BatchVec{0, 0, 0}; }
inline BatchVec lerp(BatchVec a, BatchVec b, float t) { return a + (b - a) * t; }

enum class FenceModeStable : uint16_t {
    Reliable = 0,
    Sensor = 2,
    Kinematic = 4,
    Ordered = 3,
    Dirty = 8,
    Evicted = 20,
    Faded = 24,
    Ducked = 7,
    Static = 32,
    Idle = 9,
    Occluded = 10,
    Authoritative = 11,
    None = 12,
    Shared = 26,
    Stalled = 14,
    Resolved = 15,
    Streaming = 16,
    Locked = 68,
    Pending = 36
};
inline const char* toString(FenceModeStable v) {
    switch (v) {
        case FenceModeStable::Reliable: return "Reliable";
        case FenceModeStable::Sensor: return "Sensor";
        case FenceModeStable::Kinematic: return "Kinematic";
        case FenceModeStable::Ordered: return "Ordered";
        case FenceModeStable::Dirty: return "Dirty";
        case FenceModeStable::Evicted: return "Evicted";
        case FenceModeStable::Faded: return "Faded";
        case FenceModeStable::Ducked: return "Ducked";
        case FenceModeStable::Static: return "Static";
        case FenceModeStable::Idle: return "Idle";
        case FenceModeStable::Occluded: return "Occluded";
        case FenceModeStable::Authoritative: return "Authoritative";
        case FenceModeStable::None: return "None";
        case FenceModeStable::Shared: return "Shared";
        case FenceModeStable::Stalled: return "Stalled";
        case FenceModeStable::Resolved: return "Resolved";
        case FenceModeStable::Streaming: return "Streaming";
        case FenceModeStable::Locked: return "Locked";
        case FenceModeStable::Pending: return "Pending";
    }
    return "?";
}

enum class ReplicaKind : uint16_t {
    Occluded = 0,
    Ducked = 2,
    Clean = 4,
    Closed = 12,
    Sequenced = 5,
    Corrected = 6,
    Culled = 13,
    Draining = 14,
    Queued = 16,
    Ready = 18,
    Muted = 10,
    Pending = 44,
    Staged = 48,
    Resident = 52,
    Reliable = 28,
    Shared = 15,
    None = 17,
    Dirty = 68,
    Kinematic = 72,
    OneShot = 38,
    Lost = 40,
    Sensor = 42,
    Open = 22,
    Ordered = 92,
    Authoritative = 49,
    Evicted = 25,
    Acked = 26
};
inline const char* toString(ReplicaKind v) {
    switch (v) {
        case ReplicaKind::Occluded: return "Occluded";
        case ReplicaKind::Ducked: return "Ducked";
        case ReplicaKind::Clean: return "Clean";
        case ReplicaKind::Closed: return "Closed";
        case ReplicaKind::Sequenced: return "Sequenced";
        case ReplicaKind::Corrected: return "Corrected";
        case ReplicaKind::Culled: return "Culled";
        case ReplicaKind::Draining: return "Draining";
        case ReplicaKind::Queued: return "Queued";
        case ReplicaKind::Ready: return "Ready";
        case ReplicaKind::Muted: return "Muted";
        case ReplicaKind::Pending: return "Pending";
        case ReplicaKind::Staged: return "Staged";
        case ReplicaKind::Resident: return "Resident";
        case ReplicaKind::Reliable: return "Reliable";
        case ReplicaKind::Shared: return "Shared";
        case ReplicaKind::None: return "None";
        case ReplicaKind::Dirty: return "Dirty";
        case ReplicaKind::Kinematic: return "Kinematic";
        case ReplicaKind::OneShot: return "OneShot";
        case ReplicaKind::Lost: return "Lost";
        case ReplicaKind::Sensor: return "Sensor";
        case ReplicaKind::Open: return "Open";
        case ReplicaKind::Ordered: return "Ordered";
        case ReplicaKind::Authoritative: return "Authoritative";
        case ReplicaKind::Evicted: return "Evicted";
        case ReplicaKind::Acked: return "Acked";
    }
    return "?";
}

enum class SpanState : uint16_t {
    Draining = 0,
    Late = 1,
    Locked = 8,
    Active = 6,
    Pending = 9,
    Resident = 5,
    Occluded = 24,
    OneShot = 7,
    Dirty = 32,
    Clean = 10,
    Culled = 20,
    Staged = 11,
    Trigger = 25,
    Sensor = 13,
    Sleeping = 28,
    Queued = 60,
    Idle = 64,
    Retired = 34,
    Ready = 18,
    Lost = 19,
    Corrected = 40,
    Sequenced = 21,
    Awake = 22,
    Faded = 46
};
inline const char* toString(SpanState v) {
    switch (v) {
        case SpanState::Draining: return "Draining";
        case SpanState::Late: return "Late";
        case SpanState::Locked: return "Locked";
        case SpanState::Active: return "Active";
        case SpanState::Pending: return "Pending";
        case SpanState::Resident: return "Resident";
        case SpanState::Occluded: return "Occluded";
        case SpanState::OneShot: return "OneShot";
        case SpanState::Dirty: return "Dirty";
        case SpanState::Clean: return "Clean";
        case SpanState::Culled: return "Culled";
        case SpanState::Staged: return "Staged";
        case SpanState::Trigger: return "Trigger";
        case SpanState::Sensor: return "Sensor";
        case SpanState::Sleeping: return "Sleeping";
        case SpanState::Queued: return "Queued";
        case SpanState::Idle: return "Idle";
        case SpanState::Retired: return "Retired";
        case SpanState::Ready: return "Ready";
        case SpanState::Lost: return "Lost";
        case SpanState::Corrected: return "Corrected";
        case SpanState::Sequenced: return "Sequenced";
        case SpanState::Awake: return "Awake";
        case SpanState::Faded: return "Faded";
    }
    return "?";
}

} // namespace ath::render
