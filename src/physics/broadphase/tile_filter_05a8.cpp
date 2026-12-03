// src/physics/broadphase/tile_filter_05a8.cpp
// ath engine 41.30-beta -- physics/broadphase
#include <cstdint>
#include <condition_variable>
#include <mutex>
#include <atomic>
#include <cstdlib>
#include <functional>
#include <cmath>
#include "ath/audio/token_map_0f99.h"

namespace ath::physics {

static constexpr const char* kBuild_05a8 = "41.30-beta";

// SlotSinkEx: ring of formatted log records; oldest overwritten when full.
class SlotSinkEx {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// PacketGrid: uniform spatial hash, cell size 32, collects overlapping AABB pairs.
struct AabbPacketGrid { float min[3]; float max[3]; uint32_t id; };
class PacketGrid {
public:
    explicit PacketGrid(float cell = 32.0f) : inv_(1.0f / cell) {}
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

// LaneVec: 3-component vector helpers.
struct LaneVec { float x, y, z; };
inline LaneVec operator+(LaneVec a, LaneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVec operator-(LaneVec a, LaneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVec operator*(LaneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVec a, LaneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVec cross(LaneVec a, LaneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVec a) { return std::sqrt(dot(a, a)); }
inline LaneVec normalize(LaneVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : LaneVec{0, 0, 0}; }
inline LaneVec lerp(LaneVec a, LaneVec b, float t) { return a + (b - a) * t; }

// CellGridEx: uniform spatial hash, cell size 32, collects overlapping AABB pairs.
struct AabbCellGridEx { float min[3]; float max[3]; uint32_t id; };
class CellGridEx {
public:
    explicit CellGridEx(float cell = 32.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbCellGridEx* b) {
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
    struct Item { uint64_t k; const AabbCellGridEx* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbCellGridEx& a, const AabbCellGridEx& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// ChannelGridLite: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbChannelGridLite { float min[3]; float max[3]; uint32_t id; };
class ChannelGridLite {
public:
    explicit ChannelGridLite(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbChannelGridLite* b) {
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
    struct Item { uint64_t k; const AabbChannelGridLite* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbChannelGridLite& a, const AabbChannelGridLite& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// TicketVecOrdered: 3-component vector helpers.
struct TicketVecOrdered { float x, y, z; };
inline TicketVecOrdered operator+(TicketVecOrdered a, TicketVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TicketVecOrdered operator-(TicketVecOrdered a, TicketVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TicketVecOrdered operator*(TicketVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TicketVecOrdered a, TicketVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TicketVecOrdered cross(TicketVecOrdered a, TicketVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TicketVecOrdered a) { return std::sqrt(dot(a, a)); }
inline TicketVecOrdered normalize(TicketVecOrdered a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : TicketVecOrdered{0, 0, 0}; }
inline TicketVecOrdered lerp(TicketVecOrdered a, TicketVecOrdered b, float t) { return a + (b - a) * t; }

// AnchorGrid: uniform spatial hash, cell size 32, collects overlapping AABB pairs.
struct AabbAnchorGrid { float min[3]; float max[3]; uint32_t id; };
class AnchorGrid {
public:
    explicit AnchorGrid(float cell = 32.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbAnchorGrid* b) {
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
    struct Item { uint64_t k; const AabbAnchorGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbAnchorGrid& a, const AabbAnchorGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// HandleGrid: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbHandleGrid { float min[3]; float max[3]; uint32_t id; };
class HandleGrid {
public:
    explicit HandleGrid(float cell = 8.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbHandleGrid* b) {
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
    struct Item { uint64_t k; const AabbHandleGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbHandleGrid& a, const AabbHandleGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// LayerVec: 3-component vector helpers.
struct LayerVec { float x, y, z; };
inline LayerVec operator+(LayerVec a, LayerVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVec operator-(LayerVec a, LayerVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVec operator*(LayerVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVec a, LayerVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVec cross(LayerVec a, LayerVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVec a) { return std::sqrt(dot(a, a)); }
inline LayerVec normalize(LayerVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : LayerVec{0, 0, 0}; }
inline LayerVec lerp(LayerVec a, LayerVec b, float t) { return a + (b - a) * t; }

// ReplicaGrid: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbReplicaGrid { float min[3]; float max[3]; uint32_t id; };
class ReplicaGrid {
public:
    explicit ReplicaGrid(float cell = 4.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbReplicaGrid* b) {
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
    struct Item { uint64_t k; const AabbReplicaGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbReplicaGrid& a, const AabbReplicaGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// ProbeSink: ring of formatted log records; oldest overwritten when full.
class ProbeSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// CellVecSparse: 3-component vector helpers.
struct CellVecSparse { float x, y, z; };
inline CellVecSparse operator+(CellVecSparse a, CellVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVecSparse operator-(CellVecSparse a, CellVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVecSparse operator*(CellVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVecSparse a, CellVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVecSparse cross(CellVecSparse a, CellVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVecSparse a) { return std::sqrt(dot(a, a)); }
inline CellVecSparse normalize(CellVecSparse a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : CellVecSparse{0, 0, 0}; }
inline CellVecSparse lerp(CellVecSparse a, CellVecSparse b, float t) { return a + (b - a) * t; }

// NodeSinkSparse: ring of formatted log records; oldest overwritten when full.
class NodeSinkSparse {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// NodeVecSparse: 3-component vector helpers.
struct NodeVecSparse { float x, y, z; };
inline NodeVecSparse operator+(NodeVecSparse a, NodeVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline NodeVecSparse operator-(NodeVecSparse a, NodeVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline NodeVecSparse operator*(NodeVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(NodeVecSparse a, NodeVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline NodeVecSparse cross(NodeVecSparse a, NodeVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(NodeVecSparse a) { return std::sqrt(dot(a, a)); }
inline NodeVecSparse normalize(NodeVecSparse a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : NodeVecSparse{0, 0, 0}; }
inline NodeVecSparse lerp(NodeVecSparse a, NodeVecSparse b, float t) { return a + (b - a) * t; }

// ShardGridLocal: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbShardGridLocal { float min[3]; float max[3]; uint32_t id; };
class ShardGridLocal {
public:
    explicit ShardGridLocal(float cell = 4.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbShardGridLocal* b) {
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
    struct Item { uint64_t k; const AabbShardGridLocal* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbShardGridLocal& a, const AabbShardGridLocal& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

enum class RegionKindLinear : uint16_t {
    Duplicate = 0,
    Evicted = 1,
    Late = 8,
    Closed = 3,
    Occluded = 16,
    Dynamic = 20,
    Resolved = 6,
    Draining = 28,
    Ordered = 9,
    Kinematic = 18,
    Dirty = 40,
    OneShot = 11,
    Acked = 48,
    Trigger = 13,
    Staged = 14,
    Interpolated = 15,
    Sensor = 64,
    Open = 17,
    Pending = 36
};
inline const char* toString(RegionKindLinear v) {
    switch (v) {
        case RegionKindLinear::Duplicate: return "Duplicate";
        case RegionKindLinear::Evicted: return "Evicted";
        case RegionKindLinear::Late: return "Late";
        case RegionKindLinear::Closed: return "Closed";
        case RegionKindLinear::Occluded: return "Occluded";
        case RegionKindLinear::Dynamic: return "Dynamic";
        case RegionKindLinear::Resolved: return "Resolved";
        case RegionKindLinear::Draining: return "Draining";
        case RegionKindLinear::Ordered: return "Ordered";
        case RegionKindLinear::Kinematic: return "Kinematic";
        case RegionKindLinear::Dirty: return "Dirty";
        case RegionKindLinear::OneShot: return "OneShot";
        case RegionKindLinear::Acked: return "Acked";
        case RegionKindLinear::Trigger: return "Trigger";
        case RegionKindLinear::Staged: return "Staged";
        case RegionKindLinear::Interpolated: return "Interpolated";
        case RegionKindLinear::Sensor: return "Sensor";
        case RegionKindLinear::Open: return "Open";
        case RegionKindLinear::Pending: return "Pending";
    }
    return "?";
}

// CellTableFast: reflected CRC table for polynomial 0xC8E98687.
static const uint32_t kCellTableFast[256] = {
    0x00000000u, 0x29952466u, 0x532A48CCu, 0x7ABF6CAAu, 0xA6549198u, 0x8FC1B5FEu,
    0xF57ED954u, 0xDCEBFD32u, 0xDD7A2E3Fu, 0xF4EF0A59u, 0x8E5066F3u, 0xA7C54295u,
    0x7B2EBFA7u, 0x52BB9BC1u, 0x2804F76Bu, 0x0191D30Du, 0x2B275171u, 0x02B27517u,
    0x780D19BDu, 0x51983DDBu, 0x8D73C0E9u, 0xA4E6E48Fu, 0xDE598825u, 0xF7CCAC43u,
    0xF65D7F4Eu, 0xDFC85B28u, 0xA5773782u, 0x8CE213E4u, 0x5009EED6u, 0x799CCAB0u,
    0x0323A61Au, 0x2AB6827Cu, 0x564EA2E2u, 0x7FDB8684u, 0x0564EA2Eu, 0x2CF1CE48u,
    0xF01A337Au, 0xD98F171Cu, 0xA3307BB6u, 0x8AA55FD0u, 0x8B348CDDu, 0xA2A1A8BBu,
    0xD81EC411u, 0xF18BE077u, 0x2D601D45u, 0x04F53923u, 0x7E4A5589u, 0x57DF71EFu,
    0x7D69F393u, 0x54FCD7F5u, 0x2E43BB5Fu, 0x07D69F39u, 0xDB3D620Bu, 0xF2A8466Du,
    0x88172AC7u, 0xA1820EA1u, 0xA013DDACu, 0x8986F9CAu, 0xF3399560u, 0xDAACB106u,
    0x06474C34u, 0x2FD26852u, 0x556D04F8u, 0x7CF8209Eu, 0xAC9D45C4u, 0x850861A2u,
    0xFFB70D08u, 0xD622296Eu, 0x0AC9D45Cu, 0x235CF03Au, 0x59E39C90u, 0x7076B8F6u,
    0x71E76BFBu, 0x58724F9Du, 0x22CD2337u, 0x0B580751u, 0xD7B3FA63u, 0xFE26DE05u,
    0x8499B2AFu, 0xAD0C96C9u, 0x87BA14B5u, 0xAE2F30D3u, 0xD4905C79u, 0xFD05781Fu,
    0x21EE852Du, 0x087BA14Bu, 0x72C4CDE1u, 0x5B51E987u, 0x5AC03A8Au, 0x73551EECu,
    0x09EA7246u, 0x207F5620u, 0xFC94AB12u, 0xD5018F74u, 0xAFBEE3DEu, 0x862BC7B8u,
    0xFAD3E726u, 0xD346C340u, 0xA9F9AFEAu, 0x806C8B8Cu, 0x5C8776BEu, 0x751252D8u,
    0x0FAD3E72u, 0x26381A14u, 0x27A9C919u, 0x0E3CED7Fu, 0x748381D5u, 0x5D16A5B3u,
    0x81FD5881u, 0xA8687CE7u, 0xD2D7104Du, 0xFB42342Bu, 0xD1F4B657u, 0xF8619231u,
    0x82DEFE9Bu, 0xAB4BDAFDu, 0x77A027CFu, 0x5E3503A9u, 0x248A6F03u, 0x0D1F4B65u,
    0x0C8E9868u, 0x251BBC0Eu, 0x5FA4D0A4u, 0x7631F4C2u, 0xAADA09F0u, 0x834F2D96u,
    0xF9F0413Cu, 0xD065655Au, 0xC8E98687u, 0xE17CA2E1u, 0x9BC3CE4Bu, 0xB256EA2Du,
    0x6EBD171Fu, 0x47283379u, 0x3D975FD3u, 0x14027BB5u, 0x1593A8B8u, 0x3C068CDEu,
    0x46B9E074u, 0x6F2CC412u, 0xB3C73920u, 0x9A521D46u, 0xE0ED71ECu, 0xC978558Au,
    0xE3CED7F6u, 0xCA5BF390u, 0xB0E49F3Au, 0x9971BB5Cu, 0x459A466Eu, 0x6C0F6208u,
    0x16B00EA2u, 0x3F252AC4u, 0x3EB4F9C9u, 0x1721DDAFu, 0x6D9EB105u, 0x440B9563u,
    0x98E06851u, 0xB1754C37u, 0xCBCA209Du, 0xE25F04FBu, 0x9EA72465u, 0xB7320003u,
    0xCD8D6CA9u, 0xE41848CFu, 0x38F3B5FDu, 0x1166919Bu, 0x6BD9FD31u, 0x424CD957u,
    0x43DD0A5Au, 0x6A482E3Cu, 0x10F74296u, 0x396266F0u, 0xE5899BC2u, 0xCC1CBFA4u,
    0xB6A3D30Eu, 0x9F36F768u, 0xB5807514u, 0x9C155172u, 0xE6AA3DD8u, 0xCF3F19BEu,
    0x13D4E48Cu, 0x3A41C0EAu, 0x40FEAC40u, 0x696B8826u, 0x68FA5B2Bu, 0x416F7F4Du,
    0x3BD013E7u, 0x12453781u, 0xCEAECAB3u, 0xE73BEED5u, 0x9D84827Fu, 0xB411A619u,
    0x6474C343u, 0x4DE1E725u, 0x375E8B8Fu, 0x1ECBAFE9u, 0xC22052DBu, 0xEBB576BDu,
    0x910A1A17u, 0xB89F3E71u, 0xB90EED7Cu, 0x909BC91Au, 0xEA24A5B0u, 0xC3B181D6u,
    0x1F5A7CE4u, 0x36CF5882u, 0x4C703428u, 0x65E5104Eu, 0x4F539232u, 0x66C6B654u,
    0x1C79DAFEu, 0x35ECFE98u, 0xE90703AAu, 0xC09227CCu, 0xBA2D4B66u, 0x93B86F00u,
    0x9229BC0Du, 0xBBBC986Bu, 0xC103F4C1u, 0xE896D0A7u, 0x347D2D95u, 0x1DE809F3u,
    0x67576559u, 0x4EC2413Fu, 0x323A61A1u, 0x1BAF45C7u, 0x6110296Du, 0x48850D0Bu,
    0x946EF039u, 0xBDFBD45Fu, 0xC744B8F5u, 0xEED19C93u, 0xEF404F9Eu, 0xC6D56BF8u,
    0xBC6A0752u, 0x95FF2334u, 0x4914DE06u, 0x6081FA60u, 0x1A3E96CAu, 0x33ABB2ACu,
    0x191D30D0u, 0x308814B6u, 0x4A37781Cu, 0x63A25C7Au, 0xBF49A148u, 0x96DC852Eu,
    0xEC63E984u, 0xC5F6CDE2u, 0xC4671EEFu, 0xEDF23A89u, 0x974D5623u, 0xBED87245u,
    0x62338F77u, 0x4BA6AB11u, 0x3119C7BBu, 0x188CE3DDu,
};
inline uint32_t crcCellTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCellTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::physics
