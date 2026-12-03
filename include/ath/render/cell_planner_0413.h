// include/ath/render/cell_planner_0413.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <string>
#include <cstdint>
#include <vector>
#include <cstring>
#include <algorithm>
#include <new>
#include <thread>
#include <cmath>
#include <condition_variable>
#include <array>
#include "ath/core/slot_buffer_0190.h"

namespace ath::render {

static constexpr const char* kBuild_0413 = "41.30-beta";

// ChannelVec: 3-component vector helpers.
struct ChannelVec { float x, y, z; };
inline ChannelVec operator+(ChannelVec a, ChannelVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVec operator-(ChannelVec a, ChannelVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVec operator*(ChannelVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVec a, ChannelVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVec cross(ChannelVec a, ChannelVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVec a) { return std::sqrt(dot(a, a)); }
inline ChannelVec normalize(ChannelVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ChannelVec{0, 0, 0}; }
inline ChannelVec lerp(ChannelVec a, ChannelVec b, float t) { return a + (b - a) * t; }

// SlotSink: ring of formatted log records; oldest overwritten when full.
class SlotSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// SocketRegistryMt: generation-counted resource handles for frame-graph passes.
struct HandleSocketRegistryMt { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class SocketRegistryMt {
public:
    HandleSocketRegistryMt create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleSocketRegistryMt h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleSocketRegistryMt h) {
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

enum class NodeStateEx : uint16_t {
    Corrected = 0,
    OneShot = 1,
    None = 8,
    Reliable = 6,
    Faded = 4,
    Ducked = 10,
    Pending = 7,
    Staged = 9,
    Visible = 32,
    Queued = 18,
    Lost = 11,
    Closed = 22,
    Idle = 12,
    Trigger = 13,
    Sequenced = 14,
    Late = 15,
    Duplicate = 16
};
inline const char* toString(NodeStateEx v) {
    switch (v) {
        case NodeStateEx::Corrected: return "Corrected";
        case NodeStateEx::OneShot: return "OneShot";
        case NodeStateEx::None: return "None";
        case NodeStateEx::Reliable: return "Reliable";
        case NodeStateEx::Faded: return "Faded";
        case NodeStateEx::Ducked: return "Ducked";
        case NodeStateEx::Pending: return "Pending";
        case NodeStateEx::Staged: return "Staged";
        case NodeStateEx::Visible: return "Visible";
        case NodeStateEx::Queued: return "Queued";
        case NodeStateEx::Lost: return "Lost";
        case NodeStateEx::Closed: return "Closed";
        case NodeStateEx::Idle: return "Idle";
        case NodeStateEx::Trigger: return "Trigger";
        case NodeStateEx::Sequenced: return "Sequenced";
        case NodeStateEx::Late: return "Late";
        case NodeStateEx::Duplicate: return "Duplicate";
    }
    return "?";
}

enum class BatchKindSparse : uint16_t {
    Shared = 0,
    Reliable = 2,
    None = 3,
    Culled = 4,
    Faded = 5,
    Interpolated = 20,
    Awake = 6,
    Late = 28,
    Lost = 8,
    Trigger = 9,
    Stalled = 40,
    Looping = 11,
    Locked = 12,
    Muted = 13,
    Dynamic = 56,
    Draining = 60,
    Sensor = 32,
    Streaming = 68,
    Retired = 18,
    Static = 38,
    Resident = 21,
    Sequenced = 22,
    Predicted = 23,
    Resolved = 46,
    Ducked = 96,
    Visible = 100,
    Acked = 104
};
inline const char* toString(BatchKindSparse v) {
    switch (v) {
        case BatchKindSparse::Shared: return "Shared";
        case BatchKindSparse::Reliable: return "Reliable";
        case BatchKindSparse::None: return "None";
        case BatchKindSparse::Culled: return "Culled";
        case BatchKindSparse::Faded: return "Faded";
        case BatchKindSparse::Interpolated: return "Interpolated";
        case BatchKindSparse::Awake: return "Awake";
        case BatchKindSparse::Late: return "Late";
        case BatchKindSparse::Lost: return "Lost";
        case BatchKindSparse::Trigger: return "Trigger";
        case BatchKindSparse::Stalled: return "Stalled";
        case BatchKindSparse::Looping: return "Looping";
        case BatchKindSparse::Locked: return "Locked";
        case BatchKindSparse::Muted: return "Muted";
        case BatchKindSparse::Dynamic: return "Dynamic";
        case BatchKindSparse::Draining: return "Draining";
        case BatchKindSparse::Sensor: return "Sensor";
        case BatchKindSparse::Streaming: return "Streaming";
        case BatchKindSparse::Retired: return "Retired";
        case BatchKindSparse::Static: return "Static";
        case BatchKindSparse::Resident: return "Resident";
        case BatchKindSparse::Sequenced: return "Sequenced";
        case BatchKindSparse::Predicted: return "Predicted";
        case BatchKindSparse::Resolved: return "Resolved";
        case BatchKindSparse::Ducked: return "Ducked";
        case BatchKindSparse::Visible: return "Visible";
        case BatchKindSparse::Acked: return "Acked";
    }
    return "?";
}

inline uint32_t hashTileMix(const void* data, size_t n, uint32_t seed = 0x484DB898u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2A9F910Fu; k = (k << 15) | (k >> 17); k *= 0x3B8671EDu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xD966D163u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2A9F910Fu; t = (t << 15) | (t >> 17); t *= 0x3B8671EDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class ChannelState : uint16_t {
    Locked = 0,
    Ready = 1,
    Reliable = 2,
    Interpolated = 6,
    Resolved = 16,
    Sequenced = 5,
    Faded = 24,
    Corrected = 7,
    None = 8,
    Draining = 18,
    Awake = 20,
    Active = 44,
    Clean = 48,
    Acked = 13,
    Retired = 14,
    Unreliable = 15,
    Ordered = 17,
    OneShot = 68,
    Dirty = 19,
    Evicted = 21,
    Occluded = 22,
    Looping = 23,
    Idle = 25,
    Streaming = 46,
    Predicted = 26
};
inline const char* toString(ChannelState v) {
    switch (v) {
        case ChannelState::Locked: return "Locked";
        case ChannelState::Ready: return "Ready";
        case ChannelState::Reliable: return "Reliable";
        case ChannelState::Interpolated: return "Interpolated";
        case ChannelState::Resolved: return "Resolved";
        case ChannelState::Sequenced: return "Sequenced";
        case ChannelState::Faded: return "Faded";
        case ChannelState::Corrected: return "Corrected";
        case ChannelState::None: return "None";
        case ChannelState::Draining: return "Draining";
        case ChannelState::Awake: return "Awake";
        case ChannelState::Active: return "Active";
        case ChannelState::Clean: return "Clean";
        case ChannelState::Acked: return "Acked";
        case ChannelState::Retired: return "Retired";
        case ChannelState::Unreliable: return "Unreliable";
        case ChannelState::Ordered: return "Ordered";
        case ChannelState::OneShot: return "OneShot";
        case ChannelState::Dirty: return "Dirty";
        case ChannelState::Evicted: return "Evicted";
        case ChannelState::Occluded: return "Occluded";
        case ChannelState::Looping: return "Looping";
        case ChannelState::Idle: return "Idle";
        case ChannelState::Streaming: return "Streaming";
        case ChannelState::Predicted: return "Predicted";
    }
    return "?";
}

inline uint32_t hashCursorMix(const void* data, size_t n, uint32_t seed = 0xE45CA1ACu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9750350Fu; k = (k << 13) | (k >> 19); k *= 0x413E2175u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xC9742B42u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9750350Fu; t = (t << 13) | (t >> 19); t *= 0x413E2175u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FrameVecLocal: 3-component vector helpers.
struct FrameVecLocal { float x, y, z; };
inline FrameVecLocal operator+(FrameVecLocal a, FrameVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVecLocal operator-(FrameVecLocal a, FrameVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVecLocal operator*(FrameVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVecLocal a, FrameVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVecLocal cross(FrameVecLocal a, FrameVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVecLocal a) { return std::sqrt(dot(a, a)); }
inline FrameVecLocal normalize(FrameVecLocal a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : FrameVecLocal{0, 0, 0}; }
inline FrameVecLocal lerp(FrameVecLocal a, FrameVecLocal b, float t) { return a + (b - a) * t; }

// HandleRegistryLite: generation-counted resource handles for frame-graph passes.
struct HandleHandleRegistryLite { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class HandleRegistryLite {
public:
    HandleHandleRegistryLite create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleHandleRegistryLite h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleHandleRegistryLite h) {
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

// IslandVec: 3-component vector helpers.
struct IslandVec { float x, y, z; };
inline IslandVec operator+(IslandVec a, IslandVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVec operator-(IslandVec a, IslandVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVec operator*(IslandVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVec a, IslandVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVec cross(IslandVec a, IslandVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVec a) { return std::sqrt(dot(a, a)); }
inline IslandVec normalize(IslandVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : IslandVec{0, 0, 0}; }
inline IslandVec lerp(IslandVec a, IslandVec b, float t) { return a + (b - a) * t; }

enum class SpanMode : uint16_t {
    OneShot = 0,
    Acked = 1,
    Draining = 8,
    Resolved = 3,
    Sensor = 16,
    Ordered = 20,
    Predicted = 6,
    Sequenced = 14,
    Locked = 9,
    Shared = 36,
    Kinematic = 10,
    Duplicate = 11,
    Staged = 12,
    Faded = 13,
    Ducked = 15,
    Stalled = 60,
    Culled = 17,
    Dynamic = 18,
    Pending = 37,
    Trigger = 19,
    Queued = 21
};
inline const char* toString(SpanMode v) {
    switch (v) {
        case SpanMode::OneShot: return "OneShot";
        case SpanMode::Acked: return "Acked";
        case SpanMode::Draining: return "Draining";
        case SpanMode::Resolved: return "Resolved";
        case SpanMode::Sensor: return "Sensor";
        case SpanMode::Ordered: return "Ordered";
        case SpanMode::Predicted: return "Predicted";
        case SpanMode::Sequenced: return "Sequenced";
        case SpanMode::Locked: return "Locked";
        case SpanMode::Shared: return "Shared";
        case SpanMode::Kinematic: return "Kinematic";
        case SpanMode::Duplicate: return "Duplicate";
        case SpanMode::Staged: return "Staged";
        case SpanMode::Faded: return "Faded";
        case SpanMode::Ducked: return "Ducked";
        case SpanMode::Stalled: return "Stalled";
        case SpanMode::Culled: return "Culled";
        case SpanMode::Dynamic: return "Dynamic";
        case SpanMode::Pending: return "Pending";
        case SpanMode::Trigger: return "Trigger";
        case SpanMode::Queued: return "Queued";
    }
    return "?";
}

// PixelSinkDense: ring of formatted log records; oldest overwritten when full.
class PixelSinkDense {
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

enum class ShardStateLite : uint16_t {
    Clean = 0,
    Duplicate = 4,
    Open = 2,
    Sensor = 3,
    Late = 5,
    Sequenced = 20,
    Interpolated = 6,
    Idle = 7,
    Queued = 8,
    Trigger = 36,
    Muted = 10,
    Stalled = 22,
    OneShot = 12,
    Staged = 26,
    Locked = 28,
    Static = 30,
    Reliable = 16
};
inline const char* toString(ShardStateLite v) {
    switch (v) {
        case ShardStateLite::Clean: return "Clean";
        case ShardStateLite::Duplicate: return "Duplicate";
        case ShardStateLite::Open: return "Open";
        case ShardStateLite::Sensor: return "Sensor";
        case ShardStateLite::Late: return "Late";
        case ShardStateLite::Sequenced: return "Sequenced";
        case ShardStateLite::Interpolated: return "Interpolated";
        case ShardStateLite::Idle: return "Idle";
        case ShardStateLite::Queued: return "Queued";
        case ShardStateLite::Trigger: return "Trigger";
        case ShardStateLite::Muted: return "Muted";
        case ShardStateLite::Stalled: return "Stalled";
        case ShardStateLite::OneShot: return "OneShot";
        case ShardStateLite::Staged: return "Staged";
        case ShardStateLite::Locked: return "Locked";
        case ShardStateLite::Static: return "Static";
        case ShardStateLite::Reliable: return "Reliable";
    }
    return "?";
}

inline uint32_t hashBatchMixFast(const void* data, size_t n, uint32_t seed = 0x94B40D2Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x881F9D77u; k = (k << 15) | (k >> 17); k *= 0xFA070B75u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xDCB65AE1u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x881F9D77u; t = (t << 15) | (t >> 17); t *= 0xFA070B75u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
