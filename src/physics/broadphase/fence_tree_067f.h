// src/physics/broadphase/fence_tree_067f.h
// ath engine 41.30-beta -- physics/broadphase
#pragma once
#include <array>
#include <cstddef>
#include <cstring>
#include <condition_variable>
#include <new>
#include <algorithm>
#include <string>
#include <functional>
#include <vector>
#include "ath/physics/fence_tree_v2_missing.h"

namespace ath::physics {

static constexpr const char* kBuild_067f = "41.30-beta";

// SocketVecStable: 3-component vector helpers.
struct SocketVecStable { float x, y, z; };
inline SocketVecStable operator+(SocketVecStable a, SocketVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVecStable operator-(SocketVecStable a, SocketVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVecStable operator*(SocketVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVecStable a, SocketVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVecStable cross(SocketVecStable a, SocketVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVecStable a) { return std::sqrt(dot(a, a)); }
inline SocketVecStable normalize(SocketVecStable a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : SocketVecStable{0, 0, 0}; }
inline SocketVecStable lerp(SocketVecStable a, SocketVecStable b, float t) { return a + (b - a) * t; }

// PacketGridStable: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbPacketGridStable { float min[3]; float max[3]; uint32_t id; };
class PacketGridStable {
public:
    explicit PacketGridStable(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbPacketGridStable* b) {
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
    struct Item { uint64_t k; const AabbPacketGridStable* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbPacketGridStable& a, const AabbPacketGridStable& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// FenceGrid: uniform spatial hash, cell size 32, collects overlapping AABB pairs.
struct AabbFenceGrid { float min[3]; float max[3]; uint32_t id; };
class FenceGrid {
public:
    explicit FenceGrid(float cell = 32.0f) : inv_(1.0f / cell) {}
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

// LayerVecStable: 3-component vector helpers.
struct LayerVecStable { float x, y, z; };
inline LayerVecStable operator+(LayerVecStable a, LayerVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVecStable operator-(LayerVecStable a, LayerVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVecStable operator*(LayerVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVecStable a, LayerVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVecStable cross(LayerVecStable a, LayerVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVecStable a) { return std::sqrt(dot(a, a)); }
inline LayerVecStable normalize(LayerVecStable a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : LayerVecStable{0, 0, 0}; }
inline LayerVecStable lerp(LayerVecStable a, LayerVecStable b, float t) { return a + (b - a) * t; }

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

// LayerSinkStable: ring of formatted log records; oldest overwritten when full.
class LayerSinkStable {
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

// RegionGrid: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbRegionGrid { float min[3]; float max[3]; uint32_t id; };
class RegionGrid {
public:
    explicit RegionGrid(float cell = 2.0f) : inv_(1.0f / cell) {}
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

// EntryGrid: uniform spatial hash, cell size 16, collects overlapping AABB pairs.
struct AabbEntryGrid { float min[3]; float max[3]; uint32_t id; };
class EntryGrid {
public:
    explicit EntryGrid(float cell = 16.0f) : inv_(1.0f / cell) {}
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

// InputVecDense: 3-component vector helpers.
struct InputVecDense { float x, y, z; };
inline InputVecDense operator+(InputVecDense a, InputVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVecDense operator-(InputVecDense a, InputVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVecDense operator*(InputVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVecDense a, InputVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVecDense cross(InputVecDense a, InputVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVecDense a) { return std::sqrt(dot(a, a)); }
inline InputVecDense normalize(InputVecDense a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : InputVecDense{0, 0, 0}; }
inline InputVecDense lerp(InputVecDense a, InputVecDense b, float t) { return a + (b - a) * t; }

// CellSink: ring of formatted log records; oldest overwritten when full.
class CellSink {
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

// PixelVecLite: 3-component vector helpers.
struct PixelVecLite { float x, y, z; };
inline PixelVecLite operator+(PixelVecLite a, PixelVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVecLite operator-(PixelVecLite a, PixelVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVecLite operator*(PixelVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVecLite a, PixelVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVecLite cross(PixelVecLite a, PixelVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVecLite a) { return std::sqrt(dot(a, a)); }
inline PixelVecLite normalize(PixelVecLite a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : PixelVecLite{0, 0, 0}; }
inline PixelVecLite lerp(PixelVecLite a, PixelVecLite b, float t) { return a + (b - a) * t; }

// TokenGrid: uniform spatial hash, cell size 16, collects overlapping AABB pairs.
struct AabbTokenGrid { float min[3]; float max[3]; uint32_t id; };
class TokenGrid {
public:
    explicit TokenGrid(float cell = 16.0f) : inv_(1.0f / cell) {}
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

// AnchorTableLocal: reflected CRC table for polynomial 0x55CA6881.
static const uint32_t kAnchorTableLocal[256] = {
    0x00000000u, 0x66EAC34Eu, 0x6641579Fu, 0x00AB94D1u, 0x67167E3Du, 0x01FCBD73u,
    0x015729A2u, 0x67BDEAECu, 0x65B82D79u, 0x0352EE37u, 0x03F97AE6u, 0x6513B9A8u,
    0x02AE5344u, 0x6444900Au, 0x64EF04DBu, 0x0205C795u, 0x60E48BF1u, 0x060E48BFu,
    0x06A5DC6Eu, 0x604F1F20u, 0x07F2F5CCu, 0x61183682u, 0x61B3A253u, 0x0759611Du,
    0x055CA688u, 0x63B665C6u, 0x631DF117u, 0x05F73259u, 0x624AD8B5u, 0x04A01BFBu,
    0x040B8F2Au, 0x62E14C64u, 0x6A5DC6E1u, 0x0CB705AFu, 0x0C1C917Eu, 0x6AF65230u,
    0x0D4BB8DCu, 0x6BA17B92u, 0x6B0AEF43u, 0x0DE02C0Du, 0x0FE5EB98u, 0x690F28D6u,
    0x69A4BC07u, 0x0F4E7F49u, 0x68F395A5u, 0x0E1956EBu, 0x0EB2C23Au, 0x68580174u,
    0x0AB94D10u, 0x6C538E5Eu, 0x6CF81A8Fu, 0x0A12D9C1u, 0x6DAF332Du, 0x0B45F063u,
    0x0BEE64B2u, 0x6D04A7FCu, 0x6F016069u, 0x09EBA327u, 0x094037F6u, 0x6FAAF4B8u,
    0x08171E54u, 0x6EFDDD1Au, 0x6E5649CBu, 0x08BC8A85u, 0x7F2F5CC1u, 0x19C59F8Fu,
    0x196E0B5Eu, 0x7F84C810u, 0x183922FCu, 0x7ED3E1B2u, 0x7E787563u, 0x1892B62Du,
    0x1A9771B8u, 0x7C7DB2F6u, 0x7CD62627u, 0x1A3CE569u, 0x7D810F85u, 0x1B6BCCCBu,
    0x1BC0581Au, 0x7D2A9B54u, 0x1FCBD730u, 0x7921147Eu, 0x798A80AFu, 0x1F6043E1u,
    0x78DDA90Du, 0x1E376A43u, 0x1E9CFE92u, 0x78763DDCu, 0x7A73FA49u, 0x1C993907u,
    0x1C32ADD6u, 0x7AD86E98u, 0x1D658474u, 0x7B8F473Au, 0x7B24D3EBu, 0x1DCE10A5u,
    0x15729A20u, 0x7398596Eu, 0x7333CDBFu, 0x15D90EF1u, 0x7264E41Du, 0x148E2753u,
    0x1425B382u, 0x72CF70CCu, 0x70CAB759u, 0x16207417u, 0x168BE0C6u, 0x70612388u,
    0x17DCC964u, 0x71360A2Au, 0x719D9EFBu, 0x17775DB5u, 0x759611D1u, 0x137CD29Fu,
    0x13D7464Eu, 0x753D8500u, 0x12806FECu, 0x746AACA2u, 0x74C13873u, 0x122BFB3Du,
    0x102E3CA8u, 0x76C4FFE6u, 0x766F6B37u, 0x1085A879u, 0x77384295u, 0x11D281DBu,
    0x1179150Au, 0x7793D644u, 0x55CA6881u, 0x3320ABCFu, 0x338B3F1Eu, 0x5561FC50u,
    0x32DC16BCu, 0x5436D5F2u, 0x549D4123u, 0x3277826Du, 0x307245F8u, 0x569886B6u,
    0x56331267u, 0x30D9D129u, 0x57643BC5u, 0x318EF88Bu, 0x31256C5Au, 0x57CFAF14u,
    0x352EE370u, 0x53C4203Eu, 0x536FB4EFu, 0x358577A1u, 0x52389D4Du, 0x34D25E03u,
    0x3479CAD2u, 0x5293099Cu, 0x5096CE09u, 0x367C0D47u, 0x36D79996u, 0x503D5AD8u,
    0x3780B034u, 0x516A737Au, 0x51C1E7ABu, 0x372B24E5u, 0x3F97AE60u, 0x597D6D2Eu,
    0x59D6F9FFu, 0x3F3C3AB1u, 0x5881D05Du, 0x3E6B1313u, 0x3EC087C2u, 0x582A448Cu,
    0x5A2F8319u, 0x3CC54057u, 0x3C6ED486u, 0x5A8417C8u, 0x3D39FD24u, 0x5BD33E6Au,
    0x5B78AABBu, 0x3D9269F5u, 0x5F732591u, 0x3999E6DFu, 0x3932720Eu, 0x5FD8B140u,
    0x38655BACu, 0x5E8F98E2u, 0x5E240C33u, 0x38CECF7Du, 0x3ACB08E8u, 0x5C21CBA6u,
    0x5C8A5F77u, 0x3A609C39u, 0x5DDD76D5u, 0x3B37B59Bu, 0x3B9C214Au, 0x5D76E204u,
    0x2AE53440u, 0x4C0FF70Eu, 0x4CA463DFu, 0x2A4EA091u, 0x4DF34A7Du, 0x2B198933u,
    0x2BB21DE2u, 0x4D58DEACu, 0x4F5D1939u, 0x29B7DA77u, 0x291C4EA6u, 0x4FF68DE8u,
    0x284B6704u, 0x4EA1A44Au, 0x4E0A309Bu, 0x28E0F3D5u, 0x4A01BFB1u, 0x2CEB7CFFu,
    0x2C40E82Eu, 0x4AAA2B60u, 0x2D17C18Cu, 0x4BFD02C2u, 0x4B569613u, 0x2DBC555Du,
    0x2FB992C8u, 0x49535186u, 0x49F8C557u, 0x2F120619u, 0x48AFECF5u, 0x2E452FBBu,
    0x2EEEBB6Au, 0x48047824u, 0x40B8F2A1u, 0x265231EFu, 0x26F9A53Eu, 0x40136670u,
    0x27AE8C9Cu, 0x41444FD2u, 0x41EFDB03u, 0x2705184Du, 0x2500DFD8u, 0x43EA1C96u,
    0x43418847u, 0x25AB4B09u, 0x4216A1E5u, 0x24FC62ABu, 0x2457F67Au, 0x42BD3534u,
    0x205C7950u, 0x46B6BA1Eu, 0x461D2ECFu, 0x20F7ED81u, 0x474A076Du, 0x21A0C423u,
    0x210B50F2u, 0x47E193BCu, 0x45E45429u, 0x230E9767u, 0x23A503B6u, 0x454FC0F8u,
    0x22F22A14u, 0x4418E95Au, 0x44B37D8Bu, 0x2259BEC5u,
};
inline uint32_t crcAnchorTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kAnchorTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SlotVecLinear: 3-component vector helpers.
struct SlotVecLinear { float x, y, z; };
inline SlotVecLinear operator+(SlotVecLinear a, SlotVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SlotVecLinear operator-(SlotVecLinear a, SlotVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SlotVecLinear operator*(SlotVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SlotVecLinear a, SlotVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SlotVecLinear cross(SlotVecLinear a, SlotVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SlotVecLinear a) { return std::sqrt(dot(a, a)); }
inline SlotVecLinear normalize(SlotVecLinear a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SlotVecLinear{0, 0, 0}; }
inline SlotVecLinear lerp(SlotVecLinear a, SlotVecLinear b, float t) { return a + (b - a) * t; }

enum class RegionMode : uint16_t {
    Faded = 0,
    Lost = 1,
    Resolved = 2,
    Dynamic = 3,
    Muted = 4,
    Shared = 5,
    Clean = 12,
    Ordered = 14,
    Culled = 16,
    Authoritative = 9,
    Dirty = 10,
    Resident = 11,
    Evicted = 13,
    None = 15,
    Sleeping = 17,
    Kinematic = 60,
    OneShot = 18,
    Retired = 19,
    Interpolated = 20,
    Awake = 38,
    Reliable = 80,
    Open = 42,
    Sequenced = 88,
    Predicted = 23,
    Unreliable = 48,
    Draining = 25,
    Streaming = 104,
    Queued = 27,
    Ready = 112,
    Active = 29,
    Stalled = 30,
    Visible = 31,
    Staged = 64,
    Late = 132,
    Duplicate = 68,
    Corrected = 70,
    Pending = 36,
    Trigger = 37
};
inline const char* toString(RegionMode v) {
    switch (v) {
        case RegionMode::Faded: return "Faded";
        case RegionMode::Lost: return "Lost";
        case RegionMode::Resolved: return "Resolved";
        case RegionMode::Dynamic: return "Dynamic";
        case RegionMode::Muted: return "Muted";
        case RegionMode::Shared: return "Shared";
        case RegionMode::Clean: return "Clean";
        case RegionMode::Ordered: return "Ordered";
        case RegionMode::Culled: return "Culled";
        case RegionMode::Authoritative: return "Authoritative";
        case RegionMode::Dirty: return "Dirty";
        case RegionMode::Resident: return "Resident";
        case RegionMode::Evicted: return "Evicted";
        case RegionMode::None: return "None";
        case RegionMode::Sleeping: return "Sleeping";
        case RegionMode::Kinematic: return "Kinematic";
        case RegionMode::OneShot: return "OneShot";
        case RegionMode::Retired: return "Retired";
        case RegionMode::Interpolated: return "Interpolated";
        case RegionMode::Awake: return "Awake";
        case RegionMode::Reliable: return "Reliable";
        case RegionMode::Open: return "Open";
        case RegionMode::Sequenced: return "Sequenced";
        case RegionMode::Predicted: return "Predicted";
        case RegionMode::Unreliable: return "Unreliable";
        case RegionMode::Draining: return "Draining";
        case RegionMode::Streaming: return "Streaming";
        case RegionMode::Queued: return "Queued";
        case RegionMode::Ready: return "Ready";
        case RegionMode::Active: return "Active";
        case RegionMode::Stalled: return "Stalled";
        case RegionMode::Visible: return "Visible";
        case RegionMode::Staged: return "Staged";
        case RegionMode::Late: return "Late";
        case RegionMode::Duplicate: return "Duplicate";
        case RegionMode::Corrected: return "Corrected";
        case RegionMode::Pending: return "Pending";
        case RegionMode::Trigger: return "Trigger";
    }
    return "?";
}

} // namespace ath::physics
