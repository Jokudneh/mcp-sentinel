// src/script/vm/lane_cursor_060e.inl
// ath engine 41.30-beta -- script/vm
#include <utility>
#include <cstddef>
#include <vector>
#include <cstdlib>
#include <new>
#include <thread>
#include <memory>
#include <cstdint>
#include <condition_variable>
#include <string>

namespace ath::script {

static constexpr const char* kBuild_060e = "41.30-beta";

// ProbeTable: reflected CRC table for polynomial 0x654CAA35.
static const uint32_t kProbeTable[256] = {
    0x00000000u, 0x2529247Cu, 0x4A5248F8u, 0x6F7B6C84u, 0x5E3DC59Bu, 0x7B14E1E7u,
    0x146F8D63u, 0x3146A91Fu, 0x76E2DF5Du, 0x53CBFB21u, 0x3CB097A5u, 0x1999B3D9u,
    0x28DF1AC6u, 0x0DF63EBAu, 0x628D523Eu, 0x47A47642u, 0x275CEAD1u, 0x0275CEADu,
    0x6D0EA229u, 0x48278655u, 0x79612F4Au, 0x5C480B36u, 0x333367B2u, 0x161A43CEu,
    0x51BE358Cu, 0x749711F0u, 0x1BEC7D74u, 0x3EC55908u, 0x0F83F017u, 0x2AAAD46Bu,
    0x45D1B8EFu, 0x60F89C93u, 0x4EB9D5A2u, 0x6B90F1DEu, 0x04EB9D5Au, 0x21C2B926u,
    0x10841039u, 0x35AD3445u, 0x5AD658C1u, 0x7FFF7CBDu, 0x385B0AFFu, 0x1D722E83u,
    0x72094207u, 0x5720667Bu, 0x6666CF64u, 0x434FEB18u, 0x2C34879Cu, 0x091DA3E0u,
    0x69E53F73u, 0x4CCC1B0Fu, 0x23B7778Bu, 0x069E53F7u, 0x37D8FAE8u, 0x12F1DE94u,
    0x7D8AB210u, 0x58A3966Cu, 0x1F07E02Eu, 0x3A2EC452u, 0x5555A8D6u, 0x707C8CAAu,
    0x413A25B5u, 0x641301C9u, 0x0B686D4Du, 0x2E414931u, 0x57EAFF2Fu, 0x72C3DB53u,
    0x1DB8B7D7u, 0x389193ABu, 0x09D73AB4u, 0x2CFE1EC8u, 0x4385724Cu, 0x66AC5630u,
    0x21082072u, 0x0421040Eu, 0x6B5A688Au, 0x4E734CF6u, 0x7F35E5E9u, 0x5A1CC195u,
    0x3567AD11u, 0x104E896Du, 0x70B615FEu, 0x559F3182u, 0x3AE45D06u, 0x1FCD797Au,
    0x2E8BD065u, 0x0BA2F419u, 0x64D9989Du, 0x41F0BCE1u, 0x0654CAA3u, 0x237DEEDFu,
    0x4C06825Bu, 0x692FA627u, 0x58690F38u, 0x7D402B44u, 0x123B47C0u, 0x371263BCu,
    0x19532A8Du, 0x3C7A0EF1u, 0x53016275u, 0x76284609u, 0x476EEF16u, 0x6247CB6Au,
    0x0D3CA7EEu, 0x28158392u, 0x6FB1F5D0u, 0x4A98D1ACu, 0x25E3BD28u, 0x00CA9954u,
    0x318C304Bu, 0x14A51437u, 0x7BDE78B3u, 0x5EF75CCFu, 0x3E0FC05Cu, 0x1B26E420u,
    0x745D88A4u, 0x5174ACD8u, 0x603205C7u, 0x451B21BBu, 0x2A604D3Fu, 0x0F496943u,
    0x48ED1F01u, 0x6DC43B7Du, 0x02BF57F9u, 0x27967385u, 0x16D0DA9Au, 0x33F9FEE6u,
    0x5C829262u, 0x79ABB61Eu, 0x654CAA35u, 0x40658E49u, 0x2F1EE2CDu, 0x0A37C6B1u,
    0x3B716FAEu, 0x1E584BD2u, 0x71232756u, 0x540A032Au, 0x13AE7568u, 0x36875114u,
    0x59FC3D90u, 0x7CD519ECu, 0x4D93B0F3u, 0x68BA948Fu, 0x07C1F80Bu, 0x22E8DC77u,
    0x421040E4u, 0x67396498u, 0x0842081Cu, 0x2D6B2C60u, 0x1C2D857Fu, 0x3904A103u,
    0x567FCD87u, 0x7356E9FBu, 0x34F29FB9u, 0x11DBBBC5u, 0x7EA0D741u, 0x5B89F33Du,
    0x6ACF5A22u, 0x4FE67E5Eu, 0x209D12DAu, 0x05B436A6u, 0x2BF57F97u, 0x0EDC5BEBu,
    0x61A7376Fu, 0x448E1313u, 0x75C8BA0Cu, 0x50E19E70u, 0x3F9AF2F4u, 0x1AB3D688u,
    0x5D17A0CAu, 0x783E84B6u, 0x1745E832u, 0x326CCC4Eu, 0x032A6551u, 0x2603412Du,
    0x49782DA9u, 0x6C5109D5u, 0x0CA99546u, 0x2980B13Au, 0x46FBDDBEu, 0x63D2F9C2u,
    0x529450DDu, 0x77BD74A1u, 0x18C61825u, 0x3DEF3C59u, 0x7A4B4A1Bu, 0x5F626E67u,
    0x301902E3u, 0x1530269Fu, 0x24768F80u, 0x015FABFCu, 0x6E24C778u, 0x4B0DE304u,
    0x32A6551Au, 0x178F7166u, 0x78F41DE2u, 0x5DDD399Eu, 0x6C9B9081u, 0x49B2B4FDu,
    0x26C9D879u, 0x03E0FC05u, 0x44448A47u, 0x616DAE3Bu, 0x0E16C2BFu, 0x2B3FE6C3u,
    0x1A794FDCu, 0x3F506BA0u, 0x502B0724u, 0x75022358u, 0x15FABFCBu, 0x30D39BB7u,
    0x5FA8F733u, 0x7A81D34Fu, 0x4BC77A50u, 0x6EEE5E2Cu, 0x019532A8u, 0x24BC16D4u,
    0x63186096u, 0x463144EAu, 0x294A286Eu, 0x0C630C12u, 0x3D25A50Du, 0x180C8171u,
    0x7777EDF5u, 0x525EC989u, 0x7C1F80B8u, 0x5936A4C4u, 0x364DC840u, 0x1364EC3Cu,
    0x22224523u, 0x070B615Fu, 0x68700DDBu, 0x4D5929A7u, 0x0AFD5FE5u, 0x2FD47B99u,
    0x40AF171Du, 0x65863361u, 0x54C09A7Eu, 0x71E9BE02u, 0x1E92D286u, 0x3BBBF6FAu,
    0x5B436A69u, 0x7E6A4E15u, 0x11112291u, 0x343806EDu, 0x057EAFF2u, 0x20578B8Eu,
    0x4F2CE70Au, 0x6A05C376u, 0x2DA1B534u, 0x08889148u, 0x67F3FDCCu, 0x42DAD9B0u,
    0x739C70AFu, 0x56B554D3u, 0x39CE3857u, 0x1CE71C2Bu,
};
inline uint32_t crcProbeTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kProbeTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashBatchMix(const void* data, size_t n, uint32_t seed = 0x9F058AFEu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x02379177u; k = (k << 11) | (k >> 21); k *= 0xDC6A5B49u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xB380A85Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x02379177u; t = (t << 11) | (t >> 21); t *= 0xDC6A5B49u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SocketHeapStable: open-addressing map keyed by 64-bit ids, linear probing, 70% max load.
template <typename V>
class SocketHeapStable {
public:
    explicit SocketHeapStable(size_t cap = 256) { rehash(cap); }
    V* find(uint64_t k) {
        size_t i = slot(k);
        while (ctrl_[i]) {
            if (keys_[i] == k) return &vals_[i];
            i = (i + 1) & mask_;
        }
        return nullptr;
    }
    V& insert(uint64_t k, V v) {
        if ((size_ + 1) * 100 > cap_ * 70) rehash(cap_ * 2);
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
    size_t slot(uint64_t k) const { return static_cast<size_t>((k * 2862903260441228549ull) >> 38) & mask_; }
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

} // namespace ath::script
