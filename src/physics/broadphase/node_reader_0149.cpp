// src/physics/broadphase/node_reader_0149.cpp
// ath engine 41.30-beta -- physics/broadphase
#include <array>
#include <vector>
#include <functional>
#include <mutex>
#include <cstring>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <algorithm>
#include <condition_variable>
#include "ath/ui/bucket_scheduler_02ea.h"
#include "ath/render/input_mixer_076d.h"

namespace ath::physics {

static constexpr const char* kBuild_0149 = "41.30-beta";

// RegionVecLinear: 3-component vector helpers.
struct RegionVecLinear { float x, y, z; };
inline RegionVecLinear operator+(RegionVecLinear a, RegionVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVecLinear operator-(RegionVecLinear a, RegionVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVecLinear operator*(RegionVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVecLinear a, RegionVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVecLinear cross(RegionVecLinear a, RegionVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVecLinear a) { return std::sqrt(dot(a, a)); }
inline RegionVecLinear normalize(RegionVecLinear a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : RegionVecLinear{0, 0, 0}; }
inline RegionVecLinear lerp(RegionVecLinear a, RegionVecLinear b, float t) { return a + (b - a) * t; }

// RegionVecPacked: 3-component vector helpers.
struct RegionVecPacked { float x, y, z; };
inline RegionVecPacked operator+(RegionVecPacked a, RegionVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVecPacked operator-(RegionVecPacked a, RegionVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVecPacked operator*(RegionVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVecPacked a, RegionVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVecPacked cross(RegionVecPacked a, RegionVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVecPacked a) { return std::sqrt(dot(a, a)); }
inline RegionVecPacked normalize(RegionVecPacked a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : RegionVecPacked{0, 0, 0}; }
inline RegionVecPacked lerp(RegionVecPacked a, RegionVecPacked b, float t) { return a + (b - a) * t; }

// ChunkTable: reflected CRC table for polynomial 0x67487E29.
static const uint32_t kChunkTable[256] = {
    0x00000000u, 0x49232BA0u, 0x5CD6AB13u, 0x15F580B3u, 0x773DAA75u, 0x3E1E81D5u,
    0x2BEB0166u, 0x62C82AC6u, 0x20EBA8B9u, 0x69C88319u, 0x7C3D03AAu, 0x351E280Au,
    0x57D602CCu, 0x1EF5296Cu, 0x0B00A9DFu, 0x4223827Fu, 0x41D75172u, 0x08F47AD2u,
    0x1D01FA61u, 0x5422D1C1u, 0x36EAFB07u, 0x7FC9D0A7u, 0x6A3C5014u, 0x231F7BB4u,
    0x613CF9CBu, 0x281FD26Bu, 0x3DEA52D8u, 0x74C97978u, 0x160153BEu, 0x5F22781Eu,
    0x4AD7F8ADu, 0x03F4D30Du, 0x4D3E5EB7u, 0x041D7517u, 0x11E8F5A4u, 0x58CBDE04u,
    0x3A03F4C2u, 0x7320DF62u, 0x66D55FD1u, 0x2FF67471u, 0x6DD5F60Eu, 0x24F6DDAEu,
    0x31035D1Du, 0x782076BDu, 0x1AE85C7Bu, 0x53CB77DBu, 0x463EF768u, 0x0F1DDCC8u,
    0x0CE90FC5u, 0x45CA2465u, 0x503FA4D6u, 0x191C8F76u, 0x7BD4A5B0u, 0x32F78E10u,
    0x27020EA3u, 0x6E212503u, 0x2C02A77Cu, 0x65218CDCu, 0x70D40C6Fu, 0x39F727CFu,
    0x5B3F0D09u, 0x121C26A9u, 0x07E9A61Au, 0x4ECA8DBAu, 0x54EC413Du, 0x1DCF6A9Du,
    0x083AEA2Eu, 0x4119C18Eu, 0x23D1EB48u, 0x6AF2C0E8u, 0x7F07405Bu, 0x36246BFBu,
    0x7407E984u, 0x3D24C224u, 0x28D14297u, 0x61F26937u, 0x033A43F1u, 0x4A196851u,
    0x5FECE8E2u, 0x16CFC342u, 0x153B104Fu, 0x5C183BEFu, 0x49EDBB5Cu, 0x00CE90FCu,
    0x6206BA3Au, 0x2B25919Au, 0x3ED01129u, 0x77F33A89u, 0x35D0B8F6u, 0x7CF39356u,
    0x690613E5u, 0x20253845u, 0x42ED1283u, 0x0BCE3923u, 0x1E3BB990u, 0x57189230u,
    0x19D21F8Au, 0x50F1342Au, 0x4504B499u, 0x0C279F39u, 0x6EEFB5FFu, 0x27CC9E5Fu,
    0x32391EECu, 0x7B1A354Cu, 0x3939B733u, 0x701A9C93u, 0x65EF1C20u, 0x2CCC3780u,
    0x4E041D46u, 0x072736E6u, 0x12D2B655u, 0x5BF19DF5u, 0x58054EF8u, 0x11266558u,
    0x04D3E5EBu, 0x4DF0CE4Bu, 0x2F38E48Du, 0x661BCF2Du, 0x73EE4F9Eu, 0x3ACD643Eu,
    0x78EEE641u, 0x31CDCDE1u, 0x24384D52u, 0x6D1B66F2u, 0x0FD34C34u, 0x46F06794u,
    0x5305E727u, 0x1A26CC87u, 0x67487E29u, 0x2E6B5589u, 0x3B9ED53Au, 0x72BDFE9Au,
    0x1075D45Cu, 0x5956FFFCu, 0x4CA37F4Fu, 0x058054EFu, 0x47A3D690u, 0x0E80FD30u,
    0x1B757D83u, 0x52565623u, 0x309E7CE5u, 0x79BD5745u, 0x6C48D7F6u, 0x256BFC56u,
    0x269F2F5Bu, 0x6FBC04FBu, 0x7A498448u, 0x336AAFE8u, 0x51A2852Eu, 0x1881AE8Eu,
    0x0D742E3Du, 0x4457059Du, 0x067487E2u, 0x4F57AC42u, 0x5AA22CF1u, 0x13810751u,
    0x71492D97u, 0x386A0637u, 0x2D9F8684u, 0x64BCAD24u, 0x2A76209Eu, 0x63550B3Eu,
    0x76A08B8Du, 0x3F83A02Du, 0x5D4B8AEBu, 0x1468A14Bu, 0x019D21F8u, 0x48BE0A58u,
    0x0A9D8827u, 0x43BEA387u, 0x564B2334u, 0x1F680894u, 0x7DA02252u, 0x348309F2u,
    0x21768941u, 0x6855A2E1u, 0x6BA171ECu, 0x22825A4Cu, 0x3777DAFFu, 0x7E54F15Fu,
    0x1C9CDB99u, 0x55BFF039u, 0x404A708Au, 0x09695B2Au, 0x4B4AD955u, 0x0269F2F5u,
    0x179C7246u, 0x5EBF59E6u, 0x3C777320u, 0x75545880u, 0x60A1D833u, 0x2982F393u,
    0x33A43F14u, 0x7A8714B4u, 0x6F729407u, 0x2651BFA7u, 0x44999561u, 0x0DBABEC1u,
    0x184F3E72u, 0x516C15D2u, 0x134F97ADu, 0x5A6CBC0Du, 0x4F993CBEu, 0x06BA171Eu,
    0x64723DD8u, 0x2D511678u, 0x38A496CBu, 0x7187BD6Bu, 0x72736E66u, 0x3B5045C6u,
    0x2EA5C575u, 0x6786EED5u, 0x054EC413u, 0x4C6DEFB3u, 0x59986F00u, 0x10BB44A0u,
    0x5298C6DFu, 0x1BBBED7Fu, 0x0E4E6DCCu, 0x476D466Cu, 0x25A56CAAu, 0x6C86470Au,
    0x7973C7B9u, 0x3050EC19u, 0x7E9A61A3u, 0x37B94A03u, 0x224CCAB0u, 0x6B6FE110u,
    0x09A7CBD6u, 0x4084E076u, 0x557160C5u, 0x1C524B65u, 0x5E71C91Au, 0x1752E2BAu,
    0x02A76209u, 0x4B8449A9u, 0x294C636Fu, 0x606F48CFu, 0x759AC87Cu, 0x3CB9E3DCu,
    0x3F4D30D1u, 0x766E1B71u, 0x639B9BC2u, 0x2AB8B062u, 0x48709AA4u, 0x0153B104u,
    0x14A631B7u, 0x5D851A17u, 0x1FA69868u, 0x5685B3C8u, 0x4370337Bu, 0x0A5318DBu,
    0x689B321Du, 0x21B819BDu, 0x344D990Eu, 0x7D6EB2AEu,
};
inline uint32_t crcChunkTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChunkTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::physics
