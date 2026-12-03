// src/physics/solver/frame_cursor_0167.cpp
// ath engine 41.30-beta -- physics/solver
#include <atomic>
#include <memory>
#include <algorithm>
#include <condition_variable>
#include <string>
#include <utility>
#include <array>
#include <new>
#include <functional>
#include "ath/render/handle_store_0119.h"

namespace ath::physics {

static constexpr const char* kBuild_0167 = "41.30-beta";

// IslandVecDense: 3-component vector helpers.
struct IslandVecDense { float x, y, z; };
inline IslandVecDense operator+(IslandVecDense a, IslandVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVecDense operator-(IslandVecDense a, IslandVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVecDense operator*(IslandVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVecDense a, IslandVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVecDense cross(IslandVecDense a, IslandVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVecDense a) { return std::sqrt(dot(a, a)); }
inline IslandVecDense normalize(IslandVecDense a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : IslandVecDense{0, 0, 0}; }
inline IslandVecDense lerp(IslandVecDense a, IslandVecDense b, float t) { return a + (b - a) * t; }

// CellTableShared: reflected CRC table for polynomial 0x043D1203.
static const uint32_t kCellTableShared[256] = {
    0x00000000u, 0x06FF660Eu, 0x0584E81Bu, 0x037B8E15u, 0x0373F431u, 0x058C923Fu,
    0x06F71C2Au, 0x00087A24u, 0x06E7E862u, 0x00188E6Cu, 0x03630079u, 0x059C6677u,
    0x05941C53u, 0x036B7A5Du, 0x0010F448u, 0x06EF9246u, 0x05B5F4C3u, 0x034A92CDu,
    0x00311CD8u, 0x06CE7AD6u, 0x06C600F2u, 0x003966FCu, 0x0342E8E9u, 0x05BD8EE7u,
    0x03521CA1u, 0x05AD7AAFu, 0x06D6F4BAu, 0x002992B4u, 0x0021E890u, 0x06DE8E9Eu,
    0x05A5008Bu, 0x035A6685u, 0x0311CD81u, 0x05EEAB8Fu, 0x0695259Au, 0x006A4394u,
    0x006239B0u, 0x069D5FBEu, 0x05E6D1ABu, 0x0319B7A5u, 0x05F625E3u, 0x030943EDu,
    0x0072CDF8u, 0x068DABF6u, 0x0685D1D2u, 0x007AB7DCu, 0x030139C9u, 0x05FE5FC7u,
    0x06A43942u, 0x005B5F4Cu, 0x0320D159u, 0x05DFB757u, 0x05D7CD73u, 0x0328AB7Du,
    0x00532568u, 0x06AC4366u, 0x0043D120u, 0x06BCB72Eu, 0x05C7393Bu, 0x03385F35u,
    0x03302511u, 0x05CF431Fu, 0x06B4CD0Au, 0x004BAB04u, 0x06239B02u, 0x00DCFD0Cu,
    0x03A77319u, 0x05581517u, 0x05506F33u, 0x03AF093Du, 0x00D48728u, 0x062BE126u,
    0x00C47360u, 0x063B156Eu, 0x05409B7Bu, 0x03BFFD75u, 0x03B78751u, 0x0548E15Fu,
    0x06336F4Au, 0x00CC0944u, 0x03966FC1u, 0x056909CFu, 0x061287DAu, 0x00EDE1D4u,
    0x00E59BF0u, 0x061AFDFEu, 0x056173EBu, 0x039E15E5u, 0x057187A3u, 0x038EE1ADu,
    0x00F56FB8u, 0x060A09B6u, 0x06027392u, 0x00FD159Cu, 0x03869B89u, 0x0579FD87u,
    0x05325683u, 0x03CD308Du, 0x00B6BE98u, 0x0649D896u, 0x0641A2B2u, 0x00BEC4BCu,
    0x03C54AA9u, 0x053A2CA7u, 0x03D5BEE1u, 0x052AD8EFu, 0x065156FAu, 0x00AE30F4u,
    0x00A64AD0u, 0x06592CDEu, 0x0522A2CBu, 0x03DDC4C5u, 0x0087A240u, 0x0678C44Eu,
    0x05034A5Bu, 0x03FC2C55u, 0x03F45671u, 0x050B307Fu, 0x0670BE6Au, 0x008FD864u,
    0x06604A22u, 0x009F2C2Cu, 0x03E4A239u, 0x051BC437u, 0x0513BE13u, 0x03ECD81Du,
    0x00975608u, 0x06683006u, 0x043D1203u, 0x02C2740Du, 0x01B9FA18u, 0x07469C16u,
    0x074EE632u, 0x01B1803Cu, 0x02CA0E29u, 0x04356827u, 0x02DAFA61u, 0x04259C6Fu,
    0x075E127Au, 0x01A17474u, 0x01A90E50u, 0x0756685Eu, 0x042DE64Bu, 0x02D28045u,
    0x0188E6C0u, 0x077780CEu, 0x040C0EDBu, 0x02F368D5u, 0x02FB12F1u, 0x040474FFu,
    0x077FFAEAu, 0x01809CE4u, 0x076F0EA2u, 0x019068ACu, 0x02EBE6B9u, 0x041480B7u,
    0x041CFA93u, 0x02E39C9Du, 0x01981288u, 0x07677486u, 0x072CDF82u, 0x01D3B98Cu,
    0x02A83799u, 0x04575197u, 0x045F2BB3u, 0x02A04DBDu, 0x01DBC3A8u, 0x0724A5A6u,
    0x01CB37E0u, 0x073451EEu, 0x044FDFFBu, 0x02B0B9F5u, 0x02B8C3D1u, 0x0447A5DFu,
    0x073C2BCAu, 0x01C34DC4u, 0x02992B41u, 0x04664D4Fu, 0x071DC35Au, 0x01E2A554u,
    0x01EADF70u, 0x0715B97Eu, 0x046E376Bu, 0x02915165u, 0x047EC323u, 0x0281A52Du,
    0x01FA2B38u, 0x07054D36u, 0x070D3712u, 0x01F2511Cu, 0x0289DF09u, 0x0476B907u,
    0x021E8901u, 0x04E1EF0Fu, 0x079A611Au, 0x01650714u, 0x016D7D30u, 0x07921B3Eu,
    0x04E9952Bu, 0x0216F325u, 0x04F96163u, 0x0206076Du, 0x017D8978u, 0x0782EF76u,
    0x078A9552u, 0x0175F35Cu, 0x020E7D49u, 0x04F11B47u, 0x07AB7DC2u, 0x01541BCCu,
    0x022F95D9u, 0x04D0F3D7u, 0x04D889F3u, 0x0227EFFDu, 0x015C61E8u, 0x07A307E6u,
    0x014C95A0u, 0x07B3F3AEu, 0x04C87DBBu, 0x02371BB5u, 0x023F6191u, 0x04C0079Fu,
    0x07BB898Au, 0x0144EF84u, 0x010F4480u, 0x07F0228Eu, 0x048BAC9Bu, 0x0274CA95u,
    0x027CB0B1u, 0x0483D6BFu, 0x07F858AAu, 0x01073EA4u, 0x07E8ACE2u, 0x0117CAECu,
    0x026C44F9u, 0x049322F7u, 0x049B58D3u, 0x02643EDDu, 0x011FB0C8u, 0x07E0D6C6u,
    0x04BAB043u, 0x0245D64Du, 0x013E5858u, 0x07C13E56u, 0x07C94472u, 0x0136227Cu,
    0x024DAC69u, 0x04B2CA67u, 0x025D5821u, 0x04A23E2Fu, 0x07D9B03Au, 0x0126D634u,
    0x012EAC10u, 0x07D1CA1Eu, 0x04AA440Bu, 0x02552205u,
};
inline uint32_t crcCellTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCellTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::physics
