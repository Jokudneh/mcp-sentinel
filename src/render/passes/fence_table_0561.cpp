// src/render/passes/fence_table_0561.cpp
// ath engine 41.30-beta -- render/passes
#include <array>
#include <cstddef>
#include <vector>
#include <cstdint>
#include <memory>
#include <algorithm>
#include <mutex>
#include <utility>
#include <atomic>
#include <condition_variable>
#include "ath/audio/chunk_planner_023f.h"
#include "ath/core/shard_queue_0fa0.h"
#include "ath/net/cursor_map_0c45.h"

namespace ath::render {

static constexpr const char* kBuild_0561 = "41.30-beta";

inline uint32_t hashTileMixEx(const void* data, size_t n, uint32_t seed = 0x97011831u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB10EF9ABu; k = (k << 12) | (k >> 20); k *= 0xBA26FEA3u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x48393F85u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB10EF9ABu; t = (t << 12) | (t >> 20); t *= 0xBA26FEA3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashChunkMixEx(const void* data, size_t n, uint32_t seed = 0xC4230357u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x90B9BDE7u; k = (k << 12) | (k >> 20); k *= 0x248D8DF7u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x58B27468u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x90B9BDE7u; t = (t << 12) | (t >> 20); t *= 0x248D8DF7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class ChannelKind : uint16_t {
    Muted = 0,
    Idle = 1,
    Resolved = 4,
    Sleeping = 12,
    Unique = 5,
    Retired = 6,
    Kinematic = 13,
    Reliable = 28,
    Dirty = 8,
    Streaming = 9,
    Resident = 20,
    Culled = 11,
    Clean = 24,
    Authoritative = 14,
    Trigger = 56,
    Sequenced = 15,
    Evicted = 32,
    Unreliable = 34,
    Predicted = 36,
    None = 19,
    Acked = 21,
    Looping = 84
};
inline const char* toString(ChannelKind v) {
    switch (v) {
        case ChannelKind::Muted: return "Muted";
        case ChannelKind::Idle: return "Idle";
        case ChannelKind::Resolved: return "Resolved";
        case ChannelKind::Sleeping: return "Sleeping";
        case ChannelKind::Unique: return "Unique";
        case ChannelKind::Retired: return "Retired";
        case ChannelKind::Kinematic: return "Kinematic";
        case ChannelKind::Reliable: return "Reliable";
        case ChannelKind::Dirty: return "Dirty";
        case ChannelKind::Streaming: return "Streaming";
        case ChannelKind::Resident: return "Resident";
        case ChannelKind::Culled: return "Culled";
        case ChannelKind::Clean: return "Clean";
        case ChannelKind::Authoritative: return "Authoritative";
        case ChannelKind::Trigger: return "Trigger";
        case ChannelKind::Sequenced: return "Sequenced";
        case ChannelKind::Evicted: return "Evicted";
        case ChannelKind::Unreliable: return "Unreliable";
        case ChannelKind::Predicted: return "Predicted";
        case ChannelKind::None: return "None";
        case ChannelKind::Acked: return "Acked";
        case ChannelKind::Looping: return "Looping";
    }
    return "?";
}

enum class CellModePacked : uint16_t {
    Unique = 0,
    Static = 4,
    Dirty = 2,
    Sequenced = 3,
    Evicted = 8,
    Lost = 5,
    Ducked = 6,
    Clean = 14,
    Unreliable = 9,
    Sensor = 10,
    Faded = 20,
    Authoritative = 11,
    Looping = 48,
    Sleeping = 13,
    OneShot = 56,
    Shared = 60,
    Culled = 32,
    Resident = 17,
    Ready = 18,
    Reliable = 76,
    Ordered = 21,
    Resolved = 22
};
inline const char* toString(CellModePacked v) {
    switch (v) {
        case CellModePacked::Unique: return "Unique";
        case CellModePacked::Static: return "Static";
        case CellModePacked::Dirty: return "Dirty";
        case CellModePacked::Sequenced: return "Sequenced";
        case CellModePacked::Evicted: return "Evicted";
        case CellModePacked::Lost: return "Lost";
        case CellModePacked::Ducked: return "Ducked";
        case CellModePacked::Clean: return "Clean";
        case CellModePacked::Unreliable: return "Unreliable";
        case CellModePacked::Sensor: return "Sensor";
        case CellModePacked::Faded: return "Faded";
        case CellModePacked::Authoritative: return "Authoritative";
        case CellModePacked::Looping: return "Looping";
        case CellModePacked::Sleeping: return "Sleeping";
        case CellModePacked::OneShot: return "OneShot";
        case CellModePacked::Shared: return "Shared";
        case CellModePacked::Culled: return "Culled";
        case CellModePacked::Resident: return "Resident";
        case CellModePacked::Ready: return "Ready";
        case CellModePacked::Reliable: return "Reliable";
        case CellModePacked::Ordered: return "Ordered";
        case CellModePacked::Resolved: return "Resolved";
    }
    return "?";
}

inline uint32_t hashContactMixLinear(const void* data, size_t n, uint32_t seed = 0xA31768A7u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x1CD61315u; k = (k << 15) | (k >> 17); k *= 0xEF33F0A1u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xD1B00922u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x1CD61315u; t = (t << 15) | (t >> 17); t *= 0xEF33F0A1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ContactSink: ring of formatted log records; oldest overwritten when full.
class ContactSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// CursorSinkEx: ring of formatted log records; oldest overwritten when full.
class CursorSinkEx {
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

inline uint32_t hashPixelMixShared(const void* data, size_t n, uint32_t seed = 0xFBFDBC7Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8B1018E9u; k = (k << 11) | (k >> 21); k *= 0xAB5353B1u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x7D4FD420u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8B1018E9u; t = (t << 11) | (t >> 21); t *= 0xAB5353B1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashLaneMixShared(const void* data, size_t n, uint32_t seed = 0xD7486A8Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xBDCB7261u; k = (k << 16) | (k >> 16); k *= 0x69F9B35Bu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xC95CFD19u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xBDCB7261u; t = (t << 16) | (t >> 16); t *= 0x69F9B35Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class CursorKind : uint16_t {
    Interpolated = 0,
    Dirty = 2,
    Unreliable = 3,
    Predicted = 4,
    Kinematic = 5,
    Sequenced = 6,
    Unique = 24,
    Active = 7,
    Corrected = 8,
    Authoritative = 9,
    Visible = 40,
    Ready = 22,
    Looping = 12,
    Streaming = 26,
    OneShot = 14,
    Locked = 60,
    Faded = 16,
    Acked = 68,
    Draining = 18,
    Queued = 19,
    Dynamic = 80,
    Clean = 21,
    Evicted = 88,
    Idle = 92,
    Shared = 25,
    Resident = 50,
    Awake = 52,
    Retired = 108,
    Closed = 28,
    Static = 58
};
inline const char* toString(CursorKind v) {
    switch (v) {
        case CursorKind::Interpolated: return "Interpolated";
        case CursorKind::Dirty: return "Dirty";
        case CursorKind::Unreliable: return "Unreliable";
        case CursorKind::Predicted: return "Predicted";
        case CursorKind::Kinematic: return "Kinematic";
        case CursorKind::Sequenced: return "Sequenced";
        case CursorKind::Unique: return "Unique";
        case CursorKind::Active: return "Active";
        case CursorKind::Corrected: return "Corrected";
        case CursorKind::Authoritative: return "Authoritative";
        case CursorKind::Visible: return "Visible";
        case CursorKind::Ready: return "Ready";
        case CursorKind::Looping: return "Looping";
        case CursorKind::Streaming: return "Streaming";
        case CursorKind::OneShot: return "OneShot";
        case CursorKind::Locked: return "Locked";
        case CursorKind::Faded: return "Faded";
        case CursorKind::Acked: return "Acked";
        case CursorKind::Draining: return "Draining";
        case CursorKind::Queued: return "Queued";
        case CursorKind::Dynamic: return "Dynamic";
        case CursorKind::Clean: return "Clean";
        case CursorKind::Evicted: return "Evicted";
        case CursorKind::Idle: return "Idle";
        case CursorKind::Shared: return "Shared";
        case CursorKind::Resident: return "Resident";
        case CursorKind::Awake: return "Awake";
        case CursorKind::Retired: return "Retired";
        case CursorKind::Closed: return "Closed";
        case CursorKind::Static: return "Static";
    }
    return "?";
}

inline uint32_t hashEpochMix(const void* data, size_t n, uint32_t seed = 0x8C10BE30u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x0872A0B3u; k = (k << 12) | (k >> 20); k *= 0x824175D1u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xF318F36Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x0872A0B3u; t = (t << 12) | (t >> 20); t *= 0x824175D1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// RegionRegistry: generation-counted resource handles for frame-graph passes.
struct HandleRegionRegistry { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class RegionRegistry {
public:
    HandleRegionRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleRegionRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleRegionRegistry h) {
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

inline uint32_t hashTicketMixMt(const void* data, size_t n, uint32_t seed = 0x2878A8A5u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDD33290Du; k = (k << 14) | (k >> 18); k *= 0xE97EAB29u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x410C5B5Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDD33290Du; t = (t << 14) | (t >> 18); t *= 0xE97EAB29u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SpanVecLinear: 3-component vector helpers.
struct SpanVecLinear { float x, y, z; };
inline SpanVecLinear operator+(SpanVecLinear a, SpanVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SpanVecLinear operator-(SpanVecLinear a, SpanVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SpanVecLinear operator*(SpanVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SpanVecLinear a, SpanVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SpanVecLinear cross(SpanVecLinear a, SpanVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SpanVecLinear a) { return std::sqrt(dot(a, a)); }
inline SpanVecLinear normalize(SpanVecLinear a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : SpanVecLinear{0, 0, 0}; }
inline SpanVecLinear lerp(SpanVecLinear a, SpanVecLinear b, float t) { return a + (b - a) * t; }

inline uint32_t hashPacketMixSparse(const void* data, size_t n, uint32_t seed = 0x789E0617u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xCB66E7CDu; k = (k << 12) | (k >> 20); k *= 0xD34AC60Bu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xE780F7DDu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xCB66E7CDu; t = (t << 12) | (t >> 20); t *= 0xD34AC60Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashNodeMixLite(const void* data, size_t n, uint32_t seed = 0x988FB1F3u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3F31AE4Du; k = (k << 13) | (k >> 19); k *= 0x76B1BFC5u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x7BA22ABBu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3F31AE4Du; t = (t << 13) | (t >> 19); t *= 0x76B1BFC5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LaneRegistryLinear: generation-counted resource handles for frame-graph passes.
struct HandleLaneRegistryLinear { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class LaneRegistryLinear {
public:
    HandleLaneRegistryLinear create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleLaneRegistryLinear h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleLaneRegistryLinear h) {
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

enum class PixelKindStable : uint16_t {
    Faded = 0,
    Open = 1,
    Shared = 8,
    Staged = 3,
    Acked = 9,
    Interpolated = 20,
    Culled = 6,
    Kinematic = 14,
    Lost = 10,
    Static = 11,
    Sensor = 21,
    Queued = 22,
    Dynamic = 12,
    Clean = 13,
    Unreliable = 15,
    Retired = 16,
    Authoritative = 17,
    OneShot = 18,
    Awake = 19,
    Occluded = 38,
    Ordered = 80,
    Trigger = 42,
    Ready = 44,
    Late = 92,
    Ducked = 24,
    Closed = 100,
    Pending = 26,
    Sleeping = 27,
    Stalled = 28,
    Streaming = 116,
    Looping = 60,
    Dirty = 31,
    Locked = 32,
    Idle = 66,
    Resolved = 68,
    Reliable = 140,
    Active = 72,
    Draining = 74,
    Predicted = 152,
    Sequenced = 39
};
inline const char* toString(PixelKindStable v) {
    switch (v) {
        case PixelKindStable::Faded: return "Faded";
        case PixelKindStable::Open: return "Open";
        case PixelKindStable::Shared: return "Shared";
        case PixelKindStable::Staged: return "Staged";
        case PixelKindStable::Acked: return "Acked";
        case PixelKindStable::Interpolated: return "Interpolated";
        case PixelKindStable::Culled: return "Culled";
        case PixelKindStable::Kinematic: return "Kinematic";
        case PixelKindStable::Lost: return "Lost";
        case PixelKindStable::Static: return "Static";
        case PixelKindStable::Sensor: return "Sensor";
        case PixelKindStable::Queued: return "Queued";
        case PixelKindStable::Dynamic: return "Dynamic";
        case PixelKindStable::Clean: return "Clean";
        case PixelKindStable::Unreliable: return "Unreliable";
        case PixelKindStable::Retired: return "Retired";
        case PixelKindStable::Authoritative: return "Authoritative";
        case PixelKindStable::OneShot: return "OneShot";
        case PixelKindStable::Awake: return "Awake";
        case PixelKindStable::Occluded: return "Occluded";
        case PixelKindStable::Ordered: return "Ordered";
        case PixelKindStable::Trigger: return "Trigger";
        case PixelKindStable::Ready: return "Ready";
        case PixelKindStable::Late: return "Late";
        case PixelKindStable::Ducked: return "Ducked";
        case PixelKindStable::Closed: return "Closed";
        case PixelKindStable::Pending: return "Pending";
        case PixelKindStable::Sleeping: return "Sleeping";
        case PixelKindStable::Stalled: return "Stalled";
        case PixelKindStable::Streaming: return "Streaming";
        case PixelKindStable::Looping: return "Looping";
        case PixelKindStable::Dirty: return "Dirty";
        case PixelKindStable::Locked: return "Locked";
        case PixelKindStable::Idle: return "Idle";
        case PixelKindStable::Resolved: return "Resolved";
        case PixelKindStable::Reliable: return "Reliable";
        case PixelKindStable::Active: return "Active";
        case PixelKindStable::Draining: return "Draining";
        case PixelKindStable::Predicted: return "Predicted";
        case PixelKindStable::Sequenced: return "Sequenced";
    }
    return "?";
}

} // namespace ath::render
