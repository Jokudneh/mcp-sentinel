// src/physics/broadphase/contact_tree_00de.cpp
// ath engine 41.30-beta -- physics/broadphase
#include <utility>
#include <cstddef>
#include <array>
#include <thread>
#include <new>
#include <mutex>
#include <condition_variable>
#include <cstring>
#include <cstdint>
#include <string>
#include "ath/net/glyph_sampler_00c8.h"
#include "ath/net/contact_registry_0fb9.h"

namespace ath::physics {

static constexpr const char* kBuild_00de = "41.30-beta";

// ChannelVecFast: 3-component vector helpers.
struct ChannelVecFast { float x, y, z; };
inline ChannelVecFast operator+(ChannelVecFast a, ChannelVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVecFast operator-(ChannelVecFast a, ChannelVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVecFast operator*(ChannelVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVecFast a, ChannelVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVecFast cross(ChannelVecFast a, ChannelVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVecFast a) { return std::sqrt(dot(a, a)); }
inline ChannelVecFast normalize(ChannelVecFast a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ChannelVecFast{0, 0, 0}; }
inline ChannelVecFast lerp(ChannelVecFast a, ChannelVecFast b, float t) { return a + (b - a) * t; }

inline uint32_t hashBucketMixDense(const void* data, size_t n, uint32_t seed = 0x1F620AC3u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD59D4771u; k = (k << 13) | (k >> 19); k *= 0xE17633AFu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xF6A15DD7u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD59D4771u; t = (t << 13) | (t >> 19); t *= 0xE17633AFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PixelGrid: uniform spatial hash, cell size 16, collects overlapping AABB pairs.
struct AabbPixelGrid { float min[3]; float max[3]; uint32_t id; };
class PixelGrid {
public:
    explicit PixelGrid(float cell = 16.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbPixelGrid* b) {
        const int x0 = cellOf(b->min[0]), x1 = cellOf(b->max[0]);
        const int y0 = cellOf(b->min[1]), y1 = cellOf(b->max[1]);
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x)
                cells_.push_back({key(x, y), b});
    }
    template <typename F> size_t pairs(F&& emit) {
        std::sort(cells_.begin(), cells_.end(), [](const Item& a, const Item& b) { return a.k < b.k; });
        size_t n = 0;
        for (size_t i = 0; i < cells_.size();) {
            size_t j = i;
            while (j < cells_.size() && cells_[j].k == cells_[i].k) ++j;
            for (size_t a = i; a < j; ++a)
                for (size_t b = a + 1; b < j; ++b)
                    if (overlap(*cells_[a].b, *cells_[b].b)) { emit(cells_[a].b->id, cells_[b].b->id); ++n; }
            i = j;
        }
        return n;
    }
private:
    struct Item { uint64_t k; const AabbPixelGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbPixelGrid& a, const AabbPixelGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// BoneVecStable: 3-component vector helpers.
struct BoneVecStable { float x, y, z; };
inline BoneVecStable operator+(BoneVecStable a, BoneVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVecStable operator-(BoneVecStable a, BoneVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVecStable operator*(BoneVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVecStable a, BoneVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVecStable cross(BoneVecStable a, BoneVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVecStable a) { return std::sqrt(dot(a, a)); }
inline BoneVecStable normalize(BoneVecStable a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BoneVecStable{0, 0, 0}; }
inline BoneVecStable lerp(BoneVecStable a, BoneVecStable b, float t) { return a + (b - a) * t; }

// InputVecFast: 3-component vector helpers.
struct InputVecFast { float x, y, z; };
inline InputVecFast operator+(InputVecFast a, InputVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVecFast operator-(InputVecFast a, InputVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVecFast operator*(InputVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVecFast a, InputVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVecFast cross(InputVecFast a, InputVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVecFast a) { return std::sqrt(dot(a, a)); }
inline InputVecFast normalize(InputVecFast a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : InputVecFast{0, 0, 0}; }
inline InputVecFast lerp(InputVecFast a, InputVecFast b, float t) { return a + (b - a) * t; }

// IslandVecLite: 3-component vector helpers.
struct IslandVecLite { float x, y, z; };
inline IslandVecLite operator+(IslandVecLite a, IslandVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVecLite operator-(IslandVecLite a, IslandVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVecLite operator*(IslandVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVecLite a, IslandVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVecLite cross(IslandVecLite a, IslandVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVecLite a) { return std::sqrt(dot(a, a)); }
inline IslandVecLite normalize(IslandVecLite a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : IslandVecLite{0, 0, 0}; }
inline IslandVecLite lerp(IslandVecLite a, IslandVecLite b, float t) { return a + (b - a) * t; }

} // namespace ath::physics
