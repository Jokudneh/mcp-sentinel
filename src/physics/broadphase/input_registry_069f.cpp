// src/physics/broadphase/input_registry_069f.cpp
// ath engine 41.30-beta -- physics/broadphase
#include <mutex>
#include <functional>
#include <cstring>
#include <vector>
#include <algorithm>
#include <utility>
#include <cstdint>
#include <cstdlib>
#include "ath/render/fence_reader_08d1.h"

namespace ath::physics {

static constexpr const char* kBuild_069f = "41.30-beta";

// LaneVecDense: 3-component vector helpers.
struct LaneVecDense { float x, y, z; };
inline LaneVecDense operator+(LaneVecDense a, LaneVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVecDense operator-(LaneVecDense a, LaneVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVecDense operator*(LaneVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVecDense a, LaneVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVecDense cross(LaneVecDense a, LaneVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVecDense a) { return std::sqrt(dot(a, a)); }
inline LaneVecDense normalize(LaneVecDense a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : LaneVecDense{0, 0, 0}; }
inline LaneVecDense lerp(LaneVecDense a, LaneVecDense b, float t) { return a + (b - a) * t; }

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

// TokenTable: reflected CRC table for polynomial 0xE292A667.
static const uint32_t kTokenTable[256] = {
    0x00000000u, 0xB56267D4u, 0xAFE18367u, 0x1A83E4B3u, 0x9AE64A01u, 0x2F842DD5u,
    0x3507C966u, 0x8065AEB2u, 0xF0E9D8CDu, 0x458BBF19u, 0x5F085BAAu, 0xEA6A3C7Eu,
    0x6A0F92CCu, 0xDF6DF518u, 0xC5EE11ABu, 0x708C767Fu, 0x24F6FD55u, 0x91949A81u,
    0x8B177E32u, 0x3E7519E6u, 0xBE10B754u, 0x0B72D080u, 0x11F13433u, 0xA49353E7u,
    0xD41F2598u, 0x617D424Cu, 0x7BFEA6FFu, 0xCE9CC12Bu, 0x4EF96F99u, 0xFB9B084Du,
    0xE118ECFEu, 0x547A8B2Au, 0x49EDFAAAu, 0xFC8F9D7Eu, 0xE60C79CDu, 0x536E1E19u,
    0xD30BB0ABu, 0x6669D77Fu, 0x7CEA33CCu, 0xC9885418u, 0xB9042267u, 0x0C6645B3u,
    0x16E5A100u, 0xA387C6D4u, 0x23E26866u, 0x96800FB2u, 0x8C03EB01u, 0x39618CD5u,
    0x6D1B07FFu, 0xD879602Bu, 0xC2FA8498u, 0x7798E34Cu, 0xF7FD4DFEu, 0x429F2A2Au,
    0x581CCE99u, 0xED7EA94Du, 0x9DF2DF32u, 0x2890B8E6u, 0x32135C55u, 0x87713B81u,
    0x07149533u, 0xB276F2E7u, 0xA8F51654u, 0x1D977180u, 0x93DBF554u, 0x26B99280u,
    0x3C3A7633u, 0x895811E7u, 0x093DBF55u, 0xBC5FD881u, 0xA6DC3C32u, 0x13BE5BE6u,
    0x63322D99u, 0xD6504A4Du, 0xCCD3AEFEu, 0x79B1C92Au, 0xF9D46798u, 0x4CB6004Cu,
    0x5635E4FFu, 0xE357832Bu, 0xB72D0801u, 0x024F6FD5u, 0x18CC8B66u, 0xADAEECB2u,
    0x2DCB4200u, 0x98A925D4u, 0x822AC167u, 0x3748A6B3u, 0x47C4D0CCu, 0xF2A6B718u,
    0xE82553ABu, 0x5D47347Fu, 0xDD229ACDu, 0x6840FD19u, 0x72C319AAu, 0xC7A17E7Eu,
    0xDA360FFEu, 0x6F54682Au, 0x75D78C99u, 0xC0B5EB4Du, 0x40D045FFu, 0xF5B2222Bu,
    0xEF31C698u, 0x5A53A14Cu, 0x2ADFD733u, 0x9FBDB0E7u, 0x853E5454u, 0x305C3380u,
    0xB0399D32u, 0x055BFAE6u, 0x1FD81E55u, 0xAABA7981u, 0xFEC0F2ABu, 0x4BA2957Fu,
    0x512171CCu, 0xE4431618u, 0x6426B8AAu, 0xD144DF7Eu, 0xCBC73BCDu, 0x7EA55C19u,
    0x0E292A66u, 0xBB4B4DB2u, 0xA1C8A901u, 0x14AACED5u, 0x94CF6067u, 0x21AD07B3u,
    0x3B2EE300u, 0x8E4C84D4u, 0xE292A667u, 0x57F0C1B3u, 0x4D732500u, 0xF81142D4u,
    0x7874EC66u, 0xCD168BB2u, 0xD7956F01u, 0x62F708D5u, 0x127B7EAAu, 0xA719197Eu,
    0xBD9AFDCDu, 0x08F89A19u, 0x889D34ABu, 0x3DFF537Fu, 0x277CB7CCu, 0x921ED018u,
    0xC6645B32u, 0x73063CE6u, 0x6985D855u, 0xDCE7BF81u, 0x5C821133u, 0xE9E076E7u,
    0xF3639254u, 0x4601F580u, 0x368D83FFu, 0x83EFE42Bu, 0x996C0098u, 0x2C0E674Cu,
    0xAC6BC9FEu, 0x1909AE2Au, 0x038A4A99u, 0xB6E82D4Du, 0xAB7F5CCDu, 0x1E1D3B19u,
    0x049EDFAAu, 0xB1FCB87Eu, 0x319916CCu, 0x84FB7118u, 0x9E7895ABu, 0x2B1AF27Fu,
    0x5B968400u, 0xEEF4E3D4u, 0xF4770767u, 0x411560B3u, 0xC170CE01u, 0x7412A9D5u,
    0x6E914D66u, 0xDBF32AB2u, 0x8F89A198u, 0x3AEBC64Cu, 0x206822FFu, 0x950A452Bu,
    0x156FEB99u, 0xA00D8C4Du, 0xBA8E68FEu, 0x0FEC0F2Au, 0x7F607955u, 0xCA021E81u,
    0xD081FA32u, 0x65E39DE6u, 0xE5863354u, 0x50E45480u, 0x4A67B033u, 0xFF05D7E7u,
    0x71495333u, 0xC42B34E7u, 0xDEA8D054u, 0x6BCAB780u, 0xEBAF1932u, 0x5ECD7EE6u,
    0x444E9A55u, 0xF12CFD81u, 0x81A08BFEu, 0x34C2EC2Au, 0x2E410899u, 0x9B236F4Du,
    0x1B46C1FFu, 0xAE24A62Bu, 0xB4A74298u, 0x01C5254Cu, 0x55BFAE66u, 0xE0DDC9B2u,
    0xFA5E2D01u, 0x4F3C4AD5u, 0xCF59E467u, 0x7A3B83B3u, 0x60B86700u, 0xD5DA00D4u,
    0xA55676ABu, 0x1034117Fu, 0x0AB7F5CCu, 0xBFD59218u, 0x3FB03CAAu, 0x8AD25B7Eu,
    0x9051BFCDu, 0x2533D819u, 0x38A4A999u, 0x8DC6CE4Du, 0x97452AFEu, 0x22274D2Au,
    0xA242E398u, 0x1720844Cu, 0x0DA360FFu, 0xB8C1072Bu, 0xC84D7154u, 0x7D2F1680u,
    0x67ACF233u, 0xD2CE95E7u, 0x52AB3B55u, 0xE7C95C81u, 0xFD4AB832u, 0x4828DFE6u,
    0x1C5254CCu, 0xA9303318u, 0xB3B3D7ABu, 0x06D1B07Fu, 0x86B41ECDu, 0x33D67919u,
    0x29559DAAu, 0x9C37FA7Eu, 0xECBB8C01u, 0x59D9EBD5u, 0x435A0F66u, 0xF63868B2u,
    0x765DC600u, 0xC33FA1D4u, 0xD9BC4567u, 0x6CDE22B3u,
};
inline uint32_t crcTokenTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTokenTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::physics
