// src/audio/cues/bone_tree_01a4.inl
// ath engine 41.30-beta -- audio/cues
#include <atomic>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <new>
#include <cstddef>
#include <condition_variable>
#include "ath/render/pixel_pool_02fc.h"

namespace ath::audio {

static constexpr const char* kBuild_01a4 = "41.30-beta";

// EpochTable: reflected CRC table for polynomial 0x5347408F.
static const uint32_t kEpochTable[256] = {
    0x00000000u, 0x3C99E3E7u, 0x7933C7CEu, 0x45AA2429u, 0x54E90E83u, 0x6870ED64u,
    0x2DDAC94Du, 0x11432AAAu, 0x0F5C9C19u, 0x33C57FFEu, 0x766F5BD7u, 0x4AF6B830u,
    0x5BB5929Au, 0x672C717Du, 0x22865554u, 0x1E1FB6B3u, 0x1EB93832u, 0x2220DBD5u,
    0x678AFFFCu, 0x5B131C1Bu, 0x4A5036B1u, 0x76C9D556u, 0x3363F17Fu, 0x0FFA1298u,
    0x11E5A42Bu, 0x2D7C47CCu, 0x68D663E5u, 0x544F8002u, 0x450CAAA8u, 0x7995494Fu,
    0x3C3F6D66u, 0x00A68E81u, 0x3D727064u, 0x01EB9383u, 0x4441B7AAu, 0x78D8544Du,
    0x699B7EE7u, 0x55029D00u, 0x10A8B929u, 0x2C315ACEu, 0x322EEC7Du, 0x0EB70F9Au,
    0x4B1D2BB3u, 0x7784C854u, 0x66C7E2FEu, 0x5A5E0119u, 0x1FF42530u, 0x236DC6D7u,
    0x23CB4856u, 0x1F52ABB1u, 0x5AF88F98u, 0x66616C7Fu, 0x772246D5u, 0x4BBBA532u,
    0x0E11811Bu, 0x328862FCu, 0x2C97D44Fu, 0x100E37A8u, 0x55A41381u, 0x693DF066u,
    0x787EDACCu, 0x44E7392Bu, 0x014D1D02u, 0x3DD4FEE5u, 0x7AE4E0C8u, 0x467D032Fu,
    0x03D72706u, 0x3F4EC4E1u, 0x2E0DEE4Bu, 0x12940DACu, 0x573E2985u, 0x6BA7CA62u,
    0x75B87CD1u, 0x49219F36u, 0x0C8BBB1Fu, 0x301258F8u, 0x21517252u, 0x1DC891B5u,
    0x5862B59Cu, 0x64FB567Bu, 0x645DD8FAu, 0x58C43B1Du, 0x1D6E1F34u, 0x21F7FCD3u,
    0x30B4D679u, 0x0C2D359Eu, 0x498711B7u, 0x751EF250u, 0x6B0144E3u, 0x5798A704u,
    0x1232832Du, 0x2EAB60CAu, 0x3FE84A60u, 0x0371A987u, 0x46DB8DAEu, 0x7A426E49u,
    0x479690ACu, 0x7B0F734Bu, 0x3EA55762u, 0x023CB485u, 0x137F9E2Fu, 0x2FE67DC8u,
    0x6A4C59E1u, 0x56D5BA06u, 0x48CA0CB5u, 0x7453EF52u, 0x31F9CB7Bu, 0x0D60289Cu,
    0x1C230236u, 0x20BAE1D1u, 0x6510C5F8u, 0x5989261Fu, 0x592FA89Eu, 0x65B64B79u,
    0x201C6F50u, 0x1C858CB7u, 0x0DC6A61Du, 0x315F45FAu, 0x74F561D3u, 0x486C8234u,
    0x56733487u, 0x6AEAD760u, 0x2F40F349u, 0x13D910AEu, 0x029A3A04u, 0x3E03D9E3u,
    0x7BA9FDCAu, 0x47301E2Du, 0x5347408Fu, 0x6FDEA368u, 0x2A748741u, 0x16ED64A6u,
    0x07AE4E0Cu, 0x3B37ADEBu, 0x7E9D89C2u, 0x42046A25u, 0x5C1BDC96u, 0x60823F71u,
    0x25281B58u, 0x19B1F8BFu, 0x08F2D215u, 0x346B31F2u, 0x71C115DBu, 0x4D58F63Cu,
    0x4DFE78BDu, 0x71679B5Au, 0x34CDBF73u, 0x08545C94u, 0x1917763Eu, 0x258E95D9u,
    0x6024B1F0u, 0x5CBD5217u, 0x42A2E4A4u, 0x7E3B0743u, 0x3B91236Au, 0x0708C08Du,
    0x164BEA27u, 0x2AD209C0u, 0x6F782DE9u, 0x53E1CE0Eu, 0x6E3530EBu, 0x52ACD30Cu,
    0x1706F725u, 0x2B9F14C2u, 0x3ADC3E68u, 0x0645DD8Fu, 0x43EFF9A6u, 0x7F761A41u,
    0x6169ACF2u, 0x5DF04F15u, 0x185A6B3Cu, 0x24C388DBu, 0x3580A271u, 0x09194196u,
    0x4CB365BFu, 0x702A8658u, 0x708C08D9u, 0x4C15EB3Eu, 0x09BFCF17u, 0x35262CF0u,
    0x2465065Au, 0x18FCE5BDu, 0x5D56C194u, 0x61CF2273u, 0x7FD094C0u, 0x43497727u,
    0x06E3530Eu, 0x3A7AB0E9u, 0x2B399A43u, 0x17A079A4u, 0x520A5D8Du, 0x6E93BE6Au,
    0x29A3A047u, 0x153A43A0u, 0x50906789u, 0x6C09846Eu, 0x7D4AAEC4u, 0x41D34D23u,
    0x0479690Au, 0x38E08AEDu, 0x26FF3C5Eu, 0x1A66DFB9u, 0x5FCCFB90u, 0x63551877u,
    0x721632DDu, 0x4E8FD13Au, 0x0B25F513u, 0x37BC16F4u, 0x371A9875u, 0x0B837B92u,
    0x4E295FBBu, 0x72B0BC5Cu, 0x63F396F6u, 0x5F6A7511u, 0x1AC05138u, 0x2659B2DFu,
    0x3846046Cu, 0x04DFE78Bu, 0x4175C3A2u, 0x7DEC2045u, 0x6CAF0AEFu, 0x5036E908u,
    0x159CCD21u, 0x29052EC6u, 0x14D1D023u, 0x284833C4u, 0x6DE217EDu, 0x517BF40Au,
    0x4038DEA0u, 0x7CA13D47u, 0x390B196Eu, 0x0592FA89u, 0x1B8D4C3Au, 0x2714AFDDu,
    0x62BE8BF4u, 0x5E276813u, 0x4F6442B9u, 0x73FDA15Eu, 0x36578577u, 0x0ACE6690u,
    0x0A68E811u, 0x36F10BF6u, 0x735B2FDFu, 0x4FC2CC38u, 0x5E81E692u, 0x62180575u,
    0x27B2215Cu, 0x1B2BC2BBu, 0x05347408u, 0x39AD97EFu, 0x7C07B3C6u, 0x409E5021u,
    0x51DD7A8Bu, 0x6D44996Cu, 0x28EEBD45u, 0x14775EA2u,
};
inline uint32_t crcEpochTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEpochTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// EpochFilterEx: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class EpochFilterEx {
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

} // namespace ath::audio
