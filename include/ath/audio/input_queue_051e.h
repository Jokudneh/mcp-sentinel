// include/ath/audio/input_queue_051e.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <cmath>
#include <cstring>
#include <cstdint>
#include <algorithm>
#include <vector>

namespace ath::audio {

static constexpr const char* kBuild_051e = "41.30-beta";

// AnchorTableSparse: reflected CRC table for polynomial 0x745BA557.
static const uint32_t kAnchorTableSparse[256] = {
    0x00000000u, 0x0FB2AD75u, 0x1F655AEAu, 0x10D7F79Fu, 0x3ECAB5D4u, 0x317818A1u,
    0x21AFEF3Eu, 0x2E1D424Bu, 0x7D956BA8u, 0x7227C6DDu, 0x62F03142u, 0x6D429C37u,
    0x435FDE7Cu, 0x4CED7309u, 0x5C3A8496u, 0x538829E3u, 0x139D9DFFu, 0x1C2F308Au,
    0x0CF8C715u, 0x034A6A60u, 0x2D57282Bu, 0x22E5855Eu, 0x323272C1u, 0x3D80DFB4u,
    0x6E08F657u, 0x61BA5B22u, 0x716DACBDu, 0x7EDF01C8u, 0x50C24383u, 0x5F70EEF6u,
    0x4FA71969u, 0x4015B41Cu, 0x273B3BFEu, 0x2889968Bu, 0x385E6114u, 0x37ECCC61u,
    0x19F18E2Au, 0x1643235Fu, 0x0694D4C0u, 0x092679B5u, 0x5AAE5056u, 0x551CFD23u,
    0x45CB0ABCu, 0x4A79A7C9u, 0x6464E582u, 0x6BD648F7u, 0x7B01BF68u, 0x74B3121Du,
    0x34A6A601u, 0x3B140B74u, 0x2BC3FCEBu, 0x2471519Eu, 0x0A6C13D5u, 0x05DEBEA0u,
    0x1509493Fu, 0x1ABBE44Au, 0x4933CDA9u, 0x468160DCu, 0x56569743u, 0x59E43A36u,
    0x77F9787Du, 0x784BD508u, 0x689C2297u, 0x672E8FE2u, 0x4E7677FCu, 0x41C4DA89u,
    0x51132D16u, 0x5EA18063u, 0x70BCC228u, 0x7F0E6F5Du, 0x6FD998C2u, 0x606B35B7u,
    0x33E31C54u, 0x3C51B121u, 0x2C8646BEu, 0x2334EBCBu, 0x0D29A980u, 0x029B04F5u,
    0x124CF36Au, 0x1DFE5E1Fu, 0x5DEBEA03u, 0x52594776u, 0x428EB0E9u, 0x4D3C1D9Cu,
    0x63215FD7u, 0x6C93F2A2u, 0x7C44053Du, 0x73F6A848u, 0x207E81ABu, 0x2FCC2CDEu,
    0x3F1BDB41u, 0x30A97634u, 0x1EB4347Fu, 0x1106990Au, 0x01D16E95u, 0x0E63C3E0u,
    0x694D4C02u, 0x66FFE177u, 0x762816E8u, 0x799ABB9Du, 0x5787F9D6u, 0x583554A3u,
    0x48E2A33Cu, 0x47500E49u, 0x14D827AAu, 0x1B6A8ADFu, 0x0BBD7D40u, 0x040FD035u,
    0x2A12927Eu, 0x25A03F0Bu, 0x3577C894u, 0x3AC565E1u, 0x7AD0D1FDu, 0x75627C88u,
    0x65B58B17u, 0x6A072662u, 0x441A6429u, 0x4BA8C95Cu, 0x5B7F3EC3u, 0x54CD93B6u,
    0x0745BA55u, 0x08F71720u, 0x1820E0BFu, 0x17924DCAu, 0x398F0F81u, 0x363DA2F4u,
    0x26EA556Bu, 0x2958F81Eu, 0x745BA557u, 0x7BE90822u, 0x6B3EFFBDu, 0x648C52C8u,
    0x4A911083u, 0x4523BDF6u, 0x55F44A69u, 0x5A46E71Cu, 0x09CECEFFu, 0x067C638Au,
    0x16AB9415u, 0x19193960u, 0x37047B2Bu, 0x38B6D65Eu, 0x286121C1u, 0x27D38CB4u,
    0x67C638A8u, 0x687495DDu, 0x78A36242u, 0x7711CF37u, 0x590C8D7Cu, 0x56BE2009u,
    0x4669D796u, 0x49DB7AE3u, 0x1A535300u, 0x15E1FE75u, 0x053609EAu, 0x0A84A49Fu,
    0x2499E6D4u, 0x2B2B4BA1u, 0x3BFCBC3Eu, 0x344E114Bu, 0x53609EA9u, 0x5CD233DCu,
    0x4C05C443u, 0x43B76936u, 0x6DAA2B7Du, 0x62188608u, 0x72CF7197u, 0x7D7DDCE2u,
    0x2EF5F501u, 0x21475874u, 0x3190AFEBu, 0x3E22029Eu, 0x103F40D5u, 0x1F8DEDA0u,
    0x0F5A1A3Fu, 0x00E8B74Au, 0x40FD0356u, 0x4F4FAE23u, 0x5F9859BCu, 0x502AF4C9u,
    0x7E37B682u, 0x71851BF7u, 0x6152EC68u, 0x6EE0411Du, 0x3D6868FEu, 0x32DAC58Bu,
    0x220D3214u, 0x2DBF9F61u, 0x03A2DD2Au, 0x0C10705Fu, 0x1CC787C0u, 0x13752AB5u,
    0x3A2DD2ABu, 0x359F7FDEu, 0x25488841u, 0x2AFA2534u, 0x04E7677Fu, 0x0B55CA0Au,
    0x1B823D95u, 0x143090E0u, 0x47B8B903u, 0x480A1476u, 0x58DDE3E9u, 0x576F4E9Cu,
    0x79720CD7u, 0x76C0A1A2u, 0x6617563Du, 0x69A5FB48u, 0x29B04F54u, 0x2602E221u,
    0x36D515BEu, 0x3967B8CBu, 0x177AFA80u, 0x18C857F5u, 0x081FA06Au, 0x07AD0D1Fu,
    0x542524FCu, 0x5B978989u, 0x4B407E16u, 0x44F2D363u, 0x6AEF9128u, 0x655D3C5Du,
    0x758ACBC2u, 0x7A3866B7u, 0x1D16E955u, 0x12A44420u, 0x0273B3BFu, 0x0DC11ECAu,
    0x23DC5C81u, 0x2C6EF1F4u, 0x3CB9066Bu, 0x330BAB1Eu, 0x608382FDu, 0x6F312F88u,
    0x7FE6D817u, 0x70547562u, 0x5E493729u, 0x51FB9A5Cu, 0x412C6DC3u, 0x4E9EC0B6u,
    0x0E8B74AAu, 0x0139D9DFu, 0x11EE2E40u, 0x1E5C8335u, 0x3041C17Eu, 0x3FF36C0Bu,
    0x2F249B94u, 0x209636E1u, 0x731E1F02u, 0x7CACB277u, 0x6C7B45E8u, 0x63C9E89Du,
    0x4DD4AAD6u, 0x426607A3u, 0x52B1F03Cu, 0x5D035D49u,
};
inline uint32_t crcAnchorTableSparse(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kAnchorTableSparse[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ChunkWriterMt: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class ChunkWriterMt {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

} // namespace ath::audio
