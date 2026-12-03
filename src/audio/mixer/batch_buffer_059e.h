// src/audio/mixer/batch_buffer_059e.h
// ath engine 41.30-beta -- audio/mixer
#pragma once
#include <memory>
#include <array>
#include <functional>
#include <new>
#include <string>
#include <mutex>
#include "ath/audio/island_table_04cd.h"
#include "ath/ui/frame_cache_0f59.h"
#include "ath/core/lane_queue_053d.h"

namespace ath::audio {

static constexpr const char* kBuild_059e = "41.30-beta";

// GlyphPool: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class GlyphPool {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// ChunkGrid: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class ChunkGrid {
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
    bool full() const noexcept { return size() == Capacity; }
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// PixelTable: reflected CRC table for polynomial 0x0D924B6F.
static const uint32_t kPixelTable[256] = {
    0x00000000u, 0x0EDBB40Fu, 0x0693FEC1u, 0x08484ACEu, 0x0D27FD82u, 0x03FC498Du,
    0x0BB40343u, 0x056FB74Cu, 0x016B6DDBu, 0x0FB0D9D4u, 0x07F8931Au, 0x09232715u,
    0x0C4C9059u, 0x02972456u, 0x0ADF6E98u, 0x0404DA97u, 0x02D6DBB6u, 0x0C0D6FB9u,
    0x04452577u, 0x0A9E9178u, 0x0FF12634u, 0x012A923Bu, 0x0962D8F5u, 0x07B96CFAu,
    0x03BDB66Du, 0x0D660262u, 0x052E48ACu, 0x0BF5FCA3u, 0x0E9A4BEFu, 0x0041FFE0u,
    0x0809B52Eu, 0x06D20121u, 0x05ADB76Cu, 0x0B760363u, 0x033E49ADu, 0x0DE5FDA2u,
    0x088A4AEEu, 0x0651FEE1u, 0x0E19B42Fu, 0x00C20020u, 0x04C6DAB7u, 0x0A1D6EB8u,
    0x02552476u, 0x0C8E9079u, 0x09E12735u, 0x073A933Au, 0x0F72D9F4u, 0x01A96DFBu,
    0x077B6CDAu, 0x09A0D8D5u, 0x01E8921Bu, 0x0F332614u, 0x0A5C9158u, 0x04872557u,
    0x0CCF6F99u, 0x0214DB96u, 0x06100101u, 0x08CBB50Eu, 0x0083FFC0u, 0x0E584BCFu,
    0x0B37FC83u, 0x05EC488Cu, 0x0DA40242u, 0x037FB64Du, 0x0B5B6ED8u, 0x0580DAD7u,
    0x0DC89019u, 0x03132416u, 0x067C935Au, 0x08A72755u, 0x00EF6D9Bu, 0x0E34D994u,
    0x0A300303u, 0x04EBB70Cu, 0x0CA3FDC2u, 0x027849CDu, 0x0717FE81u, 0x09CC4A8Eu,
    0x01840040u, 0x0F5FB44Fu, 0x098DB56Eu, 0x07560161u, 0x0F1E4BAFu, 0x01C5FFA0u,
    0x04AA48ECu, 0x0A71FCE3u, 0x0239B62Du, 0x0CE20222u, 0x08E6D8B5u, 0x063D6CBAu,
    0x0E752674u, 0x00AE927Bu, 0x05C12537u, 0x0B1A9138u, 0x0352DBF6u, 0x0D896FF9u,
    0x0EF6D9B4u, 0x002D6DBBu, 0x08652775u, 0x06BE937Au, 0x03D12436u, 0x0D0A9039u,
    0x0542DAF7u, 0x0B996EF8u, 0x0F9DB46Fu, 0x01460060u, 0x090E4AAEu, 0x07D5FEA1u,
    0x02BA49EDu, 0x0C61FDE2u, 0x0429B72Cu, 0x0AF20323u, 0x0C200202u, 0x02FBB60Du,
    0x0AB3FCC3u, 0x046848CCu, 0x0107FF80u, 0x0FDC4B8Fu, 0x07940141u, 0x094FB54Eu,
    0x0D4B6FD9u, 0x0390DBD6u, 0x0BD89118u, 0x05032517u, 0x006C925Bu, 0x0EB72654u,
    0x06FF6C9Au, 0x0824D895u, 0x0D924B6Fu, 0x0349FF60u, 0x0B01B5AEu, 0x05DA01A1u,
    0x00B5B6EDu, 0x0E6E02E2u, 0x0626482Cu, 0x08FDFC23u, 0x0CF926B4u, 0x022292BBu,
    0x0A6AD875u, 0x04B16C7Au, 0x01DEDB36u, 0x0F056F39u, 0x074D25F7u, 0x099691F8u,
    0x0F4490D9u, 0x019F24D6u, 0x09D76E18u, 0x070CDA17u, 0x02636D5Bu, 0x0CB8D954u,
    0x04F0939Au, 0x0A2B2795u, 0x0E2FFD02u, 0x00F4490Du, 0x08BC03C3u, 0x0667B7CCu,
    0x03080080u, 0x0DD3B48Fu, 0x059BFE41u, 0x0B404A4Eu, 0x083FFC03u, 0x06E4480Cu,
    0x0EAC02C2u, 0x0077B6CDu, 0x05180181u, 0x0BC3B58Eu, 0x038BFF40u, 0x0D504B4Fu,
    0x095491D8u, 0x078F25D7u, 0x0FC76F19u, 0x011CDB16u, 0x04736C5Au, 0x0AA8D855u,
    0x02E0929Bu, 0x0C3B2694u, 0x0AE927B5u, 0x043293BAu, 0x0C7AD974u, 0x02A16D7Bu,
    0x07CEDA37u, 0x09156E38u, 0x015D24F6u, 0x0F8690F9u, 0x0B824A6Eu, 0x0559FE61u,
    0x0D11B4AFu, 0x03CA00A0u, 0x06A5B7ECu, 0x087E03E3u, 0x0036492Du, 0x0EEDFD22u,
    0x06C925B7u, 0x081291B8u, 0x005ADB76u, 0x0E816F79u, 0x0BEED835u, 0x05356C3Au,
    0x0D7D26F4u, 0x03A692FBu, 0x07A2486Cu, 0x0979FC63u, 0x0131B6ADu, 0x0FEA02A2u,
    0x0A85B5EEu, 0x045E01E1u, 0x0C164B2Fu, 0x02CDFF20u, 0x041FFE01u, 0x0AC44A0Eu,
    0x028C00C0u, 0x0C57B4CFu, 0x09380383u, 0x07E3B78Cu, 0x0FABFD42u, 0x0170494Du,
    0x057493DAu, 0x0BAF27D5u, 0x03E76D1Bu, 0x0D3CD914u, 0x08536E58u, 0x0688DA57u,
    0x0EC09099u, 0x001B2496u, 0x036492DBu, 0x0DBF26D4u, 0x05F76C1Au, 0x0B2CD815u,
    0x0E436F59u, 0x0098DB56u, 0x08D09198u, 0x060B2597u, 0x020FFF00u, 0x0CD44B0Fu,
    0x049C01C1u, 0x0A47B5CEu, 0x0F280282u, 0x01F3B68Du, 0x09BBFC43u, 0x0760484Cu,
    0x01B2496Du, 0x0F69FD62u, 0x0721B7ACu, 0x09FA03A3u, 0x0C95B4EFu, 0x024E00E0u,
    0x0A064A2Eu, 0x04DDFE21u, 0x00D924B6u, 0x0E0290B9u, 0x064ADA77u, 0x08916E78u,
    0x0DFED934u, 0x03256D3Bu, 0x0B6D27F5u, 0x05B693FAu,
};
inline uint32_t crcPixelTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPixelTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
