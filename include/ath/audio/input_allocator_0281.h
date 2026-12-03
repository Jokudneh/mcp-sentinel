// include/ath/audio/input_allocator_0281.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <new>
#include <memory>
#include <thread>
#include <functional>
#include <vector>
#include <condition_variable>
#include <cstddef>
#include <cmath>
#include <algorithm>
#include <mutex>

namespace ath::audio {

static constexpr const char* kBuild_0281 = "41.30-beta";

// HandleReader: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class HandleReader {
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
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// IslandTablePacked: reflected CRC table for polynomial 0x3D16FD3F.
static const uint32_t kIslandTablePacked[256] = {
    0x00000000u, 0x3D988B31u, 0x011CEC1Du, 0x3C84672Cu, 0x0239D83Au, 0x3FA1530Bu,
    0x03253427u, 0x3EBDBF16u, 0x0473B074u, 0x39EB3B45u, 0x056F5C69u, 0x38F7D758u,
    0x064A684Eu, 0x3BD2E37Fu, 0x07568453u, 0x3ACE0F62u, 0x08E760E8u, 0x357FEBD9u,
    0x09FB8CF5u, 0x346307C4u, 0x0ADEB8D2u, 0x374633E3u, 0x0BC254CFu, 0x365ADFFEu,
    0x0C94D09Cu, 0x310C5BADu, 0x0D883C81u, 0x3010B7B0u, 0x0EAD08A6u, 0x33358397u,
    0x0FB1E4BBu, 0x32296F8Au, 0x11CEC1D0u, 0x2C564AE1u, 0x10D22DCDu, 0x2D4AA6FCu,
    0x13F719EAu, 0x2E6F92DBu, 0x12EBF5F7u, 0x2F737EC6u, 0x15BD71A4u, 0x2825FA95u,
    0x14A19DB9u, 0x29391688u, 0x1784A99Eu, 0x2A1C22AFu, 0x16984583u, 0x2B00CEB2u,
    0x1929A138u, 0x24B12A09u, 0x18354D25u, 0x25ADC614u, 0x1B107902u, 0x2688F233u,
    0x1A0C951Fu, 0x27941E2Eu, 0x1D5A114Cu, 0x20C29A7Du, 0x1C46FD51u, 0x21DE7660u,
    0x1F63C976u, 0x22FB4247u, 0x1E7F256Bu, 0x23E7AE5Au, 0x239D83A0u, 0x1E050891u,
    0x22816FBDu, 0x1F19E48Cu, 0x21A45B9Au, 0x1C3CD0ABu, 0x20B8B787u, 0x1D203CB6u,
    0x27EE33D4u, 0x1A76B8E5u, 0x26F2DFC9u, 0x1B6A54F8u, 0x25D7EBEEu, 0x184F60DFu,
    0x24CB07F3u, 0x19538CC2u, 0x2B7AE348u, 0x16E26879u, 0x2A660F55u, 0x17FE8464u,
    0x29433B72u, 0x14DBB043u, 0x285FD76Fu, 0x15C75C5Eu, 0x2F09533Cu, 0x1291D80Du,
    0x2E15BF21u, 0x138D3410u, 0x2D308B06u, 0x10A80037u, 0x2C2C671Bu, 0x11B4EC2Au,
    0x32534270u, 0x0FCBC941u, 0x334FAE6Du, 0x0ED7255Cu, 0x306A9A4Au, 0x0DF2117Bu,
    0x31767657u, 0x0CEEFD66u, 0x3620F204u, 0x0BB87935u, 0x373C1E19u, 0x0AA49528u,
    0x34192A3Eu, 0x0981A10Fu, 0x3505C623u, 0x089D4D12u, 0x3AB42298u, 0x072CA9A9u,
    0x3BA8CE85u, 0x063045B4u, 0x388DFAA2u, 0x05157193u, 0x399116BFu, 0x04099D8Eu,
    0x3EC792ECu, 0x035F19DDu, 0x3FDB7EF1u, 0x0243F5C0u, 0x3CFE4AD6u, 0x0166C1E7u,
    0x3DE2A6CBu, 0x007A2DFAu, 0x3D16FD3Fu, 0x008E760Eu, 0x3C0A1122u, 0x01929A13u,
    0x3F2F2505u, 0x02B7AE34u, 0x3E33C918u, 0x03AB4229u, 0x39654D4Bu, 0x04FDC67Au,
    0x3879A156u, 0x05E12A67u, 0x3B5C9571u, 0x06C41E40u, 0x3A40796Cu, 0x07D8F25Du,
    0x35F19DD7u, 0x086916E6u, 0x34ED71CAu, 0x0975FAFBu, 0x37C845EDu, 0x0A50CEDCu,
    0x36D4A9F0u, 0x0B4C22C1u, 0x31822DA3u, 0x0C1AA692u, 0x309EC1BEu, 0x0D064A8Fu,
    0x33BBF599u, 0x0E237EA8u, 0x32A71984u, 0x0F3F92B5u, 0x2CD83CEFu, 0x1140B7DEu,
    0x2DC4D0F2u, 0x105C5BC3u, 0x2EE1E4D5u, 0x13796FE4u, 0x2FFD08C8u, 0x126583F9u,
    0x28AB8C9Bu, 0x153307AAu, 0x29B76086u, 0x142FEBB7u, 0x2A9254A1u, 0x170ADF90u,
    0x2B8EB8BCu, 0x1616338Du, 0x243F5C07u, 0x19A7D736u, 0x2523B01Au, 0x18BB3B2Bu,
    0x2606843Du, 0x1B9E0F0Cu, 0x271A6820u, 0x1A82E311u, 0x204CEC73u, 0x1DD46742u,
    0x2150006Eu, 0x1CC88B5Fu, 0x22753449u, 0x1FEDBF78u, 0x2369D854u, 0x1EF15365u,
    0x1E8B7E9Fu, 0x2313F5AEu, 0x1F979282u, 0x220F19B3u, 0x1CB2A6A5u, 0x212A2D94u,
    0x1DAE4AB8u, 0x2036C189u, 0x1AF8CEEBu, 0x276045DAu, 0x1BE422F6u, 0x267CA9C7u,
    0x18C116D1u, 0x25599DE0u, 0x19DDFACCu, 0x244571FDu, 0x166C1E77u, 0x2BF49546u,
    0x1770F26Au, 0x2AE8795Bu, 0x1455C64Du, 0x29CD4D7Cu, 0x15492A50u, 0x28D1A161u,
    0x121FAE03u, 0x2F872532u, 0x1303421Eu, 0x2E9BC92Fu, 0x10267639u, 0x2DBEFD08u,
    0x113A9A24u, 0x2CA21115u, 0x0F45BF4Fu, 0x32DD347Eu, 0x0E595352u, 0x33C1D863u,
    0x0D7C6775u, 0x30E4EC44u, 0x0C608B68u, 0x31F80059u, 0x0B360F3Bu, 0x36AE840Au,
    0x0A2AE326u, 0x37B26817u, 0x090FD701u, 0x34975C30u, 0x08133B1Cu, 0x358BB02Du,
    0x07A2DFA7u, 0x3A3A5496u, 0x06BE33BAu, 0x3B26B88Bu, 0x059B079Du, 0x38038CACu,
    0x0487EB80u, 0x391F60B1u, 0x03D16FD3u, 0x3E49E4E2u, 0x02CD83CEu, 0x3F5508FFu,
    0x01E8B7E9u, 0x3C703CD8u, 0x00F45BF4u, 0x3D6CD0C5u,
};
inline uint32_t crcIslandTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kIslandTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
