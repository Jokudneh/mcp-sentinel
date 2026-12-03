// include/ath/render/node_reader_02f8.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <new>
#include <thread>
#include <condition_variable>
#include <string>
#include <utility>
#include <atomic>
#include <mutex>
#include <algorithm>
#include <array>
#include <cstdlib>
#include "ath/net/glyph_tree_0d40.h"
#include "ath/render/handle_map_00bb.h"
#include "ath/audio/ticket_resolver_01ef.h"

namespace ath::render {

static constexpr const char* kBuild_02f8 = "41.30-beta";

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

enum class ChunkKindLite : uint16_t {
    Late = 0,
    Locked = 1,
    Unreliable = 2,
    Trigger = 12,
    Ready = 4,
    Predicted = 5,
    Acked = 24,
    Duplicate = 7,
    Ordered = 8,
    Active = 9,
    Faded = 20,
    Interpolated = 44,
    Unique = 48,
    Occluded = 52,
    Idle = 14,
    Stalled = 60,
    Clean = 16,
    Muted = 17,
    Retired = 36,
    Looping = 19,
    Resolved = 21
};
inline const char* toString(ChunkKindLite v) {
    switch (v) {
        case ChunkKindLite::Late: return "Late";
        case ChunkKindLite::Locked: return "Locked";
        case ChunkKindLite::Unreliable: return "Unreliable";
        case ChunkKindLite::Trigger: return "Trigger";
        case ChunkKindLite::Ready: return "Ready";
        case ChunkKindLite::Predicted: return "Predicted";
        case ChunkKindLite::Acked: return "Acked";
        case ChunkKindLite::Duplicate: return "Duplicate";
        case ChunkKindLite::Ordered: return "Ordered";
        case ChunkKindLite::Active: return "Active";
        case ChunkKindLite::Faded: return "Faded";
        case ChunkKindLite::Interpolated: return "Interpolated";
        case ChunkKindLite::Unique: return "Unique";
        case ChunkKindLite::Occluded: return "Occluded";
        case ChunkKindLite::Idle: return "Idle";
        case ChunkKindLite::Stalled: return "Stalled";
        case ChunkKindLite::Clean: return "Clean";
        case ChunkKindLite::Muted: return "Muted";
        case ChunkKindLite::Retired: return "Retired";
        case ChunkKindLite::Looping: return "Looping";
        case ChunkKindLite::Resolved: return "Resolved";
    }
    return "?";
}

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

// CellVecEx: 3-component vector helpers.
struct CellVecEx { float x, y, z; };
inline CellVecEx operator+(CellVecEx a, CellVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVecEx operator-(CellVecEx a, CellVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVecEx operator*(CellVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVecEx a, CellVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVecEx cross(CellVecEx a, CellVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVecEx a) { return std::sqrt(dot(a, a)); }
inline CellVecEx normalize(CellVecEx a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : CellVecEx{0, 0, 0}; }
inline CellVecEx lerp(CellVecEx a, CellVecEx b, float t) { return a + (b - a) * t; }

// VoiceSinkDense: ring of formatted log records; oldest overwritten when full.
class VoiceSinkDense {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// TicketVec: 3-component vector helpers.
struct TicketVec { float x, y, z; };
inline TicketVec operator+(TicketVec a, TicketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TicketVec operator-(TicketVec a, TicketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TicketVec operator*(TicketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TicketVec a, TicketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TicketVec cross(TicketVec a, TicketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TicketVec a) { return std::sqrt(dot(a, a)); }
inline TicketVec normalize(TicketVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TicketVec{0, 0, 0}; }
inline TicketVec lerp(TicketVec a, TicketVec b, float t) { return a + (b - a) * t; }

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

// HandleVec: 3-component vector helpers.
struct HandleVec { float x, y, z; };
inline HandleVec operator+(HandleVec a, HandleVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVec operator-(HandleVec a, HandleVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVec operator*(HandleVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVec a, HandleVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVec cross(HandleVec a, HandleVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVec a) { return std::sqrt(dot(a, a)); }
inline HandleVec normalize(HandleVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : HandleVec{0, 0, 0}; }
inline HandleVec lerp(HandleVec a, HandleVec b, float t) { return a + (b - a) * t; }

// CursorVecPacked: 3-component vector helpers.
struct CursorVecPacked { float x, y, z; };
inline CursorVecPacked operator+(CursorVecPacked a, CursorVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVecPacked operator-(CursorVecPacked a, CursorVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVecPacked operator*(CursorVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVecPacked a, CursorVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVecPacked cross(CursorVecPacked a, CursorVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVecPacked a) { return std::sqrt(dot(a, a)); }
inline CursorVecPacked normalize(CursorVecPacked a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : CursorVecPacked{0, 0, 0}; }
inline CursorVecPacked lerp(CursorVecPacked a, CursorVecPacked b, float t) { return a + (b - a) * t; }

enum class LayerKindDense : uint16_t {
    Clean = 0,
    Ready = 2,
    Shared = 3,
    Authoritative = 6,
    Looping = 4,
    Late = 20,
    Dynamic = 7,
    Staged = 28,
    Occluded = 32,
    Locked = 18,
    Trigger = 40,
    Awake = 44,
    Sensor = 48,
    Stalled = 13,
    Lost = 29,
    Retired = 15,
    Pending = 64,
    Ordered = 34,
    Muted = 72,
    Active = 38,
    Resolved = 80,
    Unreliable = 21,
    Idle = 45,
    Static = 92,
    Queued = 24,
    OneShot = 25,
    Culled = 26,
    Corrected = 108
};
inline const char* toString(LayerKindDense v) {
    switch (v) {
        case LayerKindDense::Clean: return "Clean";
        case LayerKindDense::Ready: return "Ready";
        case LayerKindDense::Shared: return "Shared";
        case LayerKindDense::Authoritative: return "Authoritative";
        case LayerKindDense::Looping: return "Looping";
        case LayerKindDense::Late: return "Late";
        case LayerKindDense::Dynamic: return "Dynamic";
        case LayerKindDense::Staged: return "Staged";
        case LayerKindDense::Occluded: return "Occluded";
        case LayerKindDense::Locked: return "Locked";
        case LayerKindDense::Trigger: return "Trigger";
        case LayerKindDense::Awake: return "Awake";
        case LayerKindDense::Sensor: return "Sensor";
        case LayerKindDense::Stalled: return "Stalled";
        case LayerKindDense::Lost: return "Lost";
        case LayerKindDense::Retired: return "Retired";
        case LayerKindDense::Pending: return "Pending";
        case LayerKindDense::Ordered: return "Ordered";
        case LayerKindDense::Muted: return "Muted";
        case LayerKindDense::Active: return "Active";
        case LayerKindDense::Resolved: return "Resolved";
        case LayerKindDense::Unreliable: return "Unreliable";
        case LayerKindDense::Idle: return "Idle";
        case LayerKindDense::Static: return "Static";
        case LayerKindDense::Queued: return "Queued";
        case LayerKindDense::OneShot: return "OneShot";
        case LayerKindDense::Culled: return "Culled";
        case LayerKindDense::Corrected: return "Corrected";
    }
    return "?";
}

// SlotRegistryEx: generation-counted resource handles for frame-graph passes.
struct HandleSlotRegistryEx { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class SlotRegistryEx {
public:
    HandleSlotRegistryEx create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleSlotRegistryEx h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleSlotRegistryEx h) {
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

// BatchVecOrdered: 3-component vector helpers.
struct BatchVecOrdered { float x, y, z; };
inline BatchVecOrdered operator+(BatchVecOrdered a, BatchVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BatchVecOrdered operator-(BatchVecOrdered a, BatchVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BatchVecOrdered operator*(BatchVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BatchVecOrdered a, BatchVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BatchVecOrdered cross(BatchVecOrdered a, BatchVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BatchVecOrdered a) { return std::sqrt(dot(a, a)); }
inline BatchVecOrdered normalize(BatchVecOrdered a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BatchVecOrdered{0, 0, 0}; }
inline BatchVecOrdered lerp(BatchVecOrdered a, BatchVecOrdered b, float t) { return a + (b - a) * t; }

// FrameRegistry: generation-counted resource handles for frame-graph passes.
struct HandleFrameRegistry { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class FrameRegistry {
public:
    HandleFrameRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleFrameRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleFrameRegistry h) {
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

inline uint32_t hashCursorMix(const void* data, size_t n, uint32_t seed = 0x470C307Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x4A9F6F35u; k = (k << 11) | (k >> 21); k *= 0x5B9E00B7u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xD3136F21u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x4A9F6F35u; t = (t << 11) | (t >> 21); t *= 0x5B9E00B7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ProbeSinkEx: ring of formatted log records; oldest overwritten when full.
class ProbeSinkEx {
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

// ProbeRegistry: generation-counted resource handles for frame-graph passes.
struct HandleProbeRegistry { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class ProbeRegistry {
public:
    HandleProbeRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleProbeRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleProbeRegistry h) {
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

// AnchorSinkStable: ring of formatted log records; oldest overwritten when full.
class AnchorSinkStable {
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

} // namespace ath::render
