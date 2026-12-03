// src/core/tasks/entry_grid_056e.cpp
// ath engine 41.30-beta -- core/tasks
#include <cstdlib>
#include <cstring>
#include <array>
#include <utility>
#include <vector>
#include <memory>
#include <cstdint>
#include <mutex>
#include <cmath>

namespace ath::core {

static constexpr const char* kBuild_056e = "41.30-beta";

// FrameTableShared: reflected CRC table for polynomial 0x4024C9D7.
static const uint32_t kFrameTableShared[256] = {
    0x00000000u, 0x0984438Eu, 0x1308871Cu, 0x1A8CC492u, 0x26110E38u, 0x2F954DB6u,
    0x35198924u, 0x3C9DCAAAu, 0x4C221C70u, 0x45A65FFEu, 0x5F2A9B6Cu, 0x56AED8E2u,
    0x6A331248u, 0x63B751C6u, 0x793B9554u, 0x70BFD6DAu, 0x180DAB4Fu, 0x1189E8C1u,
    0x0B052C53u, 0x02816FDDu, 0x3E1CA577u, 0x3798E6F9u, 0x2D14226Bu, 0x249061E5u,
    0x542FB73Fu, 0x5DABF4B1u, 0x47273023u, 0x4EA373ADu, 0x723EB907u, 0x7BBAFA89u,
    0x61363E1Bu, 0x68B27D95u, 0x301B569Eu, 0x399F1510u, 0x2313D182u, 0x2A97920Cu,
    0x160A58A6u, 0x1F8E1B28u, 0x0502DFBAu, 0x0C869C34u, 0x7C394AEEu, 0x75BD0960u,
    0x6F31CDF2u, 0x66B58E7Cu, 0x5A2844D6u, 0x53AC0758u, 0x4920C3CAu, 0x40A48044u,
    0x2816FDD1u, 0x2192BE5Fu, 0x3B1E7ACDu, 0x329A3943u, 0x0E07F3E9u, 0x0783B067u,
    0x1D0F74F5u, 0x148B377Bu, 0x6434E1A1u, 0x6DB0A22Fu, 0x773C66BDu, 0x7EB82533u,
    0x4225EF99u, 0x4BA1AC17u, 0x512D6885u, 0x58A92B0Bu, 0x6036AD3Cu, 0x69B2EEB2u,
    0x733E2A20u, 0x7ABA69AEu, 0x4627A304u, 0x4FA3E08Au, 0x552F2418u, 0x5CAB6796u,
    0x2C14B14Cu, 0x2590F2C2u, 0x3F1C3650u, 0x369875DEu, 0x0A05BF74u, 0x0381FCFAu,
    0x190D3868u, 0x10897BE6u, 0x783B0673u, 0x71BF45FDu, 0x6B33816Fu, 0x62B7C2E1u,
    0x5E2A084Bu, 0x57AE4BC5u, 0x4D228F57u, 0x44A6CCD9u, 0x34191A03u, 0x3D9D598Du,
    0x27119D1Fu, 0x2E95DE91u, 0x1208143Bu, 0x1B8C57B5u, 0x01009327u, 0x0884D0A9u,
    0x502DFBA2u, 0x59A9B82Cu, 0x43257CBEu, 0x4AA13F30u, 0x763CF59Au, 0x7FB8B614u,
    0x65347286u, 0x6CB03108u, 0x1C0FE7D2u, 0x158BA45Cu, 0x0F0760CEu, 0x06832340u,
    0x3A1EE9EAu, 0x339AAA64u, 0x29166EF6u, 0x20922D78u, 0x482050EDu, 0x41A41363u,
    0x5B28D7F1u, 0x52AC947Fu, 0x6E315ED5u, 0x67B51D5Bu, 0x7D39D9C9u, 0x74BD9A47u,
    0x04024C9Du, 0x0D860F13u, 0x170ACB81u, 0x1E8E880Fu, 0x221342A5u, 0x2B97012Bu,
    0x311BC5B9u, 0x389F8637u, 0x4024C9D7u, 0x49A08A59u, 0x532C4ECBu, 0x5AA80D45u,
    0x6635C7EFu, 0x6FB18461u, 0x753D40F3u, 0x7CB9037Du, 0x0C06D5A7u, 0x05829629u,
    0x1F0E52BBu, 0x168A1135u, 0x2A17DB9Fu, 0x23939811u, 0x391F5C83u, 0x309B1F0Du,
    0x58296298u, 0x51AD2116u, 0x4B21E584u, 0x42A5A60Au, 0x7E386CA0u, 0x77BC2F2Eu,
    0x6D30EBBCu, 0x64B4A832u, 0x140B7EE8u, 0x1D8F3D66u, 0x0703F9F4u, 0x0E87BA7Au,
    0x321A70D0u, 0x3B9E335Eu, 0x2112F7CCu, 0x2896B442u, 0x703F9F49u, 0x79BBDCC7u,
    0x63371855u, 0x6AB35BDBu, 0x562E9171u, 0x5FAAD2FFu, 0x4526166Du, 0x4CA255E3u,
    0x3C1D8339u, 0x3599C0B7u, 0x2F150425u, 0x269147ABu, 0x1A0C8D01u, 0x1388CE8Fu,
    0x09040A1Du, 0x00804993u, 0x68323406u, 0x61B67788u, 0x7B3AB31Au, 0x72BEF094u,
    0x4E233A3Eu, 0x47A779B0u, 0x5D2BBD22u, 0x54AFFEACu, 0x24102876u, 0x2D946BF8u,
    0x3718AF6Au, 0x3E9CECE4u, 0x0201264Eu, 0x0B8565C0u, 0x1109A152u, 0x188DE2DCu,
    0x201264EBu, 0x29962765u, 0x331AE3F7u, 0x3A9EA079u, 0x06036AD3u, 0x0F87295Du,
    0x150BEDCFu, 0x1C8FAE41u, 0x6C30789Bu, 0x65B43B15u, 0x7F38FF87u, 0x76BCBC09u,
    0x4A2176A3u, 0x43A5352Du, 0x5929F1BFu, 0x50ADB231u, 0x381FCFA4u, 0x319B8C2Au,
    0x2B1748B8u, 0x22930B36u, 0x1E0EC19Cu, 0x178A8212u, 0x0D064680u, 0x0482050Eu,
    0x743DD3D4u, 0x7DB9905Au, 0x673554C8u, 0x6EB11746u, 0x522CDDECu, 0x5BA89E62u,
    0x41245AF0u, 0x48A0197Eu, 0x10093275u, 0x198D71FBu, 0x0301B569u, 0x0A85F6E7u,
    0x36183C4Du, 0x3F9C7FC3u, 0x2510BB51u, 0x2C94F8DFu, 0x5C2B2E05u, 0x55AF6D8Bu,
    0x4F23A919u, 0x46A7EA97u, 0x7A3A203Du, 0x73BE63B3u, 0x6932A721u, 0x60B6E4AFu,
    0x0804993Au, 0x0180DAB4u, 0x1B0C1E26u, 0x12885DA8u, 0x2E159702u, 0x2791D48Cu,
    0x3D1D101Eu, 0x34995390u, 0x4426854Au, 0x4DA2C6C4u, 0x572E0256u, 0x5EAA41D8u,
    0x62378B72u, 0x6BB3C8FCu, 0x713F0C6Eu, 0x78BB4FE0u,
};
inline uint32_t crcFrameTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFrameTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ContactPoolLocal: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class ContactPoolLocal {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

} // namespace ath::core
