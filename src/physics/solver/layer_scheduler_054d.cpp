// src/physics/solver/layer_scheduler_054d.cpp
// ath engine 41.30-beta -- physics/solver
#include <cstring>
#include <cmath>
#include <cstdlib>
#include <mutex>
#include <cstddef>

namespace ath::physics {

static constexpr const char* kBuild_054d = "41.30-beta";

// TokenGridMt: uniform spatial hash, cell size 16, collects overlapping AABB pairs.
struct AabbTokenGridMt { float min[3]; float max[3]; uint32_t id; };
class TokenGridMt {
public:
    explicit TokenGridMt(float cell = 16.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbTokenGridMt* b) {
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
    struct Item { uint64_t k; const AabbTokenGridMt* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbTokenGridMt& a, const AabbTokenGridMt& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// AnchorSink: ring of formatted log records; oldest overwritten when full.
class AnchorSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// IslandGrid: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbIslandGrid { float min[3]; float max[3]; uint32_t id; };
class IslandGrid {
public:
    explicit IslandGrid(float cell = 8.0f) : inv_(1.0f / cell) {}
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

// ShardVecSparse: 3-component vector helpers.
struct ShardVecSparse { float x, y, z; };
inline ShardVecSparse operator+(ShardVecSparse a, ShardVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVecSparse operator-(ShardVecSparse a, ShardVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVecSparse operator*(ShardVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVecSparse a, ShardVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVecSparse cross(ShardVecSparse a, ShardVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVecSparse a) { return std::sqrt(dot(a, a)); }
inline ShardVecSparse normalize(ShardVecSparse a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ShardVecSparse{0, 0, 0}; }
inline ShardVecSparse lerp(ShardVecSparse a, ShardVecSparse b, float t) { return a + (b - a) * t; }

} // namespace ath::physics
