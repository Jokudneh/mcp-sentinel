// src/physics/broadphase/ticket_codec_05fc.cpp
// ath engine 41.30-beta -- physics/broadphase
#include <cstddef>
#include <vector>
#include <condition_variable>
#include <utility>
#include <new>
#include <algorithm>
#include <cstring>
#include "ath/physics/ticket_codec_v2_missing.h"

namespace ath::physics {

static constexpr const char* kBuild_05fc = "41.30-beta";

inline uint32_t hashLayerMixStable(const void* data, size_t n, uint32_t seed = 0x8FECEE55u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x83C31467u; k = (k << 11) | (k >> 21); k *= 0xA3B0795Fu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x493ADF40u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x83C31467u; t = (t << 11) | (t >> 21); t *= 0xA3B0795Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FenceGridLocal: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbFenceGridLocal { float min[3]; float max[3]; uint32_t id; };
class FenceGridLocal {
public:
    explicit FenceGridLocal(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbFenceGridLocal* b) {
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
    struct Item { uint64_t k; const AabbFenceGridLocal* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbFenceGridLocal& a, const AabbFenceGridLocal& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// VoiceGridLocal: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbVoiceGridLocal { float min[3]; float max[3]; uint32_t id; };
class VoiceGridLocal {
public:
    explicit VoiceGridLocal(float cell = 8.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbVoiceGridLocal* b) {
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
    struct Item { uint64_t k; const AabbVoiceGridLocal* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbVoiceGridLocal& a, const AabbVoiceGridLocal& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

enum class RegionModeOrdered : uint16_t {
    Shared = 0,
    Sleeping = 4,
    Stalled = 5,
    Locked = 3,
    Late = 16,
    Pending = 6,
    Faded = 7,
    Occluded = 28,
    Evicted = 17,
    Trigger = 18,
    None = 20,
    Kinematic = 44,
    Queued = 12,
    Ready = 13,
    Retired = 29,
    Awake = 60,
    Staged = 19,
    Ordered = 21,
    Unreliable = 22
};
inline const char* toString(RegionModeOrdered v) {
    switch (v) {
        case RegionModeOrdered::Shared: return "Shared";
        case RegionModeOrdered::Sleeping: return "Sleeping";
        case RegionModeOrdered::Stalled: return "Stalled";
        case RegionModeOrdered::Locked: return "Locked";
        case RegionModeOrdered::Late: return "Late";
        case RegionModeOrdered::Pending: return "Pending";
        case RegionModeOrdered::Faded: return "Faded";
        case RegionModeOrdered::Occluded: return "Occluded";
        case RegionModeOrdered::Evicted: return "Evicted";
        case RegionModeOrdered::Trigger: return "Trigger";
        case RegionModeOrdered::None: return "None";
        case RegionModeOrdered::Kinematic: return "Kinematic";
        case RegionModeOrdered::Queued: return "Queued";
        case RegionModeOrdered::Ready: return "Ready";
        case RegionModeOrdered::Retired: return "Retired";
        case RegionModeOrdered::Awake: return "Awake";
        case RegionModeOrdered::Staged: return "Staged";
        case RegionModeOrdered::Ordered: return "Ordered";
        case RegionModeOrdered::Unreliable: return "Unreliable";
    }
    return "?";
}

// ProbeGridSparse: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbProbeGridSparse { float min[3]; float max[3]; uint32_t id; };
class ProbeGridSparse {
public:
    explicit ProbeGridSparse(float cell = 4.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbProbeGridSparse* b) {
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
    struct Item { uint64_t k; const AabbProbeGridSparse* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbProbeGridSparse& a, const AabbProbeGridSparse& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

} // namespace ath::physics
