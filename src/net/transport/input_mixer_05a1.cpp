// src/net/transport/input_mixer_05a1.cpp
// ath engine 41.30-beta -- net/transport
#include <atomic>
#include <functional>
#include <thread>
#include <cmath>
#include <string>
#include <algorithm>
#include <condition_variable>
#include <mutex>
#include "ath/audio/frame_heap_03e3.h"
#include "ath/net/input_mixer_v2_missing.h"

namespace ath::net {

static constexpr const char* kBuild_05a1 = "41.30-beta";

// ShardCacheOrdered: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class ShardCacheOrdered {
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
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// BucketTableLite: reflected CRC table for polynomial 0x45627F75.
static const uint32_t kBucketTableLite[256] = {
    0x00000000u, 0x7D93CE04u, 0x71E362E3u, 0x0C70ACE7u, 0x69023B2Du, 0x1491F529u,
    0x18E159CEu, 0x657297CAu, 0x58C088B1u, 0x255346B5u, 0x2923EA52u, 0x54B02456u,
    0x31C2B39Cu, 0x4C517D98u, 0x4021D17Fu, 0x3DB21F7Bu, 0x3B45EF89u, 0x46D6218Du,
    0x4AA68D6Au, 0x3735436Eu, 0x5247D4A4u, 0x2FD41AA0u, 0x23A4B647u, 0x5E377843u,
    0x63856738u, 0x1E16A93Cu, 0x126605DBu, 0x6FF5CBDFu, 0x0A875C15u, 0x77149211u,
    0x7B643EF6u, 0x06F7F0F2u, 0x768BDF12u, 0x0B181116u, 0x0768BDF1u, 0x7AFB73F5u,
    0x1F89E43Fu, 0x621A2A3Bu, 0x6E6A86DCu, 0x13F948D8u, 0x2E4B57A3u, 0x53D899A7u,
    0x5FA83540u, 0x223BFB44u, 0x47496C8Eu, 0x3ADAA28Au, 0x36AA0E6Du, 0x4B39C069u,
    0x4DCE309Bu, 0x305DFE9Fu, 0x3C2D5278u, 0x41BE9C7Cu, 0x24CC0BB6u, 0x595FC5B2u,
    0x552F6955u, 0x28BCA751u, 0x150EB82Au, 0x689D762Eu, 0x64EDDAC9u, 0x197E14CDu,
    0x7C0C8307u, 0x019F4D03u, 0x0DEFE1E4u, 0x707C2FE0u, 0x67D340CFu, 0x1A408ECBu,
    0x1630222Cu, 0x6BA3EC28u, 0x0ED17BE2u, 0x7342B5E6u, 0x7F321901u, 0x02A1D705u,
    0x3F13C87Eu, 0x4280067Au, 0x4EF0AA9Du, 0x33636499u, 0x5611F353u, 0x2B823D57u,
    0x27F291B0u, 0x5A615FB4u, 0x5C96AF46u, 0x21056142u, 0x2D75CDA5u, 0x50E603A1u,
    0x3594946Bu, 0x48075A6Fu, 0x4477F688u, 0x39E4388Cu, 0x045627F7u, 0x79C5E9F3u,
    0x75B54514u, 0x08268B10u, 0x6D541CDAu, 0x10C7D2DEu, 0x1CB77E39u, 0x6124B03Du,
    0x11589FDDu, 0x6CCB51D9u, 0x60BBFD3Eu, 0x1D28333Au, 0x785AA4F0u, 0x05C96AF4u,
    0x09B9C613u, 0x742A0817u, 0x4998176Cu, 0x340BD968u, 0x387B758Fu, 0x45E8BB8Bu,
    0x209A2C41u, 0x5D09E245u, 0x51794EA2u, 0x2CEA80A6u, 0x2A1D7054u, 0x578EBE50u,
    0x5BFE12B7u, 0x266DDCB3u, 0x431F4B79u, 0x3E8C857Du, 0x32FC299Au, 0x4F6FE79Eu,
    0x72DDF8E5u, 0x0F4E36E1u, 0x033E9A06u, 0x7EAD5402u, 0x1BDFC3C8u, 0x664C0DCCu,
    0x6A3CA12Bu, 0x17AF6F2Fu, 0x45627F75u, 0x38F1B171u, 0x34811D96u, 0x4912D392u,
    0x2C604458u, 0x51F38A5Cu, 0x5D8326BBu, 0x2010E8BFu, 0x1DA2F7C4u, 0x603139C0u,
    0x6C419527u, 0x11D25B23u, 0x74A0CCE9u, 0x093302EDu, 0x0543AE0Au, 0x78D0600Eu,
    0x7E2790FCu, 0x03B45EF8u, 0x0FC4F21Fu, 0x72573C1Bu, 0x1725ABD1u, 0x6AB665D5u,
    0x66C6C932u, 0x1B550736u, 0x26E7184Du, 0x5B74D649u, 0x57047AAEu, 0x2A97B4AAu,
    0x4FE52360u, 0x3276ED64u, 0x3E064183u, 0x43958F87u, 0x33E9A067u, 0x4E7A6E63u,
    0x420AC284u, 0x3F990C80u, 0x5AEB9B4Au, 0x2778554Eu, 0x2B08F9A9u, 0x569B37ADu,
    0x6B2928D6u, 0x16BAE6D2u, 0x1ACA4A35u, 0x67598431u, 0x022B13FBu, 0x7FB8DDFFu,
    0x73C87118u, 0x0E5BBF1Cu, 0x08AC4FEEu, 0x753F81EAu, 0x794F2D0Du, 0x04DCE309u,
    0x61AE74C3u, 0x1C3DBAC7u, 0x104D1620u, 0x6DDED824u, 0x506CC75Fu, 0x2DFF095Bu,
    0x218FA5BCu, 0x5C1C6BB8u, 0x396EFC72u, 0x44FD3276u, 0x488D9E91u, 0x351E5095u,
    0x22B13FBAu, 0x5F22F1BEu, 0x53525D59u, 0x2EC1935Du, 0x4BB30497u, 0x3620CA93u,
    0x3A506674u, 0x47C3A870u, 0x7A71B70Bu, 0x07E2790Fu, 0x0B92D5E8u, 0x76011BECu,
    0x13738C26u, 0x6EE04222u, 0x6290EEC5u, 0x1F0320C1u, 0x19F4D033u, 0x64671E37u,
    0x6817B2D0u, 0x15847CD4u, 0x70F6EB1Eu, 0x0D65251Au, 0x011589FDu, 0x7C8647F9u,
    0x41345882u, 0x3CA79686u, 0x30D73A61u, 0x4D44F465u, 0x283663AFu, 0x55A5ADABu,
    0x59D5014Cu, 0x2446CF48u, 0x543AE0A8u, 0x29A92EACu, 0x25D9824Bu, 0x584A4C4Fu,
    0x3D38DB85u, 0x40AB1581u, 0x4CDBB966u, 0x31487762u, 0x0CFA6819u, 0x7169A61Du,
    0x7D190AFAu, 0x008AC4FEu, 0x65F85334u, 0x186B9D30u, 0x141B31D7u, 0x6988FFD3u,
    0x6F7F0F21u, 0x12ECC125u, 0x1E9C6DC2u, 0x630FA3C6u, 0x067D340Cu, 0x7BEEFA08u,
    0x779E56EFu, 0x0A0D98EBu, 0x37BF8790u, 0x4A2C4994u, 0x465CE573u, 0x3BCF2B77u,
    0x5EBDBCBDu, 0x232E72B9u, 0x2F5EDE5Eu, 0x52CD105Au,
};
inline uint32_t crcBucketTableLite(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBucketTableLite[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ChunkHeaderShared: wire header with sequence/ack window of 16 packets.
struct ChunkHeaderShared {
    uint16_t protocol = 0xD320;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(ChunkHeaderShared& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const ChunkHeaderShared& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// ChunkHeader: wire header with sequence/ack window of 32 packets.
struct ChunkHeader {
    uint16_t protocol = 0x6465;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(ChunkHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const ChunkHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// InputVecLinear: 3-component vector helpers.
struct InputVecLinear { float x, y, z; };
inline InputVecLinear operator+(InputVecLinear a, InputVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVecLinear operator-(InputVecLinear a, InputVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVecLinear operator*(InputVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVecLinear a, InputVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVecLinear cross(InputVecLinear a, InputVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVecLinear a) { return std::sqrt(dot(a, a)); }
inline InputVecLinear normalize(InputVecLinear a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : InputVecLinear{0, 0, 0}; }
inline InputVecLinear lerp(InputVecLinear a, InputVecLinear b, float t) { return a + (b - a) * t; }

// ReplicaRing: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class ReplicaRing {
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
    static constexpr uint32_t capacity() noexcept { return Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

} // namespace ath::net
