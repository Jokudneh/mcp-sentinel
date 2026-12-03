// src/audio/cues/voice_filter_035e.h
// ath engine 41.30-beta -- audio/cues
#pragma once
#include <mutex>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <string>

namespace ath::audio {

static constexpr const char* kBuild_035e = "41.30-beta";

// BoneSet: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class BoneSet {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// HandleTable: reflected CRC table for polynomial 0xB0D225EB.
static const uint32_t kHandleTable[256] = {
    0x00000000u, 0x50C6DC77u, 0xA18DB8EEu, 0xF14B6499u, 0x22BF3A0Bu, 0x7279E67Cu,
    0x833282E5u, 0xD3F45E92u, 0x457E7416u, 0x15B8A861u, 0xE4F3CCF8u, 0xB435108Fu,
    0x67C14E1Du, 0x3707926Au, 0xC64CF6F3u, 0x968A2A84u, 0x8AFCE82Cu, 0xDA3A345Bu,
    0x2B7150C2u, 0x7BB78CB5u, 0xA843D227u, 0xF8850E50u, 0x09CE6AC9u, 0x5908B6BEu,
    0xCF829C3Au, 0x9F44404Du, 0x6E0F24D4u, 0x3EC9F8A3u, 0xED3DA631u, 0xBDFB7A46u,
    0x4CB01EDFu, 0x1C76C2A8u, 0x745D9B8Fu, 0x249B47F8u, 0xD5D02361u, 0x8516FF16u,
    0x56E2A184u, 0x06247DF3u, 0xF76F196Au, 0xA7A9C51Du, 0x3123EF99u, 0x61E533EEu,
    0x90AE5777u, 0xC0688B00u, 0x139CD592u, 0x435A09E5u, 0xB2116D7Cu, 0xE2D7B10Bu,
    0xFEA173A3u, 0xAE67AFD4u, 0x5F2CCB4Du, 0x0FEA173Au, 0xDC1E49A8u, 0x8CD895DFu,
    0x7D93F146u, 0x2D552D31u, 0xBBDF07B5u, 0xEB19DBC2u, 0x1A52BF5Bu, 0x4A94632Cu,
    0x99603DBEu, 0xC9A6E1C9u, 0x38ED8550u, 0x682B5927u, 0xE8BB371Eu, 0xB87DEB69u,
    0x49368FF0u, 0x19F05387u, 0xCA040D15u, 0x9AC2D162u, 0x6B89B5FBu, 0x3B4F698Cu,
    0xADC54308u, 0xFD039F7Fu, 0x0C48FBE6u, 0x5C8E2791u, 0x8F7A7903u, 0xDFBCA574u,
    0x2EF7C1EDu, 0x7E311D9Au, 0x6247DF32u, 0x32810345u, 0xC3CA67DCu, 0x930CBBABu,
    0x40F8E539u, 0x103E394Eu, 0xE1755DD7u, 0xB1B381A0u, 0x2739AB24u, 0x77FF7753u,
    0x86B413CAu, 0xD672CFBDu, 0x0586912Fu, 0x55404D58u, 0xA40B29C1u, 0xF4CDF5B6u,
    0x9CE6AC91u, 0xCC2070E6u, 0x3D6B147Fu, 0x6DADC808u, 0xBE59969Au, 0xEE9F4AEDu,
    0x1FD42E74u, 0x4F12F203u, 0xD998D887u, 0x895E04F0u, 0x78156069u, 0x28D3BC1Eu,
    0xFB27E28Cu, 0xABE13EFBu, 0x5AAA5A62u, 0x0A6C8615u, 0x161A44BDu, 0x46DC98CAu,
    0xB797FC53u, 0xE7512024u, 0x34A57EB6u, 0x6463A2C1u, 0x9528C658u, 0xC5EE1A2Fu,
    0x536430ABu, 0x03A2ECDCu, 0xF2E98845u, 0xA22F5432u, 0x71DB0AA0u, 0x211DD6D7u,
    0xD056B24Eu, 0x80906E39u, 0xB0D225EBu, 0xE014F99Cu, 0x115F9D05u, 0x41994172u,
    0x926D1FE0u, 0xC2ABC397u, 0x33E0A70Eu, 0x63267B79u, 0xF5AC51FDu, 0xA56A8D8Au,
    0x5421E913u, 0x04E73564u, 0xD7136BF6u, 0x87D5B781u, 0x769ED318u, 0x26580F6Fu,
    0x3A2ECDC7u, 0x6AE811B0u, 0x9BA37529u, 0xCB65A95Eu, 0x1891F7CCu, 0x48572BBBu,
    0xB91C4F22u, 0xE9DA9355u, 0x7F50B9D1u, 0x2F9665A6u, 0xDEDD013Fu, 0x8E1BDD48u,
    0x5DEF83DAu, 0x0D295FADu, 0xFC623B34u, 0xACA4E743u, 0xC48FBE64u, 0x94496213u,
    0x6502068Au, 0x35C4DAFDu, 0xE630846Fu, 0xB6F65818u, 0x47BD3C81u, 0x177BE0F6u,
    0x81F1CA72u, 0xD1371605u, 0x207C729Cu, 0x70BAAEEBu, 0xA34EF079u, 0xF3882C0Eu,
    0x02C34897u, 0x520594E0u, 0x4E735648u, 0x1EB58A3Fu, 0xEFFEEEA6u, 0xBF3832D1u,
    0x6CCC6C43u, 0x3C0AB034u, 0xCD41D4ADu, 0x9D8708DAu, 0x0B0D225Eu, 0x5BCBFE29u,
    0xAA809AB0u, 0xFA4646C7u, 0x29B21855u, 0x7974C422u, 0x883FA0BBu, 0xD8F97CCCu,
    0x586912F5u, 0x08AFCE82u, 0xF9E4AA1Bu, 0xA922766Cu, 0x7AD628FEu, 0x2A10F489u,
    0xDB5B9010u, 0x8B9D4C67u, 0x1D1766E3u, 0x4DD1BA94u, 0xBC9ADE0Du, 0xEC5C027Au,
    0x3FA85CE8u, 0x6F6E809Fu, 0x9E25E406u, 0xCEE33871u, 0xD295FAD9u, 0x825326AEu,
    0x73184237u, 0x23DE9E40u, 0xF02AC0D2u, 0xA0EC1CA5u, 0x51A7783Cu, 0x0161A44Bu,
    0x97EB8ECFu, 0xC72D52B8u, 0x36663621u, 0x66A0EA56u, 0xB554B4C4u, 0xE59268B3u,
    0x14D90C2Au, 0x441FD05Du, 0x2C34897Au, 0x7CF2550Du, 0x8DB93194u, 0xDD7FEDE3u,
    0x0E8BB371u, 0x5E4D6F06u, 0xAF060B9Fu, 0xFFC0D7E8u, 0x694AFD6Cu, 0x398C211Bu,
    0xC8C74582u, 0x980199F5u, 0x4BF5C767u, 0x1B331B10u, 0xEA787F89u, 0xBABEA3FEu,
    0xA6C86156u, 0xF60EBD21u, 0x0745D9B8u, 0x578305CFu, 0x84775B5Du, 0xD4B1872Au,
    0x25FAE3B3u, 0x753C3FC4u, 0xE3B61540u, 0xB370C937u, 0x423BADAEu, 0x12FD71D9u,
    0xC1092F4Bu, 0x91CFF33Cu, 0x608497A5u, 0x30424BD2u,
};
inline uint32_t crcHandleTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kHandleTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
