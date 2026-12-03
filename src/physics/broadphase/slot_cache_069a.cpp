// src/physics/broadphase/slot_cache_069a.cpp
// ath engine 41.30-beta -- physics/broadphase
#include <cstddef>
#include <array>
#include <utility>
#include <mutex>
#include <new>
#include <algorithm>
#include <condition_variable>
#include <memory>
#include <cstdlib>
#include "ath/ui/entry_grid_0606.h"

namespace ath::physics {

static constexpr const char* kBuild_069a = "41.30-beta";

// FrameGrid: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbFrameGrid { float min[3]; float max[3]; uint32_t id; };
class FrameGrid {
public:
    explicit FrameGrid(float cell = 4.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbFrameGrid* b) {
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
    struct Item { uint64_t k; const AabbFrameGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbFrameGrid& a, const AabbFrameGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// BucketVecSparse: 3-component vector helpers.
struct BucketVecSparse { float x, y, z; };
inline BucketVecSparse operator+(BucketVecSparse a, BucketVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BucketVecSparse operator-(BucketVecSparse a, BucketVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BucketVecSparse operator*(BucketVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BucketVecSparse a, BucketVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BucketVecSparse cross(BucketVecSparse a, BucketVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BucketVecSparse a) { return std::sqrt(dot(a, a)); }
inline BucketVecSparse normalize(BucketVecSparse a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BucketVecSparse{0, 0, 0}; }
inline BucketVecSparse lerp(BucketVecSparse a, BucketVecSparse b, float t) { return a + (b - a) * t; }

// RegionVecOrdered: 3-component vector helpers.
struct RegionVecOrdered { float x, y, z; };
inline RegionVecOrdered operator+(RegionVecOrdered a, RegionVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVecOrdered operator-(RegionVecOrdered a, RegionVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVecOrdered operator*(RegionVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVecOrdered a, RegionVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVecOrdered cross(RegionVecOrdered a, RegionVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVecOrdered a) { return std::sqrt(dot(a, a)); }
inline RegionVecOrdered normalize(RegionVecOrdered a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : RegionVecOrdered{0, 0, 0}; }
inline RegionVecOrdered lerp(RegionVecOrdered a, RegionVecOrdered b, float t) { return a + (b - a) * t; }

// TicketVec: 3-component vector helpers.
struct TicketVec { float x, y, z; };
inline TicketVec operator+(TicketVec a, TicketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TicketVec operator-(TicketVec a, TicketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TicketVec operator*(TicketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TicketVec a, TicketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TicketVec cross(TicketVec a, TicketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TicketVec a) { return std::sqrt(dot(a, a)); }
inline TicketVec normalize(TicketVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TicketVec{0, 0, 0}; }
inline TicketVec lerp(TicketVec a, TicketVec b, float t) { return a + (b - a) * t; }

// EpochVecLinear: 3-component vector helpers.
struct EpochVecLinear { float x, y, z; };
inline EpochVecLinear operator+(EpochVecLinear a, EpochVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EpochVecLinear operator-(EpochVecLinear a, EpochVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EpochVecLinear operator*(EpochVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EpochVecLinear a, EpochVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EpochVecLinear cross(EpochVecLinear a, EpochVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EpochVecLinear a) { return std::sqrt(dot(a, a)); }
inline EpochVecLinear normalize(EpochVecLinear a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : EpochVecLinear{0, 0, 0}; }
inline EpochVecLinear lerp(EpochVecLinear a, EpochVecLinear b, float t) { return a + (b - a) * t; }

// CellGridLite: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbCellGridLite { float min[3]; float max[3]; uint32_t id; };
class CellGridLite {
public:
    explicit CellGridLite(float cell = 8.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbCellGridLite* b) {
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
    struct Item { uint64_t k; const AabbCellGridLite* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbCellGridLite& a, const AabbCellGridLite& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// SlotVecEx: 3-component vector helpers.
struct SlotVecEx { float x, y, z; };
inline SlotVecEx operator+(SlotVecEx a, SlotVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SlotVecEx operator-(SlotVecEx a, SlotVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SlotVecEx operator*(SlotVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SlotVecEx a, SlotVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SlotVecEx cross(SlotVecEx a, SlotVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SlotVecEx a) { return std::sqrt(dot(a, a)); }
inline SlotVecEx normalize(SlotVecEx a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : SlotVecEx{0, 0, 0}; }
inline SlotVecEx lerp(SlotVecEx a, SlotVecEx b, float t) { return a + (b - a) * t; }

// TileVec: 3-component vector helpers.
struct TileVec { float x, y, z; };
inline TileVec operator+(TileVec a, TileVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TileVec operator-(TileVec a, TileVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TileVec operator*(TileVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TileVec a, TileVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TileVec cross(TileVec a, TileVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TileVec a) { return std::sqrt(dot(a, a)); }
inline TileVec normalize(TileVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : TileVec{0, 0, 0}; }
inline TileVec lerp(TileVec a, TileVec b, float t) { return a + (b - a) * t; }

// ChunkTableOrdered: reflected CRC table for polynomial 0x8569A791.
static const uint32_t kChunkTableOrdered[256] = {
    0x00000000u, 0x5D7B45AEu, 0xBAF68B5Cu, 0xE78DCEF2u, 0x7F3E599Bu, 0x22451C35u,
    0xC5C8D2C7u, 0x98B39769u, 0xFE7CB336u, 0xA307F698u, 0x448A386Au, 0x19F17DC4u,
    0x8142EAADu, 0xDC39AF03u, 0x3BB461F1u, 0x66CF245Fu, 0xF62A294Fu, 0xAB516CE1u,
    0x4CDCA213u, 0x11A7E7BDu, 0x891470D4u, 0xD46F357Au, 0x33E2FB88u, 0x6E99BE26u,
    0x08569A79u, 0x552DDFD7u, 0xB2A01125u, 0xEFDB548Bu, 0x7768C3E2u, 0x2A13864Cu,
    0xCD9E48BEu, 0x90E50D10u, 0xE6871DBDu, 0xBBFC5813u, 0x5C7196E1u, 0x010AD34Fu,
    0x99B94426u, 0xC4C20188u, 0x234FCF7Au, 0x7E348AD4u, 0x18FBAE8Bu, 0x4580EB25u,
    0xA20D25D7u, 0xFF766079u, 0x67C5F710u, 0x3ABEB2BEu, 0xDD337C4Cu, 0x804839E2u,
    0x10AD34F2u, 0x4DD6715Cu, 0xAA5BBFAEu, 0xF720FA00u, 0x6F936D69u, 0x32E828C7u,
    0xD565E635u, 0x881EA39Bu, 0xEED187C4u, 0xB3AAC26Au, 0x54270C98u, 0x095C4936u,
    0x91EFDE5Fu, 0xCC949BF1u, 0x2B195503u, 0x766210ADu, 0xC7DD7459u, 0x9AA631F7u,
    0x7D2BFF05u, 0x2050BAABu, 0xB8E32DC2u, 0xE598686Cu, 0x0215A69Eu, 0x5F6EE330u,
    0x39A1C76Fu, 0x64DA82C1u, 0x83574C33u, 0xDE2C099Du, 0x469F9EF4u, 0x1BE4DB5Au,
    0xFC6915A8u, 0xA1125006u, 0x31F75D16u, 0x6C8C18B8u, 0x8B01D64Au, 0xD67A93E4u,
    0x4EC9048Du, 0x13B24123u, 0xF43F8FD1u, 0xA944CA7Fu, 0xCF8BEE20u, 0x92F0AB8Eu,
    0x757D657Cu, 0x280620D2u, 0xB0B5B7BBu, 0xEDCEF215u, 0x0A433CE7u, 0x57387949u,
    0x215A69E4u, 0x7C212C4Au, 0x9BACE2B8u, 0xC6D7A716u, 0x5E64307Fu, 0x031F75D1u,
    0xE492BB23u, 0xB9E9FE8Du, 0xDF26DAD2u, 0x825D9F7Cu, 0x65D0518Eu, 0x38AB1420u,
    0xA0188349u, 0xFD63C6E7u, 0x1AEE0815u, 0x47954DBBu, 0xD77040ABu, 0x8A0B0505u,
    0x6D86CBF7u, 0x30FD8E59u, 0xA84E1930u, 0xF5355C9Eu, 0x12B8926Cu, 0x4FC3D7C2u,
    0x290CF39Du, 0x7477B633u, 0x93FA78C1u, 0xCE813D6Fu, 0x5632AA06u, 0x0B49EFA8u,
    0xECC4215Au, 0xB1BF64F4u, 0x8569A791u, 0xD812E23Fu, 0x3F9F2CCDu, 0x62E46963u,
    0xFA57FE0Au, 0xA72CBBA4u, 0x40A17556u, 0x1DDA30F8u, 0x7B1514A7u, 0x266E5109u,
    0xC1E39FFBu, 0x9C98DA55u, 0x042B4D3Cu, 0x59500892u, 0xBEDDC660u, 0xE3A683CEu,
    0x73438EDEu, 0x2E38CB70u, 0xC9B50582u, 0x94CE402Cu, 0x0C7DD745u, 0x510692EBu,
    0xB68B5C19u, 0xEBF019B7u, 0x8D3F3DE8u, 0xD0447846u, 0x37C9B6B4u, 0x6AB2F31Au,
    0xF2016473u, 0xAF7A21DDu, 0x48F7EF2Fu, 0x158CAA81u, 0x63EEBA2Cu, 0x3E95FF82u,
    0xD9183170u, 0x846374DEu, 0x1CD0E3B7u, 0x41ABA619u, 0xA62668EBu, 0xFB5D2D45u,
    0x9D92091Au, 0xC0E94CB4u, 0x27648246u, 0x7A1FC7E8u, 0xE2AC5081u, 0xBFD7152Fu,
    0x585ADBDDu, 0x05219E73u, 0x95C49363u, 0xC8BFD6CDu, 0x2F32183Fu, 0x72495D91u,
    0xEAFACAF8u, 0xB7818F56u, 0x500C41A4u, 0x0D77040Au, 0x6BB82055u, 0x36C365FBu,
    0xD14EAB09u, 0x8C35EEA7u, 0x148679CEu, 0x49FD3C60u, 0xAE70F292u, 0xF30BB73Cu,
    0x42B4D3C8u, 0x1FCF9666u, 0xF8425894u, 0xA5391D3Au, 0x3D8A8A53u, 0x60F1CFFDu,
    0x877C010Fu, 0xDA0744A1u, 0xBCC860FEu, 0xE1B32550u, 0x063EEBA2u, 0x5B45AE0Cu,
    0xC3F63965u, 0x9E8D7CCBu, 0x7900B239u, 0x247BF797u, 0xB49EFA87u, 0xE9E5BF29u,
    0x0E6871DBu, 0x53133475u, 0xCBA0A31Cu, 0x96DBE6B2u, 0x71562840u, 0x2C2D6DEEu,
    0x4AE249B1u, 0x17990C1Fu, 0xF014C2EDu, 0xAD6F8743u, 0x35DC102Au, 0x68A75584u,
    0x8F2A9B76u, 0xD251DED8u, 0xA433CE75u, 0xF9488BDBu, 0x1EC54529u, 0x43BE0087u,
    0xDB0D97EEu, 0x8676D240u, 0x61FB1CB2u, 0x3C80591Cu, 0x5A4F7D43u, 0x073438EDu,
    0xE0B9F61Fu, 0xBDC2B3B1u, 0x257124D8u, 0x780A6176u, 0x9F87AF84u, 0xC2FCEA2Au,
    0x5219E73Au, 0x0F62A294u, 0xE8EF6C66u, 0xB59429C8u, 0x2D27BEA1u, 0x705CFB0Fu,
    0x97D135FDu, 0xCAAA7053u, 0xAC65540Cu, 0xF11E11A2u, 0x1693DF50u, 0x4BE89AFEu,
    0xD35B0D97u, 0x8E204839u, 0x69AD86CBu, 0x34D6C365u,
};
inline uint32_t crcChunkTableOrdered(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChunkTableOrdered[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::physics
