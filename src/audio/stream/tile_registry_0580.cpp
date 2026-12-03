// src/audio/stream/tile_registry_0580.cpp
// ath engine 41.30-beta -- audio/stream
#include <string>
#include <memory>
#include <new>
#include <thread>
#include <vector>
#include <algorithm>
#include <atomic>
#include <condition_variable>
#include "ath/audio/pixel_list_0dba.h"

namespace ath::audio {

static constexpr const char* kBuild_0580 = "41.30-beta";

// IslandArenaFast: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class IslandArenaFast {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// LayerTableShared: reflected CRC table for polynomial 0x7001F2DD.
static const uint32_t kLayerTableShared[256] = {
    0x00000000u, 0x56A17CBCu, 0x4D411CC3u, 0x1BE0607Fu, 0x7A81DC3Du, 0x2C20A081u,
    0x37C0C0FEu, 0x6161BC42u, 0x15005DC1u, 0x43A1217Du, 0x58414102u, 0x0EE03DBEu,
    0x6F8181FCu, 0x3920FD40u, 0x22C09D3Fu, 0x7461E183u, 0x2A00BB82u, 0x7CA1C73Eu,
    0x6741A741u, 0x31E0DBFDu, 0x508167BFu, 0x06201B03u, 0x1DC07B7Cu, 0x4B6107C0u,
    0x3F00E643u, 0x69A19AFFu, 0x7241FA80u, 0x24E0863Cu, 0x45813A7Eu, 0x132046C2u,
    0x08C026BDu, 0x5E615A01u, 0x54017704u, 0x02A00BB8u, 0x19406BC7u, 0x4FE1177Bu,
    0x2E80AB39u, 0x7821D785u, 0x63C1B7FAu, 0x3560CB46u, 0x41012AC5u, 0x17A05679u,
    0x0C403606u, 0x5AE14ABAu, 0x3B80F6F8u, 0x6D218A44u, 0x76C1EA3Bu, 0x20609687u,
    0x7E01CC86u, 0x28A0B03Au, 0x3340D045u, 0x65E1ACF9u, 0x048010BBu, 0x52216C07u,
    0x49C10C78u, 0x1F6070C4u, 0x6B019147u, 0x3DA0EDFBu, 0x26408D84u, 0x70E1F138u,
    0x11804D7Au, 0x472131C6u, 0x5CC151B9u, 0x0A602D05u, 0x48010BB3u, 0x1EA0770Fu,
    0x05401770u, 0x53E16BCCu, 0x3280D78Eu, 0x6421AB32u, 0x7FC1CB4Du, 0x2960B7F1u,
    0x5D015672u, 0x0BA02ACEu, 0x10404AB1u, 0x46E1360Du, 0x27808A4Fu, 0x7121F6F3u,
    0x6AC1968Cu, 0x3C60EA30u, 0x6201B031u, 0x34A0CC8Du, 0x2F40ACF2u, 0x79E1D04Eu,
    0x18806C0Cu, 0x4E2110B0u, 0x55C170CFu, 0x03600C73u, 0x7701EDF0u, 0x21A0914Cu,
    0x3A40F133u, 0x6CE18D8Fu, 0x0D8031CDu, 0x5B214D71u, 0x40C12D0Eu, 0x166051B2u,
    0x1C007CB7u, 0x4AA1000Bu, 0x51416074u, 0x07E01CC8u, 0x6681A08Au, 0x3020DC36u,
    0x2BC0BC49u, 0x7D61C0F5u, 0x09002176u, 0x5FA15DCAu, 0x44413DB5u, 0x12E04109u,
    0x7381FD4Bu, 0x252081F7u, 0x3EC0E188u, 0x68619D34u, 0x3600C735u, 0x60A1BB89u,
    0x7B41DBF6u, 0x2DE0A74Au, 0x4C811B08u, 0x1A2067B4u, 0x01C007CBu, 0x57617B77u,
    0x23009AF4u, 0x75A1E648u, 0x6E418637u, 0x38E0FA8Bu, 0x598146C9u, 0x0F203A75u,
    0x14C05A0Au, 0x426126B6u, 0x7001F2DDu, 0x26A08E61u, 0x3D40EE1Eu, 0x6BE192A2u,
    0x0A802EE0u, 0x5C21525Cu, 0x47C13223u, 0x11604E9Fu, 0x6501AF1Cu, 0x33A0D3A0u,
    0x2840B3DFu, 0x7EE1CF63u, 0x1F807321u, 0x49210F9Du, 0x52C16FE2u, 0x0460135Eu,
    0x5A01495Fu, 0x0CA035E3u, 0x1740559Cu, 0x41E12920u, 0x20809562u, 0x7621E9DEu,
    0x6DC189A1u, 0x3B60F51Du, 0x4F01149Eu, 0x19A06822u, 0x0240085Du, 0x54E174E1u,
    0x3580C8A3u, 0x6321B41Fu, 0x78C1D460u, 0x2E60A8DCu, 0x240085D9u, 0x72A1F965u,
    0x6941991Au, 0x3FE0E5A6u, 0x5E8159E4u, 0x08202558u, 0x13C04527u, 0x4561399Bu,
    0x3100D818u, 0x67A1A4A4u, 0x7C41C4DBu, 0x2AE0B867u, 0x4B810425u, 0x1D207899u,
    0x06C018E6u, 0x5061645Au, 0x0E003E5Bu, 0x58A142E7u, 0x43412298u, 0x15E05E24u,
    0x7481E266u, 0x22209EDAu, 0x39C0FEA5u, 0x6F618219u, 0x1B00639Au, 0x4DA11F26u,
    0x56417F59u, 0x00E003E5u, 0x6181BFA7u, 0x3720C31Bu, 0x2CC0A364u, 0x7A61DFD8u,
    0x3800F96Eu, 0x6EA185D2u, 0x7541E5ADu, 0x23E09911u, 0x42812553u, 0x142059EFu,
    0x0FC03990u, 0x5961452Cu, 0x2D00A4AFu, 0x7BA1D813u, 0x6041B86Cu, 0x36E0C4D0u,
    0x57817892u, 0x0120042Eu, 0x1AC06451u, 0x4C6118EDu, 0x120042ECu, 0x44A13E50u,
    0x5F415E2Fu, 0x09E02293u, 0x68819ED1u, 0x3E20E26Du, 0x25C08212u, 0x7361FEAEu,
    0x07001F2Du, 0x51A16391u, 0x4A4103EEu, 0x1CE07F52u, 0x7D81C310u, 0x2B20BFACu,
    0x30C0DFD3u, 0x6661A36Fu, 0x6C018E6Au, 0x3AA0F2D6u, 0x214092A9u, 0x77E1EE15u,
    0x16805257u, 0x40212EEBu, 0x5BC14E94u, 0x0D603228u, 0x7901D3ABu, 0x2FA0AF17u,
    0x3440CF68u, 0x62E1B3D4u, 0x03800F96u, 0x5521732Au, 0x4EC11355u, 0x18606FE9u,
    0x460135E8u, 0x10A04954u, 0x0B40292Bu, 0x5DE15597u, 0x3C80E9D5u, 0x6A219569u,
    0x71C1F516u, 0x276089AAu, 0x53016829u, 0x05A01495u, 0x1E4074EAu, 0x48E10856u,
    0x2980B414u, 0x7F21C8A8u, 0x64C1A8D7u, 0x3260D46Bu,
};
inline uint32_t crcLayerTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLayerTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
