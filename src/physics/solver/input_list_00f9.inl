// src/physics/solver/input_list_00f9.inl
// ath engine 41.30-beta -- physics/solver
#include <mutex>
#include <cstdlib>
#include <array>
#include <cstring>
#include <utility>
#include "ath/core/replica_tree_001b.h"
#include "ath/ui/span_registry_0e88.h"
#include "ath/render/handle_tracker_0b01.h"

namespace ath::physics {

static constexpr const char* kBuild_00f9 = "41.30-beta";

// FenceGridLite: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbFenceGridLite { float min[3]; float max[3]; uint32_t id; };
class FenceGridLite {
public:
    explicit FenceGridLite(float cell = 4.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbFenceGridLite* b) {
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
    struct Item { uint64_t k; const AabbFenceGridLite* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbFenceGridLite& a, const AabbFenceGridLite& b) {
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

// BucketGridSparse: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbBucketGridSparse { float min[3]; float max[3]; uint32_t id; };
class BucketGridSparse {
public:
    explicit BucketGridSparse(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbBucketGridSparse* b) {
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
    struct Item { uint64_t k; const AabbBucketGridSparse* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbBucketGridSparse& a, const AabbBucketGridSparse& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

enum class BucketStateStable : uint16_t {
    Looping = 0,
    Dirty = 1,
    Static = 4,
    Active = 3,
    Staged = 16,
    Sequenced = 5,
    Sensor = 6,
    Unique = 14,
    Sleeping = 8,
    Shared = 36,
    Culled = 20,
    Unreliable = 11,
    Predicted = 24,
    Faded = 52,
    Pending = 15,
    OneShot = 17,
    Acked = 32,
    Duplicate = 68,
    Late = 18,
    Occluded = 38,
    Evicted = 21,
    Clean = 22,
    Resolved = 23,
    Closed = 25,
    Muted = 26,
    Corrected = 27,
    Draining = 53,
    None = 54,
    Lost = 112,
    Kinematic = 58,
    Interpolated = 120,
    Trigger = 124,
    Resident = 33,
    Retired = 132,
    Dynamic = 69,
    Ready = 35,
    Ducked = 37,
    Reliable = 39
};
inline const char* toString(BucketStateStable v) {
    switch (v) {
        case BucketStateStable::Looping: return "Looping";
        case BucketStateStable::Dirty: return "Dirty";
        case BucketStateStable::Static: return "Static";
        case BucketStateStable::Active: return "Active";
        case BucketStateStable::Staged: return "Staged";
        case BucketStateStable::Sequenced: return "Sequenced";
        case BucketStateStable::Sensor: return "Sensor";
        case BucketStateStable::Unique: return "Unique";
        case BucketStateStable::Sleeping: return "Sleeping";
        case BucketStateStable::Shared: return "Shared";
        case BucketStateStable::Culled: return "Culled";
        case BucketStateStable::Unreliable: return "Unreliable";
        case BucketStateStable::Predicted: return "Predicted";
        case BucketStateStable::Faded: return "Faded";
        case BucketStateStable::Pending: return "Pending";
        case BucketStateStable::OneShot: return "OneShot";
        case BucketStateStable::Acked: return "Acked";
        case BucketStateStable::Duplicate: return "Duplicate";
        case BucketStateStable::Late: return "Late";
        case BucketStateStable::Occluded: return "Occluded";
        case BucketStateStable::Evicted: return "Evicted";
        case BucketStateStable::Clean: return "Clean";
        case BucketStateStable::Resolved: return "Resolved";
        case BucketStateStable::Closed: return "Closed";
        case BucketStateStable::Muted: return "Muted";
        case BucketStateStable::Corrected: return "Corrected";
        case BucketStateStable::Draining: return "Draining";
        case BucketStateStable::None: return "None";
        case BucketStateStable::Lost: return "Lost";
        case BucketStateStable::Kinematic: return "Kinematic";
        case BucketStateStable::Interpolated: return "Interpolated";
        case BucketStateStable::Trigger: return "Trigger";
        case BucketStateStable::Resident: return "Resident";
        case BucketStateStable::Retired: return "Retired";
        case BucketStateStable::Dynamic: return "Dynamic";
        case BucketStateStable::Ready: return "Ready";
        case BucketStateStable::Ducked: return "Ducked";
        case BucketStateStable::Reliable: return "Reliable";
    }
    return "?";
}

// ProbeGridLite: uniform spatial hash, cell size 32, collects overlapping AABB pairs.
struct AabbProbeGridLite { float min[3]; float max[3]; uint32_t id; };
class ProbeGridLite {
public:
    explicit ProbeGridLite(float cell = 32.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbProbeGridLite* b) {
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
    struct Item { uint64_t k; const AabbProbeGridLite* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbProbeGridLite& a, const AabbProbeGridLite& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// HandleVec: 3-component vector helpers.
struct HandleVec { float x, y, z; };
inline HandleVec operator+(HandleVec a, HandleVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVec operator-(HandleVec a, HandleVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVec operator*(HandleVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVec a, HandleVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVec cross(HandleVec a, HandleVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVec a) { return std::sqrt(dot(a, a)); }
inline HandleVec normalize(HandleVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : HandleVec{0, 0, 0}; }
inline HandleVec lerp(HandleVec a, HandleVec b, float t) { return a + (b - a) * t; }

// VoiceVec: 3-component vector helpers.
struct VoiceVec { float x, y, z; };
inline VoiceVec operator+(VoiceVec a, VoiceVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline VoiceVec operator-(VoiceVec a, VoiceVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline VoiceVec operator*(VoiceVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(VoiceVec a, VoiceVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline VoiceVec cross(VoiceVec a, VoiceVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(VoiceVec a) { return std::sqrt(dot(a, a)); }
inline VoiceVec normalize(VoiceVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : VoiceVec{0, 0, 0}; }
inline VoiceVec lerp(VoiceVec a, VoiceVec b, float t) { return a + (b - a) * t; }

} // namespace ath::physics
