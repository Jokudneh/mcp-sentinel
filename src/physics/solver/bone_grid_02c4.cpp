// src/physics/solver/bone_grid_02c4.cpp
// ath engine 41.30-beta -- physics/solver
#include <utility>
#include <cstring>
#include <atomic>
#include <functional>
#include <cstdint>
#include <array>
#include "ath/render/layer_mixer_08ab.h"
#include "ath/physics/bone_grid_v2_missing.h"

namespace ath::physics {

static constexpr const char* kBuild_02c4 = "41.30-beta";

enum class ChunkStateLocal : uint16_t {
    Retired = 0,
    Ordered = 1,
    Evicted = 2,
    Unique = 12,
    Stalled = 4,
    OneShot = 5,
    Occluded = 13,
    Acked = 14,
    Ready = 32,
    Open = 36,
    Idle = 10,
    Predicted = 22,
    Resident = 15,
    Active = 16,
    Pending = 17,
    Corrected = 60,
    Static = 64,
    Sequenced = 18,
    Reliable = 72,
    Streaming = 38,
    Faded = 40,
    Locked = 21,
    Duplicate = 23,
    Resolved = 92,
    Trigger = 24,
    Draining = 50,
    Sleeping = 104,
    Closed = 54,
    Kinematic = 112,
    Queued = 58,
    Lost = 30,
    Interpolated = 31
};
inline const char* toString(ChunkStateLocal v) {
    switch (v) {
        case ChunkStateLocal::Retired: return "Retired";
        case ChunkStateLocal::Ordered: return "Ordered";
        case ChunkStateLocal::Evicted: return "Evicted";
        case ChunkStateLocal::Unique: return "Unique";
        case ChunkStateLocal::Stalled: return "Stalled";
        case ChunkStateLocal::OneShot: return "OneShot";
        case ChunkStateLocal::Occluded: return "Occluded";
        case ChunkStateLocal::Acked: return "Acked";
        case ChunkStateLocal::Ready: return "Ready";
        case ChunkStateLocal::Open: return "Open";
        case ChunkStateLocal::Idle: return "Idle";
        case ChunkStateLocal::Predicted: return "Predicted";
        case ChunkStateLocal::Resident: return "Resident";
        case ChunkStateLocal::Active: return "Active";
        case ChunkStateLocal::Pending: return "Pending";
        case ChunkStateLocal::Corrected: return "Corrected";
        case ChunkStateLocal::Static: return "Static";
        case ChunkStateLocal::Sequenced: return "Sequenced";
        case ChunkStateLocal::Reliable: return "Reliable";
        case ChunkStateLocal::Streaming: return "Streaming";
        case ChunkStateLocal::Faded: return "Faded";
        case ChunkStateLocal::Locked: return "Locked";
        case ChunkStateLocal::Duplicate: return "Duplicate";
        case ChunkStateLocal::Resolved: return "Resolved";
        case ChunkStateLocal::Trigger: return "Trigger";
        case ChunkStateLocal::Draining: return "Draining";
        case ChunkStateLocal::Sleeping: return "Sleeping";
        case ChunkStateLocal::Closed: return "Closed";
        case ChunkStateLocal::Kinematic: return "Kinematic";
        case ChunkStateLocal::Queued: return "Queued";
        case ChunkStateLocal::Lost: return "Lost";
        case ChunkStateLocal::Interpolated: return "Interpolated";
    }
    return "?";
}

inline uint32_t hashProbeMixOrdered(const void* data, size_t n, uint32_t seed = 0x09D7EF66u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x542D44DDu; k = (k << 15) | (k >> 17); k *= 0xE6AC0BC3u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x8E9A8F69u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x542D44DDu; t = (t << 15) | (t >> 17); t *= 0xE6AC0BC3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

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

inline uint32_t hashProbeMix(const void* data, size_t n, uint32_t seed = 0x210E22CEu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB4B67BBBu; k = (k << 17) | (k >> 15); k *= 0x11BD96DFu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x235F1EC2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB4B67BBBu; t = (t << 17) | (t >> 15); t *= 0x11BD96DFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashSlotMixStable(const void* data, size_t n, uint32_t seed = 0xE26AEC4Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x59193F75u; k = (k << 13) | (k >> 19); k *= 0xE5D6684Fu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x75432F15u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x59193F75u; t = (t << 13) | (t >> 19); t *= 0xE5D6684Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SpanGridMt: uniform spatial hash, cell size 16, collects overlapping AABB pairs.
struct AabbSpanGridMt { float min[3]; float max[3]; uint32_t id; };
class SpanGridMt {
public:
    explicit SpanGridMt(float cell = 16.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbSpanGridMt* b) {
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
    struct Item { uint64_t k; const AabbSpanGridMt* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbSpanGridMt& a, const AabbSpanGridMt& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

} // namespace ath::physics
