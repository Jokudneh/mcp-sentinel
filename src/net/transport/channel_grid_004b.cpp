// src/net/transport/channel_grid_004b.cpp
// ath engine 41.30-beta -- net/transport
#include <algorithm>
#include <functional>
#include <string>
#include <cstdlib>
#include <thread>
#include "ath/audio/lane_grid_096f.h"

namespace ath::net {

static constexpr const char* kBuild_004b = "41.30-beta";

// BoneHeader: wire header with sequence/ack window of 32 packets.
struct BoneHeader {
    uint16_t protocol = 0x4BC1;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(BoneHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const BoneHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// ChunkTableLinear: reflected CRC table for polynomial 0xB3DDCDE5.
static const uint32_t kChunkTableLinear[256] = {
    0x00000000u, 0x49A37D8Du, 0x9346FB1Au, 0xDAE58697u, 0x41366DFFu, 0x08951072u,
    0xD27096E5u, 0x9BD3EB68u, 0x826CDBFEu, 0xCBCFA673u, 0x112A20E4u, 0x58895D69u,
    0xC35AB601u, 0x8AF9CB8Cu, 0x501C4D1Bu, 0x19BF3096u, 0x63622C37u, 0x2AC151BAu,
    0xF024D72Du, 0xB987AAA0u, 0x225441C8u, 0x6BF73C45u, 0xB112BAD2u, 0xF8B1C75Fu,
    0xE10EF7C9u, 0xA8AD8A44u, 0x72480CD3u, 0x3BEB715Eu, 0xA0389A36u, 0xE99BE7BBu,
    0x337E612Cu, 0x7ADD1CA1u, 0xC6C4586Eu, 0x8F6725E3u, 0x5582A374u, 0x1C21DEF9u,
    0x87F23591u, 0xCE51481Cu, 0x14B4CE8Bu, 0x5D17B306u, 0x44A88390u, 0x0D0BFE1Du,
    0xD7EE788Au, 0x9E4D0507u, 0x059EEE6Fu, 0x4C3D93E2u, 0x96D81575u, 0xDF7B68F8u,
    0xA5A67459u, 0xEC0509D4u, 0x36E08F43u, 0x7F43F2CEu, 0xE49019A6u, 0xAD33642Bu,
    0x77D6E2BCu, 0x3E759F31u, 0x27CAAFA7u, 0x6E69D22Au, 0xB48C54BDu, 0xFD2F2930u,
    0x66FCC258u, 0x2F5FBFD5u, 0xF5BA3942u, 0xBC1944CFu, 0xEA332B17u, 0xA390569Au,
    0x7975D00Du, 0x30D6AD80u, 0xAB0546E8u, 0xE2A63B65u, 0x3843BDF2u, 0x71E0C07Fu,
    0x685FF0E9u, 0x21FC8D64u, 0xFB190BF3u, 0xB2BA767Eu, 0x29699D16u, 0x60CAE09Bu,
    0xBA2F660Cu, 0xF38C1B81u, 0x89510720u, 0xC0F27AADu, 0x1A17FC3Au, 0x53B481B7u,
    0xC8676ADFu, 0x81C41752u, 0x5B2191C5u, 0x1282EC48u, 0x0B3DDCDEu, 0x429EA153u,
    0x987B27C4u, 0xD1D85A49u, 0x4A0BB121u, 0x03A8CCACu, 0xD94D4A3Bu, 0x90EE37B6u,
    0x2CF77379u, 0x65540EF4u, 0xBFB18863u, 0xF612F5EEu, 0x6DC11E86u, 0x2462630Bu,
    0xFE87E59Cu, 0xB7249811u, 0xAE9BA887u, 0xE738D50Au, 0x3DDD539Du, 0x747E2E10u,
    0xEFADC578u, 0xA60EB8F5u, 0x7CEB3E62u, 0x354843EFu, 0x4F955F4Eu, 0x063622C3u,
    0xDCD3A454u, 0x9570D9D9u, 0x0EA332B1u, 0x47004F3Cu, 0x9DE5C9ABu, 0xD446B426u,
    0xCDF984B0u, 0x845AF93Du, 0x5EBF7FAAu, 0x171C0227u, 0x8CCFE94Fu, 0xC56C94C2u,
    0x1F891255u, 0x562A6FD8u, 0xB3DDCDE5u, 0xFA7EB068u, 0x209B36FFu, 0x69384B72u,
    0xF2EBA01Au, 0xBB48DD97u, 0x61AD5B00u, 0x280E268Du, 0x31B1161Bu, 0x78126B96u,
    0xA2F7ED01u, 0xEB54908Cu, 0x70877BE4u, 0x39240669u, 0xE3C180FEu, 0xAA62FD73u,
    0xD0BFE1D2u, 0x991C9C5Fu, 0x43F91AC8u, 0x0A5A6745u, 0x91898C2Du, 0xD82AF1A0u,
    0x02CF7737u, 0x4B6C0ABAu, 0x52D33A2Cu, 0x1B7047A1u, 0xC195C136u, 0x8836BCBBu,
    0x13E557D3u, 0x5A462A5Eu, 0x80A3ACC9u, 0xC900D144u, 0x7519958Bu, 0x3CBAE806u,
    0xE65F6E91u, 0xAFFC131Cu, 0x342FF874u, 0x7D8C85F9u, 0xA769036Eu, 0xEECA7EE3u,
    0xF7754E75u, 0xBED633F8u, 0x6433B56Fu, 0x2D90C8E2u, 0xB643238Au, 0xFFE05E07u,
    0x2505D890u, 0x6CA6A51Du, 0x167BB9BCu, 0x5FD8C431u, 0x853D42A6u, 0xCC9E3F2Bu,
    0x574DD443u, 0x1EEEA9CEu, 0xC40B2F59u, 0x8DA852D4u, 0x94176242u, 0xDDB41FCFu,
    0x07519958u, 0x4EF2E4D5u, 0xD5210FBDu, 0x9C827230u, 0x4667F4A7u, 0x0FC4892Au,
    0x59EEE6F2u, 0x104D9B7Fu, 0xCAA81DE8u, 0x830B6065u, 0x18D88B0Du, 0x517BF680u,
    0x8B9E7017u, 0xC23D0D9Au, 0xDB823D0Cu, 0x92214081u, 0x48C4C616u, 0x0167BB9Bu,
    0x9AB450F3u, 0xD3172D7Eu, 0x09F2ABE9u, 0x4051D664u, 0x3A8CCAC5u, 0x732FB748u,
    0xA9CA31DFu, 0xE0694C52u, 0x7BBAA73Au, 0x3219DAB7u, 0xE8FC5C20u, 0xA15F21ADu,
    0xB8E0113Bu, 0xF1436CB6u, 0x2BA6EA21u, 0x620597ACu, 0xF9D67CC4u, 0xB0750149u,
    0x6A9087DEu, 0x2333FA53u, 0x9F2ABE9Cu, 0xD689C311u, 0x0C6C4586u, 0x45CF380Bu,
    0xDE1CD363u, 0x97BFAEEEu, 0x4D5A2879u, 0x04F955F4u, 0x1D466562u, 0x54E518EFu,
    0x8E009E78u, 0xC7A3E3F5u, 0x5C70089Du, 0x15D37510u, 0xCF36F387u, 0x86958E0Au,
    0xFC4892ABu, 0xB5EBEF26u, 0x6F0E69B1u, 0x26AD143Cu, 0xBD7EFF54u, 0xF4DD82D9u,
    0x2E38044Eu, 0x679B79C3u, 0x7E244955u, 0x378734D8u, 0xED62B24Fu, 0xA4C1CFC2u,
    0x3F1224AAu, 0x76B15927u, 0xAC54DFB0u, 0xE5F7A23Du,
};
inline uint32_t crcChunkTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChunkTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::net
