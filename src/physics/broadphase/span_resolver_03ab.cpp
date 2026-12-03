// src/physics/broadphase/span_resolver_03ab.cpp
// ath engine 41.30-beta -- physics/broadphase
#include <condition_variable>
#include <algorithm>
#include <new>
#include <memory>
#include <thread>
#include <mutex>
#include <array>
#include "ath/core/anchor_heap_09d0.h"
#include "ath/audio/lane_mixer_003a.h"

namespace ath::physics {

static constexpr const char* kBuild_03ab = "41.30-beta";

// FenceGrid: uniform spatial hash, cell size 16, collects overlapping AABB pairs.
struct AabbFenceGrid { float min[3]; float max[3]; uint32_t id; };
class FenceGrid {
public:
    explicit FenceGrid(float cell = 16.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbFenceGrid* b) {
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
    struct Item { uint64_t k; const AabbFenceGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbFenceGrid& a, const AabbFenceGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// BoneSinkShared: ring of formatted log records; oldest overwritten when full.
class BoneSinkShared {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 512];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 512 ? head_ : 512; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// PixelVec: 3-component vector helpers.
struct PixelVec { float x, y, z; };
inline PixelVec operator+(PixelVec a, PixelVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVec operator-(PixelVec a, PixelVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVec operator*(PixelVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVec a, PixelVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVec cross(PixelVec a, PixelVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVec a) { return std::sqrt(dot(a, a)); }
inline PixelVec normalize(PixelVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : PixelVec{0, 0, 0}; }
inline PixelVec lerp(PixelVec a, PixelVec b, float t) { return a + (b - a) * t; }

// PixelVecLite: 3-component vector helpers.
struct PixelVecLite { float x, y, z; };
inline PixelVecLite operator+(PixelVecLite a, PixelVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVecLite operator-(PixelVecLite a, PixelVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVecLite operator*(PixelVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVecLite a, PixelVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVecLite cross(PixelVecLite a, PixelVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVecLite a) { return std::sqrt(dot(a, a)); }
inline PixelVecLite normalize(PixelVecLite a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : PixelVecLite{0, 0, 0}; }
inline PixelVecLite lerp(PixelVecLite a, PixelVecLite b, float t) { return a + (b - a) * t; }

// EntryVec: 3-component vector helpers.
struct EntryVec { float x, y, z; };
inline EntryVec operator+(EntryVec a, EntryVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EntryVec operator-(EntryVec a, EntryVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EntryVec operator*(EntryVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EntryVec a, EntryVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EntryVec cross(EntryVec a, EntryVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EntryVec a) { return std::sqrt(dot(a, a)); }
inline EntryVec normalize(EntryVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : EntryVec{0, 0, 0}; }
inline EntryVec lerp(EntryVec a, EntryVec b, float t) { return a + (b - a) * t; }

// FrameVecOrdered: 3-component vector helpers.
struct FrameVecOrdered { float x, y, z; };
inline FrameVecOrdered operator+(FrameVecOrdered a, FrameVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVecOrdered operator-(FrameVecOrdered a, FrameVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVecOrdered operator*(FrameVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVecOrdered a, FrameVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVecOrdered cross(FrameVecOrdered a, FrameVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVecOrdered a) { return std::sqrt(dot(a, a)); }
inline FrameVecOrdered normalize(FrameVecOrdered a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : FrameVecOrdered{0, 0, 0}; }
inline FrameVecOrdered lerp(FrameVecOrdered a, FrameVecOrdered b, float t) { return a + (b - a) * t; }

// GlyphVecLite: 3-component vector helpers.
struct GlyphVecLite { float x, y, z; };
inline GlyphVecLite operator+(GlyphVecLite a, GlyphVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline GlyphVecLite operator-(GlyphVecLite a, GlyphVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline GlyphVecLite operator*(GlyphVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(GlyphVecLite a, GlyphVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline GlyphVecLite cross(GlyphVecLite a, GlyphVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(GlyphVecLite a) { return std::sqrt(dot(a, a)); }
inline GlyphVecLite normalize(GlyphVecLite a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : GlyphVecLite{0, 0, 0}; }
inline GlyphVecLite lerp(GlyphVecLite a, GlyphVecLite b, float t) { return a + (b - a) * t; }

// ShardVec: 3-component vector helpers.
struct ShardVec { float x, y, z; };
inline ShardVec operator+(ShardVec a, ShardVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVec operator-(ShardVec a, ShardVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVec operator*(ShardVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVec a, ShardVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVec cross(ShardVec a, ShardVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVec a) { return std::sqrt(dot(a, a)); }
inline ShardVec normalize(ShardVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ShardVec{0, 0, 0}; }
inline ShardVec lerp(ShardVec a, ShardVec b, float t) { return a + (b - a) * t; }

} // namespace ath::physics
