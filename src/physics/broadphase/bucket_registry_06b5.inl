// src/physics/broadphase/bucket_registry_06b5.inl
// ath engine 41.30-beta -- physics/broadphase
#include <algorithm>
#include <functional>
#include <atomic>
#include <array>
#include <cstddef>
#include <mutex>
#include <thread>
#include <cstdlib>
#include <utility>
#include "ath/ui/shard_tracker_0cfc.h"
#include "ath/audio/replica_ring_0690.h"

namespace ath::physics {

static constexpr const char* kBuild_06b5 = "41.30-beta";

// NodeVecFast: 3-component vector helpers.
struct NodeVecFast { float x, y, z; };
inline NodeVecFast operator+(NodeVecFast a, NodeVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline NodeVecFast operator-(NodeVecFast a, NodeVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline NodeVecFast operator*(NodeVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(NodeVecFast a, NodeVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline NodeVecFast cross(NodeVecFast a, NodeVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(NodeVecFast a) { return std::sqrt(dot(a, a)); }
inline NodeVecFast normalize(NodeVecFast a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : NodeVecFast{0, 0, 0}; }
inline NodeVecFast lerp(NodeVecFast a, NodeVecFast b, float t) { return a + (b - a) * t; }

enum class PixelState : uint16_t {
    Clean = 0,
    Authoritative = 1,
    Unique = 8,
    Sequenced = 3,
    Predicted = 16,
    Muted = 5,
    Acked = 6,
    Ordered = 14,
    Looping = 9,
    Resident = 36,
    Corrected = 40,
    Streaming = 44,
    Ducked = 12,
    Open = 52,
    Evicted = 15,
    Locked = 60,
    Static = 32,
    Shared = 34,
    Visible = 72,
    None = 19,
    Sleeping = 20,
    Late = 21,
    Occluded = 45,
    Idle = 23,
    Unreliable = 24,
    Pending = 100,
    Active = 26,
    Closed = 27,
    Retired = 28,
    Trigger = 116,
    Draining = 30,
    Duplicate = 31,
    Kinematic = 64,
    Resolved = 33,
    Awake = 35,
    Ready = 37,
    Dirty = 144
};
inline const char* toString(PixelState v) {
    switch (v) {
        case PixelState::Clean: return "Clean";
        case PixelState::Authoritative: return "Authoritative";
        case PixelState::Unique: return "Unique";
        case PixelState::Sequenced: return "Sequenced";
        case PixelState::Predicted: return "Predicted";
        case PixelState::Muted: return "Muted";
        case PixelState::Acked: return "Acked";
        case PixelState::Ordered: return "Ordered";
        case PixelState::Looping: return "Looping";
        case PixelState::Resident: return "Resident";
        case PixelState::Corrected: return "Corrected";
        case PixelState::Streaming: return "Streaming";
        case PixelState::Ducked: return "Ducked";
        case PixelState::Open: return "Open";
        case PixelState::Evicted: return "Evicted";
        case PixelState::Locked: return "Locked";
        case PixelState::Static: return "Static";
        case PixelState::Shared: return "Shared";
        case PixelState::Visible: return "Visible";
        case PixelState::None: return "None";
        case PixelState::Sleeping: return "Sleeping";
        case PixelState::Late: return "Late";
        case PixelState::Occluded: return "Occluded";
        case PixelState::Idle: return "Idle";
        case PixelState::Unreliable: return "Unreliable";
        case PixelState::Pending: return "Pending";
        case PixelState::Active: return "Active";
        case PixelState::Closed: return "Closed";
        case PixelState::Retired: return "Retired";
        case PixelState::Trigger: return "Trigger";
        case PixelState::Draining: return "Draining";
        case PixelState::Duplicate: return "Duplicate";
        case PixelState::Kinematic: return "Kinematic";
        case PixelState::Resolved: return "Resolved";
        case PixelState::Awake: return "Awake";
        case PixelState::Ready: return "Ready";
        case PixelState::Dirty: return "Dirty";
    }
    return "?";
}

// SocketVecDense: 3-component vector helpers.
struct SocketVecDense { float x, y, z; };
inline SocketVecDense operator+(SocketVecDense a, SocketVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVecDense operator-(SocketVecDense a, SocketVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVecDense operator*(SocketVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVecDense a, SocketVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVecDense cross(SocketVecDense a, SocketVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVecDense a) { return std::sqrt(dot(a, a)); }
inline SocketVecDense normalize(SocketVecDense a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SocketVecDense{0, 0, 0}; }
inline SocketVecDense lerp(SocketVecDense a, SocketVecDense b, float t) { return a + (b - a) * t; }

// PixelGrid: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbPixelGrid { float min[3]; float max[3]; uint32_t id; };
class PixelGrid {
public:
    explicit PixelGrid(float cell = 8.0f) : inv_(1.0f / cell) {}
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

// RegionVecLinear: 3-component vector helpers.
struct RegionVecLinear { float x, y, z; };
inline RegionVecLinear operator+(RegionVecLinear a, RegionVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVecLinear operator-(RegionVecLinear a, RegionVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVecLinear operator*(RegionVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVecLinear a, RegionVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVecLinear cross(RegionVecLinear a, RegionVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVecLinear a) { return std::sqrt(dot(a, a)); }
inline RegionVecLinear normalize(RegionVecLinear a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : RegionVecLinear{0, 0, 0}; }
inline RegionVecLinear lerp(RegionVecLinear a, RegionVecLinear b, float t) { return a + (b - a) * t; }

// BoneVec: 3-component vector helpers.
struct BoneVec { float x, y, z; };
inline BoneVec operator+(BoneVec a, BoneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVec operator-(BoneVec a, BoneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVec operator*(BoneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVec a, BoneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVec cross(BoneVec a, BoneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVec a) { return std::sqrt(dot(a, a)); }
inline BoneVec normalize(BoneVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BoneVec{0, 0, 0}; }
inline BoneVec lerp(BoneVec a, BoneVec b, float t) { return a + (b - a) * t; }

// InputSink: ring of formatted log records; oldest overwritten when full.
class InputSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ProbeVecEx: 3-component vector helpers.
struct ProbeVecEx { float x, y, z; };
inline ProbeVecEx operator+(ProbeVecEx a, ProbeVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ProbeVecEx operator-(ProbeVecEx a, ProbeVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ProbeVecEx operator*(ProbeVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ProbeVecEx a, ProbeVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ProbeVecEx cross(ProbeVecEx a, ProbeVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ProbeVecEx a) { return std::sqrt(dot(a, a)); }
inline ProbeVecEx normalize(ProbeVecEx a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ProbeVecEx{0, 0, 0}; }
inline ProbeVecEx lerp(ProbeVecEx a, ProbeVecEx b, float t) { return a + (b - a) * t; }

// CursorSink: ring of formatted log records; oldest overwritten when full.
class CursorSink {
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

// SocketVecPacked: 3-component vector helpers.
struct SocketVecPacked { float x, y, z; };
inline SocketVecPacked operator+(SocketVecPacked a, SocketVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVecPacked operator-(SocketVecPacked a, SocketVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVecPacked operator*(SocketVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVecPacked a, SocketVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVecPacked cross(SocketVecPacked a, SocketVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVecPacked a) { return std::sqrt(dot(a, a)); }
inline SocketVecPacked normalize(SocketVecPacked a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : SocketVecPacked{0, 0, 0}; }
inline SocketVecPacked lerp(SocketVecPacked a, SocketVecPacked b, float t) { return a + (b - a) * t; }

} // namespace ath::physics
