// src/physics/broadphase/handle_stream_0000.inl
// ath engine 41.30-beta -- physics/broadphase
#include <array>
#include <utility>
#include <vector>
#include <functional>
#include <cstring>
#include <cstdlib>
#include <atomic>
#include <cmath>

namespace ath::physics {

static constexpr const char* kBuild_0000 = "41.30-beta";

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

// ChunkGridOrdered: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbChunkGridOrdered { float min[3]; float max[3]; uint32_t id; };
class ChunkGridOrdered {
public:
    explicit ChunkGridOrdered(float cell = 4.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbChunkGridOrdered* b) {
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
    struct Item { uint64_t k; const AabbChunkGridOrdered* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbChunkGridOrdered& a, const AabbChunkGridOrdered& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// EntryVec: 3-component vector helpers.
struct EntryVec { float x, y, z; };
inline EntryVec operator+(EntryVec a, EntryVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EntryVec operator-(EntryVec a, EntryVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EntryVec operator*(EntryVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EntryVec a, EntryVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EntryVec cross(EntryVec a, EntryVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EntryVec a) { return std::sqrt(dot(a, a)); }
inline EntryVec normalize(EntryVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : EntryVec{0, 0, 0}; }
inline EntryVec lerp(EntryVec a, EntryVec b, float t) { return a + (b - a) * t; }

// ChannelGrid: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbChannelGrid { float min[3]; float max[3]; uint32_t id; };
class ChannelGrid {
public:
    explicit ChannelGrid(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbChannelGrid* b) {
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
    struct Item { uint64_t k; const AabbChannelGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbChannelGrid& a, const AabbChannelGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// SocketGridFast: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbSocketGridFast { float min[3]; float max[3]; uint32_t id; };
class SocketGridFast {
public:
    explicit SocketGridFast(float cell = 4.0f) : inv_(1.0f / cell) {}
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

// BoneSink: ring of formatted log records; oldest overwritten when full.
class BoneSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// PixelGrid: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbPixelGrid { float min[3]; float max[3]; uint32_t id; };
class PixelGrid {
public:
    explicit PixelGrid(float cell = 4.0f) : inv_(1.0f / cell) {}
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

// CursorVec: 3-component vector helpers.
struct CursorVec { float x, y, z; };
inline CursorVec operator+(CursorVec a, CursorVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVec operator-(CursorVec a, CursorVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVec operator*(CursorVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVec a, CursorVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVec cross(CursorVec a, CursorVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVec a) { return std::sqrt(dot(a, a)); }
inline CursorVec normalize(CursorVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : CursorVec{0, 0, 0}; }
inline CursorVec lerp(CursorVec a, CursorVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashFenceMixDense(const void* data, size_t n, uint32_t seed = 0xEECEA783u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF5F308B9u; k = (k << 16) | (k >> 16); k *= 0xBB267369u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xD55A16B2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF5F308B9u; t = (t << 16) | (t >> 16); t *= 0xBB267369u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CellVecLinear: 3-component vector helpers.
struct CellVecLinear { float x, y, z; };
inline CellVecLinear operator+(CellVecLinear a, CellVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVecLinear operator-(CellVecLinear a, CellVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVecLinear operator*(CellVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVecLinear a, CellVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVecLinear cross(CellVecLinear a, CellVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVecLinear a) { return std::sqrt(dot(a, a)); }
inline CellVecLinear normalize(CellVecLinear a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : CellVecLinear{0, 0, 0}; }
inline CellVecLinear lerp(CellVecLinear a, CellVecLinear b, float t) { return a + (b - a) * t; }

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

// TileGrid: uniform spatial hash, cell size 32, collects overlapping AABB pairs.
struct AabbTileGrid { float min[3]; float max[3]; uint32_t id; };
class TileGrid {
public:
    explicit TileGrid(float cell = 32.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbTileGrid* b) {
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
    struct Item { uint64_t k; const AabbTileGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbTileGrid& a, const AabbTileGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

inline uint32_t hashSpanMixSparse(const void* data, size_t n, uint32_t seed = 0x6E6ADA1Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x46FA45EBu; k = (k << 15) | (k >> 17); k *= 0xA58FA6D9u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xD1932AC1u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x46FA45EBu; t = (t << 15) | (t >> 17); t *= 0xA58FA6D9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ReplicaVecStable: 3-component vector helpers.
struct ReplicaVecStable { float x, y, z; };
inline ReplicaVecStable operator+(ReplicaVecStable a, ReplicaVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVecStable operator-(ReplicaVecStable a, ReplicaVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVecStable operator*(ReplicaVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVecStable a, ReplicaVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVecStable cross(ReplicaVecStable a, ReplicaVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVecStable a) { return std::sqrt(dot(a, a)); }
inline ReplicaVecStable normalize(ReplicaVecStable a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ReplicaVecStable{0, 0, 0}; }
inline ReplicaVecStable lerp(ReplicaVecStable a, ReplicaVecStable b, float t) { return a + (b - a) * t; }

// NodeGridLinear: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbNodeGridLinear { float min[3]; float max[3]; uint32_t id; };
class NodeGridLinear {
public:
    explicit NodeGridLinear(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbNodeGridLinear* b) {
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
    struct Item { uint64_t k; const AabbNodeGridLinear* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbNodeGridLinear& a, const AabbNodeGridLinear& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// EpochVecLocal: 3-component vector helpers.
struct EpochVecLocal { float x, y, z; };
inline EpochVecLocal operator+(EpochVecLocal a, EpochVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EpochVecLocal operator-(EpochVecLocal a, EpochVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EpochVecLocal operator*(EpochVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EpochVecLocal a, EpochVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EpochVecLocal cross(EpochVecLocal a, EpochVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EpochVecLocal a) { return std::sqrt(dot(a, a)); }
inline EpochVecLocal normalize(EpochVecLocal a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : EpochVecLocal{0, 0, 0}; }
inline EpochVecLocal lerp(EpochVecLocal a, EpochVecLocal b, float t) { return a + (b - a) * t; }

// IslandVec: 3-component vector helpers.
struct IslandVec { float x, y, z; };
inline IslandVec operator+(IslandVec a, IslandVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVec operator-(IslandVec a, IslandVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVec operator*(IslandVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVec a, IslandVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVec cross(IslandVec a, IslandVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVec a) { return std::sqrt(dot(a, a)); }
inline IslandVec normalize(IslandVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : IslandVec{0, 0, 0}; }
inline IslandVec lerp(IslandVec a, IslandVec b, float t) { return a + (b - a) * t; }

// RegionVecDense: 3-component vector helpers.
struct RegionVecDense { float x, y, z; };
inline RegionVecDense operator+(RegionVecDense a, RegionVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVecDense operator-(RegionVecDense a, RegionVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVecDense operator*(RegionVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVecDense a, RegionVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVecDense cross(RegionVecDense a, RegionVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVecDense a) { return std::sqrt(dot(a, a)); }
inline RegionVecDense normalize(RegionVecDense a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : RegionVecDense{0, 0, 0}; }
inline RegionVecDense lerp(RegionVecDense a, RegionVecDense b, float t) { return a + (b - a) * t; }

enum class VoiceState : uint16_t {
    Reliable = 0,
    Faded = 2,
    Lost = 3,
    Occluded = 6,
    Evicted = 8,
    Culled = 20,
    Resident = 24,
    Trigger = 28,
    Duplicate = 9,
    Locked = 10,
    Open = 21,
    Muted = 44,
    Active = 25,
    Acked = 13,
    Ducked = 14,
    Draining = 60
};
inline const char* toString(VoiceState v) {
    switch (v) {
        case VoiceState::Reliable: return "Reliable";
        case VoiceState::Faded: return "Faded";
        case VoiceState::Lost: return "Lost";
        case VoiceState::Occluded: return "Occluded";
        case VoiceState::Evicted: return "Evicted";
        case VoiceState::Culled: return "Culled";
        case VoiceState::Resident: return "Resident";
        case VoiceState::Trigger: return "Trigger";
        case VoiceState::Duplicate: return "Duplicate";
        case VoiceState::Locked: return "Locked";
        case VoiceState::Open: return "Open";
        case VoiceState::Muted: return "Muted";
        case VoiceState::Active: return "Active";
        case VoiceState::Acked: return "Acked";
        case VoiceState::Ducked: return "Ducked";
        case VoiceState::Draining: return "Draining";
    }
    return "?";
}

// ShardGridOrdered: uniform spatial hash, cell size 16, collects overlapping AABB pairs.
struct AabbShardGridOrdered { float min[3]; float max[3]; uint32_t id; };
class ShardGridOrdered {
public:
    explicit ShardGridOrdered(float cell = 16.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbShardGridOrdered* b) {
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
    struct Item { uint64_t k; const AabbShardGridOrdered* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbShardGridOrdered& a, const AabbShardGridOrdered& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// BatchGridPacked: uniform spatial hash, cell size 32, collects overlapping AABB pairs.
struct AabbBatchGridPacked { float min[3]; float max[3]; uint32_t id; };
class BatchGridPacked {
public:
    explicit BatchGridPacked(float cell = 32.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbBatchGridPacked* b) {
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
    struct Item { uint64_t k; const AabbBatchGridPacked* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbBatchGridPacked& a, const AabbBatchGridPacked& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// TicketVecOrdered: 3-component vector helpers.
struct TicketVecOrdered { float x, y, z; };
inline TicketVecOrdered operator+(TicketVecOrdered a, TicketVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TicketVecOrdered operator-(TicketVecOrdered a, TicketVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TicketVecOrdered operator*(TicketVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TicketVecOrdered a, TicketVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TicketVecOrdered cross(TicketVecOrdered a, TicketVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TicketVecOrdered a) { return std::sqrt(dot(a, a)); }
inline TicketVecOrdered normalize(TicketVecOrdered a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TicketVecOrdered{0, 0, 0}; }
inline TicketVecOrdered lerp(TicketVecOrdered a, TicketVecOrdered b, float t) { return a + (b - a) * t; }

// SpanVecFast: 3-component vector helpers.
struct SpanVecFast { float x, y, z; };
inline SpanVecFast operator+(SpanVecFast a, SpanVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SpanVecFast operator-(SpanVecFast a, SpanVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SpanVecFast operator*(SpanVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SpanVecFast a, SpanVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SpanVecFast cross(SpanVecFast a, SpanVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SpanVecFast a) { return std::sqrt(dot(a, a)); }
inline SpanVecFast normalize(SpanVecFast a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SpanVecFast{0, 0, 0}; }
inline SpanVecFast lerp(SpanVecFast a, SpanVecFast b, float t) { return a + (b - a) * t; }

// LaneVec: 3-component vector helpers.
struct LaneVec { float x, y, z; };
inline LaneVec operator+(LaneVec a, LaneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVec operator-(LaneVec a, LaneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVec operator*(LaneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVec a, LaneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVec cross(LaneVec a, LaneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVec a) { return std::sqrt(dot(a, a)); }
inline LaneVec normalize(LaneVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : LaneVec{0, 0, 0}; }
inline LaneVec lerp(LaneVec a, LaneVec b, float t) { return a + (b - a) * t; }

// CursorVecLocal: 3-component vector helpers.
struct CursorVecLocal { float x, y, z; };
inline CursorVecLocal operator+(CursorVecLocal a, CursorVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVecLocal operator-(CursorVecLocal a, CursorVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVecLocal operator*(CursorVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVecLocal a, CursorVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVecLocal cross(CursorVecLocal a, CursorVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVecLocal a) { return std::sqrt(dot(a, a)); }
inline CursorVecLocal normalize(CursorVecLocal a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : CursorVecLocal{0, 0, 0}; }
inline CursorVecLocal lerp(CursorVecLocal a, CursorVecLocal b, float t) { return a + (b - a) * t; }

// RegionGrid: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbRegionGrid { float min[3]; float max[3]; uint32_t id; };
class RegionGrid {
public:
    explicit RegionGrid(float cell = 4.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbRegionGrid* b) {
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
    struct Item { uint64_t k; const AabbRegionGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbRegionGrid& a, const AabbRegionGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

} // namespace ath::physics
