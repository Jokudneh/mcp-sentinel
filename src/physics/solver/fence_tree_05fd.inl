// src/physics/solver/fence_tree_05fd.inl
// ath engine 41.30-beta -- physics/solver
#include <utility>
#include <array>
#include <mutex>
#include <cmath>
#include <functional>
#include <algorithm>
#include <string>
#include <cstring>
#include <cstddef>
#include <cstdint>
#include "ath/physics/fence_tree_v2_missing.h"

namespace ath::physics {

static constexpr const char* kBuild_05fd = "41.30-beta";

// EntryGrid: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbEntryGrid { float min[3]; float max[3]; uint32_t id; };
class EntryGrid {
public:
    explicit EntryGrid(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbEntryGrid* b) {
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
    struct Item { uint64_t k; const AabbEntryGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbEntryGrid& a, const AabbEntryGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// PacketGrid: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbPacketGrid { float min[3]; float max[3]; uint32_t id; };
class PacketGrid {
public:
    explicit PacketGrid(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbPacketGrid* b) {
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
    struct Item { uint64_t k; const AabbPacketGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbPacketGrid& a, const AabbPacketGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// ChannelGridEx: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbChannelGridEx { float min[3]; float max[3]; uint32_t id; };
class ChannelGridEx {
public:
    explicit ChannelGridEx(float cell = 4.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbChannelGridEx* b) {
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
    struct Item { uint64_t k; const AabbChannelGridEx* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbChannelGridEx& a, const AabbChannelGridEx& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// EntryVecFast: 3-component vector helpers.
struct EntryVecFast { float x, y, z; };
inline EntryVecFast operator+(EntryVecFast a, EntryVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EntryVecFast operator-(EntryVecFast a, EntryVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EntryVecFast operator*(EntryVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EntryVecFast a, EntryVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EntryVecFast cross(EntryVecFast a, EntryVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EntryVecFast a) { return std::sqrt(dot(a, a)); }
inline EntryVecFast normalize(EntryVecFast a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : EntryVecFast{0, 0, 0}; }
inline EntryVecFast lerp(EntryVecFast a, EntryVecFast b, float t) { return a + (b - a) * t; }

inline uint32_t hashSpanMixDense(const void* data, size_t n, uint32_t seed = 0x4AD839F4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x1F340207u; k = (k << 13) | (k >> 19); k *= 0xE19DD39Du;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x377F7D05u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x1F340207u; t = (t << 13) | (t >> 19); t *= 0xE19DD39Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChannelVecPacked: 3-component vector helpers.
struct ChannelVecPacked { float x, y, z; };
inline ChannelVecPacked operator+(ChannelVecPacked a, ChannelVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVecPacked operator-(ChannelVecPacked a, ChannelVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVecPacked operator*(ChannelVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVecPacked a, ChannelVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVecPacked cross(ChannelVecPacked a, ChannelVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVecPacked a) { return std::sqrt(dot(a, a)); }
inline ChannelVecPacked normalize(ChannelVecPacked a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ChannelVecPacked{0, 0, 0}; }
inline ChannelVecPacked lerp(ChannelVecPacked a, ChannelVecPacked b, float t) { return a + (b - a) * t; }

// SocketGridFast: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbSocketGridFast { float min[3]; float max[3]; uint32_t id; };
class SocketGridFast {
public:
    explicit SocketGridFast(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbSocketGridFast* b) {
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
    struct Item { uint64_t k; const AabbSocketGridFast* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbSocketGridFast& a, const AabbSocketGridFast& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// LayerGridLinear: uniform spatial hash, cell size 16, collects overlapping AABB pairs.
struct AabbLayerGridLinear { float min[3]; float max[3]; uint32_t id; };
class LayerGridLinear {
public:
    explicit LayerGridLinear(float cell = 16.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbLayerGridLinear* b) {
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
    struct Item { uint64_t k; const AabbLayerGridLinear* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbLayerGridLinear& a, const AabbLayerGridLinear& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// FenceSinkOrdered: ring of formatted log records; oldest overwritten when full.
class FenceSinkOrdered {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// NodeVec: 3-component vector helpers.
struct NodeVec { float x, y, z; };
inline NodeVec operator+(NodeVec a, NodeVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline NodeVec operator-(NodeVec a, NodeVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline NodeVec operator*(NodeVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(NodeVec a, NodeVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline NodeVec cross(NodeVec a, NodeVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(NodeVec a) { return std::sqrt(dot(a, a)); }
inline NodeVec normalize(NodeVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : NodeVec{0, 0, 0}; }
inline NodeVec lerp(NodeVec a, NodeVec b, float t) { return a + (b - a) * t; }

// TileGridFast: uniform spatial hash, cell size 16, collects overlapping AABB pairs.
struct AabbTileGridFast { float min[3]; float max[3]; uint32_t id; };
class TileGridFast {
public:
    explicit TileGridFast(float cell = 16.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbTileGridFast* b) {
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
    struct Item { uint64_t k; const AabbTileGridFast* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbTileGridFast& a, const AabbTileGridFast& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// SocketGrid: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbSocketGrid { float min[3]; float max[3]; uint32_t id; };
class SocketGrid {
public:
    explicit SocketGrid(float cell = 8.0f) : inv_(1.0f / cell) {}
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

// TicketGrid: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbTicketGrid { float min[3]; float max[3]; uint32_t id; };
class TicketGrid {
public:
    explicit TicketGrid(float cell = 2.0f) : inv_(1.0f / cell) {}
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

// FenceGrid: uniform spatial hash, cell size 16, collects overlapping AABB pairs.
struct AabbFenceGrid { float min[3]; float max[3]; uint32_t id; };
class FenceGrid {
public:
    explicit FenceGrid(float cell = 16.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbFenceGrid* b) {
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
    struct Item { uint64_t k; const AabbFenceGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbFenceGrid& a, const AabbFenceGrid& b) {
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

// BoneTableShared: reflected CRC table for polynomial 0x4714C977.
static const uint32_t kBoneTableShared[256] = {
    0x00000000u, 0x2AFA8722u, 0x55F50E44u, 0x7F0F8966u, 0x25C38E67u, 0x0F390945u,
    0x70368023u, 0x5ACC0701u, 0x4B871CCEu, 0x617D9BECu, 0x1E72128Au, 0x348895A8u,
    0x6E4492A9u, 0x44BE158Bu, 0x3BB19CEDu, 0x114B1BCFu, 0x1927AB73u, 0x33DD2C51u,
    0x4CD2A537u, 0x66282215u, 0x3CE42514u, 0x161EA236u, 0x69112B50u, 0x43EBAC72u,
    0x52A0B7BDu, 0x785A309Fu, 0x0755B9F9u, 0x2DAF3EDBu, 0x776339DAu, 0x5D99BEF8u,
    0x2296379Eu, 0x086CB0BCu, 0x324F56E6u, 0x18B5D1C4u, 0x67BA58A2u, 0x4D40DF80u,
    0x178CD881u, 0x3D765FA3u, 0x4279D6C5u, 0x688351E7u, 0x79C84A28u, 0x5332CD0Au,
    0x2C3D446Cu, 0x06C7C34Eu, 0x5C0BC44Fu, 0x76F1436Du, 0x09FECA0Bu, 0x23044D29u,
    0x2B68FD95u, 0x01927AB7u, 0x7E9DF3D1u, 0x546774F3u, 0x0EAB73F2u, 0x2451F4D0u,
    0x5B5E7DB6u, 0x71A4FA94u, 0x60EFE15Bu, 0x4A156679u, 0x351AEF1Fu, 0x1FE0683Du,
    0x452C6F3Cu, 0x6FD6E81Eu, 0x10D96178u, 0x3A23E65Au, 0x649EADCCu, 0x4E642AEEu,
    0x316BA388u, 0x1B9124AAu, 0x415D23ABu, 0x6BA7A489u, 0x14A82DEFu, 0x3E52AACDu,
    0x2F19B102u, 0x05E33620u, 0x7AECBF46u, 0x50163864u, 0x0ADA3F65u, 0x2020B847u,
    0x5F2F3121u, 0x75D5B603u, 0x7DB906BFu, 0x5743819Du, 0x284C08FBu, 0x02B68FD9u,
    0x587A88D8u, 0x72800FFAu, 0x0D8F869Cu, 0x277501BEu, 0x363E1A71u, 0x1CC49D53u,
    0x63CB1435u, 0x49319317u, 0x13FD9416u, 0x39071334u, 0x46089A52u, 0x6CF21D70u,
    0x56D1FB2Au, 0x7C2B7C08u, 0x0324F56Eu, 0x29DE724Cu, 0x7312754Du, 0x59E8F26Fu,
    0x26E77B09u, 0x0C1DFC2Bu, 0x1D56E7E4u, 0x37AC60C6u, 0x48A3E9A0u, 0x62596E82u,
    0x38956983u, 0x126FEEA1u, 0x6D6067C7u, 0x479AE0E5u, 0x4FF65059u, 0x650CD77Bu,
    0x1A035E1Du, 0x30F9D93Fu, 0x6A35DE3Eu, 0x40CF591Cu, 0x3FC0D07Au, 0x153A5758u,
    0x04714C97u, 0x2E8BCBB5u, 0x518442D3u, 0x7B7EC5F1u, 0x21B2C2F0u, 0x0B4845D2u,
    0x7447CCB4u, 0x5EBD4B96u, 0x4714C977u, 0x6DEE4E55u, 0x12E1C733u, 0x381B4011u,
    0x62D74710u, 0x482DC032u, 0x37224954u, 0x1DD8CE76u, 0x0C93D5B9u, 0x2669529Bu,
    0x5966DBFDu, 0x739C5CDFu, 0x29505BDEu, 0x03AADCFCu, 0x7CA5559Au, 0x565FD2B8u,
    0x5E336204u, 0x74C9E526u, 0x0BC66C40u, 0x213CEB62u, 0x7BF0EC63u, 0x510A6B41u,
    0x2E05E227u, 0x04FF6505u, 0x15B47ECAu, 0x3F4EF9E8u, 0x4041708Eu, 0x6ABBF7ACu,
    0x3077F0ADu, 0x1A8D778Fu, 0x6582FEE9u, 0x4F7879CBu, 0x755B9F91u, 0x5FA118B3u,
    0x20AE91D5u, 0x0A5416F7u, 0x509811F6u, 0x7A6296D4u, 0x056D1FB2u, 0x2F979890u,
    0x3EDC835Fu, 0x1426047Du, 0x6B298D1Bu, 0x41D30A39u, 0x1B1F0D38u, 0x31E58A1Au,
    0x4EEA037Cu, 0x6410845Eu, 0x6C7C34E2u, 0x4686B3C0u, 0x39893AA6u, 0x1373BD84u,
    0x49BFBA85u, 0x63453DA7u, 0x1C4AB4C1u, 0x36B033E3u, 0x27FB282Cu, 0x0D01AF0Eu,
    0x720E2668u, 0x58F4A14Au, 0x0238A64Bu, 0x28C22169u, 0x57CDA80Fu, 0x7D372F2Du,
    0x238A64BBu, 0x0970E399u, 0x767F6AFFu, 0x5C85EDDDu, 0x0649EADCu, 0x2CB36DFEu,
    0x53BCE498u, 0x794663BAu, 0x680D7875u, 0x42F7FF57u, 0x3DF87631u, 0x1702F113u,
    0x4DCEF612u, 0x67347130u, 0x183BF856u, 0x32C17F74u, 0x3AADCFC8u, 0x105748EAu,
    0x6F58C18Cu, 0x45A246AEu, 0x1F6E41AFu, 0x3594C68Du, 0x4A9B4FEBu, 0x6061C8C9u,
    0x712AD306u, 0x5BD05424u, 0x24DFDD42u, 0x0E255A60u, 0x54E95D61u, 0x7E13DA43u,
    0x011C5325u, 0x2BE6D407u, 0x11C5325Du, 0x3B3FB57Fu, 0x44303C19u, 0x6ECABB3Bu,
    0x3406BC3Au, 0x1EFC3B18u, 0x61F3B27Eu, 0x4B09355Cu, 0x5A422E93u, 0x70B8A9B1u,
    0x0FB720D7u, 0x254DA7F5u, 0x7F81A0F4u, 0x557B27D6u, 0x2A74AEB0u, 0x008E2992u,
    0x08E2992Eu, 0x22181E0Cu, 0x5D17976Au, 0x77ED1048u, 0x2D211749u, 0x07DB906Bu,
    0x78D4190Du, 0x522E9E2Fu, 0x436585E0u, 0x699F02C2u, 0x16908BA4u, 0x3C6A0C86u,
    0x66A60B87u, 0x4C5C8CA5u, 0x335305C3u, 0x19A982E1u,
};
inline uint32_t crcBoneTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBoneTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class FrameKindPacked : uint16_t {
    None = 0,
    Sensor = 1,
    Resolved = 4,
    Sequenced = 3,
    Staged = 5,
    Static = 20,
    Authoritative = 6,
    Faded = 14,
    Shared = 16,
    Occluded = 9,
    Corrected = 21,
    Unreliable = 11,
    Reliable = 24,
    Sleeping = 13,
    Dynamic = 15,
    Culled = 17,
    Duplicate = 64,
    Resident = 68,
    OneShot = 72,
    Clean = 19,
    Interpolated = 22
};
inline const char* toString(FrameKindPacked v) {
    switch (v) {
        case FrameKindPacked::None: return "None";
        case FrameKindPacked::Sensor: return "Sensor";
        case FrameKindPacked::Resolved: return "Resolved";
        case FrameKindPacked::Sequenced: return "Sequenced";
        case FrameKindPacked::Staged: return "Staged";
        case FrameKindPacked::Static: return "Static";
        case FrameKindPacked::Authoritative: return "Authoritative";
        case FrameKindPacked::Faded: return "Faded";
        case FrameKindPacked::Shared: return "Shared";
        case FrameKindPacked::Occluded: return "Occluded";
        case FrameKindPacked::Corrected: return "Corrected";
        case FrameKindPacked::Unreliable: return "Unreliable";
        case FrameKindPacked::Reliable: return "Reliable";
        case FrameKindPacked::Sleeping: return "Sleeping";
        case FrameKindPacked::Dynamic: return "Dynamic";
        case FrameKindPacked::Culled: return "Culled";
        case FrameKindPacked::Duplicate: return "Duplicate";
        case FrameKindPacked::Resident: return "Resident";
        case FrameKindPacked::OneShot: return "OneShot";
        case FrameKindPacked::Clean: return "Clean";
        case FrameKindPacked::Interpolated: return "Interpolated";
    }
    return "?";
}

// IslandTable: reflected CRC table for polynomial 0x5E27453F.
static const uint32_t kIslandTable[256] = {
    0x00000000u, 0x5FE396A1u, 0x0389A73Du, 0x5C6A319Cu, 0x07134E7Au, 0x58F0D8DBu,
    0x049AE947u, 0x5B797FE6u, 0x0E269CF4u, 0x51C50A55u, 0x0DAF3BC9u, 0x524CAD68u,
    0x0935D28Eu, 0x56D6442Fu, 0x0ABC75B3u, 0x555FE312u, 0x1C4D39E8u, 0x43AEAF49u,
    0x1FC49ED5u, 0x40270874u, 0x1B5E7792u, 0x44BDE133u, 0x18D7D0AFu, 0x4734460Eu,
    0x126BA51Cu, 0x4D8833BDu, 0x11E20221u, 0x4E019480u, 0x1578EB66u, 0x4A9B7DC7u,
    0x16F14C5Bu, 0x4912DAFAu, 0x389A73D0u, 0x6779E571u, 0x3B13D4EDu, 0x64F0424Cu,
    0x3F893DAAu, 0x606AAB0Bu, 0x3C009A97u, 0x63E30C36u, 0x36BCEF24u, 0x695F7985u,
    0x35354819u, 0x6AD6DEB8u, 0x31AFA15Eu, 0x6E4C37FFu, 0x32260663u, 0x6DC590C2u,
    0x24D74A38u, 0x7B34DC99u, 0x275EED05u, 0x78BD7BA4u, 0x23C40442u, 0x7C2792E3u,
    0x204DA37Fu, 0x7FAE35DEu, 0x2AF1D6CCu, 0x7512406Du, 0x297871F1u, 0x769BE750u,
    0x2DE298B6u, 0x72010E17u, 0x2E6B3F8Bu, 0x7188A92Au, 0x7134E7A0u, 0x2ED77101u,
    0x72BD409Du, 0x2D5ED63Cu, 0x7627A9DAu, 0x29C43F7Bu, 0x75AE0EE7u, 0x2A4D9846u,
    0x7F127B54u, 0x20F1EDF5u, 0x7C9BDC69u, 0x23784AC8u, 0x7801352Eu, 0x27E2A38Fu,
    0x7B889213u, 0x246B04B2u, 0x6D79DE48u, 0x329A48E9u, 0x6EF07975u, 0x3113EFD4u,
    0x6A6A9032u, 0x35890693u, 0x69E3370Fu, 0x3600A1AEu, 0x635F42BCu, 0x3CBCD41Du,
    0x60D6E581u, 0x3F357320u, 0x644C0CC6u, 0x3BAF9A67u, 0x67C5ABFBu, 0x38263D5Au,
    0x49AE9470u, 0x164D02D1u, 0x4A27334Du, 0x15C4A5ECu, 0x4EBDDA0Au, 0x115E4CABu,
    0x4D347D37u, 0x12D7EB96u, 0x47880884u, 0x186B9E25u, 0x4401AFB9u, 0x1BE23918u,
    0x409B46FEu, 0x1F78D05Fu, 0x4312E1C3u, 0x1CF17762u, 0x55E3AD98u, 0x0A003B39u,
    0x566A0AA5u, 0x09899C04u, 0x52F0E3E2u, 0x0D137543u, 0x517944DFu, 0x0E9AD27Eu,
    0x5BC5316Cu, 0x0426A7CDu, 0x584C9651u, 0x07AF00F0u, 0x5CD67F16u, 0x0335E9B7u,
    0x5F5FD82Bu, 0x00BC4E8Au, 0x5E27453Fu, 0x01C4D39Eu, 0x5DAEE202u, 0x024D74A3u,
    0x59340B45u, 0x06D79DE4u, 0x5ABDAC78u, 0x055E3AD9u, 0x5001D9CBu, 0x0FE24F6Au,
    0x53887EF6u, 0x0C6BE857u, 0x571297B1u, 0x08F10110u, 0x549B308Cu, 0x0B78A62Du,
    0x426A7CD7u, 0x1D89EA76u, 0x41E3DBEAu, 0x1E004D4Bu, 0x457932ADu, 0x1A9AA40Cu,
    0x46F09590u, 0x19130331u, 0x4C4CE023u, 0x13AF7682u, 0x4FC5471Eu, 0x1026D1BFu,
    0x4B5FAE59u, 0x14BC38F8u, 0x48D60964u, 0x17359FC5u, 0x66BD36EFu, 0x395EA04Eu,
    0x653491D2u, 0x3AD70773u, 0x61AE7895u, 0x3E4DEE34u, 0x6227DFA8u, 0x3DC44909u,
    0x689BAA1Bu, 0x37783CBAu, 0x6B120D26u, 0x34F19B87u, 0x6F88E461u, 0x306B72C0u,
    0x6C01435Cu, 0x33E2D5FDu, 0x7AF00F07u, 0x251399A6u, 0x7979A83Au, 0x269A3E9Bu,
    0x7DE3417Du, 0x2200D7DCu, 0x7E6AE640u, 0x218970E1u, 0x74D693F3u, 0x2B350552u,
    0x775F34CEu, 0x28BCA26Fu, 0x73C5DD89u, 0x2C264B28u, 0x704C7AB4u, 0x2FAFEC15u,
    0x2F13A29Fu, 0x70F0343Eu, 0x2C9A05A2u, 0x73799303u, 0x2800ECE5u, 0x77E37A44u,
    0x2B894BD8u, 0x746ADD79u, 0x21353E6Bu, 0x7ED6A8CAu, 0x22BC9956u, 0x7D5F0FF7u,
    0x26267011u, 0x79C5E6B0u, 0x25AFD72Cu, 0x7A4C418Du, 0x335E9B77u, 0x6CBD0DD6u,
    0x30D73C4Au, 0x6F34AAEBu, 0x344DD50Du, 0x6BAE43ACu, 0x37C47230u, 0x6827E491u,
    0x3D780783u, 0x629B9122u, 0x3EF1A0BEu, 0x6112361Fu, 0x3A6B49F9u, 0x6588DF58u,
    0x39E2EEC4u, 0x66017865u, 0x1789D14Fu, 0x486A47EEu, 0x14007672u, 0x4BE3E0D3u,
    0x109A9F35u, 0x4F790994u, 0x13133808u, 0x4CF0AEA9u, 0x19AF4DBBu, 0x464CDB1Au,
    0x1A26EA86u, 0x45C57C27u, 0x1EBC03C1u, 0x415F9560u, 0x1D35A4FCu, 0x42D6325Du,
    0x0BC4E8A7u, 0x54277E06u, 0x084D4F9Au, 0x57AED93Bu, 0x0CD7A6DDu, 0x5334307Cu,
    0x0F5E01E0u, 0x50BD9741u, 0x05E27453u, 0x5A01E2F2u, 0x066BD36Eu, 0x598845CFu,
    0x02F13A29u, 0x5D12AC88u, 0x01789D14u, 0x5E9B0BB5u,
};
inline uint32_t crcIslandTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kIslandTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ChunkVecShared: 3-component vector helpers.
struct ChunkVecShared { float x, y, z; };
inline ChunkVecShared operator+(ChunkVecShared a, ChunkVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChunkVecShared operator-(ChunkVecShared a, ChunkVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChunkVecShared operator*(ChunkVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChunkVecShared a, ChunkVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChunkVecShared cross(ChunkVecShared a, ChunkVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChunkVecShared a) { return std::sqrt(dot(a, a)); }
inline ChunkVecShared normalize(ChunkVecShared a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ChunkVecShared{0, 0, 0}; }
inline ChunkVecShared lerp(ChunkVecShared a, ChunkVecShared b, float t) { return a + (b - a) * t; }

// FrameGridFast: uniform spatial hash, cell size 16, collects overlapping AABB pairs.
struct AabbFrameGridFast { float min[3]; float max[3]; uint32_t id; };
class FrameGridFast {
public:
    explicit FrameGridFast(float cell = 16.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbFrameGridFast* b) {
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
    struct Item { uint64_t k; const AabbFrameGridFast* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbFrameGridFast& a, const AabbFrameGridFast& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// AnchorSinkLite: ring of formatted log records; oldest overwritten when full.
class AnchorSinkLite {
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

} // namespace ath::physics
