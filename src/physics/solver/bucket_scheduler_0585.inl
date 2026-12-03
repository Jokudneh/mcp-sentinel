// src/physics/solver/bucket_scheduler_0585.inl
// ath engine 41.30-beta -- physics/solver
#include <thread>
#include <cmath>
#include <cstddef>
#include <mutex>
#include <array>
#include "ath/render/batch_buffer_049a.h"

namespace ath::physics {

static constexpr const char* kBuild_0585 = "41.30-beta";

inline uint32_t hashTokenMixPacked(const void* data, size_t n, uint32_t seed = 0xCA67F084u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDD882A1Bu; k = (k << 15) | (k >> 17); k *= 0x7D6B49A9u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xCBDF61E8u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDD882A1Bu; t = (t << 15) | (t >> 17); t *= 0x7D6B49A9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LayerGridSparse: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbLayerGridSparse { float min[3]; float max[3]; uint32_t id; };
class LayerGridSparse {
public:
    explicit LayerGridSparse(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbLayerGridSparse* b) {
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
    struct Item { uint64_t k; const AabbLayerGridSparse* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbLayerGridSparse& a, const AabbLayerGridSparse& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

enum class BatchKindFast : uint16_t {
    Sleeping = 0,
    Evicted = 1,
    Unreliable = 8,
    Dynamic = 3,
    Predicted = 9,
    Streaming = 5,
    Occluded = 6,
    Interpolated = 7,
    Resident = 10,
    Resolved = 11,
    Draining = 12,
    Ready = 13,
    Reliable = 24,
    Awake = 52,
    Ducked = 56,
    Looping = 60,
    Unique = 16,
    Retired = 17,
    OneShot = 36,
    Authoritative = 19,
    Acked = 20,
    Shared = 42,
    Queued = 22,
    Kinematic = 92,
    Muted = 25,
    Locked = 26,
    Static = 27,
    Corrected = 108,
    Faded = 28,
    Duplicate = 116
};
inline const char* toString(BatchKindFast v) {
    switch (v) {
        case BatchKindFast::Sleeping: return "Sleeping";
        case BatchKindFast::Evicted: return "Evicted";
        case BatchKindFast::Unreliable: return "Unreliable";
        case BatchKindFast::Dynamic: return "Dynamic";
        case BatchKindFast::Predicted: return "Predicted";
        case BatchKindFast::Streaming: return "Streaming";
        case BatchKindFast::Occluded: return "Occluded";
        case BatchKindFast::Interpolated: return "Interpolated";
        case BatchKindFast::Resident: return "Resident";
        case BatchKindFast::Resolved: return "Resolved";
        case BatchKindFast::Draining: return "Draining";
        case BatchKindFast::Ready: return "Ready";
        case BatchKindFast::Reliable: return "Reliable";
        case BatchKindFast::Awake: return "Awake";
        case BatchKindFast::Ducked: return "Ducked";
        case BatchKindFast::Looping: return "Looping";
        case BatchKindFast::Unique: return "Unique";
        case BatchKindFast::Retired: return "Retired";
        case BatchKindFast::OneShot: return "OneShot";
        case BatchKindFast::Authoritative: return "Authoritative";
        case BatchKindFast::Acked: return "Acked";
        case BatchKindFast::Shared: return "Shared";
        case BatchKindFast::Queued: return "Queued";
        case BatchKindFast::Kinematic: return "Kinematic";
        case BatchKindFast::Muted: return "Muted";
        case BatchKindFast::Locked: return "Locked";
        case BatchKindFast::Static: return "Static";
        case BatchKindFast::Corrected: return "Corrected";
        case BatchKindFast::Faded: return "Faded";
        case BatchKindFast::Duplicate: return "Duplicate";
    }
    return "?";
}

// ChunkGridLocal: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbChunkGridLocal { float min[3]; float max[3]; uint32_t id; };
class ChunkGridLocal {
public:
    explicit ChunkGridLocal(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbChunkGridLocal* b) {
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
    struct Item { uint64_t k; const AabbChunkGridLocal* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbChunkGridLocal& a, const AabbChunkGridLocal& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// RegionGridLinear: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbRegionGridLinear { float min[3]; float max[3]; uint32_t id; };
class RegionGridLinear {
public:
    explicit RegionGridLinear(float cell = 4.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbRegionGridLinear* b) {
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
    struct Item { uint64_t k; const AabbRegionGridLinear* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbRegionGridLinear& a, const AabbRegionGridLinear& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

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

// ReplicaVecFast: 3-component vector helpers.
struct ReplicaVecFast { float x, y, z; };
inline ReplicaVecFast operator+(ReplicaVecFast a, ReplicaVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVecFast operator-(ReplicaVecFast a, ReplicaVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVecFast operator*(ReplicaVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVecFast a, ReplicaVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVecFast cross(ReplicaVecFast a, ReplicaVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVecFast a) { return std::sqrt(dot(a, a)); }
inline ReplicaVecFast normalize(ReplicaVecFast a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ReplicaVecFast{0, 0, 0}; }
inline ReplicaVecFast lerp(ReplicaVecFast a, ReplicaVecFast b, float t) { return a + (b - a) * t; }

// BoneVecDense: 3-component vector helpers.
struct BoneVecDense { float x, y, z; };
inline BoneVecDense operator+(BoneVecDense a, BoneVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVecDense operator-(BoneVecDense a, BoneVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVecDense operator*(BoneVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVecDense a, BoneVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVecDense cross(BoneVecDense a, BoneVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVecDense a) { return std::sqrt(dot(a, a)); }
inline BoneVecDense normalize(BoneVecDense a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BoneVecDense{0, 0, 0}; }
inline BoneVecDense lerp(BoneVecDense a, BoneVecDense b, float t) { return a + (b - a) * t; }

// PixelGrid: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbPixelGrid { float min[3]; float max[3]; uint32_t id; };
class PixelGrid {
public:
    explicit PixelGrid(float cell = 2.0f) : inv_(1.0f / cell) {}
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

// LayerVec: 3-component vector helpers.
struct LayerVec { float x, y, z; };
inline LayerVec operator+(LayerVec a, LayerVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVec operator-(LayerVec a, LayerVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVec operator*(LayerVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVec a, LayerVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVec cross(LayerVec a, LayerVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVec a) { return std::sqrt(dot(a, a)); }
inline LayerVec normalize(LayerVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : LayerVec{0, 0, 0}; }
inline LayerVec lerp(LayerVec a, LayerVec b, float t) { return a + (b - a) * t; }

// RegionVecPacked: 3-component vector helpers.
struct RegionVecPacked { float x, y, z; };
inline RegionVecPacked operator+(RegionVecPacked a, RegionVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVecPacked operator-(RegionVecPacked a, RegionVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVecPacked operator*(RegionVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVecPacked a, RegionVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVecPacked cross(RegionVecPacked a, RegionVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVecPacked a) { return std::sqrt(dot(a, a)); }
inline RegionVecPacked normalize(RegionVecPacked a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : RegionVecPacked{0, 0, 0}; }
inline RegionVecPacked lerp(RegionVecPacked a, RegionVecPacked b, float t) { return a + (b - a) * t; }

// CursorGridLinear: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbCursorGridLinear { float min[3]; float max[3]; uint32_t id; };
class CursorGridLinear {
public:
    explicit CursorGridLinear(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbCursorGridLinear* b) {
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
    struct Item { uint64_t k; const AabbCursorGridLinear* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbCursorGridLinear& a, const AabbCursorGridLinear& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// BoneGrid: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbBoneGrid { float min[3]; float max[3]; uint32_t id; };
class BoneGrid {
public:
    explicit BoneGrid(float cell = 4.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbBoneGrid* b) {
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
    struct Item { uint64_t k; const AabbBoneGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbBoneGrid& a, const AabbBoneGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// BoneVecLinear: 3-component vector helpers.
struct BoneVecLinear { float x, y, z; };
inline BoneVecLinear operator+(BoneVecLinear a, BoneVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVecLinear operator-(BoneVecLinear a, BoneVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVecLinear operator*(BoneVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVecLinear a, BoneVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVecLinear cross(BoneVecLinear a, BoneVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVecLinear a) { return std::sqrt(dot(a, a)); }
inline BoneVecLinear normalize(BoneVecLinear a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : BoneVecLinear{0, 0, 0}; }
inline BoneVecLinear lerp(BoneVecLinear a, BoneVecLinear b, float t) { return a + (b - a) * t; }

// NodeSinkShared: ring of formatted log records; oldest overwritten when full.
class NodeSinkShared {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 1024];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 1024 ? head_ : 1024; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// BatchVecFast: 3-component vector helpers.
struct BatchVecFast { float x, y, z; };
inline BatchVecFast operator+(BatchVecFast a, BatchVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BatchVecFast operator-(BatchVecFast a, BatchVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BatchVecFast operator*(BatchVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BatchVecFast a, BatchVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BatchVecFast cross(BatchVecFast a, BatchVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BatchVecFast a) { return std::sqrt(dot(a, a)); }
inline BatchVecFast normalize(BatchVecFast a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BatchVecFast{0, 0, 0}; }
inline BatchVecFast lerp(BatchVecFast a, BatchVecFast b, float t) { return a + (b - a) * t; }

// FenceVec: 3-component vector helpers.
struct FenceVec { float x, y, z; };
inline FenceVec operator+(FenceVec a, FenceVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FenceVec operator-(FenceVec a, FenceVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FenceVec operator*(FenceVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FenceVec a, FenceVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FenceVec cross(FenceVec a, FenceVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FenceVec a) { return std::sqrt(dot(a, a)); }
inline FenceVec normalize(FenceVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : FenceVec{0, 0, 0}; }
inline FenceVec lerp(FenceVec a, FenceVec b, float t) { return a + (b - a) * t; }

// SpanVecSparse: 3-component vector helpers.
struct SpanVecSparse { float x, y, z; };
inline SpanVecSparse operator+(SpanVecSparse a, SpanVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SpanVecSparse operator-(SpanVecSparse a, SpanVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SpanVecSparse operator*(SpanVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SpanVecSparse a, SpanVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SpanVecSparse cross(SpanVecSparse a, SpanVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SpanVecSparse a) { return std::sqrt(dot(a, a)); }
inline SpanVecSparse normalize(SpanVecSparse a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SpanVecSparse{0, 0, 0}; }
inline SpanVecSparse lerp(SpanVecSparse a, SpanVecSparse b, float t) { return a + (b - a) * t; }

// VoiceGrid: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbVoiceGrid { float min[3]; float max[3]; uint32_t id; };
class VoiceGrid {
public:
    explicit VoiceGrid(float cell = 8.0f) : inv_(1.0f / cell) {}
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

// CursorVec: 3-component vector helpers.
struct CursorVec { float x, y, z; };
inline CursorVec operator+(CursorVec a, CursorVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVec operator-(CursorVec a, CursorVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVec operator*(CursorVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVec a, CursorVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVec cross(CursorVec a, CursorVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVec a) { return std::sqrt(dot(a, a)); }
inline CursorVec normalize(CursorVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : CursorVec{0, 0, 0}; }
inline CursorVec lerp(CursorVec a, CursorVec b, float t) { return a + (b - a) * t; }

// PixelVec: 3-component vector helpers.
struct PixelVec { float x, y, z; };
inline PixelVec operator+(PixelVec a, PixelVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVec operator-(PixelVec a, PixelVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVec operator*(PixelVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVec a, PixelVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVec cross(PixelVec a, PixelVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVec a) { return std::sqrt(dot(a, a)); }
inline PixelVec normalize(PixelVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : PixelVec{0, 0, 0}; }
inline PixelVec lerp(PixelVec a, PixelVec b, float t) { return a + (b - a) * t; }

// ChunkVecShared: 3-component vector helpers.
struct ChunkVecShared { float x, y, z; };
inline ChunkVecShared operator+(ChunkVecShared a, ChunkVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChunkVecShared operator-(ChunkVecShared a, ChunkVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChunkVecShared operator*(ChunkVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChunkVecShared a, ChunkVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChunkVecShared cross(ChunkVecShared a, ChunkVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChunkVecShared a) { return std::sqrt(dot(a, a)); }
inline ChunkVecShared normalize(ChunkVecShared a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ChunkVecShared{0, 0, 0}; }
inline ChunkVecShared lerp(ChunkVecShared a, ChunkVecShared b, float t) { return a + (b - a) * t; }

// NodeGrid: uniform spatial hash, cell size 16, collects overlapping AABB pairs.
struct AabbNodeGrid { float min[3]; float max[3]; uint32_t id; };
class NodeGrid {
public:
    explicit NodeGrid(float cell = 16.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbNodeGrid* b) {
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
    struct Item { uint64_t k; const AabbNodeGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbNodeGrid& a, const AabbNodeGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// BoneVec: 3-component vector helpers.
struct BoneVec { float x, y, z; };
inline BoneVec operator+(BoneVec a, BoneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVec operator-(BoneVec a, BoneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVec operator*(BoneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVec a, BoneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVec cross(BoneVec a, BoneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVec a) { return std::sqrt(dot(a, a)); }
inline BoneVec normalize(BoneVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BoneVec{0, 0, 0}; }
inline BoneVec lerp(BoneVec a, BoneVec b, float t) { return a + (b - a) * t; }

// HandleVec: 3-component vector helpers.
struct HandleVec { float x, y, z; };
inline HandleVec operator+(HandleVec a, HandleVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVec operator-(HandleVec a, HandleVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVec operator*(HandleVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVec a, HandleVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVec cross(HandleVec a, HandleVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVec a) { return std::sqrt(dot(a, a)); }
inline HandleVec normalize(HandleVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : HandleVec{0, 0, 0}; }
inline HandleVec lerp(HandleVec a, HandleVec b, float t) { return a + (b - a) * t; }

} // namespace ath::physics
