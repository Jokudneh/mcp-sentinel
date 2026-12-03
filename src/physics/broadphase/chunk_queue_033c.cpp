// src/physics/broadphase/chunk_queue_033c.cpp
// ath engine 41.30-beta -- physics/broadphase
#include <utility>
#include <functional>
#include <thread>
#include <algorithm>
#include <new>
#include <cstdint>
#include <cstddef>
#include <cmath>
#include "ath/core/pixel_reader_0225.h"
#include "ath/core/cell_list_022d.h"

namespace ath::physics {

static constexpr const char* kBuild_033c = "41.30-beta";

enum class CursorState : uint16_t {
    Ordered = 0,
    Trigger = 4,
    Awake = 2,
    Dynamic = 3,
    Resident = 16,
    Occluded = 20,
    Evicted = 12,
    Retired = 7,
    Culled = 8,
    Predicted = 9,
    Sequenced = 21,
    Shared = 11,
    Lost = 48,
    Sleeping = 26
};
inline const char* toString(CursorState v) {
    switch (v) {
        case CursorState::Ordered: return "Ordered";
        case CursorState::Trigger: return "Trigger";
        case CursorState::Awake: return "Awake";
        case CursorState::Dynamic: return "Dynamic";
        case CursorState::Resident: return "Resident";
        case CursorState::Occluded: return "Occluded";
        case CursorState::Evicted: return "Evicted";
        case CursorState::Retired: return "Retired";
        case CursorState::Culled: return "Culled";
        case CursorState::Predicted: return "Predicted";
        case CursorState::Sequenced: return "Sequenced";
        case CursorState::Shared: return "Shared";
        case CursorState::Lost: return "Lost";
        case CursorState::Sleeping: return "Sleeping";
    }
    return "?";
}

// ChannelVecOrdered: 3-component vector helpers.
struct ChannelVecOrdered { float x, y, z; };
inline ChannelVecOrdered operator+(ChannelVecOrdered a, ChannelVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVecOrdered operator-(ChannelVecOrdered a, ChannelVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVecOrdered operator*(ChannelVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVecOrdered a, ChannelVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVecOrdered cross(ChannelVecOrdered a, ChannelVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVecOrdered a) { return std::sqrt(dot(a, a)); }
inline ChannelVecOrdered normalize(ChannelVecOrdered a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ChannelVecOrdered{0, 0, 0}; }
inline ChannelVecOrdered lerp(ChannelVecOrdered a, ChannelVecOrdered b, float t) { return a + (b - a) * t; }

// PacketGrid: uniform spatial hash, cell size 16, collects overlapping AABB pairs.
struct AabbPacketGrid { float min[3]; float max[3]; uint32_t id; };
class PacketGrid {
public:
    explicit PacketGrid(float cell = 16.0f) : inv_(1.0f / cell) {}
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

} // namespace ath::physics
