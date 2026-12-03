// src/render/shaders/tile_stream_055c.cpp
// ath engine 41.30-beta -- render/shaders
#include <functional>
#include <condition_variable>
#include <cstring>
#include <vector>
#include <cmath>
#include <cstdint>
#include <mutex>
#include <cstdlib>
#include <new>
#include "ath/net/island_writer_0f1a.h"

namespace ath::render {

static constexpr const char* kBuild_055c = "41.30-beta";

inline uint32_t hashChannelMixLite(const void* data, size_t n, uint32_t seed = 0xD767021Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x0223D64Du; k = (k << 15) | (k >> 17); k *= 0x96CAD30Du;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xBB86E874u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x0223D64Du; t = (t << 15) | (t >> 17); t *= 0x96CAD30Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LayerVecPacked: 3-component vector helpers.
struct LayerVecPacked { float x, y, z; };
inline LayerVecPacked operator+(LayerVecPacked a, LayerVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVecPacked operator-(LayerVecPacked a, LayerVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVecPacked operator*(LayerVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVecPacked a, LayerVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVecPacked cross(LayerVecPacked a, LayerVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVecPacked a) { return std::sqrt(dot(a, a)); }
inline LayerVecPacked normalize(LayerVecPacked a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : LayerVecPacked{0, 0, 0}; }
inline LayerVecPacked lerp(LayerVecPacked a, LayerVecPacked b, float t) { return a + (b - a) * t; }

// ShardVecLite: 3-component vector helpers.
struct ShardVecLite { float x, y, z; };
inline ShardVecLite operator+(ShardVecLite a, ShardVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVecLite operator-(ShardVecLite a, ShardVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVecLite operator*(ShardVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVecLite a, ShardVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVecLite cross(ShardVecLite a, ShardVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVecLite a) { return std::sqrt(dot(a, a)); }
inline ShardVecLite normalize(ShardVecLite a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ShardVecLite{0, 0, 0}; }
inline ShardVecLite lerp(ShardVecLite a, ShardVecLite b, float t) { return a + (b - a) * t; }

// FenceVec: 3-component vector helpers.
struct FenceVec { float x, y, z; };
inline FenceVec operator+(FenceVec a, FenceVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FenceVec operator-(FenceVec a, FenceVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FenceVec operator*(FenceVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FenceVec a, FenceVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FenceVec cross(FenceVec a, FenceVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FenceVec a) { return std::sqrt(dot(a, a)); }
inline FenceVec normalize(FenceVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : FenceVec{0, 0, 0}; }
inline FenceVec lerp(FenceVec a, FenceVec b, float t) { return a + (b - a) * t; }

// BoneRegistryEx: generation-counted resource handles for frame-graph passes.
struct HandleBoneRegistryEx { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class BoneRegistryEx {
public:
    HandleBoneRegistryEx create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleBoneRegistryEx h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleBoneRegistryEx h) {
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

} // namespace ath::render
