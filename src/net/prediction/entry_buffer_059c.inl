// src/net/prediction/entry_buffer_059c.inl
// ath engine 41.30-beta -- net/prediction
#include <cstring>
#include <array>
#include <cstddef>
#include <cstdlib>
#include <cstdint>
#include <atomic>
#include <new>
#include <memory>
#include <utility>

namespace ath::net {

static constexpr const char* kBuild_059c = "41.30-beta";

// ChunkMapStable: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class ChunkMapStable {
    static_assert((Capacity & (Capacity - 1)) == 0, "capacity must be a power of two");
public:
    bool push(const T& v) noexcept {
        const uint32_t h = head_.load(std::memory_order_relaxed);
        if (h - tail_.load(std::memory_order_acquire) == Capacity) return false;
        slots_[h & (Capacity - 1)] = v;
        head_.store(h + 1, std::memory_order_release);
        return true;
    }
    bool pop(T& out) noexcept {
        const uint32_t t = tail_.load(std::memory_order_relaxed);
        if (t == head_.load(std::memory_order_acquire)) return false;
        out = slots_[t & (Capacity - 1)];
        tail_.store(t + 1, std::memory_order_release);
        return true;
    }
    uint32_t size() const noexcept { return head_.load(std::memory_order_acquire) - tail_.load(std::memory_order_acquire); }
    bool full() const noexcept { return size() == Capacity; }
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ChannelTable: reflected CRC table for polynomial 0xBF681145.
static const uint32_t kChannelTable[256] = {
    0x00000000u, 0x119532C5u, 0x232A658Au, 0x32BF574Fu, 0x4654CB14u, 0x57C1F9D1u,
    0x657EAE9Eu, 0x74EB9C5Bu, 0x8CA99628u, 0x9D3CA4EDu, 0xAF83F3A2u, 0xBE16C167u,
    0xCAFD5D3Cu, 0xDB686FF9u, 0xE9D738B6u, 0xF8420A73u, 0x67830EDBu, 0x76163C1Eu,
    0x44A96B51u, 0x553C5994u, 0x21D7C5CFu, 0x3042F70Au, 0x02FDA045u, 0x13689280u,
    0xEB2A98F3u, 0xFABFAA36u, 0xC800FD79u, 0xD995CFBCu, 0xAD7E53E7u, 0xBCEB6122u,
    0x8E54366Du, 0x9FC104A8u, 0xCF061DB6u, 0xDE932F73u, 0xEC2C783Cu, 0xFDB94AF9u,
    0x8952D6A2u, 0x98C7E467u, 0xAA78B328u, 0xBBED81EDu, 0x43AF8B9Eu, 0x523AB95Bu,
    0x6085EE14u, 0x7110DCD1u, 0x05FB408Au, 0x146E724Fu, 0x26D12500u, 0x374417C5u,
    0xA885136Du, 0xB91021A8u, 0x8BAF76E7u, 0x9A3A4422u, 0xEED1D879u, 0xFF44EABCu,
    0xCDFBBDF3u, 0xDC6E8F36u, 0x242C8545u, 0x35B9B780u, 0x0706E0CFu, 0x1693D20Au,
    0x62784E51u, 0x73ED7C94u, 0x41522BDBu, 0x50C7191Eu, 0xE0DC19E7u, 0xF1492B22u,
    0xC3F67C6Du, 0xD2634EA8u, 0xA688D2F3u, 0xB71DE036u, 0x85A2B779u, 0x943785BCu,
    0x6C758FCFu, 0x7DE0BD0Au, 0x4F5FEA45u, 0x5ECAD880u, 0x2A2144DBu, 0x3BB4761Eu,
    0x090B2151u, 0x189E1394u, 0x875F173Cu, 0x96CA25F9u, 0xA47572B6u, 0xB5E04073u,
    0xC10BDC28u, 0xD09EEEEDu, 0xE221B9A2u, 0xF3B48B67u, 0x0BF68114u, 0x1A63B3D1u,
    0x28DCE49Eu, 0x3949D65Bu, 0x4DA24A00u, 0x5C3778C5u, 0x6E882F8Au, 0x7F1D1D4Fu,
    0x2FDA0451u, 0x3E4F3694u, 0x0CF061DBu, 0x1D65531Eu, 0x698ECF45u, 0x781BFD80u,
    0x4AA4AACFu, 0x5B31980Au, 0xA3739279u, 0xB2E6A0BCu, 0x8059F7F3u, 0x91CCC536u,
    0xE527596Du, 0xF4B26BA8u, 0xC60D3CE7u, 0xD7980E22u, 0x48590A8Au, 0x59CC384Fu,
    0x6B736F00u, 0x7AE65DC5u, 0x0E0DC19Eu, 0x1F98F35Bu, 0x2D27A414u, 0x3CB296D1u,
    0xC4F09CA2u, 0xD565AE67u, 0xE7DAF928u, 0xF64FCBEDu, 0x82A457B6u, 0x93316573u,
    0xA18E323Cu, 0xB01B00F9u, 0xBF681145u, 0xAEFD2380u, 0x9C4274CFu, 0x8DD7460Au,
    0xF93CDA51u, 0xE8A9E894u, 0xDA16BFDBu, 0xCB838D1Eu, 0x33C1876Du, 0x2254B5A8u,
    0x10EBE2E7u, 0x017ED022u, 0x75954C79u, 0x64007EBCu, 0x56BF29F3u, 0x472A1B36u,
    0xD8EB1F9Eu, 0xC97E2D5Bu, 0xFBC17A14u, 0xEA5448D1u, 0x9EBFD48Au, 0x8F2AE64Fu,
    0xBD95B100u, 0xAC0083C5u, 0x544289B6u, 0x45D7BB73u, 0x7768EC3Cu, 0x66FDDEF9u,
    0x121642A2u, 0x03837067u, 0x313C2728u, 0x20A915EDu, 0x706E0CF3u, 0x61FB3E36u,
    0x53446979u, 0x42D15BBCu, 0x363AC7E7u, 0x27AFF522u, 0x1510A26Du, 0x048590A8u,
    0xFCC79ADBu, 0xED52A81Eu, 0xDFEDFF51u, 0xCE78CD94u, 0xBA9351CFu, 0xAB06630Au,
    0x99B93445u, 0x882C0680u, 0x17ED0228u, 0x067830EDu, 0x34C767A2u, 0x25525567u,
    0x51B9C93Cu, 0x402CFBF9u, 0x7293ACB6u, 0x63069E73u, 0x9B449400u, 0x8AD1A6C5u,
    0xB86EF18Au, 0xA9FBC34Fu, 0xDD105F14u, 0xCC856DD1u, 0xFE3A3A9Eu, 0xEFAF085Bu,
    0x5FB408A2u, 0x4E213A67u, 0x7C9E6D28u, 0x6D0B5FEDu, 0x19E0C3B6u, 0x0875F173u,
    0x3ACAA63Cu, 0x2B5F94F9u, 0xD31D9E8Au, 0xC288AC4Fu, 0xF037FB00u, 0xE1A2C9C5u,
    0x9549559Eu, 0x84DC675Bu, 0xB6633014u, 0xA7F602D1u, 0x38370679u, 0x29A234BCu,
    0x1B1D63F3u, 0x0A885136u, 0x7E63CD6Du, 0x6FF6FFA8u, 0x5D49A8E7u, 0x4CDC9A22u,
    0xB49E9051u, 0xA50BA294u, 0x97B4F5DBu, 0x8621C71Eu, 0xF2CA5B45u, 0xE35F6980u,
    0xD1E03ECFu, 0xC0750C0Au, 0x90B21514u, 0x812727D1u, 0xB398709Eu, 0xA20D425Bu,
    0xD6E6DE00u, 0xC773ECC5u, 0xF5CCBB8Au, 0xE459894Fu, 0x1C1B833Cu, 0x0D8EB1F9u,
    0x3F31E6B6u, 0x2EA4D473u, 0x5A4F4828u, 0x4BDA7AEDu, 0x79652DA2u, 0x68F01F67u,
    0xF7311BCFu, 0xE6A4290Au, 0xD41B7E45u, 0xC58E4C80u, 0xB165D0DBu, 0xA0F0E21Eu,
    0x924FB551u, 0x83DA8794u, 0x7B988DE7u, 0x6A0DBF22u, 0x58B2E86Du, 0x4927DAA8u,
    0x3DCC46F3u, 0x2C597436u, 0x1EE62379u, 0x0F7311BCu,
};
inline uint32_t crcChannelTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChannelTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::net
