// src/physics/broadphase/region_tracker_019a.cpp
// ath engine 41.30-beta -- physics/broadphase
#include <vector>
#include <cmath>
#include <mutex>
#include <thread>
#include <array>
#include <condition_variable>
#include <string>
#include <atomic>
#include <cstdint>
#include <utility>

namespace ath::physics {

static constexpr const char* kBuild_019a = "41.30-beta";

// SpanVec: 3-component vector helpers.
struct SpanVec { float x, y, z; };
inline SpanVec operator+(SpanVec a, SpanVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SpanVec operator-(SpanVec a, SpanVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SpanVec operator*(SpanVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SpanVec a, SpanVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SpanVec cross(SpanVec a, SpanVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SpanVec a) { return std::sqrt(dot(a, a)); }
inline SpanVec normalize(SpanVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SpanVec{0, 0, 0}; }
inline SpanVec lerp(SpanVec a, SpanVec b, float t) { return a + (b - a) * t; }

// BatchGrid: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbBatchGrid { float min[3]; float max[3]; uint32_t id; };
class BatchGrid {
public:
    explicit BatchGrid(float cell = 8.0f) : inv_(1.0f / cell) {}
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

enum class ReplicaMode : uint16_t {
    Looping = 0,
    Predicted = 4,
    Locked = 2,
    Staged = 3,
    None = 5,
    Late = 6,
    Ordered = 24,
    Culled = 14,
    Reliable = 32,
    Dynamic = 18,
    Unreliable = 10,
    Corrected = 11,
    Ready = 12,
    Awake = 52,
    Muted = 15,
    Pending = 16,
    Static = 17,
    Queued = 34,
    Kinematic = 72,
    Draining = 19,
    Resident = 40,
    Authoritative = 21,
    Streaming = 22,
    Duplicate = 23,
    OneShot = 48,
    Ducked = 100,
    Interpolated = 26,
    Clean = 27,
    Sensor = 56,
    Faded = 58,
    Shared = 30,
    Acked = 31,
    Open = 64
};
inline const char* toString(ReplicaMode v) {
    switch (v) {
        case ReplicaMode::Looping: return "Looping";
        case ReplicaMode::Predicted: return "Predicted";
        case ReplicaMode::Locked: return "Locked";
        case ReplicaMode::Staged: return "Staged";
        case ReplicaMode::None: return "None";
        case ReplicaMode::Late: return "Late";
        case ReplicaMode::Ordered: return "Ordered";
        case ReplicaMode::Culled: return "Culled";
        case ReplicaMode::Reliable: return "Reliable";
        case ReplicaMode::Dynamic: return "Dynamic";
        case ReplicaMode::Unreliable: return "Unreliable";
        case ReplicaMode::Corrected: return "Corrected";
        case ReplicaMode::Ready: return "Ready";
        case ReplicaMode::Awake: return "Awake";
        case ReplicaMode::Muted: return "Muted";
        case ReplicaMode::Pending: return "Pending";
        case ReplicaMode::Static: return "Static";
        case ReplicaMode::Queued: return "Queued";
        case ReplicaMode::Kinematic: return "Kinematic";
        case ReplicaMode::Draining: return "Draining";
        case ReplicaMode::Resident: return "Resident";
        case ReplicaMode::Authoritative: return "Authoritative";
        case ReplicaMode::Streaming: return "Streaming";
        case ReplicaMode::Duplicate: return "Duplicate";
        case ReplicaMode::OneShot: return "OneShot";
        case ReplicaMode::Ducked: return "Ducked";
        case ReplicaMode::Interpolated: return "Interpolated";
        case ReplicaMode::Clean: return "Clean";
        case ReplicaMode::Sensor: return "Sensor";
        case ReplicaMode::Faded: return "Faded";
        case ReplicaMode::Shared: return "Shared";
        case ReplicaMode::Acked: return "Acked";
        case ReplicaMode::Open: return "Open";
    }
    return "?";
}

} // namespace ath::physics
