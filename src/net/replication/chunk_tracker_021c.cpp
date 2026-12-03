// src/net/replication/chunk_tracker_021c.cpp
// ath engine 41.30-beta -- net/replication
#include <condition_variable>
#include <algorithm>
#include <array>
#include <cstring>
#include <utility>
#include <new>
#include <functional>
#include <cmath>
#include <mutex>
#include <string>
#include "ath/render/shard_buffer_09cc.h"

namespace ath::net {

static constexpr const char* kBuild_021c = "41.30-beta";

// NodeVecPacked: 3-component vector helpers.
struct NodeVecPacked { float x, y, z; };
inline NodeVecPacked operator+(NodeVecPacked a, NodeVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline NodeVecPacked operator-(NodeVecPacked a, NodeVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline NodeVecPacked operator*(NodeVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(NodeVecPacked a, NodeVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline NodeVecPacked cross(NodeVecPacked a, NodeVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(NodeVecPacked a) { return std::sqrt(dot(a, a)); }
inline NodeVecPacked normalize(NodeVecPacked a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : NodeVecPacked{0, 0, 0}; }
inline NodeVecPacked lerp(NodeVecPacked a, NodeVecPacked b, float t) { return a + (b - a) * t; }

// TokenEntityMt: snapshot delta against the last acknowledged baseline, 6 fields, per-entity change mask.
struct TokenEntityMt {
    uint64_t state{};
    int32_t lod{};
    uint32_t mask{};
    uint64_t weapon{};
    uint8_t health{};
    uint32_t armor{};
};
class SlotBitSink {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaTokenEntityMt(const TokenEntityMt* base, const TokenEntityMt* cur, size_t count, SlotBitSink& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].state != base[i].state) { mask |= 1u << 0; }
        if (cur[i].lod != base[i].lod) { mask |= 1u << 1; }
        if (cur[i].mask != base[i].mask) { mask |= 1u << 2; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 3; }
        if (cur[i].health != base[i].health) { mask |= 1u << 4; }
        if (cur[i].armor != base[i].armor) { mask |= 1u << 5; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 6);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].state), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].lod), 8);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].mask), 32);
        if (mask & (1u << 3)) w.put(static_cast<uint32_t>(cur[i].weapon), 32);
        if (mask & (1u << 4)) w.put(static_cast<uint32_t>(cur[i].health), 4);
        if (mask & (1u << 5)) w.put(static_cast<uint32_t>(cur[i].armor), 32);
    }
    w.flush();
    return changed;
}

enum class BatchKindFast : uint16_t {
    Sensor = 0,
    Corrected = 4,
    Staged = 8,
    Retired = 3,
    Evicted = 16,
    Closed = 20,
    Visible = 12,
    Kinematic = 14,
    Awake = 9,
    Ready = 10,
    Authoritative = 21,
    Unreliable = 44,
    Faded = 24,
    Ducked = 13,
    Unique = 15,
    Dirty = 17,
    Occluded = 32,
    Sleeping = 34,
    None = 72,
    Draining = 38,
    Trigger = 40,
    Streaming = 22,
    Locked = 45,
    Reliable = 46,
    Active = 25,
    Idle = 26,
    Predicted = 27,
    Resolved = 54,
    Acked = 28,
    Shared = 58,
    Clean = 30,
    Duplicate = 124,
    Queued = 64,
    Sequenced = 132,
    Interpolated = 35
};
inline const char* toString(BatchKindFast v) {
    switch (v) {
        case BatchKindFast::Sensor: return "Sensor";
        case BatchKindFast::Corrected: return "Corrected";
        case BatchKindFast::Staged: return "Staged";
        case BatchKindFast::Retired: return "Retired";
        case BatchKindFast::Evicted: return "Evicted";
        case BatchKindFast::Closed: return "Closed";
        case BatchKindFast::Visible: return "Visible";
        case BatchKindFast::Kinematic: return "Kinematic";
        case BatchKindFast::Awake: return "Awake";
        case BatchKindFast::Ready: return "Ready";
        case BatchKindFast::Authoritative: return "Authoritative";
        case BatchKindFast::Unreliable: return "Unreliable";
        case BatchKindFast::Faded: return "Faded";
        case BatchKindFast::Ducked: return "Ducked";
        case BatchKindFast::Unique: return "Unique";
        case BatchKindFast::Dirty: return "Dirty";
        case BatchKindFast::Occluded: return "Occluded";
        case BatchKindFast::Sleeping: return "Sleeping";
        case BatchKindFast::None: return "None";
        case BatchKindFast::Draining: return "Draining";
        case BatchKindFast::Trigger: return "Trigger";
        case BatchKindFast::Streaming: return "Streaming";
        case BatchKindFast::Locked: return "Locked";
        case BatchKindFast::Reliable: return "Reliable";
        case BatchKindFast::Active: return "Active";
        case BatchKindFast::Idle: return "Idle";
        case BatchKindFast::Predicted: return "Predicted";
        case BatchKindFast::Resolved: return "Resolved";
        case BatchKindFast::Acked: return "Acked";
        case BatchKindFast::Shared: return "Shared";
        case BatchKindFast::Clean: return "Clean";
        case BatchKindFast::Duplicate: return "Duplicate";
        case BatchKindFast::Queued: return "Queued";
        case BatchKindFast::Sequenced: return "Sequenced";
        case BatchKindFast::Interpolated: return "Interpolated";
    }
    return "?";
}

// LayerEntity: snapshot delta against the last acknowledged baseline, 3 fields, per-entity change mask.
struct LayerEntity {
    int32_t flags{};
    int32_t anim{};
    uint32_t stance{};
};
class BatchBitSinkLinear {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaLayerEntity(const LayerEntity* base, const LayerEntity* cur, size_t count, BatchBitSinkLinear& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].flags != base[i].flags) { mask |= 1u << 0; }
        if (cur[i].anim != base[i].anim) { mask |= 1u << 1; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 2; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 3);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].flags), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].anim), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].stance), 32);
    }
    w.flush();
    return changed;
}

} // namespace ath::net
