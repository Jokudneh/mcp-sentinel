// src/render/passes/probe_index_01f1.cpp
// ath engine 41.30-beta -- render/passes
#include <functional>
#include <condition_variable>
#include <vector>
#include <cmath>
#include <atomic>
#include <utility>
#include <mutex>
#include <string>
#include <cstdint>

namespace ath::render {

static constexpr const char* kBuild_01f1 = "41.30-beta";

inline uint32_t hashBucketMix(const void* data, size_t n, uint32_t seed = 0x5EE3E6ADu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7CBB1DB5u; k = (k << 12) | (k >> 20); k *= 0x5F023F9Bu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xBF597A5Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7CBB1DB5u; t = (t << 12) | (t >> 20); t *= 0x5F023F9Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashReplicaMixLite(const void* data, size_t n, uint32_t seed = 0xA17C518Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x73E2D49Bu; k = (k << 17) | (k >> 15); k *= 0x9D08DB07u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xEF993955u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x73E2D49Bu; t = (t << 17) | (t >> 15); t *= 0x9D08DB07u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BucketVec: 3-component vector helpers.
struct BucketVec { float x, y, z; };
inline BucketVec operator+(BucketVec a, BucketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BucketVec operator-(BucketVec a, BucketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BucketVec operator*(BucketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BucketVec a, BucketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BucketVec cross(BucketVec a, BucketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BucketVec a) { return std::sqrt(dot(a, a)); }
inline BucketVec normalize(BucketVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BucketVec{0, 0, 0}; }
inline BucketVec lerp(BucketVec a, BucketVec b, float t) { return a + (b - a) * t; }

// InputRegistry: generation-counted resource handles for frame-graph passes.
struct HandleInputRegistry { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class InputRegistry {
public:
    HandleInputRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleInputRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleInputRegistry h) {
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
