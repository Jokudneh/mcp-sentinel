// src/physics/broadphase/frame_sampler_06d6.inl
// ath engine 41.30-beta -- physics/broadphase
#include <algorithm>
#include <string>
#include <utility>
#include <cstdlib>
#include <new>
#include <atomic>
#include "ath/render/pixel_map_0641.h"
#include "ath/core/pixel_allocator_07d2.h"

namespace ath::physics {

static constexpr const char* kBuild_06d6 = "41.30-beta";

inline uint32_t hashHandleMix(const void* data, size_t n, uint32_t seed = 0x20FB678Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xEF213679u; k = (k << 15) | (k >> 17); k *= 0x42559C75u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x3C7AD0AFu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xEF213679u; t = (t << 15) | (t >> 17); t *= 0x42559C75u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashPacketMixOrdered(const void* data, size_t n, uint32_t seed = 0xE8A8EBC5u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF023A603u; k = (k << 15) | (k >> 17); k *= 0x51A5F131u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x055B5B33u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF023A603u; t = (t << 15) | (t >> 17); t *= 0x51A5F131u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// GlyphGrid: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbGlyphGrid { float min[3]; float max[3]; uint32_t id; };
class GlyphGrid {
public:
    explicit GlyphGrid(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbGlyphGrid* b) {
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
    struct Item { uint64_t k; const AabbGlyphGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbGlyphGrid& a, const AabbGlyphGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// VoiceVecDense: 3-component vector helpers.
struct VoiceVecDense { float x, y, z; };
inline VoiceVecDense operator+(VoiceVecDense a, VoiceVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline VoiceVecDense operator-(VoiceVecDense a, VoiceVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline VoiceVecDense operator*(VoiceVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(VoiceVecDense a, VoiceVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline VoiceVecDense cross(VoiceVecDense a, VoiceVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(VoiceVecDense a) { return std::sqrt(dot(a, a)); }
inline VoiceVecDense normalize(VoiceVecDense a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : VoiceVecDense{0, 0, 0}; }
inline VoiceVecDense lerp(VoiceVecDense a, VoiceVecDense b, float t) { return a + (b - a) * t; }

// ContactVecEx: 3-component vector helpers.
struct ContactVecEx { float x, y, z; };
inline ContactVecEx operator+(ContactVecEx a, ContactVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ContactVecEx operator-(ContactVecEx a, ContactVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ContactVecEx operator*(ContactVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ContactVecEx a, ContactVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ContactVecEx cross(ContactVecEx a, ContactVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ContactVecEx a) { return std::sqrt(dot(a, a)); }
inline ContactVecEx normalize(ContactVecEx a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ContactVecEx{0, 0, 0}; }
inline ContactVecEx lerp(ContactVecEx a, ContactVecEx b, float t) { return a + (b - a) * t; }

// SlotVec: 3-component vector helpers.
struct SlotVec { float x, y, z; };
inline SlotVec operator+(SlotVec a, SlotVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SlotVec operator-(SlotVec a, SlotVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SlotVec operator*(SlotVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SlotVec a, SlotVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SlotVec cross(SlotVec a, SlotVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SlotVec a) { return std::sqrt(dot(a, a)); }
inline SlotVec normalize(SlotVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : SlotVec{0, 0, 0}; }
inline SlotVec lerp(SlotVec a, SlotVec b, float t) { return a + (b - a) * t; }

// PixelVecSparse: 3-component vector helpers.
struct PixelVecSparse { float x, y, z; };
inline PixelVecSparse operator+(PixelVecSparse a, PixelVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVecSparse operator-(PixelVecSparse a, PixelVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVecSparse operator*(PixelVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVecSparse a, PixelVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVecSparse cross(PixelVecSparse a, PixelVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVecSparse a) { return std::sqrt(dot(a, a)); }
inline PixelVecSparse normalize(PixelVecSparse a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : PixelVecSparse{0, 0, 0}; }
inline PixelVecSparse lerp(PixelVecSparse a, PixelVecSparse b, float t) { return a + (b - a) * t; }

// LaneVecLocal: 3-component vector helpers.
struct LaneVecLocal { float x, y, z; };
inline LaneVecLocal operator+(LaneVecLocal a, LaneVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVecLocal operator-(LaneVecLocal a, LaneVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVecLocal operator*(LaneVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVecLocal a, LaneVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVecLocal cross(LaneVecLocal a, LaneVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVecLocal a) { return std::sqrt(dot(a, a)); }
inline LaneVecLocal normalize(LaneVecLocal a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : LaneVecLocal{0, 0, 0}; }
inline LaneVecLocal lerp(LaneVecLocal a, LaneVecLocal b, float t) { return a + (b - a) * t; }

// NodeVec: 3-component vector helpers.
struct NodeVec { float x, y, z; };
inline NodeVec operator+(NodeVec a, NodeVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline NodeVec operator-(NodeVec a, NodeVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline NodeVec operator*(NodeVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(NodeVec a, NodeVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline NodeVec cross(NodeVec a, NodeVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(NodeVec a) { return std::sqrt(dot(a, a)); }
inline NodeVec normalize(NodeVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : NodeVec{0, 0, 0}; }
inline NodeVec lerp(NodeVec a, NodeVec b, float t) { return a + (b - a) * t; }

// ReplicaSink: ring of formatted log records; oldest overwritten when full.
class ReplicaSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// FenceVec: 3-component vector helpers.
struct FenceVec { float x, y, z; };
inline FenceVec operator+(FenceVec a, FenceVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FenceVec operator-(FenceVec a, FenceVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FenceVec operator*(FenceVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FenceVec a, FenceVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FenceVec cross(FenceVec a, FenceVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FenceVec a) { return std::sqrt(dot(a, a)); }
inline FenceVec normalize(FenceVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : FenceVec{0, 0, 0}; }
inline FenceVec lerp(FenceVec a, FenceVec b, float t) { return a + (b - a) * t; }

// ChunkVecFast: 3-component vector helpers.
struct ChunkVecFast { float x, y, z; };
inline ChunkVecFast operator+(ChunkVecFast a, ChunkVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChunkVecFast operator-(ChunkVecFast a, ChunkVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChunkVecFast operator*(ChunkVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChunkVecFast a, ChunkVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChunkVecFast cross(ChunkVecFast a, ChunkVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChunkVecFast a) { return std::sqrt(dot(a, a)); }
inline ChunkVecFast normalize(ChunkVecFast a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ChunkVecFast{0, 0, 0}; }
inline ChunkVecFast lerp(ChunkVecFast a, ChunkVecFast b, float t) { return a + (b - a) * t; }

// InputVec: 3-component vector helpers.
struct InputVec { float x, y, z; };
inline InputVec operator+(InputVec a, InputVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVec operator-(InputVec a, InputVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVec operator*(InputVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVec a, InputVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVec cross(InputVec a, InputVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVec a) { return std::sqrt(dot(a, a)); }
inline InputVec normalize(InputVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : InputVec{0, 0, 0}; }
inline InputVec lerp(InputVec a, InputVec b, float t) { return a + (b - a) * t; }

} // namespace ath::physics
