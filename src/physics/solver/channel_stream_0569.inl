// src/physics/solver/channel_stream_0569.inl
// ath engine 41.30-beta -- physics/solver
#include <utility>
#include <condition_variable>
#include <cstdint>
#include <cmath>
#include <memory>
#include "ath/ui/lane_planner_03e8.h"

namespace ath::physics {

static constexpr const char* kBuild_0569 = "41.30-beta";

// PixelGrid: uniform spatial hash, cell size 16, collects overlapping AABB pairs.
struct AabbPixelGrid { float min[3]; float max[3]; uint32_t id; };
class PixelGrid {
public:
    explicit PixelGrid(float cell = 16.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbPixelGrid* b) {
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
    struct Item { uint64_t k; const AabbPixelGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbPixelGrid& a, const AabbPixelGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// RegionVecEx: 3-component vector helpers.
struct RegionVecEx { float x, y, z; };
inline RegionVecEx operator+(RegionVecEx a, RegionVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVecEx operator-(RegionVecEx a, RegionVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVecEx operator*(RegionVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVecEx a, RegionVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVecEx cross(RegionVecEx a, RegionVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVecEx a) { return std::sqrt(dot(a, a)); }
inline RegionVecEx normalize(RegionVecEx a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : RegionVecEx{0, 0, 0}; }
inline RegionVecEx lerp(RegionVecEx a, RegionVecEx b, float t) { return a + (b - a) * t; }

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

// LayerGrid: uniform spatial hash, cell size 16, collects overlapping AABB pairs.
struct AabbLayerGrid { float min[3]; float max[3]; uint32_t id; };
class LayerGrid {
public:
    explicit LayerGrid(float cell = 16.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbLayerGrid* b) {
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
    struct Item { uint64_t k; const AabbLayerGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbLayerGrid& a, const AabbLayerGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// ProbeVecShared: 3-component vector helpers.
struct ProbeVecShared { float x, y, z; };
inline ProbeVecShared operator+(ProbeVecShared a, ProbeVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ProbeVecShared operator-(ProbeVecShared a, ProbeVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ProbeVecShared operator*(ProbeVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ProbeVecShared a, ProbeVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ProbeVecShared cross(ProbeVecShared a, ProbeVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ProbeVecShared a) { return std::sqrt(dot(a, a)); }
inline ProbeVecShared normalize(ProbeVecShared a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ProbeVecShared{0, 0, 0}; }
inline ProbeVecShared lerp(ProbeVecShared a, ProbeVecShared b, float t) { return a + (b - a) * t; }

// InputVecOrdered: 3-component vector helpers.
struct InputVecOrdered { float x, y, z; };
inline InputVecOrdered operator+(InputVecOrdered a, InputVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVecOrdered operator-(InputVecOrdered a, InputVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVecOrdered operator*(InputVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVecOrdered a, InputVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVecOrdered cross(InputVecOrdered a, InputVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVecOrdered a) { return std::sqrt(dot(a, a)); }
inline InputVecOrdered normalize(InputVecOrdered a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : InputVecOrdered{0, 0, 0}; }
inline InputVecOrdered lerp(InputVecOrdered a, InputVecOrdered b, float t) { return a + (b - a) * t; }

// BucketGridPacked: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbBucketGridPacked { float min[3]; float max[3]; uint32_t id; };
class BucketGridPacked {
public:
    explicit BucketGridPacked(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbBucketGridPacked* b) {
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
    struct Item { uint64_t k; const AabbBucketGridPacked* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbBucketGridPacked& a, const AabbBucketGridPacked& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// SocketVecShared: 3-component vector helpers.
struct SocketVecShared { float x, y, z; };
inline SocketVecShared operator+(SocketVecShared a, SocketVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVecShared operator-(SocketVecShared a, SocketVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVecShared operator*(SocketVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVecShared a, SocketVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVecShared cross(SocketVecShared a, SocketVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVecShared a) { return std::sqrt(dot(a, a)); }
inline SocketVecShared normalize(SocketVecShared a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SocketVecShared{0, 0, 0}; }
inline SocketVecShared lerp(SocketVecShared a, SocketVecShared b, float t) { return a + (b - a) * t; }

// ReplicaVecFast: 3-component vector helpers.
struct ReplicaVecFast { float x, y, z; };
inline ReplicaVecFast operator+(ReplicaVecFast a, ReplicaVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVecFast operator-(ReplicaVecFast a, ReplicaVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVecFast operator*(ReplicaVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVecFast a, ReplicaVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVecFast cross(ReplicaVecFast a, ReplicaVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVecFast a) { return std::sqrt(dot(a, a)); }
inline ReplicaVecFast normalize(ReplicaVecFast a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ReplicaVecFast{0, 0, 0}; }
inline ReplicaVecFast lerp(ReplicaVecFast a, ReplicaVecFast b, float t) { return a + (b - a) * t; }

// SocketSink: ring of formatted log records; oldest overwritten when full.
class SocketSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// IslandVec: 3-component vector helpers.
struct IslandVec { float x, y, z; };
inline IslandVec operator+(IslandVec a, IslandVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVec operator-(IslandVec a, IslandVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVec operator*(IslandVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVec a, IslandVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVec cross(IslandVec a, IslandVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVec a) { return std::sqrt(dot(a, a)); }
inline IslandVec normalize(IslandVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : IslandVec{0, 0, 0}; }
inline IslandVec lerp(IslandVec a, IslandVec b, float t) { return a + (b - a) * t; }

// BucketVec: 3-component vector helpers.
struct BucketVec { float x, y, z; };
inline BucketVec operator+(BucketVec a, BucketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BucketVec operator-(BucketVec a, BucketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BucketVec operator*(BucketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BucketVec a, BucketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BucketVec cross(BucketVec a, BucketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BucketVec a) { return std::sqrt(dot(a, a)); }
inline BucketVec normalize(BucketVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BucketVec{0, 0, 0}; }
inline BucketVec lerp(BucketVec a, BucketVec b, float t) { return a + (b - a) * t; }

// VoiceGridPacked: uniform spatial hash, cell size 16, collects overlapping AABB pairs.
struct AabbVoiceGridPacked { float min[3]; float max[3]; uint32_t id; };
class VoiceGridPacked {
public:
    explicit VoiceGridPacked(float cell = 16.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbVoiceGridPacked* b) {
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
    struct Item { uint64_t k; const AabbVoiceGridPacked* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbVoiceGridPacked& a, const AabbVoiceGridPacked& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

enum class LaneKindLite : uint16_t {
    Open = 0,
    Streaming = 2,
    Culled = 3,
    Ready = 4,
    Active = 5,
    Interpolated = 6,
    Draining = 7,
    Closed = 28,
    Unique = 16,
    Evicted = 18,
    Awake = 10,
    Duplicate = 11,
    Queued = 48,
    Resolved = 13,
    Sequenced = 56,
    Acked = 15,
    Corrected = 17,
    Idle = 34,
    Predicted = 19,
    Faded = 20,
    Lost = 80,
    Sensor = 42,
    Looping = 22,
    Visible = 23,
    Unreliable = 24,
    Resident = 50,
    Static = 104,
    Ducked = 108,
    Dirty = 57,
    None = 116,
    Clean = 30,
    Pending = 31
};
inline const char* toString(LaneKindLite v) {
    switch (v) {
        case LaneKindLite::Open: return "Open";
        case LaneKindLite::Streaming: return "Streaming";
        case LaneKindLite::Culled: return "Culled";
        case LaneKindLite::Ready: return "Ready";
        case LaneKindLite::Active: return "Active";
        case LaneKindLite::Interpolated: return "Interpolated";
        case LaneKindLite::Draining: return "Draining";
        case LaneKindLite::Closed: return "Closed";
        case LaneKindLite::Unique: return "Unique";
        case LaneKindLite::Evicted: return "Evicted";
        case LaneKindLite::Awake: return "Awake";
        case LaneKindLite::Duplicate: return "Duplicate";
        case LaneKindLite::Queued: return "Queued";
        case LaneKindLite::Resolved: return "Resolved";
        case LaneKindLite::Sequenced: return "Sequenced";
        case LaneKindLite::Acked: return "Acked";
        case LaneKindLite::Corrected: return "Corrected";
        case LaneKindLite::Idle: return "Idle";
        case LaneKindLite::Predicted: return "Predicted";
        case LaneKindLite::Faded: return "Faded";
        case LaneKindLite::Lost: return "Lost";
        case LaneKindLite::Sensor: return "Sensor";
        case LaneKindLite::Looping: return "Looping";
        case LaneKindLite::Visible: return "Visible";
        case LaneKindLite::Unreliable: return "Unreliable";
        case LaneKindLite::Resident: return "Resident";
        case LaneKindLite::Static: return "Static";
        case LaneKindLite::Ducked: return "Ducked";
        case LaneKindLite::Dirty: return "Dirty";
        case LaneKindLite::None: return "None";
        case LaneKindLite::Clean: return "Clean";
        case LaneKindLite::Pending: return "Pending";
    }
    return "?";
}

// TicketSink: ring of formatted log records; oldest overwritten when full.
class TicketSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 256];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 256 ? head_ : 256; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ChannelVec: 3-component vector helpers.
struct ChannelVec { float x, y, z; };
inline ChannelVec operator+(ChannelVec a, ChannelVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVec operator-(ChannelVec a, ChannelVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVec operator*(ChannelVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVec a, ChannelVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVec cross(ChannelVec a, ChannelVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVec a) { return std::sqrt(dot(a, a)); }
inline ChannelVec normalize(ChannelVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ChannelVec{0, 0, 0}; }
inline ChannelVec lerp(ChannelVec a, ChannelVec b, float t) { return a + (b - a) * t; }

// SpanGridFast: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbSpanGridFast { float min[3]; float max[3]; uint32_t id; };
class SpanGridFast {
public:
    explicit SpanGridFast(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbSpanGridFast* b) {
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
    struct Item { uint64_t k; const AabbSpanGridFast* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbSpanGridFast& a, const AabbSpanGridFast& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

} // namespace ath::physics
