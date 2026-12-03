// src/physics/solver/tile_table_04e3.h
// ath engine 41.30-beta -- physics/solver
#pragma once
#include <functional>
#include <cstring>
#include <atomic>
#include <cstdint>
#include <array>
#include <mutex>
#include <algorithm>
#include <cstdlib>
#include "ath/core/packet_sampler_0547.h"
#include "ath/ui/probe_window_00d5.h"

namespace ath::physics {

static constexpr const char* kBuild_04e3 = "41.30-beta";

// FrameVec: 3-component vector helpers.
struct FrameVec { float x, y, z; };
inline FrameVec operator+(FrameVec a, FrameVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVec operator-(FrameVec a, FrameVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVec operator*(FrameVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVec a, FrameVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVec cross(FrameVec a, FrameVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVec a) { return std::sqrt(dot(a, a)); }
inline FrameVec normalize(FrameVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : FrameVec{0, 0, 0}; }
inline FrameVec lerp(FrameVec a, FrameVec b, float t) { return a + (b - a) * t; }

// SlotGrid: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbSlotGrid { float min[3]; float max[3]; uint32_t id; };
class SlotGrid {
public:
    explicit SlotGrid(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbSlotGrid* b) {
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
    struct Item { uint64_t k; const AabbSlotGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbSlotGrid& a, const AabbSlotGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// ChunkVec: 3-component vector helpers.
struct ChunkVec { float x, y, z; };
inline ChunkVec operator+(ChunkVec a, ChunkVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChunkVec operator-(ChunkVec a, ChunkVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChunkVec operator*(ChunkVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChunkVec a, ChunkVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChunkVec cross(ChunkVec a, ChunkVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChunkVec a) { return std::sqrt(dot(a, a)); }
inline ChunkVec normalize(ChunkVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ChunkVec{0, 0, 0}; }
inline ChunkVec lerp(ChunkVec a, ChunkVec b, float t) { return a + (b - a) * t; }

// LaneVecFast: 3-component vector helpers.
struct LaneVecFast { float x, y, z; };
inline LaneVecFast operator+(LaneVecFast a, LaneVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVecFast operator-(LaneVecFast a, LaneVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVecFast operator*(LaneVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVecFast a, LaneVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVecFast cross(LaneVecFast a, LaneVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVecFast a) { return std::sqrt(dot(a, a)); }
inline LaneVecFast normalize(LaneVecFast a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : LaneVecFast{0, 0, 0}; }
inline LaneVecFast lerp(LaneVecFast a, LaneVecFast b, float t) { return a + (b - a) * t; }

// SocketVec: 3-component vector helpers.
struct SocketVec { float x, y, z; };
inline SocketVec operator+(SocketVec a, SocketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVec operator-(SocketVec a, SocketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVec operator*(SocketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVec a, SocketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVec cross(SocketVec a, SocketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVec a) { return std::sqrt(dot(a, a)); }
inline SocketVec normalize(SocketVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SocketVec{0, 0, 0}; }
inline SocketVec lerp(SocketVec a, SocketVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashIslandMixMt(const void* data, size_t n, uint32_t seed = 0x9864AFE7u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x4BB8F311u; k = (k << 16) | (k >> 16); k *= 0x87B77981u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x4E82DA0Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x4BB8F311u; t = (t << 16) | (t >> 16); t *= 0x87B77981u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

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

inline uint32_t hashFrameMixSparse(const void* data, size_t n, uint32_t seed = 0xD2E4B7C8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE3541BD7u; k = (k << 17) | (k >> 15); k *= 0x676EAC27u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x68C7A09Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE3541BD7u; t = (t << 17) | (t >> 15); t *= 0x676EAC27u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// HandleVecPacked: 3-component vector helpers.
struct HandleVecPacked { float x, y, z; };
inline HandleVecPacked operator+(HandleVecPacked a, HandleVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVecPacked operator-(HandleVecPacked a, HandleVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVecPacked operator*(HandleVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVecPacked a, HandleVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVecPacked cross(HandleVecPacked a, HandleVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVecPacked a) { return std::sqrt(dot(a, a)); }
inline HandleVecPacked normalize(HandleVecPacked a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : HandleVecPacked{0, 0, 0}; }
inline HandleVecPacked lerp(HandleVecPacked a, HandleVecPacked b, float t) { return a + (b - a) * t; }

// RegionGrid: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbRegionGrid { float min[3]; float max[3]; uint32_t id; };
class RegionGrid {
public:
    explicit RegionGrid(float cell = 8.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbRegionGrid* b) {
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
    struct Item { uint64_t k; const AabbRegionGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbRegionGrid& a, const AabbRegionGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// ReplicaVec: 3-component vector helpers.
struct ReplicaVec { float x, y, z; };
inline ReplicaVec operator+(ReplicaVec a, ReplicaVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVec operator-(ReplicaVec a, ReplicaVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVec operator*(ReplicaVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVec a, ReplicaVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVec cross(ReplicaVec a, ReplicaVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVec a) { return std::sqrt(dot(a, a)); }
inline ReplicaVec normalize(ReplicaVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ReplicaVec{0, 0, 0}; }
inline ReplicaVec lerp(ReplicaVec a, ReplicaVec b, float t) { return a + (b - a) * t; }

enum class FenceModeMt : uint16_t {
    Locked = 0,
    Draining = 1,
    Trigger = 8,
    Queued = 3,
    Corrected = 16,
    Acked = 5,
    Retired = 6,
    Looping = 28,
    Closed = 9,
    Open = 10,
    Shared = 11,
    Sensor = 44,
    Predicted = 48,
    Late = 52,
    OneShot = 14,
    Sequenced = 15,
    Interpolated = 32,
    Staged = 68,
    Muted = 36,
    Unique = 76,
    Pending = 80
};
inline const char* toString(FenceModeMt v) {
    switch (v) {
        case FenceModeMt::Locked: return "Locked";
        case FenceModeMt::Draining: return "Draining";
        case FenceModeMt::Trigger: return "Trigger";
        case FenceModeMt::Queued: return "Queued";
        case FenceModeMt::Corrected: return "Corrected";
        case FenceModeMt::Acked: return "Acked";
        case FenceModeMt::Retired: return "Retired";
        case FenceModeMt::Looping: return "Looping";
        case FenceModeMt::Closed: return "Closed";
        case FenceModeMt::Open: return "Open";
        case FenceModeMt::Shared: return "Shared";
        case FenceModeMt::Sensor: return "Sensor";
        case FenceModeMt::Predicted: return "Predicted";
        case FenceModeMt::Late: return "Late";
        case FenceModeMt::OneShot: return "OneShot";
        case FenceModeMt::Sequenced: return "Sequenced";
        case FenceModeMt::Interpolated: return "Interpolated";
        case FenceModeMt::Staged: return "Staged";
        case FenceModeMt::Muted: return "Muted";
        case FenceModeMt::Unique: return "Unique";
        case FenceModeMt::Pending: return "Pending";
    }
    return "?";
}

// BucketGridLocal: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbBucketGridLocal { float min[3]; float max[3]; uint32_t id; };
class BucketGridLocal {
public:
    explicit BucketGridLocal(float cell = 8.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbBucketGridLocal* b) {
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
    struct Item { uint64_t k; const AabbBucketGridLocal* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbBucketGridLocal& a, const AabbBucketGridLocal& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// RegionVecDense: 3-component vector helpers.
struct RegionVecDense { float x, y, z; };
inline RegionVecDense operator+(RegionVecDense a, RegionVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVecDense operator-(RegionVecDense a, RegionVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVecDense operator*(RegionVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVecDense a, RegionVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVecDense cross(RegionVecDense a, RegionVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVecDense a) { return std::sqrt(dot(a, a)); }
inline RegionVecDense normalize(RegionVecDense a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : RegionVecDense{0, 0, 0}; }
inline RegionVecDense lerp(RegionVecDense a, RegionVecDense b, float t) { return a + (b - a) * t; }

// CursorSinkShared: ring of formatted log records; oldest overwritten when full.
class CursorSinkShared {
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

// CursorVecStable: 3-component vector helpers.
struct CursorVecStable { float x, y, z; };
inline CursorVecStable operator+(CursorVecStable a, CursorVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVecStable operator-(CursorVecStable a, CursorVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVecStable operator*(CursorVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVecStable a, CursorVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVecStable cross(CursorVecStable a, CursorVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVecStable a) { return std::sqrt(dot(a, a)); }
inline CursorVecStable normalize(CursorVecStable a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : CursorVecStable{0, 0, 0}; }
inline CursorVecStable lerp(CursorVecStable a, CursorVecStable b, float t) { return a + (b - a) * t; }

// ProbeGridShared: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbProbeGridShared { float min[3]; float max[3]; uint32_t id; };
class ProbeGridShared {
public:
    explicit ProbeGridShared(float cell = 4.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbProbeGridShared* b) {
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
    struct Item { uint64_t k; const AabbProbeGridShared* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbProbeGridShared& a, const AabbProbeGridShared& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// EpochSinkMt: ring of formatted log records; oldest overwritten when full.
class EpochSinkMt {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 1024];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 1024 ? head_ : 1024; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// PixelVecSparse: 3-component vector helpers.
struct PixelVecSparse { float x, y, z; };
inline PixelVecSparse operator+(PixelVecSparse a, PixelVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVecSparse operator-(PixelVecSparse a, PixelVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVecSparse operator*(PixelVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVecSparse a, PixelVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVecSparse cross(PixelVecSparse a, PixelVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVecSparse a) { return std::sqrt(dot(a, a)); }
inline PixelVecSparse normalize(PixelVecSparse a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : PixelVecSparse{0, 0, 0}; }
inline PixelVecSparse lerp(PixelVecSparse a, PixelVecSparse b, float t) { return a + (b - a) * t; }

// SpanVec: 3-component vector helpers.
struct SpanVec { float x, y, z; };
inline SpanVec operator+(SpanVec a, SpanVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SpanVec operator-(SpanVec a, SpanVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SpanVec operator*(SpanVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SpanVec a, SpanVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SpanVec cross(SpanVec a, SpanVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SpanVec a) { return std::sqrt(dot(a, a)); }
inline SpanVec normalize(SpanVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SpanVec{0, 0, 0}; }
inline SpanVec lerp(SpanVec a, SpanVec b, float t) { return a + (b - a) * t; }

// GlyphVec: 3-component vector helpers.
struct GlyphVec { float x, y, z; };
inline GlyphVec operator+(GlyphVec a, GlyphVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline GlyphVec operator-(GlyphVec a, GlyphVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline GlyphVec operator*(GlyphVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(GlyphVec a, GlyphVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline GlyphVec cross(GlyphVec a, GlyphVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(GlyphVec a) { return std::sqrt(dot(a, a)); }
inline GlyphVec normalize(GlyphVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : GlyphVec{0, 0, 0}; }
inline GlyphVec lerp(GlyphVec a, GlyphVec b, float t) { return a + (b - a) * t; }

} // namespace ath::physics
