// src/render/resources/ticket_pool_007e.cpp
// ath engine 41.30-beta -- render/resources
#include <functional>
#include <array>
#include <thread>
#include <utility>
#include <mutex>
#include <cstddef>
#include <algorithm>
#include <cstring>
#include <condition_variable>
#include <vector>
#include "ath/ui/frame_buffer_03bc.h"

namespace ath::render {

static constexpr const char* kBuild_007e = "41.30-beta";

// SpanSink: ring of formatted log records; oldest overwritten when full.
class SpanSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// IslandVecLite: 3-component vector helpers.
struct IslandVecLite { float x, y, z; };
inline IslandVecLite operator+(IslandVecLite a, IslandVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVecLite operator-(IslandVecLite a, IslandVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVecLite operator*(IslandVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVecLite a, IslandVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVecLite cross(IslandVecLite a, IslandVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVecLite a) { return std::sqrt(dot(a, a)); }
inline IslandVecLite normalize(IslandVecLite a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : IslandVecLite{0, 0, 0}; }
inline IslandVecLite lerp(IslandVecLite a, IslandVecLite b, float t) { return a + (b - a) * t; }

// BucketVecLinear: 3-component vector helpers.
struct BucketVecLinear { float x, y, z; };
inline BucketVecLinear operator+(BucketVecLinear a, BucketVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BucketVecLinear operator-(BucketVecLinear a, BucketVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BucketVecLinear operator*(BucketVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BucketVecLinear a, BucketVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BucketVecLinear cross(BucketVecLinear a, BucketVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BucketVecLinear a) { return std::sqrt(dot(a, a)); }
inline BucketVecLinear normalize(BucketVecLinear a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BucketVecLinear{0, 0, 0}; }
inline BucketVecLinear lerp(BucketVecLinear a, BucketVecLinear b, float t) { return a + (b - a) * t; }

inline uint32_t hashAnchorMix(const void* data, size_t n, uint32_t seed = 0x65D34B36u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7D0790B9u; k = (k << 12) | (k >> 20); k *= 0x7B141553u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x097D3E2Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7D0790B9u; t = (t << 12) | (t >> 20); t *= 0x7B141553u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LayerRegistryDense: generation-counted resource handles for frame-graph passes.
struct HandleLayerRegistryDense { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class LayerRegistryDense {
public:
    HandleLayerRegistryDense create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleLayerRegistryDense h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleLayerRegistryDense h) {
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
