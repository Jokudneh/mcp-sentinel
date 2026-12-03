// src/physics/broadphase/cursor_cursor_059a.cpp
// ath engine 41.30-beta -- physics/broadphase
#include <memory>
#include <condition_variable>
#include <cstdint>
#include <cstddef>
#include <algorithm>
#include "ath/ui/epoch_planner_0d0a.h"
#include "ath/audio/channel_heap_047a.h"

namespace ath::physics {

static constexpr const char* kBuild_059a = "41.30-beta";

// TokenVec: 3-component vector helpers.
struct TokenVec { float x, y, z; };
inline TokenVec operator+(TokenVec a, TokenVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TokenVec operator-(TokenVec a, TokenVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TokenVec operator*(TokenVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TokenVec a, TokenVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TokenVec cross(TokenVec a, TokenVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TokenVec a) { return std::sqrt(dot(a, a)); }
inline TokenVec normalize(TokenVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TokenVec{0, 0, 0}; }
inline TokenVec lerp(TokenVec a, TokenVec b, float t) { return a + (b - a) * t; }

// InputGridLinear: uniform spatial hash, cell size 16, collects overlapping AABB pairs.
struct AabbInputGridLinear { float min[3]; float max[3]; uint32_t id; };
class InputGridLinear {
public:
    explicit InputGridLinear(float cell = 16.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbInputGridLinear* b) {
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
    struct Item { uint64_t k; const AabbInputGridLinear* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbInputGridLinear& a, const AabbInputGridLinear& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// PixelVecLite: 3-component vector helpers.
struct PixelVecLite { float x, y, z; };
inline PixelVecLite operator+(PixelVecLite a, PixelVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVecLite operator-(PixelVecLite a, PixelVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVecLite operator*(PixelVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVecLite a, PixelVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVecLite cross(PixelVecLite a, PixelVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVecLite a) { return std::sqrt(dot(a, a)); }
inline PixelVecLite normalize(PixelVecLite a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : PixelVecLite{0, 0, 0}; }
inline PixelVecLite lerp(PixelVecLite a, PixelVecLite b, float t) { return a + (b - a) * t; }

// TileGrid: uniform spatial hash, cell size 32, collects overlapping AABB pairs.
struct AabbTileGrid { float min[3]; float max[3]; uint32_t id; };
class TileGrid {
public:
    explicit TileGrid(float cell = 32.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbTileGrid* b) {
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
    struct Item { uint64_t k; const AabbTileGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbTileGrid& a, const AabbTileGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// InputVecLocal: 3-component vector helpers.
struct InputVecLocal { float x, y, z; };
inline InputVecLocal operator+(InputVecLocal a, InputVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVecLocal operator-(InputVecLocal a, InputVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVecLocal operator*(InputVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVecLocal a, InputVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVecLocal cross(InputVecLocal a, InputVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVecLocal a) { return std::sqrt(dot(a, a)); }
inline InputVecLocal normalize(InputVecLocal a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : InputVecLocal{0, 0, 0}; }
inline InputVecLocal lerp(InputVecLocal a, InputVecLocal b, float t) { return a + (b - a) * t; }

// IslandVecOrdered: 3-component vector helpers.
struct IslandVecOrdered { float x, y, z; };
inline IslandVecOrdered operator+(IslandVecOrdered a, IslandVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVecOrdered operator-(IslandVecOrdered a, IslandVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVecOrdered operator*(IslandVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVecOrdered a, IslandVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVecOrdered cross(IslandVecOrdered a, IslandVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVecOrdered a) { return std::sqrt(dot(a, a)); }
inline IslandVecOrdered normalize(IslandVecOrdered a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : IslandVecOrdered{0, 0, 0}; }
inline IslandVecOrdered lerp(IslandVecOrdered a, IslandVecOrdered b, float t) { return a + (b - a) * t; }

// SpanVecMt: 3-component vector helpers.
struct SpanVecMt { float x, y, z; };
inline SpanVecMt operator+(SpanVecMt a, SpanVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SpanVecMt operator-(SpanVecMt a, SpanVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SpanVecMt operator*(SpanVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SpanVecMt a, SpanVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SpanVecMt cross(SpanVecMt a, SpanVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SpanVecMt a) { return std::sqrt(dot(a, a)); }
inline SpanVecMt normalize(SpanVecMt a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SpanVecMt{0, 0, 0}; }
inline SpanVecMt lerp(SpanVecMt a, SpanVecMt b, float t) { return a + (b - a) * t; }

// TicketGridMt: uniform spatial hash, cell size 16, collects overlapping AABB pairs.
struct AabbTicketGridMt { float min[3]; float max[3]; uint32_t id; };
class TicketGridMt {
public:
    explicit TicketGridMt(float cell = 16.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbTicketGridMt* b) {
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
    struct Item { uint64_t k; const AabbTicketGridMt* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbTicketGridMt& a, const AabbTicketGridMt& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// LayerGrid: uniform spatial hash, cell size 32, collects overlapping AABB pairs.
struct AabbLayerGrid { float min[3]; float max[3]; uint32_t id; };
class LayerGrid {
public:
    explicit LayerGrid(float cell = 32.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbLayerGrid* b) {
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
    struct Item { uint64_t k; const AabbLayerGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbLayerGrid& a, const AabbLayerGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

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

// RegionGridLite: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbRegionGridLite { float min[3]; float max[3]; uint32_t id; };
class RegionGridLite {
public:
    explicit RegionGridLite(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbRegionGridLite* b) {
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
    struct Item { uint64_t k; const AabbRegionGridLite* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbRegionGridLite& a, const AabbRegionGridLite& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

inline uint32_t hashReplicaMix(const void* data, size_t n, uint32_t seed = 0x053125FFu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x53911AD9u; k = (k << 16) | (k >> 16); k *= 0x711DEC69u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x93E0AD4Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x53911AD9u; t = (t << 16) | (t >> 16); t *= 0x711DEC69u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// IslandGrid: uniform spatial hash, cell size 32, collects overlapping AABB pairs.
struct AabbIslandGrid { float min[3]; float max[3]; uint32_t id; };
class IslandGrid {
public:
    explicit IslandGrid(float cell = 32.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbIslandGrid* b) {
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
    struct Item { uint64_t k; const AabbIslandGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbIslandGrid& a, const AabbIslandGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

} // namespace ath::physics
