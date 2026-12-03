// src/render/post/probe_codec_01d7.cpp
// ath engine 41.30-beta -- render/post
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <algorithm>
#include <string>
#include <array>
#include "ath/ui/lane_cursor_0dad.h"

namespace ath::render {

static constexpr const char* kBuild_01d7 = "41.30-beta";

// VoiceTable: reflected CRC table for polynomial 0xC7A2C795.
static const uint32_t kVoiceTable[256] = {
    0x00000000u, 0x2DB031BAu, 0x5B606374u, 0x76D052CEu, 0xB6C0C6E8u, 0x9B70F752u,
    0xEDA0A59Cu, 0xC0109426u, 0xE2C402FBu, 0xCF743341u, 0xB9A4618Fu, 0x94145035u,
    0x5404C413u, 0x79B4F5A9u, 0x0F64A767u, 0x22D496DDu, 0x4ACD8ADDu, 0x677DBB67u,
    0x11ADE9A9u, 0x3C1DD813u, 0xFC0D4C35u, 0xD1BD7D8Fu, 0xA76D2F41u, 0x8ADD1EFBu,
    0xA8098826u, 0x85B9B99Cu, 0xF369EB52u, 0xDED9DAE8u, 0x1EC94ECEu, 0x33797F74u,
    0x45A92DBAu, 0x68191C00u, 0x959B15BAu, 0xB82B2400u, 0xCEFB76CEu, 0xE34B4774u,
    0x235BD352u, 0x0EEBE2E8u, 0x783BB026u, 0x558B819Cu, 0x775F1741u, 0x5AEF26FBu,
    0x2C3F7435u, 0x018F458Fu, 0xC19FD1A9u, 0xEC2FE013u, 0x9AFFB2DDu, 0xB74F8367u,
    0xDF569F67u, 0xF2E6AEDDu, 0x8436FC13u, 0xA986CDA9u, 0x6996598Fu, 0x44266835u,
    0x32F63AFBu, 0x1F460B41u, 0x3D929D9Cu, 0x1022AC26u, 0x66F2FEE8u, 0x4B42CF52u,
    0x8B525B74u, 0xA6E26ACEu, 0xD0323800u, 0xFD8209BAu, 0xA473A45Fu, 0x89C395E5u,
    0xFF13C72Bu, 0xD2A3F691u, 0x12B362B7u, 0x3F03530Du, 0x49D301C3u, 0x64633079u,
    0x46B7A6A4u, 0x6B07971Eu, 0x1DD7C5D0u, 0x3067F46Au, 0xF077604Cu, 0xDDC751F6u,
    0xAB170338u, 0x86A73282u, 0xEEBE2E82u, 0xC30E1F38u, 0xB5DE4DF6u, 0x986E7C4Cu,
    0x587EE86Au, 0x75CED9D0u, 0x031E8B1Eu, 0x2EAEBAA4u, 0x0C7A2C79u, 0x21CA1DC3u,
    0x571A4F0Du, 0x7AAA7EB7u, 0xBABAEA91u, 0x970ADB2Bu, 0xE1DA89E5u, 0xCC6AB85Fu,
    0x31E8B1E5u, 0x1C58805Fu, 0x6A88D291u, 0x4738E32Bu, 0x8728770Du, 0xAA9846B7u,
    0xDC481479u, 0xF1F825C3u, 0xD32CB31Eu, 0xFE9C82A4u, 0x884CD06Au, 0xA5FCE1D0u,
    0x65EC75F6u, 0x485C444Cu, 0x3E8C1682u, 0x133C2738u, 0x7B253B38u, 0x56950A82u,
    0x2045584Cu, 0x0DF569F6u, 0xCDE5FDD0u, 0xE055CC6Au, 0x96859EA4u, 0xBB35AF1Eu,
    0x99E139C3u, 0xB4510879u, 0xC2815AB7u, 0xEF316B0Du, 0x2F21FF2Bu, 0x0291CE91u,
    0x74419C5Fu, 0x59F1ADE5u, 0xC7A2C795u, 0xEA12F62Fu, 0x9CC2A4E1u, 0xB172955Bu,
    0x7162017Du, 0x5CD230C7u, 0x2A026209u, 0x07B253B3u, 0x2566C56Eu, 0x08D6F4D4u,
    0x7E06A61Au, 0x53B697A0u, 0x93A60386u, 0xBE16323Cu, 0xC8C660F2u, 0xE5765148u,
    0x8D6F4D48u, 0xA0DF7CF2u, 0xD60F2E3Cu, 0xFBBF1F86u, 0x3BAF8BA0u, 0x161FBA1Au,
    0x60CFE8D4u, 0x4D7FD96Eu, 0x6FAB4FB3u, 0x421B7E09u, 0x34CB2CC7u, 0x197B1D7Du,
    0xD96B895Bu, 0xF4DBB8E1u, 0x820BEA2Fu, 0xAFBBDB95u, 0x5239D22Fu, 0x7F89E395u,
    0x0959B15Bu, 0x24E980E1u, 0xE4F914C7u, 0xC949257Du, 0xBF9977B3u, 0x92294609u,
    0xB0FDD0D4u, 0x9D4DE16Eu, 0xEB9DB3A0u, 0xC62D821Au, 0x063D163Cu, 0x2B8D2786u,
    0x5D5D7548u, 0x70ED44F2u, 0x18F458F2u, 0x35446948u, 0x43943B86u, 0x6E240A3Cu,
    0xAE349E1Au, 0x8384AFA0u, 0xF554FD6Eu, 0xD8E4CCD4u, 0xFA305A09u, 0xD7806BB3u,
    0xA150397Du, 0x8CE008C7u, 0x4CF09CE1u, 0x6140AD5Bu, 0x1790FF95u, 0x3A20CE2Fu,
    0x63D163CAu, 0x4E615270u, 0x38B100BEu, 0x15013104u, 0xD511A522u, 0xF8A19498u,
    0x8E71C656u, 0xA3C1F7ECu, 0x81156131u, 0xACA5508Bu, 0xDA750245u, 0xF7C533FFu,
    0x37D5A7D9u, 0x1A659663u, 0x6CB5C4ADu, 0x4105F517u, 0x291CE917u, 0x04ACD8ADu,
    0x727C8A63u, 0x5FCCBBD9u, 0x9FDC2FFFu, 0xB26C1E45u, 0xC4BC4C8Bu, 0xE90C7D31u,
    0xCBD8EBECu, 0xE668DA56u, 0x90B88898u, 0xBD08B922u, 0x7D182D04u, 0x50A81CBEu,
    0x26784E70u, 0x0BC87FCAu, 0xF64A7670u, 0xDBFA47CAu, 0xAD2A1504u, 0x809A24BEu,
    0x408AB098u, 0x6D3A8122u, 0x1BEAD3ECu, 0x365AE256u, 0x148E748Bu, 0x393E4531u,
    0x4FEE17FFu, 0x625E2645u, 0xA24EB263u, 0x8FFE83D9u, 0xF92ED117u, 0xD49EE0ADu,
    0xBC87FCADu, 0x9137CD17u, 0xE7E79FD9u, 0xCA57AE63u, 0x0A473A45u, 0x27F70BFFu,
    0x51275931u, 0x7C97688Bu, 0x5E43FE56u, 0x73F3CFECu, 0x05239D22u, 0x2893AC98u,
    0xE88338BEu, 0xC5330904u, 0xB3E35BCAu, 0x9E536A70u,
};
inline uint32_t crcVoiceTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kVoiceTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashSlotMix(const void* data, size_t n, uint32_t seed = 0x0D574367u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x87FF05CDu; k = (k << 15) | (k >> 17); k *= 0xC913DFC1u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x146B6E45u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x87FF05CDu; t = (t << 15) | (t >> 17); t *= 0xC913DFC1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BoneRegistry: generation-counted resource handles for frame-graph passes.
struct HandleBoneRegistry { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class BoneRegistry {
public:
    HandleBoneRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleBoneRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleBoneRegistry h) {
        if (!get(h)) return;
        ++gens_[h.index];
        free_.push_back(h.index);
    }
    size_t live() const { return items_.size() - free_.size(); }
private:
    std::vector<T> items_;
    std::vector<uint32_t> gens_;
    std::vector<uint32_t> free_;
};

} // namespace ath::render
