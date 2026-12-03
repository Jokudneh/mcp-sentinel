// src/physics/broadphase/cursor_arena_05e1.cpp
// ath engine 41.30-beta -- physics/broadphase
#include <functional>
#include <cstdlib>
#include <array>
#include <cmath>
#include <vector>
#include <mutex>
#include <new>

namespace ath::physics {

static constexpr const char* kBuild_05e1 = "41.30-beta";

// LayerGridMt: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbLayerGridMt { float min[3]; float max[3]; uint32_t id; };
class LayerGridMt {
public:
    explicit LayerGridMt(float cell = 2.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbLayerGridMt* b) {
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
    struct Item { uint64_t k; const AabbLayerGridMt* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbLayerGridMt& a, const AabbLayerGridMt& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// FrameVecMt: 3-component vector helpers.
struct FrameVecMt { float x, y, z; };
inline FrameVecMt operator+(FrameVecMt a, FrameVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVecMt operator-(FrameVecMt a, FrameVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVecMt operator*(FrameVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVecMt a, FrameVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVecMt cross(FrameVecMt a, FrameVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVecMt a) { return std::sqrt(dot(a, a)); }
inline FrameVecMt normalize(FrameVecMt a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : FrameVecMt{0, 0, 0}; }
inline FrameVecMt lerp(FrameVecMt a, FrameVecMt b, float t) { return a + (b - a) * t; }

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

// BucketGrid: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbBucketGrid { float min[3]; float max[3]; uint32_t id; };
class BucketGrid {
public:
    explicit BucketGrid(float cell = 2.0f) : inv_(1.0f / cell) {}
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

// CellVec: 3-component vector helpers.
struct CellVec { float x, y, z; };
inline CellVec operator+(CellVec a, CellVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVec operator-(CellVec a, CellVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVec operator*(CellVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVec a, CellVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVec cross(CellVec a, CellVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVec a) { return std::sqrt(dot(a, a)); }
inline CellVec normalize(CellVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : CellVec{0, 0, 0}; }
inline CellVec lerp(CellVec a, CellVec b, float t) { return a + (b - a) * t; }

// BoneTable: reflected CRC table for polynomial 0x17AA22D9.
static const uint32_t kBoneTable[256] = {
    0x00000000u, 0x161C2D2Cu, 0x036C1FEBu, 0x157032C7u, 0x06D83FD6u, 0x10C412FAu,
    0x05B4203Du, 0x13A80D11u, 0x0DB07FACu, 0x1BAC5280u, 0x0EDC6047u, 0x18C04D6Bu,
    0x0B68407Au, 0x1D746D56u, 0x08045F91u, 0x1E1872BDu, 0x1B60FF58u, 0x0D7CD274u,
    0x180CE0B3u, 0x0E10CD9Fu, 0x1DB8C08Eu, 0x0BA4EDA2u, 0x1ED4DF65u, 0x08C8F249u,
    0x16D080F4u, 0x00CCADD8u, 0x15BC9F1Fu, 0x03A0B233u, 0x1008BF22u, 0x0614920Eu,
    0x1364A0C9u, 0x05788DE5u, 0x1995BB03u, 0x0F89962Fu, 0x1AF9A4E8u, 0x0CE589C4u,
    0x1F4D84D5u, 0x0951A9F9u, 0x1C219B3Eu, 0x0A3DB612u, 0x1425C4AFu, 0x0239E983u,
    0x1749DB44u, 0x0155F668u, 0x12FDFB79u, 0x04E1D655u, 0x1191E492u, 0x078DC9BEu,
    0x02F5445Bu, 0x14E96977u, 0x01995BB0u, 0x1785769Cu, 0x042D7B8Du, 0x123156A1u,
    0x07416466u, 0x115D494Au, 0x0F453BF7u, 0x195916DBu, 0x0C29241Cu, 0x1A350930u,
    0x099D0421u, 0x1F81290Du, 0x0AF11BCAu, 0x1CED36E6u, 0x1C7F33B5u, 0x0A631E99u,
    0x1F132C5Eu, 0x090F0172u, 0x1AA70C63u, 0x0CBB214Fu, 0x19CB1388u, 0x0FD73EA4u,
    0x11CF4C19u, 0x07D36135u, 0x12A353F2u, 0x04BF7EDEu, 0x171773CFu, 0x010B5EE3u,
    0x147B6C24u, 0x02674108u, 0x071FCCEDu, 0x1103E1C1u, 0x0473D306u, 0x126FFE2Au,
    0x01C7F33Bu, 0x17DBDE17u, 0x02ABECD0u, 0x14B7C1FCu, 0x0AAFB341u, 0x1CB39E6Du,
    0x09C3ACAAu, 0x1FDF8186u, 0x0C778C97u, 0x1A6BA1BBu, 0x0F1B937Cu, 0x1907BE50u,
    0x05EA88B6u, 0x13F6A59Au, 0x0686975Du, 0x109ABA71u, 0x0332B760u, 0x152E9A4Cu,
    0x005EA88Bu, 0x164285A7u, 0x085AF71Au, 0x1E46DA36u, 0x0B36E8F1u, 0x1D2AC5DDu,
    0x0E82C8CCu, 0x189EE5E0u, 0x0DEED727u, 0x1BF2FA0Bu, 0x1E8A77EEu, 0x08965AC2u,
    0x1DE66805u, 0x0BFA4529u, 0x18524838u, 0x0E4E6514u, 0x1B3E57D3u, 0x0D227AFFu,
    0x133A0842u, 0x0526256Eu, 0x105617A9u, 0x064A3A85u, 0x15E23794u, 0x03FE1AB8u,
    0x168E287Fu, 0x00920553u, 0x17AA22D9u, 0x01B60FF5u, 0x14C63D32u, 0x02DA101Eu,
    0x11721D0Fu, 0x076E3023u, 0x121E02E4u, 0x04022FC8u, 0x1A1A5D75u, 0x0C067059u,
    0x1976429Eu, 0x0F6A6FB2u, 0x1CC262A3u, 0x0ADE4F8Fu, 0x1FAE7D48u, 0x09B25064u,
    0x0CCADD81u, 0x1AD6F0ADu, 0x0FA6C26Au, 0x19BAEF46u, 0x0A12E257u, 0x1C0ECF7Bu,
    0x097EFDBCu, 0x1F62D090u, 0x017AA22Du, 0x17668F01u, 0x0216BDC6u, 0x140A90EAu,
    0x07A29DFBu, 0x11BEB0D7u, 0x04CE8210u, 0x12D2AF3Cu, 0x0E3F99DAu, 0x1823B4F6u,
    0x0D538631u, 0x1B4FAB1Du, 0x08E7A60Cu, 0x1EFB8B20u, 0x0B8BB9E7u, 0x1D9794CBu,
    0x038FE676u, 0x1593CB5Au, 0x00E3F99Du, 0x16FFD4B1u, 0x0557D9A0u, 0x134BF48Cu,
    0x063BC64Bu, 0x1027EB67u, 0x155F6682u, 0x03434BAEu, 0x16337969u, 0x002F5445u,
    0x13875954u, 0x059B7478u, 0x10EB46BFu, 0x06F76B93u, 0x18EF192Eu, 0x0EF33402u,
    0x1B8306C5u, 0x0D9F2BE9u, 0x1E3726F8u, 0x082B0BD4u, 0x1D5B3913u, 0x0B47143Fu,
    0x0BD5116Cu, 0x1DC93C40u, 0x08B90E87u, 0x1EA523ABu, 0x0D0D2EBAu, 0x1B110396u,
    0x0E613151u, 0x187D1C7Du, 0x06656EC0u, 0x107943ECu, 0x0509712Bu, 0x13155C07u,
    0x00BD5116u, 0x16A17C3Au, 0x03D14EFDu, 0x15CD63D1u, 0x10B5EE34u, 0x06A9C318u,
    0x13D9F1DFu, 0x05C5DCF3u, 0x166DD1E2u, 0x0071FCCEu, 0x1501CE09u, 0x031DE325u,
    0x1D059198u, 0x0B19BCB4u, 0x1E698E73u, 0x0875A35Fu, 0x1BDDAE4Eu, 0x0DC18362u,
    0x18B1B1A5u, 0x0EAD9C89u, 0x1240AA6Fu, 0x045C8743u, 0x112CB584u, 0x073098A8u,
    0x149895B9u, 0x0284B895u, 0x17F48A52u, 0x01E8A77Eu, 0x1FF0D5C3u, 0x09ECF8EFu,
    0x1C9CCA28u, 0x0A80E704u, 0x1928EA15u, 0x0F34C739u, 0x1A44F5FEu, 0x0C58D8D2u,
    0x09205537u, 0x1F3C781Bu, 0x0A4C4ADCu, 0x1C5067F0u, 0x0FF86AE1u, 0x19E447CDu,
    0x0C94750Au, 0x1A885826u, 0x04902A9Bu, 0x128C07B7u, 0x07FC3570u, 0x11E0185Cu,
    0x0248154Du, 0x14543861u, 0x01240AA6u, 0x1738278Au,
};
inline uint32_t crcBoneTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBoneTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SocketVecShared: 3-component vector helpers.
struct SocketVecShared { float x, y, z; };
inline SocketVecShared operator+(SocketVecShared a, SocketVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVecShared operator-(SocketVecShared a, SocketVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVecShared operator*(SocketVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVecShared a, SocketVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVecShared cross(SocketVecShared a, SocketVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVecShared a) { return std::sqrt(dot(a, a)); }
inline SocketVecShared normalize(SocketVecShared a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SocketVecShared{0, 0, 0}; }
inline SocketVecShared lerp(SocketVecShared a, SocketVecShared b, float t) { return a + (b - a) * t; }

// LayerVecPacked: 3-component vector helpers.
struct LayerVecPacked { float x, y, z; };
inline LayerVecPacked operator+(LayerVecPacked a, LayerVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVecPacked operator-(LayerVecPacked a, LayerVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVecPacked operator*(LayerVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVecPacked a, LayerVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVecPacked cross(LayerVecPacked a, LayerVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVecPacked a) { return std::sqrt(dot(a, a)); }
inline LayerVecPacked normalize(LayerVecPacked a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : LayerVecPacked{0, 0, 0}; }
inline LayerVecPacked lerp(LayerVecPacked a, LayerVecPacked b, float t) { return a + (b - a) * t; }

// SlotVec: 3-component vector helpers.
struct SlotVec { float x, y, z; };
inline SlotVec operator+(SlotVec a, SlotVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SlotVec operator-(SlotVec a, SlotVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SlotVec operator*(SlotVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SlotVec a, SlotVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SlotVec cross(SlotVec a, SlotVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SlotVec a) { return std::sqrt(dot(a, a)); }
inline SlotVec normalize(SlotVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SlotVec{0, 0, 0}; }
inline SlotVec lerp(SlotVec a, SlotVec b, float t) { return a + (b - a) * t; }

// ReplicaVec: 3-component vector helpers.
struct ReplicaVec { float x, y, z; };
inline ReplicaVec operator+(ReplicaVec a, ReplicaVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVec operator-(ReplicaVec a, ReplicaVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVec operator*(ReplicaVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVec a, ReplicaVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVec cross(ReplicaVec a, ReplicaVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVec a) { return std::sqrt(dot(a, a)); }
inline ReplicaVec normalize(ReplicaVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ReplicaVec{0, 0, 0}; }
inline ReplicaVec lerp(ReplicaVec a, ReplicaVec b, float t) { return a + (b - a) * t; }

// LaneGridLocal: uniform spatial hash, cell size 16, collects overlapping AABB pairs.
struct AabbLaneGridLocal { float min[3]; float max[3]; uint32_t id; };
class LaneGridLocal {
public:
    explicit LaneGridLocal(float cell = 16.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbLaneGridLocal* b) {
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
    struct Item { uint64_t k; const AabbLaneGridLocal* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbLaneGridLocal& a, const AabbLaneGridLocal& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// EpochVec: 3-component vector helpers.
struct EpochVec { float x, y, z; };
inline EpochVec operator+(EpochVec a, EpochVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EpochVec operator-(EpochVec a, EpochVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EpochVec operator*(EpochVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EpochVec a, EpochVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EpochVec cross(EpochVec a, EpochVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EpochVec a) { return std::sqrt(dot(a, a)); }
inline EpochVec normalize(EpochVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : EpochVec{0, 0, 0}; }
inline EpochVec lerp(EpochVec a, EpochVec b, float t) { return a + (b - a) * t; }

// EpochGridPacked: uniform spatial hash, cell size 32, collects overlapping AABB pairs.
struct AabbEpochGridPacked { float min[3]; float max[3]; uint32_t id; };
class EpochGridPacked {
public:
    explicit EpochGridPacked(float cell = 32.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbEpochGridPacked* b) {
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
    struct Item { uint64_t k; const AabbEpochGridPacked* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbEpochGridPacked& a, const AabbEpochGridPacked& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// ReplicaVecShared: 3-component vector helpers.
struct ReplicaVecShared { float x, y, z; };
inline ReplicaVecShared operator+(ReplicaVecShared a, ReplicaVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVecShared operator-(ReplicaVecShared a, ReplicaVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVecShared operator*(ReplicaVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVecShared a, ReplicaVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVecShared cross(ReplicaVecShared a, ReplicaVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVecShared a) { return std::sqrt(dot(a, a)); }
inline ReplicaVecShared normalize(ReplicaVecShared a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ReplicaVecShared{0, 0, 0}; }
inline ReplicaVecShared lerp(ReplicaVecShared a, ReplicaVecShared b, float t) { return a + (b - a) * t; }

// SlotGrid: uniform spatial hash, cell size 8, collects overlapping AABB pairs.
struct AabbSlotGrid { float min[3]; float max[3]; uint32_t id; };
class SlotGrid {
public:
    explicit SlotGrid(float cell = 8.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbSlotGrid* b) {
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
    struct Item { uint64_t k; const AabbSlotGrid* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbSlotGrid& a, const AabbSlotGrid& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

// VoiceGridFast: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbVoiceGridFast { float min[3]; float max[3]; uint32_t id; };
class VoiceGridFast {
public:
    explicit VoiceGridFast(float cell = 4.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbVoiceGridFast* b) {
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
    struct Item { uint64_t k; const AabbVoiceGridFast* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbVoiceGridFast& a, const AabbVoiceGridFast& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

inline uint32_t hashEpochMix(const void* data, size_t n, uint32_t seed = 0x6AC28EF8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE84B13FDu; k = (k << 14) | (k >> 18); k *= 0xDB4D0D89u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xE14B7356u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE84B13FDu; t = (t << 14) | (t >> 18); t *= 0xDB4D0D89u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LayerGridLite: uniform spatial hash, cell size 32, collects overlapping AABB pairs.
struct AabbLayerGridLite { float min[3]; float max[3]; uint32_t id; };
class LayerGridLite {
public:
    explicit LayerGridLite(float cell = 32.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbLayerGridLite* b) {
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
    struct Item { uint64_t k; const AabbLayerGridLite* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbLayerGridLite& a, const AabbLayerGridLite& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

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

// ContactVecOrdered: 3-component vector helpers.
struct ContactVecOrdered { float x, y, z; };
inline ContactVecOrdered operator+(ContactVecOrdered a, ContactVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ContactVecOrdered operator-(ContactVecOrdered a, ContactVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ContactVecOrdered operator*(ContactVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ContactVecOrdered a, ContactVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ContactVecOrdered cross(ContactVecOrdered a, ContactVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ContactVecOrdered a) { return std::sqrt(dot(a, a)); }
inline ContactVecOrdered normalize(ContactVecOrdered a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ContactVecOrdered{0, 0, 0}; }
inline ContactVecOrdered lerp(ContactVecOrdered a, ContactVecOrdered b, float t) { return a + (b - a) * t; }

// BoneSinkDense: ring of formatted log records; oldest overwritten when full.
class BoneSinkDense {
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

// ChunkGrid: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbChunkGrid { float min[3]; float max[3]; uint32_t id; };
class ChunkGrid {
public:
    explicit ChunkGrid(float cell = 4.0f) : inv_(1.0f / cell) {}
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

// BucketVecOrdered: 3-component vector helpers.
struct BucketVecOrdered { float x, y, z; };
inline BucketVecOrdered operator+(BucketVecOrdered a, BucketVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BucketVecOrdered operator-(BucketVecOrdered a, BucketVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BucketVecOrdered operator*(BucketVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BucketVecOrdered a, BucketVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BucketVecOrdered cross(BucketVecOrdered a, BucketVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BucketVecOrdered a) { return std::sqrt(dot(a, a)); }
inline BucketVecOrdered normalize(BucketVecOrdered a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BucketVecOrdered{0, 0, 0}; }
inline BucketVecOrdered lerp(BucketVecOrdered a, BucketVecOrdered b, float t) { return a + (b - a) * t; }

// SlotVecDense: 3-component vector helpers.
struct SlotVecDense { float x, y, z; };
inline SlotVecDense operator+(SlotVecDense a, SlotVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SlotVecDense operator-(SlotVecDense a, SlotVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SlotVecDense operator*(SlotVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SlotVecDense a, SlotVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SlotVecDense cross(SlotVecDense a, SlotVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SlotVecDense a) { return std::sqrt(dot(a, a)); }
inline SlotVecDense normalize(SlotVecDense a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : SlotVecDense{0, 0, 0}; }
inline SlotVecDense lerp(SlotVecDense a, SlotVecDense b, float t) { return a + (b - a) * t; }

// LayerVecOrdered: 3-component vector helpers.
struct LayerVecOrdered { float x, y, z; };
inline LayerVecOrdered operator+(LayerVecOrdered a, LayerVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVecOrdered operator-(LayerVecOrdered a, LayerVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVecOrdered operator*(LayerVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVecOrdered a, LayerVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVecOrdered cross(LayerVecOrdered a, LayerVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVecOrdered a) { return std::sqrt(dot(a, a)); }
inline LayerVecOrdered normalize(LayerVecOrdered a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : LayerVecOrdered{0, 0, 0}; }
inline LayerVecOrdered lerp(LayerVecOrdered a, LayerVecOrdered b, float t) { return a + (b - a) * t; }

// InputVecEx: 3-component vector helpers.
struct InputVecEx { float x, y, z; };
inline InputVecEx operator+(InputVecEx a, InputVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVecEx operator-(InputVecEx a, InputVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVecEx operator*(InputVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVecEx a, InputVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVecEx cross(InputVecEx a, InputVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVecEx a) { return std::sqrt(dot(a, a)); }
inline InputVecEx normalize(InputVecEx a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : InputVecEx{0, 0, 0}; }
inline InputVecEx lerp(InputVecEx a, InputVecEx b, float t) { return a + (b - a) * t; }

// TokenVecLinear: 3-component vector helpers.
struct TokenVecLinear { float x, y, z; };
inline TokenVecLinear operator+(TokenVecLinear a, TokenVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TokenVecLinear operator-(TokenVecLinear a, TokenVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TokenVecLinear operator*(TokenVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TokenVecLinear a, TokenVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TokenVecLinear cross(TokenVecLinear a, TokenVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TokenVecLinear a) { return std::sqrt(dot(a, a)); }
inline TokenVecLinear normalize(TokenVecLinear a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TokenVecLinear{0, 0, 0}; }
inline TokenVecLinear lerp(TokenVecLinear a, TokenVecLinear b, float t) { return a + (b - a) * t; }

// EpochVecOrdered: 3-component vector helpers.
struct EpochVecOrdered { float x, y, z; };
inline EpochVecOrdered operator+(EpochVecOrdered a, EpochVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EpochVecOrdered operator-(EpochVecOrdered a, EpochVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EpochVecOrdered operator*(EpochVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EpochVecOrdered a, EpochVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EpochVecOrdered cross(EpochVecOrdered a, EpochVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EpochVecOrdered a) { return std::sqrt(dot(a, a)); }
inline EpochVecOrdered normalize(EpochVecOrdered a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : EpochVecOrdered{0, 0, 0}; }
inline EpochVecOrdered lerp(EpochVecOrdered a, EpochVecOrdered b, float t) { return a + (b - a) * t; }

} // namespace ath::physics
