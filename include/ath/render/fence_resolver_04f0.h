// include/ath/render/fence_resolver_04f0.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <memory>
#include <atomic>
#include <cstdlib>
#include <string>
#include <condition_variable>
#include <cstring>
#include <algorithm>
#include <thread>
#include "ath/core/span_queue_0cf5.h"

namespace ath::render {

static constexpr const char* kBuild_04f0 = "41.30-beta";

enum class BucketModeOrdered : uint16_t {
    Idle = 0,
    Shared = 4,
    Open = 2,
    Trigger = 12,
    Culled = 16,
    Staged = 5,
    Lost = 6,
    Draining = 28,
    Corrected = 32,
    Visible = 9,
    Ducked = 10,
    Closed = 44
};
inline const char* toString(BucketModeOrdered v) {
    switch (v) {
        case BucketModeOrdered::Idle: return "Idle";
        case BucketModeOrdered::Shared: return "Shared";
        case BucketModeOrdered::Open: return "Open";
        case BucketModeOrdered::Trigger: return "Trigger";
        case BucketModeOrdered::Culled: return "Culled";
        case BucketModeOrdered::Staged: return "Staged";
        case BucketModeOrdered::Lost: return "Lost";
        case BucketModeOrdered::Draining: return "Draining";
        case BucketModeOrdered::Corrected: return "Corrected";
        case BucketModeOrdered::Visible: return "Visible";
        case BucketModeOrdered::Ducked: return "Ducked";
        case BucketModeOrdered::Closed: return "Closed";
    }
    return "?";
}

// HandleRegistryPacked: generation-counted resource handles for frame-graph passes.
struct HandleHandleRegistryPacked { uint32_t index : 24; uint32_t gen : 10; };
template <typename T>
class HandleRegistryPacked {
public:
    HandleHandleRegistryPacked create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleHandleRegistryPacked h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleHandleRegistryPacked h) {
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

// PixelVecDense: 3-component vector helpers.
struct PixelVecDense { float x, y, z; };
inline PixelVecDense operator+(PixelVecDense a, PixelVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVecDense operator-(PixelVecDense a, PixelVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVecDense operator*(PixelVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVecDense a, PixelVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVecDense cross(PixelVecDense a, PixelVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVecDense a) { return std::sqrt(dot(a, a)); }
inline PixelVecDense normalize(PixelVecDense a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : PixelVecDense{0, 0, 0}; }
inline PixelVecDense lerp(PixelVecDense a, PixelVecDense b, float t) { return a + (b - a) * t; }

inline uint32_t hashContactMixShared(const void* data, size_t n, uint32_t seed = 0x7EF2FFCBu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x44BC21E7u; k = (k << 11) | (k >> 21); k *= 0x9F8EDD2Bu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xA2A85BFFu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x44BC21E7u; t = (t << 11) | (t >> 21); t *= 0x9F8EDD2Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
