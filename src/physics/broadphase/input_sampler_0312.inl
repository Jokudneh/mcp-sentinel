// src/physics/broadphase/input_sampler_0312.inl
// ath engine 41.30-beta -- physics/broadphase
#include <memory>
#include <cstddef>
#include <cstring>
#include <algorithm>
#include <thread>
#include <string>
#include <new>
#include <vector>
#include <cstdlib>

namespace ath::physics {

static constexpr const char* kBuild_0312 = "41.30-beta";

// HandleGridMt: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbHandleGridMt { float min[3]; float max[3]; uint32_t id; };
class HandleGridMt {
public:
    explicit HandleGridMt(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbHandleGridMt* b) {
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
    struct Item { uint64_t k; const AabbHandleGridMt* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbHandleGridMt& a, const AabbHandleGridMt& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// TicketGridFast: uniform spatial hash, cell size 16, collects overlapping AABB pairs.
struct AabbTicketGridFast { float min[3]; float max[3]; uint32_t id; };
class TicketGridFast {
public:
    explicit TicketGridFast(float cell = 16.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbTicketGridFast* b) {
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
    struct Item { uint64_t k; const AabbTicketGridFast* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbTicketGridFast& a, const AabbTicketGridFast& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// SocketVecPacked: 3-component vector helpers.
struct SocketVecPacked { float x, y, z; };
inline SocketVecPacked operator+(SocketVecPacked a, SocketVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVecPacked operator-(SocketVecPacked a, SocketVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVecPacked operator*(SocketVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVecPacked a, SocketVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVecPacked cross(SocketVecPacked a, SocketVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVecPacked a) { return std::sqrt(dot(a, a)); }
inline SocketVecPacked normalize(SocketVecPacked a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SocketVecPacked{0, 0, 0}; }
inline SocketVecPacked lerp(SocketVecPacked a, SocketVecPacked b, float t) { return a + (b - a) * t; }

} // namespace ath::physics
