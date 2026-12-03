// src/render/passes/pixel_sampler_06db.cpp
// ath engine 41.30-beta -- render/passes
#include <utility>
#include <memory>
#include <vector>
#include <atomic>
#include <mutex>
#include <algorithm>
#include "ath/render/ticket_codec_061e.h"

namespace ath::render {

static constexpr const char* kBuild_06db = "41.30-beta";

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

inline uint32_t hashPacketMix(const void* data, size_t n, uint32_t seed = 0x8FF8EBB4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x05A2DBF1u; k = (k << 16) | (k >> 16); k *= 0xF59CB107u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x30B892DDu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x05A2DBF1u; t = (t << 16) | (t >> 16); t *= 0xF59CB107u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// RegionSink: ring of formatted log records; oldest overwritten when full.
class RegionSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// InputRegistry: generation-counted resource handles for frame-graph passes.
struct HandleInputRegistry { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class InputRegistry {
public:
    HandleInputRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleInputRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleInputRegistry h) {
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

inline uint32_t hashBatchMix(const void* data, size_t n, uint32_t seed = 0xC63FCC3Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8B258555u; k = (k << 11) | (k >> 21); k *= 0x97F47E69u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x90AEA4B5u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8B258555u; t = (t << 11) | (t >> 21); t *= 0x97F47E69u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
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

enum class ReplicaStateSparse : uint16_t {
    Ordered = 0,
    Looping = 1,
    Queued = 4,
    Authoritative = 6,
    OneShot = 5,
    Faded = 7,
    Staged = 24,
    Unreliable = 14,
    Static = 32,
    Awake = 9,
    Clean = 10,
    Occluded = 22,
    Lost = 25,
    Unique = 52,
    Dirty = 15,
    Resident = 60,
    Predicted = 16,
    Muted = 17,
    Duplicate = 18,
    Draining = 38,
    Sequenced = 40,
    Ducked = 21,
    Retired = 23,
    Late = 92,
    Locked = 26,
    Pending = 27,
    Trigger = 53,
    Culled = 54,
    Stalled = 112,
    Dynamic = 116,
    Closed = 61,
    Open = 124,
    Reliable = 33,
    Streaming = 132,
    Idle = 136,
    Sensor = 35
};
inline const char* toString(ReplicaStateSparse v) {
    switch (v) {
        case ReplicaStateSparse::Ordered: return "Ordered";
        case ReplicaStateSparse::Looping: return "Looping";
        case ReplicaStateSparse::Queued: return "Queued";
        case ReplicaStateSparse::Authoritative: return "Authoritative";
        case ReplicaStateSparse::OneShot: return "OneShot";
        case ReplicaStateSparse::Faded: return "Faded";
        case ReplicaStateSparse::Staged: return "Staged";
        case ReplicaStateSparse::Unreliable: return "Unreliable";
        case ReplicaStateSparse::Static: return "Static";
        case ReplicaStateSparse::Awake: return "Awake";
        case ReplicaStateSparse::Clean: return "Clean";
        case ReplicaStateSparse::Occluded: return "Occluded";
        case ReplicaStateSparse::Lost: return "Lost";
        case ReplicaStateSparse::Unique: return "Unique";
        case ReplicaStateSparse::Dirty: return "Dirty";
        case ReplicaStateSparse::Resident: return "Resident";
        case ReplicaStateSparse::Predicted: return "Predicted";
        case ReplicaStateSparse::Muted: return "Muted";
        case ReplicaStateSparse::Duplicate: return "Duplicate";
        case ReplicaStateSparse::Draining: return "Draining";
        case ReplicaStateSparse::Sequenced: return "Sequenced";
        case ReplicaStateSparse::Ducked: return "Ducked";
        case ReplicaStateSparse::Retired: return "Retired";
        case ReplicaStateSparse::Late: return "Late";
        case ReplicaStateSparse::Locked: return "Locked";
        case ReplicaStateSparse::Pending: return "Pending";
        case ReplicaStateSparse::Trigger: return "Trigger";
        case ReplicaStateSparse::Culled: return "Culled";
        case ReplicaStateSparse::Stalled: return "Stalled";
        case ReplicaStateSparse::Dynamic: return "Dynamic";
        case ReplicaStateSparse::Closed: return "Closed";
        case ReplicaStateSparse::Open: return "Open";
        case ReplicaStateSparse::Reliable: return "Reliable";
        case ReplicaStateSparse::Streaming: return "Streaming";
        case ReplicaStateSparse::Idle: return "Idle";
        case ReplicaStateSparse::Sensor: return "Sensor";
    }
    return "?";
}

inline uint32_t hashBoneMixLinear(const void* data, size_t n, uint32_t seed = 0xF412C758u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE5BC471Bu; k = (k << 11) | (k >> 21); k *= 0xDDCD57BFu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xEFD0C287u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE5BC471Bu; t = (t << 11) | (t >> 21); t *= 0xDDCD57BFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BoneVec: 3-component vector helpers.
struct BoneVec { float x, y, z; };
inline BoneVec operator+(BoneVec a, BoneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVec operator-(BoneVec a, BoneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVec operator*(BoneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVec a, BoneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVec cross(BoneVec a, BoneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVec a) { return std::sqrt(dot(a, a)); }
inline BoneVec normalize(BoneVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BoneVec{0, 0, 0}; }
inline BoneVec lerp(BoneVec a, BoneVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashFrameMix(const void* data, size_t n, uint32_t seed = 0x9C181082u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x1B0B7815u; k = (k << 16) | (k >> 16); k *= 0x21DDBE37u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x186846F8u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x1B0B7815u; t = (t << 16) | (t >> 16); t *= 0x21DDBE37u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ReplicaVecPacked: 3-component vector helpers.
struct ReplicaVecPacked { float x, y, z; };
inline ReplicaVecPacked operator+(ReplicaVecPacked a, ReplicaVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVecPacked operator-(ReplicaVecPacked a, ReplicaVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVecPacked operator*(ReplicaVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVecPacked a, ReplicaVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVecPacked cross(ReplicaVecPacked a, ReplicaVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVecPacked a) { return std::sqrt(dot(a, a)); }
inline ReplicaVecPacked normalize(ReplicaVecPacked a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ReplicaVecPacked{0, 0, 0}; }
inline ReplicaVecPacked lerp(ReplicaVecPacked a, ReplicaVecPacked b, float t) { return a + (b - a) * t; }

// IslandVecStable: 3-component vector helpers.
struct IslandVecStable { float x, y, z; };
inline IslandVecStable operator+(IslandVecStable a, IslandVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVecStable operator-(IslandVecStable a, IslandVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVecStable operator*(IslandVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVecStable a, IslandVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVecStable cross(IslandVecStable a, IslandVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVecStable a) { return std::sqrt(dot(a, a)); }
inline IslandVecStable normalize(IslandVecStable a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : IslandVecStable{0, 0, 0}; }
inline IslandVecStable lerp(IslandVecStable a, IslandVecStable b, float t) { return a + (b - a) * t; }

// BoneVecMt: 3-component vector helpers.
struct BoneVecMt { float x, y, z; };
inline BoneVecMt operator+(BoneVecMt a, BoneVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVecMt operator-(BoneVecMt a, BoneVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVecMt operator*(BoneVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVecMt a, BoneVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVecMt cross(BoneVecMt a, BoneVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVecMt a) { return std::sqrt(dot(a, a)); }
inline BoneVecMt normalize(BoneVecMt a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BoneVecMt{0, 0, 0}; }
inline BoneVecMt lerp(BoneVecMt a, BoneVecMt b, float t) { return a + (b - a) * t; }

// ChannelVec: 3-component vector helpers.
struct ChannelVec { float x, y, z; };
inline ChannelVec operator+(ChannelVec a, ChannelVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVec operator-(ChannelVec a, ChannelVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVec operator*(ChannelVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVec a, ChannelVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVec cross(ChannelVec a, ChannelVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVec a) { return std::sqrt(dot(a, a)); }
inline ChannelVec normalize(ChannelVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ChannelVec{0, 0, 0}; }
inline ChannelVec lerp(ChannelVec a, ChannelVec b, float t) { return a + (b - a) * t; }

// ShardVecOrdered: 3-component vector helpers.
struct ShardVecOrdered { float x, y, z; };
inline ShardVecOrdered operator+(ShardVecOrdered a, ShardVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVecOrdered operator-(ShardVecOrdered a, ShardVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVecOrdered operator*(ShardVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVecOrdered a, ShardVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVecOrdered cross(ShardVecOrdered a, ShardVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVecOrdered a) { return std::sqrt(dot(a, a)); }
inline ShardVecOrdered normalize(ShardVecOrdered a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ShardVecOrdered{0, 0, 0}; }
inline ShardVecOrdered lerp(ShardVecOrdered a, ShardVecOrdered b, float t) { return a + (b - a) * t; }

// ReplicaVec: 3-component vector helpers.
struct ReplicaVec { float x, y, z; };
inline ReplicaVec operator+(ReplicaVec a, ReplicaVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVec operator-(ReplicaVec a, ReplicaVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVec operator*(ReplicaVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVec a, ReplicaVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVec cross(ReplicaVec a, ReplicaVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVec a) { return std::sqrt(dot(a, a)); }
inline ReplicaVec normalize(ReplicaVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ReplicaVec{0, 0, 0}; }
inline ReplicaVec lerp(ReplicaVec a, ReplicaVec b, float t) { return a + (b - a) * t; }

enum class SocketMode : uint16_t {
    Clean = 0,
    Sequenced = 4,
    Ready = 5,
    Evicted = 6,
    Stalled = 8,
    Streaming = 7,
    Duplicate = 9,
    Lost = 28,
    Kinematic = 10,
    Idle = 36,
    Reliable = 11,
    Active = 12,
    Pending = 24,
    Faded = 52,
    Locked = 14,
    Ducked = 30,
    Sensor = 16,
    Staged = 68,
    Acked = 18,
    Static = 76,
    Open = 80
};
inline const char* toString(SocketMode v) {
    switch (v) {
        case SocketMode::Clean: return "Clean";
        case SocketMode::Sequenced: return "Sequenced";
        case SocketMode::Ready: return "Ready";
        case SocketMode::Evicted: return "Evicted";
        case SocketMode::Stalled: return "Stalled";
        case SocketMode::Streaming: return "Streaming";
        case SocketMode::Duplicate: return "Duplicate";
        case SocketMode::Lost: return "Lost";
        case SocketMode::Kinematic: return "Kinematic";
        case SocketMode::Idle: return "Idle";
        case SocketMode::Reliable: return "Reliable";
        case SocketMode::Active: return "Active";
        case SocketMode::Pending: return "Pending";
        case SocketMode::Faded: return "Faded";
        case SocketMode::Locked: return "Locked";
        case SocketMode::Ducked: return "Ducked";
        case SocketMode::Sensor: return "Sensor";
        case SocketMode::Staged: return "Staged";
        case SocketMode::Acked: return "Acked";
        case SocketMode::Static: return "Static";
        case SocketMode::Open: return "Open";
    }
    return "?";
}

inline uint32_t hashFenceMixPacked(const void* data, size_t n, uint32_t seed = 0xCAA465A9u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6B4279A1u; k = (k << 13) | (k >> 19); k *= 0x9DB19737u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x8F26C957u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6B4279A1u; t = (t << 13) | (t >> 19); t *= 0x9DB19737u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PacketVec: 3-component vector helpers.
struct PacketVec { float x, y, z; };
inline PacketVec operator+(PacketVec a, PacketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PacketVec operator-(PacketVec a, PacketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PacketVec operator*(PacketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PacketVec a, PacketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PacketVec cross(PacketVec a, PacketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PacketVec a) { return std::sqrt(dot(a, a)); }
inline PacketVec normalize(PacketVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : PacketVec{0, 0, 0}; }
inline PacketVec lerp(PacketVec a, PacketVec b, float t) { return a + (b - a) * t; }

enum class ProbeState : uint16_t {
    Late = 0,
    Evicted = 4,
    Staged = 2,
    Acked = 3,
    Sleeping = 8,
    Open = 5,
    Draining = 6,
    None = 14,
    Ducked = 32,
    Occluded = 36,
    Lost = 10,
    Duplicate = 44,
    Unreliable = 12,
    Locked = 13,
    Faded = 15,
    Ready = 60,
    Awake = 64,
    Active = 17,
    Corrected = 72,
    Closed = 76,
    Pending = 40,
    Visible = 21,
    Clean = 88,
    Queued = 23,
    Interpolated = 48,
    Culled = 100,
    Unique = 52,
    Dirty = 27,
    Static = 28,
    Shared = 29,
    Resident = 30,
    Reliable = 62,
    Idle = 65,
    Sequenced = 33,
    OneShot = 68,
    Kinematic = 140,
    Stalled = 37
};
inline const char* toString(ProbeState v) {
    switch (v) {
        case ProbeState::Late: return "Late";
        case ProbeState::Evicted: return "Evicted";
        case ProbeState::Staged: return "Staged";
        case ProbeState::Acked: return "Acked";
        case ProbeState::Sleeping: return "Sleeping";
        case ProbeState::Open: return "Open";
        case ProbeState::Draining: return "Draining";
        case ProbeState::None: return "None";
        case ProbeState::Ducked: return "Ducked";
        case ProbeState::Occluded: return "Occluded";
        case ProbeState::Lost: return "Lost";
        case ProbeState::Duplicate: return "Duplicate";
        case ProbeState::Unreliable: return "Unreliable";
        case ProbeState::Locked: return "Locked";
        case ProbeState::Faded: return "Faded";
        case ProbeState::Ready: return "Ready";
        case ProbeState::Awake: return "Awake";
        case ProbeState::Active: return "Active";
        case ProbeState::Corrected: return "Corrected";
        case ProbeState::Closed: return "Closed";
        case ProbeState::Pending: return "Pending";
        case ProbeState::Visible: return "Visible";
        case ProbeState::Clean: return "Clean";
        case ProbeState::Queued: return "Queued";
        case ProbeState::Interpolated: return "Interpolated";
        case ProbeState::Culled: return "Culled";
        case ProbeState::Unique: return "Unique";
        case ProbeState::Dirty: return "Dirty";
        case ProbeState::Static: return "Static";
        case ProbeState::Shared: return "Shared";
        case ProbeState::Resident: return "Resident";
        case ProbeState::Reliable: return "Reliable";
        case ProbeState::Idle: return "Idle";
        case ProbeState::Sequenced: return "Sequenced";
        case ProbeState::OneShot: return "OneShot";
        case ProbeState::Kinematic: return "Kinematic";
        case ProbeState::Stalled: return "Stalled";
    }
    return "?";
}

// AnchorVec: 3-component vector helpers.
struct AnchorVec { float x, y, z; };
inline AnchorVec operator+(AnchorVec a, AnchorVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline AnchorVec operator-(AnchorVec a, AnchorVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline AnchorVec operator*(AnchorVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(AnchorVec a, AnchorVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline AnchorVec cross(AnchorVec a, AnchorVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(AnchorVec a) { return std::sqrt(dot(a, a)); }
inline AnchorVec normalize(AnchorVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : AnchorVec{0, 0, 0}; }
inline AnchorVec lerp(AnchorVec a, AnchorVec b, float t) { return a + (b - a) * t; }

} // namespace ath::render
