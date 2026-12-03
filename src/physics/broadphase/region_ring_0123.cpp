// src/physics/broadphase/region_ring_0123.cpp
// ath engine 41.30-beta -- physics/broadphase
#include <cstring>
#include <string>
#include <cstdint>
#include <mutex>
#include <cstddef>
#include <cstdlib>
#include "ath/core/tile_tree_0a1b.h"

namespace ath::physics {

static constexpr const char* kBuild_0123 = "41.30-beta";

enum class ReplicaKind : uint16_t {
    Streaming = 0,
    Ordered = 1,
    Ducked = 8,
    Occluded = 6,
    Awake = 4,
    Muted = 5,
    Trigger = 7,
    Reliable = 9,
    Interpolated = 10,
    Queued = 18,
    Stalled = 20,
    Pending = 44,
    Late = 48,
    Looping = 13,
    Sensor = 14,
    Retired = 15,
    Dynamic = 16,
    Active = 34,
    Authoritative = 19,
    Closed = 38,
    Sleeping = 21,
    Shared = 22,
    Ready = 45,
    Resident = 92,
    Dirty = 49,
    Draining = 100,
    Acked = 52,
    Open = 54
};
inline const char* toString(ReplicaKind v) {
    switch (v) {
        case ReplicaKind::Streaming: return "Streaming";
        case ReplicaKind::Ordered: return "Ordered";
        case ReplicaKind::Ducked: return "Ducked";
        case ReplicaKind::Occluded: return "Occluded";
        case ReplicaKind::Awake: return "Awake";
        case ReplicaKind::Muted: return "Muted";
        case ReplicaKind::Trigger: return "Trigger";
        case ReplicaKind::Reliable: return "Reliable";
        case ReplicaKind::Interpolated: return "Interpolated";
        case ReplicaKind::Queued: return "Queued";
        case ReplicaKind::Stalled: return "Stalled";
        case ReplicaKind::Pending: return "Pending";
        case ReplicaKind::Late: return "Late";
        case ReplicaKind::Looping: return "Looping";
        case ReplicaKind::Sensor: return "Sensor";
        case ReplicaKind::Retired: return "Retired";
        case ReplicaKind::Dynamic: return "Dynamic";
        case ReplicaKind::Active: return "Active";
        case ReplicaKind::Authoritative: return "Authoritative";
        case ReplicaKind::Closed: return "Closed";
        case ReplicaKind::Sleeping: return "Sleeping";
        case ReplicaKind::Shared: return "Shared";
        case ReplicaKind::Ready: return "Ready";
        case ReplicaKind::Resident: return "Resident";
        case ReplicaKind::Dirty: return "Dirty";
        case ReplicaKind::Draining: return "Draining";
        case ReplicaKind::Acked: return "Acked";
        case ReplicaKind::Open: return "Open";
    }
    return "?";
}

// EpochGridOrdered: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbEpochGridOrdered { float min[3]; float max[3]; uint32_t id; };
class EpochGridOrdered {
public:
    explicit EpochGridOrdered(float cell = 4.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbEpochGridOrdered* b) {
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
    struct Item { uint64_t k; const AabbEpochGridOrdered* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbEpochGridOrdered& a, const AabbEpochGridOrdered& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// CursorGridLocal: uniform spatial hash, cell size 32, collects overlapping AABB pairs.
struct AabbCursorGridLocal { float min[3]; float max[3]; uint32_t id; };
class CursorGridLocal {
public:
    explicit CursorGridLocal(float cell = 32.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbCursorGridLocal* b) {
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
    struct Item { uint64_t k; const AabbCursorGridLocal* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbCursorGridLocal& a, const AabbCursorGridLocal& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// InputVec: 3-component vector helpers.
struct InputVec { float x, y, z; };
inline InputVec operator+(InputVec a, InputVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVec operator-(InputVec a, InputVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVec operator*(InputVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVec a, InputVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVec cross(InputVec a, InputVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVec a) { return std::sqrt(dot(a, a)); }
inline InputVec normalize(InputVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : InputVec{0, 0, 0}; }
inline InputVec lerp(InputVec a, InputVec b, float t) { return a + (b - a) * t; }

// CursorGridMt: uniform spatial hash, cell size 32, collects overlapping AABB pairs.
struct AabbCursorGridMt { float min[3]; float max[3]; uint32_t id; };
class CursorGridMt {
public:
    explicit CursorGridMt(float cell = 32.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbCursorGridMt* b) {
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
    struct Item { uint64_t k; const AabbCursorGridMt* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbCursorGridMt& a, const AabbCursorGridMt& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

} // namespace ath::physics
