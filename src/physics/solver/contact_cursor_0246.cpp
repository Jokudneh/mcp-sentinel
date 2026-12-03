// src/physics/solver/contact_cursor_0246.cpp
// ath engine 41.30-beta -- physics/solver
#include <atomic>
#include <cstring>
#include <cmath>
#include <string>
#include <functional>
#include <memory>
#include <cstdint>
#include <cstdlib>
#include <new>
#include <array>
#include "ath/net/channel_table_0fbb.h"

namespace ath::physics {

static constexpr const char* kBuild_0246 = "41.30-beta";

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

// InputVec: 3-component vector helpers.
struct InputVec { float x, y, z; };
inline InputVec operator+(InputVec a, InputVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVec operator-(InputVec a, InputVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVec operator*(InputVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVec a, InputVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVec cross(InputVec a, InputVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVec a) { return std::sqrt(dot(a, a)); }
inline InputVec normalize(InputVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : InputVec{0, 0, 0}; }
inline InputVec lerp(InputVec a, InputVec b, float t) { return a + (b - a) * t; }

// CursorVecLocal: 3-component vector helpers.
struct CursorVecLocal { float x, y, z; };
inline CursorVecLocal operator+(CursorVecLocal a, CursorVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVecLocal operator-(CursorVecLocal a, CursorVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVecLocal operator*(CursorVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVecLocal a, CursorVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVecLocal cross(CursorVecLocal a, CursorVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVecLocal a) { return std::sqrt(dot(a, a)); }
inline CursorVecLocal normalize(CursorVecLocal a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : CursorVecLocal{0, 0, 0}; }
inline CursorVecLocal lerp(CursorVecLocal a, CursorVecLocal b, float t) { return a + (b - a) * t; }

// FrameGridLite: uniform spatial hash, cell size 16, collects overlapping AABB pairs.
struct AabbFrameGridLite { float min[3]; float max[3]; uint32_t id; };
class FrameGridLite {
public:
    explicit FrameGridLite(float cell = 16.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbFrameGridLite* b) {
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
    struct Item { uint64_t k; const AabbFrameGridLite* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbFrameGridLite& a, const AabbFrameGridLite& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// ShardGrid: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbShardGrid { float min[3]; float max[3]; uint32_t id; };
class ShardGrid {
public:
    explicit ShardGrid(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbShardGrid* b) {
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
    struct Item { uint64_t k; const AabbShardGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbShardGrid& a, const AabbShardGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// BucketGrid: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbBucketGrid { float min[3]; float max[3]; uint32_t id; };
class BucketGrid {
public:
    explicit BucketGrid(float cell = 4.0f) : inv_(1.0f / cell) {}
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

inline uint32_t hashShardMixLocal(const void* data, size_t n, uint32_t seed = 0x70325052u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x772E7409u; k = (k << 17) | (k >> 15); k *= 0xFD5C23D1u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x890F0DCAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x772E7409u; t = (t << 17) | (t >> 15); t *= 0xFD5C23D1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PacketVecLinear: 3-component vector helpers.
struct PacketVecLinear { float x, y, z; };
inline PacketVecLinear operator+(PacketVecLinear a, PacketVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PacketVecLinear operator-(PacketVecLinear a, PacketVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PacketVecLinear operator*(PacketVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PacketVecLinear a, PacketVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PacketVecLinear cross(PacketVecLinear a, PacketVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PacketVecLinear a) { return std::sqrt(dot(a, a)); }
inline PacketVecLinear normalize(PacketVecLinear a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : PacketVecLinear{0, 0, 0}; }
inline PacketVecLinear lerp(PacketVecLinear a, PacketVecLinear b, float t) { return a + (b - a) * t; }

// PacketVecEx: 3-component vector helpers.
struct PacketVecEx { float x, y, z; };
inline PacketVecEx operator+(PacketVecEx a, PacketVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PacketVecEx operator-(PacketVecEx a, PacketVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PacketVecEx operator*(PacketVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PacketVecEx a, PacketVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PacketVecEx cross(PacketVecEx a, PacketVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PacketVecEx a) { return std::sqrt(dot(a, a)); }
inline PacketVecEx normalize(PacketVecEx a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : PacketVecEx{0, 0, 0}; }
inline PacketVecEx lerp(PacketVecEx a, PacketVecEx b, float t) { return a + (b - a) * t; }

// ProbeGridDense: uniform spatial hash, cell size 32, collects overlapping AABB pairs.
struct AabbProbeGridDense { float min[3]; float max[3]; uint32_t id; };
class ProbeGridDense {
public:
    explicit ProbeGridDense(float cell = 32.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbProbeGridDense* b) {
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
    struct Item { uint64_t k; const AabbProbeGridDense* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbProbeGridDense& a, const AabbProbeGridDense& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// EpochGrid: uniform spatial hash, cell size 32, collects overlapping AABB pairs.
struct AabbEpochGrid { float min[3]; float max[3]; uint32_t id; };
class EpochGrid {
public:
    explicit EpochGrid(float cell = 32.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbEpochGrid* b) {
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
    struct Item { uint64_t k; const AabbEpochGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbEpochGrid& a, const AabbEpochGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// TokenTableLinear: reflected CRC table for polynomial 0xF3114303.
static const uint32_t kTokenTableLinear[256] = {
    0x00000000u, 0x99E0B958u, 0xD5E3F4B7u, 0x4C034DEFu, 0x4DE56F69u, 0xD405D631u,
    0x98069BDEu, 0x01E62286u, 0x9BCADED2u, 0x022A678Au, 0x4E292A65u, 0xD7C9933Du,
    0xD62FB1BBu, 0x4FCF08E3u, 0x03CC450Cu, 0x9A2CFC54u, 0xD1B73BA3u, 0x485782FBu,
    0x0454CF14u, 0x9DB4764Cu, 0x9C5254CAu, 0x05B2ED92u, 0x49B1A07Du, 0xD0511925u,
    0x4A7DE571u, 0xD39D5C29u, 0x9F9E11C6u, 0x067EA89Eu, 0x07988A18u, 0x9E783340u,
    0xD27B7EAFu, 0x4B9BC7F7u, 0x454CF141u, 0xDCAC4819u, 0x90AF05F6u, 0x094FBCAEu,
    0x08A99E28u, 0x91492770u, 0xDD4A6A9Fu, 0x44AAD3C7u, 0xDE862F93u, 0x476696CBu,
    0x0B65DB24u, 0x9285627Cu, 0x936340FAu, 0x0A83F9A2u, 0x4680B44Du, 0xDF600D15u,
    0x94FBCAE2u, 0x0D1B73BAu, 0x41183E55u, 0xD8F8870Du, 0xD91EA58Bu, 0x40FE1CD3u,
    0x0CFD513Cu, 0x951DE864u, 0x0F311430u, 0x96D1AD68u, 0xDAD2E087u, 0x433259DFu,
    0x42D47B59u, 0xDB34C201u, 0x97378FEEu, 0x0ED736B6u, 0x8A99E282u, 0x13795BDAu,
    0x5F7A1635u, 0xC69AAF6Du, 0xC77C8DEBu, 0x5E9C34B3u, 0x129F795Cu, 0x8B7FC004u,
    0x11533C50u, 0x88B38508u, 0xC4B0C8E7u, 0x5D5071BFu, 0x5CB65339u, 0xC556EA61u,
    0x8955A78Eu, 0x10B51ED6u, 0x5B2ED921u, 0xC2CE6079u, 0x8ECD2D96u, 0x172D94CEu,
    0x16CBB648u, 0x8F2B0F10u, 0xC32842FFu, 0x5AC8FBA7u, 0xC0E407F3u, 0x5904BEABu,
    0x1507F344u, 0x8CE74A1Cu, 0x8D01689Au, 0x14E1D1C2u, 0x58E29C2Du, 0xC1022575u,
    0xCFD513C3u, 0x5635AA9Bu, 0x1A36E774u, 0x83D65E2Cu, 0x82307CAAu, 0x1BD0C5F2u,
    0x57D3881Du, 0xCE333145u, 0x541FCD11u, 0xCDFF7449u, 0x81FC39A6u, 0x181C80FEu,
    0x19FAA278u, 0x801A1B20u, 0xCC1956CFu, 0x55F9EF97u, 0x1E622860u, 0x87829138u,
    0xCB81DCD7u, 0x5261658Fu, 0x53874709u, 0xCA67FE51u, 0x8664B3BEu, 0x1F840AE6u,
    0x85A8F6B2u, 0x1C484FEAu, 0x504B0205u, 0xC9ABBB5Du, 0xC84D99DBu, 0x51AD2083u,
    0x1DAE6D6Cu, 0x844ED434u, 0xF3114303u, 0x6AF1FA5Bu, 0x26F2B7B4u, 0xBF120EECu,
    0xBEF42C6Au, 0x27149532u, 0x6B17D8DDu, 0xF2F76185u, 0x68DB9DD1u, 0xF13B2489u,
    0xBD386966u, 0x24D8D03Eu, 0x253EF2B8u, 0xBCDE4BE0u, 0xF0DD060Fu, 0x693DBF57u,
    0x22A678A0u, 0xBB46C1F8u, 0xF7458C17u, 0x6EA5354Fu, 0x6F4317C9u, 0xF6A3AE91u,
    0xBAA0E37Eu, 0x23405A26u, 0xB96CA672u, 0x208C1F2Au, 0x6C8F52C5u, 0xF56FEB9Du,
    0xF489C91Bu, 0x6D697043u, 0x216A3DACu, 0xB88A84F4u, 0xB65DB242u, 0x2FBD0B1Au,
    0x63BE46F5u, 0xFA5EFFADu, 0xFBB8DD2Bu, 0x62586473u, 0x2E5B299Cu, 0xB7BB90C4u,
    0x2D976C90u, 0xB477D5C8u, 0xF8749827u, 0x6194217Fu, 0x607203F9u, 0xF992BAA1u,
    0xB591F74Eu, 0x2C714E16u, 0x67EA89E1u, 0xFE0A30B9u, 0xB2097D56u, 0x2BE9C40Eu,
    0x2A0FE688u, 0xB3EF5FD0u, 0xFFEC123Fu, 0x660CAB67u, 0xFC205733u, 0x65C0EE6Bu,
    0x29C3A384u, 0xB0231ADCu, 0xB1C5385Au, 0x28258102u, 0x6426CCEDu, 0xFDC675B5u,
    0x7988A181u, 0xE06818D9u, 0xAC6B5536u, 0x358BEC6Eu, 0x346DCEE8u, 0xAD8D77B0u,
    0xE18E3A5Fu, 0x786E8307u, 0xE2427F53u, 0x7BA2C60Bu, 0x37A18BE4u, 0xAE4132BCu,
    0xAFA7103Au, 0x3647A962u, 0x7A44E48Du, 0xE3A45DD5u, 0xA83F9A22u, 0x31DF237Au,
    0x7DDC6E95u, 0xE43CD7CDu, 0xE5DAF54Bu, 0x7C3A4C13u, 0x303901FCu, 0xA9D9B8A4u,
    0x33F544F0u, 0xAA15FDA8u, 0xE616B047u, 0x7FF6091Fu, 0x7E102B99u, 0xE7F092C1u,
    0xABF3DF2Eu, 0x32136676u, 0x3CC450C0u, 0xA524E998u, 0xE927A477u, 0x70C71D2Fu,
    0x71213FA9u, 0xE8C186F1u, 0xA4C2CB1Eu, 0x3D227246u, 0xA70E8E12u, 0x3EEE374Au,
    0x72ED7AA5u, 0xEB0DC3FDu, 0xEAEBE17Bu, 0x730B5823u, 0x3F0815CCu, 0xA6E8AC94u,
    0xED736B63u, 0x7493D23Bu, 0x38909FD4u, 0xA170268Cu, 0xA096040Au, 0x3976BD52u,
    0x7575F0BDu, 0xEC9549E5u, 0x76B9B5B1u, 0xEF590CE9u, 0xA35A4106u, 0x3ABAF85Eu,
    0x3B5CDAD8u, 0xA2BC6380u, 0xEEBF2E6Fu, 0x775F9737u,
};
inline uint32_t crcTokenTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTokenTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ContactSinkFast: ring of formatted log records; oldest overwritten when full.
class ContactSinkFast {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// PixelVecLinear: 3-component vector helpers.
struct PixelVecLinear { float x, y, z; };
inline PixelVecLinear operator+(PixelVecLinear a, PixelVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVecLinear operator-(PixelVecLinear a, PixelVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVecLinear operator*(PixelVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVecLinear a, PixelVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVecLinear cross(PixelVecLinear a, PixelVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVecLinear a) { return std::sqrt(dot(a, a)); }
inline PixelVecLinear normalize(PixelVecLinear a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : PixelVecLinear{0, 0, 0}; }
inline PixelVecLinear lerp(PixelVecLinear a, PixelVecLinear b, float t) { return a + (b - a) * t; }

// VoiceGridLinear: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbVoiceGridLinear { float min[3]; float max[3]; uint32_t id; };
class VoiceGridLinear {
public:
    explicit VoiceGridLinear(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbVoiceGridLinear* b) {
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
    struct Item { uint64_t k; const AabbVoiceGridLinear* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbVoiceGridLinear& a, const AabbVoiceGridLinear& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// FenceGrid: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbFenceGrid { float min[3]; float max[3]; uint32_t id; };
class FenceGrid {
public:
    explicit FenceGrid(float cell = 8.0f) : inv_(1.0f / cell) {}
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

} // namespace ath::physics
