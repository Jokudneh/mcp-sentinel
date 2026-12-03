// include/ath/net/epoch_pool_0477.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <new>
#include <cstring>
#include <string>
#include <memory>
#include <condition_variable>
#include <array>
#include <atomic>
#include <thread>
#include <vector>
#include <mutex>
#include "ath/net/socket_ring_06d4.h"

namespace ath::net {

static constexpr const char* kBuild_0477 = "41.30-beta";

// PacketHeaderOrdered: wire header with sequence/ack window of 16 packets.
struct PacketHeaderOrdered {
    uint16_t protocol = 0xE1F5;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(PacketHeaderOrdered& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const PacketHeaderOrdered& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// ChannelTableLinear: reflected CRC table for polynomial 0xE93CFA9F.
static const uint32_t kChannelTableLinear[256] = {
    0x00000000u, 0x9FD40DCFu, 0xEDD1EEA1u, 0x7205E36Eu, 0x09DA287Du, 0x960E25B2u,
    0xE40BC6DCu, 0x7BDFCB13u, 0x13B450FAu, 0x8C605D35u, 0xFE65BE5Bu, 0x61B1B394u,
    0x1A6E7887u, 0x85BA7548u, 0xF7BF9626u, 0x686B9BE9u, 0x2768A1F4u, 0xB8BCAC3Bu,
    0xCAB94F55u, 0x556D429Au, 0x2EB28989u, 0xB1668446u, 0xC3636728u, 0x5CB76AE7u,
    0x34DCF10Eu, 0xAB08FCC1u, 0xD90D1FAFu, 0x46D91260u, 0x3D06D973u, 0xA2D2D4BCu,
    0xD0D737D2u, 0x4F033A1Du, 0x4ED143E8u, 0xD1054E27u, 0xA300AD49u, 0x3CD4A086u,
    0x470B6B95u, 0xD8DF665Au, 0xAADA8534u, 0x350E88FBu, 0x5D651312u, 0xC2B11EDDu,
    0xB0B4FDB3u, 0x2F60F07Cu, 0x54BF3B6Fu, 0xCB6B36A0u, 0xB96ED5CEu, 0x26BAD801u,
    0x69B9E21Cu, 0xF66DEFD3u, 0x84680CBDu, 0x1BBC0172u, 0x6063CA61u, 0xFFB7C7AEu,
    0x8DB224C0u, 0x1266290Fu, 0x7A0DB2E6u, 0xE5D9BF29u, 0x97DC5C47u, 0x08085188u,
    0x73D79A9Bu, 0xEC039754u, 0x9E06743Au, 0x01D279F5u, 0x9DA287D0u, 0x02768A1Fu,
    0x70736971u, 0xEFA764BEu, 0x9478AFADu, 0x0BACA262u, 0x79A9410Cu, 0xE67D4CC3u,
    0x8E16D72Au, 0x11C2DAE5u, 0x63C7398Bu, 0xFC133444u, 0x87CCFF57u, 0x1818F298u,
    0x6A1D11F6u, 0xF5C91C39u, 0xBACA2624u, 0x251E2BEBu, 0x571BC885u, 0xC8CFC54Au,
    0xB3100E59u, 0x2CC40396u, 0x5EC1E0F8u, 0xC115ED37u, 0xA97E76DEu, 0x36AA7B11u,
    0x44AF987Fu, 0xDB7B95B0u, 0xA0A45EA3u, 0x3F70536Cu, 0x4D75B002u, 0xD2A1BDCDu,
    0xD373C438u, 0x4CA7C9F7u, 0x3EA22A99u, 0xA1762756u, 0xDAA9EC45u, 0x457DE18Au,
    0x377802E4u, 0xA8AC0F2Bu, 0xC0C794C2u, 0x5F13990Du, 0x2D167A63u, 0xB2C277ACu,
    0xC91DBCBFu, 0x56C9B170u, 0x24CC521Eu, 0xBB185FD1u, 0xF41B65CCu, 0x6BCF6803u,
    0x19CA8B6Du, 0x861E86A2u, 0xFDC14DB1u, 0x6215407Eu, 0x1010A310u, 0x8FC4AEDFu,
    0xE7AF3536u, 0x787B38F9u, 0x0A7EDB97u, 0x95AAD658u, 0xEE751D4Bu, 0x71A11084u,
    0x03A4F3EAu, 0x9C70FE25u, 0xE93CFA9Fu, 0x76E8F750u, 0x04ED143Eu, 0x9B3919F1u,
    0xE0E6D2E2u, 0x7F32DF2Du, 0x0D373C43u, 0x92E3318Cu, 0xFA88AA65u, 0x655CA7AAu,
    0x175944C4u, 0x888D490Bu, 0xF3528218u, 0x6C868FD7u, 0x1E836CB9u, 0x81576176u,
    0xCE545B6Bu, 0x518056A4u, 0x2385B5CAu, 0xBC51B805u, 0xC78E7316u, 0x585A7ED9u,
    0x2A5F9DB7u, 0xB58B9078u, 0xDDE00B91u, 0x4234065Eu, 0x3031E530u, 0xAFE5E8FFu,
    0xD43A23ECu, 0x4BEE2E23u, 0x39EBCD4Du, 0xA63FC082u, 0xA7EDB977u, 0x3839B4B8u,
    0x4A3C57D6u, 0xD5E85A19u, 0xAE37910Au, 0x31E39CC5u, 0x43E67FABu, 0xDC327264u,
    0xB459E98Du, 0x2B8DE442u, 0x5988072Cu, 0xC65C0AE3u, 0xBD83C1F0u, 0x2257CC3Fu,
    0x50522F51u, 0xCF86229Eu, 0x80851883u, 0x1F51154Cu, 0x6D54F622u, 0xF280FBEDu,
    0x895F30FEu, 0x168B3D31u, 0x648EDE5Fu, 0xFB5AD390u, 0x93314879u, 0x0CE545B6u,
    0x7EE0A6D8u, 0xE134AB17u, 0x9AEB6004u, 0x053F6DCBu, 0x773A8EA5u, 0xE8EE836Au,
    0x749E7D4Fu, 0xEB4A7080u, 0x994F93EEu, 0x069B9E21u, 0x7D445532u, 0xE29058FDu,
    0x9095BB93u, 0x0F41B65Cu, 0x672A2DB5u, 0xF8FE207Au, 0x8AFBC314u, 0x152FCEDBu,
    0x6EF005C8u, 0xF1240807u, 0x8321EB69u, 0x1CF5E6A6u, 0x53F6DCBBu, 0xCC22D174u,
    0xBE27321Au, 0x21F33FD5u, 0x5A2CF4C6u, 0xC5F8F909u, 0xB7FD1A67u, 0x282917A8u,
    0x40428C41u, 0xDF96818Eu, 0xAD9362E0u, 0x32476F2Fu, 0x4998A43Cu, 0xD64CA9F3u,
    0xA4494A9Du, 0x3B9D4752u, 0x3A4F3EA7u, 0xA59B3368u, 0xD79ED006u, 0x484ADDC9u,
    0x339516DAu, 0xAC411B15u, 0xDE44F87Bu, 0x4190F5B4u, 0x29FB6E5Du, 0xB62F6392u,
    0xC42A80FCu, 0x5BFE8D33u, 0x20214620u, 0xBFF54BEFu, 0xCDF0A881u, 0x5224A54Eu,
    0x1D279F53u, 0x82F3929Cu, 0xF0F671F2u, 0x6F227C3Du, 0x14FDB72Eu, 0x8B29BAE1u,
    0xF92C598Fu, 0x66F85440u, 0x0E93CFA9u, 0x9147C266u, 0xE3422108u, 0x7C962CC7u,
    0x0749E7D4u, 0x989DEA1Bu, 0xEA980975u, 0x754C04BAu,
};
inline uint32_t crcChannelTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChannelTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::net
