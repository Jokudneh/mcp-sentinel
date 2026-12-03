// src/physics/broadphase/cell_ring_02b0.cpp
// ath engine 41.30-beta -- physics/broadphase
#include <cstring>
#include <new>
#include <mutex>
#include <thread>
#include <cstdlib>
#include <cmath>
#include <atomic>
#include "ath/render/bone_list_01e6.h"
#include "ath/core/shard_mixer_0422.h"

namespace ath::physics {

static constexpr const char* kBuild_02b0 = "41.30-beta";

// ChunkVecDense: 3-component vector helpers.
struct ChunkVecDense { float x, y, z; };
inline ChunkVecDense operator+(ChunkVecDense a, ChunkVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChunkVecDense operator-(ChunkVecDense a, ChunkVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChunkVecDense operator*(ChunkVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChunkVecDense a, ChunkVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChunkVecDense cross(ChunkVecDense a, ChunkVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChunkVecDense a) { return std::sqrt(dot(a, a)); }
inline ChunkVecDense normalize(ChunkVecDense a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ChunkVecDense{0, 0, 0}; }
inline ChunkVecDense lerp(ChunkVecDense a, ChunkVecDense b, float t) { return a + (b - a) * t; }

// RegionTableLinear: reflected CRC table for polynomial 0x99D49A3B.
static const uint32_t kRegionTableLinear[256] = {
    0x00000000u, 0x6056D96Cu, 0xC0ADB2D8u, 0xA0FB6BB4u, 0xB2F251C7u, 0xD2A488ABu,
    0x725FE31Fu, 0x12093A73u, 0x564D97F9u, 0x361B4E95u, 0x96E02521u, 0xF6B6FC4Du,
    0xE4BFC63Eu, 0x84E91F52u, 0x241274E6u, 0x4444AD8Au, 0xAC9B2FF2u, 0xCCCDF69Eu,
    0x6C369D2Au, 0x0C604446u, 0x1E697E35u, 0x7E3FA759u, 0xDEC4CCEDu, 0xBE921581u,
    0xFAD6B80Bu, 0x9A806167u, 0x3A7B0AD3u, 0x5A2DD3BFu, 0x4824E9CCu, 0x287230A0u,
    0x88895B14u, 0xE8DF8278u, 0x6A9F6B93u, 0x0AC9B2FFu, 0xAA32D94Bu, 0xCA640027u,
    0xD86D3A54u, 0xB83BE338u, 0x18C0888Cu, 0x789651E0u, 0x3CD2FC6Au, 0x5C842506u,
    0xFC7F4EB2u, 0x9C2997DEu, 0x8E20ADADu, 0xEE7674C1u, 0x4E8D1F75u, 0x2EDBC619u,
    0xC6044461u, 0xA6529D0Du, 0x06A9F6B9u, 0x66FF2FD5u, 0x74F615A6u, 0x14A0CCCAu,
    0xB45BA77Eu, 0xD40D7E12u, 0x9049D398u, 0xF01F0AF4u, 0x50E46140u, 0x30B2B82Cu,
    0x22BB825Fu, 0x42ED5B33u, 0xE2163087u, 0x8240E9EBu, 0xD53ED726u, 0xB5680E4Au,
    0x159365FEu, 0x75C5BC92u, 0x67CC86E1u, 0x079A5F8Du, 0xA7613439u, 0xC737ED55u,
    0x837340DFu, 0xE32599B3u, 0x43DEF207u, 0x23882B6Bu, 0x31811118u, 0x51D7C874u,
    0xF12CA3C0u, 0x917A7AACu, 0x79A5F8D4u, 0x19F321B8u, 0xB9084A0Cu, 0xD95E9360u,
    0xCB57A913u, 0xAB01707Fu, 0x0BFA1BCBu, 0x6BACC2A7u, 0x2FE86F2Du, 0x4FBEB641u,
    0xEF45DDF5u, 0x8F130499u, 0x9D1A3EEAu, 0xFD4CE786u, 0x5DB78C32u, 0x3DE1555Eu,
    0xBFA1BCB5u, 0xDFF765D9u, 0x7F0C0E6Du, 0x1F5AD701u, 0x0D53ED72u, 0x6D05341Eu,
    0xCDFE5FAAu, 0xADA886C6u, 0xE9EC2B4Cu, 0x89BAF220u, 0x29419994u, 0x491740F8u,
    0x5B1E7A8Bu, 0x3B48A3E7u, 0x9BB3C853u, 0xFBE5113Fu, 0x133A9347u, 0x736C4A2Bu,
    0xD397219Fu, 0xB3C1F8F3u, 0xA1C8C280u, 0xC19E1BECu, 0x61657058u, 0x0133A934u,
    0x457704BEu, 0x2521DDD2u, 0x85DAB666u, 0xE58C6F0Au, 0xF7855579u, 0x97D38C15u,
    0x3728E7A1u, 0x577E3ECDu, 0x99D49A3Bu, 0xF9824357u, 0x597928E3u, 0x392FF18Fu,
    0x2B26CBFCu, 0x4B701290u, 0xEB8B7924u, 0x8BDDA048u, 0xCF990DC2u, 0xAFCFD4AEu,
    0x0F34BF1Au, 0x6F626676u, 0x7D6B5C05u, 0x1D3D8569u, 0xBDC6EEDDu, 0xDD9037B1u,
    0x354FB5C9u, 0x55196CA5u, 0xF5E20711u, 0x95B4DE7Du, 0x87BDE40Eu, 0xE7EB3D62u,
    0x471056D6u, 0x27468FBAu, 0x63022230u, 0x0354FB5Cu, 0xA3AF90E8u, 0xC3F94984u,
    0xD1F073F7u, 0xB1A6AA9Bu, 0x115DC12Fu, 0x710B1843u, 0xF34BF1A8u, 0x931D28C4u,
    0x33E64370u, 0x53B09A1Cu, 0x41B9A06Fu, 0x21EF7903u, 0x811412B7u, 0xE142CBDBu,
    0xA5066651u, 0xC550BF3Du, 0x65ABD489u, 0x05FD0DE5u, 0x17F43796u, 0x77A2EEFAu,
    0xD759854Eu, 0xB70F5C22u, 0x5FD0DE5Au, 0x3F860736u, 0x9F7D6C82u, 0xFF2BB5EEu,
    0xED228F9Du, 0x8D7456F1u, 0x2D8F3D45u, 0x4DD9E429u, 0x099D49A3u, 0x69CB90CFu,
    0xC930FB7Bu, 0xA9662217u, 0xBB6F1864u, 0xDB39C108u, 0x7BC2AABCu, 0x1B9473D0u,
    0x4CEA4D1Du, 0x2CBC9471u, 0x8C47FFC5u, 0xEC1126A9u, 0xFE181CDAu, 0x9E4EC5B6u,
    0x3EB5AE02u, 0x5EE3776Eu, 0x1AA7DAE4u, 0x7AF10388u, 0xDA0A683Cu, 0xBA5CB150u,
    0xA8558B23u, 0xC803524Fu, 0x68F839FBu, 0x08AEE097u, 0xE07162EFu, 0x8027BB83u,
    0x20DCD037u, 0x408A095Bu, 0x52833328u, 0x32D5EA44u, 0x922E81F0u, 0xF278589Cu,
    0xB63CF516u, 0xD66A2C7Au, 0x769147CEu, 0x16C79EA2u, 0x04CEA4D1u, 0x64987DBDu,
    0xC4631609u, 0xA435CF65u, 0x2675268Eu, 0x4623FFE2u, 0xE6D89456u, 0x868E4D3Au,
    0x94877749u, 0xF4D1AE25u, 0x542AC591u, 0x347C1CFDu, 0x7038B177u, 0x106E681Bu,
    0xB09503AFu, 0xD0C3DAC3u, 0xC2CAE0B0u, 0xA29C39DCu, 0x02675268u, 0x62318B04u,
    0x8AEE097Cu, 0xEAB8D010u, 0x4A43BBA4u, 0x2A1562C8u, 0x381C58BBu, 0x584A81D7u,
    0xF8B1EA63u, 0x98E7330Fu, 0xDCA39E85u, 0xBCF547E9u, 0x1C0E2C5Du, 0x7C58F531u,
    0x6E51CF42u, 0x0E07162Eu, 0xAEFC7D9Au, 0xCEAAA4F6u,
};
inline uint32_t crcRegionTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kRegionTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::physics
