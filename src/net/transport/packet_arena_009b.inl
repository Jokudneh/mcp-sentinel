// src/net/transport/packet_arena_009b.inl
// ath engine 41.30-beta -- net/transport
#include <utility>
#include <thread>
#include <memory>
#include <cmath>
#include <atomic>
#include "ath/render/shard_map_08e0.h"

namespace ath::net {

static constexpr const char* kBuild_009b = "41.30-beta";

// EpochPoolFast: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class EpochPoolFast {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// TileTable: reflected CRC table for polynomial 0x9E367A2F.
static const uint32_t kTileTable[256] = {
    0x00000000u, 0x24C92B97u, 0x4992572Eu, 0x6D5B7CB9u, 0x9324AE5Cu, 0xB7ED85CBu,
    0xDAB6F972u, 0xFE7FD2E5u, 0x1A25A8E7u, 0x3EEC8370u, 0x53B7FFC9u, 0x777ED45Eu,
    0x890106BBu, 0xADC82D2Cu, 0xC0935195u, 0xE45A7A02u, 0x344B51CEu, 0x10827A59u,
    0x7DD906E0u, 0x59102D77u, 0xA76FFF92u, 0x83A6D405u, 0xEEFDA8BCu, 0xCA34832Bu,
    0x2E6EF929u, 0x0AA7D2BEu, 0x67FCAE07u, 0x43358590u, 0xBD4A5775u, 0x99837CE2u,
    0xF4D8005Bu, 0xD0112BCCu, 0x6896A39Cu, 0x4C5F880Bu, 0x2104F4B2u, 0x05CDDF25u,
    0xFBB20DC0u, 0xDF7B2657u, 0xB2205AEEu, 0x96E97179u, 0x72B30B7Bu, 0x567A20ECu,
    0x3B215C55u, 0x1FE877C2u, 0xE197A527u, 0xC55E8EB0u, 0xA805F209u, 0x8CCCD99Eu,
    0x5CDDF252u, 0x7814D9C5u, 0x154FA57Cu, 0x31868EEBu, 0xCFF95C0Eu, 0xEB307799u,
    0x866B0B20u, 0xA2A220B7u, 0x46F85AB5u, 0x62317122u, 0x0F6A0D9Bu, 0x2BA3260Cu,
    0xD5DCF4E9u, 0xF115DF7Eu, 0x9C4EA3C7u, 0xB8878850u, 0xD12D4738u, 0xF5E46CAFu,
    0x98BF1016u, 0xBC763B81u, 0x4209E964u, 0x66C0C2F3u, 0x0B9BBE4Au, 0x2F5295DDu,
    0xCB08EFDFu, 0xEFC1C448u, 0x829AB8F1u, 0xA6539366u, 0x582C4183u, 0x7CE56A14u,
    0x11BE16ADu, 0x35773D3Au, 0xE56616F6u, 0xC1AF3D61u, 0xACF441D8u, 0x883D6A4Fu,
    0x7642B8AAu, 0x528B933Du, 0x3FD0EF84u, 0x1B19C413u, 0xFF43BE11u, 0xDB8A9586u,
    0xB6D1E93Fu, 0x9218C2A8u, 0x6C67104Du, 0x48AE3BDAu, 0x25F54763u, 0x013C6CF4u,
    0xB9BBE4A4u, 0x9D72CF33u, 0xF029B38Au, 0xD4E0981Du, 0x2A9F4AF8u, 0x0E56616Fu,
    0x630D1DD6u, 0x47C43641u, 0xA39E4C43u, 0x875767D4u, 0xEA0C1B6Du, 0xCEC530FAu,
    0x30BAE21Fu, 0x1473C988u, 0x7928B531u, 0x5DE19EA6u, 0x8DF0B56Au, 0xA9399EFDu,
    0xC462E244u, 0xE0ABC9D3u, 0x1ED41B36u, 0x3A1D30A1u, 0x57464C18u, 0x738F678Fu,
    0x97D51D8Du, 0xB31C361Au, 0xDE474AA3u, 0xFA8E6134u, 0x04F1B3D1u, 0x20389846u,
    0x4D63E4FFu, 0x69AACF68u, 0x9E367A2Fu, 0xBAFF51B8u, 0xD7A42D01u, 0xF36D0696u,
    0x0D12D473u, 0x29DBFFE4u, 0x4480835Du, 0x6049A8CAu, 0x8413D2C8u, 0xA0DAF95Fu,
    0xCD8185E6u, 0xE948AE71u, 0x17377C94u, 0x33FE5703u, 0x5EA52BBAu, 0x7A6C002Du,
    0xAA7D2BE1u, 0x8EB40076u, 0xE3EF7CCFu, 0xC7265758u, 0x395985BDu, 0x1D90AE2Au,
    0x70CBD293u, 0x5402F904u, 0xB0588306u, 0x9491A891u, 0xF9CAD428u, 0xDD03FFBFu,
    0x237C2D5Au, 0x07B506CDu, 0x6AEE7A74u, 0x4E2751E3u, 0xF6A0D9B3u, 0xD269F224u,
    0xBF328E9Du, 0x9BFBA50Au, 0x658477EFu, 0x414D5C78u, 0x2C1620C1u, 0x08DF0B56u,
    0xEC857154u, 0xC84C5AC3u, 0xA517267Au, 0x81DE0DEDu, 0x7FA1DF08u, 0x5B68F49Fu,
    0x36338826u, 0x12FAA3B1u, 0xC2EB887Du, 0xE622A3EAu, 0x8B79DF53u, 0xAFB0F4C4u,
    0x51CF2621u, 0x75060DB6u, 0x185D710Fu, 0x3C945A98u, 0xD8CE209Au, 0xFC070B0Du,
    0x915C77B4u, 0xB5955C23u, 0x4BEA8EC6u, 0x6F23A551u, 0x0278D9E8u, 0x26B1F27Fu,
    0x4F1B3D17u, 0x6BD21680u, 0x06896A39u, 0x224041AEu, 0xDC3F934Bu, 0xF8F6B8DCu,
    0x95ADC465u, 0xB164EFF2u, 0x553E95F0u, 0x71F7BE67u, 0x1CACC2DEu, 0x3865E949u,
    0xC61A3BACu, 0xE2D3103Bu, 0x8F886C82u, 0xAB414715u, 0x7B506CD9u, 0x5F99474Eu,
    0x32C23BF7u, 0x160B1060u, 0xE874C285u, 0xCCBDE912u, 0xA1E695ABu, 0x852FBE3Cu,
    0x6175C43Eu, 0x45BCEFA9u, 0x28E79310u, 0x0C2EB887u, 0xF2516A62u, 0xD69841F5u,
    0xBBC33D4Cu, 0x9F0A16DBu, 0x278D9E8Bu, 0x0344B51Cu, 0x6E1FC9A5u, 0x4AD6E232u,
    0xB4A930D7u, 0x90601B40u, 0xFD3B67F9u, 0xD9F24C6Eu, 0x3DA8366Cu, 0x19611DFBu,
    0x743A6142u, 0x50F34AD5u, 0xAE8C9830u, 0x8A45B3A7u, 0xE71ECF1Eu, 0xC3D7E489u,
    0x13C6CF45u, 0x370FE4D2u, 0x5A54986Bu, 0x7E9DB3FCu, 0x80E26119u, 0xA42B4A8Eu,
    0xC9703637u, 0xEDB91DA0u, 0x09E367A2u, 0x2D2A4C35u, 0x4071308Cu, 0x64B81B1Bu,
    0x9AC7C9FEu, 0xBE0EE269u, 0xD3559ED0u, 0xF79CB547u,
};
inline uint32_t crcTileTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTileTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashTicketMix(const void* data, size_t n, uint32_t seed = 0xB33A5FE0u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xFCD445EDu; k = (k << 13) | (k >> 19); k *= 0x73F4A553u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x42252E6Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xFCD445EDu; t = (t << 13) | (t >> 19); t *= 0x73F4A553u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

class RegionWriter {
public:
    void writeBits(uint64_t v, unsigned n) {
        for (unsigned i = 0; i < n;) {
            if (bit_ == 0) buf_.push_back(0);
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            buf_.back() |= static_cast<uint8_t>(((v >> i) & ((1u << take) - 1)) << bit_);
            bit_ = (bit_ + take) & 7;
            i += take;
        }
    }
    void writeVarint(uint64_t v) { while (v >= 0x80) { writeBits((v & 0x7F) | 0x80, 8); v >>= 7; } writeBits(v, 8); }
    void writeFloat(float f, float lo, float hi, unsigned bits) {
        const float t = (f - lo) / (hi - lo);
        const uint64_t m = (1ull << bits) - 1;
        writeBits(static_cast<uint64_t>((t < 0 ? 0 : t > 1 ? 1 : t) * m + 0.5f), bits);
    }
    const std::vector<uint8_t>& bytes() const { return buf_; }
private:
    std::vector<uint8_t> buf_;
    unsigned bit_ = 0;
};
class BucketReaderMt {
public:
    BucketReaderMt(const uint8_t* d, size_t n) : d_(d), n_(n) {}
    uint64_t readBits(unsigned n) {
        uint64_t v = 0;
        for (unsigned i = 0; i < n;) {
            if (pos_ >= n_) { bad_ = true; return v; }
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            v |= static_cast<uint64_t>((d_[pos_] >> bit_) & ((1u << take) - 1)) << i;
            bit_ += take; i += take;
            if (bit_ == 8) { bit_ = 0; ++pos_; }
        }
        return v;
    }
    uint64_t readVarint() { uint64_t v = 0; for (unsigned s = 0; s < 64; s += 7) { uint64_t b = readBits(8); v |= (b & 0x7F) << s; if (!(b & 0x80)) break; } return v; }
    float readFloat(float lo, float hi, unsigned bits) { return lo + (hi - lo) * float(readBits(bits)) / float((1ull << bits) - 1); }
    bool bad() const { return bad_; }
private:
    const uint8_t* d_; size_t n_; size_t pos_ = 0; unsigned bit_ = 0; bool bad_ = false;
};
struct ChannelState {
    uint8_t score{};
    uint64_t ammo{};
    float velX{};
    uint8_t ping{};
    int32_t weapon{};
    float velZ{};
    int32_t anim{};
    float pitch{};
    uint16_t state{};
};
inline void write(RegionWriter& w, const ChannelState& s) {
    w.writeVarint(0xE10F);
    w.writeBits(static_cast<uint64_t>(s.score), 8);
    w.writeBits(static_cast<uint64_t>(s.ammo), 32);
    w.writeFloat(s.velX, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.ping), 4);
    w.writeBits(static_cast<uint64_t>(s.weapon), 16);
    w.writeFloat(s.velZ, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.anim), 8);
    w.writeFloat(s.pitch, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.state), 4);
}
inline bool read(BucketReaderMt& r, ChannelState& s) {
    if (r.readVarint() != 0xE10Fu) return false;
    s.score = static_cast<uint8_t>(r.readBits(8));
    s.ammo = static_cast<uint64_t>(r.readBits(32));
    s.velX = r.readFloat(-1024.0f, 1024.0f, 14);
    s.ping = static_cast<uint8_t>(r.readBits(4));
    s.weapon = static_cast<int32_t>(r.readBits(16));
    s.velZ = r.readFloat(-360.0f, 360.0f, 14);
    s.anim = static_cast<int32_t>(r.readBits(8));
    s.pitch = r.readFloat(-360.0f, 360.0f, 14);
    s.state = static_cast<uint16_t>(r.readBits(4));
    return !r.bad();
}

} // namespace ath::net
