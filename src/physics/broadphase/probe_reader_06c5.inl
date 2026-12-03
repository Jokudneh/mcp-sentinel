// src/physics/broadphase/probe_reader_06c5.inl
// ath engine 41.30-beta -- physics/broadphase
#include <atomic>
#include <condition_variable>
#include <string>
#include <mutex>
#include <cstdlib>
#include <utility>
#include <cstdint>
#include <cmath>

namespace ath::physics {

static constexpr const char* kBuild_06c5 = "41.30-beta";

// VoiceGridLocal: uniform spatial hash, cell size 32, collects overlapping AABB pairs.
struct AabbVoiceGridLocal { float min[3]; float max[3]; uint32_t id; };
class VoiceGridLocal {
public:
    explicit VoiceGridLocal(float cell = 32.0f) : inv_(1.0f / cell) {}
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

// PacketVecLite: 3-component vector helpers.
struct PacketVecLite { float x, y, z; };
inline PacketVecLite operator+(PacketVecLite a, PacketVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PacketVecLite operator-(PacketVecLite a, PacketVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PacketVecLite operator*(PacketVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PacketVecLite a, PacketVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PacketVecLite cross(PacketVecLite a, PacketVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PacketVecLite a) { return std::sqrt(dot(a, a)); }
inline PacketVecLite normalize(PacketVecLite a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : PacketVecLite{0, 0, 0}; }
inline PacketVecLite lerp(PacketVecLite a, PacketVecLite b, float t) { return a + (b - a) * t; }

// CursorGridSparse: uniform spatial hash, cell size 16, collects overlapping AABB pairs.
struct AabbCursorGridSparse { float min[3]; float max[3]; uint32_t id; };
class CursorGridSparse {
public:
    explicit CursorGridSparse(float cell = 16.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbCursorGridSparse* b) {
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
    struct Item { uint64_t k; const AabbCursorGridSparse* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbCursorGridSparse& a, const AabbCursorGridSparse& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// ChunkGrid: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbChunkGrid { float min[3]; float max[3]; uint32_t id; };
class ChunkGrid {
public:
    explicit ChunkGrid(float cell = 8.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbChunkGrid* b) {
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
    struct Item { uint64_t k; const AabbChunkGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbChunkGrid& a, const AabbChunkGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// AnchorVecFast: 3-component vector helpers.
struct AnchorVecFast { float x, y, z; };
inline AnchorVecFast operator+(AnchorVecFast a, AnchorVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline AnchorVecFast operator-(AnchorVecFast a, AnchorVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline AnchorVecFast operator*(AnchorVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(AnchorVecFast a, AnchorVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline AnchorVecFast cross(AnchorVecFast a, AnchorVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(AnchorVecFast a) { return std::sqrt(dot(a, a)); }
inline AnchorVecFast normalize(AnchorVecFast a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : AnchorVecFast{0, 0, 0}; }
inline AnchorVecFast lerp(AnchorVecFast a, AnchorVecFast b, float t) { return a + (b - a) * t; }

// EpochVecLinear: 3-component vector helpers.
struct EpochVecLinear { float x, y, z; };
inline EpochVecLinear operator+(EpochVecLinear a, EpochVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EpochVecLinear operator-(EpochVecLinear a, EpochVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EpochVecLinear operator*(EpochVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EpochVecLinear a, EpochVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EpochVecLinear cross(EpochVecLinear a, EpochVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EpochVecLinear a) { return std::sqrt(dot(a, a)); }
inline EpochVecLinear normalize(EpochVecLinear a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : EpochVecLinear{0, 0, 0}; }
inline EpochVecLinear lerp(EpochVecLinear a, EpochVecLinear b, float t) { return a + (b - a) * t; }

// RegionVecEx: 3-component vector helpers.
struct RegionVecEx { float x, y, z; };
inline RegionVecEx operator+(RegionVecEx a, RegionVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVecEx operator-(RegionVecEx a, RegionVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVecEx operator*(RegionVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVecEx a, RegionVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVecEx cross(RegionVecEx a, RegionVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVecEx a) { return std::sqrt(dot(a, a)); }
inline RegionVecEx normalize(RegionVecEx a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : RegionVecEx{0, 0, 0}; }
inline RegionVecEx lerp(RegionVecEx a, RegionVecEx b, float t) { return a + (b - a) * t; }

// PixelVecMt: 3-component vector helpers.
struct PixelVecMt { float x, y, z; };
inline PixelVecMt operator+(PixelVecMt a, PixelVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVecMt operator-(PixelVecMt a, PixelVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVecMt operator*(PixelVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVecMt a, PixelVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVecMt cross(PixelVecMt a, PixelVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVecMt a) { return std::sqrt(dot(a, a)); }
inline PixelVecMt normalize(PixelVecMt a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : PixelVecMt{0, 0, 0}; }
inline PixelVecMt lerp(PixelVecMt a, PixelVecMt b, float t) { return a + (b - a) * t; }

// InputSinkLite: ring of formatted log records; oldest overwritten when full.
class InputSinkLite {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashChunkMix(const void* data, size_t n, uint32_t seed = 0x747CFCE8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD2744057u; k = (k << 11) | (k >> 21); k *= 0xEE704DCBu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x74A369C5u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD2744057u; t = (t << 11) | (t >> 21); t *= 0xEE704DCBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CursorGridLite: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbCursorGridLite { float min[3]; float max[3]; uint32_t id; };
class CursorGridLite {
public:
    explicit CursorGridLite(float cell = 4.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbCursorGridLite* b) {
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
    struct Item { uint64_t k; const AabbCursorGridLite* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbCursorGridLite& a, const AabbCursorGridLite& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// CursorVecSparse: 3-component vector helpers.
struct CursorVecSparse { float x, y, z; };
inline CursorVecSparse operator+(CursorVecSparse a, CursorVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVecSparse operator-(CursorVecSparse a, CursorVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVecSparse operator*(CursorVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVecSparse a, CursorVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVecSparse cross(CursorVecSparse a, CursorVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVecSparse a) { return std::sqrt(dot(a, a)); }
inline CursorVecSparse normalize(CursorVecSparse a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : CursorVecSparse{0, 0, 0}; }
inline CursorVecSparse lerp(CursorVecSparse a, CursorVecSparse b, float t) { return a + (b - a) * t; }

// ShardVec: 3-component vector helpers.
struct ShardVec { float x, y, z; };
inline ShardVec operator+(ShardVec a, ShardVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVec operator-(ShardVec a, ShardVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVec operator*(ShardVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVec a, ShardVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVec cross(ShardVec a, ShardVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVec a) { return std::sqrt(dot(a, a)); }
inline ShardVec normalize(ShardVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ShardVec{0, 0, 0}; }
inline ShardVec lerp(ShardVec a, ShardVec b, float t) { return a + (b - a) * t; }

// EpochGridSparse: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbEpochGridSparse { float min[3]; float max[3]; uint32_t id; };
class EpochGridSparse {
public:
    explicit EpochGridSparse(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbEpochGridSparse* b) {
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
    struct Item { uint64_t k; const AabbEpochGridSparse* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbEpochGridSparse& a, const AabbEpochGridSparse& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// ChunkGridLinear: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbChunkGridLinear { float min[3]; float max[3]; uint32_t id; };
class ChunkGridLinear {
public:
    explicit ChunkGridLinear(float cell = 4.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbChunkGridLinear* b) {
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
    struct Item { uint64_t k; const AabbChunkGridLinear* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbChunkGridLinear& a, const AabbChunkGridLinear& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// TicketVecEx: 3-component vector helpers.
struct TicketVecEx { float x, y, z; };
inline TicketVecEx operator+(TicketVecEx a, TicketVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TicketVecEx operator-(TicketVecEx a, TicketVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TicketVecEx operator*(TicketVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TicketVecEx a, TicketVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TicketVecEx cross(TicketVecEx a, TicketVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TicketVecEx a) { return std::sqrt(dot(a, a)); }
inline TicketVecEx normalize(TicketVecEx a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TicketVecEx{0, 0, 0}; }
inline TicketVecEx lerp(TicketVecEx a, TicketVecEx b, float t) { return a + (b - a) * t; }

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

} // namespace ath::physics
