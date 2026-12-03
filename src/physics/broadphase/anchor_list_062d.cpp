// src/physics/broadphase/anchor_list_062d.cpp
// ath engine 41.30-beta -- physics/broadphase
#include <vector>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <new>
#include <cmath>
#include "ath/net/entry_grid_0324.h"
#include "ath/render/epoch_list_060b.h"

namespace ath::physics {

static constexpr const char* kBuild_062d = "41.30-beta";

// LayerVec: 3-component vector helpers.
struct LayerVec { float x, y, z; };
inline LayerVec operator+(LayerVec a, LayerVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVec operator-(LayerVec a, LayerVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVec operator*(LayerVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVec a, LayerVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVec cross(LayerVec a, LayerVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVec a) { return std::sqrt(dot(a, a)); }
inline LayerVec normalize(LayerVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : LayerVec{0, 0, 0}; }
inline LayerVec lerp(LayerVec a, LayerVec b, float t) { return a + (b - a) * t; }

// ProbeVecDense: 3-component vector helpers.
struct ProbeVecDense { float x, y, z; };
inline ProbeVecDense operator+(ProbeVecDense a, ProbeVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ProbeVecDense operator-(ProbeVecDense a, ProbeVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ProbeVecDense operator*(ProbeVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ProbeVecDense a, ProbeVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ProbeVecDense cross(ProbeVecDense a, ProbeVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ProbeVecDense a) { return std::sqrt(dot(a, a)); }
inline ProbeVecDense normalize(ProbeVecDense a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ProbeVecDense{0, 0, 0}; }
inline ProbeVecDense lerp(ProbeVecDense a, ProbeVecDense b, float t) { return a + (b - a) * t; }

// LayerVecFast: 3-component vector helpers.
struct LayerVecFast { float x, y, z; };
inline LayerVecFast operator+(LayerVecFast a, LayerVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVecFast operator-(LayerVecFast a, LayerVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVecFast operator*(LayerVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVecFast a, LayerVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVecFast cross(LayerVecFast a, LayerVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVecFast a) { return std::sqrt(dot(a, a)); }
inline LayerVecFast normalize(LayerVecFast a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : LayerVecFast{0, 0, 0}; }
inline LayerVecFast lerp(LayerVecFast a, LayerVecFast b, float t) { return a + (b - a) * t; }

// PacketGrid: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbPacketGrid { float min[3]; float max[3]; uint32_t id; };
class PacketGrid {
public:
    explicit PacketGrid(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbPacketGrid* b) {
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
    struct Item { uint64_t k; const AabbPacketGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbPacketGrid& a, const AabbPacketGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// CursorGrid: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbCursorGrid { float min[3]; float max[3]; uint32_t id; };
class CursorGrid {
public:
    explicit CursorGrid(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbCursorGrid* b) {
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
    struct Item { uint64_t k; const AabbCursorGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbCursorGrid& a, const AabbCursorGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// BatchVecShared: 3-component vector helpers.
struct BatchVecShared { float x, y, z; };
inline BatchVecShared operator+(BatchVecShared a, BatchVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BatchVecShared operator-(BatchVecShared a, BatchVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BatchVecShared operator*(BatchVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BatchVecShared a, BatchVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BatchVecShared cross(BatchVecShared a, BatchVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BatchVecShared a) { return std::sqrt(dot(a, a)); }
inline BatchVecShared normalize(BatchVecShared a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BatchVecShared{0, 0, 0}; }
inline BatchVecShared lerp(BatchVecShared a, BatchVecShared b, float t) { return a + (b - a) * t; }

// CellVec: 3-component vector helpers.
struct CellVec { float x, y, z; };
inline CellVec operator+(CellVec a, CellVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVec operator-(CellVec a, CellVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVec operator*(CellVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVec a, CellVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVec cross(CellVec a, CellVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVec a) { return std::sqrt(dot(a, a)); }
inline CellVec normalize(CellVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : CellVec{0, 0, 0}; }
inline CellVec lerp(CellVec a, CellVec b, float t) { return a + (b - a) * t; }

} // namespace ath::physics
