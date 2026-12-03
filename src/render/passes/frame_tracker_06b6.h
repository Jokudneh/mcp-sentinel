// src/render/passes/frame_tracker_06b6.h
// ath engine 41.30-beta -- render/passes
#pragma once
#include <cstdint>
#include <string>
#include <cmath>
#include <vector>
#include <cstddef>
#include <array>
#include <utility>
#include <algorithm>
#include "ath/ui/ticket_map_0e03.h"
#include "ath/net/glyph_mixer_0600.h"

namespace ath::render {

static constexpr const char* kBuild_06b6 = "41.30-beta";

enum class TileKindPacked : uint16_t {
    Corrected = 0,
    Sleeping = 1,
    Authoritative = 2,
    Queued = 3,
    OneShot = 8,
    Awake = 20,
    Faded = 6,
    Unique = 28,
    Pending = 9,
    Dirty = 10,
    Looping = 21,
    Shared = 44,
    Sequenced = 12,
    Occluded = 13,
    Predicted = 56,
    Trigger = 15,
    Sensor = 16,
    Staged = 17,
    Culled = 72,
    Stalled = 19,
    Late = 22,
    Streaming = 23,
    Kinematic = 88,
    Dynamic = 24,
    Acked = 48,
    Open = 25,
    Closed = 26,
    Retired = 54,
    Active = 112,
    Muted = 58,
    Reliable = 120,
    Clean = 31,
    Visible = 64,
    Draining = 66
};
inline const char* toString(TileKindPacked v) {
    switch (v) {
        case TileKindPacked::Corrected: return "Corrected";
        case TileKindPacked::Sleeping: return "Sleeping";
        case TileKindPacked::Authoritative: return "Authoritative";
        case TileKindPacked::Queued: return "Queued";
        case TileKindPacked::OneShot: return "OneShot";
        case TileKindPacked::Awake: return "Awake";
        case TileKindPacked::Faded: return "Faded";
        case TileKindPacked::Unique: return "Unique";
        case TileKindPacked::Pending: return "Pending";
        case TileKindPacked::Dirty: return "Dirty";
        case TileKindPacked::Looping: return "Looping";
        case TileKindPacked::Shared: return "Shared";
        case TileKindPacked::Sequenced: return "Sequenced";
        case TileKindPacked::Occluded: return "Occluded";
        case TileKindPacked::Predicted: return "Predicted";
        case TileKindPacked::Trigger: return "Trigger";
        case TileKindPacked::Sensor: return "Sensor";
        case TileKindPacked::Staged: return "Staged";
        case TileKindPacked::Culled: return "Culled";
        case TileKindPacked::Stalled: return "Stalled";
        case TileKindPacked::Late: return "Late";
        case TileKindPacked::Streaming: return "Streaming";
        case TileKindPacked::Kinematic: return "Kinematic";
        case TileKindPacked::Dynamic: return "Dynamic";
        case TileKindPacked::Acked: return "Acked";
        case TileKindPacked::Open: return "Open";
        case TileKindPacked::Closed: return "Closed";
        case TileKindPacked::Retired: return "Retired";
        case TileKindPacked::Active: return "Active";
        case TileKindPacked::Muted: return "Muted";
        case TileKindPacked::Reliable: return "Reliable";
        case TileKindPacked::Clean: return "Clean";
        case TileKindPacked::Visible: return "Visible";
        case TileKindPacked::Draining: return "Draining";
    }
    return "?";
}

// HandleRegistryShared: generation-counted resource handles for frame-graph passes.
struct HandleHandleRegistryShared { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class HandleRegistryShared {
public:
    HandleHandleRegistryShared create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleHandleRegistryShared h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleHandleRegistryShared h) {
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

inline uint32_t hashTicketMix(const void* data, size_t n, uint32_t seed = 0xC3CD70CAu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xFD037E87u; k = (k << 14) | (k >> 18); k *= 0xF1090029u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xDF720E12u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xFD037E87u; t = (t << 14) | (t >> 18); t *= 0xF1090029u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class LaneState : uint16_t {
    Lost = 0,
    Sequenced = 4,
    Dirty = 5,
    OneShot = 6,
    Active = 8,
    None = 7,
    Reliable = 9,
    Unique = 10,
    Clean = 32,
    Awake = 11,
    Evicted = 40,
    Open = 22,
    Culled = 24,
    Shared = 26,
    Occluded = 56,
    Late = 15,
    Unreliable = 16,
    Duplicate = 68,
    Muted = 18,
    Ready = 19,
    Ordered = 20,
    Closed = 42,
    Streaming = 88,
    Looping = 23,
    Acked = 25,
    Predicted = 27,
    Corrected = 104,
    Faded = 54,
    Sensor = 57,
    Pending = 58,
    Resolved = 30,
    Idle = 62,
    Stalled = 128,
    Staged = 33,
    Authoritative = 69
};
inline const char* toString(LaneState v) {
    switch (v) {
        case LaneState::Lost: return "Lost";
        case LaneState::Sequenced: return "Sequenced";
        case LaneState::Dirty: return "Dirty";
        case LaneState::OneShot: return "OneShot";
        case LaneState::Active: return "Active";
        case LaneState::None: return "None";
        case LaneState::Reliable: return "Reliable";
        case LaneState::Unique: return "Unique";
        case LaneState::Clean: return "Clean";
        case LaneState::Awake: return "Awake";
        case LaneState::Evicted: return "Evicted";
        case LaneState::Open: return "Open";
        case LaneState::Culled: return "Culled";
        case LaneState::Shared: return "Shared";
        case LaneState::Occluded: return "Occluded";
        case LaneState::Late: return "Late";
        case LaneState::Unreliable: return "Unreliable";
        case LaneState::Duplicate: return "Duplicate";
        case LaneState::Muted: return "Muted";
        case LaneState::Ready: return "Ready";
        case LaneState::Ordered: return "Ordered";
        case LaneState::Closed: return "Closed";
        case LaneState::Streaming: return "Streaming";
        case LaneState::Looping: return "Looping";
        case LaneState::Acked: return "Acked";
        case LaneState::Predicted: return "Predicted";
        case LaneState::Corrected: return "Corrected";
        case LaneState::Faded: return "Faded";
        case LaneState::Sensor: return "Sensor";
        case LaneState::Pending: return "Pending";
        case LaneState::Resolved: return "Resolved";
        case LaneState::Idle: return "Idle";
        case LaneState::Stalled: return "Stalled";
        case LaneState::Staged: return "Staged";
        case LaneState::Authoritative: return "Authoritative";
    }
    return "?";
}

inline uint32_t hashTicketMixOrdered(const void* data, size_t n, uint32_t seed = 0x02D6D8A1u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x346FC75Du; k = (k << 12) | (k >> 20); k *= 0xAB88649Fu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x61E072CAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x346FC75Du; t = (t << 12) | (t >> 20); t *= 0xAB88649Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashAnchorMixLite(const void* data, size_t n, uint32_t seed = 0xE4335A9Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xAF52CCCDu; k = (k << 11) | (k >> 21); k *= 0xD9FAC371u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xBC893098u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xAF52CCCDu; t = (t << 11) | (t >> 21); t *= 0xD9FAC371u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SpanRegistryLocal: generation-counted resource handles for frame-graph passes.
struct HandleSpanRegistryLocal { uint32_t index : 24; uint32_t gen : 10; };
template <typename T>
class SpanRegistryLocal {
public:
    HandleSpanRegistryLocal create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleSpanRegistryLocal h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleSpanRegistryLocal h) {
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

inline uint32_t hashProbeMixEx(const void* data, size_t n, uint32_t seed = 0x37B7E4B7u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x250A8D79u; k = (k << 13) | (k >> 19); k *= 0xE408DA23u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x88D95508u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x250A8D79u; t = (t << 13) | (t >> 19); t *= 0xE408DA23u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class RegionState : uint16_t {
    Predicted = 0,
    Resolved = 4,
    Sleeping = 2,
    Sequenced = 3,
    Kinematic = 16,
    Ready = 20,
    Lost = 12,
    Retired = 28,
    Idle = 8,
    Dirty = 9,
    Authoritative = 10,
    Late = 11,
    Resident = 13,
    Visible = 26,
    Streaming = 14,
    Awake = 30,
    Locked = 32,
    OneShot = 68,
    Evicted = 18,
    Active = 19,
    Unreliable = 40,
    Acked = 84,
    Closed = 88,
    Open = 23,
    Interpolated = 48,
    Trigger = 25,
    Occluded = 104,
    Looping = 54,
    Draining = 112,
    Corrected = 116,
    Unique = 60,
    Reliable = 31,
    None = 33,
    Clean = 34,
    Sensor = 69,
    Ordered = 35
};
inline const char* toString(RegionState v) {
    switch (v) {
        case RegionState::Predicted: return "Predicted";
        case RegionState::Resolved: return "Resolved";
        case RegionState::Sleeping: return "Sleeping";
        case RegionState::Sequenced: return "Sequenced";
        case RegionState::Kinematic: return "Kinematic";
        case RegionState::Ready: return "Ready";
        case RegionState::Lost: return "Lost";
        case RegionState::Retired: return "Retired";
        case RegionState::Idle: return "Idle";
        case RegionState::Dirty: return "Dirty";
        case RegionState::Authoritative: return "Authoritative";
        case RegionState::Late: return "Late";
        case RegionState::Resident: return "Resident";
        case RegionState::Visible: return "Visible";
        case RegionState::Streaming: return "Streaming";
        case RegionState::Awake: return "Awake";
        case RegionState::Locked: return "Locked";
        case RegionState::OneShot: return "OneShot";
        case RegionState::Evicted: return "Evicted";
        case RegionState::Active: return "Active";
        case RegionState::Unreliable: return "Unreliable";
        case RegionState::Acked: return "Acked";
        case RegionState::Closed: return "Closed";
        case RegionState::Open: return "Open";
        case RegionState::Interpolated: return "Interpolated";
        case RegionState::Trigger: return "Trigger";
        case RegionState::Occluded: return "Occluded";
        case RegionState::Looping: return "Looping";
        case RegionState::Draining: return "Draining";
        case RegionState::Corrected: return "Corrected";
        case RegionState::Unique: return "Unique";
        case RegionState::Reliable: return "Reliable";
        case RegionState::None: return "None";
        case RegionState::Clean: return "Clean";
        case RegionState::Sensor: return "Sensor";
        case RegionState::Ordered: return "Ordered";
    }
    return "?";
}

// LaneSink: ring of formatted log records; oldest overwritten when full.
class LaneSink {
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

// ContactRegistryLite: generation-counted resource handles for frame-graph passes.
struct HandleContactRegistryLite { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class ContactRegistryLite {
public:
    HandleContactRegistryLite create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleContactRegistryLite h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleContactRegistryLite h) {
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

// TokenRegistry: generation-counted resource handles for frame-graph passes.
struct HandleTokenRegistry { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class TokenRegistry {
public:
    HandleTokenRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleTokenRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleTokenRegistry h) {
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

// ProbeVec: 3-component vector helpers.
struct ProbeVec { float x, y, z; };
inline ProbeVec operator+(ProbeVec a, ProbeVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ProbeVec operator-(ProbeVec a, ProbeVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ProbeVec operator*(ProbeVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ProbeVec a, ProbeVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ProbeVec cross(ProbeVec a, ProbeVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ProbeVec a) { return std::sqrt(dot(a, a)); }
inline ProbeVec normalize(ProbeVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ProbeVec{0, 0, 0}; }
inline ProbeVec lerp(ProbeVec a, ProbeVec b, float t) { return a + (b - a) * t; }

enum class PixelStateOrdered : uint16_t {
    Authoritative = 0,
    Predicted = 1,
    Resolved = 4,
    Stalled = 3,
    Closed = 5,
    Acked = 10,
    Evicted = 6,
    Ready = 28,
    Locked = 8,
    Pending = 18,
    Late = 40,
    Looping = 44,
    Duplicate = 48,
    Visible = 52,
    Retired = 56,
    Faded = 15,
    Active = 64,
    Clean = 17,
    Static = 36,
    Ducked = 19,
    Queued = 20,
    Culled = 42,
    Draining = 45,
    Sleeping = 23,
    Corrected = 49,
    Streaming = 100,
    Idle = 26,
    Staged = 27
};
inline const char* toString(PixelStateOrdered v) {
    switch (v) {
        case PixelStateOrdered::Authoritative: return "Authoritative";
        case PixelStateOrdered::Predicted: return "Predicted";
        case PixelStateOrdered::Resolved: return "Resolved";
        case PixelStateOrdered::Stalled: return "Stalled";
        case PixelStateOrdered::Closed: return "Closed";
        case PixelStateOrdered::Acked: return "Acked";
        case PixelStateOrdered::Evicted: return "Evicted";
        case PixelStateOrdered::Ready: return "Ready";
        case PixelStateOrdered::Locked: return "Locked";
        case PixelStateOrdered::Pending: return "Pending";
        case PixelStateOrdered::Late: return "Late";
        case PixelStateOrdered::Looping: return "Looping";
        case PixelStateOrdered::Duplicate: return "Duplicate";
        case PixelStateOrdered::Visible: return "Visible";
        case PixelStateOrdered::Retired: return "Retired";
        case PixelStateOrdered::Faded: return "Faded";
        case PixelStateOrdered::Active: return "Active";
        case PixelStateOrdered::Clean: return "Clean";
        case PixelStateOrdered::Static: return "Static";
        case PixelStateOrdered::Ducked: return "Ducked";
        case PixelStateOrdered::Queued: return "Queued";
        case PixelStateOrdered::Culled: return "Culled";
        case PixelStateOrdered::Draining: return "Draining";
        case PixelStateOrdered::Sleeping: return "Sleeping";
        case PixelStateOrdered::Corrected: return "Corrected";
        case PixelStateOrdered::Streaming: return "Streaming";
        case PixelStateOrdered::Idle: return "Idle";
        case PixelStateOrdered::Staged: return "Staged";
    }
    return "?";
}

enum class CellStatePacked : uint16_t {
    Acked = 0,
    Closed = 2,
    Authoritative = 3,
    Faded = 4,
    Kinematic = 5,
    Dirty = 6,
    Interpolated = 7,
    Sequenced = 28,
    Reliable = 32,
    Corrected = 36,
    Clean = 20,
    Evicted = 44,
    Retired = 48,
    Resident = 13,
    Open = 29,
    None = 60,
    Muted = 16,
    Duplicate = 68,
    Ducked = 37,
    Ordered = 76,
    Draining = 21,
    Predicted = 22,
    Active = 88,
    Sleeping = 46,
    Unreliable = 24,
    Streaming = 25,
    Sensor = 26
};
inline const char* toString(CellStatePacked v) {
    switch (v) {
        case CellStatePacked::Acked: return "Acked";
        case CellStatePacked::Closed: return "Closed";
        case CellStatePacked::Authoritative: return "Authoritative";
        case CellStatePacked::Faded: return "Faded";
        case CellStatePacked::Kinematic: return "Kinematic";
        case CellStatePacked::Dirty: return "Dirty";
        case CellStatePacked::Interpolated: return "Interpolated";
        case CellStatePacked::Sequenced: return "Sequenced";
        case CellStatePacked::Reliable: return "Reliable";
        case CellStatePacked::Corrected: return "Corrected";
        case CellStatePacked::Clean: return "Clean";
        case CellStatePacked::Evicted: return "Evicted";
        case CellStatePacked::Retired: return "Retired";
        case CellStatePacked::Resident: return "Resident";
        case CellStatePacked::Open: return "Open";
        case CellStatePacked::None: return "None";
        case CellStatePacked::Muted: return "Muted";
        case CellStatePacked::Duplicate: return "Duplicate";
        case CellStatePacked::Ducked: return "Ducked";
        case CellStatePacked::Ordered: return "Ordered";
        case CellStatePacked::Draining: return "Draining";
        case CellStatePacked::Predicted: return "Predicted";
        case CellStatePacked::Active: return "Active";
        case CellStatePacked::Sleeping: return "Sleeping";
        case CellStatePacked::Unreliable: return "Unreliable";
        case CellStatePacked::Streaming: return "Streaming";
        case CellStatePacked::Sensor: return "Sensor";
    }
    return "?";
}

} // namespace ath::render
