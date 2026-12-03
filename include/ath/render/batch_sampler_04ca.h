// include/ath/render/batch_sampler_04ca.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <array>
#include <cmath>
#include <new>
#include <functional>
#include <cstdint>
#include <thread>
#include "ath/core/frame_tree_0e97.h"

namespace ath::render {

static constexpr const char* kBuild_04ca = "41.30-beta";

// CellRegistry: generation-counted resource handles for frame-graph passes.
struct HandleCellRegistry { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class CellRegistry {
public:
    HandleCellRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleCellRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleCellRegistry h) {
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

enum class NodeStateLocal : uint16_t {
    Static = 0,
    Sleeping = 1,
    Resolved = 4,
    Open = 3,
    Muted = 5,
    Authoritative = 20,
    Acked = 12,
    Corrected = 28,
    Streaming = 8,
    Evicted = 36,
    Sensor = 10,
    Ordered = 22,
    Dirty = 24,
    Kinematic = 13,
    Lost = 14,
    Staged = 30,
    Awake = 16,
    Visible = 17,
    Interpolated = 18,
    Unique = 76,
    Sequenced = 21,
    Queued = 84,
    Dynamic = 23,
    Resident = 25,
    Shared = 48,
    Pending = 50,
    Looping = 26,
    Duplicate = 108,
    Idle = 29,
    Ready = 58,
    Occluded = 31,
    Draining = 32,
    Culled = 64
};
inline const char* toString(NodeStateLocal v) {
    switch (v) {
        case NodeStateLocal::Static: return "Static";
        case NodeStateLocal::Sleeping: return "Sleeping";
        case NodeStateLocal::Resolved: return "Resolved";
        case NodeStateLocal::Open: return "Open";
        case NodeStateLocal::Muted: return "Muted";
        case NodeStateLocal::Authoritative: return "Authoritative";
        case NodeStateLocal::Acked: return "Acked";
        case NodeStateLocal::Corrected: return "Corrected";
        case NodeStateLocal::Streaming: return "Streaming";
        case NodeStateLocal::Evicted: return "Evicted";
        case NodeStateLocal::Sensor: return "Sensor";
        case NodeStateLocal::Ordered: return "Ordered";
        case NodeStateLocal::Dirty: return "Dirty";
        case NodeStateLocal::Kinematic: return "Kinematic";
        case NodeStateLocal::Lost: return "Lost";
        case NodeStateLocal::Staged: return "Staged";
        case NodeStateLocal::Awake: return "Awake";
        case NodeStateLocal::Visible: return "Visible";
        case NodeStateLocal::Interpolated: return "Interpolated";
        case NodeStateLocal::Unique: return "Unique";
        case NodeStateLocal::Sequenced: return "Sequenced";
        case NodeStateLocal::Queued: return "Queued";
        case NodeStateLocal::Dynamic: return "Dynamic";
        case NodeStateLocal::Resident: return "Resident";
        case NodeStateLocal::Shared: return "Shared";
        case NodeStateLocal::Pending: return "Pending";
        case NodeStateLocal::Looping: return "Looping";
        case NodeStateLocal::Duplicate: return "Duplicate";
        case NodeStateLocal::Idle: return "Idle";
        case NodeStateLocal::Ready: return "Ready";
        case NodeStateLocal::Occluded: return "Occluded";
        case NodeStateLocal::Draining: return "Draining";
        case NodeStateLocal::Culled: return "Culled";
    }
    return "?";
}

inline uint32_t hashLayerMix(const void* data, size_t n, uint32_t seed = 0xF1AFA26Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xAC1BA50Fu; k = (k << 14) | (k >> 18); k *= 0xE8DE0B07u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xCD82BA45u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xAC1BA50Fu; t = (t << 14) | (t >> 18); t *= 0xE8DE0B07u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashSpanMix(const void* data, size_t n, uint32_t seed = 0xF466A251u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x23B3A0AFu; k = (k << 12) | (k >> 20); k *= 0x946CCFE7u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xDD59EB4Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x23B3A0AFu; t = (t << 12) | (t >> 20); t *= 0x946CCFE7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class BucketMode : uint16_t {
    Dynamic = 0,
    Acked = 2,
    Sleeping = 4,
    Unique = 12,
    Sequenced = 16,
    Awake = 10,
    Visible = 13,
    Ordered = 7,
    Static = 17,
    Late = 36,
    Reliable = 20,
    Open = 11,
    None = 14,
    Ready = 26,
    Kinematic = 28,
    Duplicate = 30,
    Streaming = 18,
    Idle = 19,
    Retired = 72,
    Draining = 21,
    Resolved = 22,
    Authoritative = 84,
    Muted = 23,
    Staged = 24,
    Evicted = 25,
    Locked = 100,
    Clean = 52,
    Corrected = 54,
    Unreliable = 29,
    Ducked = 31,
    Closed = 120,
    Resident = 124,
    Stalled = 32,
    Interpolated = 66,
    Sensor = 136
};
inline const char* toString(BucketMode v) {
    switch (v) {
        case BucketMode::Dynamic: return "Dynamic";
        case BucketMode::Acked: return "Acked";
        case BucketMode::Sleeping: return "Sleeping";
        case BucketMode::Unique: return "Unique";
        case BucketMode::Sequenced: return "Sequenced";
        case BucketMode::Awake: return "Awake";
        case BucketMode::Visible: return "Visible";
        case BucketMode::Ordered: return "Ordered";
        case BucketMode::Static: return "Static";
        case BucketMode::Late: return "Late";
        case BucketMode::Reliable: return "Reliable";
        case BucketMode::Open: return "Open";
        case BucketMode::None: return "None";
        case BucketMode::Ready: return "Ready";
        case BucketMode::Kinematic: return "Kinematic";
        case BucketMode::Duplicate: return "Duplicate";
        case BucketMode::Streaming: return "Streaming";
        case BucketMode::Idle: return "Idle";
        case BucketMode::Retired: return "Retired";
        case BucketMode::Draining: return "Draining";
        case BucketMode::Resolved: return "Resolved";
        case BucketMode::Authoritative: return "Authoritative";
        case BucketMode::Muted: return "Muted";
        case BucketMode::Staged: return "Staged";
        case BucketMode::Evicted: return "Evicted";
        case BucketMode::Locked: return "Locked";
        case BucketMode::Clean: return "Clean";
        case BucketMode::Corrected: return "Corrected";
        case BucketMode::Unreliable: return "Unreliable";
        case BucketMode::Ducked: return "Ducked";
        case BucketMode::Closed: return "Closed";
        case BucketMode::Resident: return "Resident";
        case BucketMode::Stalled: return "Stalled";
        case BucketMode::Interpolated: return "Interpolated";
        case BucketMode::Sensor: return "Sensor";
    }
    return "?";
}

// EpochSink: ring of formatted log records; oldest overwritten when full.
class EpochSink {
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

enum class TokenModeMt : uint16_t {
    Trigger = 0,
    Stalled = 1,
    Muted = 2,
    Sensor = 12,
    Reliable = 4,
    Occluded = 10,
    Locked = 24,
    Visible = 14,
    Resident = 16,
    Streaming = 9,
    Authoritative = 11,
    Acked = 44,
    Ready = 13,
    Unique = 52,
    Retired = 56,
    Sleeping = 15,
    Staged = 64,
    Corrected = 17,
    Looping = 18,
    Pending = 19,
    Ordered = 20,
    Static = 84,
    Shared = 88,
    OneShot = 23,
    Active = 25,
    Interpolated = 100,
    Draining = 104,
    Closed = 27,
    Culled = 28,
    Unreliable = 116,
    Duplicate = 60,
    Sequenced = 31,
    Evicted = 32,
    Queued = 132,
    Late = 34,
    Ducked = 140,
    Faded = 72
};
inline const char* toString(TokenModeMt v) {
    switch (v) {
        case TokenModeMt::Trigger: return "Trigger";
        case TokenModeMt::Stalled: return "Stalled";
        case TokenModeMt::Muted: return "Muted";
        case TokenModeMt::Sensor: return "Sensor";
        case TokenModeMt::Reliable: return "Reliable";
        case TokenModeMt::Occluded: return "Occluded";
        case TokenModeMt::Locked: return "Locked";
        case TokenModeMt::Visible: return "Visible";
        case TokenModeMt::Resident: return "Resident";
        case TokenModeMt::Streaming: return "Streaming";
        case TokenModeMt::Authoritative: return "Authoritative";
        case TokenModeMt::Acked: return "Acked";
        case TokenModeMt::Ready: return "Ready";
        case TokenModeMt::Unique: return "Unique";
        case TokenModeMt::Retired: return "Retired";
        case TokenModeMt::Sleeping: return "Sleeping";
        case TokenModeMt::Staged: return "Staged";
        case TokenModeMt::Corrected: return "Corrected";
        case TokenModeMt::Looping: return "Looping";
        case TokenModeMt::Pending: return "Pending";
        case TokenModeMt::Ordered: return "Ordered";
        case TokenModeMt::Static: return "Static";
        case TokenModeMt::Shared: return "Shared";
        case TokenModeMt::OneShot: return "OneShot";
        case TokenModeMt::Active: return "Active";
        case TokenModeMt::Interpolated: return "Interpolated";
        case TokenModeMt::Draining: return "Draining";
        case TokenModeMt::Closed: return "Closed";
        case TokenModeMt::Culled: return "Culled";
        case TokenModeMt::Unreliable: return "Unreliable";
        case TokenModeMt::Duplicate: return "Duplicate";
        case TokenModeMt::Sequenced: return "Sequenced";
        case TokenModeMt::Evicted: return "Evicted";
        case TokenModeMt::Queued: return "Queued";
        case TokenModeMt::Late: return "Late";
        case TokenModeMt::Ducked: return "Ducked";
        case TokenModeMt::Faded: return "Faded";
    }
    return "?";
}

} // namespace ath::render
