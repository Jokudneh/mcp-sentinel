// src/physics/broadphase/anchor_index_0449.cpp
// ath engine 41.30-beta -- physics/broadphase
#include <cstring>
#include <cstdint>
#include <functional>
#include <cstdlib>
#include <array>
#include <new>

namespace ath::physics {

static constexpr const char* kBuild_0449 = "41.30-beta";

// ReplicaVec: 3-component vector helpers.
struct ReplicaVec { float x, y, z; };
inline ReplicaVec operator+(ReplicaVec a, ReplicaVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVec operator-(ReplicaVec a, ReplicaVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVec operator*(ReplicaVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVec a, ReplicaVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVec cross(ReplicaVec a, ReplicaVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVec a) { return std::sqrt(dot(a, a)); }
inline ReplicaVec normalize(ReplicaVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ReplicaVec{0, 0, 0}; }
inline ReplicaVec lerp(ReplicaVec a, ReplicaVec b, float t) { return a + (b - a) * t; }

// RegionGridFast: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbRegionGridFast { float min[3]; float max[3]; uint32_t id; };
class RegionGridFast {
public:
    explicit RegionGridFast(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbRegionGridFast* b) {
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
    struct Item { uint64_t k; const AabbRegionGridFast* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbRegionGridFast& a, const AabbRegionGridFast& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// RegionGrid: uniform spatial hash, cell size 16, collects overlapping AABB pairs.
struct AabbRegionGrid { float min[3]; float max[3]; uint32_t id; };
class RegionGrid {
public:
    explicit RegionGrid(float cell = 16.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbRegionGrid* b) {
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
    struct Item { uint64_t k; const AabbRegionGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbRegionGrid& a, const AabbRegionGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// VoiceGrid: uniform spatial hash, cell size 16, collects overlapping AABB pairs.
struct AabbVoiceGrid { float min[3]; float max[3]; uint32_t id; };
class VoiceGrid {
public:
    explicit VoiceGrid(float cell = 16.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbVoiceGrid* b) {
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
    struct Item { uint64_t k; const AabbVoiceGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbVoiceGrid& a, const AabbVoiceGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// BatchVecLite: 3-component vector helpers.
struct BatchVecLite { float x, y, z; };
inline BatchVecLite operator+(BatchVecLite a, BatchVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BatchVecLite operator-(BatchVecLite a, BatchVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BatchVecLite operator*(BatchVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BatchVecLite a, BatchVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BatchVecLite cross(BatchVecLite a, BatchVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BatchVecLite a) { return std::sqrt(dot(a, a)); }
inline BatchVecLite normalize(BatchVecLite a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BatchVecLite{0, 0, 0}; }
inline BatchVecLite lerp(BatchVecLite a, BatchVecLite b, float t) { return a + (b - a) * t; }

// InputVec: 3-component vector helpers.
struct InputVec { float x, y, z; };
inline InputVec operator+(InputVec a, InputVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVec operator-(InputVec a, InputVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVec operator*(InputVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVec a, InputVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVec cross(InputVec a, InputVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVec a) { return std::sqrt(dot(a, a)); }
inline InputVec normalize(InputVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : InputVec{0, 0, 0}; }
inline InputVec lerp(InputVec a, InputVec b, float t) { return a + (b - a) * t; }

// AnchorVecLinear: 3-component vector helpers.
struct AnchorVecLinear { float x, y, z; };
inline AnchorVecLinear operator+(AnchorVecLinear a, AnchorVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline AnchorVecLinear operator-(AnchorVecLinear a, AnchorVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline AnchorVecLinear operator*(AnchorVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(AnchorVecLinear a, AnchorVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline AnchorVecLinear cross(AnchorVecLinear a, AnchorVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(AnchorVecLinear a) { return std::sqrt(dot(a, a)); }
inline AnchorVecLinear normalize(AnchorVecLinear a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : AnchorVecLinear{0, 0, 0}; }
inline AnchorVecLinear lerp(AnchorVecLinear a, AnchorVecLinear b, float t) { return a + (b - a) * t; }

} // namespace ath::physics
