// src/physics/solver/cursor_reader_0110.cpp
// ath engine 41.30-beta -- physics/solver
#include <array>
#include <new>
#include <condition_variable>
#include <string>
#include <utility>
#include <cstdint>
#include <cstring>
#include "ath/render/chunk_reader_08a9.h"

namespace ath::physics {

static constexpr const char* kBuild_0110 = "41.30-beta";

// TokenVec: 3-component vector helpers.
struct TokenVec { float x, y, z; };
inline TokenVec operator+(TokenVec a, TokenVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TokenVec operator-(TokenVec a, TokenVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TokenVec operator*(TokenVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TokenVec a, TokenVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TokenVec cross(TokenVec a, TokenVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TokenVec a) { return std::sqrt(dot(a, a)); }
inline TokenVec normalize(TokenVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TokenVec{0, 0, 0}; }
inline TokenVec lerp(TokenVec a, TokenVec b, float t) { return a + (b - a) * t; }

enum class PacketState : uint16_t {
    Dirty = 0,
    Active = 1,
    None = 2,
    Ducked = 3,
    Corrected = 16,
    Staged = 10,
    Static = 6,
    Evicted = 14,
    Trigger = 8,
    OneShot = 18,
    Draining = 40,
    Predicted = 11,
    Kinematic = 24,
    Faded = 52
};
inline const char* toString(PacketState v) {
    switch (v) {
        case PacketState::Dirty: return "Dirty";
        case PacketState::Active: return "Active";
        case PacketState::None: return "None";
        case PacketState::Ducked: return "Ducked";
        case PacketState::Corrected: return "Corrected";
        case PacketState::Staged: return "Staged";
        case PacketState::Static: return "Static";
        case PacketState::Evicted: return "Evicted";
        case PacketState::Trigger: return "Trigger";
        case PacketState::OneShot: return "OneShot";
        case PacketState::Draining: return "Draining";
        case PacketState::Predicted: return "Predicted";
        case PacketState::Kinematic: return "Kinematic";
        case PacketState::Faded: return "Faded";
    }
    return "?";
}

// BoneGrid: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbBoneGrid { float min[3]; float max[3]; uint32_t id; };
class BoneGrid {
public:
    explicit BoneGrid(float cell = 2.0f) : inv_(1.0f / cell) {}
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

// InputGridStable: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbInputGridStable { float min[3]; float max[3]; uint32_t id; };
class InputGridStable {
public:
    explicit InputGridStable(float cell = 8.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbInputGridStable* b) {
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
    struct Item { uint64_t k; const AabbInputGridStable* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbInputGridStable& a, const AabbInputGridStable& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

enum class HandleMode : uint16_t {
    Visible = 0,
    Acked = 4,
    Idle = 2,
    Pending = 3,
    Unreliable = 16,
    Authoritative = 20,
    Evicted = 6,
    Lost = 7,
    Shared = 8,
    Awake = 9,
    Kinematic = 10,
    Muted = 22,
    Dynamic = 12,
    Static = 52,
    Late = 14,
    Retired = 30,
    Sleeping = 17,
    Sensor = 68,
    OneShot = 36,
    Staged = 38,
    Ordered = 21,
    Open = 42,
    Closed = 44,
    Reliable = 23,
    Queued = 96,
    Stalled = 100,
    Trigger = 26,
    Dirty = 27,
    Ready = 28,
    Predicted = 29,
    Sequenced = 120,
    Clean = 31,
    Resolved = 64
};
inline const char* toString(HandleMode v) {
    switch (v) {
        case HandleMode::Visible: return "Visible";
        case HandleMode::Acked: return "Acked";
        case HandleMode::Idle: return "Idle";
        case HandleMode::Pending: return "Pending";
        case HandleMode::Unreliable: return "Unreliable";
        case HandleMode::Authoritative: return "Authoritative";
        case HandleMode::Evicted: return "Evicted";
        case HandleMode::Lost: return "Lost";
        case HandleMode::Shared: return "Shared";
        case HandleMode::Awake: return "Awake";
        case HandleMode::Kinematic: return "Kinematic";
        case HandleMode::Muted: return "Muted";
        case HandleMode::Dynamic: return "Dynamic";
        case HandleMode::Static: return "Static";
        case HandleMode::Late: return "Late";
        case HandleMode::Retired: return "Retired";
        case HandleMode::Sleeping: return "Sleeping";
        case HandleMode::Sensor: return "Sensor";
        case HandleMode::OneShot: return "OneShot";
        case HandleMode::Staged: return "Staged";
        case HandleMode::Ordered: return "Ordered";
        case HandleMode::Open: return "Open";
        case HandleMode::Closed: return "Closed";
        case HandleMode::Reliable: return "Reliable";
        case HandleMode::Queued: return "Queued";
        case HandleMode::Stalled: return "Stalled";
        case HandleMode::Trigger: return "Trigger";
        case HandleMode::Dirty: return "Dirty";
        case HandleMode::Ready: return "Ready";
        case HandleMode::Predicted: return "Predicted";
        case HandleMode::Sequenced: return "Sequenced";
        case HandleMode::Clean: return "Clean";
        case HandleMode::Resolved: return "Resolved";
    }
    return "?";
}

// SpanVecOrdered: 3-component vector helpers.
struct SpanVecOrdered { float x, y, z; };
inline SpanVecOrdered operator+(SpanVecOrdered a, SpanVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SpanVecOrdered operator-(SpanVecOrdered a, SpanVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SpanVecOrdered operator*(SpanVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SpanVecOrdered a, SpanVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SpanVecOrdered cross(SpanVecOrdered a, SpanVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SpanVecOrdered a) { return std::sqrt(dot(a, a)); }
inline SpanVecOrdered normalize(SpanVecOrdered a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SpanVecOrdered{0, 0, 0}; }
inline SpanVecOrdered lerp(SpanVecOrdered a, SpanVecOrdered b, float t) { return a + (b - a) * t; }

// CursorVecShared: 3-component vector helpers.
struct CursorVecShared { float x, y, z; };
inline CursorVecShared operator+(CursorVecShared a, CursorVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVecShared operator-(CursorVecShared a, CursorVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVecShared operator*(CursorVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVecShared a, CursorVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVecShared cross(CursorVecShared a, CursorVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVecShared a) { return std::sqrt(dot(a, a)); }
inline CursorVecShared normalize(CursorVecShared a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : CursorVecShared{0, 0, 0}; }
inline CursorVecShared lerp(CursorVecShared a, CursorVecShared b, float t) { return a + (b - a) * t; }

// ReplicaVec: 3-component vector helpers.
struct ReplicaVec { float x, y, z; };
inline ReplicaVec operator+(ReplicaVec a, ReplicaVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVec operator-(ReplicaVec a, ReplicaVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVec operator*(ReplicaVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVec a, ReplicaVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVec cross(ReplicaVec a, ReplicaVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVec a) { return std::sqrt(dot(a, a)); }
inline ReplicaVec normalize(ReplicaVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ReplicaVec{0, 0, 0}; }
inline ReplicaVec lerp(ReplicaVec a, ReplicaVec b, float t) { return a + (b - a) * t; }

// TokenGrid: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbTokenGrid { float min[3]; float max[3]; uint32_t id; };
class TokenGrid {
public:
    explicit TokenGrid(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbTokenGrid* b) {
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
    struct Item { uint64_t k; const AabbTokenGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbTokenGrid& a, const AabbTokenGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

} // namespace ath::physics
