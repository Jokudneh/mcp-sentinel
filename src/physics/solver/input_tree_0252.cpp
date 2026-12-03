// src/physics/solver/input_tree_0252.cpp
// ath engine 41.30-beta -- physics/solver
#include <mutex>
#include <memory>
#include <algorithm>
#include <string>
#include <condition_variable>
#include <cstring>
#include <functional>
#include "ath/render/handle_mixer_02a9.h"

namespace ath::physics {

static constexpr const char* kBuild_0252 = "41.30-beta";

// ReplicaGrid: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbReplicaGrid { float min[3]; float max[3]; uint32_t id; };
class ReplicaGrid {
public:
    explicit ReplicaGrid(float cell = 4.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbReplicaGrid* b) {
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
    struct Item { uint64_t k; const AabbReplicaGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbReplicaGrid& a, const AabbReplicaGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// TileVecLite: 3-component vector helpers.
struct TileVecLite { float x, y, z; };
inline TileVecLite operator+(TileVecLite a, TileVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TileVecLite operator-(TileVecLite a, TileVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TileVecLite operator*(TileVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TileVecLite a, TileVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TileVecLite cross(TileVecLite a, TileVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TileVecLite a) { return std::sqrt(dot(a, a)); }
inline TileVecLite normalize(TileVecLite a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : TileVecLite{0, 0, 0}; }
inline TileVecLite lerp(TileVecLite a, TileVecLite b, float t) { return a + (b - a) * t; }

// SlotGridStable: uniform spatial hash, cell size 32, collects overlapping AABB pairs.
struct AabbSlotGridStable { float min[3]; float max[3]; uint32_t id; };
class SlotGridStable {
public:
    explicit SlotGridStable(float cell = 32.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbSlotGridStable* b) {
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
    struct Item { uint64_t k; const AabbSlotGridStable* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbSlotGridStable& a, const AabbSlotGridStable& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// AnchorTable: reflected CRC table for polynomial 0x10FF2AB5.
static const uint32_t kAnchorTable[256] = {
    0x00000000u, 0x0EBA410Bu, 0x1D748216u, 0x13CEC31Du, 0x1B175147u, 0x15AD104Cu,
    0x0663D351u, 0x08D9925Au, 0x17D0F7E5u, 0x196AB6EEu, 0x0AA475F3u, 0x041E34F8u,
    0x0CC7A6A2u, 0x027DE7A9u, 0x11B324B4u, 0x1F0965BFu, 0x0E5FBAA1u, 0x00E5FBAAu,
    0x132B38B7u, 0x1D9179BCu, 0x1548EBE6u, 0x1BF2AAEDu, 0x083C69F0u, 0x068628FBu,
    0x198F4D44u, 0x17350C4Fu, 0x04FBCF52u, 0x0A418E59u, 0x02981C03u, 0x0C225D08u,
    0x1FEC9E15u, 0x1156DF1Eu, 0x1CBF7542u, 0x12053449u, 0x01CBF754u, 0x0F71B65Fu,
    0x07A82405u, 0x0912650Eu, 0x1ADCA613u, 0x1466E718u, 0x0B6F82A7u, 0x05D5C3ACu,
    0x161B00B1u, 0x18A141BAu, 0x1078D3E0u, 0x1EC292EBu, 0x0D0C51F6u, 0x03B610FDu,
    0x12E0CFE3u, 0x1C5A8EE8u, 0x0F944DF5u, 0x012E0CFEu, 0x09F79EA4u, 0x074DDFAFu,
    0x14831CB2u, 0x1A395DB9u, 0x05303806u, 0x0B8A790Du, 0x1844BA10u, 0x16FEFB1Bu,
    0x1E276941u, 0x109D284Au, 0x0353EB57u, 0x0DE9AA5Cu, 0x1880BFEFu, 0x163AFEE4u,
    0x05F43DF9u, 0x0B4E7CF2u, 0x0397EEA8u, 0x0D2DAFA3u, 0x1EE36CBEu, 0x10592DB5u,
    0x0F50480Au, 0x01EA0901u, 0x1224CA1Cu, 0x1C9E8B17u, 0x1447194Du, 0x1AFD5846u,
    0x09339B5Bu, 0x0789DA50u, 0x16DF054Eu, 0x18654445u, 0x0BAB8758u, 0x0511C653u,
    0x0DC85409u, 0x03721502u, 0x10BCD61Fu, 0x1E069714u, 0x010FF2ABu, 0x0FB5B3A0u,
    0x1C7B70BDu, 0x12C131B6u, 0x1A18A3ECu, 0x14A2E2E7u, 0x076C21FAu, 0x09D660F1u,
    0x043FCAADu, 0x0A858BA6u, 0x194B48BBu, 0x17F109B0u, 0x1F289BEAu, 0x1192DAE1u,
    0x025C19FCu, 0x0CE658F7u, 0x13EF3D48u, 0x1D557C43u, 0x0E9BBF5Eu, 0x0021FE55u,
    0x08F86C0Fu, 0x06422D04u, 0x158CEE19u, 0x1B36AF12u, 0x0A60700Cu, 0x04DA3107u,
    0x1714F21Au, 0x19AEB311u, 0x1177214Bu, 0x1FCD6040u, 0x0C03A35Du, 0x02B9E256u,
    0x1DB087E9u, 0x130AC6E2u, 0x00C405FFu, 0x0E7E44F4u, 0x06A7D6AEu, 0x081D97A5u,
    0x1BD354B8u, 0x156915B3u, 0x10FF2AB5u, 0x1E456BBEu, 0x0D8BA8A3u, 0x0331E9A8u,
    0x0BE87BF2u, 0x05523AF9u, 0x169CF9E4u, 0x1826B8EFu, 0x072FDD50u, 0x09959C5Bu,
    0x1A5B5F46u, 0x14E11E4Du, 0x1C388C17u, 0x1282CD1Cu, 0x014C0E01u, 0x0FF64F0Au,
    0x1EA09014u, 0x101AD11Fu, 0x03D41202u, 0x0D6E5309u, 0x05B7C153u, 0x0B0D8058u,
    0x18C34345u, 0x1679024Eu, 0x097067F1u, 0x07CA26FAu, 0x1404E5E7u, 0x1ABEA4ECu,
    0x126736B6u, 0x1CDD77BDu, 0x0F13B4A0u, 0x01A9F5ABu, 0x0C405FF7u, 0x02FA1EFCu,
    0x1134DDE1u, 0x1F8E9CEAu, 0x17570EB0u, 0x19ED4FBBu, 0x0A238CA6u, 0x0499CDADu,
    0x1B90A812u, 0x152AE919u, 0x06E42A04u, 0x085E6B0Fu, 0x0087F955u, 0x0E3DB85Eu,
    0x1DF37B43u, 0x13493A48u, 0x021FE556u, 0x0CA5A45Du, 0x1F6B6740u, 0x11D1264Bu,
    0x1908B411u, 0x17B2F51Au, 0x047C3607u, 0x0AC6770Cu, 0x15CF12B3u, 0x1B7553B8u,
    0x08BB90A5u, 0x0601D1AEu, 0x0ED843F4u, 0x006202FFu, 0x13ACC1E2u, 0x1D1680E9u,
    0x087F955Au, 0x06C5D451u, 0x150B174Cu, 0x1BB15647u, 0x1368C41Du, 0x1DD28516u,
    0x0E1C460Bu, 0x00A60700u, 0x1FAF62BFu, 0x111523B4u, 0x02DBE0A9u, 0x0C61A1A2u,
    0x04B833F8u, 0x0A0272F3u, 0x19CCB1EEu, 0x1776F0E5u, 0x06202FFBu, 0x089A6EF0u,
    0x1B54ADEDu, 0x15EEECE6u, 0x1D377EBCu, 0x138D3FB7u, 0x0043FCAAu, 0x0EF9BDA1u,
    0x11F0D81Eu, 0x1F4A9915u, 0x0C845A08u, 0x023E1B03u, 0x0AE78959u, 0x045DC852u,
    0x17930B4Fu, 0x19294A44u, 0x14C0E018u, 0x1A7AA113u, 0x09B4620Eu, 0x070E2305u,
    0x0FD7B15Fu, 0x016DF054u, 0x12A33349u, 0x1C197242u, 0x031017FDu, 0x0DAA56F6u,
    0x1E6495EBu, 0x10DED4E0u, 0x180746BAu, 0x16BD07B1u, 0x0573C4ACu, 0x0BC985A7u,
    0x1A9F5AB9u, 0x14251BB2u, 0x07EBD8AFu, 0x095199A4u, 0x01880BFEu, 0x0F324AF5u,
    0x1CFC89E8u, 0x1246C8E3u, 0x0D4FAD5Cu, 0x03F5EC57u, 0x103B2F4Au, 0x1E816E41u,
    0x1658FC1Bu, 0x18E2BD10u, 0x0B2C7E0Du, 0x05963F06u,
};
inline uint32_t crcAnchorTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kAnchorTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// CellGrid: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbCellGrid { float min[3]; float max[3]; uint32_t id; };
class CellGrid {
public:
    explicit CellGrid(float cell = 8.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbCellGrid* b) {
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
    struct Item { uint64_t k; const AabbCellGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbCellGrid& a, const AabbCellGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// LaneGrid: uniform spatial hash, cell size 32, collects overlapping AABB pairs.
struct AabbLaneGrid { float min[3]; float max[3]; uint32_t id; };
class LaneGrid {
public:
    explicit LaneGrid(float cell = 32.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbLaneGrid* b) {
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
    struct Item { uint64_t k; const AabbLaneGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbLaneGrid& a, const AabbLaneGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// LayerVecMt: 3-component vector helpers.
struct LayerVecMt { float x, y, z; };
inline LayerVecMt operator+(LayerVecMt a, LayerVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVecMt operator-(LayerVecMt a, LayerVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVecMt operator*(LayerVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVecMt a, LayerVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVecMt cross(LayerVecMt a, LayerVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVecMt a) { return std::sqrt(dot(a, a)); }
inline LayerVecMt normalize(LayerVecMt a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : LayerVecMt{0, 0, 0}; }
inline LayerVecMt lerp(LayerVecMt a, LayerVecMt b, float t) { return a + (b - a) * t; }

// RegionVecSparse: 3-component vector helpers.
struct RegionVecSparse { float x, y, z; };
inline RegionVecSparse operator+(RegionVecSparse a, RegionVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVecSparse operator-(RegionVecSparse a, RegionVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVecSparse operator*(RegionVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVecSparse a, RegionVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVecSparse cross(RegionVecSparse a, RegionVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVecSparse a) { return std::sqrt(dot(a, a)); }
inline RegionVecSparse normalize(RegionVecSparse a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : RegionVecSparse{0, 0, 0}; }
inline RegionVecSparse lerp(RegionVecSparse a, RegionVecSparse b, float t) { return a + (b - a) * t; }

// PixelVec: 3-component vector helpers.
struct PixelVec { float x, y, z; };
inline PixelVec operator+(PixelVec a, PixelVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVec operator-(PixelVec a, PixelVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVec operator*(PixelVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVec a, PixelVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVec cross(PixelVec a, PixelVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVec a) { return std::sqrt(dot(a, a)); }
inline PixelVec normalize(PixelVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : PixelVec{0, 0, 0}; }
inline PixelVec lerp(PixelVec a, PixelVec b, float t) { return a + (b - a) * t; }

// TokenGridPacked: uniform spatial hash, cell size 32, collects overlapping AABB pairs.
struct AabbTokenGridPacked { float min[3]; float max[3]; uint32_t id; };
class TokenGridPacked {
public:
    explicit TokenGridPacked(float cell = 32.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbTokenGridPacked* b) {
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
    struct Item { uint64_t k; const AabbTokenGridPacked* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbTokenGridPacked& a, const AabbTokenGridPacked& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// BatchVecShared: 3-component vector helpers.
struct BatchVecShared { float x, y, z; };
inline BatchVecShared operator+(BatchVecShared a, BatchVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BatchVecShared operator-(BatchVecShared a, BatchVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BatchVecShared operator*(BatchVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BatchVecShared a, BatchVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BatchVecShared cross(BatchVecShared a, BatchVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BatchVecShared a) { return std::sqrt(dot(a, a)); }
inline BatchVecShared normalize(BatchVecShared a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : BatchVecShared{0, 0, 0}; }
inline BatchVecShared lerp(BatchVecShared a, BatchVecShared b, float t) { return a + (b - a) * t; }

// FenceGridOrdered: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbFenceGridOrdered { float min[3]; float max[3]; uint32_t id; };
class FenceGridOrdered {
public:
    explicit FenceGridOrdered(float cell = 4.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbFenceGridOrdered* b) {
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
    struct Item { uint64_t k; const AabbFenceGridOrdered* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbFenceGridOrdered& a, const AabbFenceGridOrdered& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// LaneVecOrdered: 3-component vector helpers.
struct LaneVecOrdered { float x, y, z; };
inline LaneVecOrdered operator+(LaneVecOrdered a, LaneVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVecOrdered operator-(LaneVecOrdered a, LaneVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVecOrdered operator*(LaneVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVecOrdered a, LaneVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVecOrdered cross(LaneVecOrdered a, LaneVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVecOrdered a) { return std::sqrt(dot(a, a)); }
inline LaneVecOrdered normalize(LaneVecOrdered a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : LaneVecOrdered{0, 0, 0}; }
inline LaneVecOrdered lerp(LaneVecOrdered a, LaneVecOrdered b, float t) { return a + (b - a) * t; }

// ChunkGrid: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbChunkGrid { float min[3]; float max[3]; uint32_t id; };
class ChunkGrid {
public:
    explicit ChunkGrid(float cell = 2.0f) : inv_(1.0f / cell) {}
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

// InputGrid: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbInputGrid { float min[3]; float max[3]; uint32_t id; };
class InputGrid {
public:
    explicit InputGrid(float cell = 8.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbInputGrid* b) {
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
    struct Item { uint64_t k; const AabbInputGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbInputGrid& a, const AabbInputGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

} // namespace ath::physics
