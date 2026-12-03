// src/audio/stream/bucket_filter_05a0.cpp
// ath engine 41.30-beta -- audio/stream
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <algorithm>
#include "ath/ui/tile_sampler_0ea8.h"

namespace ath::audio {

static constexpr const char* kBuild_05a0 = "41.30-beta";

// NodeTable: reflected CRC table for polynomial 0x3194EF9B.
static const uint32_t kNodeTable[256] = {
    0x00000000u, 0x0FD90F7Eu, 0x1FB21EFCu, 0x106B1182u, 0x3F643DF8u, 0x30BD3286u,
    0x20D62304u, 0x2F0F2C7Au, 0x1DE1A4C7u, 0x1238ABB9u, 0x0253BA3Bu, 0x0D8AB545u,
    0x2285993Fu, 0x2D5C9641u, 0x3D3787C3u, 0x32EE88BDu, 0x3BC3498Eu, 0x341A46F0u,
    0x24715772u, 0x2BA8580Cu, 0x04A77476u, 0x0B7E7B08u, 0x1B156A8Au, 0x14CC65F4u,
    0x2622ED49u, 0x29FBE237u, 0x3990F3B5u, 0x3649FCCBu, 0x1946D0B1u, 0x169FDFCFu,
    0x06F4CE4Du, 0x092DC133u, 0x14AF4C2Bu, 0x1B764355u, 0x0B1D52D7u, 0x04C45DA9u,
    0x2BCB71D3u, 0x24127EADu, 0x34796F2Fu, 0x3BA06051u, 0x094EE8ECu, 0x0697E792u,
    0x16FCF610u, 0x1925F96Eu, 0x362AD514u, 0x39F3DA6Au, 0x2998CBE8u, 0x2641C496u,
    0x2F6C05A5u, 0x20B50ADBu, 0x30DE1B59u, 0x3F071427u, 0x1008385Du, 0x1FD13723u,
    0x0FBA26A1u, 0x006329DFu, 0x328DA162u, 0x3D54AE1Cu, 0x2D3FBF9Eu, 0x22E6B0E0u,
    0x0DE99C9Au, 0x023093E4u, 0x125B8266u, 0x1D828D18u, 0x295E9856u, 0x26879728u,
    0x36EC86AAu, 0x393589D4u, 0x163AA5AEu, 0x19E3AAD0u, 0x0988BB52u, 0x0651B42Cu,
    0x34BF3C91u, 0x3B6633EFu, 0x2B0D226Du, 0x24D42D13u, 0x0BDB0169u, 0x04020E17u,
    0x14691F95u, 0x1BB010EBu, 0x129DD1D8u, 0x1D44DEA6u, 0x0D2FCF24u, 0x02F6C05Au,
    0x2DF9EC20u, 0x2220E35Eu, 0x324BF2DCu, 0x3D92FDA2u, 0x0F7C751Fu, 0x00A57A61u,
    0x10CE6BE3u, 0x1F17649Du, 0x301848E7u, 0x3FC14799u, 0x2FAA561Bu, 0x20735965u,
    0x3DF1D47Du, 0x3228DB03u, 0x2243CA81u, 0x2D9AC5FFu, 0x0295E985u, 0x0D4CE6FBu,
    0x1D27F779u, 0x12FEF807u, 0x201070BAu, 0x2FC97FC4u, 0x3FA26E46u, 0x307B6138u,
    0x1F744D42u, 0x10AD423Cu, 0x00C653BEu, 0x0F1F5CC0u, 0x06329DF3u, 0x09EB928Du,
    0x1980830Fu, 0x16598C71u, 0x3956A00Bu, 0x368FAF75u, 0x26E4BEF7u, 0x293DB189u,
    0x1BD33934u, 0x140A364Au, 0x046127C8u, 0x0BB828B6u, 0x24B704CCu, 0x2B6E0BB2u,
    0x3B051A30u, 0x34DC154Eu, 0x3194EF9Bu, 0x3E4DE0E5u, 0x2E26F167u, 0x21FFFE19u,
    0x0EF0D263u, 0x0129DD1Du, 0x1142CC9Fu, 0x1E9BC3E1u, 0x2C754B5Cu, 0x23AC4422u,
    0x33C755A0u, 0x3C1E5ADEu, 0x131176A4u, 0x1CC879DAu, 0x0CA36858u, 0x037A6726u,
    0x0A57A615u, 0x058EA96Bu, 0x15E5B8E9u, 0x1A3CB797u, 0x35339BEDu, 0x3AEA9493u,
    0x2A818511u, 0x25588A6Fu, 0x17B602D2u, 0x186F0DACu, 0x08041C2Eu, 0x07DD1350u,
    0x28D23F2Au, 0x270B3054u, 0x376021D6u, 0x38B92EA8u, 0x253BA3B0u, 0x2AE2ACCEu,
    0x3A89BD4Cu, 0x3550B232u, 0x1A5F9E48u, 0x15869136u, 0x05ED80B4u, 0x0A348FCAu,
    0x38DA0777u, 0x37030809u, 0x2768198Bu, 0x28B116F5u, 0x07BE3A8Fu, 0x086735F1u,
    0x180C2473u, 0x17D52B0Du, 0x1EF8EA3Eu, 0x1121E540u, 0x014AF4C2u, 0x0E93FBBCu,
    0x219CD7C6u, 0x2E45D8B8u, 0x3E2EC93Au, 0x31F7C644u, 0x03194EF9u, 0x0CC04187u,
    0x1CAB5005u, 0x13725F7Bu, 0x3C7D7301u, 0x33A47C7Fu, 0x23CF6DFDu, 0x2C166283u,
    0x18CA77CDu, 0x171378B3u, 0x07786931u, 0x08A1664Fu, 0x27AE4A35u, 0x2877454Bu,
    0x381C54C9u, 0x37C55BB7u, 0x052BD30Au, 0x0AF2DC74u, 0x1A99CDF6u, 0x1540C288u,
    0x3A4FEEF2u, 0x3596E18Cu, 0x25FDF00Eu, 0x2A24FF70u, 0x23093E43u, 0x2CD0313Du,
    0x3CBB20BFu, 0x33622FC1u, 0x1C6D03BBu, 0x13B40CC5u, 0x03DF1D47u, 0x0C061239u,
    0x3EE89A84u, 0x313195FAu, 0x215A8478u, 0x2E838B06u, 0x018CA77Cu, 0x0E55A802u,
    0x1E3EB980u, 0x11E7B6FEu, 0x0C653BE6u, 0x03BC3498u, 0x13D7251Au, 0x1C0E2A64u,
    0x3301061Eu, 0x3CD80960u, 0x2CB318E2u, 0x236A179Cu, 0x11849F21u, 0x1E5D905Fu,
    0x0E3681DDu, 0x01EF8EA3u, 0x2EE0A2D9u, 0x2139ADA7u, 0x3152BC25u, 0x3E8BB35Bu,
    0x37A67268u, 0x387F7D16u, 0x28146C94u, 0x27CD63EAu, 0x08C24F90u, 0x071B40EEu,
    0x1770516Cu, 0x18A95E12u, 0x2A47D6AFu, 0x259ED9D1u, 0x35F5C853u, 0x3A2CC72Du,
    0x1523EB57u, 0x1AFAE429u, 0x0A91F5ABu, 0x0548FAD5u,
};
inline uint32_t crcNodeTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kNodeTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// EntryStreamPacked: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class EntryStreamPacked {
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
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ProbeGrid: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class ProbeGrid {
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
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// AnchorTableLocal: reflected CRC table for polynomial 0xC55EADE7.
static const uint32_t kAnchorTableLocal[256] = {
    0x00000000u, 0x8C92423Du, 0x9399DFB5u, 0x1F0B9D88u, 0xAD8EE4A5u, 0x211CA698u,
    0x3E173B10u, 0xB285792Du, 0xD1A09285u, 0x5D32D0B8u, 0x42394D30u, 0xCEAB0F0Du,
    0x7C2E7620u, 0xF0BC341Du, 0xEFB7A995u, 0x6325EBA8u, 0x29FC7EC5u, 0xA56E3CF8u,
    0xBA65A170u, 0x36F7E34Du, 0x84729A60u, 0x08E0D85Du, 0x17EB45D5u, 0x9B7907E8u,
    0xF85CEC40u, 0x74CEAE7Du, 0x6BC533F5u, 0xE75771C8u, 0x55D208E5u, 0xD9404AD8u,
    0xC64BD750u, 0x4AD9956Du, 0x53F8FD8Au, 0xDF6ABFB7u, 0xC061223Fu, 0x4CF36002u,
    0xFE76192Fu, 0x72E45B12u, 0x6DEFC69Au, 0xE17D84A7u, 0x82586F0Fu, 0x0ECA2D32u,
    0x11C1B0BAu, 0x9D53F287u, 0x2FD68BAAu, 0xA344C997u, 0xBC4F541Fu, 0x30DD1622u,
    0x7A04834Fu, 0xF696C172u, 0xE99D5CFAu, 0x650F1EC7u, 0xD78A67EAu, 0x5B1825D7u,
    0x4413B85Fu, 0xC881FA62u, 0xABA411CAu, 0x273653F7u, 0x383DCE7Fu, 0xB4AF8C42u,
    0x062AF56Fu, 0x8AB8B752u, 0x95B32ADAu, 0x192168E7u, 0xA7F1FB14u, 0x2B63B929u,
    0x346824A1u, 0xB8FA669Cu, 0x0A7F1FB1u, 0x86ED5D8Cu, 0x99E6C004u, 0x15748239u,
    0x76516991u, 0xFAC32BACu, 0xE5C8B624u, 0x695AF419u, 0xDBDF8D34u, 0x574DCF09u,
    0x48465281u, 0xC4D410BCu, 0x8E0D85D1u, 0x029FC7ECu, 0x1D945A64u, 0x91061859u,
    0x23836174u, 0xAF112349u, 0xB01ABEC1u, 0x3C88FCFCu, 0x5FAD1754u, 0xD33F5569u,
    0xCC34C8E1u, 0x40A68ADCu, 0xF223F3F1u, 0x7EB1B1CCu, 0x61BA2C44u, 0xED286E79u,
    0xF409069Eu, 0x789B44A3u, 0x6790D92Bu, 0xEB029B16u, 0x5987E23Bu, 0xD515A006u,
    0xCA1E3D8Eu, 0x468C7FB3u, 0x25A9941Bu, 0xA93BD626u, 0xB6304BAEu, 0x3AA20993u,
    0x882770BEu, 0x04B53283u, 0x1BBEAF0Bu, 0x972CED36u, 0xDDF5785Bu, 0x51673A66u,
    0x4E6CA7EEu, 0xC2FEE5D3u, 0x707B9CFEu, 0xFCE9DEC3u, 0xE3E2434Bu, 0x6F700176u,
    0x0C55EADEu, 0x80C7A8E3u, 0x9FCC356Bu, 0x135E7756u, 0xA1DB0E7Bu, 0x2D494C46u,
    0x3242D1CEu, 0xBED093F3u, 0xC55EADE7u, 0x49CCEFDAu, 0x56C77252u, 0xDA55306Fu,
    0x68D04942u, 0xE4420B7Fu, 0xFB4996F7u, 0x77DBD4CAu, 0x14FE3F62u, 0x986C7D5Fu,
    0x8767E0D7u, 0x0BF5A2EAu, 0xB970DBC7u, 0x35E299FAu, 0x2AE90472u, 0xA67B464Fu,
    0xECA2D322u, 0x6030911Fu, 0x7F3B0C97u, 0xF3A94EAAu, 0x412C3787u, 0xCDBE75BAu,
    0xD2B5E832u, 0x5E27AA0Fu, 0x3D0241A7u, 0xB190039Au, 0xAE9B9E12u, 0x2209DC2Fu,
    0x908CA502u, 0x1C1EE73Fu, 0x03157AB7u, 0x8F87388Au, 0x96A6506Du, 0x1A341250u,
    0x053F8FD8u, 0x89ADCDE5u, 0x3B28B4C8u, 0xB7BAF6F5u, 0xA8B16B7Du, 0x24232940u,
    0x4706C2E8u, 0xCB9480D5u, 0xD49F1D5Du, 0x580D5F60u, 0xEA88264Du, 0x661A6470u,
    0x7911F9F8u, 0xF583BBC5u, 0xBF5A2EA8u, 0x33C86C95u, 0x2CC3F11Du, 0xA051B320u,
    0x12D4CA0Du, 0x9E468830u, 0x814D15B8u, 0x0DDF5785u, 0x6EFABC2Du, 0xE268FE10u,
    0xFD636398u, 0x71F121A5u, 0xC3745888u, 0x4FE61AB5u, 0x50ED873Du, 0xDC7FC500u,
    0x62AF56F3u, 0xEE3D14CEu, 0xF1368946u, 0x7DA4CB7Bu, 0xCF21B256u, 0x43B3F06Bu,
    0x5CB86DE3u, 0xD02A2FDEu, 0xB30FC476u, 0x3F9D864Bu, 0x20961BC3u, 0xAC0459FEu,
    0x1E8120D3u, 0x921362EEu, 0x8D18FF66u, 0x018ABD5Bu, 0x4B532836u, 0xC7C16A0Bu,
    0xD8CAF783u, 0x5458B5BEu, 0xE6DDCC93u, 0x6A4F8EAEu, 0x75441326u, 0xF9D6511Bu,
    0x9AF3BAB3u, 0x1661F88Eu, 0x096A6506u, 0x85F8273Bu, 0x377D5E16u, 0xBBEF1C2Bu,
    0xA4E481A3u, 0x2876C39Eu, 0x3157AB79u, 0xBDC5E944u, 0xA2CE74CCu, 0x2E5C36F1u,
    0x9CD94FDCu, 0x104B0DE1u, 0x0F409069u, 0x83D2D254u, 0xE0F739FCu, 0x6C657BC1u,
    0x736EE649u, 0xFFFCA474u, 0x4D79DD59u, 0xC1EB9F64u, 0xDEE002ECu, 0x527240D1u,
    0x18ABD5BCu, 0x94399781u, 0x8B320A09u, 0x07A04834u, 0xB5253119u, 0x39B77324u,
    0x26BCEEACu, 0xAA2EAC91u, 0xC90B4739u, 0x45990504u, 0x5A92988Cu, 0xD600DAB1u,
    0x6485A39Cu, 0xE817E1A1u, 0xF71C7C29u, 0x7B8E3E14u,
};
inline uint32_t crcAnchorTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kAnchorTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
