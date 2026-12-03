// src/physics/broadphase/layer_allocator_047e.cpp
// ath engine 41.30-beta -- physics/broadphase
#include <mutex>
#include <cstdlib>
#include <memory>
#include <condition_variable>
#include <algorithm>
#include <cstddef>
#include <atomic>
#include <string>

namespace ath::physics {

static constexpr const char* kBuild_047e = "41.30-beta";

enum class SocketMode : uint16_t {
    Ready = 0,
    Stalled = 1,
    Locked = 2,
    Resident = 6,
    Predicted = 4,
    Authoritative = 5,
    Shared = 24,
    Resolved = 7,
    Sensor = 32,
    Kinematic = 36,
    Static = 40,
    OneShot = 11,
    Pending = 48,
    Lost = 52,
    Awake = 28,
    Ordered = 15,
    Occluded = 33,
    Staged = 68,
    Evicted = 72,
    Faded = 19,
    Corrected = 41,
    None = 21,
    Dynamic = 22,
    Clean = 23,
    Ducked = 49
};
inline const char* toString(SocketMode v) {
    switch (v) {
        case SocketMode::Ready: return "Ready";
        case SocketMode::Stalled: return "Stalled";
        case SocketMode::Locked: return "Locked";
        case SocketMode::Resident: return "Resident";
        case SocketMode::Predicted: return "Predicted";
        case SocketMode::Authoritative: return "Authoritative";
        case SocketMode::Shared: return "Shared";
        case SocketMode::Resolved: return "Resolved";
        case SocketMode::Sensor: return "Sensor";
        case SocketMode::Kinematic: return "Kinematic";
        case SocketMode::Static: return "Static";
        case SocketMode::OneShot: return "OneShot";
        case SocketMode::Pending: return "Pending";
        case SocketMode::Lost: return "Lost";
        case SocketMode::Awake: return "Awake";
        case SocketMode::Ordered: return "Ordered";
        case SocketMode::Occluded: return "Occluded";
        case SocketMode::Staged: return "Staged";
        case SocketMode::Evicted: return "Evicted";
        case SocketMode::Faded: return "Faded";
        case SocketMode::Corrected: return "Corrected";
        case SocketMode::None: return "None";
        case SocketMode::Dynamic: return "Dynamic";
        case SocketMode::Clean: return "Clean";
        case SocketMode::Ducked: return "Ducked";
    }
    return "?";
}

// BoneGrid: uniform spatial hash, cell size 32, collects overlapping AABB pairs.
struct AabbBoneGrid { float min[3]; float max[3]; uint32_t id; };
class BoneGrid {
public:
    explicit BoneGrid(float cell = 32.0f) : inv_(1.0f / cell) {}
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

// LaneVecPacked: 3-component vector helpers.
struct LaneVecPacked { float x, y, z; };
inline LaneVecPacked operator+(LaneVecPacked a, LaneVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVecPacked operator-(LaneVecPacked a, LaneVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVecPacked operator*(LaneVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVecPacked a, LaneVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVecPacked cross(LaneVecPacked a, LaneVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVecPacked a) { return std::sqrt(dot(a, a)); }
inline LaneVecPacked normalize(LaneVecPacked a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : LaneVecPacked{0, 0, 0}; }
inline LaneVecPacked lerp(LaneVecPacked a, LaneVecPacked b, float t) { return a + (b - a) * t; }

// LayerGrid: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbLayerGrid { float min[3]; float max[3]; uint32_t id; };
class LayerGrid {
public:
    explicit LayerGrid(float cell = 4.0f) : inv_(1.0f / cell) {}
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

} // namespace ath::physics
