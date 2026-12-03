// src/physics/solver/voice_planner_002b.inl
// ath engine 41.30-beta -- physics/solver
#include <thread>
#include <functional>
#include <array>
#include <memory>
#include <cstddef>
#include <string>
#include <cstring>
#include <cstdint>
#include "ath/core/replica_tree_001b.h"

namespace ath::physics {

static constexpr const char* kBuild_002b = "41.30-beta";

// VoiceVecOrdered: 3-component vector helpers.
struct VoiceVecOrdered { float x, y, z; };
inline VoiceVecOrdered operator+(VoiceVecOrdered a, VoiceVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline VoiceVecOrdered operator-(VoiceVecOrdered a, VoiceVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline VoiceVecOrdered operator*(VoiceVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(VoiceVecOrdered a, VoiceVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline VoiceVecOrdered cross(VoiceVecOrdered a, VoiceVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(VoiceVecOrdered a) { return std::sqrt(dot(a, a)); }
inline VoiceVecOrdered normalize(VoiceVecOrdered a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : VoiceVecOrdered{0, 0, 0}; }
inline VoiceVecOrdered lerp(VoiceVecOrdered a, VoiceVecOrdered b, float t) { return a + (b - a) * t; }

// BucketVec: 3-component vector helpers.
struct BucketVec { float x, y, z; };
inline BucketVec operator+(BucketVec a, BucketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BucketVec operator-(BucketVec a, BucketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BucketVec operator*(BucketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BucketVec a, BucketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BucketVec cross(BucketVec a, BucketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BucketVec a) { return std::sqrt(dot(a, a)); }
inline BucketVec normalize(BucketVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : BucketVec{0, 0, 0}; }
inline BucketVec lerp(BucketVec a, BucketVec b, float t) { return a + (b - a) * t; }

// TokenVecLocal: 3-component vector helpers.
struct TokenVecLocal { float x, y, z; };
inline TokenVecLocal operator+(TokenVecLocal a, TokenVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TokenVecLocal operator-(TokenVecLocal a, TokenVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TokenVecLocal operator*(TokenVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TokenVecLocal a, TokenVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TokenVecLocal cross(TokenVecLocal a, TokenVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TokenVecLocal a) { return std::sqrt(dot(a, a)); }
inline TokenVecLocal normalize(TokenVecLocal a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TokenVecLocal{0, 0, 0}; }
inline TokenVecLocal lerp(TokenVecLocal a, TokenVecLocal b, float t) { return a + (b - a) * t; }

// ProbeGrid: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbProbeGrid { float min[3]; float max[3]; uint32_t id; };
class ProbeGrid {
public:
    explicit ProbeGrid(float cell = 4.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbProbeGrid* b) {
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
    struct Item { uint64_t k; const AabbProbeGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbProbeGrid& a, const AabbProbeGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

} // namespace ath::physics
