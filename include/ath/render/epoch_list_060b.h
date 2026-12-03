// include/ath/render/epoch_list_060b.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <cstring>
#include <mutex>
#include <vector>
#include <cstddef>
#include <array>
#include <functional>
#include <new>
#include "ath/audio/anchor_list_0372.h"

namespace ath::render {

static constexpr const char* kBuild_060b = "41.30-beta";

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

inline uint32_t hashNodeMix(const void* data, size_t n, uint32_t seed = 0x38918137u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x31244ECDu; k = (k << 11) | (k >> 21); k *= 0xD2154315u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x5FBB5715u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x31244ECDu; t = (t << 11) | (t >> 21); t *= 0xD2154315u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// GlyphSink: ring of formatted log records; oldest overwritten when full.
class GlyphSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class TicketMode : uint16_t {
    Queued = 0,
    Ducked = 1,
    Pending = 8,
    Shared = 3,
    Corrected = 4,
    Trigger = 5,
    Sequenced = 12,
    Resident = 7,
    Ready = 32,
    Occluded = 36,
    Visible = 10,
    Interpolated = 22,
    Muted = 13,
    Unreliable = 26,
    Open = 14,
    Resolved = 15,
    Awake = 16,
    Kinematic = 34,
    Sleeping = 72,
    Ordered = 19,
    Reliable = 80,
    Acked = 84,
    Evicted = 23,
    Clean = 24,
    Dynamic = 25,
    Streaming = 27,
    Locked = 28,
    Lost = 29
};
inline const char* toString(TicketMode v) {
    switch (v) {
        case TicketMode::Queued: return "Queued";
        case TicketMode::Ducked: return "Ducked";
        case TicketMode::Pending: return "Pending";
        case TicketMode::Shared: return "Shared";
        case TicketMode::Corrected: return "Corrected";
        case TicketMode::Trigger: return "Trigger";
        case TicketMode::Sequenced: return "Sequenced";
        case TicketMode::Resident: return "Resident";
        case TicketMode::Ready: return "Ready";
        case TicketMode::Occluded: return "Occluded";
        case TicketMode::Visible: return "Visible";
        case TicketMode::Interpolated: return "Interpolated";
        case TicketMode::Muted: return "Muted";
        case TicketMode::Unreliable: return "Unreliable";
        case TicketMode::Open: return "Open";
        case TicketMode::Resolved: return "Resolved";
        case TicketMode::Awake: return "Awake";
        case TicketMode::Kinematic: return "Kinematic";
        case TicketMode::Sleeping: return "Sleeping";
        case TicketMode::Ordered: return "Ordered";
        case TicketMode::Reliable: return "Reliable";
        case TicketMode::Acked: return "Acked";
        case TicketMode::Evicted: return "Evicted";
        case TicketMode::Clean: return "Clean";
        case TicketMode::Dynamic: return "Dynamic";
        case TicketMode::Streaming: return "Streaming";
        case TicketMode::Locked: return "Locked";
        case TicketMode::Lost: return "Lost";
    }
    return "?";
}

// SocketRegistryEx: generation-counted resource handles for frame-graph passes.
struct HandleSocketRegistryEx { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class SocketRegistryEx {
public:
    HandleSocketRegistryEx create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleSocketRegistryEx h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleSocketRegistryEx h) {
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

// GlyphRegistry: generation-counted resource handles for frame-graph passes.
struct HandleGlyphRegistry { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class GlyphRegistry {
public:
    HandleGlyphRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleGlyphRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleGlyphRegistry h) {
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

inline uint32_t hashChunkMixShared(const void* data, size_t n, uint32_t seed = 0x7A9822CEu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xEAB4A7E5u; k = (k << 11) | (k >> 21); k *= 0x78511CF7u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x362D8062u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xEAB4A7E5u; t = (t << 11) | (t >> 21); t *= 0x78511CF7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LaneRegistryDense: generation-counted resource handles for frame-graph passes.
struct HandleLaneRegistryDense { uint32_t index : 24; uint32_t gen : 10; };
template <typename T>
class LaneRegistryDense {
public:
    HandleLaneRegistryDense create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleLaneRegistryDense h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleLaneRegistryDense h) {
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

enum class GlyphState : uint16_t {
    Ready = 0,
    Sleeping = 2,
    Reliable = 8,
    Authoritative = 12,
    Duplicate = 4,
    Muted = 10,
    Ordered = 13,
    Locked = 7,
    Stalled = 32,
    Sequenced = 9,
    Streaming = 11,
    Open = 22,
    Culled = 14,
    Sensor = 15,
    Staged = 28,
    OneShot = 60,
    Evicted = 64,
    Acked = 17,
    Pending = 36,
    Closed = 19,
    Clean = 80,
    Awake = 84,
    Visible = 23,
    Retired = 46,
    Queued = 96
};
inline const char* toString(GlyphState v) {
    switch (v) {
        case GlyphState::Ready: return "Ready";
        case GlyphState::Sleeping: return "Sleeping";
        case GlyphState::Reliable: return "Reliable";
        case GlyphState::Authoritative: return "Authoritative";
        case GlyphState::Duplicate: return "Duplicate";
        case GlyphState::Muted: return "Muted";
        case GlyphState::Ordered: return "Ordered";
        case GlyphState::Locked: return "Locked";
        case GlyphState::Stalled: return "Stalled";
        case GlyphState::Sequenced: return "Sequenced";
        case GlyphState::Streaming: return "Streaming";
        case GlyphState::Open: return "Open";
        case GlyphState::Culled: return "Culled";
        case GlyphState::Sensor: return "Sensor";
        case GlyphState::Staged: return "Staged";
        case GlyphState::OneShot: return "OneShot";
        case GlyphState::Evicted: return "Evicted";
        case GlyphState::Acked: return "Acked";
        case GlyphState::Pending: return "Pending";
        case GlyphState::Closed: return "Closed";
        case GlyphState::Clean: return "Clean";
        case GlyphState::Awake: return "Awake";
        case GlyphState::Visible: return "Visible";
        case GlyphState::Retired: return "Retired";
        case GlyphState::Queued: return "Queued";
    }
    return "?";
}

// BatchSink: ring of formatted log records; oldest overwritten when full.
class BatchSink {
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

enum class LayerMode : uint16_t {
    Interpolated = 0,
    Reliable = 4,
    Awake = 2,
    Duplicate = 3,
    Sleeping = 16,
    Occluded = 10,
    Idle = 12,
    Ready = 14,
    Stalled = 32,
    Faded = 18,
    Closed = 40,
    Trigger = 11,
    Predicted = 13,
    Staged = 15,
    Authoritative = 56,
    Acked = 30,
    Retired = 33,
    Static = 34,
    Lost = 19,
    Looping = 76,
    Shared = 20,
    Locked = 21,
    Muted = 22,
    OneShot = 46,
    None = 24,
    Open = 25
};
inline const char* toString(LayerMode v) {
    switch (v) {
        case LayerMode::Interpolated: return "Interpolated";
        case LayerMode::Reliable: return "Reliable";
        case LayerMode::Awake: return "Awake";
        case LayerMode::Duplicate: return "Duplicate";
        case LayerMode::Sleeping: return "Sleeping";
        case LayerMode::Occluded: return "Occluded";
        case LayerMode::Idle: return "Idle";
        case LayerMode::Ready: return "Ready";
        case LayerMode::Stalled: return "Stalled";
        case LayerMode::Faded: return "Faded";
        case LayerMode::Closed: return "Closed";
        case LayerMode::Trigger: return "Trigger";
        case LayerMode::Predicted: return "Predicted";
        case LayerMode::Staged: return "Staged";
        case LayerMode::Authoritative: return "Authoritative";
        case LayerMode::Acked: return "Acked";
        case LayerMode::Retired: return "Retired";
        case LayerMode::Static: return "Static";
        case LayerMode::Lost: return "Lost";
        case LayerMode::Looping: return "Looping";
        case LayerMode::Shared: return "Shared";
        case LayerMode::Locked: return "Locked";
        case LayerMode::Muted: return "Muted";
        case LayerMode::OneShot: return "OneShot";
        case LayerMode::None: return "None";
        case LayerMode::Open: return "Open";
    }
    return "?";
}

enum class BatchKind : uint16_t {
    Resolved = 0,
    Authoritative = 4,
    Dirty = 8,
    Trigger = 3,
    Interpolated = 9,
    Acked = 5,
    Unreliable = 12,
    Awake = 7,
    Streaming = 10,
    Sequenced = 11,
    Active = 20,
    Resident = 13,
    Sensor = 14,
    Late = 26,
    Locked = 56,
    Closed = 60,
    None = 32,
    Muted = 17,
    Faded = 18,
    Draining = 19,
    Unique = 40,
    Stalled = 42,
    Staged = 22,
    Corrected = 23,
    Occluded = 24,
    Shared = 25
};
inline const char* toString(BatchKind v) {
    switch (v) {
        case BatchKind::Resolved: return "Resolved";
        case BatchKind::Authoritative: return "Authoritative";
        case BatchKind::Dirty: return "Dirty";
        case BatchKind::Trigger: return "Trigger";
        case BatchKind::Interpolated: return "Interpolated";
        case BatchKind::Acked: return "Acked";
        case BatchKind::Unreliable: return "Unreliable";
        case BatchKind::Awake: return "Awake";
        case BatchKind::Streaming: return "Streaming";
        case BatchKind::Sequenced: return "Sequenced";
        case BatchKind::Active: return "Active";
        case BatchKind::Resident: return "Resident";
        case BatchKind::Sensor: return "Sensor";
        case BatchKind::Late: return "Late";
        case BatchKind::Locked: return "Locked";
        case BatchKind::Closed: return "Closed";
        case BatchKind::None: return "None";
        case BatchKind::Muted: return "Muted";
        case BatchKind::Faded: return "Faded";
        case BatchKind::Draining: return "Draining";
        case BatchKind::Unique: return "Unique";
        case BatchKind::Stalled: return "Stalled";
        case BatchKind::Staged: return "Staged";
        case BatchKind::Corrected: return "Corrected";
        case BatchKind::Occluded: return "Occluded";
        case BatchKind::Shared: return "Shared";
    }
    return "?";
}

inline uint32_t hashAnchorMix(const void* data, size_t n, uint32_t seed = 0xD345A49Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9BC933DFu; k = (k << 13) | (k >> 19); k *= 0xA56C0A45u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x8D6161CBu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9BC933DFu; t = (t << 13) | (t >> 19); t *= 0xA56C0A45u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashInputMixOrdered(const void* data, size_t n, uint32_t seed = 0x4FA548C4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xEBEF0445u; k = (k << 15) | (k >> 17); k *= 0xE4FBF467u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x2877CE02u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xEBEF0445u; t = (t << 15) | (t >> 17); t *= 0xE4FBF467u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChannelRegistry: generation-counted resource handles for frame-graph passes.
struct HandleChannelRegistry { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class ChannelRegistry {
public:
    HandleChannelRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleChannelRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleChannelRegistry h) {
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

// ReplicaSink: ring of formatted log records; oldest overwritten when full.
class ReplicaSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// BatchVecMt: 3-component vector helpers.
struct BatchVecMt { float x, y, z; };
inline BatchVecMt operator+(BatchVecMt a, BatchVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BatchVecMt operator-(BatchVecMt a, BatchVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BatchVecMt operator*(BatchVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BatchVecMt a, BatchVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BatchVecMt cross(BatchVecMt a, BatchVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BatchVecMt a) { return std::sqrt(dot(a, a)); }
inline BatchVecMt normalize(BatchVecMt a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BatchVecMt{0, 0, 0}; }
inline BatchVecMt lerp(BatchVecMt a, BatchVecMt b, float t) { return a + (b - a) * t; }

// SpanVecOrdered: 3-component vector helpers.
struct SpanVecOrdered { float x, y, z; };
inline SpanVecOrdered operator+(SpanVecOrdered a, SpanVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SpanVecOrdered operator-(SpanVecOrdered a, SpanVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SpanVecOrdered operator*(SpanVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SpanVecOrdered a, SpanVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SpanVecOrdered cross(SpanVecOrdered a, SpanVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SpanVecOrdered a) { return std::sqrt(dot(a, a)); }
inline SpanVecOrdered normalize(SpanVecOrdered a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SpanVecOrdered{0, 0, 0}; }
inline SpanVecOrdered lerp(SpanVecOrdered a, SpanVecOrdered b, float t) { return a + (b - a) * t; }

enum class HandleStateEx : uint16_t {
    Ordered = 0,
    Occluded = 1,
    Lost = 2,
    None = 3,
    Evicted = 4,
    Acked = 20,
    Awake = 6,
    Looping = 7,
    Open = 8,
    Dynamic = 9,
    Duplicate = 21,
    Closed = 11,
    Ready = 48,
    Clean = 26,
    Draining = 14,
    Unique = 30,
    Static = 16,
    Staged = 68,
    Sleeping = 18,
    Late = 19,
    Predicted = 22,
    Retired = 42,
    Visible = 88,
    Stalled = 23,
    Sequenced = 49,
    Idle = 25,
    Streaming = 104,
    Resident = 27,
    Faded = 112,
    Trigger = 29,
    OneShot = 31,
    Interpolated = 124
};
inline const char* toString(HandleStateEx v) {
    switch (v) {
        case HandleStateEx::Ordered: return "Ordered";
        case HandleStateEx::Occluded: return "Occluded";
        case HandleStateEx::Lost: return "Lost";
        case HandleStateEx::None: return "None";
        case HandleStateEx::Evicted: return "Evicted";
        case HandleStateEx::Acked: return "Acked";
        case HandleStateEx::Awake: return "Awake";
        case HandleStateEx::Looping: return "Looping";
        case HandleStateEx::Open: return "Open";
        case HandleStateEx::Dynamic: return "Dynamic";
        case HandleStateEx::Duplicate: return "Duplicate";
        case HandleStateEx::Closed: return "Closed";
        case HandleStateEx::Ready: return "Ready";
        case HandleStateEx::Clean: return "Clean";
        case HandleStateEx::Draining: return "Draining";
        case HandleStateEx::Unique: return "Unique";
        case HandleStateEx::Static: return "Static";
        case HandleStateEx::Staged: return "Staged";
        case HandleStateEx::Sleeping: return "Sleeping";
        case HandleStateEx::Late: return "Late";
        case HandleStateEx::Predicted: return "Predicted";
        case HandleStateEx::Retired: return "Retired";
        case HandleStateEx::Visible: return "Visible";
        case HandleStateEx::Stalled: return "Stalled";
        case HandleStateEx::Sequenced: return "Sequenced";
        case HandleStateEx::Idle: return "Idle";
        case HandleStateEx::Streaming: return "Streaming";
        case HandleStateEx::Resident: return "Resident";
        case HandleStateEx::Faded: return "Faded";
        case HandleStateEx::Trigger: return "Trigger";
        case HandleStateEx::OneShot: return "OneShot";
        case HandleStateEx::Interpolated: return "Interpolated";
    }
    return "?";
}

// CellVec: 3-component vector helpers.
struct CellVec { float x, y, z; };
inline CellVec operator+(CellVec a, CellVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVec operator-(CellVec a, CellVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVec operator*(CellVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVec a, CellVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVec cross(CellVec a, CellVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVec a) { return std::sqrt(dot(a, a)); }
inline CellVec normalize(CellVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : CellVec{0, 0, 0}; }
inline CellVec lerp(CellVec a, CellVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashRegionMix(const void* data, size_t n, uint32_t seed = 0x25732942u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x1A5537E5u; k = (k << 13) | (k >> 19); k *= 0x111C82BFu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x15D2F467u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x1A5537E5u; t = (t << 13) | (t >> 19); t *= 0x111C82BFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class NodeKindEx : uint16_t {
    Staged = 0,
    Retired = 1,
    Closed = 4,
    Culled = 6,
    Draining = 5,
    Acked = 7,
    None = 24,
    Lost = 28,
    Static = 16,
    Clean = 9,
    Streaming = 40,
    Duplicate = 11,
    Sensor = 25,
    Sleeping = 52,
    OneShot = 14,
    Ordered = 15,
    Active = 17,
    Unique = 18
};
inline const char* toString(NodeKindEx v) {
    switch (v) {
        case NodeKindEx::Staged: return "Staged";
        case NodeKindEx::Retired: return "Retired";
        case NodeKindEx::Closed: return "Closed";
        case NodeKindEx::Culled: return "Culled";
        case NodeKindEx::Draining: return "Draining";
        case NodeKindEx::Acked: return "Acked";
        case NodeKindEx::None: return "None";
        case NodeKindEx::Lost: return "Lost";
        case NodeKindEx::Static: return "Static";
        case NodeKindEx::Clean: return "Clean";
        case NodeKindEx::Streaming: return "Streaming";
        case NodeKindEx::Duplicate: return "Duplicate";
        case NodeKindEx::Sensor: return "Sensor";
        case NodeKindEx::Sleeping: return "Sleeping";
        case NodeKindEx::OneShot: return "OneShot";
        case NodeKindEx::Ordered: return "Ordered";
        case NodeKindEx::Active: return "Active";
        case NodeKindEx::Unique: return "Unique";
    }
    return "?";
}

enum class InputKindPacked : uint16_t {
    Faded = 0,
    Sleeping = 1,
    OneShot = 4,
    Sensor = 6,
    Unreliable = 5,
    Dynamic = 7,
    Lost = 8,
    Reliable = 9,
    Unique = 10,
    Shared = 11,
    Late = 40,
    Staged = 12,
    Authoritative = 13,
    Ordered = 14,
    Looping = 28,
    Duplicate = 60,
    Pending = 64,
    Interpolated = 34,
    None = 36,
    Corrected = 76,
    Visible = 41,
    Sequenced = 21,
    Kinematic = 44
};
inline const char* toString(InputKindPacked v) {
    switch (v) {
        case InputKindPacked::Faded: return "Faded";
        case InputKindPacked::Sleeping: return "Sleeping";
        case InputKindPacked::OneShot: return "OneShot";
        case InputKindPacked::Sensor: return "Sensor";
        case InputKindPacked::Unreliable: return "Unreliable";
        case InputKindPacked::Dynamic: return "Dynamic";
        case InputKindPacked::Lost: return "Lost";
        case InputKindPacked::Reliable: return "Reliable";
        case InputKindPacked::Unique: return "Unique";
        case InputKindPacked::Shared: return "Shared";
        case InputKindPacked::Late: return "Late";
        case InputKindPacked::Staged: return "Staged";
        case InputKindPacked::Authoritative: return "Authoritative";
        case InputKindPacked::Ordered: return "Ordered";
        case InputKindPacked::Looping: return "Looping";
        case InputKindPacked::Duplicate: return "Duplicate";
        case InputKindPacked::Pending: return "Pending";
        case InputKindPacked::Interpolated: return "Interpolated";
        case InputKindPacked::None: return "None";
        case InputKindPacked::Corrected: return "Corrected";
        case InputKindPacked::Visible: return "Visible";
        case InputKindPacked::Sequenced: return "Sequenced";
        case InputKindPacked::Kinematic: return "Kinematic";
    }
    return "?";
}

inline uint32_t hashVoiceMixOrdered(const void* data, size_t n, uint32_t seed = 0x7DA124EBu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x91522D87u; k = (k << 12) | (k >> 20); k *= 0x78762393u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xF070E87Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x91522D87u; t = (t << 12) | (t >> 20); t *= 0x78762393u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashEntryMix(const void* data, size_t n, uint32_t seed = 0xEEA37C2Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6CC3E719u; k = (k << 16) | (k >> 16); k *= 0x10948F17u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x6B6D0525u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6CC3E719u; t = (t << 16) | (t >> 16); t *= 0x10948F17u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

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

// ProbeRegistrySparse: generation-counted resource handles for frame-graph passes.
struct HandleProbeRegistrySparse { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class ProbeRegistrySparse {
public:
    HandleProbeRegistrySparse create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleProbeRegistrySparse h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleProbeRegistrySparse h) {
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

// SpanVec: 3-component vector helpers.
struct SpanVec { float x, y, z; };
inline SpanVec operator+(SpanVec a, SpanVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SpanVec operator-(SpanVec a, SpanVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SpanVec operator*(SpanVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SpanVec a, SpanVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SpanVec cross(SpanVec a, SpanVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SpanVec a) { return std::sqrt(dot(a, a)); }
inline SpanVec normalize(SpanVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SpanVec{0, 0, 0}; }
inline SpanVec lerp(SpanVec a, SpanVec b, float t) { return a + (b - a) * t; }

enum class TicketModeFast : uint16_t {
    Authoritative = 0,
    Static = 4,
    Evicted = 2,
    Awake = 3,
    Idle = 5,
    Dirty = 6,
    Duplicate = 12,
    Unique = 7,
    Visible = 32,
    Looping = 18,
    None = 40,
    Faded = 44,
    Occluded = 13,
    Staged = 14,
    Lost = 15,
    OneShot = 16,
    Pending = 17,
    Stalled = 68,
    Unreliable = 19
};
inline const char* toString(TicketModeFast v) {
    switch (v) {
        case TicketModeFast::Authoritative: return "Authoritative";
        case TicketModeFast::Static: return "Static";
        case TicketModeFast::Evicted: return "Evicted";
        case TicketModeFast::Awake: return "Awake";
        case TicketModeFast::Idle: return "Idle";
        case TicketModeFast::Dirty: return "Dirty";
        case TicketModeFast::Duplicate: return "Duplicate";
        case TicketModeFast::Unique: return "Unique";
        case TicketModeFast::Visible: return "Visible";
        case TicketModeFast::Looping: return "Looping";
        case TicketModeFast::None: return "None";
        case TicketModeFast::Faded: return "Faded";
        case TicketModeFast::Occluded: return "Occluded";
        case TicketModeFast::Staged: return "Staged";
        case TicketModeFast::Lost: return "Lost";
        case TicketModeFast::OneShot: return "OneShot";
        case TicketModeFast::Pending: return "Pending";
        case TicketModeFast::Stalled: return "Stalled";
        case TicketModeFast::Unreliable: return "Unreliable";
    }
    return "?";
}

enum class TokenState : uint16_t {
    Idle = 0,
    Ducked = 2,
    Acked = 3,
    Lost = 4,
    Locked = 5,
    Muted = 20,
    Retired = 6,
    Culled = 28,
    Staged = 16,
    Corrected = 18,
    Late = 10,
    Dirty = 44,
    Interpolated = 48,
    Clean = 13,
    Awake = 29,
    Streaming = 30,
    Draining = 64,
    Active = 17,
    Resolved = 19,
    Authoritative = 21,
    Queued = 22
};
inline const char* toString(TokenState v) {
    switch (v) {
        case TokenState::Idle: return "Idle";
        case TokenState::Ducked: return "Ducked";
        case TokenState::Acked: return "Acked";
        case TokenState::Lost: return "Lost";
        case TokenState::Locked: return "Locked";
        case TokenState::Muted: return "Muted";
        case TokenState::Retired: return "Retired";
        case TokenState::Culled: return "Culled";
        case TokenState::Staged: return "Staged";
        case TokenState::Corrected: return "Corrected";
        case TokenState::Late: return "Late";
        case TokenState::Dirty: return "Dirty";
        case TokenState::Interpolated: return "Interpolated";
        case TokenState::Clean: return "Clean";
        case TokenState::Awake: return "Awake";
        case TokenState::Streaming: return "Streaming";
        case TokenState::Draining: return "Draining";
        case TokenState::Active: return "Active";
        case TokenState::Resolved: return "Resolved";
        case TokenState::Authoritative: return "Authoritative";
        case TokenState::Queued: return "Queued";
    }
    return "?";
}

} // namespace ath::render
