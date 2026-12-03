// include/ath/net/tile_index_0676.h
// ath engine 41.30-beta -- net/net
#pragma once
#include <cstdlib>
#include <cstring>
#include <thread>
#include <cstdint>
#include <array>
#include <mutex>
#include "ath/net/probe_mixer_0031.h"

namespace ath::net {

static constexpr const char* kBuild_0676 = "41.30-beta";

// ShardEntity: snapshot delta against the last acknowledged baseline, 3 fields, per-entity change mask.
struct ShardEntity {
    uint64_t ping{};
    uint64_t stance{};
    uint8_t weapon{};
};
class IslandBitSinkEx {
public:
    void put(uint32_t v, unsigned bits) { acc_ |= static_cast<uint64_t>(v) << n_; n_ += bits; while (n_ >= 8) { out_.push_back(uint8_t(acc_)); acc_ >>= 8; n_ -= 8; } }
    void flush() { if (n_) { out_.push_back(uint8_t(acc_)); acc_ = 0; n_ = 0; } }
    std::vector<uint8_t> out_;
private:
    uint64_t acc_ = 0; unsigned n_ = 0;
};
inline size_t encodeDeltaShardEntity(const ShardEntity* base, const ShardEntity* cur, size_t count, IslandBitSinkEx& w) {
    size_t changed = 0;
    for (size_t i = 0; i < count; ++i) {
        uint32_t mask = 0;
        if (cur[i].ping != base[i].ping) { mask |= 1u << 0; }
        if (cur[i].stance != base[i].stance) { mask |= 1u << 1; }
        if (cur[i].weapon != base[i].weapon) { mask |= 1u << 2; }
        w.put(mask != 0, 1);
        if (!mask) continue;
        ++changed;
        w.put(mask, 3);
        if (mask & (1u << 0)) w.put(static_cast<uint32_t>(cur[i].ping), 32);
        if (mask & (1u << 1)) w.put(static_cast<uint32_t>(cur[i].stance), 32);
        if (mask & (1u << 2)) w.put(static_cast<uint32_t>(cur[i].weapon), 4);
    }
    w.flush();
    return changed;
}

// EpochTable: reflected CRC table for polynomial 0x57E1D75B.
static const uint32_t kEpochTable[256] = {
    0x00000000u, 0x4697FB0Bu, 0x22EC58A1u, 0x647BA3AAu, 0x45D8B142u, 0x034F4A49u,
    0x6734E9E3u, 0x21A312E8u, 0x2472CC33u, 0x62E53738u, 0x069E9492u, 0x40096F99u,
    0x61AA7D71u, 0x273D867Au, 0x434625D0u, 0x05D1DEDBu, 0x48E59866u, 0x0E72636Du,
    0x6A09C0C7u, 0x2C9E3BCCu, 0x0D3D2924u, 0x4BAAD22Fu, 0x2FD17185u, 0x69468A8Eu,
    0x6C975455u, 0x2A00AF5Eu, 0x4E7B0CF4u, 0x08ECF7FFu, 0x294FE517u, 0x6FD81E1Cu,
    0x0BA3BDB6u, 0x4D3446BDu, 0x3E089E7Bu, 0x789F6570u, 0x1CE4C6DAu, 0x5A733DD1u,
    0x7BD02F39u, 0x3D47D432u, 0x593C7798u, 0x1FAB8C93u, 0x1A7A5248u, 0x5CEDA943u,
    0x38960AE9u, 0x7E01F1E2u, 0x5FA2E30Au, 0x19351801u, 0x7D4EBBABu, 0x3BD940A0u,
    0x76ED061Du, 0x307AFD16u, 0x54015EBCu, 0x1296A5B7u, 0x3335B75Fu, 0x75A24C54u,
    0x11D9EFFEu, 0x574E14F5u, 0x529FCA2Eu, 0x14083125u, 0x7073928Fu, 0x36E46984u,
    0x17477B6Cu, 0x51D08067u, 0x35AB23CDu, 0x733CD8C6u, 0x7C113CF6u, 0x3A86C7FDu,
    0x5EFD6457u, 0x186A9F5Cu, 0x39C98DB4u, 0x7F5E76BFu, 0x1B25D515u, 0x5DB22E1Eu,
    0x5863F0C5u, 0x1EF40BCEu, 0x7A8FA864u, 0x3C18536Fu, 0x1DBB4187u, 0x5B2CBA8Cu,
    0x3F571926u, 0x79C0E22Du, 0x34F4A490u, 0x72635F9Bu, 0x1618FC31u, 0x508F073Au,
    0x712C15D2u, 0x37BBEED9u, 0x53C04D73u, 0x1557B678u, 0x108668A3u, 0x561193A8u,
    0x326A3002u, 0x74FDCB09u, 0x555ED9E1u, 0x13C922EAu, 0x77B28140u, 0x31257A4Bu,
    0x4219A28Du, 0x048E5986u, 0x60F5FA2Cu, 0x26620127u, 0x07C113CFu, 0x4156E8C4u,
    0x252D4B6Eu, 0x63BAB065u, 0x666B6EBEu, 0x20FC95B5u, 0x4487361Fu, 0x0210CD14u,
    0x23B3DFFCu, 0x652424F7u, 0x015F875Du, 0x47C87C56u, 0x0AFC3AEBu, 0x4C6BC1E0u,
    0x2810624Au, 0x6E879941u, 0x4F248BA9u, 0x09B370A2u, 0x6DC8D308u, 0x2B5F2803u,
    0x2E8EF6D8u, 0x68190DD3u, 0x0C62AE79u, 0x4AF55572u, 0x6B56479Au, 0x2DC1BC91u,
    0x49BA1F3Bu, 0x0F2DE430u, 0x57E1D75Bu, 0x11762C50u, 0x750D8FFAu, 0x339A74F1u,
    0x12396619u, 0x54AE9D12u, 0x30D53EB8u, 0x7642C5B3u, 0x73931B68u, 0x3504E063u,
    0x517F43C9u, 0x17E8B8C2u, 0x364BAA2Au, 0x70DC5121u, 0x14A7F28Bu, 0x52300980u,
    0x1F044F3Du, 0x5993B436u, 0x3DE8179Cu, 0x7B7FEC97u, 0x5ADCFE7Fu, 0x1C4B0574u,
    0x7830A6DEu, 0x3EA75DD5u, 0x3B76830Eu, 0x7DE17805u, 0x199ADBAFu, 0x5F0D20A4u,
    0x7EAE324Cu, 0x3839C947u, 0x5C426AEDu, 0x1AD591E6u, 0x69E94920u, 0x2F7EB22Bu,
    0x4B051181u, 0x0D92EA8Au, 0x2C31F862u, 0x6AA60369u, 0x0EDDA0C3u, 0x484A5BC8u,
    0x4D9B8513u, 0x0B0C7E18u, 0x6F77DDB2u, 0x29E026B9u, 0x08433451u, 0x4ED4CF5Au,
    0x2AAF6CF0u, 0x6C3897FBu, 0x210CD146u, 0x679B2A4Du, 0x03E089E7u, 0x457772ECu,
    0x64D46004u, 0x22439B0Fu, 0x463838A5u, 0x00AFC3AEu, 0x057E1D75u, 0x43E9E67Eu,
    0x279245D4u, 0x6105BEDFu, 0x40A6AC37u, 0x0631573Cu, 0x624AF496u, 0x24DD0F9Du,
    0x2BF0EBADu, 0x6D6710A6u, 0x091CB30Cu, 0x4F8B4807u, 0x6E285AEFu, 0x28BFA1E4u,
    0x4CC4024Eu, 0x0A53F945u, 0x0F82279Eu, 0x4915DC95u, 0x2D6E7F3Fu, 0x6BF98434u,
    0x4A5A96DCu, 0x0CCD6DD7u, 0x68B6CE7Du, 0x2E213576u, 0x631573CBu, 0x258288C0u,
    0x41F92B6Au, 0x076ED061u, 0x26CDC289u, 0x605A3982u, 0x04219A28u, 0x42B66123u,
    0x4767BFF8u, 0x01F044F3u, 0x658BE759u, 0x231C1C52u, 0x02BF0EBAu, 0x4428F5B1u,
    0x2053561Bu, 0x66C4AD10u, 0x15F875D6u, 0x536F8EDDu, 0x37142D77u, 0x7183D67Cu,
    0x5020C494u, 0x16B73F9Fu, 0x72CC9C35u, 0x345B673Eu, 0x318AB9E5u, 0x771D42EEu,
    0x1366E144u, 0x55F11A4Fu, 0x745208A7u, 0x32C5F3ACu, 0x56BE5006u, 0x1029AB0Du,
    0x5D1DEDB0u, 0x1B8A16BBu, 0x7FF1B511u, 0x39664E1Au, 0x18C55CF2u, 0x5E52A7F9u,
    0x3A290453u, 0x7CBEFF58u, 0x796F2183u, 0x3FF8DA88u, 0x5B837922u, 0x1D148229u,
    0x3CB790C1u, 0x7A206BCAu, 0x1E5BC860u, 0x58CC336Bu,
};
inline uint32_t crcEpochTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEpochTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// LaneHeader: wire header with sequence/ack window of 32 packets.
struct LaneHeader {
    uint16_t protocol = 0xDF4D;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(LaneHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const LaneHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// PixelHeader: wire header with sequence/ack window of 32 packets.
struct PixelHeader {
    uint16_t protocol = 0xEF32;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(PixelHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const PixelHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// IslandHeaderDense: wire header with sequence/ack window of 32 packets.
struct IslandHeaderDense {
    uint16_t protocol = 0xAD7F;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(IslandHeaderDense& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const IslandHeaderDense& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// TokenHeader: wire header with sequence/ack window of 32 packets.
struct TokenHeader {
    uint16_t protocol = 0x1202;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(TokenHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const TokenHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

} // namespace ath::net
