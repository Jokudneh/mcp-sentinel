// src/render/shaders/region_window_04e9.cpp
// ath engine 41.30-beta -- render/shaders
#include <new>
#include <string>
#include <thread>
#include <cmath>
#include <utility>
#include <memory>
#include <vector>
#include <mutex>
#include <condition_variable>

namespace ath::render {

static constexpr const char* kBuild_04e9 = "41.30-beta";

// EpochVecDense: 3-component vector helpers.
struct EpochVecDense { float x, y, z; };
inline EpochVecDense operator+(EpochVecDense a, EpochVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EpochVecDense operator-(EpochVecDense a, EpochVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EpochVecDense operator*(EpochVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EpochVecDense a, EpochVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EpochVecDense cross(EpochVecDense a, EpochVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EpochVecDense a) { return std::sqrt(dot(a, a)); }
inline EpochVecDense normalize(EpochVecDense a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : EpochVecDense{0, 0, 0}; }
inline EpochVecDense lerp(EpochVecDense a, EpochVecDense b, float t) { return a + (b - a) * t; }

// NodeTableSparse: reflected CRC table for polynomial 0x4E4C09AD.
static const uint32_t kNodeTableSparse[256] = {
    0x00000000u, 0x4D9BC1D5u, 0x07AF90F1u, 0x4A345124u, 0x0F5F21E2u, 0x42C4E037u,
    0x08F0B113u, 0x456B70C6u, 0x1EBE43C4u, 0x53258211u, 0x1911D335u, 0x548A12E0u,
    0x11E16226u, 0x5C7AA3F3u, 0x164EF2D7u, 0x5BD53302u, 0x3D7C8788u, 0x70E7465Du,
    0x3AD31779u, 0x7748D6ACu, 0x3223A66Au, 0x7FB867BFu, 0x358C369Bu, 0x7817F74Eu,
    0x23C2C44Cu, 0x6E590599u, 0x246D54BDu, 0x69F69568u, 0x2C9DE5AEu, 0x6106247Bu,
    0x2B32755Fu, 0x66A9B48Au, 0x7AF90F10u, 0x3762CEC5u, 0x7D569FE1u, 0x30CD5E34u,
    0x75A62EF2u, 0x383DEF27u, 0x7209BE03u, 0x3F927FD6u, 0x64474CD4u, 0x29DC8D01u,
    0x63E8DC25u, 0x2E731DF0u, 0x6B186D36u, 0x2683ACE3u, 0x6CB7FDC7u, 0x212C3C12u,
    0x47858898u, 0x0A1E494Du, 0x402A1869u, 0x0DB1D9BCu, 0x48DAA97Au, 0x054168AFu,
    0x4F75398Bu, 0x02EEF85Eu, 0x593BCB5Cu, 0x14A00A89u, 0x5E945BADu, 0x130F9A78u,
    0x5664EABEu, 0x1BFF2B6Bu, 0x51CB7A4Fu, 0x1C50BB9Au, 0x696A0D7Bu, 0x24F1CCAEu,
    0x6EC59D8Au, 0x235E5C5Fu, 0x66352C99u, 0x2BAEED4Cu, 0x619ABC68u, 0x2C017DBDu,
    0x77D44EBFu, 0x3A4F8F6Au, 0x707BDE4Eu, 0x3DE01F9Bu, 0x788B6F5Du, 0x3510AE88u,
    0x7F24FFACu, 0x32BF3E79u, 0x54168AF3u, 0x198D4B26u, 0x53B91A02u, 0x1E22DBD7u,
    0x5B49AB11u, 0x16D26AC4u, 0x5CE63BE0u, 0x117DFA35u, 0x4AA8C937u, 0x073308E2u,
    0x4D0759C6u, 0x009C9813u, 0x45F7E8D5u, 0x086C2900u, 0x42587824u, 0x0FC3B9F1u,
    0x1393026Bu, 0x5E08C3BEu, 0x143C929Au, 0x59A7534Fu, 0x1CCC2389u, 0x5157E25Cu,
    0x1B63B378u, 0x56F872ADu, 0x0D2D41AFu, 0x40B6807Au, 0x0A82D15Eu, 0x4719108Bu,
    0x0272604Du, 0x4FE9A198u, 0x05DDF0BCu, 0x48463169u, 0x2EEF85E3u, 0x63744436u,
    0x29401512u, 0x64DBD4C7u, 0x21B0A401u, 0x6C2B65D4u, 0x261F34F0u, 0x6B84F525u,
    0x3051C627u, 0x7DCA07F2u, 0x37FE56D6u, 0x7A659703u, 0x3F0EE7C5u, 0x72952610u,
    0x38A17734u, 0x753AB6E1u, 0x4E4C09ADu, 0x03D7C878u, 0x49E3995Cu, 0x04785889u,
    0x4113284Fu, 0x0C88E99Au, 0x46BCB8BEu, 0x0B27796Bu, 0x50F24A69u, 0x1D698BBCu,
    0x575DDA98u, 0x1AC61B4Du, 0x5FAD6B8Bu, 0x1236AA5Eu, 0x5802FB7Au, 0x15993AAFu,
    0x73308E25u, 0x3EAB4FF0u, 0x749F1ED4u, 0x3904DF01u, 0x7C6FAFC7u, 0x31F46E12u,
    0x7BC03F36u, 0x365BFEE3u, 0x6D8ECDE1u, 0x20150C34u, 0x6A215D10u, 0x27BA9CC5u,
    0x62D1EC03u, 0x2F4A2DD6u, 0x657E7CF2u, 0x28E5BD27u, 0x34B506BDu, 0x792EC768u,
    0x331A964Cu, 0x7E815799u, 0x3BEA275Fu, 0x7671E68Au, 0x3C45B7AEu, 0x71DE767Bu,
    0x2A0B4579u, 0x679084ACu, 0x2DA4D588u, 0x603F145Du, 0x2554649Bu, 0x68CFA54Eu,
    0x22FBF46Au, 0x6F6035BFu, 0x09C98135u, 0x445240E0u, 0x0E6611C4u, 0x43FDD011u,
    0x0696A0D7u, 0x4B0D6102u, 0x01393026u, 0x4CA2F1F3u, 0x1777C2F1u, 0x5AEC0324u,
    0x10D85200u, 0x5D4393D5u, 0x1828E313u, 0x55B322C6u, 0x1F8773E2u, 0x521CB237u,
    0x272604D6u, 0x6ABDC503u, 0x20899427u, 0x6D1255F2u, 0x28792534u, 0x65E2E4E1u,
    0x2FD6B5C5u, 0x624D7410u, 0x39984712u, 0x740386C7u, 0x3E37D7E3u, 0x73AC1636u,
    0x36C766F0u, 0x7B5CA725u, 0x3168F601u, 0x7CF337D4u, 0x1A5A835Eu, 0x57C1428Bu,
    0x1DF513AFu, 0x506ED27Au, 0x1505A2BCu, 0x589E6369u, 0x12AA324Du, 0x5F31F398u,
    0x04E4C09Au, 0x497F014Fu, 0x034B506Bu, 0x4ED091BEu, 0x0BBBE178u, 0x462020ADu,
    0x0C147189u, 0x418FB05Cu, 0x5DDF0BC6u, 0x1044CA13u, 0x5A709B37u, 0x17EB5AE2u,
    0x52802A24u, 0x1F1BEBF1u, 0x552FBAD5u, 0x18B47B00u, 0x43614802u, 0x0EFA89D7u,
    0x44CED8F3u, 0x09551926u, 0x4C3E69E0u, 0x01A5A835u, 0x4B91F911u, 0x060A38C4u,
    0x60A38C4Eu, 0x2D384D9Bu, 0x670C1CBFu, 0x2A97DD6Au, 0x6FFCADACu, 0x22676C79u,
    0x68533D5Du, 0x25C8FC88u, 0x7E1DCF8Au, 0x33860E5Fu, 0x79B25F7Bu, 0x34299EAEu,
    0x7142EE68u, 0x3CD92FBDu, 0x76ED7E99u, 0x3B76BF4Cu,
};
inline uint32_t crcNodeTableSparse(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kNodeTableSparse[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// RegionVecShared: 3-component vector helpers.
struct RegionVecShared { float x, y, z; };
inline RegionVecShared operator+(RegionVecShared a, RegionVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVecShared operator-(RegionVecShared a, RegionVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVecShared operator*(RegionVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVecShared a, RegionVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVecShared cross(RegionVecShared a, RegionVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVecShared a) { return std::sqrt(dot(a, a)); }
inline RegionVecShared normalize(RegionVecShared a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : RegionVecShared{0, 0, 0}; }
inline RegionVecShared lerp(RegionVecShared a, RegionVecShared b, float t) { return a + (b - a) * t; }

} // namespace ath::render
