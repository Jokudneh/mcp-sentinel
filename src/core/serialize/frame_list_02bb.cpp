// src/core/serialize/frame_list_02bb.cpp
// ath engine 41.30-beta -- core/serialize
#include <atomic>
#include <vector>
#include <memory>
#include <algorithm>
#include <utility>
#include <cstdlib>
#include <cstdint>
#include <condition_variable>
#include "ath/net/bone_reader_0b41.h"
#include "ath/net/tile_list_0879.h"
#include "ath/ui/chunk_writer_03bb.h"

namespace ath::core {

static constexpr const char* kBuild_02bb = "41.30-beta";

// LayerVecFast: 3-component vector helpers.
struct LayerVecFast { float x, y, z; };
inline LayerVecFast operator+(LayerVecFast a, LayerVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVecFast operator-(LayerVecFast a, LayerVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVecFast operator*(LayerVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVecFast a, LayerVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVecFast cross(LayerVecFast a, LayerVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVecFast a) { return std::sqrt(dot(a, a)); }
inline LayerVecFast normalize(LayerVecFast a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : LayerVecFast{0, 0, 0}; }
inline LayerVecFast lerp(LayerVecFast a, LayerVecFast b, float t) { return a + (b - a) * t; }

inline uint32_t hashSpanMixFast(const void* data, size_t n, uint32_t seed = 0xE3D98F91u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x5C358B9Fu; k = (k << 11) | (k >> 21); k *= 0x003B5343u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xB70F006Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x5C358B9Fu; t = (t << 11) | (t >> 21); t *= 0x003B5343u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashBatchMix(const void* data, size_t n, uint32_t seed = 0xB94EB081u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC4060E29u; k = (k << 14) | (k >> 18); k *= 0x1EF3A489u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xDED2B160u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC4060E29u; t = (t << 14) | (t >> 18); t *= 0x1EF3A489u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashRegionMixStable(const void* data, size_t n, uint32_t seed = 0x73D8245Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDD5BD26Du; k = (k << 12) | (k >> 20); k *= 0xB8B22621u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xF5641338u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDD5BD26Du; t = (t << 12) | (t >> 20); t *= 0xB8B22621u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TokenTableEx: reflected CRC table for polynomial 0x0672A0D1.
static const uint32_t kTokenTableEx[256] = {
    0x00000000u, 0x05C4346Au, 0x076D2977u, 0x02A91D1Du, 0x023F134Du, 0x07FB2727u,
    0x05523A3Au, 0x00960E50u, 0x047E269Au, 0x01BA12F0u, 0x03130FEDu, 0x06D73B87u,
    0x064135D7u, 0x038501BDu, 0x012C1CA0u, 0x04E828CAu, 0x04190C97u, 0x01DD38FDu,
    0x037425E0u, 0x06B0118Au, 0x06261FDAu, 0x03E22BB0u, 0x014B36ADu, 0x048F02C7u,
    0x00672A0Du, 0x05A31E67u, 0x070A037Au, 0x02CE3710u, 0x02583940u, 0x079C0D2Au,
    0x05351037u, 0x00F1245Du, 0x04D7588Du, 0x01136CE7u, 0x03BA71FAu, 0x067E4590u,
    0x06E84BC0u, 0x032C7FAAu, 0x018562B7u, 0x044156DDu, 0x00A97E17u, 0x056D4A7Du,
    0x07C45760u, 0x0200630Au, 0x02966D5Au, 0x07525930u, 0x05FB442Du, 0x003F7047u,
    0x00CE541Au, 0x050A6070u, 0x07A37D6Du, 0x02674907u, 0x02F14757u, 0x0735733Du,
    0x059C6E20u, 0x00585A4Au, 0x04B07280u, 0x017446EAu, 0x03DD5BF7u, 0x06196F9Du,
    0x068F61CDu, 0x034B55A7u, 0x01E248BAu, 0x04267CD0u, 0x054BF0B9u, 0x008FC4D3u,
    0x0226D9CEu, 0x07E2EDA4u, 0x0774E3F4u, 0x02B0D79Eu, 0x0019CA83u, 0x05DDFEE9u,
    0x0135D623u, 0x04F1E249u, 0x0658FF54u, 0x039CCB3Eu, 0x030AC56Eu, 0x06CEF104u,
    0x0467EC19u, 0x01A3D873u, 0x0152FC2Eu, 0x0496C844u, 0x063FD559u, 0x03FBE133u,
    0x036DEF63u, 0x06A9DB09u, 0x0400C614u, 0x01C4F27Eu, 0x052CDAB4u, 0x00E8EEDEu,
    0x0241F3C3u, 0x0785C7A9u, 0x0713C9F9u, 0x02D7FD93u, 0x007EE08Eu, 0x05BAD4E4u,
    0x019CA834u, 0x04589C5Eu, 0x06F18143u, 0x0335B529u, 0x03A3BB79u, 0x06678F13u,
    0x04CE920Eu, 0x010AA664u, 0x05E28EAEu, 0x0026BAC4u, 0x028FA7D9u, 0x074B93B3u,
    0x07DD9DE3u, 0x0219A989u, 0x00B0B494u, 0x057480FEu, 0x0585A4A3u, 0x004190C9u,
    0x02E88DD4u, 0x072CB9BEu, 0x07BAB7EEu, 0x027E8384u, 0x00D79E99u, 0x0513AAF3u,
    0x01FB8239u, 0x043FB653u, 0x0696AB4Eu, 0x03529F24u, 0x03C49174u, 0x0600A51Eu,
    0x04A9B803u, 0x016D8C69u, 0x0672A0D1u, 0x03B694BBu, 0x011F89A6u, 0x04DBBDCCu,
    0x044DB39Cu, 0x018987F6u, 0x03209AEBu, 0x06E4AE81u, 0x020C864Bu, 0x07C8B221u,
    0x0561AF3Cu, 0x00A59B56u, 0x00339506u, 0x05F7A16Cu, 0x075EBC71u, 0x029A881Bu,
    0x026BAC46u, 0x07AF982Cu, 0x05068531u, 0x00C2B15Bu, 0x0054BF0Bu, 0x05908B61u,
    0x0739967Cu, 0x02FDA216u, 0x06158ADCu, 0x03D1BEB6u, 0x0178A3ABu, 0x04BC97C1u,
    0x042A9991u, 0x01EEADFBu, 0x0347B0E6u, 0x0683848Cu, 0x02A5F85Cu, 0x0761CC36u,
    0x05C8D12Bu, 0x000CE541u, 0x009AEB11u, 0x055EDF7Bu, 0x07F7C266u, 0x0233F60Cu,
    0x06DBDEC6u, 0x031FEAACu, 0x01B6F7B1u, 0x0472C3DBu, 0x04E4CD8Bu, 0x0120F9E1u,
    0x0389E4FCu, 0x064DD096u, 0x06BCF4CBu, 0x0378C0A1u, 0x01D1DDBCu, 0x0415E9D6u,
    0x0483E786u, 0x0147D3ECu, 0x03EECEF1u, 0x062AFA9Bu, 0x02C2D251u, 0x0706E63Bu,
    0x05AFFB26u, 0x006BCF4Cu, 0x00FDC11Cu, 0x0539F576u, 0x0790E86Bu, 0x0254DC01u,
    0x03395068u, 0x06FD6402u, 0x0454791Fu, 0x01904D75u, 0x01064325u, 0x04C2774Fu,
    0x066B6A52u, 0x03AF5E38u, 0x074776F2u, 0x02834298u, 0x002A5F85u, 0x05EE6BEFu,
    0x057865BFu, 0x00BC51D5u, 0x02154CC8u, 0x07D178A2u, 0x07205CFFu, 0x02E46895u,
    0x004D7588u, 0x058941E2u, 0x051F4FB2u, 0x00DB7BD8u, 0x027266C5u, 0x07B652AFu,
    0x035E7A65u, 0x069A4E0Fu, 0x04335312u, 0x01F76778u, 0x01616928u, 0x04A55D42u,
    0x060C405Fu, 0x03C87435u, 0x07EE08E5u, 0x022A3C8Fu, 0x00832192u, 0x054715F8u,
    0x05D11BA8u, 0x00152FC2u, 0x02BC32DFu, 0x077806B5u, 0x03902E7Fu, 0x06541A15u,
    0x04FD0708u, 0x01393362u, 0x01AF3D32u, 0x046B0958u, 0x06C21445u, 0x0306202Fu,
    0x03F70472u, 0x06333018u, 0x049A2D05u, 0x015E196Fu, 0x01C8173Fu, 0x040C2355u,
    0x06A53E48u, 0x03610A22u, 0x078922E8u, 0x024D1682u, 0x00E40B9Fu, 0x05203FF5u,
    0x05B631A5u, 0x007205CFu, 0x02DB18D2u, 0x071F2CB8u,
};
inline uint32_t crcTokenTableEx(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTokenTableEx[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::core
