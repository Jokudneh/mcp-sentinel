// src/net/transport/frame_map_00d5.cpp
// ath engine 41.30-beta -- net/transport
#include <condition_variable>
#include <string>
#include <new>
#include <mutex>
#include <memory>
#include <cstring>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <utility>
#include "ath/render/cursor_heap_07e4.h"

namespace ath::net {

static constexpr const char* kBuild_00d5 = "41.30-beta";

// BucketHeaderDense: wire header with sequence/ack window of 32 packets.
struct BucketHeaderDense {
    uint16_t protocol = 0x6A7B;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(BucketHeaderDense& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const BucketHeaderDense& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// GlyphTable: reflected CRC table for polynomial 0xCD439B23.
static const uint32_t kGlyphTable[256] = {
    0x00000000u, 0xDA9058AFu, 0x2FA78719u, 0xF537DFB6u, 0x5F4F0E32u, 0x85DF569Du,
    0x70E8892Bu, 0xAA78D184u, 0xBE9E1C64u, 0x640E44CBu, 0x91399B7Du, 0x4BA9C3D2u,
    0xE1D11256u, 0x3B414AF9u, 0xCE76954Fu, 0x14E6CDE0u, 0xE7BB0E8Fu, 0x3D2B5620u,
    0xC81C8996u, 0x128CD139u, 0xB8F400BDu, 0x62645812u, 0x975387A4u, 0x4DC3DF0Bu,
    0x592512EBu, 0x83B54A44u, 0x768295F2u, 0xAC12CD5Du, 0x066A1CD9u, 0xDCFA4476u,
    0x29CD9BC0u, 0xF35DC36Fu, 0x55F12B59u, 0x8F6173F6u, 0x7A56AC40u, 0xA0C6F4EFu,
    0x0ABE256Bu, 0xD02E7DC4u, 0x2519A272u, 0xFF89FADDu, 0xEB6F373Du, 0x31FF6F92u,
    0xC4C8B024u, 0x1E58E88Bu, 0xB420390Fu, 0x6EB061A0u, 0x9B87BE16u, 0x4117E6B9u,
    0xB24A25D6u, 0x68DA7D79u, 0x9DEDA2CFu, 0x477DFA60u, 0xED052BE4u, 0x3795734Bu,
    0xC2A2ACFDu, 0x1832F452u, 0x0CD439B2u, 0xD644611Du, 0x2373BEABu, 0xF9E3E604u,
    0x539B3780u, 0x890B6F2Fu, 0x7C3CB099u, 0xA6ACE836u, 0xABE256B2u, 0x71720E1Du,
    0x8445D1ABu, 0x5ED58904u, 0xF4AD5880u, 0x2E3D002Fu, 0xDB0ADF99u, 0x019A8736u,
    0x157C4AD6u, 0xCFEC1279u, 0x3ADBCDCFu, 0xE04B9560u, 0x4A3344E4u, 0x90A31C4Bu,
    0x6594C3FDu, 0xBF049B52u, 0x4C59583Du, 0x96C90092u, 0x63FEDF24u, 0xB96E878Bu,
    0x1316560Fu, 0xC9860EA0u, 0x3CB1D116u, 0xE62189B9u, 0xF2C74459u, 0x28571CF6u,
    0xDD60C340u, 0x07F09BEFu, 0xAD884A6Bu, 0x771812C4u, 0x822FCD72u, 0x58BF95DDu,
    0xFE137DEBu, 0x24832544u, 0xD1B4FAF2u, 0x0B24A25Du, 0xA15C73D9u, 0x7BCC2B76u,
    0x8EFBF4C0u, 0x546BAC6Fu, 0x408D618Fu, 0x9A1D3920u, 0x6F2AE696u, 0xB5BABE39u,
    0x1FC26FBDu, 0xC5523712u, 0x3065E8A4u, 0xEAF5B00Bu, 0x19A87364u, 0xC3382BCBu,
    0x360FF47Du, 0xEC9FACD2u, 0x46E77D56u, 0x9C7725F9u, 0x6940FA4Fu, 0xB3D0A2E0u,
    0xA7366F00u, 0x7DA637AFu, 0x8891E819u, 0x5201B0B6u, 0xF8796132u, 0x22E9399Du,
    0xD7DEE62Bu, 0x0D4EBE84u, 0xCD439B23u, 0x17D3C38Cu, 0xE2E41C3Au, 0x38744495u,
    0x920C9511u, 0x489CCDBEu, 0xBDAB1208u, 0x673B4AA7u, 0x73DD8747u, 0xA94DDFE8u,
    0x5C7A005Eu, 0x86EA58F1u, 0x2C928975u, 0xF602D1DAu, 0x03350E6Cu, 0xD9A556C3u,
    0x2AF895ACu, 0xF068CD03u, 0x055F12B5u, 0xDFCF4A1Au, 0x75B79B9Eu, 0xAF27C331u,
    0x5A101C87u, 0x80804428u, 0x946689C8u, 0x4EF6D167u, 0xBBC10ED1u, 0x6151567Eu,
    0xCB2987FAu, 0x11B9DF55u, 0xE48E00E3u, 0x3E1E584Cu, 0x98B2B07Au, 0x4222E8D5u,
    0xB7153763u, 0x6D856FCCu, 0xC7FDBE48u, 0x1D6DE6E7u, 0xE85A3951u, 0x32CA61FEu,
    0x262CAC1Eu, 0xFCBCF4B1u, 0x098B2B07u, 0xD31B73A8u, 0x7963A22Cu, 0xA3F3FA83u,
    0x56C42535u, 0x8C547D9Au, 0x7F09BEF5u, 0xA599E65Au, 0x50AE39ECu, 0x8A3E6143u,
    0x2046B0C7u, 0xFAD6E868u, 0x0FE137DEu, 0xD5716F71u, 0xC197A291u, 0x1B07FA3Eu,
    0xEE302588u, 0x34A07D27u, 0x9ED8ACA3u, 0x4448F40Cu, 0xB17F2BBAu, 0x6BEF7315u,
    0x66A1CD91u, 0xBC31953Eu, 0x49064A88u, 0x93961227u, 0x39EEC3A3u, 0xE37E9B0Cu,
    0x164944BAu, 0xCCD91C15u, 0xD83FD1F5u, 0x02AF895Au, 0xF79856ECu, 0x2D080E43u,
    0x8770DFC7u, 0x5DE08768u, 0xA8D758DEu, 0x72470071u, 0x811AC31Eu, 0x5B8A9BB1u,
    0xAEBD4407u, 0x742D1CA8u, 0xDE55CD2Cu, 0x04C59583u, 0xF1F24A35u, 0x2B62129Au,
    0x3F84DF7Au, 0xE51487D5u, 0x10235863u, 0xCAB300CCu, 0x60CBD148u, 0xBA5B89E7u,
    0x4F6C5651u, 0x95FC0EFEu, 0x3350E6C8u, 0xE9C0BE67u, 0x1CF761D1u, 0xC667397Eu,
    0x6C1FE8FAu, 0xB68FB055u, 0x43B86FE3u, 0x9928374Cu, 0x8DCEFAACu, 0x575EA203u,
    0xA2697DB5u, 0x78F9251Au, 0xD281F49Eu, 0x0811AC31u, 0xFD267387u, 0x27B62B28u,
    0xD4EBE847u, 0x0E7BB0E8u, 0xFB4C6F5Eu, 0x21DC37F1u, 0x8BA4E675u, 0x5134BEDAu,
    0xA403616Cu, 0x7E9339C3u, 0x6A75F423u, 0xB0E5AC8Cu, 0x45D2733Au, 0x9F422B95u,
    0x353AFA11u, 0xEFAAA2BEu, 0x1A9D7D08u, 0xC00D25A7u,
};
inline uint32_t crcGlyphTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kGlyphTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::net
