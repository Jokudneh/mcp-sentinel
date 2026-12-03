// include/ath/audio/socket_queue_055f.h
// ath engine 41.30-beta -- audio/audio
#pragma once
#include <new>
#include <cmath>
#include <atomic>
#include <utility>
#include <mutex>
#include <array>
#include <functional>
#include <string>
#include "ath/audio/ticket_arena_004e.h"

namespace ath::audio {

static constexpr const char* kBuild_055f = "41.30-beta";

// ChannelBufferPacked: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class ChannelBufferPacked {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// SpanTable: reflected CRC table for polynomial 0xD012ACAF.
static const uint32_t kSpanTable[256] = {
    0x00000000u, 0x36E4C4C0u, 0x6DC98980u, 0x5B2D4D40u, 0xDB931300u, 0xED77D7C0u,
    0xB65A9A80u, 0x80BE5E40u, 0x17037F5Fu, 0x21E7BB9Fu, 0x7ACAF6DFu, 0x4C2E321Fu,
    0xCC906C5Fu, 0xFA74A89Fu, 0xA159E5DFu, 0x97BD211Fu, 0x2E06FEBEu, 0x18E23A7Eu,
    0x43CF773Eu, 0x752BB3FEu, 0xF595EDBEu, 0xC371297Eu, 0x985C643Eu, 0xAEB8A0FEu,
    0x390581E1u, 0x0FE14521u, 0x54CC0861u, 0x6228CCA1u, 0xE29692E1u, 0xD4725621u,
    0x8F5F1B61u, 0xB9BBDFA1u, 0x5C0DFD7Cu, 0x6AE939BCu, 0x31C474FCu, 0x0720B03Cu,
    0x879EEE7Cu, 0xB17A2ABCu, 0xEA5767FCu, 0xDCB3A33Cu, 0x4B0E8223u, 0x7DEA46E3u,
    0x26C70BA3u, 0x1023CF63u, 0x909D9123u, 0xA67955E3u, 0xFD5418A3u, 0xCBB0DC63u,
    0x720B03C2u, 0x44EFC702u, 0x1FC28A42u, 0x29264E82u, 0xA99810C2u, 0x9F7CD402u,
    0xC4519942u, 0xF2B55D82u, 0x65087C9Du, 0x53ECB85Du, 0x08C1F51Du, 0x3E2531DDu,
    0xBE9B6F9Du, 0x887FAB5Du, 0xD352E61Du, 0xE5B622DDu, 0xB81BFAF8u, 0x8EFF3E38u,
    0xD5D27378u, 0xE336B7B8u, 0x6388E9F8u, 0x556C2D38u, 0x0E416078u, 0x38A5A4B8u,
    0xAF1885A7u, 0x99FC4167u, 0xC2D10C27u, 0xF435C8E7u, 0x748B96A7u, 0x426F5267u,
    0x19421F27u, 0x2FA6DBE7u, 0x961D0446u, 0xA0F9C086u, 0xFBD48DC6u, 0xCD304906u,
    0x4D8E1746u, 0x7B6AD386u, 0x20479EC6u, 0x16A35A06u, 0x811E7B19u, 0xB7FABFD9u,
    0xECD7F299u, 0xDA333659u, 0x5A8D6819u, 0x6C69ACD9u, 0x3744E199u, 0x01A02559u,
    0xE4160784u, 0xD2F2C344u, 0x89DF8E04u, 0xBF3B4AC4u, 0x3F851484u, 0x0961D044u,
    0x524C9D04u, 0x64A859C4u, 0xF31578DBu, 0xC5F1BC1Bu, 0x9EDCF15Bu, 0xA838359Bu,
    0x28866BDBu, 0x1E62AF1Bu, 0x454FE25Bu, 0x73AB269Bu, 0xCA10F93Au, 0xFCF43DFAu,
    0xA7D970BAu, 0x913DB47Au, 0x1183EA3Au, 0x27672EFAu, 0x7C4A63BAu, 0x4AAEA77Au,
    0xDD138665u, 0xEBF742A5u, 0xB0DA0FE5u, 0x863ECB25u, 0x06809565u, 0x306451A5u,
    0x6B491CE5u, 0x5DADD825u, 0xD012ACAFu, 0xE6F6686Fu, 0xBDDB252Fu, 0x8B3FE1EFu,
    0x0B81BFAFu, 0x3D657B6Fu, 0x6648362Fu, 0x50ACF2EFu, 0xC711D3F0u, 0xF1F51730u,
    0xAAD85A70u, 0x9C3C9EB0u, 0x1C82C0F0u, 0x2A660430u, 0x714B4970u, 0x47AF8DB0u,
    0xFE145211u, 0xC8F096D1u, 0x93DDDB91u, 0xA5391F51u, 0x25874111u, 0x136385D1u,
    0x484EC891u, 0x7EAA0C51u, 0xE9172D4Eu, 0xDFF3E98Eu, 0x84DEA4CEu, 0xB23A600Eu,
    0x32843E4Eu, 0x0460FA8Eu, 0x5F4DB7CEu, 0x69A9730Eu, 0x8C1F51D3u, 0xBAFB9513u,
    0xE1D6D853u, 0xD7321C93u, 0x578C42D3u, 0x61688613u, 0x3A45CB53u, 0x0CA10F93u,
    0x9B1C2E8Cu, 0xADF8EA4Cu, 0xF6D5A70Cu, 0xC03163CCu, 0x408F3D8Cu, 0x766BF94Cu,
    0x2D46B40Cu, 0x1BA270CCu, 0xA219AF6Du, 0x94FD6BADu, 0xCFD026EDu, 0xF934E22Du,
    0x798ABC6Du, 0x4F6E78ADu, 0x144335EDu, 0x22A7F12Du, 0xB51AD032u, 0x83FE14F2u,
    0xD8D359B2u, 0xEE379D72u, 0x6E89C332u, 0x586D07F2u, 0x03404AB2u, 0x35A48E72u,
    0x68095657u, 0x5EED9297u, 0x05C0DFD7u, 0x33241B17u, 0xB39A4557u, 0x857E8197u,
    0xDE53CCD7u, 0xE8B70817u, 0x7F0A2908u, 0x49EEEDC8u, 0x12C3A088u, 0x24276448u,
    0xA4993A08u, 0x927DFEC8u, 0xC950B388u, 0xFFB47748u, 0x460FA8E9u, 0x70EB6C29u,
    0x2BC62169u, 0x1D22E5A9u, 0x9D9CBBE9u, 0xAB787F29u, 0xF0553269u, 0xC6B1F6A9u,
    0x510CD7B6u, 0x67E81376u, 0x3CC55E36u, 0x0A219AF6u, 0x8A9FC4B6u, 0xBC7B0076u,
    0xE7564D36u, 0xD1B289F6u, 0x3404AB2Bu, 0x02E06FEBu, 0x59CD22ABu, 0x6F29E66Bu,
    0xEF97B82Bu, 0xD9737CEBu, 0x825E31ABu, 0xB4BAF56Bu, 0x2307D474u, 0x15E310B4u,
    0x4ECE5DF4u, 0x782A9934u, 0xF894C774u, 0xCE7003B4u, 0x955D4EF4u, 0xA3B98A34u,
    0x1A025595u, 0x2CE69155u, 0x77CBDC15u, 0x412F18D5u, 0xC1914695u, 0xF7758255u,
    0xAC58CF15u, 0x9ABC0BD5u, 0x0D012ACAu, 0x3BE5EE0Au, 0x60C8A34Au, 0x562C678Au,
    0xD69239CAu, 0xE076FD0Au, 0xBB5BB04Au, 0x8DBF748Au,
};
inline uint32_t crcSpanTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
