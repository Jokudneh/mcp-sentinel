// src/audio/stream/packet_queue_06d8.cpp
// ath engine 41.30-beta -- audio/stream
#include <new>
#include <cstddef>
#include <mutex>
#include <cmath>
#include <cstdlib>
#include "ath/audio/fence_codec_070a.h"
#include "ath/core/glyph_store_0cda.h"
#include "ath/net/cursor_reader_06ac.h"

namespace ath::audio {

static constexpr const char* kBuild_06d8 = "41.30-beta";

// BatchTable: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class BatchTable {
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
    bool empty() const noexcept { return size() == 0; }
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// FenceTableLinear: reflected CRC table for polynomial 0x32D7FE19.
static const uint32_t kFenceTableLinear[256] = {
    0x00000000u, 0x02153015u, 0x042A602Au, 0x063F503Fu, 0x0854C054u, 0x0A41F041u,
    0x0C7EA07Eu, 0x0E6B906Bu, 0x10A980A8u, 0x12BCB0BDu, 0x1483E082u, 0x1696D097u,
    0x18FD40FCu, 0x1AE870E9u, 0x1CD720D6u, 0x1EC210C3u, 0x21530150u, 0x23463145u,
    0x2579617Au, 0x276C516Fu, 0x2907C104u, 0x2B12F111u, 0x2D2DA12Eu, 0x2F38913Bu,
    0x31FA81F8u, 0x33EFB1EDu, 0x35D0E1D2u, 0x37C5D1C7u, 0x39AE41ACu, 0x3BBB71B9u,
    0x3D842186u, 0x3F911193u, 0x2709FE93u, 0x251CCE86u, 0x23239EB9u, 0x2136AEACu,
    0x2F5D3EC7u, 0x2D480ED2u, 0x2B775EEDu, 0x29626EF8u, 0x37A07E3Bu, 0x35B54E2Eu,
    0x338A1E11u, 0x319F2E04u, 0x3FF4BE6Fu, 0x3DE18E7Au, 0x3BDEDE45u, 0x39CBEE50u,
    0x065AFFC3u, 0x044FCFD6u, 0x02709FE9u, 0x0065AFFCu, 0x0E0E3F97u, 0x0C1B0F82u,
    0x0A245FBDu, 0x08316FA8u, 0x16F37F6Bu, 0x14E64F7Eu, 0x12D91F41u, 0x10CC2F54u,
    0x1EA7BF3Fu, 0x1CB28F2Au, 0x1A8DDF15u, 0x1898EF00u, 0x2BBC0115u, 0x29A93100u,
    0x2F96613Fu, 0x2D83512Au, 0x23E8C141u, 0x21FDF154u, 0x27C2A16Bu, 0x25D7917Eu,
    0x3B1581BDu, 0x3900B1A8u, 0x3F3FE197u, 0x3D2AD182u, 0x334141E9u, 0x315471FCu,
    0x376B21C3u, 0x357E11D6u, 0x0AEF0045u, 0x08FA3050u, 0x0EC5606Fu, 0x0CD0507Au,
    0x02BBC011u, 0x00AEF004u, 0x0691A03Bu, 0x0484902Eu, 0x1A4680EDu, 0x1853B0F8u,
    0x1E6CE0C7u, 0x1C79D0D2u, 0x121240B9u, 0x100770ACu, 0x16382093u, 0x142D1086u,
    0x0CB5FF86u, 0x0EA0CF93u, 0x089F9FACu, 0x0A8AAFB9u, 0x04E13FD2u, 0x06F40FC7u,
    0x00CB5FF8u, 0x02DE6FEDu, 0x1C1C7F2Eu, 0x1E094F3Bu, 0x18361F04u, 0x1A232F11u,
    0x1448BF7Au, 0x165D8F6Fu, 0x1062DF50u, 0x1277EF45u, 0x2DE6FED6u, 0x2FF3CEC3u,
    0x29CC9EFCu, 0x2BD9AEE9u, 0x25B23E82u, 0x27A70E97u, 0x21985EA8u, 0x238D6EBDu,
    0x3D4F7E7Eu, 0x3F5A4E6Bu, 0x39651E54u, 0x3B702E41u, 0x351BBE2Au, 0x370E8E3Fu,
    0x3131DE00u, 0x3324EE15u, 0x32D7FE19u, 0x30C2CE0Cu, 0x36FD9E33u, 0x34E8AE26u,
    0x3A833E4Du, 0x38960E58u, 0x3EA95E67u, 0x3CBC6E72u, 0x227E7EB1u, 0x206B4EA4u,
    0x26541E9Bu, 0x24412E8Eu, 0x2A2ABEE5u, 0x283F8EF0u, 0x2E00DECFu, 0x2C15EEDAu,
    0x1384FF49u, 0x1191CF5Cu, 0x17AE9F63u, 0x15BBAF76u, 0x1BD03F1Du, 0x19C50F08u,
    0x1FFA5F37u, 0x1DEF6F22u, 0x032D7FE1u, 0x01384FF4u, 0x07071FCBu, 0x05122FDEu,
    0x0B79BFB5u, 0x096C8FA0u, 0x0F53DF9Fu, 0x0D46EF8Au, 0x15DE008Au, 0x17CB309Fu,
    0x11F460A0u, 0x13E150B5u, 0x1D8AC0DEu, 0x1F9FF0CBu, 0x19A0A0F4u, 0x1BB590E1u,
    0x05778022u, 0x0762B037u, 0x015DE008u, 0x0348D01Du, 0x0D234076u, 0x0F367063u,
    0x0909205Cu, 0x0B1C1049u, 0x348D01DAu, 0x369831CFu, 0x30A761F0u, 0x32B251E5u,
    0x3CD9C18Eu, 0x3ECCF19Bu, 0x38F3A1A4u, 0x3AE691B1u, 0x24248172u, 0x2631B167u,
    0x200EE158u, 0x221BD14Du, 0x2C704126u, 0x2E657133u, 0x285A210Cu, 0x2A4F1119u,
    0x196BFF0Cu, 0x1B7ECF19u, 0x1D419F26u, 0x1F54AF33u, 0x113F3F58u, 0x132A0F4Du,
    0x15155F72u, 0x17006F67u, 0x09C27FA4u, 0x0BD74FB1u, 0x0DE81F8Eu, 0x0FFD2F9Bu,
    0x0196BFF0u, 0x03838FE5u, 0x05BCDFDAu, 0x07A9EFCFu, 0x3838FE5Cu, 0x3A2DCE49u,
    0x3C129E76u, 0x3E07AE63u, 0x306C3E08u, 0x32790E1Du, 0x34465E22u, 0x36536E37u,
    0x28917EF4u, 0x2A844EE1u, 0x2CBB1EDEu, 0x2EAE2ECBu, 0x20C5BEA0u, 0x22D08EB5u,
    0x24EFDE8Au, 0x26FAEE9Fu, 0x3E62019Fu, 0x3C77318Au, 0x3A4861B5u, 0x385D51A0u,
    0x3636C1CBu, 0x3423F1DEu, 0x321CA1E1u, 0x300991F4u, 0x2ECB8137u, 0x2CDEB122u,
    0x2AE1E11Du, 0x28F4D108u, 0x269F4163u, 0x248A7176u, 0x22B52149u, 0x20A0115Cu,
    0x1F3100CFu, 0x1D2430DAu, 0x1B1B60E5u, 0x190E50F0u, 0x1765C09Bu, 0x1570F08Eu,
    0x134FA0B1u, 0x115A90A4u, 0x0F988067u, 0x0D8DB072u, 0x0BB2E04Du, 0x09A7D058u,
    0x07CC4033u, 0x05D97026u, 0x03E62019u, 0x01F3100Cu,
};
inline uint32_t crcFenceTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
