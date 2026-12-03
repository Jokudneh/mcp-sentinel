// src/audio/cues/cell_cache_04c1.cpp
// ath engine 41.30-beta -- audio/cues
#include <string>
#include <array>
#include <utility>
#include <new>
#include <thread>
#include <cstdint>
#include <condition_variable>
#include <algorithm>
#include <vector>
#include <cstring>

namespace ath::audio {

static constexpr const char* kBuild_04c1 = "41.30-beta";

// ReplicaArena: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class ReplicaArena {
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
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// EntryStore: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class EntryStore {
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
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// PacketTreeShared: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class PacketTreeShared {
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
    bool full() const noexcept { return size() == Capacity; }
    static constexpr uint32_t capacity() noexcept { return Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// SpanTableLocal: reflected CRC table for polynomial 0xDA68DFFB.
static const uint32_t kSpanTableLocal[256] = {
    0x00000000u, 0x8EBD78C7u, 0xA9AB4E79u, 0x271636BEu, 0xE7872305u, 0x693A5BC2u,
    0x4E2C6D7Cu, 0xC09115BBu, 0x7BDFF9FDu, 0xF562813Au, 0xD274B784u, 0x5CC9CF43u,
    0x9C58DAF8u, 0x12E5A23Fu, 0x35F39481u, 0xBB4EEC46u, 0xF7BFF3FAu, 0x79028B3Du,
    0x5E14BD83u, 0xD0A9C544u, 0x1038D0FFu, 0x9E85A838u, 0xB9939E86u, 0x372EE641u,
    0x8C600A07u, 0x02DD72C0u, 0x25CB447Eu, 0xAB763CB9u, 0x6BE72902u, 0xE55A51C5u,
    0xC24C677Bu, 0x4CF11FBCu, 0x5BAE5803u, 0xD51320C4u, 0xF205167Au, 0x7CB86EBDu,
    0xBC297B06u, 0x329403C1u, 0x1582357Fu, 0x9B3F4DB8u, 0x2071A1FEu, 0xAECCD939u,
    0x89DAEF87u, 0x07679740u, 0xC7F682FBu, 0x494BFA3Cu, 0x6E5DCC82u, 0xE0E0B445u,
    0xAC11ABF9u, 0x22ACD33Eu, 0x05BAE580u, 0x8B079D47u, 0x4B9688FCu, 0xC52BF03Bu,
    0xE23DC685u, 0x6C80BE42u, 0xD7CE5204u, 0x59732AC3u, 0x7E651C7Du, 0xF0D864BAu,
    0x30497101u, 0xBEF409C6u, 0x99E23F78u, 0x175F47BFu, 0xB75CB006u, 0x39E1C8C1u,
    0x1EF7FE7Fu, 0x904A86B8u, 0x50DB9303u, 0xDE66EBC4u, 0xF970DD7Au, 0x77CDA5BDu,
    0xCC8349FBu, 0x423E313Cu, 0x65280782u, 0xEB957F45u, 0x2B046AFEu, 0xA5B91239u,
    0x82AF2487u, 0x0C125C40u, 0x40E343FCu, 0xCE5E3B3Bu, 0xE9480D85u, 0x67F57542u,
    0xA76460F9u, 0x29D9183Eu, 0x0ECF2E80u, 0x80725647u, 0x3B3CBA01u, 0xB581C2C6u,
    0x9297F478u, 0x1C2A8CBFu, 0xDCBB9904u, 0x5206E1C3u, 0x7510D77Du, 0xFBADAFBAu,
    0xECF2E805u, 0x624F90C2u, 0x4559A67Cu, 0xCBE4DEBBu, 0x0B75CB00u, 0x85C8B3C7u,
    0xA2DE8579u, 0x2C63FDBEu, 0x972D11F8u, 0x1990693Fu, 0x3E865F81u, 0xB03B2746u,
    0x70AA32FDu, 0xFE174A3Au, 0xD9017C84u, 0x57BC0443u, 0x1B4D1BFFu, 0x95F06338u,
    0xB2E65586u, 0x3C5B2D41u, 0xFCCA38FAu, 0x7277403Du, 0x55617683u, 0xDBDC0E44u,
    0x6092E202u, 0xEE2F9AC5u, 0xC939AC7Bu, 0x4784D4BCu, 0x8715C107u, 0x09A8B9C0u,
    0x2EBE8F7Eu, 0xA003F7B9u, 0xDA68DFFBu, 0x54D5A73Cu, 0x73C39182u, 0xFD7EE945u,
    0x3DEFFCFEu, 0xB3528439u, 0x9444B287u, 0x1AF9CA40u, 0xA1B72606u, 0x2F0A5EC1u,
    0x081C687Fu, 0x86A110B8u, 0x46300503u, 0xC88D7DC4u, 0xEF9B4B7Au, 0x612633BDu,
    0x2DD72C01u, 0xA36A54C6u, 0x847C6278u, 0x0AC11ABFu, 0xCA500F04u, 0x44ED77C3u,
    0x63FB417Du, 0xED4639BAu, 0x5608D5FCu, 0xD8B5AD3Bu, 0xFFA39B85u, 0x711EE342u,
    0xB18FF6F9u, 0x3F328E3Eu, 0x1824B880u, 0x9699C047u, 0x81C687F8u, 0x0F7BFF3Fu,
    0x286DC981u, 0xA6D0B146u, 0x6641A4FDu, 0xE8FCDC3Au, 0xCFEAEA84u, 0x41579243u,
    0xFA197E05u, 0x74A406C2u, 0x53B2307Cu, 0xDD0F48BBu, 0x1D9E5D00u, 0x932325C7u,
    0xB4351379u, 0x3A886BBEu, 0x76797402u, 0xF8C40CC5u, 0xDFD23A7Bu, 0x516F42BCu,
    0x91FE5707u, 0x1F432FC0u, 0x3855197Eu, 0xB6E861B9u, 0x0DA68DFFu, 0x831BF538u,
    0xA40DC386u, 0x2AB0BB41u, 0xEA21AEFAu, 0x649CD63Du, 0x438AE083u, 0xCD379844u,
    0x6D346FFDu, 0xE389173Au, 0xC49F2184u, 0x4A225943u, 0x8AB34CF8u, 0x040E343Fu,
    0x23180281u, 0xADA57A46u, 0x16EB9600u, 0x9856EEC7u, 0xBF40D879u, 0x31FDA0BEu,
    0xF16CB505u, 0x7FD1CDC2u, 0x58C7FB7Cu, 0xD67A83BBu, 0x9A8B9C07u, 0x1436E4C0u,
    0x3320D27Eu, 0xBD9DAAB9u, 0x7D0CBF02u, 0xF3B1C7C5u, 0xD4A7F17Bu, 0x5A1A89BCu,
    0xE15465FAu, 0x6FE91D3Du, 0x48FF2B83u, 0xC6425344u, 0x06D346FFu, 0x886E3E38u,
    0xAF780886u, 0x21C57041u, 0x369A37FEu, 0xB8274F39u, 0x9F317987u, 0x118C0140u,
    0xD11D14FBu, 0x5FA06C3Cu, 0x78B65A82u, 0xF60B2245u, 0x4D45CE03u, 0xC3F8B6C4u,
    0xE4EE807Au, 0x6A53F8BDu, 0xAAC2ED06u, 0x247F95C1u, 0x0369A37Fu, 0x8DD4DBB8u,
    0xC125C404u, 0x4F98BCC3u, 0x688E8A7Du, 0xE633F2BAu, 0x26A2E701u, 0xA81F9FC6u,
    0x8F09A978u, 0x01B4D1BFu, 0xBAFA3DF9u, 0x3447453Eu, 0x13517380u, 0x9DEC0B47u,
    0x5D7D1EFCu, 0xD3C0663Bu, 0xF4D65085u, 0x7A6B2842u,
};
inline uint32_t crcSpanTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
