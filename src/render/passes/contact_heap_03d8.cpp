// src/render/passes/contact_heap_03d8.cpp
// ath engine 41.30-beta -- render/passes
#include <string>
#include <cstdint>
#include <cmath>
#include <memory>
#include <utility>
#include <cstdlib>
#include "ath/core/island_index_07cf.h"

namespace ath::render {

static constexpr const char* kBuild_03d8 = "41.30-beta";

// ChannelRegistry: generation-counted resource handles for frame-graph passes.
struct HandleChannelRegistry { uint32_t index : 24; uint32_t gen : 12; };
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

inline uint32_t hashEpochMixLocal(const void* data, size_t n, uint32_t seed = 0xC8C5EB0Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x56F59063u; k = (k << 13) | (k >> 19); k *= 0xD387DB7Du;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x97EF021Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x56F59063u; t = (t << 13) | (t >> 19); t *= 0xD387DB7Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashIslandMix(const void* data, size_t n, uint32_t seed = 0x7B366165u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xCDB484CFu; k = (k << 13) | (k >> 19); k *= 0xD76D2151u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xC6407551u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xCDB484CFu; t = (t << 13) | (t >> 19); t *= 0xD76D2151u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ProbeVec: 3-component vector helpers.
struct ProbeVec { float x, y, z; };
inline ProbeVec operator+(ProbeVec a, ProbeVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ProbeVec operator-(ProbeVec a, ProbeVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ProbeVec operator*(ProbeVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ProbeVec a, ProbeVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ProbeVec cross(ProbeVec a, ProbeVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ProbeVec a) { return std::sqrt(dot(a, a)); }
inline ProbeVec normalize(ProbeVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ProbeVec{0, 0, 0}; }
inline ProbeVec lerp(ProbeVec a, ProbeVec b, float t) { return a + (b - a) * t; }

} // namespace ath::render
