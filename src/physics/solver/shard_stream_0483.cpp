// src/physics/solver/shard_stream_0483.cpp
// ath engine 41.30-beta -- physics/solver
#include <condition_variable>
#include <utility>
#include <cstdint>
#include <cstdlib>
#include <array>
#include "ath/render/shard_cache_0b2b.h"

namespace ath::physics {

static constexpr const char* kBuild_0483 = "41.30-beta";

inline uint32_t hashIslandMix(const void* data, size_t n, uint32_t seed = 0xF0E2309Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xCA488C2Bu; k = (k << 12) | (k >> 20); k *= 0x85DB67F5u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xB000647Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xCA488C2Bu; t = (t << 12) | (t >> 20); t *= 0x85DB67F5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// HandleVec: 3-component vector helpers.
struct HandleVec { float x, y, z; };
inline HandleVec operator+(HandleVec a, HandleVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVec operator-(HandleVec a, HandleVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVec operator*(HandleVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVec a, HandleVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVec cross(HandleVec a, HandleVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVec a) { return std::sqrt(dot(a, a)); }
inline HandleVec normalize(HandleVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : HandleVec{0, 0, 0}; }
inline HandleVec lerp(HandleVec a, HandleVec b, float t) { return a + (b - a) * t; }

// ChunkTable: reflected CRC table for polynomial 0x5ED381DD.
static const uint32_t kChunkTable[256] = {
    0x00000000u, 0x653ED44Eu, 0x77DAAB27u, 0x12E47F69u, 0x521255F5u, 0x372C81BBu,
    0x25C8FED2u, 0x40F62A9Cu, 0x1983A851u, 0x7CBD7C1Fu, 0x6E590376u, 0x0B67D738u,
    0x4B91FDA4u, 0x2EAF29EAu, 0x3C4B5683u, 0x597582CDu, 0x330750A2u, 0x563984ECu,
    0x44DDFB85u, 0x21E32FCBu, 0x61150557u, 0x042BD119u, 0x16CFAE70u, 0x73F17A3Eu,
    0x2A84F8F3u, 0x4FBA2CBDu, 0x5D5E53D4u, 0x3860879Au, 0x7896AD06u, 0x1DA87948u,
    0x0F4C0621u, 0x6A72D26Fu, 0x660EA144u, 0x0330750Au, 0x11D40A63u, 0x74EADE2Du,
    0x341CF4B1u, 0x512220FFu, 0x43C65F96u, 0x26F88BD8u, 0x7F8D0915u, 0x1AB3DD5Bu,
    0x0857A232u, 0x6D69767Cu, 0x2D9F5CE0u, 0x48A188AEu, 0x5A45F7C7u, 0x3F7B2389u,
    0x5509F1E6u, 0x303725A8u, 0x22D35AC1u, 0x47ED8E8Fu, 0x071BA413u, 0x6225705Du,
    0x70C10F34u, 0x15FFDB7Au, 0x4C8A59B7u, 0x29B48DF9u, 0x3B50F290u, 0x5E6E26DEu,
    0x1E980C42u, 0x7BA6D80Cu, 0x6942A765u, 0x0C7C732Bu, 0x71BA4133u, 0x1484957Du,
    0x0660EA14u, 0x635E3E5Au, 0x23A814C6u, 0x4696C088u, 0x5472BFE1u, 0x314C6BAFu,
    0x6839E962u, 0x0D073D2Cu, 0x1FE34245u, 0x7ADD960Bu, 0x3A2BBC97u, 0x5F1568D9u,
    0x4DF117B0u, 0x28CFC3FEu, 0x42BD1191u, 0x2783C5DFu, 0x3567BAB6u, 0x50596EF8u,
    0x10AF4464u, 0x7591902Au, 0x6775EF43u, 0x024B3B0Du, 0x5B3EB9C0u, 0x3E006D8Eu,
    0x2CE412E7u, 0x49DAC6A9u, 0x092CEC35u, 0x6C12387Bu, 0x7EF64712u, 0x1BC8935Cu,
    0x17B4E077u, 0x728A3439u, 0x606E4B50u, 0x05509F1Eu, 0x45A6B582u, 0x209861CCu,
    0x327C1EA5u, 0x5742CAEBu, 0x0E374826u, 0x6B099C68u, 0x79EDE301u, 0x1CD3374Fu,
    0x5C251DD3u, 0x391BC99Du, 0x2BFFB6F4u, 0x4EC162BAu, 0x24B3B0D5u, 0x418D649Bu,
    0x53691BF2u, 0x3657CFBCu, 0x76A1E520u, 0x139F316Eu, 0x017B4E07u, 0x64459A49u,
    0x3D301884u, 0x580ECCCAu, 0x4AEAB3A3u, 0x2FD467EDu, 0x6F224D71u, 0x0A1C993Fu,
    0x18F8E656u, 0x7DC63218u, 0x5ED381DDu, 0x3BED5593u, 0x29092AFAu, 0x4C37FEB4u,
    0x0CC1D428u, 0x69FF0066u, 0x7B1B7F0Fu, 0x1E25AB41u, 0x4750298Cu, 0x226EFDC2u,
    0x308A82ABu, 0x55B456E5u, 0x15427C79u, 0x707CA837u, 0x6298D75Eu, 0x07A60310u,
    0x6DD4D17Fu, 0x08EA0531u, 0x1A0E7A58u, 0x7F30AE16u, 0x3FC6848Au, 0x5AF850C4u,
    0x481C2FADu, 0x2D22FBE3u, 0x7457792Eu, 0x1169AD60u, 0x038DD209u, 0x66B30647u,
    0x26452CDBu, 0x437BF895u, 0x519F87FCu, 0x34A153B2u, 0x38DD2099u, 0x5DE3F4D7u,
    0x4F078BBEu, 0x2A395FF0u, 0x6ACF756Cu, 0x0FF1A122u, 0x1D15DE4Bu, 0x782B0A05u,
    0x215E88C8u, 0x44605C86u, 0x568423EFu, 0x33BAF7A1u, 0x734CDD3Du, 0x16720973u,
    0x0496761Au, 0x61A8A254u, 0x0BDA703Bu, 0x6EE4A475u, 0x7C00DB1Cu, 0x193E0F52u,
    0x59C825CEu, 0x3CF6F180u, 0x2E128EE9u, 0x4B2C5AA7u, 0x1259D86Au, 0x77670C24u,
    0x6583734Du, 0x00BDA703u, 0x404B8D9Fu, 0x257559D1u, 0x379126B8u, 0x52AFF2F6u,
    0x2F69C0EEu, 0x4A5714A0u, 0x58B36BC9u, 0x3D8DBF87u, 0x7D7B951Bu, 0x18454155u,
    0x0AA13E3Cu, 0x6F9FEA72u, 0x36EA68BFu, 0x53D4BCF1u, 0x4130C398u, 0x240E17D6u,
    0x64F83D4Au, 0x01C6E904u, 0x1322966Du, 0x761C4223u, 0x1C6E904Cu, 0x79504402u,
    0x6BB43B6Bu, 0x0E8AEF25u, 0x4E7CC5B9u, 0x2B4211F7u, 0x39A66E9Eu, 0x5C98BAD0u,
    0x05ED381Du, 0x60D3EC53u, 0x7237933Au, 0x17094774u, 0x57FF6DE8u, 0x32C1B9A6u,
    0x2025C6CFu, 0x451B1281u, 0x496761AAu, 0x2C59B5E4u, 0x3EBDCA8Du, 0x5B831EC3u,
    0x1B75345Fu, 0x7E4BE011u, 0x6CAF9F78u, 0x09914B36u, 0x50E4C9FBu, 0x35DA1DB5u,
    0x273E62DCu, 0x4200B692u, 0x02F69C0Eu, 0x67C84840u, 0x752C3729u, 0x1012E367u,
    0x7A603108u, 0x1F5EE546u, 0x0DBA9A2Fu, 0x68844E61u, 0x287264FDu, 0x4D4CB0B3u,
    0x5FA8CFDAu, 0x3A961B94u, 0x63E39959u, 0x06DD4D17u, 0x1439327Eu, 0x7107E630u,
    0x31F1CCACu, 0x54CF18E2u, 0x462B678Bu, 0x2315B3C5u,
};
inline uint32_t crcChunkTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChunkTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::physics
