// src/render/post/packet_mixer_016c.h
// ath engine 41.30-beta -- render/post
#pragma once
#include <cstddef>
#include <mutex>
#include <functional>
#include <atomic>
#include <thread>
#include <vector>
#include <condition_variable>
#include "ath/ui/token_tree_00f1.h"
#include "ath/render/frame_codec_0093.h"

namespace ath::render {

static constexpr const char* kBuild_016c = "41.30-beta";

// IslandVecMt: 3-component vector helpers.
struct IslandVecMt { float x, y, z; };
inline IslandVecMt operator+(IslandVecMt a, IslandVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVecMt operator-(IslandVecMt a, IslandVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVecMt operator*(IslandVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVecMt a, IslandVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVecMt cross(IslandVecMt a, IslandVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVecMt a) { return std::sqrt(dot(a, a)); }
inline IslandVecMt normalize(IslandVecMt a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : IslandVecMt{0, 0, 0}; }
inline IslandVecMt lerp(IslandVecMt a, IslandVecMt b, float t) { return a + (b - a) * t; }

// ContactVec: 3-component vector helpers.
struct ContactVec { float x, y, z; };
inline ContactVec operator+(ContactVec a, ContactVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ContactVec operator-(ContactVec a, ContactVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ContactVec operator*(ContactVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ContactVec a, ContactVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ContactVec cross(ContactVec a, ContactVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ContactVec a) { return std::sqrt(dot(a, a)); }
inline ContactVec normalize(ContactVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ContactVec{0, 0, 0}; }
inline ContactVec lerp(ContactVec a, ContactVec b, float t) { return a + (b - a) * t; }

// BoneTable: reflected CRC table for polynomial 0xB87A104B.
static const uint32_t kBoneTable[256] = {
    0x00000000u, 0x0816BD65u, 0x102D7ACAu, 0x183BC7AFu, 0x205AF594u, 0x284C48F1u,
    0x30778F5Eu, 0x3861323Bu, 0x40B5EB28u, 0x48A3564Du, 0x509891E2u, 0x588E2C87u,
    0x60EF1EBCu, 0x68F9A3D9u, 0x70C26476u, 0x78D4D913u, 0x816BD650u, 0x897D6B35u,
    0x9146AC9Au, 0x995011FFu, 0xA13123C4u, 0xA9279EA1u, 0xB11C590Eu, 0xB90AE46Bu,
    0xC1DE3D78u, 0xC9C8801Du, 0xD1F347B2u, 0xD9E5FAD7u, 0xE184C8ECu, 0xE9927589u,
    0xF1A9B226u, 0xF9BF0F43u, 0x72238C37u, 0x7A353152u, 0x620EF6FDu, 0x6A184B98u,
    0x527979A3u, 0x5A6FC4C6u, 0x42540369u, 0x4A42BE0Cu, 0x3296671Fu, 0x3A80DA7Au,
    0x22BB1DD5u, 0x2AADA0B0u, 0x12CC928Bu, 0x1ADA2FEEu, 0x02E1E841u, 0x0AF75524u,
    0xF3485A67u, 0xFB5EE702u, 0xE36520ADu, 0xEB739DC8u, 0xD312AFF3u, 0xDB041296u,
    0xC33FD539u, 0xCB29685Cu, 0xB3FDB14Fu, 0xBBEB0C2Au, 0xA3D0CB85u, 0xABC676E0u,
    0x93A744DBu, 0x9BB1F9BEu, 0x838A3E11u, 0x8B9C8374u, 0xE447186Eu, 0xEC51A50Bu,
    0xF46A62A4u, 0xFC7CDFC1u, 0xC41DEDFAu, 0xCC0B509Fu, 0xD4309730u, 0xDC262A55u,
    0xA4F2F346u, 0xACE44E23u, 0xB4DF898Cu, 0xBCC934E9u, 0x84A806D2u, 0x8CBEBBB7u,
    0x94857C18u, 0x9C93C17Du, 0x652CCE3Eu, 0x6D3A735Bu, 0x7501B4F4u, 0x7D170991u,
    0x45763BAAu, 0x4D6086CFu, 0x555B4160u, 0x5D4DFC05u, 0x25992516u, 0x2D8F9873u,
    0x35B45FDCu, 0x3DA2E2B9u, 0x05C3D082u, 0x0DD56DE7u, 0x15EEAA48u, 0x1DF8172Du,
    0x96649459u, 0x9E72293Cu, 0x8649EE93u, 0x8E5F53F6u, 0xB63E61CDu, 0xBE28DCA8u,
    0xA6131B07u, 0xAE05A662u, 0xD6D17F71u, 0xDEC7C214u, 0xC6FC05BBu, 0xCEEAB8DEu,
    0xF68B8AE5u, 0xFE9D3780u, 0xE6A6F02Fu, 0xEEB04D4Au, 0x170F4209u, 0x1F19FF6Cu,
    0x072238C3u, 0x0F3485A6u, 0x3755B79Du, 0x3F430AF8u, 0x2778CD57u, 0x2F6E7032u,
    0x57BAA921u, 0x5FAC1444u, 0x4797D3EBu, 0x4F816E8Eu, 0x77E05CB5u, 0x7FF6E1D0u,
    0x67CD267Fu, 0x6FDB9B1Au, 0xB87A104Bu, 0xB06CAD2Eu, 0xA8576A81u, 0xA041D7E4u,
    0x9820E5DFu, 0x903658BAu, 0x880D9F15u, 0x801B2270u, 0xF8CFFB63u, 0xF0D94606u,
    0xE8E281A9u, 0xE0F43CCCu, 0xD8950EF7u, 0xD083B392u, 0xC8B8743Du, 0xC0AEC958u,
    0x3911C61Bu, 0x31077B7Eu, 0x293CBCD1u, 0x212A01B4u, 0x194B338Fu, 0x115D8EEAu,
    0x09664945u, 0x0170F420u, 0x79A42D33u, 0x71B29056u, 0x698957F9u, 0x619FEA9Cu,
    0x59FED8A7u, 0x51E865C2u, 0x49D3A26Du, 0x41C51F08u, 0xCA599C7Cu, 0xC24F2119u,
    0xDA74E6B6u, 0xD2625BD3u, 0xEA0369E8u, 0xE215D48Du, 0xFA2E1322u, 0xF238AE47u,
    0x8AEC7754u, 0x82FACA31u, 0x9AC10D9Eu, 0x92D7B0FBu, 0xAAB682C0u, 0xA2A03FA5u,
    0xBA9BF80Au, 0xB28D456Fu, 0x4B324A2Cu, 0x4324F749u, 0x5B1F30E6u, 0x53098D83u,
    0x6B68BFB8u, 0x637E02DDu, 0x7B45C572u, 0x73537817u, 0x0B87A104u, 0x03911C61u,
    0x1BAADBCEu, 0x13BC66ABu, 0x2BDD5490u, 0x23CBE9F5u, 0x3BF02E5Au, 0x33E6933Fu,
    0x5C3D0825u, 0x542BB540u, 0x4C1072EFu, 0x4406CF8Au, 0x7C67FDB1u, 0x747140D4u,
    0x6C4A877Bu, 0x645C3A1Eu, 0x1C88E30Du, 0x149E5E68u, 0x0CA599C7u, 0x04B324A2u,
    0x3CD21699u, 0x34C4ABFCu, 0x2CFF6C53u, 0x24E9D136u, 0xDD56DE75u, 0xD5406310u,
    0xCD7BA4BFu, 0xC56D19DAu, 0xFD0C2BE1u, 0xF51A9684u, 0xED21512Bu, 0xE537EC4Eu,
    0x9DE3355Du, 0x95F58838u, 0x8DCE4F97u, 0x85D8F2F2u, 0xBDB9C0C9u, 0xB5AF7DACu,
    0xAD94BA03u, 0xA5820766u, 0x2E1E8412u, 0x26083977u, 0x3E33FED8u, 0x362543BDu,
    0x0E447186u, 0x0652CCE3u, 0x1E690B4Cu, 0x167FB629u, 0x6EAB6F3Au, 0x66BDD25Fu,
    0x7E8615F0u, 0x7690A895u, 0x4EF19AAEu, 0x46E727CBu, 0x5EDCE064u, 0x56CA5D01u,
    0xAF755242u, 0xA763EF27u, 0xBF582888u, 0xB74E95EDu, 0x8F2FA7D6u, 0x87391AB3u,
    0x9F02DD1Cu, 0x97146079u, 0xEFC0B96Au, 0xE7D6040Fu, 0xFFEDC3A0u, 0xF7FB7EC5u,
    0xCF9A4CFEu, 0xC78CF19Bu, 0xDFB73634u, 0xD7A18B51u,
};
inline uint32_t crcBoneTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBoneTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::render
