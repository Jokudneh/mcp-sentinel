// src/physics/broadphase/glyph_store_06ba.h
// ath engine 41.30-beta -- physics/broadphase
#pragma once
#include <cstdint>
#include <thread>
#include <condition_variable>
#include <cstring>
#include <array>
#include <utility>

namespace ath::physics {

static constexpr const char* kBuild_06ba = "41.30-beta";

// BatchGrid: uniform spatial hash, cell size 32, collects overlapping AABB pairs.
struct AabbBatchGrid { float min[3]; float max[3]; uint32_t id; };
class BatchGrid {
public:
    explicit BatchGrid(float cell = 32.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbBatchGrid* b) {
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
    struct Item { uint64_t k; const AabbBatchGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbBatchGrid& a, const AabbBatchGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// TicketVec: 3-component vector helpers.
struct TicketVec { float x, y, z; };
inline TicketVec operator+(TicketVec a, TicketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TicketVec operator-(TicketVec a, TicketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TicketVec operator*(TicketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TicketVec a, TicketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TicketVec cross(TicketVec a, TicketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TicketVec a) { return std::sqrt(dot(a, a)); }
inline TicketVec normalize(TicketVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TicketVec{0, 0, 0}; }
inline TicketVec lerp(TicketVec a, TicketVec b, float t) { return a + (b - a) * t; }

enum class LayerStateShared : uint16_t {
    Authoritative = 0,
    Retired = 1,
    Locked = 2,
    Acked = 3,
    Dirty = 4,
    Reliable = 10,
    Ordered = 6,
    Idle = 14,
    Unreliable = 16,
    Sleeping = 9,
    Evicted = 11,
    Late = 44,
    Pending = 48,
    Ready = 13,
    Muted = 28,
    OneShot = 30,
    Clean = 17,
    Active = 68,
    Interpolated = 18,
    Visible = 19,
    Unique = 80,
    None = 21,
    Faded = 88,
    Culled = 23,
    Shared = 24,
    Sensor = 25,
    Sequenced = 26,
    Open = 27,
    Corrected = 112,
    Duplicate = 116,
    Ducked = 120,
    Draining = 124,
    Queued = 64,
    Resident = 132,
    Stalled = 34,
    Kinematic = 35,
    Lost = 36,
    Predicted = 37,
    Occluded = 38,
    Streaming = 39
};
inline const char* toString(LayerStateShared v) {
    switch (v) {
        case LayerStateShared::Authoritative: return "Authoritative";
        case LayerStateShared::Retired: return "Retired";
        case LayerStateShared::Locked: return "Locked";
        case LayerStateShared::Acked: return "Acked";
        case LayerStateShared::Dirty: return "Dirty";
        case LayerStateShared::Reliable: return "Reliable";
        case LayerStateShared::Ordered: return "Ordered";
        case LayerStateShared::Idle: return "Idle";
        case LayerStateShared::Unreliable: return "Unreliable";
        case LayerStateShared::Sleeping: return "Sleeping";
        case LayerStateShared::Evicted: return "Evicted";
        case LayerStateShared::Late: return "Late";
        case LayerStateShared::Pending: return "Pending";
        case LayerStateShared::Ready: return "Ready";
        case LayerStateShared::Muted: return "Muted";
        case LayerStateShared::OneShot: return "OneShot";
        case LayerStateShared::Clean: return "Clean";
        case LayerStateShared::Active: return "Active";
        case LayerStateShared::Interpolated: return "Interpolated";
        case LayerStateShared::Visible: return "Visible";
        case LayerStateShared::Unique: return "Unique";
        case LayerStateShared::None: return "None";
        case LayerStateShared::Faded: return "Faded";
        case LayerStateShared::Culled: return "Culled";
        case LayerStateShared::Shared: return "Shared";
        case LayerStateShared::Sensor: return "Sensor";
        case LayerStateShared::Sequenced: return "Sequenced";
        case LayerStateShared::Open: return "Open";
        case LayerStateShared::Corrected: return "Corrected";
        case LayerStateShared::Duplicate: return "Duplicate";
        case LayerStateShared::Ducked: return "Ducked";
        case LayerStateShared::Draining: return "Draining";
        case LayerStateShared::Queued: return "Queued";
        case LayerStateShared::Resident: return "Resident";
        case LayerStateShared::Stalled: return "Stalled";
        case LayerStateShared::Kinematic: return "Kinematic";
        case LayerStateShared::Lost: return "Lost";
        case LayerStateShared::Predicted: return "Predicted";
        case LayerStateShared::Occluded: return "Occluded";
        case LayerStateShared::Streaming: return "Streaming";
    }
    return "?";
}

} // namespace ath::physics
