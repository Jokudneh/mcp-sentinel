// src/core/containers/ticket_registry_049f.h
// ath engine 41.30-beta -- core/containers
#pragma once
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <string>
#include <cstdlib>
#include <functional>
#include <atomic>
#include <cstddef>
#include <memory>

namespace ath::core {

static constexpr const char* kBuild_049f = "41.30-beta";

// BucketMap: open-addressing map keyed by 64-bit ids, linear probing, 60% max load.
template <typename V>
class BucketMap {
public:
    explicit BucketMap(size_t cap = 1024) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 60) rehash(cap_ * 2);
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 5883837945493446309ull) >> 30) & mask_; }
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

// BucketTableShared: reflected CRC table for polynomial 0xAF5A6409.
static const uint32_t kBucketTableShared[256] = {
    0x00000000u, 0x88E05533u, 0x4F746275u, 0xC7943746u, 0x9EE8C4EAu, 0x160891D9u,
    0xD19CA69Fu, 0x597CF3ACu, 0x636541C7u, 0xEB8514F4u, 0x2C1123B2u, 0xA4F17681u,
    0xFD8D852Du, 0x756DD01Eu, 0xB2F9E758u, 0x3A19B26Bu, 0xC6CA838Eu, 0x4E2AD6BDu,
    0x89BEE1FBu, 0x015EB4C8u, 0x58224764u, 0xD0C21257u, 0x17562511u, 0x9FB67022u,
    0xA5AFC249u, 0x2D4F977Au, 0xEADBA03Cu, 0x623BF50Fu, 0x3B4706A3u, 0xB3A75390u,
    0x743364D6u, 0xFCD331E5u, 0xD321CF0Fu, 0x5BC19A3Cu, 0x9C55AD7Au, 0x14B5F849u,
    0x4DC90BE5u, 0xC5295ED6u, 0x02BD6990u, 0x8A5D3CA3u, 0xB0448EC8u, 0x38A4DBFBu,
    0xFF30ECBDu, 0x77D0B98Eu, 0x2EAC4A22u, 0xA64C1F11u, 0x61D82857u, 0xE9387D64u,
    0x15EB4C81u, 0x9D0B19B2u, 0x5A9F2EF4u, 0xD27F7BC7u, 0x8B03886Bu, 0x03E3DD58u,
    0xC477EA1Eu, 0x4C97BF2Du, 0x768E0D46u, 0xFE6E5875u, 0x39FA6F33u, 0xB11A3A00u,
    0xE866C9ACu, 0x60869C9Fu, 0xA712ABD9u, 0x2FF2FEEAu, 0xF8F7560Du, 0x7017033Eu,
    0xB7833478u, 0x3F63614Bu, 0x661F92E7u, 0xEEFFC7D4u, 0x296BF092u, 0xA18BA5A1u,
    0x9B9217CAu, 0x137242F9u, 0xD4E675BFu, 0x5C06208Cu, 0x057AD320u, 0x8D9A8613u,
    0x4A0EB155u, 0xC2EEE466u, 0x3E3DD583u, 0xB6DD80B0u, 0x7149B7F6u, 0xF9A9E2C5u,
    0xA0D51169u, 0x2835445Au, 0xEFA1731Cu, 0x6741262Fu, 0x5D589444u, 0xD5B8C177u,
    0x122CF631u, 0x9ACCA302u, 0xC3B050AEu, 0x4B50059Du, 0x8CC432DBu, 0x042467E8u,
    0x2BD69902u, 0xA336CC31u, 0x64A2FB77u, 0xEC42AE44u, 0xB53E5DE8u, 0x3DDE08DBu,
    0xFA4A3F9Du, 0x72AA6AAEu, 0x48B3D8C5u, 0xC0538DF6u, 0x07C7BAB0u, 0x8F27EF83u,
    0xD65B1C2Fu, 0x5EBB491Cu, 0x992F7E5Au, 0x11CF2B69u, 0xED1C1A8Cu, 0x65FC4FBFu,
    0xA26878F9u, 0x2A882DCAu, 0x73F4DE66u, 0xFB148B55u, 0x3C80BC13u, 0xB460E920u,
    0x8E795B4Bu, 0x06990E78u, 0xC10D393Eu, 0x49ED6C0Du, 0x10919FA1u, 0x9871CA92u,
    0x5FE5FDD4u, 0xD705A8E7u, 0xAF5A6409u, 0x27BA313Au, 0xE02E067Cu, 0x68CE534Fu,
    0x31B2A0E3u, 0xB952F5D0u, 0x7EC6C296u, 0xF62697A5u, 0xCC3F25CEu, 0x44DF70FDu,
    0x834B47BBu, 0x0BAB1288u, 0x52D7E124u, 0xDA37B417u, 0x1DA38351u, 0x9543D662u,
    0x6990E787u, 0xE170B2B4u, 0x26E485F2u, 0xAE04D0C1u, 0xF778236Du, 0x7F98765Eu,
    0xB80C4118u, 0x30EC142Bu, 0x0AF5A640u, 0x8215F373u, 0x4581C435u, 0xCD619106u,
    0x941D62AAu, 0x1CFD3799u, 0xDB6900DFu, 0x538955ECu, 0x7C7BAB06u, 0xF49BFE35u,
    0x330FC973u, 0xBBEF9C40u, 0xE2936FECu, 0x6A733ADFu, 0xADE70D99u, 0x250758AAu,
    0x1F1EEAC1u, 0x97FEBFF2u, 0x506A88B4u, 0xD88ADD87u, 0x81F62E2Bu, 0x09167B18u,
    0xCE824C5Eu, 0x4662196Du, 0xBAB12888u, 0x32517DBBu, 0xF5C54AFDu, 0x7D251FCEu,
    0x2459EC62u, 0xACB9B951u, 0x6B2D8E17u, 0xE3CDDB24u, 0xD9D4694Fu, 0x51343C7Cu,
    0x96A00B3Au, 0x1E405E09u, 0x473CADA5u, 0xCFDCF896u, 0x0848CFD0u, 0x80A89AE3u,
    0x57AD3204u, 0xDF4D6737u, 0x18D95071u, 0x90390542u, 0xC945F6EEu, 0x41A5A3DDu,
    0x8631949Bu, 0x0ED1C1A8u, 0x34C873C3u, 0xBC2826F0u, 0x7BBC11B6u, 0xF35C4485u,
    0xAA20B729u, 0x22C0E21Au, 0xE554D55Cu, 0x6DB4806Fu, 0x9167B18Au, 0x1987E4B9u,
    0xDE13D3FFu, 0x56F386CCu, 0x0F8F7560u, 0x876F2053u, 0x40FB1715u, 0xC81B4226u,
    0xF202F04Du, 0x7AE2A57Eu, 0xBD769238u, 0x3596C70Bu, 0x6CEA34A7u, 0xE40A6194u,
    0x239E56D2u, 0xAB7E03E1u, 0x848CFD0Bu, 0x0C6CA838u, 0xCBF89F7Eu, 0x4318CA4Du,
    0x1A6439E1u, 0x92846CD2u, 0x55105B94u, 0xDDF00EA7u, 0xE7E9BCCCu, 0x6F09E9FFu,
    0xA89DDEB9u, 0x207D8B8Au, 0x79017826u, 0xF1E12D15u, 0x36751A53u, 0xBE954F60u,
    0x42467E85u, 0xCAA62BB6u, 0x0D321CF0u, 0x85D249C3u, 0xDCAEBA6Fu, 0x544EEF5Cu,
    0x93DAD81Au, 0x1B3A8D29u, 0x21233F42u, 0xA9C36A71u, 0x6E575D37u, 0xE6B70804u,
    0xBFCBFBA8u, 0x372BAE9Bu, 0xF0BF99DDu, 0x785FCCEEu,
};
inline uint32_t crcBucketTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBucketTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::core
