// include/ath/audio/fence_allocator_011e.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <functional>
#include <condition_variable>
#include <array>
#include <cmath>
#include <cstdlib>
#include <cstddef>
#include <thread>
#include <algorithm>
#include <cstring>

namespace ath::audio {

static constexpr const char* kBuild_011e = "41.30-beta";

enum class RegionModeLocal : uint16_t {
    Draining = 0,
    Corrected = 2,
    Sensor = 8,
    Occluded = 3,
    Streaming = 16,
    Unique = 5,
    Culled = 12,
    Muted = 14,
    None = 9,
    Unreliable = 36,
    Lost = 20,
    Dirty = 11,
    Predicted = 48
};
inline const char* toString(RegionModeLocal v) {
    switch (v) {
        case RegionModeLocal::Draining: return "Draining";
        case RegionModeLocal::Corrected: return "Corrected";
        case RegionModeLocal::Sensor: return "Sensor";
        case RegionModeLocal::Occluded: return "Occluded";
        case RegionModeLocal::Streaming: return "Streaming";
        case RegionModeLocal::Unique: return "Unique";
        case RegionModeLocal::Culled: return "Culled";
        case RegionModeLocal::Muted: return "Muted";
        case RegionModeLocal::None: return "None";
        case RegionModeLocal::Unreliable: return "Unreliable";
        case RegionModeLocal::Lost: return "Lost";
        case RegionModeLocal::Dirty: return "Dirty";
        case RegionModeLocal::Predicted: return "Predicted";
    }
    return "?";
}

// CursorTableSparse: reflected CRC table for polynomial 0x33B1D9C9.
static const uint32_t kCursorTableSparse[256] = {
    0x00000000u, 0x0EE341F4u, 0x1DC683E8u, 0x1325C21Cu, 0x3B8D07D0u, 0x356E4624u,
    0x264B8438u, 0x28A8C5CCu, 0x1079BC33u, 0x1E9AFDC7u, 0x0DBF3FDBu, 0x035C7E2Fu,
    0x2BF4BBE3u, 0x2517FA17u, 0x3632380Bu, 0x38D179FFu, 0x20F37866u, 0x2E103992u,
    0x3D35FB8Eu, 0x33D6BA7Au, 0x1B7E7FB6u, 0x159D3E42u, 0x06B8FC5Eu, 0x085BBDAAu,
    0x308AC455u, 0x3E6985A1u, 0x2D4C47BDu, 0x23AF0649u, 0x0B07C385u, 0x05E48271u,
    0x16C1406Du, 0x18220199u, 0x2685435Fu, 0x286602ABu, 0x3B43C0B7u, 0x35A08143u,
    0x1D08448Fu, 0x13EB057Bu, 0x00CEC767u, 0x0E2D8693u, 0x36FCFF6Cu, 0x381FBE98u,
    0x2B3A7C84u, 0x25D93D70u, 0x0D71F8BCu, 0x0392B948u, 0x10B77B54u, 0x1E543AA0u,
    0x06763B39u, 0x08957ACDu, 0x1BB0B8D1u, 0x1553F925u, 0x3DFB3CE9u, 0x33187D1Du,
    0x203DBF01u, 0x2EDEFEF5u, 0x160F870Au, 0x18ECC6FEu, 0x0BC904E2u, 0x052A4516u,
    0x2D8280DAu, 0x2361C12Eu, 0x30440332u, 0x3EA742C6u, 0x2A69352Du, 0x248A74D9u,
    0x37AFB6C5u, 0x394CF731u, 0x11E432FDu, 0x1F077309u, 0x0C22B115u, 0x02C1F0E1u,
    0x3A10891Eu, 0x34F3C8EAu, 0x27D60AF6u, 0x29354B02u, 0x019D8ECEu, 0x0F7ECF3Au,
    0x1C5B0D26u, 0x12B84CD2u, 0x0A9A4D4Bu, 0x04790CBFu, 0x175CCEA3u, 0x19BF8F57u,
    0x31174A9Bu, 0x3FF40B6Fu, 0x2CD1C973u, 0x22328887u, 0x1AE3F178u, 0x1400B08Cu,
    0x07257290u, 0x09C63364u, 0x216EF6A8u, 0x2F8DB75Cu, 0x3CA87540u, 0x324B34B4u,
    0x0CEC7672u, 0x020F3786u, 0x112AF59Au, 0x1FC9B46Eu, 0x376171A2u, 0x39823056u,
    0x2AA7F24Au, 0x2444B3BEu, 0x1C95CA41u, 0x12768BB5u, 0x015349A9u, 0x0FB0085Du,
    0x2718CD91u, 0x29FB8C65u, 0x3ADE4E79u, 0x343D0F8Du, 0x2C1F0E14u, 0x22FC4FE0u,
    0x31D98DFCu, 0x3F3ACC08u, 0x179209C4u, 0x19714830u, 0x0A548A2Cu, 0x04B7CBD8u,
    0x3C66B227u, 0x3285F3D3u, 0x21A031CFu, 0x2F43703Bu, 0x07EBB5F7u, 0x0908F403u,
    0x1A2D361Fu, 0x14CE77EBu, 0x33B1D9C9u, 0x3D52983Du, 0x2E775A21u, 0x20941BD5u,
    0x083CDE19u, 0x06DF9FEDu, 0x15FA5DF1u, 0x1B191C05u, 0x23C865FAu, 0x2D2B240Eu,
    0x3E0EE612u, 0x30EDA7E6u, 0x1845622Au, 0x16A623DEu, 0x0583E1C2u, 0x0B60A036u,
    0x1342A1AFu, 0x1DA1E05Bu, 0x0E842247u, 0x006763B3u, 0x28CFA67Fu, 0x262CE78Bu,
    0x35092597u, 0x3BEA6463u, 0x033B1D9Cu, 0x0DD85C68u, 0x1EFD9E74u, 0x101EDF80u,
    0x38B61A4Cu, 0x36555BB8u, 0x257099A4u, 0x2B93D850u, 0x15349A96u, 0x1BD7DB62u,
    0x08F2197Eu, 0x0611588Au, 0x2EB99D46u, 0x205ADCB2u, 0x337F1EAEu, 0x3D9C5F5Au,
    0x054D26A5u, 0x0BAE6751u, 0x188BA54Du, 0x1668E4B9u, 0x3EC02175u, 0x30236081u,
    0x2306A29Du, 0x2DE5E369u, 0x35C7E2F0u, 0x3B24A304u, 0x28016118u, 0x26E220ECu,
    0x0E4AE520u, 0x00A9A4D4u, 0x138C66C8u, 0x1D6F273Cu, 0x25BE5EC3u, 0x2B5D1F37u,
    0x3878DD2Bu, 0x369B9CDFu, 0x1E335913u, 0x10D018E7u, 0x03F5DAFBu, 0x0D169B0Fu,
    0x19D8ECE4u, 0x173BAD10u, 0x041E6F0Cu, 0x0AFD2EF8u, 0x2255EB34u, 0x2CB6AAC0u,
    0x3F9368DCu, 0x31702928u, 0x09A150D7u, 0x07421123u, 0x1467D33Fu, 0x1A8492CBu,
    0x322C5707u, 0x3CCF16F3u, 0x2FEAD4EFu, 0x2109951Bu, 0x392B9482u, 0x37C8D576u,
    0x24ED176Au, 0x2A0E569Eu, 0x02A69352u, 0x0C45D2A6u, 0x1F6010BAu, 0x1183514Eu,
    0x295228B1u, 0x27B16945u, 0x3494AB59u, 0x3A77EAADu, 0x12DF2F61u, 0x1C3C6E95u,
    0x0F19AC89u, 0x01FAED7Du, 0x3F5DAFBBu, 0x31BEEE4Fu, 0x229B2C53u, 0x2C786DA7u,
    0x04D0A86Bu, 0x0A33E99Fu, 0x19162B83u, 0x17F56A77u, 0x2F241388u, 0x21C7527Cu,
    0x32E29060u, 0x3C01D194u, 0x14A91458u, 0x1A4A55ACu, 0x096F97B0u, 0x078CD644u,
    0x1FAED7DDu, 0x114D9629u, 0x02685435u, 0x0C8B15C1u, 0x2423D00Du, 0x2AC091F9u,
    0x39E553E5u, 0x37061211u, 0x0FD76BEEu, 0x01342A1Au, 0x1211E806u, 0x1CF2A9F2u,
    0x345A6C3Eu, 0x3AB92DCAu, 0x299CEFD6u, 0x277FAE22u,
};
inline uint32_t crcCursorTableSparse(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCursorTableSparse[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ShardQueue: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class ShardQueue {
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
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

} // namespace ath::audio
