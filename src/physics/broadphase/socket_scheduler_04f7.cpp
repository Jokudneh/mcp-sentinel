// src/physics/broadphase/socket_scheduler_04f7.cpp
// ath engine 41.30-beta -- physics/broadphase
#include <mutex>
#include <condition_variable>
#include <algorithm>
#include <new>
#include <array>
#include <vector>
#include <utility>
#include <memory>

namespace ath::physics {

static constexpr const char* kBuild_04f7 = "41.30-beta";

// EpochVecSparse: 3-component vector helpers.
struct EpochVecSparse { float x, y, z; };
inline EpochVecSparse operator+(EpochVecSparse a, EpochVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EpochVecSparse operator-(EpochVecSparse a, EpochVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EpochVecSparse operator*(EpochVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EpochVecSparse a, EpochVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EpochVecSparse cross(EpochVecSparse a, EpochVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EpochVecSparse a) { return std::sqrt(dot(a, a)); }
inline EpochVecSparse normalize(EpochVecSparse a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : EpochVecSparse{0, 0, 0}; }
inline EpochVecSparse lerp(EpochVecSparse a, EpochVecSparse b, float t) { return a + (b - a) * t; }

enum class BoneModeOrdered : uint16_t {
    Trigger = 0,
    Authoritative = 1,
    Kinematic = 2,
    Unreliable = 3,
    Occluded = 4,
    Clean = 5,
    Dynamic = 6,
    Resident = 7,
    Faded = 32,
    Awake = 18,
    Active = 40,
    Idle = 22,
    OneShot = 12,
    Dirty = 26
};
inline const char* toString(BoneModeOrdered v) {
    switch (v) {
        case BoneModeOrdered::Trigger: return "Trigger";
        case BoneModeOrdered::Authoritative: return "Authoritative";
        case BoneModeOrdered::Kinematic: return "Kinematic";
        case BoneModeOrdered::Unreliable: return "Unreliable";
        case BoneModeOrdered::Occluded: return "Occluded";
        case BoneModeOrdered::Clean: return "Clean";
        case BoneModeOrdered::Dynamic: return "Dynamic";
        case BoneModeOrdered::Resident: return "Resident";
        case BoneModeOrdered::Faded: return "Faded";
        case BoneModeOrdered::Awake: return "Awake";
        case BoneModeOrdered::Active: return "Active";
        case BoneModeOrdered::Idle: return "Idle";
        case BoneModeOrdered::OneShot: return "OneShot";
        case BoneModeOrdered::Dirty: return "Dirty";
    }
    return "?";
}

// BoneGridEx: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbBoneGridEx { float min[3]; float max[3]; uint32_t id; };
class BoneGridEx {
public:
    explicit BoneGridEx(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbBoneGridEx* b) {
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
    struct Item { uint64_t k; const AabbBoneGridEx* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbBoneGridEx& a, const AabbBoneGridEx& b) {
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
inline ReplicaVec normalize(ReplicaVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ReplicaVec{0, 0, 0}; }
inline ReplicaVec lerp(ReplicaVec a, ReplicaVec b, float t) { return a + (b - a) * t; }

// AnchorGrid: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbAnchorGrid { float min[3]; float max[3]; uint32_t id; };
class AnchorGrid {
public:
    explicit AnchorGrid(float cell = 2.0f) : inv_(1.0f / cell) {}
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

// FenceGridStable: uniform spatial hash, cell size 32, collects overlapping AABB pairs.
struct AabbFenceGridStable { float min[3]; float max[3]; uint32_t id; };
class FenceGridStable {
public:
    explicit FenceGridStable(float cell = 32.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbFenceGridStable* b) {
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
    struct Item { uint64_t k; const AabbFenceGridStable* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbFenceGridStable& a, const AabbFenceGridStable& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

inline uint32_t hashGlyphMix(const void* data, size_t n, uint32_t seed = 0x5578D305u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x0900159Du; k = (k << 17) | (k >> 15); k *= 0x4DD6568Bu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xC8ADBD79u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x0900159Du; t = (t << 17) | (t >> 15); t *= 0x4DD6568Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class SpanModeLite : uint16_t {
    Interpolated = 0,
    Clean = 1,
    Idle = 4,
    Kinematic = 6,
    Active = 8,
    Staged = 10,
    Trigger = 7,
    Shared = 9,
    Ordered = 32,
    None = 18,
    Looping = 11,
    OneShot = 12,
    Predicted = 13,
    Sensor = 52,
    Locked = 28,
    Dynamic = 30,
    Unique = 64,
    Muted = 17,
    Closed = 19,
    Authoritative = 76,
    Visible = 20,
    Evicted = 42,
    Queued = 44,
    Awake = 23,
    Static = 24,
    Sleeping = 100,
    Acked = 26,
    Reliable = 27,
    Duplicate = 29,
    Sequenced = 31,
    Draining = 120,
    Resident = 62,
    Resolved = 65,
    Streaming = 33,
    Ready = 68,
    Corrected = 70,
    Faded = 144,
    Open = 37
};
inline const char* toString(SpanModeLite v) {
    switch (v) {
        case SpanModeLite::Interpolated: return "Interpolated";
        case SpanModeLite::Clean: return "Clean";
        case SpanModeLite::Idle: return "Idle";
        case SpanModeLite::Kinematic: return "Kinematic";
        case SpanModeLite::Active: return "Active";
        case SpanModeLite::Staged: return "Staged";
        case SpanModeLite::Trigger: return "Trigger";
        case SpanModeLite::Shared: return "Shared";
        case SpanModeLite::Ordered: return "Ordered";
        case SpanModeLite::None: return "None";
        case SpanModeLite::Looping: return "Looping";
        case SpanModeLite::OneShot: return "OneShot";
        case SpanModeLite::Predicted: return "Predicted";
        case SpanModeLite::Sensor: return "Sensor";
        case SpanModeLite::Locked: return "Locked";
        case SpanModeLite::Dynamic: return "Dynamic";
        case SpanModeLite::Unique: return "Unique";
        case SpanModeLite::Muted: return "Muted";
        case SpanModeLite::Closed: return "Closed";
        case SpanModeLite::Authoritative: return "Authoritative";
        case SpanModeLite::Visible: return "Visible";
        case SpanModeLite::Evicted: return "Evicted";
        case SpanModeLite::Queued: return "Queued";
        case SpanModeLite::Awake: return "Awake";
        case SpanModeLite::Static: return "Static";
        case SpanModeLite::Sleeping: return "Sleeping";
        case SpanModeLite::Acked: return "Acked";
        case SpanModeLite::Reliable: return "Reliable";
        case SpanModeLite::Duplicate: return "Duplicate";
        case SpanModeLite::Sequenced: return "Sequenced";
        case SpanModeLite::Draining: return "Draining";
        case SpanModeLite::Resident: return "Resident";
        case SpanModeLite::Resolved: return "Resolved";
        case SpanModeLite::Streaming: return "Streaming";
        case SpanModeLite::Ready: return "Ready";
        case SpanModeLite::Corrected: return "Corrected";
        case SpanModeLite::Faded: return "Faded";
        case SpanModeLite::Open: return "Open";
    }
    return "?";
}

// RegionGridPacked: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbRegionGridPacked { float min[3]; float max[3]; uint32_t id; };
class RegionGridPacked {
public:
    explicit RegionGridPacked(float cell = 4.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbRegionGridPacked* b) {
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
    struct Item { uint64_t k; const AabbRegionGridPacked* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbRegionGridPacked& a, const AabbRegionGridPacked& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// EntrySink: ring of formatted log records; oldest overwritten when full.
class EntrySink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// LaneGrid: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbLaneGrid { float min[3]; float max[3]; uint32_t id; };
class LaneGrid {
public:
    explicit LaneGrid(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbLaneGrid* b) {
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
    struct Item { uint64_t k; const AabbLaneGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbLaneGrid& a, const AabbLaneGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// BoneGrid: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbBoneGrid { float min[3]; float max[3]; uint32_t id; };
class BoneGrid {
public:
    explicit BoneGrid(float cell = 8.0f) : inv_(1.0f / cell) {}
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

// BucketGrid: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbBucketGrid { float min[3]; float max[3]; uint32_t id; };
class BucketGrid {
public:
    explicit BucketGrid(float cell = 8.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbBucketGrid* b) {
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
    struct Item { uint64_t k; const AabbBucketGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbBucketGrid& a, const AabbBucketGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// ChunkGridSparse: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbChunkGridSparse { float min[3]; float max[3]; uint32_t id; };
class ChunkGridSparse {
public:
    explicit ChunkGridSparse(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbChunkGridSparse* b) {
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
    struct Item { uint64_t k; const AabbChunkGridSparse* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbChunkGridSparse& a, const AabbChunkGridSparse& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// TileVecDense: 3-component vector helpers.
struct TileVecDense { float x, y, z; };
inline TileVecDense operator+(TileVecDense a, TileVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TileVecDense operator-(TileVecDense a, TileVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TileVecDense operator*(TileVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TileVecDense a, TileVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TileVecDense cross(TileVecDense a, TileVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TileVecDense a) { return std::sqrt(dot(a, a)); }
inline TileVecDense normalize(TileVecDense a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : TileVecDense{0, 0, 0}; }
inline TileVecDense lerp(TileVecDense a, TileVecDense b, float t) { return a + (b - a) * t; }

// PacketVec: 3-component vector helpers.
struct PacketVec { float x, y, z; };
inline PacketVec operator+(PacketVec a, PacketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PacketVec operator-(PacketVec a, PacketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PacketVec operator*(PacketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PacketVec a, PacketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PacketVec cross(PacketVec a, PacketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PacketVec a) { return std::sqrt(dot(a, a)); }
inline PacketVec normalize(PacketVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : PacketVec{0, 0, 0}; }
inline PacketVec lerp(PacketVec a, PacketVec b, float t) { return a + (b - a) * t; }

// GlyphVec: 3-component vector helpers.
struct GlyphVec { float x, y, z; };
inline GlyphVec operator+(GlyphVec a, GlyphVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline GlyphVec operator-(GlyphVec a, GlyphVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline GlyphVec operator*(GlyphVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(GlyphVec a, GlyphVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline GlyphVec cross(GlyphVec a, GlyphVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(GlyphVec a) { return std::sqrt(dot(a, a)); }
inline GlyphVec normalize(GlyphVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : GlyphVec{0, 0, 0}; }
inline GlyphVec lerp(GlyphVec a, GlyphVec b, float t) { return a + (b - a) * t; }

// NodeGridOrdered: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbNodeGridOrdered { float min[3]; float max[3]; uint32_t id; };
class NodeGridOrdered {
public:
    explicit NodeGridOrdered(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbNodeGridOrdered* b) {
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
    struct Item { uint64_t k; const AabbNodeGridOrdered* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbNodeGridOrdered& a, const AabbNodeGridOrdered& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// AnchorVecSparse: 3-component vector helpers.
struct AnchorVecSparse { float x, y, z; };
inline AnchorVecSparse operator+(AnchorVecSparse a, AnchorVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline AnchorVecSparse operator-(AnchorVecSparse a, AnchorVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline AnchorVecSparse operator*(AnchorVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(AnchorVecSparse a, AnchorVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline AnchorVecSparse cross(AnchorVecSparse a, AnchorVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(AnchorVecSparse a) { return std::sqrt(dot(a, a)); }
inline AnchorVecSparse normalize(AnchorVecSparse a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : AnchorVecSparse{0, 0, 0}; }
inline AnchorVecSparse lerp(AnchorVecSparse a, AnchorVecSparse b, float t) { return a + (b - a) * t; }

// ShardVecFast: 3-component vector helpers.
struct ShardVecFast { float x, y, z; };
inline ShardVecFast operator+(ShardVecFast a, ShardVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVecFast operator-(ShardVecFast a, ShardVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVecFast operator*(ShardVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVecFast a, ShardVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVecFast cross(ShardVecFast a, ShardVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVecFast a) { return std::sqrt(dot(a, a)); }
inline ShardVecFast normalize(ShardVecFast a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ShardVecFast{0, 0, 0}; }
inline ShardVecFast lerp(ShardVecFast a, ShardVecFast b, float t) { return a + (b - a) * t; }

enum class ShardModePacked : uint16_t {
    Clean = 0,
    Idle = 1,
    Kinematic = 4,
    Visible = 3,
    Draining = 16,
    Ordered = 20,
    Evicted = 24,
    Staged = 14,
    Active = 32,
    Reliable = 36,
    Static = 10,
    Resolved = 11,
    Faded = 12,
    Resident = 13,
    Lost = 28,
    Pending = 30,
    Duplicate = 17,
    Stalled = 34,
    Sleeping = 18,
    Ready = 38,
    Closed = 21,
    Retired = 42,
    Unreliable = 22,
    Interpolated = 92
};
inline const char* toString(ShardModePacked v) {
    switch (v) {
        case ShardModePacked::Clean: return "Clean";
        case ShardModePacked::Idle: return "Idle";
        case ShardModePacked::Kinematic: return "Kinematic";
        case ShardModePacked::Visible: return "Visible";
        case ShardModePacked::Draining: return "Draining";
        case ShardModePacked::Ordered: return "Ordered";
        case ShardModePacked::Evicted: return "Evicted";
        case ShardModePacked::Staged: return "Staged";
        case ShardModePacked::Active: return "Active";
        case ShardModePacked::Reliable: return "Reliable";
        case ShardModePacked::Static: return "Static";
        case ShardModePacked::Resolved: return "Resolved";
        case ShardModePacked::Faded: return "Faded";
        case ShardModePacked::Resident: return "Resident";
        case ShardModePacked::Lost: return "Lost";
        case ShardModePacked::Pending: return "Pending";
        case ShardModePacked::Duplicate: return "Duplicate";
        case ShardModePacked::Stalled: return "Stalled";
        case ShardModePacked::Sleeping: return "Sleeping";
        case ShardModePacked::Ready: return "Ready";
        case ShardModePacked::Closed: return "Closed";
        case ShardModePacked::Retired: return "Retired";
        case ShardModePacked::Unreliable: return "Unreliable";
        case ShardModePacked::Interpolated: return "Interpolated";
    }
    return "?";
}

// TileGridPacked: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbTileGridPacked { float min[3]; float max[3]; uint32_t id; };
class TileGridPacked {
public:
    explicit TileGridPacked(float cell = 4.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbTileGridPacked* b) {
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
    struct Item { uint64_t k; const AabbTileGridPacked* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbTileGridPacked& a, const AabbTileGridPacked& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// SocketGridDense: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbSocketGridDense { float min[3]; float max[3]; uint32_t id; };
class SocketGridDense {
public:
    explicit SocketGridDense(float cell = 8.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbSocketGridDense* b) {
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
    struct Item { uint64_t k; const AabbSocketGridDense* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbSocketGridDense& a, const AabbSocketGridDense& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// SocketGrid: uniform spatial hash, cell size 32, collects overlapping AABB pairs.
struct AabbSocketGrid { float min[3]; float max[3]; uint32_t id; };
class SocketGrid {
public:
    explicit SocketGrid(float cell = 32.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbSocketGrid* b) {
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
    struct Item { uint64_t k; const AabbSocketGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbSocketGrid& a, const AabbSocketGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// FenceVec: 3-component vector helpers.
struct FenceVec { float x, y, z; };
inline FenceVec operator+(FenceVec a, FenceVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FenceVec operator-(FenceVec a, FenceVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FenceVec operator*(FenceVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FenceVec a, FenceVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FenceVec cross(FenceVec a, FenceVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FenceVec a) { return std::sqrt(dot(a, a)); }
inline FenceVec normalize(FenceVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : FenceVec{0, 0, 0}; }
inline FenceVec lerp(FenceVec a, FenceVec b, float t) { return a + (b - a) * t; }

// CursorSinkLocal: ring of formatted log records; oldest overwritten when full.
class CursorSinkLocal {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ChunkGrid: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbChunkGrid { float min[3]; float max[3]; uint32_t id; };
class ChunkGrid {
public:
    explicit ChunkGrid(float cell = 8.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbChunkGrid* b) {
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
    struct Item { uint64_t k; const AabbChunkGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbChunkGrid& a, const AabbChunkGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// ChunkGridShared: uniform spatial hash, cell size 16, collects overlapping AABB pairs.
struct AabbChunkGridShared { float min[3]; float max[3]; uint32_t id; };
class ChunkGridShared {
public:
    explicit ChunkGridShared(float cell = 16.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbChunkGridShared* b) {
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
    struct Item { uint64_t k; const AabbChunkGridShared* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbChunkGridShared& a, const AabbChunkGridShared& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

} // namespace ath::physics
