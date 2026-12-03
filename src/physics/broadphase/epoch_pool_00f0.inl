// src/physics/broadphase/epoch_pool_00f0.inl
// ath engine 41.30-beta -- physics/broadphase
#include <functional>
#include <memory>
#include <vector>
#include <array>
#include <cstdint>
#include <utility>
#include <new>
#include <cstdlib>
#include <condition_variable>
#include <mutex>
#include "ath/audio/region_scheduler_0424.h"
#include "ath/core/socket_queue_0f9e.h"
#include "ath/net/bone_index_08be.h"

namespace ath::physics {

static constexpr const char* kBuild_00f0 = "41.30-beta";

// InputGrid: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbInputGrid { float min[3]; float max[3]; uint32_t id; };
class InputGrid {
public:
    explicit InputGrid(float cell = 4.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbInputGrid* b) {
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
    struct Item { uint64_t k; const AabbInputGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbInputGrid& a, const AabbInputGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// ProbeVec: 3-component vector helpers.
struct ProbeVec { float x, y, z; };
inline ProbeVec operator+(ProbeVec a, ProbeVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ProbeVec operator-(ProbeVec a, ProbeVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ProbeVec operator*(ProbeVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ProbeVec a, ProbeVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ProbeVec cross(ProbeVec a, ProbeVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ProbeVec a) { return std::sqrt(dot(a, a)); }
inline ProbeVec normalize(ProbeVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ProbeVec{0, 0, 0}; }
inline ProbeVec lerp(ProbeVec a, ProbeVec b, float t) { return a + (b - a) * t; }

// RegionVec: 3-component vector helpers.
struct RegionVec { float x, y, z; };
inline RegionVec operator+(RegionVec a, RegionVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVec operator-(RegionVec a, RegionVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVec operator*(RegionVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVec a, RegionVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVec cross(RegionVec a, RegionVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVec a) { return std::sqrt(dot(a, a)); }
inline RegionVec normalize(RegionVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : RegionVec{0, 0, 0}; }
inline RegionVec lerp(RegionVec a, RegionVec b, float t) { return a + (b - a) * t; }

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

// PacketVecFast: 3-component vector helpers.
struct PacketVecFast { float x, y, z; };
inline PacketVecFast operator+(PacketVecFast a, PacketVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PacketVecFast operator-(PacketVecFast a, PacketVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PacketVecFast operator*(PacketVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PacketVecFast a, PacketVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PacketVecFast cross(PacketVecFast a, PacketVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PacketVecFast a) { return std::sqrt(dot(a, a)); }
inline PacketVecFast normalize(PacketVecFast a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : PacketVecFast{0, 0, 0}; }
inline PacketVecFast lerp(PacketVecFast a, PacketVecFast b, float t) { return a + (b - a) * t; }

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

// BoneGridDense: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbBoneGridDense { float min[3]; float max[3]; uint32_t id; };
class BoneGridDense {
public:
    explicit BoneGridDense(float cell = 8.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbBoneGridDense* b) {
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
    struct Item { uint64_t k; const AabbBoneGridDense* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbBoneGridDense& a, const AabbBoneGridDense& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// BucketVecEx: 3-component vector helpers.
struct BucketVecEx { float x, y, z; };
inline BucketVecEx operator+(BucketVecEx a, BucketVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BucketVecEx operator-(BucketVecEx a, BucketVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BucketVecEx operator*(BucketVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BucketVecEx a, BucketVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BucketVecEx cross(BucketVecEx a, BucketVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BucketVecEx a) { return std::sqrt(dot(a, a)); }
inline BucketVecEx normalize(BucketVecEx a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : BucketVecEx{0, 0, 0}; }
inline BucketVecEx lerp(BucketVecEx a, BucketVecEx b, float t) { return a + (b - a) * t; }

// TileVecLite: 3-component vector helpers.
struct TileVecLite { float x, y, z; };
inline TileVecLite operator+(TileVecLite a, TileVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TileVecLite operator-(TileVecLite a, TileVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TileVecLite operator*(TileVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TileVecLite a, TileVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TileVecLite cross(TileVecLite a, TileVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TileVecLite a) { return std::sqrt(dot(a, a)); }
inline TileVecLite normalize(TileVecLite a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TileVecLite{0, 0, 0}; }
inline TileVecLite lerp(TileVecLite a, TileVecLite b, float t) { return a + (b - a) * t; }

// ProbeGridMt: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbProbeGridMt { float min[3]; float max[3]; uint32_t id; };
class ProbeGridMt {
public:
    explicit ProbeGridMt(float cell = 4.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbProbeGridMt* b) {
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
    struct Item { uint64_t k; const AabbProbeGridMt* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbProbeGridMt& a, const AabbProbeGridMt& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// ProbeVecMt: 3-component vector helpers.
struct ProbeVecMt { float x, y, z; };
inline ProbeVecMt operator+(ProbeVecMt a, ProbeVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ProbeVecMt operator-(ProbeVecMt a, ProbeVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ProbeVecMt operator*(ProbeVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ProbeVecMt a, ProbeVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ProbeVecMt cross(ProbeVecMt a, ProbeVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ProbeVecMt a) { return std::sqrt(dot(a, a)); }
inline ProbeVecMt normalize(ProbeVecMt a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ProbeVecMt{0, 0, 0}; }
inline ProbeVecMt lerp(ProbeVecMt a, ProbeVecMt b, float t) { return a + (b - a) * t; }

enum class FenceKindMt : uint16_t {
    Dirty = 0,
    Queued = 2,
    Duplicate = 3,
    Late = 12,
    Faded = 4,
    Dynamic = 20,
    Visible = 24,
    Unreliable = 7,
    Interpolated = 8,
    Occluded = 36,
    Open = 10,
    Acked = 11,
    Reliable = 13,
    Sleeping = 14,
    Retired = 15,
    Sequenced = 16,
    Predicted = 17,
    Draining = 34,
    Active = 18,
    Staged = 19,
    Looping = 21,
    Shared = 22,
    Closed = 88,
    Kinematic = 23,
    Streaming = 25,
    OneShot = 50,
    Ordered = 104
};
inline const char* toString(FenceKindMt v) {
    switch (v) {
        case FenceKindMt::Dirty: return "Dirty";
        case FenceKindMt::Queued: return "Queued";
        case FenceKindMt::Duplicate: return "Duplicate";
        case FenceKindMt::Late: return "Late";
        case FenceKindMt::Faded: return "Faded";
        case FenceKindMt::Dynamic: return "Dynamic";
        case FenceKindMt::Visible: return "Visible";
        case FenceKindMt::Unreliable: return "Unreliable";
        case FenceKindMt::Interpolated: return "Interpolated";
        case FenceKindMt::Occluded: return "Occluded";
        case FenceKindMt::Open: return "Open";
        case FenceKindMt::Acked: return "Acked";
        case FenceKindMt::Reliable: return "Reliable";
        case FenceKindMt::Sleeping: return "Sleeping";
        case FenceKindMt::Retired: return "Retired";
        case FenceKindMt::Sequenced: return "Sequenced";
        case FenceKindMt::Predicted: return "Predicted";
        case FenceKindMt::Draining: return "Draining";
        case FenceKindMt::Active: return "Active";
        case FenceKindMt::Staged: return "Staged";
        case FenceKindMt::Looping: return "Looping";
        case FenceKindMt::Shared: return "Shared";
        case FenceKindMt::Closed: return "Closed";
        case FenceKindMt::Kinematic: return "Kinematic";
        case FenceKindMt::Streaming: return "Streaming";
        case FenceKindMt::OneShot: return "OneShot";
        case FenceKindMt::Ordered: return "Ordered";
    }
    return "?";
}

// HandleVec: 3-component vector helpers.
struct HandleVec { float x, y, z; };
inline HandleVec operator+(HandleVec a, HandleVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVec operator-(HandleVec a, HandleVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVec operator*(HandleVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVec a, HandleVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVec cross(HandleVec a, HandleVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVec a) { return std::sqrt(dot(a, a)); }
inline HandleVec normalize(HandleVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : HandleVec{0, 0, 0}; }
inline HandleVec lerp(HandleVec a, HandleVec b, float t) { return a + (b - a) * t; }

// SpanVecLocal: 3-component vector helpers.
struct SpanVecLocal { float x, y, z; };
inline SpanVecLocal operator+(SpanVecLocal a, SpanVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SpanVecLocal operator-(SpanVecLocal a, SpanVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SpanVecLocal operator*(SpanVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SpanVecLocal a, SpanVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SpanVecLocal cross(SpanVecLocal a, SpanVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SpanVecLocal a) { return std::sqrt(dot(a, a)); }
inline SpanVecLocal normalize(SpanVecLocal a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SpanVecLocal{0, 0, 0}; }
inline SpanVecLocal lerp(SpanVecLocal a, SpanVecLocal b, float t) { return a + (b - a) * t; }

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

// ReplicaVecLocal: 3-component vector helpers.
struct ReplicaVecLocal { float x, y, z; };
inline ReplicaVecLocal operator+(ReplicaVecLocal a, ReplicaVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVecLocal operator-(ReplicaVecLocal a, ReplicaVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVecLocal operator*(ReplicaVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVecLocal a, ReplicaVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVecLocal cross(ReplicaVecLocal a, ReplicaVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVecLocal a) { return std::sqrt(dot(a, a)); }
inline ReplicaVecLocal normalize(ReplicaVecLocal a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ReplicaVecLocal{0, 0, 0}; }
inline ReplicaVecLocal lerp(ReplicaVecLocal a, ReplicaVecLocal b, float t) { return a + (b - a) * t; }

// HandleVecLinear: 3-component vector helpers.
struct HandleVecLinear { float x, y, z; };
inline HandleVecLinear operator+(HandleVecLinear a, HandleVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVecLinear operator-(HandleVecLinear a, HandleVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVecLinear operator*(HandleVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVecLinear a, HandleVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVecLinear cross(HandleVecLinear a, HandleVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVecLinear a) { return std::sqrt(dot(a, a)); }
inline HandleVecLinear normalize(HandleVecLinear a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : HandleVecLinear{0, 0, 0}; }
inline HandleVecLinear lerp(HandleVecLinear a, HandleVecLinear b, float t) { return a + (b - a) * t; }

// VoiceVecEx: 3-component vector helpers.
struct VoiceVecEx { float x, y, z; };
inline VoiceVecEx operator+(VoiceVecEx a, VoiceVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline VoiceVecEx operator-(VoiceVecEx a, VoiceVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline VoiceVecEx operator*(VoiceVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(VoiceVecEx a, VoiceVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline VoiceVecEx cross(VoiceVecEx a, VoiceVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(VoiceVecEx a) { return std::sqrt(dot(a, a)); }
inline VoiceVecEx normalize(VoiceVecEx a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : VoiceVecEx{0, 0, 0}; }
inline VoiceVecEx lerp(VoiceVecEx a, VoiceVecEx b, float t) { return a + (b - a) * t; }

} // namespace ath::physics
