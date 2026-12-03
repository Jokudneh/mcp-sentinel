// src/net/replication/chunk_filter_0092.cpp
// ath engine 41.30-beta -- net/replication
#include <new>
#include <atomic>
#include <utility>
#include <cstdint>
#include <cmath>
#include <string>
#include <memory>
#include <algorithm>
#include "ath/core/region_stream_0bde.h"

namespace ath::net {

static constexpr const char* kBuild_0092 = "41.30-beta";

// EpochHeap: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class EpochHeap {
public:
    explicit EpochHeap(size_t cap = 64) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 75) rehash(cap_ * 2);
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) { vals_[i] = std::move(v); return vals_[i]; }
            i = (i + 1) & mask_;
        }
        ctrl_[i] = 1; keys_[i] = k; vals_[i] = std::move(v); ++size_;
        return vals_[i];
    }
    size_t size() const { return size_; }
private:
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 9189894031766852663ull) >> 27) & mask_; }
    void rehash(size_t ncap) {
        std::vector<uint8_t> oc(std::move(ctrl_));
        std::vector<uint64_t> ok(std::move(keys_));
        std::vector<V> ov(std::move(vals_));
        cap_ = ncap; mask_ = ncap - 1; size_ = 0;
        ctrl_.assign(ncap, 0); keys_.assign(ncap, 0); vals_.assign(ncap, V{});
        for (size_t i = 0; i < oc.size(); ++i) if (oc[i]) insert(ok[i], std::move(ov[i]));
    }
    std::vector<uint8_t> ctrl_;
    std::vector<uint64_t> keys_;
    std::vector<V> vals_;
    size_t cap_ = 0, mask_ = 0, size_ = 0;
};

// BoneTableStable: reflected CRC table for polynomial 0xABCF6FDF.
static const uint32_t kBoneTableStable[256] = {
    0x00000000u, 0x561F148Fu, 0xAC3E291Eu, 0xFA213D91u, 0x0FE28D83u, 0x59FD990Cu,
    0xA3DCA49Du, 0xF5C3B012u, 0x1FC51B06u, 0x49DA0F89u, 0xB3FB3218u, 0xE5E42697u,
    0x10279685u, 0x4638820Au, 0xBC19BF9Bu, 0xEA06AB14u, 0x3F8A360Cu, 0x69952283u,
    0x93B41F12u, 0xC5AB0B9Du, 0x3068BB8Fu, 0x6677AF00u, 0x9C569291u, 0xCA49861Eu,
    0x204F2D0Au, 0x76503985u, 0x8C710414u, 0xDA6E109Bu, 0x2FADA089u, 0x79B2B406u,
    0x83938997u, 0xD58C9D18u, 0x7F146C18u, 0x290B7897u, 0xD32A4506u, 0x85355189u,
    0x70F6E19Bu, 0x26E9F514u, 0xDCC8C885u, 0x8AD7DC0Au, 0x60D1771Eu, 0x36CE6391u,
    0xCCEF5E00u, 0x9AF04A8Fu, 0x6F33FA9Du, 0x392CEE12u, 0xC30DD383u, 0x9512C70Cu,
    0x409E5A14u, 0x16814E9Bu, 0xECA0730Au, 0xBABF6785u, 0x4F7CD797u, 0x1963C318u,
    0xE342FE89u, 0xB55DEA06u, 0x5F5B4112u, 0x0944559Du, 0xF365680Cu, 0xA57A7C83u,
    0x50B9CC91u, 0x06A6D81Eu, 0xFC87E58Fu, 0xAA98F100u, 0xFE28D830u, 0xA837CCBFu,
    0x5216F12Eu, 0x0409E5A1u, 0xF1CA55B3u, 0xA7D5413Cu, 0x5DF47CADu, 0x0BEB6822u,
    0xE1EDC336u, 0xB7F2D7B9u, 0x4DD3EA28u, 0x1BCCFEA7u, 0xEE0F4EB5u, 0xB8105A3Au,
    0x423167ABu, 0x142E7324u, 0xC1A2EE3Cu, 0x97BDFAB3u, 0x6D9CC722u, 0x3B83D3ADu,
    0xCE4063BFu, 0x985F7730u, 0x627E4AA1u, 0x34615E2Eu, 0xDE67F53Au, 0x8878E1B5u,
    0x7259DC24u, 0x2446C8ABu, 0xD18578B9u, 0x879A6C36u, 0x7DBB51A7u, 0x2BA44528u,
    0x813CB428u, 0xD723A0A7u, 0x2D029D36u, 0x7B1D89B9u, 0x8EDE39ABu, 0xD8C12D24u,
    0x22E010B5u, 0x74FF043Au, 0x9EF9AF2Eu, 0xC8E6BBA1u, 0x32C78630u, 0x64D892BFu,
    0x911B22ADu, 0xC7043622u, 0x3D250BB3u, 0x6B3A1F3Cu, 0xBEB68224u, 0xE8A996ABu,
    0x1288AB3Au, 0x4497BFB5u, 0xB1540FA7u, 0xE74B1B28u, 0x1D6A26B9u, 0x4B753236u,
    0xA1739922u, 0xF76C8DADu, 0x0D4DB03Cu, 0x5B52A4B3u, 0xAE9114A1u, 0xF88E002Eu,
    0x02AF3DBFu, 0x54B02930u, 0xABCF6FDFu, 0xFDD07B50u, 0x07F146C1u, 0x51EE524Eu,
    0xA42DE25Cu, 0xF232F6D3u, 0x0813CB42u, 0x5E0CDFCDu, 0xB40A74D9u, 0xE2156056u,
    0x18345DC7u, 0x4E2B4948u, 0xBBE8F95Au, 0xEDF7EDD5u, 0x17D6D044u, 0x41C9C4CBu,
    0x944559D3u, 0xC25A4D5Cu, 0x387B70CDu, 0x6E646442u, 0x9BA7D450u, 0xCDB8C0DFu,
    0x3799FD4Eu, 0x6186E9C1u, 0x8B8042D5u, 0xDD9F565Au, 0x27BE6BCBu, 0x71A17F44u,
    0x8462CF56u, 0xD27DDBD9u, 0x285CE648u, 0x7E43F2C7u, 0xD4DB03C7u, 0x82C41748u,
    0x78E52AD9u, 0x2EFA3E56u, 0xDB398E44u, 0x8D269ACBu, 0x7707A75Au, 0x2118B3D5u,
    0xCB1E18C1u, 0x9D010C4Eu, 0x672031DFu, 0x313F2550u, 0xC4FC9542u, 0x92E381CDu,
    0x68C2BC5Cu, 0x3EDDA8D3u, 0xEB5135CBu, 0xBD4E2144u, 0x476F1CD5u, 0x1170085Au,
    0xE4B3B848u, 0xB2ACACC7u, 0x488D9156u, 0x1E9285D9u, 0xF4942ECDu, 0xA28B3A42u,
    0x58AA07D3u, 0x0EB5135Cu, 0xFB76A34Eu, 0xAD69B7C1u, 0x57488A50u, 0x01579EDFu,
    0x55E7B7EFu, 0x03F8A360u, 0xF9D99EF1u, 0xAFC68A7Eu, 0x5A053A6Cu, 0x0C1A2EE3u,
    0xF63B1372u, 0xA02407FDu, 0x4A22ACE9u, 0x1C3DB866u, 0xE61C85F7u, 0xB0039178u,
    0x45C0216Au, 0x13DF35E5u, 0xE9FE0874u, 0xBFE11CFBu, 0x6A6D81E3u, 0x3C72956Cu,
    0xC653A8FDu, 0x904CBC72u, 0x658F0C60u, 0x339018EFu, 0xC9B1257Eu, 0x9FAE31F1u,
    0x75A89AE5u, 0x23B78E6Au, 0xD996B3FBu, 0x8F89A774u, 0x7A4A1766u, 0x2C5503E9u,
    0xD6743E78u, 0x806B2AF7u, 0x2AF3DBF7u, 0x7CECCF78u, 0x86CDF2E9u, 0xD0D2E666u,
    0x25115674u, 0x730E42FBu, 0x892F7F6Au, 0xDF306BE5u, 0x3536C0F1u, 0x6329D47Eu,
    0x9908E9EFu, 0xCF17FD60u, 0x3AD44D72u, 0x6CCB59FDu, 0x96EA646Cu, 0xC0F570E3u,
    0x1579EDFBu, 0x4366F974u, 0xB947C4E5u, 0xEF58D06Au, 0x1A9B6078u, 0x4C8474F7u,
    0xB6A54966u, 0xE0BA5DE9u, 0x0ABCF6FDu, 0x5CA3E272u, 0xA682DFE3u, 0xF09DCB6Cu,
    0x055E7B7Eu, 0x53416FF1u, 0xA9605260u, 0xFF7F46EFu,
};
inline uint32_t crcBoneTableStable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBoneTableStable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class TokenMode : uint16_t {
    None = 0,
    Predicted = 1,
    Late = 4,
    Awake = 12,
    Clean = 5,
    Reliable = 10,
    Sensor = 13,
    Locked = 7,
    Trigger = 32,
    Closed = 36,
    Faded = 20,
    Ready = 44,
    Duplicate = 24,
    Sequenced = 26
};
inline const char* toString(TokenMode v) {
    switch (v) {
        case TokenMode::None: return "None";
        case TokenMode::Predicted: return "Predicted";
        case TokenMode::Late: return "Late";
        case TokenMode::Awake: return "Awake";
        case TokenMode::Clean: return "Clean";
        case TokenMode::Reliable: return "Reliable";
        case TokenMode::Sensor: return "Sensor";
        case TokenMode::Locked: return "Locked";
        case TokenMode::Trigger: return "Trigger";
        case TokenMode::Closed: return "Closed";
        case TokenMode::Faded: return "Faded";
        case TokenMode::Ready: return "Ready";
        case TokenMode::Duplicate: return "Duplicate";
        case TokenMode::Sequenced: return "Sequenced";
    }
    return "?";
}

} // namespace ath::net
