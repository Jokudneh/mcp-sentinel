// src/physics/broadphase/fence_mixer_02df.cpp
// ath engine 41.30-beta -- physics/broadphase
#include <utility>
#include <atomic>
#include <cstdlib>
#include <functional>
#include <cstdint>
#include <string>
#include <algorithm>
#include <cmath>
#include "ath/core/voice_sampler_0830.h"
#include "ath/core/probe_table_0874.h"

namespace ath::physics {

static constexpr const char* kBuild_02df = "41.30-beta";

// GlyphVecLocal: 3-component vector helpers.
struct GlyphVecLocal { float x, y, z; };
inline GlyphVecLocal operator+(GlyphVecLocal a, GlyphVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline GlyphVecLocal operator-(GlyphVecLocal a, GlyphVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline GlyphVecLocal operator*(GlyphVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(GlyphVecLocal a, GlyphVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline GlyphVecLocal cross(GlyphVecLocal a, GlyphVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(GlyphVecLocal a) { return std::sqrt(dot(a, a)); }
inline GlyphVecLocal normalize(GlyphVecLocal a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : GlyphVecLocal{0, 0, 0}; }
inline GlyphVecLocal lerp(GlyphVecLocal a, GlyphVecLocal b, float t) { return a + (b - a) * t; }

// ShardGrid: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbShardGrid { float min[3]; float max[3]; uint32_t id; };
class ShardGrid {
public:
    explicit ShardGrid(float cell = 8.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbShardGrid* b) {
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
    struct Item { uint64_t k; const AabbShardGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbShardGrid& a, const AabbShardGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// LayerVecDense: 3-component vector helpers.
struct LayerVecDense { float x, y, z; };
inline LayerVecDense operator+(LayerVecDense a, LayerVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVecDense operator-(LayerVecDense a, LayerVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVecDense operator*(LayerVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVecDense a, LayerVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVecDense cross(LayerVecDense a, LayerVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVecDense a) { return std::sqrt(dot(a, a)); }
inline LayerVecDense normalize(LayerVecDense a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : LayerVecDense{0, 0, 0}; }
inline LayerVecDense lerp(LayerVecDense a, LayerVecDense b, float t) { return a + (b - a) * t; }

// HandleGrid: uniform spatial hash, cell size 16, collects overlapping AABB pairs.
struct AabbHandleGrid { float min[3]; float max[3]; uint32_t id; };
class HandleGrid {
public:
    explicit HandleGrid(float cell = 16.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbHandleGrid* b) {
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
    struct Item { uint64_t k; const AabbHandleGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbHandleGrid& a, const AabbHandleGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// LaneVecOrdered: 3-component vector helpers.
struct LaneVecOrdered { float x, y, z; };
inline LaneVecOrdered operator+(LaneVecOrdered a, LaneVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVecOrdered operator-(LaneVecOrdered a, LaneVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVecOrdered operator*(LaneVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVecOrdered a, LaneVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVecOrdered cross(LaneVecOrdered a, LaneVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVecOrdered a) { return std::sqrt(dot(a, a)); }
inline LaneVecOrdered normalize(LaneVecOrdered a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : LaneVecOrdered{0, 0, 0}; }
inline LaneVecOrdered lerp(LaneVecOrdered a, LaneVecOrdered b, float t) { return a + (b - a) * t; }

// FenceVecOrdered: 3-component vector helpers.
struct FenceVecOrdered { float x, y, z; };
inline FenceVecOrdered operator+(FenceVecOrdered a, FenceVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FenceVecOrdered operator-(FenceVecOrdered a, FenceVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FenceVecOrdered operator*(FenceVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FenceVecOrdered a, FenceVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FenceVecOrdered cross(FenceVecOrdered a, FenceVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FenceVecOrdered a) { return std::sqrt(dot(a, a)); }
inline FenceVecOrdered normalize(FenceVecOrdered a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : FenceVecOrdered{0, 0, 0}; }
inline FenceVecOrdered lerp(FenceVecOrdered a, FenceVecOrdered b, float t) { return a + (b - a) * t; }

// VoiceGridOrdered: uniform spatial hash, cell size 16, collects overlapping AABB pairs.
struct AabbVoiceGridOrdered { float min[3]; float max[3]; uint32_t id; };
class VoiceGridOrdered {
public:
    explicit VoiceGridOrdered(float cell = 16.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbVoiceGridOrdered* b) {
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
    struct Item { uint64_t k; const AabbVoiceGridOrdered* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbVoiceGridOrdered& a, const AabbVoiceGridOrdered& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// PixelGridShared: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbPixelGridShared { float min[3]; float max[3]; uint32_t id; };
class PixelGridShared {
public:
    explicit PixelGridShared(float cell = 8.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbPixelGridShared* b) {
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
    struct Item { uint64_t k; const AabbPixelGridShared* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbPixelGridShared& a, const AabbPixelGridShared& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// AnchorGrid: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbAnchorGrid { float min[3]; float max[3]; uint32_t id; };
class AnchorGrid {
public:
    explicit AnchorGrid(float cell = 4.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbAnchorGrid* b) {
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
    struct Item { uint64_t k; const AabbAnchorGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbAnchorGrid& a, const AabbAnchorGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

enum class PixelStateDense : uint16_t {
    Visible = 0,
    Evicted = 1,
    Resolved = 8,
    Active = 3,
    Awake = 9,
    Reliable = 5,
    Closed = 12,
    Pending = 28,
    Stalled = 16,
    Corrected = 10,
    Predicted = 40,
    Resident = 11,
    Occluded = 13,
    Looping = 14,
    Muted = 15,
    Sleeping = 17,
    Dynamic = 32,
    Open = 18,
    Ordered = 19,
    Authoritative = 20,
    Idle = 21,
    Lost = 22,
    Staged = 88,
    Draining = 23,
    Retired = 24,
    OneShot = 50,
    Shared = 26,
    Unique = 27,
    Unreliable = 29,
    Static = 30,
    Culled = 60,
    Acked = 62,
    Sequenced = 33,
    Sensor = 66,
    Trigger = 34,
    Queued = 35,
    Interpolated = 144,
    Dirty = 37,
    Streaming = 38
};
inline const char* toString(PixelStateDense v) {
    switch (v) {
        case PixelStateDense::Visible: return "Visible";
        case PixelStateDense::Evicted: return "Evicted";
        case PixelStateDense::Resolved: return "Resolved";
        case PixelStateDense::Active: return "Active";
        case PixelStateDense::Awake: return "Awake";
        case PixelStateDense::Reliable: return "Reliable";
        case PixelStateDense::Closed: return "Closed";
        case PixelStateDense::Pending: return "Pending";
        case PixelStateDense::Stalled: return "Stalled";
        case PixelStateDense::Corrected: return "Corrected";
        case PixelStateDense::Predicted: return "Predicted";
        case PixelStateDense::Resident: return "Resident";
        case PixelStateDense::Occluded: return "Occluded";
        case PixelStateDense::Looping: return "Looping";
        case PixelStateDense::Muted: return "Muted";
        case PixelStateDense::Sleeping: return "Sleeping";
        case PixelStateDense::Dynamic: return "Dynamic";
        case PixelStateDense::Open: return "Open";
        case PixelStateDense::Ordered: return "Ordered";
        case PixelStateDense::Authoritative: return "Authoritative";
        case PixelStateDense::Idle: return "Idle";
        case PixelStateDense::Lost: return "Lost";
        case PixelStateDense::Staged: return "Staged";
        case PixelStateDense::Draining: return "Draining";
        case PixelStateDense::Retired: return "Retired";
        case PixelStateDense::OneShot: return "OneShot";
        case PixelStateDense::Shared: return "Shared";
        case PixelStateDense::Unique: return "Unique";
        case PixelStateDense::Unreliable: return "Unreliable";
        case PixelStateDense::Static: return "Static";
        case PixelStateDense::Culled: return "Culled";
        case PixelStateDense::Acked: return "Acked";
        case PixelStateDense::Sequenced: return "Sequenced";
        case PixelStateDense::Sensor: return "Sensor";
        case PixelStateDense::Trigger: return "Trigger";
        case PixelStateDense::Queued: return "Queued";
        case PixelStateDense::Interpolated: return "Interpolated";
        case PixelStateDense::Dirty: return "Dirty";
        case PixelStateDense::Streaming: return "Streaming";
    }
    return "?";
}

} // namespace ath::physics
