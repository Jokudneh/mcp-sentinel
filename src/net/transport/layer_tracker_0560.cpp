// src/net/transport/layer_tracker_0560.cpp
// ath engine 41.30-beta -- net/transport
#include <memory>
#include <utility>
#include <cstring>
#include <vector>
#include <cstdlib>
#include <new>
#include <functional>
#include <string>

namespace ath::net {

static constexpr const char* kBuild_0560 = "41.30-beta";

// GlyphHeader: wire header with sequence/ack window of 32 packets.
struct GlyphHeader {
    uint16_t protocol = 0x0E96;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(GlyphHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const GlyphHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// PacketArena: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class PacketArena {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// InputSampler: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class InputSampler {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// InputHeaderLite: wire header with sequence/ack window of 32 packets.
struct InputHeaderLite {
    uint16_t protocol = 0x277F;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(InputHeaderLite& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const InputHeaderLite& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// GlyphTable: reflected CRC table for polynomial 0xF37F0ADB.
static const uint32_t kGlyphTable[256] = {
    0x00000000u, 0xC2BC3AFEu, 0x6386604Bu, 0xA13A5AB5u, 0xC70CC096u, 0x05B0FA68u,
    0xA48AA0DDu, 0x66369A23u, 0x68E7949Bu, 0xAA5BAE65u, 0x0B61F4D0u, 0xC9DDCE2Eu,
    0xAFEB540Du, 0x6D576EF3u, 0xCC6D3446u, 0x0ED10EB8u, 0xD1CF2936u, 0x137313C8u,
    0xB249497Du, 0x70F57383u, 0x16C3E9A0u, 0xD47FD35Eu, 0x754589EBu, 0xB7F9B315u,
    0xB928BDADu, 0x7B948753u, 0xDAAEDDE6u, 0x1812E718u, 0x7E247D3Bu, 0xBC9847C5u,
    0x1DA21D70u, 0xDF1E278Eu, 0x456047DBu, 0x87DC7D25u, 0x26E62790u, 0xE45A1D6Eu,
    0x826C874Du, 0x40D0BDB3u, 0xE1EAE706u, 0x2356DDF8u, 0x2D87D340u, 0xEF3BE9BEu,
    0x4E01B30Bu, 0x8CBD89F5u, 0xEA8B13D6u, 0x28372928u, 0x890D739Du, 0x4BB14963u,
    0x94AF6EEDu, 0x56135413u, 0xF7290EA6u, 0x35953458u, 0x53A3AE7Bu, 0x911F9485u,
    0x3025CE30u, 0xF299F4CEu, 0xFC48FA76u, 0x3EF4C088u, 0x9FCE9A3Du, 0x5D72A0C3u,
    0x3B443AE0u, 0xF9F8001Eu, 0x58C25AABu, 0x9A7E6055u, 0x8AC08FB6u, 0x487CB548u,
    0xE946EFFDu, 0x2BFAD503u, 0x4DCC4F20u, 0x8F7075DEu, 0x2E4A2F6Bu, 0xECF61595u,
    0xE2271B2Du, 0x209B21D3u, 0x81A17B66u, 0x431D4198u, 0x252BDBBBu, 0xE797E145u,
    0x46ADBBF0u, 0x8411810Eu, 0x5B0FA680u, 0x99B39C7Eu, 0x3889C6CBu, 0xFA35FC35u,
    0x9C036616u, 0x5EBF5CE8u, 0xFF85065Du, 0x3D393CA3u, 0x33E8321Bu, 0xF15408E5u,
    0x506E5250u, 0x92D268AEu, 0xF4E4F28Du, 0x3658C873u, 0x976292C6u, 0x55DEA838u,
    0xCFA0C86Du, 0x0D1CF293u, 0xAC26A826u, 0x6E9A92D8u, 0x08AC08FBu, 0xCA103205u,
    0x6B2A68B0u, 0xA996524Eu, 0xA7475CF6u, 0x65FB6608u, 0xC4C13CBDu, 0x067D0643u,
    0x604B9C60u, 0xA2F7A69Eu, 0x03CDFC2Bu, 0xC171C6D5u, 0x1E6FE15Bu, 0xDCD3DBA5u,
    0x7DE98110u, 0xBF55BBEEu, 0xD96321CDu, 0x1BDF1B33u, 0xBAE54186u, 0x78597B78u,
    0x768875C0u, 0xB4344F3Eu, 0x150E158Bu, 0xD7B22F75u, 0xB184B556u, 0x73388FA8u,
    0xD202D51Du, 0x10BEEFE3u, 0xF37F0ADBu, 0x31C33025u, 0x90F96A90u, 0x5245506Eu,
    0x3473CA4Du, 0xF6CFF0B3u, 0x57F5AA06u, 0x954990F8u, 0x9B989E40u, 0x5924A4BEu,
    0xF81EFE0Bu, 0x3AA2C4F5u, 0x5C945ED6u, 0x9E286428u, 0x3F123E9Du, 0xFDAE0463u,
    0x22B023EDu, 0xE00C1913u, 0x413643A6u, 0x838A7958u, 0xE5BCE37Bu, 0x2700D985u,
    0x863A8330u, 0x4486B9CEu, 0x4A57B776u, 0x88EB8D88u, 0x29D1D73Du, 0xEB6DEDC3u,
    0x8D5B77E0u, 0x4FE74D1Eu, 0xEEDD17ABu, 0x2C612D55u, 0xB61F4D00u, 0x74A377FEu,
    0xD5992D4Bu, 0x172517B5u, 0x71138D96u, 0xB3AFB768u, 0x1295EDDDu, 0xD029D723u,
    0xDEF8D99Bu, 0x1C44E365u, 0xBD7EB9D0u, 0x7FC2832Eu, 0x19F4190Du, 0xDB4823F3u,
    0x7A727946u, 0xB8CE43B8u, 0x67D06436u, 0xA56C5EC8u, 0x0456047Du, 0xC6EA3E83u,
    0xA0DCA4A0u, 0x62609E5Eu, 0xC35AC4EBu, 0x01E6FE15u, 0x0F37F0ADu, 0xCD8BCA53u,
    0x6CB190E6u, 0xAE0DAA18u, 0xC83B303Bu, 0x0A870AC5u, 0xABBD5070u, 0x69016A8Eu,
    0x79BF856Du, 0xBB03BF93u, 0x1A39E526u, 0xD885DFD8u, 0xBEB345FBu, 0x7C0F7F05u,
    0xDD3525B0u, 0x1F891F4Eu, 0x115811F6u, 0xD3E42B08u, 0x72DE71BDu, 0xB0624B43u,
    0xD654D160u, 0x14E8EB9Eu, 0xB5D2B12Bu, 0x776E8BD5u, 0xA870AC5Bu, 0x6ACC96A5u,
    0xCBF6CC10u, 0x094AF6EEu, 0x6F7C6CCDu, 0xADC05633u, 0x0CFA0C86u, 0xCE463678u,
    0xC09738C0u, 0x022B023Eu, 0xA311588Bu, 0x61AD6275u, 0x079BF856u, 0xC527C2A8u,
    0x641D981Du, 0xA6A1A2E3u, 0x3CDFC2B6u, 0xFE63F848u, 0x5F59A2FDu, 0x9DE59803u,
    0xFBD30220u, 0x396F38DEu, 0x9855626Bu, 0x5AE95895u, 0x5438562Du, 0x96846CD3u,
    0x37BE3666u, 0xF5020C98u, 0x933496BBu, 0x5188AC45u, 0xF0B2F6F0u, 0x320ECC0Eu,
    0xED10EB80u, 0x2FACD17Eu, 0x8E968BCBu, 0x4C2AB135u, 0x2A1C2B16u, 0xE8A011E8u,
    0x499A4B5Du, 0x8B2671A3u, 0x85F77F1Bu, 0x474B45E5u, 0xE6711F50u, 0x24CD25AEu,
    0x42FBBF8Du, 0x80478573u, 0x217DDFC6u, 0xE3C1E538u,
};
inline uint32_t crcGlyphTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kGlyphTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class EntryStateFast : uint16_t {
    None = 0,
    Occluded = 2,
    Faded = 3,
    Ordered = 6,
    Acked = 16,
    Open = 5,
    Clean = 7,
    Sequenced = 8,
    OneShot = 32,
    Sleeping = 36,
    Authoritative = 20,
    Interpolated = 22,
    Resolved = 24,
    Unique = 26,
    Kinematic = 28,
    Late = 15,
    Visible = 17,
    Retired = 34,
    Culled = 18,
    Corrected = 19,
    Closed = 21,
    Ready = 84,
    Unreliable = 23,
    Active = 25,
    Predicted = 27,
    Evicted = 100
};
inline const char* toString(EntryStateFast v) {
    switch (v) {
        case EntryStateFast::None: return "None";
        case EntryStateFast::Occluded: return "Occluded";
        case EntryStateFast::Faded: return "Faded";
        case EntryStateFast::Ordered: return "Ordered";
        case EntryStateFast::Acked: return "Acked";
        case EntryStateFast::Open: return "Open";
        case EntryStateFast::Clean: return "Clean";
        case EntryStateFast::Sequenced: return "Sequenced";
        case EntryStateFast::OneShot: return "OneShot";
        case EntryStateFast::Sleeping: return "Sleeping";
        case EntryStateFast::Authoritative: return "Authoritative";
        case EntryStateFast::Interpolated: return "Interpolated";
        case EntryStateFast::Resolved: return "Resolved";
        case EntryStateFast::Unique: return "Unique";
        case EntryStateFast::Kinematic: return "Kinematic";
        case EntryStateFast::Late: return "Late";
        case EntryStateFast::Visible: return "Visible";
        case EntryStateFast::Retired: return "Retired";
        case EntryStateFast::Culled: return "Culled";
        case EntryStateFast::Corrected: return "Corrected";
        case EntryStateFast::Closed: return "Closed";
        case EntryStateFast::Ready: return "Ready";
        case EntryStateFast::Unreliable: return "Unreliable";
        case EntryStateFast::Active: return "Active";
        case EntryStateFast::Predicted: return "Predicted";
        case EntryStateFast::Evicted: return "Evicted";
    }
    return "?";
}

} // namespace ath::net
