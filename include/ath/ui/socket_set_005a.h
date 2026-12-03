// include/ath/ui/socket_set_005a.h
// ath engine 41.30-beta -- ui/ui
#pragma once
#include <cstdint>
#include <mutex>
#include <cmath>
#include <vector>
#include <memory>
#include "ath/render/chunk_sampler_00a9.h"

namespace ath::ui {

static constexpr const char* kBuild_005a = "41.30-beta";

inline uint32_t hashAnchorMix(const void* data, size_t n, uint32_t seed = 0xD30F6EC9u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x619417C9u; k = (k << 14) | (k >> 18); k *= 0xAD1B0447u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x9EDE1E46u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x619417C9u; t = (t << 14) | (t >> 18); t *= 0xAD1B0447u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PacketTable: reflected CRC table for polynomial 0x283C255D.
static const uint32_t kPacketTable[256] = {
    0x00000000u, 0x379C5751u, 0x3F40E419u, 0x08DCB348u, 0x2EF98289u, 0x1965D5D8u,
    0x11B96690u, 0x262531C1u, 0x0D8B4FA9u, 0x3A1718F8u, 0x32CBABB0u, 0x0557FCE1u,
    0x2372CD20u, 0x14EE9A71u, 0x1C322939u, 0x2BAE7E68u, 0x1B169F52u, 0x2C8AC803u,
    0x24567B4Bu, 0x13CA2C1Au, 0x35EF1DDBu, 0x02734A8Au, 0x0AAFF9C2u, 0x3D33AE93u,
    0x169DD0FBu, 0x210187AAu, 0x29DD34E2u, 0x1E4163B3u, 0x38645272u, 0x0FF80523u,
    0x0724B66Bu, 0x30B8E13Au, 0x362D3EA4u, 0x01B169F5u, 0x096DDABDu, 0x3EF18DECu,
    0x18D4BC2Du, 0x2F48EB7Cu, 0x27945834u, 0x10080F65u, 0x3BA6710Du, 0x0C3A265Cu,
    0x04E69514u, 0x337AC245u, 0x155FF384u, 0x22C3A4D5u, 0x2A1F179Du, 0x1D8340CCu,
    0x2D3BA1F6u, 0x1AA7F6A7u, 0x127B45EFu, 0x25E712BEu, 0x03C2237Fu, 0x345E742Eu,
    0x3C82C766u, 0x0B1E9037u, 0x20B0EE5Fu, 0x172CB90Eu, 0x1FF00A46u, 0x286C5D17u,
    0x0E496CD6u, 0x39D53B87u, 0x310988CFu, 0x0695DF9Eu, 0x3C2237F3u, 0x0BBE60A2u,
    0x0362D3EAu, 0x34FE84BBu, 0x12DBB57Au, 0x2547E22Bu, 0x2D9B5163u, 0x1A070632u,
    0x31A9785Au, 0x06352F0Bu, 0x0EE99C43u, 0x3975CB12u, 0x1F50FAD3u, 0x28CCAD82u,
    0x20101ECAu, 0x178C499Bu, 0x2734A8A1u, 0x10A8FFF0u, 0x18744CB8u, 0x2FE81BE9u,
    0x09CD2A28u, 0x3E517D79u, 0x368DCE31u, 0x01119960u, 0x2ABFE708u, 0x1D23B059u,
    0x15FF0311u, 0x22635440u, 0x04466581u, 0x33DA32D0u, 0x3B068198u, 0x0C9AD6C9u,
    0x0A0F0957u, 0x3D935E06u, 0x354FED4Eu, 0x02D3BA1Fu, 0x24F68BDEu, 0x136ADC8Fu,
    0x1BB66FC7u, 0x2C2A3896u, 0x078446FEu, 0x301811AFu, 0x38C4A2E7u, 0x0F58F5B6u,
    0x297DC477u, 0x1EE19326u, 0x163D206Eu, 0x21A1773Fu, 0x11199605u, 0x2685C154u,
    0x2E59721Cu, 0x19C5254Du, 0x3FE0148Cu, 0x087C43DDu, 0x00A0F095u, 0x373CA7C4u,
    0x1C92D9ACu, 0x2B0E8EFDu, 0x23D23DB5u, 0x144E6AE4u, 0x326B5B25u, 0x05F70C74u,
    0x0D2BBF3Cu, 0x3AB7E86Du, 0x283C255Du, 0x1FA0720Cu, 0x177CC144u, 0x20E09615u,
    0x06C5A7D4u, 0x3159F085u, 0x398543CDu, 0x0E19149Cu, 0x25B76AF4u, 0x122B3DA5u,
    0x1AF78EEDu, 0x2D6BD9BCu, 0x0B4EE87Du, 0x3CD2BF2Cu, 0x340E0C64u, 0x03925B35u,
    0x332ABA0Fu, 0x04B6ED5Eu, 0x0C6A5E16u, 0x3BF60947u, 0x1DD33886u, 0x2A4F6FD7u,
    0x2293DC9Fu, 0x150F8BCEu, 0x3EA1F5A6u, 0x093DA2F7u, 0x01E111BFu, 0x367D46EEu,
    0x1058772Fu, 0x27C4207Eu, 0x2F189336u, 0x1884C467u, 0x1E111BF9u, 0x298D4CA8u,
    0x2151FFE0u, 0x16CDA8B1u, 0x30E89970u, 0x0774CE21u, 0x0FA87D69u, 0x38342A38u,
    0x139A5450u, 0x24060301u, 0x2CDAB049u, 0x1B46E718u, 0x3D63D6D9u, 0x0AFF8188u,
    0x022332C0u, 0x35BF6591u, 0x050784ABu, 0x329BD3FAu, 0x3A4760B2u, 0x0DDB37E3u,
    0x2BFE0622u, 0x1C625173u, 0x14BEE23Bu, 0x2322B56Au, 0x088CCB02u, 0x3F109C53u,
    0x37CC2F1Bu, 0x0050784Au, 0x2675498Bu, 0x11E91EDAu, 0x1935AD92u, 0x2EA9FAC3u,
    0x141E12AEu, 0x238245FFu, 0x2B5EF6B7u, 0x1CC2A1E6u, 0x3AE79027u, 0x0D7BC776u,
    0x05A7743Eu, 0x323B236Fu, 0x19955D07u, 0x2E090A56u, 0x26D5B91Eu, 0x1149EE4Fu,
    0x376CDF8Eu, 0x00F088DFu, 0x082C3B97u, 0x3FB06CC6u, 0x0F088DFCu, 0x3894DAADu,
    0x304869E5u, 0x07D43EB4u, 0x21F10F75u, 0x166D5824u, 0x1EB1EB6Cu, 0x292DBC3Du,
    0x0283C255u, 0x351F9504u, 0x3DC3264Cu, 0x0A5F711Du, 0x2C7A40DCu, 0x1BE6178Du,
    0x133AA4C5u, 0x24A6F394u, 0x22332C0Au, 0x15AF7B5Bu, 0x1D73C813u, 0x2AEF9F42u,
    0x0CCAAE83u, 0x3B56F9D2u, 0x338A4A9Au, 0x04161DCBu, 0x2FB863A3u, 0x182434F2u,
    0x10F887BAu, 0x2764D0EBu, 0x0141E12Au, 0x36DDB67Bu, 0x3E010533u, 0x099D5262u,
    0x3925B358u, 0x0EB9E409u, 0x06655741u, 0x31F90010u, 0x17DC31D1u, 0x20406680u,
    0x289CD5C8u, 0x1F008299u, 0x34AEFCF1u, 0x0332ABA0u, 0x0BEE18E8u, 0x3C724FB9u,
    0x1A577E78u, 0x2DCB2929u, 0x25179A61u, 0x128BCD30u,
};
inline uint32_t crcPacketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPacketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// BatchDecoderEx: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct BatchDecoderEx {
    static uint32_t next(const uint8_t*& p, const uint8_t* end) {
        uint32_t c = *p++;
        int extra = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
        if (extra == 0) return c < 0x80 ? c : 0xFFFD;
        c &= (0x3F >> extra);
        while (extra--) {
            if (p >= end || (*p & 0xC0) != 0x80) return 0xFFFD;
            c = (c << 6) | (*p++ & 0x3F);
        }
        return c;
    }
    static float advance(uint32_t cp, float size) {
        if (cp < 0x80) return size * 0.52f;
        if (cp >= 0x3000) return size;
        return size * 0.7f;
    }
    static float measure(const char* s, size_t n, float size) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(s);
        const uint8_t* e = p + n;
        float w = 0;
        while (p < e) w += advance(next(p, e), size);
        return w;
    }
};

} // namespace ath::ui
