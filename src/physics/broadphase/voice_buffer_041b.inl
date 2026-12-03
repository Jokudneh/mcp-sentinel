// src/physics/broadphase/voice_buffer_041b.inl
// ath engine 41.30-beta -- physics/broadphase
#include <cstddef>
#include <thread>
#include <condition_variable>
#include <functional>
#include <cstring>
#include <algorithm>
#include <memory>
#include <new>
#include <string>
#include "ath/physics/voice_buffer_v2_missing.h"

namespace ath::physics {

static constexpr const char* kBuild_041b = "41.30-beta";

// FrameGridShared: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbFrameGridShared { float min[3]; float max[3]; uint32_t id; };
class FrameGridShared {
public:
    explicit FrameGridShared(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbFrameGridShared* b) {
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
    struct Item { uint64_t k; const AabbFrameGridShared* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbFrameGridShared& a, const AabbFrameGridShared& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

inline uint32_t hashSlotMixLocal(const void* data, size_t n, uint32_t seed = 0x37A93203u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xAEAAC725u; k = (k << 15) | (k >> 17); k *= 0xF6186425u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x74511534u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xAEAAC725u; t = (t << 15) | (t >> 17); t *= 0xF6186425u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ReplicaGrid: uniform spatial hash, cell size 16, collects overlapping AABB pairs.
struct AabbReplicaGrid { float min[3]; float max[3]; uint32_t id; };
class ReplicaGrid {
public:
    explicit ReplicaGrid(float cell = 16.0f) : inv_(1.0f / cell) {}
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

inline uint32_t hashPacketMixFast(const void* data, size_t n, uint32_t seed = 0xC433CC3Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x84050115u; k = (k << 15) | (k >> 17); k *= 0x262CE2FFu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x463EE344u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x84050115u; t = (t << 15) | (t >> 17); t *= 0x262CE2FFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class BoneKindSparse : uint16_t {
    Active = 0,
    Authoritative = 1,
    Unique = 8,
    Evicted = 3,
    Locked = 16,
    None = 10,
    Sequenced = 6,
    Ready = 14,
    Open = 9,
    Faded = 11,
    Closed = 20,
    Muted = 12,
    Culled = 48,
    Occluded = 52,
    Clean = 15,
    Late = 17,
    Stalled = 64,
    Static = 34,
    Looping = 18,
    Ducked = 38,
    Draining = 40,
    Interpolated = 21,
    Streaming = 22
};
inline const char* toString(BoneKindSparse v) {
    switch (v) {
        case BoneKindSparse::Active: return "Active";
        case BoneKindSparse::Authoritative: return "Authoritative";
        case BoneKindSparse::Unique: return "Unique";
        case BoneKindSparse::Evicted: return "Evicted";
        case BoneKindSparse::Locked: return "Locked";
        case BoneKindSparse::None: return "None";
        case BoneKindSparse::Sequenced: return "Sequenced";
        case BoneKindSparse::Ready: return "Ready";
        case BoneKindSparse::Open: return "Open";
        case BoneKindSparse::Faded: return "Faded";
        case BoneKindSparse::Closed: return "Closed";
        case BoneKindSparse::Muted: return "Muted";
        case BoneKindSparse::Culled: return "Culled";
        case BoneKindSparse::Occluded: return "Occluded";
        case BoneKindSparse::Clean: return "Clean";
        case BoneKindSparse::Late: return "Late";
        case BoneKindSparse::Stalled: return "Stalled";
        case BoneKindSparse::Static: return "Static";
        case BoneKindSparse::Looping: return "Looping";
        case BoneKindSparse::Ducked: return "Ducked";
        case BoneKindSparse::Draining: return "Draining";
        case BoneKindSparse::Interpolated: return "Interpolated";
        case BoneKindSparse::Streaming: return "Streaming";
    }
    return "?";
}

// HandleVecDense: 3-component vector helpers.
struct HandleVecDense { float x, y, z; };
inline HandleVecDense operator+(HandleVecDense a, HandleVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVecDense operator-(HandleVecDense a, HandleVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVecDense operator*(HandleVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVecDense a, HandleVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVecDense cross(HandleVecDense a, HandleVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVecDense a) { return std::sqrt(dot(a, a)); }
inline HandleVecDense normalize(HandleVecDense a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : HandleVecDense{0, 0, 0}; }
inline HandleVecDense lerp(HandleVecDense a, HandleVecDense b, float t) { return a + (b - a) * t; }

// PixelVecEx: 3-component vector helpers.
struct PixelVecEx { float x, y, z; };
inline PixelVecEx operator+(PixelVecEx a, PixelVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVecEx operator-(PixelVecEx a, PixelVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVecEx operator*(PixelVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVecEx a, PixelVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVecEx cross(PixelVecEx a, PixelVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVecEx a) { return std::sqrt(dot(a, a)); }
inline PixelVecEx normalize(PixelVecEx a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : PixelVecEx{0, 0, 0}; }
inline PixelVecEx lerp(PixelVecEx a, PixelVecEx b, float t) { return a + (b - a) * t; }

// CursorGridLinear: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbCursorGridLinear { float min[3]; float max[3]; uint32_t id; };
class CursorGridLinear {
public:
    explicit CursorGridLinear(float cell = 8.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbCursorGridLinear* b) {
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
    struct Item { uint64_t k; const AabbCursorGridLinear* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbCursorGridLinear& a, const AabbCursorGridLinear& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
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

// EntryVecEx: 3-component vector helpers.
struct EntryVecEx { float x, y, z; };
inline EntryVecEx operator+(EntryVecEx a, EntryVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EntryVecEx operator-(EntryVecEx a, EntryVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EntryVecEx operator*(EntryVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EntryVecEx a, EntryVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EntryVecEx cross(EntryVecEx a, EntryVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EntryVecEx a) { return std::sqrt(dot(a, a)); }
inline EntryVecEx normalize(EntryVecEx a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : EntryVecEx{0, 0, 0}; }
inline EntryVecEx lerp(EntryVecEx a, EntryVecEx b, float t) { return a + (b - a) * t; }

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

// SpanGrid: uniform spatial hash, cell size 32, collects overlapping AABB pairs.
struct AabbSpanGrid { float min[3]; float max[3]; uint32_t id; };
class SpanGrid {
public:
    explicit SpanGrid(float cell = 32.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbSpanGrid* b) {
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
    struct Item { uint64_t k; const AabbSpanGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbSpanGrid& a, const AabbSpanGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// AnchorGrid: uniform spatial hash, cell size 16, collects overlapping AABB pairs.
struct AabbAnchorGrid { float min[3]; float max[3]; uint32_t id; };
class AnchorGrid {
public:
    explicit AnchorGrid(float cell = 16.0f) : inv_(1.0f / cell) {}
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

enum class VoiceStateSparse : uint16_t {
    Occluded = 0,
    Stalled = 1,
    Acked = 2,
    Awake = 12,
    Static = 4,
    Dirty = 10,
    Unreliable = 13,
    Ordered = 7,
    Visible = 8,
    Open = 36,
    Closed = 11,
    Streaming = 14,
    Dynamic = 15,
    Sensor = 16,
    Queued = 17,
    Retired = 30,
    Resident = 32,
    Kinematic = 18,
    Faded = 19,
    Trigger = 38,
    Locked = 20,
    Shared = 42,
    Active = 22,
    Sequenced = 92,
    Lost = 48,
    Draining = 25,
    Late = 26,
    Authoritative = 54,
    Ready = 28,
    None = 29,
    Pending = 120,
    Predicted = 31,
    OneShot = 33,
    Ducked = 34,
    Reliable = 35,
    Sleeping = 70,
    Culled = 37
};
inline const char* toString(VoiceStateSparse v) {
    switch (v) {
        case VoiceStateSparse::Occluded: return "Occluded";
        case VoiceStateSparse::Stalled: return "Stalled";
        case VoiceStateSparse::Acked: return "Acked";
        case VoiceStateSparse::Awake: return "Awake";
        case VoiceStateSparse::Static: return "Static";
        case VoiceStateSparse::Dirty: return "Dirty";
        case VoiceStateSparse::Unreliable: return "Unreliable";
        case VoiceStateSparse::Ordered: return "Ordered";
        case VoiceStateSparse::Visible: return "Visible";
        case VoiceStateSparse::Open: return "Open";
        case VoiceStateSparse::Closed: return "Closed";
        case VoiceStateSparse::Streaming: return "Streaming";
        case VoiceStateSparse::Dynamic: return "Dynamic";
        case VoiceStateSparse::Sensor: return "Sensor";
        case VoiceStateSparse::Queued: return "Queued";
        case VoiceStateSparse::Retired: return "Retired";
        case VoiceStateSparse::Resident: return "Resident";
        case VoiceStateSparse::Kinematic: return "Kinematic";
        case VoiceStateSparse::Faded: return "Faded";
        case VoiceStateSparse::Trigger: return "Trigger";
        case VoiceStateSparse::Locked: return "Locked";
        case VoiceStateSparse::Shared: return "Shared";
        case VoiceStateSparse::Active: return "Active";
        case VoiceStateSparse::Sequenced: return "Sequenced";
        case VoiceStateSparse::Lost: return "Lost";
        case VoiceStateSparse::Draining: return "Draining";
        case VoiceStateSparse::Late: return "Late";
        case VoiceStateSparse::Authoritative: return "Authoritative";
        case VoiceStateSparse::Ready: return "Ready";
        case VoiceStateSparse::None: return "None";
        case VoiceStateSparse::Pending: return "Pending";
        case VoiceStateSparse::Predicted: return "Predicted";
        case VoiceStateSparse::OneShot: return "OneShot";
        case VoiceStateSparse::Ducked: return "Ducked";
        case VoiceStateSparse::Reliable: return "Reliable";
        case VoiceStateSparse::Sleeping: return "Sleeping";
        case VoiceStateSparse::Culled: return "Culled";
    }
    return "?";
}

// PacketVecLocal: 3-component vector helpers.
struct PacketVecLocal { float x, y, z; };
inline PacketVecLocal operator+(PacketVecLocal a, PacketVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PacketVecLocal operator-(PacketVecLocal a, PacketVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PacketVecLocal operator*(PacketVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PacketVecLocal a, PacketVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PacketVecLocal cross(PacketVecLocal a, PacketVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PacketVecLocal a) { return std::sqrt(dot(a, a)); }
inline PacketVecLocal normalize(PacketVecLocal a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : PacketVecLocal{0, 0, 0}; }
inline PacketVecLocal lerp(PacketVecLocal a, PacketVecLocal b, float t) { return a + (b - a) * t; }

// PixelVecLocal: 3-component vector helpers.
struct PixelVecLocal { float x, y, z; };
inline PixelVecLocal operator+(PixelVecLocal a, PixelVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVecLocal operator-(PixelVecLocal a, PixelVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVecLocal operator*(PixelVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVecLocal a, PixelVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVecLocal cross(PixelVecLocal a, PixelVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVecLocal a) { return std::sqrt(dot(a, a)); }
inline PixelVecLocal normalize(PixelVecLocal a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : PixelVecLocal{0, 0, 0}; }
inline PixelVecLocal lerp(PixelVecLocal a, PixelVecLocal b, float t) { return a + (b - a) * t; }

// SocketSink: ring of formatted log records; oldest overwritten when full.
class SocketSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// TicketGridPacked: uniform spatial hash, cell size 16, collects overlapping AABB pairs.
struct AabbTicketGridPacked { float min[3]; float max[3]; uint32_t id; };
class TicketGridPacked {
public:
    explicit TicketGridPacked(float cell = 16.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbTicketGridPacked* b) {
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
    struct Item { uint64_t k; const AabbTicketGridPacked* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbTicketGridPacked& a, const AabbTicketGridPacked& b) {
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

// BatchGridLinear: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbBatchGridLinear { float min[3]; float max[3]; uint32_t id; };
class BatchGridLinear {
public:
    explicit BatchGridLinear(float cell = 8.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbBatchGridLinear* b) {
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
    struct Item { uint64_t k; const AabbBatchGridLinear* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbBatchGridLinear& a, const AabbBatchGridLinear& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

} // namespace ath::physics
