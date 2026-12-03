// src/physics/broadphase/anchor_index_05d0.inl
// ath engine 41.30-beta -- physics/broadphase
#include <string>
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <utility>
#include <vector>
#include "ath/ui/glyph_ring_0a42.h"
#include "ath/audio/glyph_cache_0c0d.h"

namespace ath::physics {

static constexpr const char* kBuild_05d0 = "41.30-beta";

// TileGrid: uniform spatial hash, cell size 2, collects overlapping AABB pairs.
struct AabbTileGrid { float min[3]; float max[3]; uint32_t id; };
class TileGrid {
public:
    explicit TileGrid(float cell = 2.0f) : inv_(1.0f / cell) {}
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

// FenceTable: reflected CRC table for polynomial 0x9A10F74D.
static const uint32_t kFenceTable[256] = {
    0x00000000u, 0x4A849E2Fu, 0x95093C5Eu, 0xDF8DA271u, 0x1E339627u, 0x54B70808u,
    0x8B3AAA79u, 0xC1BE3456u, 0x3C672C4Eu, 0x76E3B261u, 0xA96E1010u, 0xE3EA8E3Fu,
    0x2254BA69u, 0x68D02446u, 0xB75D8637u, 0xFDD91818u, 0x78CE589Cu, 0x324AC6B3u,
    0xEDC764C2u, 0xA743FAEDu, 0x66FDCEBBu, 0x2C795094u, 0xF3F4F2E5u, 0xB9706CCAu,
    0x44A974D2u, 0x0E2DEAFDu, 0xD1A0488Cu, 0x9B24D6A3u, 0x5A9AE2F5u, 0x101E7CDAu,
    0xCF93DEABu, 0x85174084u, 0xF19CB138u, 0xBB182F17u, 0x64958D66u, 0x2E111349u,
    0xEFAF271Fu, 0xA52BB930u, 0x7AA61B41u, 0x3022856Eu, 0xCDFB9D76u, 0x877F0359u,
    0x58F2A128u, 0x12763F07u, 0xD3C80B51u, 0x994C957Eu, 0x46C1370Fu, 0x0C45A920u,
    0x8952E9A4u, 0xC3D6778Bu, 0x1C5BD5FAu, 0x56DF4BD5u, 0x97617F83u, 0xDDE5E1ACu,
    0x026843DDu, 0x48ECDDF2u, 0xB535C5EAu, 0xFFB15BC5u, 0x203CF9B4u, 0x6AB8679Bu,
    0xAB0653CDu, 0xE182CDE2u, 0x3E0F6F93u, 0x748BF1BCu, 0xD7188CEBu, 0x9D9C12C4u,
    0x4211B0B5u, 0x08952E9Au, 0xC92B1ACCu, 0x83AF84E3u, 0x5C222692u, 0x16A6B8BDu,
    0xEB7FA0A5u, 0xA1FB3E8Au, 0x7E769CFBu, 0x34F202D4u, 0xF54C3682u, 0xBFC8A8ADu,
    0x60450ADCu, 0x2AC194F3u, 0xAFD6D477u, 0xE5524A58u, 0x3ADFE829u, 0x705B7606u,
    0xB1E54250u, 0xFB61DC7Fu, 0x24EC7E0Eu, 0x6E68E021u, 0x93B1F839u, 0xD9356616u,
    0x06B8C467u, 0x4C3C5A48u, 0x8D826E1Eu, 0xC706F031u, 0x188B5240u, 0x520FCC6Fu,
    0x26843DD3u, 0x6C00A3FCu, 0xB38D018Du, 0xF9099FA2u, 0x38B7ABF4u, 0x723335DBu,
    0xADBE97AAu, 0xE73A0985u, 0x1AE3119Du, 0x50678FB2u, 0x8FEA2DC3u, 0xC56EB3ECu,
    0x04D087BAu, 0x4E541995u, 0x91D9BBE4u, 0xDB5D25CBu, 0x5E4A654Fu, 0x14CEFB60u,
    0xCB435911u, 0x81C7C73Eu, 0x4079F368u, 0x0AFD6D47u, 0xD570CF36u, 0x9FF45119u,
    0x622D4901u, 0x28A9D72Eu, 0xF724755Fu, 0xBDA0EB70u, 0x7C1EDF26u, 0x369A4109u,
    0xE917E378u, 0xA3937D57u, 0x9A10F74Du, 0xD0946962u, 0x0F19CB13u, 0x459D553Cu,
    0x8423616Au, 0xCEA7FF45u, 0x112A5D34u, 0x5BAEC31Bu, 0xA677DB03u, 0xECF3452Cu,
    0x337EE75Du, 0x79FA7972u, 0xB8444D24u, 0xF2C0D30Bu, 0x2D4D717Au, 0x67C9EF55u,
    0xE2DEAFD1u, 0xA85A31FEu, 0x77D7938Fu, 0x3D530DA0u, 0xFCED39F6u, 0xB669A7D9u,
    0x69E405A8u, 0x23609B87u, 0xDEB9839Fu, 0x943D1DB0u, 0x4BB0BFC1u, 0x013421EEu,
    0xC08A15B8u, 0x8A0E8B97u, 0x558329E6u, 0x1F07B7C9u, 0x6B8C4675u, 0x2108D85Au,
    0xFE857A2Bu, 0xB401E404u, 0x75BFD052u, 0x3F3B4E7Du, 0xE0B6EC0Cu, 0xAA327223u,
    0x57EB6A3Bu, 0x1D6FF414u, 0xC2E25665u, 0x8866C84Au, 0x49D8FC1Cu, 0x035C6233u,
    0xDCD1C042u, 0x96555E6Du, 0x13421EE9u, 0x59C680C6u, 0x864B22B7u, 0xCCCFBC98u,
    0x0D7188CEu, 0x47F516E1u, 0x9878B490u, 0xD2FC2ABFu, 0x2F2532A7u, 0x65A1AC88u,
    0xBA2C0EF9u, 0xF0A890D6u, 0x3116A480u, 0x7B923AAFu, 0xA41F98DEu, 0xEE9B06F1u,
    0x4D087BA6u, 0x078CE589u, 0xD80147F8u, 0x9285D9D7u, 0x533BED81u, 0x19BF73AEu,
    0xC632D1DFu, 0x8CB64FF0u, 0x716F57E8u, 0x3BEBC9C7u, 0xE4666BB6u, 0xAEE2F599u,
    0x6F5CC1CFu, 0x25D85FE0u, 0xFA55FD91u, 0xB0D163BEu, 0x35C6233Au, 0x7F42BD15u,
    0xA0CF1F64u, 0xEA4B814Bu, 0x2BF5B51Du, 0x61712B32u, 0xBEFC8943u, 0xF478176Cu,
    0x09A10F74u, 0x4325915Bu, 0x9CA8332Au, 0xD62CAD05u, 0x17929953u, 0x5D16077Cu,
    0x829BA50Du, 0xC81F3B22u, 0xBC94CA9Eu, 0xF61054B1u, 0x299DF6C0u, 0x631968EFu,
    0xA2A75CB9u, 0xE823C296u, 0x37AE60E7u, 0x7D2AFEC8u, 0x80F3E6D0u, 0xCA7778FFu,
    0x15FADA8Eu, 0x5F7E44A1u, 0x9EC070F7u, 0xD444EED8u, 0x0BC94CA9u, 0x414DD286u,
    0xC45A9202u, 0x8EDE0C2Du, 0x5153AE5Cu, 0x1BD73073u, 0xDA690425u, 0x90ED9A0Au,
    0x4F60387Bu, 0x05E4A654u, 0xF83DBE4Cu, 0xB2B92063u, 0x6D348212u, 0x27B01C3Du,
    0xE60E286Bu, 0xAC8AB644u, 0x73071435u, 0x39838A1Au,
};
inline uint32_t crcFenceTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SlotGrid: uniform spatial hash, cell size 16, collects overlapping AABB pairs.
struct AabbSlotGrid { float min[3]; float max[3]; uint32_t id; };
class SlotGrid {
public:
    explicit SlotGrid(float cell = 16.0f) : inv_(1.0f / cell) {}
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

// EntryGridSparse: uniform spatial hash, cell size 4, collects overlapping AABB pairs.
struct AabbEntryGridSparse { float min[3]; float max[3]; uint32_t id; };
class EntryGridSparse {
public:
    explicit EntryGridSparse(float cell = 4.0f) : inv_(1.0f / cell) {}
    void clear() { cells_.clear(); }
    void insert(const AabbEntryGridSparse* b) {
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
    struct Item { uint64_t k; const AabbEntryGridSparse* b; };
    int cellOf(float v) const { return static_cast<int>(std::floor(v * inv_)); }
    static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32) | static_cast<uint32_t>(y); }
    static bool overlap(const AabbEntryGridSparse& a, const AabbEntryGridSparse& b) {
        for (int i = 0; i < 3; ++i) if (a.max[i] < b.min[i] || b.max[i] < a.min[i]) return false;
        return true;
    }
    float inv_;
    std::vector<Item> cells_;
};

} // namespace ath::physics
