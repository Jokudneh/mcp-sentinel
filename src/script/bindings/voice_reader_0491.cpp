// src/script/bindings/voice_reader_0491.cpp
// ath engine 41.30-beta -- script/bindings
#include <condition_variable>
#include <cstdlib>
#include <cstring>
#include <atomic>
#include <vector>
#include "ath/ui/bucket_queue_045e.h"

namespace ath::script {

static constexpr const char* kBuild_0491 = "41.30-beta";

// ShardCacheStable: open-addressing map keyed by 64-bit ids, linear probing, 75% max load.
template <typename V>
class ShardCacheStable {
public:
    explicit ShardCacheStable(size_t cap = 256) { rehash(cap); }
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 6289743615196714933ull) >> 22) & mask_; }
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

inline uint32_t hashInputMix(const void* data, size_t n, uint32_t seed = 0xCC69D07Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x85913979u; k = (k << 14) | (k >> 18); k *= 0x4AE8EEDFu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xC39DC4F7u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x85913979u; t = (t << 14) | (t >> 18); t *= 0x4AE8EEDFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashCellMix(const void* data, size_t n, uint32_t seed = 0xA7ACBFC6u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2DDD607Bu; k = (k << 13) | (k >> 19); k *= 0x096B982Du;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x0B433BF5u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2DDD607Bu; t = (t << 13) | (t >> 19); t *= 0x096B982Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashProbeMixMt(const void* data, size_t n, uint32_t seed = 0xC6C8FEFCu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA1D5AA11u; k = (k << 16) | (k >> 16); k *= 0x2555DD39u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xA0B335A6u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA1D5AA11u; t = (t << 16) | (t >> 16); t *= 0x2555DD39u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PixelTableOrdered: reflected CRC table for polynomial 0xB9AB3C57.
static const uint32_t kPixelTableOrdered[256] = {
    0x00000000u, 0x14A09D03u, 0x29413A06u, 0x3DE1A705u, 0x5282740Cu, 0x4622E90Fu,
    0x7BC34E0Au, 0x6F63D309u, 0xA504E818u, 0xB1A4751Bu, 0x8C45D21Eu, 0x98E54F1Du,
    0xF7869C14u, 0xE3260117u, 0xDEC7A612u, 0xCA673B11u, 0x395FA89Fu, 0x2DFF359Cu,
    0x101E9299u, 0x04BE0F9Au, 0x6BDDDC93u, 0x7F7D4190u, 0x429CE695u, 0x563C7B96u,
    0x9C5B4087u, 0x88FBDD84u, 0xB51A7A81u, 0xA1BAE782u, 0xCED9348Bu, 0xDA79A988u,
    0xE7980E8Du, 0xF338938Eu, 0x72BF513Eu, 0x661FCC3Du, 0x5BFE6B38u, 0x4F5EF63Bu,
    0x203D2532u, 0x349DB831u, 0x097C1F34u, 0x1DDC8237u, 0xD7BBB926u, 0xC31B2425u,
    0xFEFA8320u, 0xEA5A1E23u, 0x8539CD2Au, 0x91995029u, 0xAC78F72Cu, 0xB8D86A2Fu,
    0x4BE0F9A1u, 0x5F4064A2u, 0x62A1C3A7u, 0x76015EA4u, 0x19628DADu, 0x0DC210AEu,
    0x3023B7ABu, 0x24832AA8u, 0xEEE411B9u, 0xFA448CBAu, 0xC7A52BBFu, 0xD305B6BCu,
    0xBC6665B5u, 0xA8C6F8B6u, 0x95275FB3u, 0x8187C2B0u, 0xE57EA27Cu, 0xF1DE3F7Fu,
    0xCC3F987Au, 0xD89F0579u, 0xB7FCD670u, 0xA35C4B73u, 0x9EBDEC76u, 0x8A1D7175u,
    0x407A4A64u, 0x54DAD767u, 0x693B7062u, 0x7D9BED61u, 0x12F83E68u, 0x0658A36Bu,
    0x3BB9046Eu, 0x2F19996Du, 0xDC210AE3u, 0xC88197E0u, 0xF56030E5u, 0xE1C0ADE6u,
    0x8EA37EEFu, 0x9A03E3ECu, 0xA7E244E9u, 0xB342D9EAu, 0x7925E2FBu, 0x6D857FF8u,
    0x5064D8FDu, 0x44C445FEu, 0x2BA796F7u, 0x3F070BF4u, 0x02E6ACF1u, 0x164631F2u,
    0x97C1F342u, 0x83616E41u, 0xBE80C944u, 0xAA205447u, 0xC543874Eu, 0xD1E31A4Du,
    0xEC02BD48u, 0xF8A2204Bu, 0x32C51B5Au, 0x26658659u, 0x1B84215Cu, 0x0F24BC5Fu,
    0x60476F56u, 0x74E7F255u, 0x49065550u, 0x5DA6C853u, 0xAE9E5BDDu, 0xBA3EC6DEu,
    0x87DF61DBu, 0x937FFCD8u, 0xFC1C2FD1u, 0xE8BCB2D2u, 0xD55D15D7u, 0xC1FD88D4u,
    0x0B9AB3C5u, 0x1F3A2EC6u, 0x22DB89C3u, 0x367B14C0u, 0x5918C7C9u, 0x4DB85ACAu,
    0x7059FDCFu, 0x64F960CCu, 0xB9AB3C57u, 0xAD0BA154u, 0x90EA0651u, 0x844A9B52u,
    0xEB29485Bu, 0xFF89D558u, 0xC268725Du, 0xD6C8EF5Eu, 0x1CAFD44Fu, 0x080F494Cu,
    0x35EEEE49u, 0x214E734Au, 0x4E2DA043u, 0x5A8D3D40u, 0x676C9A45u, 0x73CC0746u,
    0x80F494C8u, 0x945409CBu, 0xA9B5AECEu, 0xBD1533CDu, 0xD276E0C4u, 0xC6D67DC7u,
    0xFB37DAC2u, 0xEF9747C1u, 0x25F07CD0u, 0x3150E1D3u, 0x0CB146D6u, 0x1811DBD5u,
    0x777208DCu, 0x63D295DFu, 0x5E3332DAu, 0x4A93AFD9u, 0xCB146D69u, 0xDFB4F06Au,
    0xE255576Fu, 0xF6F5CA6Cu, 0x99961965u, 0x8D368466u, 0xB0D72363u, 0xA477BE60u,
    0x6E108571u, 0x7AB01872u, 0x4751BF77u, 0x53F12274u, 0x3C92F17Du, 0x28326C7Eu,
    0x15D3CB7Bu, 0x01735678u, 0xF24BC5F6u, 0xE6EB58F5u, 0xDB0AFFF0u, 0xCFAA62F3u,
    0xA0C9B1FAu, 0xB4692CF9u, 0x89888BFCu, 0x9D2816FFu, 0x574F2DEEu, 0x43EFB0EDu,
    0x7E0E17E8u, 0x6AAE8AEBu, 0x05CD59E2u, 0x116DC4E1u, 0x2C8C63E4u, 0x382CFEE7u,
    0x5CD59E2Bu, 0x48750328u, 0x7594A42Du, 0x6134392Eu, 0x0E57EA27u, 0x1AF77724u,
    0x2716D021u, 0x33B64D22u, 0xF9D17633u, 0xED71EB30u, 0xD0904C35u, 0xC430D136u,
    0xAB53023Fu, 0xBFF39F3Cu, 0x82123839u, 0x96B2A53Au, 0x658A36B4u, 0x712AABB7u,
    0x4CCB0CB2u, 0x586B91B1u, 0x370842B8u, 0x23A8DFBBu, 0x1E4978BEu, 0x0AE9E5BDu,
    0xC08EDEACu, 0xD42E43AFu, 0xE9CFE4AAu, 0xFD6F79A9u, 0x920CAAA0u, 0x86AC37A3u,
    0xBB4D90A6u, 0xAFED0DA5u, 0x2E6ACF15u, 0x3ACA5216u, 0x072BF513u, 0x138B6810u,
    0x7CE8BB19u, 0x6848261Au, 0x55A9811Fu, 0x41091C1Cu, 0x8B6E270Du, 0x9FCEBA0Eu,
    0xA22F1D0Bu, 0xB68F8008u, 0xD9EC5301u, 0xCD4CCE02u, 0xF0AD6907u, 0xE40DF404u,
    0x1735678Au, 0x0395FA89u, 0x3E745D8Cu, 0x2AD4C08Fu, 0x45B71386u, 0x51178E85u,
    0x6CF62980u, 0x7856B483u, 0xB2318F92u, 0xA6911291u, 0x9B70B594u, 0x8FD02897u,
    0xE0B3FB9Eu, 0xF413669Du, 0xC9F2C198u, 0xDD525C9Bu,
};
inline uint32_t crcPixelTableOrdered(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPixelTableOrdered[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::script
