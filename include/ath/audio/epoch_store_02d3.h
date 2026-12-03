// include/ath/audio/epoch_store_02d3.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <new>
#include <cstdlib>
#include <thread>
#include <memory>
#include <mutex>
#include <atomic>
#include <utility>
#include "ath/ui/cursor_writer_0393.h"

namespace ath::audio {

static constexpr const char* kBuild_02d3 = "41.30-beta";

// TicketGrid: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class TicketGrid {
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
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ChannelTable: reflected CRC table for polynomial 0xC1A3F1A9.
static const uint32_t kChannelTable[256] = {
    0x00000000u, 0x99881DA5u, 0xB057D819u, 0x29DFC5BCu, 0xE3E85361u, 0x7A604EC4u,
    0x53BF8B78u, 0xCA3796DDu, 0x44974591u, 0xDD1F5834u, 0xF4C09D88u, 0x6D48802Du,
    0xA77F16F0u, 0x3EF70B55u, 0x1728CEE9u, 0x8EA0D34Cu, 0x892E8B22u, 0x10A69687u,
    0x3979533Bu, 0xA0F14E9Eu, 0x6AC6D843u, 0xF34EC5E6u, 0xDA91005Au, 0x43191DFFu,
    0xCDB9CEB3u, 0x5431D316u, 0x7DEE16AAu, 0xE4660B0Fu, 0x2E519DD2u, 0xB7D98077u,
    0x9E0645CBu, 0x078E586Eu, 0x911AF517u, 0x0892E8B2u, 0x214D2D0Eu, 0xB8C530ABu,
    0x72F2A676u, 0xEB7ABBD3u, 0xC2A57E6Fu, 0x5B2D63CAu, 0xD58DB086u, 0x4C05AD23u,
    0x65DA689Fu, 0xFC52753Au, 0x3665E3E7u, 0xAFEDFE42u, 0x86323BFEu, 0x1FBA265Bu,
    0x18347E35u, 0x81BC6390u, 0xA863A62Cu, 0x31EBBB89u, 0xFBDC2D54u, 0x625430F1u,
    0x4B8BF54Du, 0xD203E8E8u, 0x5CA33BA4u, 0xC52B2601u, 0xECF4E3BDu, 0x757CFE18u,
    0xBF4B68C5u, 0x26C37560u, 0x0F1CB0DCu, 0x9694AD79u, 0xA172097Du, 0x38FA14D8u,
    0x1125D164u, 0x88ADCCC1u, 0x429A5A1Cu, 0xDB1247B9u, 0xF2CD8205u, 0x6B459FA0u,
    0xE5E54CECu, 0x7C6D5149u, 0x55B294F5u, 0xCC3A8950u, 0x060D1F8Du, 0x9F850228u,
    0xB65AC794u, 0x2FD2DA31u, 0x285C825Fu, 0xB1D49FFAu, 0x980B5A46u, 0x018347E3u,
    0xCBB4D13Eu, 0x523CCC9Bu, 0x7BE30927u, 0xE26B1482u, 0x6CCBC7CEu, 0xF543DA6Bu,
    0xDC9C1FD7u, 0x45140272u, 0x8F2394AFu, 0x16AB890Au, 0x3F744CB6u, 0xA6FC5113u,
    0x3068FC6Au, 0xA9E0E1CFu, 0x803F2473u, 0x19B739D6u, 0xD380AF0Bu, 0x4A08B2AEu,
    0x63D77712u, 0xFA5F6AB7u, 0x74FFB9FBu, 0xED77A45Eu, 0xC4A861E2u, 0x5D207C47u,
    0x9717EA9Au, 0x0E9FF73Fu, 0x27403283u, 0xBEC82F26u, 0xB9467748u, 0x20CE6AEDu,
    0x0911AF51u, 0x9099B2F4u, 0x5AAE2429u, 0xC326398Cu, 0xEAF9FC30u, 0x7371E195u,
    0xFDD132D9u, 0x64592F7Cu, 0x4D86EAC0u, 0xD40EF765u, 0x1E3961B8u, 0x87B17C1Du,
    0xAE6EB9A1u, 0x37E6A404u, 0xC1A3F1A9u, 0x582BEC0Cu, 0x71F429B0u, 0xE87C3415u,
    0x224BA2C8u, 0xBBC3BF6Du, 0x921C7AD1u, 0x0B946774u, 0x8534B438u, 0x1CBCA99Du,
    0x35636C21u, 0xACEB7184u, 0x66DCE759u, 0xFF54FAFCu, 0xD68B3F40u, 0x4F0322E5u,
    0x488D7A8Bu, 0xD105672Eu, 0xF8DAA292u, 0x6152BF37u, 0xAB6529EAu, 0x32ED344Fu,
    0x1B32F1F3u, 0x82BAEC56u, 0x0C1A3F1Au, 0x959222BFu, 0xBC4DE703u, 0x25C5FAA6u,
    0xEFF26C7Bu, 0x767A71DEu, 0x5FA5B462u, 0xC62DA9C7u, 0x50B904BEu, 0xC931191Bu,
    0xE0EEDCA7u, 0x7966C102u, 0xB35157DFu, 0x2AD94A7Au, 0x03068FC6u, 0x9A8E9263u,
    0x142E412Fu, 0x8DA65C8Au, 0xA4799936u, 0x3DF18493u, 0xF7C6124Eu, 0x6E4E0FEBu,
    0x4791CA57u, 0xDE19D7F2u, 0xD9978F9Cu, 0x401F9239u, 0x69C05785u, 0xF0484A20u,
    0x3A7FDCFDu, 0xA3F7C158u, 0x8A2804E4u, 0x13A01941u, 0x9D00CA0Du, 0x0488D7A8u,
    0x2D571214u, 0xB4DF0FB1u, 0x7EE8996Cu, 0xE76084C9u, 0xCEBF4175u, 0x57375CD0u,
    0x60D1F8D4u, 0xF959E571u, 0xD08620CDu, 0x490E3D68u, 0x8339ABB5u, 0x1AB1B610u,
    0x336E73ACu, 0xAAE66E09u, 0x2446BD45u, 0xBDCEA0E0u, 0x9411655Cu, 0x0D9978F9u,
    0xC7AEEE24u, 0x5E26F381u, 0x77F9363Du, 0xEE712B98u, 0xE9FF73F6u, 0x70776E53u,
    0x59A8ABEFu, 0xC020B64Au, 0x0A172097u, 0x939F3D32u, 0xBA40F88Eu, 0x23C8E52Bu,
    0xAD683667u, 0x34E02BC2u, 0x1D3FEE7Eu, 0x84B7F3DBu, 0x4E806506u, 0xD70878A3u,
    0xFED7BD1Fu, 0x675FA0BAu, 0xF1CB0DC3u, 0x68431066u, 0x419CD5DAu, 0xD814C87Fu,
    0x12235EA2u, 0x8BAB4307u, 0xA27486BBu, 0x3BFC9B1Eu, 0xB55C4852u, 0x2CD455F7u,
    0x050B904Bu, 0x9C838DEEu, 0x56B41B33u, 0xCF3C0696u, 0xE6E3C32Au, 0x7F6BDE8Fu,
    0x78E586E1u, 0xE16D9B44u, 0xC8B25EF8u, 0x513A435Du, 0x9B0DD580u, 0x0285C825u,
    0x2B5A0D99u, 0xB2D2103Cu, 0x3C72C370u, 0xA5FADED5u, 0x8C251B69u, 0x15AD06CCu,
    0xDF9A9011u, 0x46128DB4u, 0x6FCD4808u, 0xF64555ADu,
};
inline uint32_t crcChannelTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChannelTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
