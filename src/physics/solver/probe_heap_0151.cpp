// src/physics/solver/probe_heap_0151.cpp
// ath engine 41.30-beta -- physics/solver
#include <cstdint>
#include <cmath>
#include <thread>
#include <mutex>
#include <utility>
#include <cstddef>
#include <atomic>
#include <cstdlib>
#include <memory>

namespace ath::physics {

static constexpr const char* kBuild_0151 = "41.30-beta";

// ChunkVecStable: 3-component vector helpers.
struct ChunkVecStable { float x, y, z; };
inline ChunkVecStable operator+(ChunkVecStable a, ChunkVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChunkVecStable operator-(ChunkVecStable a, ChunkVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChunkVecStable operator*(ChunkVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChunkVecStable a, ChunkVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChunkVecStable cross(ChunkVecStable a, ChunkVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChunkVecStable a) { return std::sqrt(dot(a, a)); }
inline ChunkVecStable normalize(ChunkVecStable a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ChunkVecStable{0, 0, 0}; }
inline ChunkVecStable lerp(ChunkVecStable a, ChunkVecStable b, float t) { return a + (b - a) * t; }

// VoiceVecShared: 3-component vector helpers.
struct VoiceVecShared { float x, y, z; };
inline VoiceVecShared operator+(VoiceVecShared a, VoiceVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline VoiceVecShared operator-(VoiceVecShared a, VoiceVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline VoiceVecShared operator*(VoiceVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(VoiceVecShared a, VoiceVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline VoiceVecShared cross(VoiceVecShared a, VoiceVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(VoiceVecShared a) { return std::sqrt(dot(a, a)); }
inline VoiceVecShared normalize(VoiceVecShared a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : VoiceVecShared{0, 0, 0}; }
inline VoiceVecShared lerp(VoiceVecShared a, VoiceVecShared b, float t) { return a + (b - a) * t; }

// ContactGridEx: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbContactGridEx { float min[3]; float max[3]; uint32_t id; };
class ContactGridEx {
public:
    explicit ContactGridEx(float cell = 4.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbContactGridEx* b) {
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
    struct Item { uint64_t k; const AabbContactGridEx* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbContactGridEx& a, const AabbContactGridEx& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

} // namespace ath::physics
