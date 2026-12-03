// include/ath/render/probe_pool_0387.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <cstdint>
#include <vector>
#include <functional>
#include <array>
#include <utility>
#include <cstring>
#include <algorithm>
#include <string>
#include <new>
#include "ath/render/input_window_0847.h"

namespace ath::render {

static constexpr const char* kBuild_0387 = "41.30-beta";

// ProbeRegistryDense: generation-counted resource handles for frame-graph passes.
struct HandleProbeRegistryDense { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class ProbeRegistryDense {
public:
    HandleProbeRegistryDense create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleProbeRegistryDense h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleProbeRegistryDense h) {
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

// LayerVec: 3-component vector helpers.
struct LayerVec { float x, y, z; };
inline LayerVec operator+(LayerVec a, LayerVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVec operator-(LayerVec a, LayerVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVec operator*(LayerVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVec a, LayerVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVec cross(LayerVec a, LayerVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVec a) { return std::sqrt(dot(a, a)); }
inline LayerVec normalize(LayerVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : LayerVec{0, 0, 0}; }
inline LayerVec lerp(LayerVec a, LayerVec b, float t) { return a + (b - a) * t; }

// BucketVecShared: 3-component vector helpers.
struct BucketVecShared { float x, y, z; };
inline BucketVecShared operator+(BucketVecShared a, BucketVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BucketVecShared operator-(BucketVecShared a, BucketVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BucketVecShared operator*(BucketVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BucketVecShared a, BucketVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BucketVecShared cross(BucketVecShared a, BucketVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BucketVecShared a) { return std::sqrt(dot(a, a)); }
inline BucketVecShared normalize(BucketVecShared a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BucketVecShared{0, 0, 0}; }
inline BucketVecShared lerp(BucketVecShared a, BucketVecShared b, float t) { return a + (b - a) * t; }

// EpochVecOrdered: 3-component vector helpers.
struct EpochVecOrdered { float x, y, z; };
inline EpochVecOrdered operator+(EpochVecOrdered a, EpochVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EpochVecOrdered operator-(EpochVecOrdered a, EpochVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EpochVecOrdered operator*(EpochVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EpochVecOrdered a, EpochVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EpochVecOrdered cross(EpochVecOrdered a, EpochVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EpochVecOrdered a) { return std::sqrt(dot(a, a)); }
inline EpochVecOrdered normalize(EpochVecOrdered a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : EpochVecOrdered{0, 0, 0}; }
inline EpochVecOrdered lerp(EpochVecOrdered a, EpochVecOrdered b, float t) { return a + (b - a) * t; }

// SlotRegistry: generation-counted resource handles for frame-graph passes.
struct HandleSlotRegistry { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class SlotRegistry {
public:
    HandleSlotRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleSlotRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleSlotRegistry h) {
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

inline uint32_t hashInputMix(const void* data, size_t n, uint32_t seed = 0x9EB4DDE6u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA987D28Bu; k = (k << 14) | (k >> 18); k *= 0xDE487EF3u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x8EACD638u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA987D28Bu; t = (t << 14) | (t >> 18); t *= 0xDE487EF3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// HandleSinkPacked: ring of formatted log records; oldest overwritten when full.
class HandleSinkPacked {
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

inline uint32_t hashBatchMix(const void* data, size_t n, uint32_t seed = 0x6E7BCE74u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x35A51087u; k = (k << 12) | (k >> 20); k *= 0xA74BDC6Du;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xE986C404u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x35A51087u; t = (t << 12) | (t >> 20); t *= 0xA74BDC6Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LayerVecEx: 3-component vector helpers.
struct LayerVecEx { float x, y, z; };
inline LayerVecEx operator+(LayerVecEx a, LayerVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVecEx operator-(LayerVecEx a, LayerVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVecEx operator*(LayerVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVecEx a, LayerVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVecEx cross(LayerVecEx a, LayerVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVecEx a) { return std::sqrt(dot(a, a)); }
inline LayerVecEx normalize(LayerVecEx a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : LayerVecEx{0, 0, 0}; }
inline LayerVecEx lerp(LayerVecEx a, LayerVecEx b, float t) { return a + (b - a) * t; }

} // namespace ath::render
