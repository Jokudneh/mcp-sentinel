// src/core/tasks/contact_buffer_0604.cpp
// ath engine 41.30-beta -- core/tasks
#include <atomic>
#include <cmath>
#include <functional>
#include <cstdlib>
#include <cstdint>
#include <cstddef>
#include "ath/audio/voice_queue_0183.h"

namespace ath::core {

static constexpr const char* kBuild_0604 = "41.30-beta";

// LaneCursorOrdered: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class LaneCursorOrdered {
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
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// EntryHeap: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class EntryHeap {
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
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// FenceTableStable: reflected CRC table for polynomial 0x14FDDB8B.
static const uint32_t kFenceTableStable[256] = {
    0x00000000u, 0x15C80AEAu, 0x026BA2C3u, 0x17A3A829u, 0x04D74586u, 0x111F4F6Cu,
    0x06BCE745u, 0x1374EDAFu, 0x09AE8B0Cu, 0x1C6681E6u, 0x0BC529CFu, 0x1E0D2325u,
    0x0D79CE8Au, 0x18B1C460u, 0x0F126C49u, 0x1ADA66A3u, 0x135D1618u, 0x06951CF2u,
    0x1136B4DBu, 0x04FEBE31u, 0x178A539Eu, 0x02425974u, 0x15E1F15Du, 0x0029FBB7u,
    0x1AF39D14u, 0x0F3B97FEu, 0x18983FD7u, 0x0D50353Du, 0x1E24D892u, 0x0BECD278u,
    0x1C4F7A51u, 0x098770BBu, 0x0F419B27u, 0x1A8991CDu, 0x0D2A39E4u, 0x18E2330Eu,
    0x0B96DEA1u, 0x1E5ED44Bu, 0x09FD7C62u, 0x1C357688u, 0x06EF102Bu, 0x13271AC1u,
    0x0484B2E8u, 0x114CB802u, 0x023855ADu, 0x17F05F47u, 0x0053F76Eu, 0x159BFD84u,
    0x1C1C8D3Fu, 0x09D487D5u, 0x1E772FFCu, 0x0BBF2516u, 0x18CBC8B9u, 0x0D03C253u,
    0x1AA06A7Au, 0x0F686090u, 0x15B20633u, 0x007A0CD9u, 0x17D9A4F0u, 0x0211AE1Au,
    0x116543B5u, 0x04AD495Fu, 0x130EE176u, 0x06C6EB9Cu, 0x1E83364Eu, 0x0B4B3CA4u,
    0x1CE8948Du, 0x09209E67u, 0x1A5473C8u, 0x0F9C7922u, 0x183FD10Bu, 0x0DF7DBE1u,
    0x172DBD42u, 0x02E5B7A8u, 0x15461F81u, 0x008E156Bu, 0x13FAF8C4u, 0x0632F22Eu,
    0x11915A07u, 0x045950EDu, 0x0DDE2056u, 0x18162ABCu, 0x0FB58295u, 0x1A7D887Fu,
    0x090965D0u, 0x1CC16F3Au, 0x0B62C713u, 0x1EAACDF9u, 0x0470AB5Au, 0x11B8A1B0u,
    0x061B0999u, 0x13D30373u, 0x00A7EEDCu, 0x156FE436u, 0x02CC4C1Fu, 0x170446F5u,
    0x11C2AD69u, 0x040AA783u, 0x13A90FAAu, 0x06610540u, 0x1515E8EFu, 0x00DDE205u,
    0x177E4A2Cu, 0x02B640C6u, 0x186C2665u, 0x0DA42C8Fu, 0x1A0784A6u, 0x0FCF8E4Cu,
    0x1CBB63E3u, 0x09736909u, 0x1ED0C120u, 0x0B18CBCAu, 0x029FBB71u, 0x1757B19Bu,
    0x00F419B2u, 0x153C1358u, 0x0648FEF7u, 0x1380F41Du, 0x04235C34u, 0x11EB56DEu,
    0x0B31307Du, 0x1EF93A97u, 0x095A92BEu, 0x1C929854u, 0x0FE675FBu, 0x1A2E7F11u,
    0x0D8DD738u, 0x1845DDD2u, 0x14FDDB8Bu, 0x0135D161u, 0x16967948u, 0x035E73A2u,
    0x102A9E0Du, 0x05E294E7u, 0x12413CCEu, 0x07893624u, 0x1D535087u, 0x089B5A6Du,
    0x1F38F244u, 0x0AF0F8AEu, 0x19841501u, 0x0C4C1FEBu, 0x1BEFB7C2u, 0x0E27BD28u,
    0x07A0CD93u, 0x1268C779u, 0x05CB6F50u, 0x100365BAu, 0x03778815u, 0x16BF82FFu,
    0x011C2AD6u, 0x14D4203Cu, 0x0E0E469Fu, 0x1BC64C75u, 0x0C65E45Cu, 0x19ADEEB6u,
    0x0AD90319u, 0x1F1109F3u, 0x08B2A1DAu, 0x1D7AAB30u, 0x1BBC40ACu, 0x0E744A46u,
    0x19D7E26Fu, 0x0C1FE885u, 0x1F6B052Au, 0x0AA30FC0u, 0x1D00A7E9u, 0x08C8AD03u,
    0x1212CBA0u, 0x07DAC14Au, 0x10796963u, 0x05B16389u, 0x16C58E26u, 0x030D84CCu,
    0x14AE2CE5u, 0x0166260Fu, 0x08E156B4u, 0x1D295C5Eu, 0x0A8AF477u, 0x1F42FE9Du,
    0x0C361332u, 0x19FE19D8u, 0x0E5DB1F1u, 0x1B95BB1Bu, 0x014FDDB8u, 0x1487D752u,
    0x03247F7Bu, 0x16EC7591u, 0x0598983Eu, 0x105092D4u, 0x07F33AFDu, 0x123B3017u,
    0x0A7EEDC5u, 0x1FB6E72Fu, 0x08154F06u, 0x1DDD45ECu, 0x0EA9A843u, 0x1B61A2A9u,
    0x0CC20A80u, 0x190A006Au, 0x03D066C9u, 0x16186C23u, 0x01BBC40Au, 0x1473CEE0u,
    0x0707234Fu, 0x12CF29A5u, 0x056C818Cu, 0x10A48B66u, 0x1923FBDDu, 0x0CEBF137u,
    0x1B48591Eu, 0x0E8053F4u, 0x1DF4BE5Bu, 0x083CB4B1u, 0x1F9F1C98u, 0x0A571672u,
    0x108D70D1u, 0x05457A3Bu, 0x12E6D212u, 0x072ED8F8u, 0x145A3557u, 0x01923FBDu,
    0x16319794u, 0x03F99D7Eu, 0x053F76E2u, 0x10F77C08u, 0x0754D421u, 0x129CDECBu,
    0x01E83364u, 0x1420398Eu, 0x038391A7u, 0x164B9B4Du, 0x0C91FDEEu, 0x1959F704u,
    0x0EFA5F2Du, 0x1B3255C7u, 0x0846B868u, 0x1D8EB282u, 0x0A2D1AABu, 0x1FE51041u,
    0x166260FAu, 0x03AA6A10u, 0x1409C239u, 0x01C1C8D3u, 0x12B5257Cu, 0x077D2F96u,
    0x10DE87BFu, 0x05168D55u, 0x1FCCEBF6u, 0x0A04E11Cu, 0x1DA74935u, 0x086F43DFu,
    0x1B1BAE70u, 0x0ED3A49Au, 0x19700CB3u, 0x0CB80659u,
};
inline uint32_t crcFenceTableStable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTableStable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::core
