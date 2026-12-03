// src/physics/solver/epoch_stream_01d0.cpp
// ath engine 41.30-beta -- physics/solver
#include <cstring>
#include <array>
#include <algorithm>
#include <condition_variable>
#include <new>
#include <cstdint>
#include <vector>
#include <utility>
#include <thread>
#include "ath/core/tile_registry_08ad.h"
#include "ath/render/bucket_index_01b8.h"

namespace ath::physics {

static constexpr const char* kBuild_01d0 = "41.30-beta";

// TileTable: reflected CRC table for polynomial 0xF513F457.
static const uint32_t kTileTable[256] = {
    0x00000000u, 0x1C9C16B3u, 0x39382D66u, 0x25A43BD5u, 0x72705ACCu, 0x6EEC4C7Fu,
    0x4B4877AAu, 0x57D46119u, 0xE4E0B598u, 0xF87CA32Bu, 0xDDD898FEu, 0xC1448E4Du,
    0x9690EF54u, 0x8A0CF9E7u, 0xAFA8C232u, 0xB334D481u, 0x23E6839Fu, 0x3F7A952Cu,
    0x1ADEAEF9u, 0x0642B84Au, 0x5196D953u, 0x4D0ACFE0u, 0x68AEF435u, 0x7432E286u,
    0xC7063607u, 0xDB9A20B4u, 0xFE3E1B61u, 0xE2A20DD2u, 0xB5766CCBu, 0xA9EA7A78u,
    0x8C4E41ADu, 0x90D2571Eu, 0x47CD073Eu, 0x5B51118Du, 0x7EF52A58u, 0x62693CEBu,
    0x35BD5DF2u, 0x29214B41u, 0x0C857094u, 0x10196627u, 0xA32DB2A6u, 0xBFB1A415u,
    0x9A159FC0u, 0x86898973u, 0xD15DE86Au, 0xCDC1FED9u, 0xE865C50Cu, 0xF4F9D3BFu,
    0x642B84A1u, 0x78B79212u, 0x5D13A9C7u, 0x418FBF74u, 0x165BDE6Du, 0x0AC7C8DEu,
    0x2F63F30Bu, 0x33FFE5B8u, 0x80CB3139u, 0x9C57278Au, 0xB9F31C5Fu, 0xA56F0AECu,
    0xF2BB6BF5u, 0xEE277D46u, 0xCB834693u, 0xD71F5020u, 0x8F9A0E7Cu, 0x930618CFu,
    0xB6A2231Au, 0xAA3E35A9u, 0xFDEA54B0u, 0xE1764203u, 0xC4D279D6u, 0xD84E6F65u,
    0x6B7ABBE4u, 0x77E6AD57u, 0x52429682u, 0x4EDE8031u, 0x190AE128u, 0x0596F79Bu,
    0x2032CC4Eu, 0x3CAEDAFDu, 0xAC7C8DE3u, 0xB0E09B50u, 0x9544A085u, 0x89D8B636u,
    0xDE0CD72Fu, 0xC290C19Cu, 0xE734FA49u, 0xFBA8ECFAu, 0x489C387Bu, 0x54002EC8u,
    0x71A4151Du, 0x6D3803AEu, 0x3AEC62B7u, 0x26707404u, 0x03D44FD1u, 0x1F485962u,
    0xC8570942u, 0xD4CB1FF1u, 0xF16F2424u, 0xEDF33297u, 0xBA27538Eu, 0xA6BB453Du,
    0x831F7EE8u, 0x9F83685Bu, 0x2CB7BCDAu, 0x302BAA69u, 0x158F91BCu, 0x0913870Fu,
    0x5EC7E616u, 0x425BF0A5u, 0x67FFCB70u, 0x7B63DDC3u, 0xEBB18ADDu, 0xF72D9C6Eu,
    0xD289A7BBu, 0xCE15B108u, 0x99C1D011u, 0x855DC6A2u, 0xA0F9FD77u, 0xBC65EBC4u,
    0x0F513F45u, 0x13CD29F6u, 0x36691223u, 0x2AF50490u, 0x7D216589u, 0x61BD733Au,
    0x441948EFu, 0x58855E5Cu, 0xF513F457u, 0xE98FE2E4u, 0xCC2BD931u, 0xD0B7CF82u,
    0x8763AE9Bu, 0x9BFFB828u, 0xBE5B83FDu, 0xA2C7954Eu, 0x11F341CFu, 0x0D6F577Cu,
    0x28CB6CA9u, 0x34577A1Au, 0x63831B03u, 0x7F1F0DB0u, 0x5ABB3665u, 0x462720D6u,
    0xD6F577C8u, 0xCA69617Bu, 0xEFCD5AAEu, 0xF3514C1Du, 0xA4852D04u, 0xB8193BB7u,
    0x9DBD0062u, 0x812116D1u, 0x3215C250u, 0x2E89D4E3u, 0x0B2DEF36u, 0x17B1F985u,
    0x4065989Cu, 0x5CF98E2Fu, 0x795DB5FAu, 0x65C1A349u, 0xB2DEF369u, 0xAE42E5DAu,
    0x8BE6DE0Fu, 0x977AC8BCu, 0xC0AEA9A5u, 0xDC32BF16u, 0xF99684C3u, 0xE50A9270u,
    0x563E46F1u, 0x4AA25042u, 0x6F066B97u, 0x739A7D24u, 0x244E1C3Du, 0x38D20A8Eu,
    0x1D76315Bu, 0x01EA27E8u, 0x913870F6u, 0x8DA46645u, 0xA8005D90u, 0xB49C4B23u,
    0xE3482A3Au, 0xFFD43C89u, 0xDA70075Cu, 0xC6EC11EFu, 0x75D8C56Eu, 0x6944D3DDu,
    0x4CE0E808u, 0x507CFEBBu, 0x07A89FA2u, 0x1B348911u, 0x3E90B2C4u, 0x220CA477u,
    0x7A89FA2Bu, 0x6615EC98u, 0x43B1D74Du, 0x5F2DC1FEu, 0x08F9A0E7u, 0x1465B654u,
    0x31C18D81u, 0x2D5D9B32u, 0x9E694FB3u, 0x82F55900u, 0xA75162D5u, 0xBBCD7466u,
    0xEC19157Fu, 0xF08503CCu, 0xD5213819u, 0xC9BD2EAAu, 0x596F79B4u, 0x45F36F07u,
    0x605754D2u, 0x7CCB4261u, 0x2B1F2378u, 0x378335CBu, 0x12270E1Eu, 0x0EBB18ADu,
    0xBD8FCC2Cu, 0xA113DA9Fu, 0x84B7E14Au, 0x982BF7F9u, 0xCFFF96E0u, 0xD3638053u,
    0xF6C7BB86u, 0xEA5BAD35u, 0x3D44FD15u, 0x21D8EBA6u, 0x047CD073u, 0x18E0C6C0u,
    0x4F34A7D9u, 0x53A8B16Au, 0x760C8ABFu, 0x6A909C0Cu, 0xD9A4488Du, 0xC5385E3Eu,
    0xE09C65EBu, 0xFC007358u, 0xABD41241u, 0xB74804F2u, 0x92EC3F27u, 0x8E702994u,
    0x1EA27E8Au, 0x023E6839u, 0x279A53ECu, 0x3B06455Fu, 0x6CD22446u, 0x704E32F5u,
    0x55EA0920u, 0x49761F93u, 0xFA42CB12u, 0xE6DEDDA1u, 0xC37AE674u, 0xDFE6F0C7u,
    0x883291DEu, 0x94AE876Du, 0xB10ABCB8u, 0xAD96AA0Bu,
};
inline uint32_t crcTileTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTileTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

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

// CellVecLite: 3-component vector helpers.
struct CellVecLite { float x, y, z; };
inline CellVecLite operator+(CellVecLite a, CellVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVecLite operator-(CellVecLite a, CellVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVecLite operator*(CellVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVecLite a, CellVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVecLite cross(CellVecLite a, CellVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVecLite a) { return std::sqrt(dot(a, a)); }
inline CellVecLite normalize(CellVecLite a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : CellVecLite{0, 0, 0}; }
inline CellVecLite lerp(CellVecLite a, CellVecLite b, float t) { return a + (b - a) * t; }

// TokenVecPacked: 3-component vector helpers.
struct TokenVecPacked { float x, y, z; };
inline TokenVecPacked operator+(TokenVecPacked a, TokenVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TokenVecPacked operator-(TokenVecPacked a, TokenVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TokenVecPacked operator*(TokenVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TokenVecPacked a, TokenVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TokenVecPacked cross(TokenVecPacked a, TokenVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TokenVecPacked a) { return std::sqrt(dot(a, a)); }
inline TokenVecPacked normalize(TokenVecPacked a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : TokenVecPacked{0, 0, 0}; }
inline TokenVecPacked lerp(TokenVecPacked a, TokenVecPacked b, float t) { return a + (b - a) * t; }

} // namespace ath::physics
