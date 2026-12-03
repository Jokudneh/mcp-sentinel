// src/render/passes/handle_reader_063d.h
// ath engine 41.30-beta -- render/passes
#pragma once
#include <array>
#include <string>
#include <algorithm>
#include <thread>
#include <mutex>
#include <cstdint>
#include <atomic>
#include <functional>
#include "ath/render/shard_buffer_0d70.h"

namespace ath::render {

static constexpr const char* kBuild_063d = "41.30-beta";

// CursorVec: 3-component vector helpers.
struct CursorVec { float x, y, z; };
inline CursorVec operator+(CursorVec a, CursorVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVec operator-(CursorVec a, CursorVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVec operator*(CursorVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVec a, CursorVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVec cross(CursorVec a, CursorVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVec a) { return std::sqrt(dot(a, a)); }
inline CursorVec normalize(CursorVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : CursorVec{0, 0, 0}; }
inline CursorVec lerp(CursorVec a, CursorVec b, float t) { return a + (b - a) * t; }

enum class ChannelStateMt : uint16_t {
    Interpolated = 0,
    Draining = 4,
    Stalled = 8,
    Reliable = 6,
    Ducked = 5,
    Shared = 7,
    Sequenced = 9,
    Ordered = 10,
    Open = 16,
    Visible = 11,
    Unreliable = 40,
    Trigger = 44,
    Sleeping = 48,
    Pending = 52,
    Looping = 14,
    None = 15,
    Muted = 64,
    Authoritative = 34,
    Sensor = 72,
    Occluded = 76,
    Streaming = 41,
    Faded = 21,
    Active = 22
};
inline const char* toString(ChannelStateMt v) {
    switch (v) {
        case ChannelStateMt::Interpolated: return "Interpolated";
        case ChannelStateMt::Draining: return "Draining";
        case ChannelStateMt::Stalled: return "Stalled";
        case ChannelStateMt::Reliable: return "Reliable";
        case ChannelStateMt::Ducked: return "Ducked";
        case ChannelStateMt::Shared: return "Shared";
        case ChannelStateMt::Sequenced: return "Sequenced";
        case ChannelStateMt::Ordered: return "Ordered";
        case ChannelStateMt::Open: return "Open";
        case ChannelStateMt::Visible: return "Visible";
        case ChannelStateMt::Unreliable: return "Unreliable";
        case ChannelStateMt::Trigger: return "Trigger";
        case ChannelStateMt::Sleeping: return "Sleeping";
        case ChannelStateMt::Pending: return "Pending";
        case ChannelStateMt::Looping: return "Looping";
        case ChannelStateMt::None: return "None";
        case ChannelStateMt::Muted: return "Muted";
        case ChannelStateMt::Authoritative: return "Authoritative";
        case ChannelStateMt::Sensor: return "Sensor";
        case ChannelStateMt::Occluded: return "Occluded";
        case ChannelStateMt::Streaming: return "Streaming";
        case ChannelStateMt::Faded: return "Faded";
        case ChannelStateMt::Active: return "Active";
    }
    return "?";
}

// PixelSink: ring of formatted log records; oldest overwritten when full.
class PixelSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ChannelRegistryShared: generation-counted resource handles for frame-graph passes.
struct HandleChannelRegistryShared { uint32_t index : 24; uint32_t gen : 10; };
template <typename T>
class ChannelRegistryShared {
public:
    HandleChannelRegistryShared create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleChannelRegistryShared h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleChannelRegistryShared h) {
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

inline uint32_t hashBucketMix(const void* data, size_t n, uint32_t seed = 0xC5472564u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD47BE82Du; k = (k << 16) | (k >> 16); k *= 0xE5289503u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xC8A25EBEu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD47BE82Du; t = (t << 16) | (t >> 16); t *= 0xE5289503u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TokenRegistry: generation-counted resource handles for frame-graph passes.
struct HandleTokenRegistry { uint32_t index : 22; uint32_t gen : 10; };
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

// ReplicaRegistry: generation-counted resource handles for frame-graph passes.
struct HandleReplicaRegistry { uint32_t index : 24; uint32_t gen : 10; };
template <typename T>
class ReplicaRegistry {
public:
    HandleReplicaRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleReplicaRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleReplicaRegistry h) {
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

inline uint32_t hashInputMixLocal(const void* data, size_t n, uint32_t seed = 0x0E70C0D1u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD1646B51u; k = (k << 15) | (k >> 17); k *= 0x52F7A8EFu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x593D3C2Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD1646B51u; t = (t << 15) | (t >> 17); t *= 0x52F7A8EFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashTicketMixSparse(const void* data, size_t n, uint32_t seed = 0xEA8FBCA9u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9248AAE5u; k = (k << 17) | (k >> 15); k *= 0x53482B39u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x21D21C61u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9248AAE5u; t = (t << 17) | (t >> 15); t *= 0x53482B39u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EpochVec: 3-component vector helpers.
struct EpochVec { float x, y, z; };
inline EpochVec operator+(EpochVec a, EpochVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EpochVec operator-(EpochVec a, EpochVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EpochVec operator*(EpochVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EpochVec a, EpochVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EpochVec cross(EpochVec a, EpochVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EpochVec a) { return std::sqrt(dot(a, a)); }
inline EpochVec normalize(EpochVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : EpochVec{0, 0, 0}; }
inline EpochVec lerp(EpochVec a, EpochVec b, float t) { return a + (b - a) * t; }

} // namespace ath::render
