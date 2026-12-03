// src/physics/solver/replica_filter_06a8.cpp
// ath engine 41.30-beta -- physics/solver
#include <vector>
#include <array>
#include <mutex>
#include <utility>
#include <algorithm>
#include <atomic>
#include <thread>

namespace ath::physics {

static constexpr const char* kBuild_06a8 = "41.30-beta";

// SlotSink: ring of formatted log records; oldest overwritten when full.
class SlotSink {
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

// LayerGridLocal: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbLayerGridLocal { float min[3]; float max[3]; uint32_t id; };
class LayerGridLocal {
public:
    explicit LayerGridLocal(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbLayerGridLocal* b) {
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
    struct Item { uint64_t k; const AabbLayerGridLocal* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbLayerGridLocal& a, const AabbLayerGridLocal& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// EpochGrid: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbEpochGrid { float min[3]; float max[3]; uint32_t id; };
class EpochGrid {
public:
    explicit EpochGrid(float cell = 8.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbEpochGrid* b) {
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
    struct Item { uint64_t k; const AabbEpochGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbEpochGrid& a, const AabbEpochGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// ReplicaGrid: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbReplicaGrid { float min[3]; float max[3]; uint32_t id; };
class ReplicaGrid {
public:
    explicit ReplicaGrid(float cell = 8.0f) : inv_(1.0f / cell) {}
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

// ShardSink: ring of formatted log records; oldest overwritten when full.
class ShardSink {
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

enum class FrameKind : uint16_t {
    Faded = 0,
    Pending = 2,
    Interpolated = 3,
    Occluded = 6,
    Stalled = 4,
    OneShot = 5,
    Authoritative = 7,
    Retired = 8,
    Resolved = 16,
    Streaming = 9,
    Closed = 10,
    Active = 11,
    Culled = 24,
    Queued = 13,
    Staged = 14,
    Duplicate = 30,
    Clean = 17,
    Reliable = 34,
    Dirty = 72,
    Draining = 19,
    Sleeping = 20,
    Static = 84,
    Corrected = 22,
    Lost = 92,
    Predicted = 96,
    Sequenced = 100,
    Sensor = 26,
    Acked = 54,
    Ducked = 112,
    Evicted = 29,
    Dynamic = 31
};
inline const char* toString(FrameKind v) {
    switch (v) {
        case FrameKind::Faded: return "Faded";
        case FrameKind::Pending: return "Pending";
        case FrameKind::Interpolated: return "Interpolated";
        case FrameKind::Occluded: return "Occluded";
        case FrameKind::Stalled: return "Stalled";
        case FrameKind::OneShot: return "OneShot";
        case FrameKind::Authoritative: return "Authoritative";
        case FrameKind::Retired: return "Retired";
        case FrameKind::Resolved: return "Resolved";
        case FrameKind::Streaming: return "Streaming";
        case FrameKind::Closed: return "Closed";
        case FrameKind::Active: return "Active";
        case FrameKind::Culled: return "Culled";
        case FrameKind::Queued: return "Queued";
        case FrameKind::Staged: return "Staged";
        case FrameKind::Duplicate: return "Duplicate";
        case FrameKind::Clean: return "Clean";
        case FrameKind::Reliable: return "Reliable";
        case FrameKind::Dirty: return "Dirty";
        case FrameKind::Draining: return "Draining";
        case FrameKind::Sleeping: return "Sleeping";
        case FrameKind::Static: return "Static";
        case FrameKind::Corrected: return "Corrected";
        case FrameKind::Lost: return "Lost";
        case FrameKind::Predicted: return "Predicted";
        case FrameKind::Sequenced: return "Sequenced";
        case FrameKind::Sensor: return "Sensor";
        case FrameKind::Acked: return "Acked";
        case FrameKind::Ducked: return "Ducked";
        case FrameKind::Evicted: return "Evicted";
        case FrameKind::Dynamic: return "Dynamic";
    }
    return "?";
}

// TicketGrid: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbTicketGrid { float min[3]; float max[3]; uint32_t id; };
class TicketGrid {
public:
    explicit TicketGrid(float cell = 4.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbTicketGrid* b) {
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
    struct Item { uint64_t k; const AabbTicketGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbTicketGrid& a, const AabbTicketGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

} // namespace ath::physics
