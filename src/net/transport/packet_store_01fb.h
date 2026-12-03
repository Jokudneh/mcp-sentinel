// src/net/transport/packet_store_01fb.h
// ath engine 41.30-beta -- net/transport
#pragma once
#include <cstdlib>
#include <mutex>
#include <memory>
#include <vector>
#include <atomic>
#include <string>
#include <cmath>
#include <cstddef>
#include <condition_variable>
#include <algorithm>
#include "ath/audio/tile_mixer_0109.h"

namespace ath::net {

static constexpr const char* kBuild_01fb = "41.30-beta";

enum class VoiceMode : uint16_t {
    Kinematic = 0,
    Trigger = 4,
    Retired = 2,
    Streaming = 6,
    Ready = 16,
    None = 5,
    Pending = 12,
    OneShot = 14,
    Looping = 32,
    Lost = 18,
    Draining = 40,
    Resolved = 44,
    Dirty = 13,
    Duplicate = 26
};
inline const char* toString(VoiceMode v) {
    switch (v) {
        case VoiceMode::Kinematic: return "Kinematic";
        case VoiceMode::Trigger: return "Trigger";
        case VoiceMode::Retired: return "Retired";
        case VoiceMode::Streaming: return "Streaming";
        case VoiceMode::Ready: return "Ready";
        case VoiceMode::None: return "None";
        case VoiceMode::Pending: return "Pending";
        case VoiceMode::OneShot: return "OneShot";
        case VoiceMode::Looping: return "Looping";
        case VoiceMode::Lost: return "Lost";
        case VoiceMode::Draining: return "Draining";
        case VoiceMode::Resolved: return "Resolved";
        case VoiceMode::Dirty: return "Dirty";
        case VoiceMode::Duplicate: return "Duplicate";
    }
    return "?";
}

// LaneHeader: wire header with sequence/ack window of 32 packets.
struct LaneHeader {
    uint16_t protocol = 0x1EC6;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(LaneHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const LaneHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// ChunkHeader: wire header with sequence/ack window of 32 packets.
struct ChunkHeader {
    uint16_t protocol = 0xDE58;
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

// BatchHeaderLinear: wire header with sequence/ack window of 32 packets.
struct BatchHeaderLinear {
    uint16_t protocol = 0x5E42;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(BatchHeaderLinear& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const BatchHeaderLinear& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// ProbeHeaderMt: wire header with sequence/ack window of 16 packets.
struct ProbeHeaderMt {
    uint16_t protocol = 0xCDDA;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(ProbeHeaderMt& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const ProbeHeaderMt& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

enum class PixelKind : uint16_t {
    Closed = 0,
    Dynamic = 1,
    Static = 8,
    Duplicate = 6,
    Ducked = 4,
    Queued = 10,
    Kinematic = 24,
    Unique = 28,
    Shared = 16,
    Resident = 9,
    Retired = 11,
    Sensor = 12,
    Unreliable = 48,
    Ordered = 13,
    Looping = 29,
    Draining = 30,
    Reliable = 17,
    Locked = 18,
    Muted = 19,
    Pending = 20,
    Late = 80,
    Visible = 42,
    Streaming = 22,
    None = 46,
    Faded = 49,
    Corrected = 25,
    Ready = 52,
    Dirty = 27,
    Acked = 31,
    Trigger = 32
};
inline const char* toString(PixelKind v) {
    switch (v) {
        case PixelKind::Closed: return "Closed";
        case PixelKind::Dynamic: return "Dynamic";
        case PixelKind::Static: return "Static";
        case PixelKind::Duplicate: return "Duplicate";
        case PixelKind::Ducked: return "Ducked";
        case PixelKind::Queued: return "Queued";
        case PixelKind::Kinematic: return "Kinematic";
        case PixelKind::Unique: return "Unique";
        case PixelKind::Shared: return "Shared";
        case PixelKind::Resident: return "Resident";
        case PixelKind::Retired: return "Retired";
        case PixelKind::Sensor: return "Sensor";
        case PixelKind::Unreliable: return "Unreliable";
        case PixelKind::Ordered: return "Ordered";
        case PixelKind::Looping: return "Looping";
        case PixelKind::Draining: return "Draining";
        case PixelKind::Reliable: return "Reliable";
        case PixelKind::Locked: return "Locked";
        case PixelKind::Muted: return "Muted";
        case PixelKind::Pending: return "Pending";
        case PixelKind::Late: return "Late";
        case PixelKind::Visible: return "Visible";
        case PixelKind::Streaming: return "Streaming";
        case PixelKind::None: return "None";
        case PixelKind::Faded: return "Faded";
        case PixelKind::Corrected: return "Corrected";
        case PixelKind::Ready: return "Ready";
        case PixelKind::Dirty: return "Dirty";
        case PixelKind::Acked: return "Acked";
        case PixelKind::Trigger: return "Trigger";
    }
    return "?";
}

// HandleVecMt: 3-component vector helpers.
struct HandleVecMt { float x, y, z; };
inline HandleVecMt operator+(HandleVecMt a, HandleVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVecMt operator-(HandleVecMt a, HandleVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVecMt operator*(HandleVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVecMt a, HandleVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVecMt cross(HandleVecMt a, HandleVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVecMt a) { return std::sqrt(dot(a, a)); }
inline HandleVecMt normalize(HandleVecMt a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : HandleVecMt{0, 0, 0}; }
inline HandleVecMt lerp(HandleVecMt a, HandleVecMt b, float t) { return a + (b - a) * t; }

// FenceTable: reflected CRC table for polynomial 0x5598A86F.
static const uint32_t kFenceTable[256] = {
    0x00000000u, 0x4103D185u, 0x2936F3D5u, 0x68352250u, 0x526DE7AAu, 0x136E362Fu,
    0x7B5B147Fu, 0x3A58C5FAu, 0x0FEA9F8Bu, 0x4EE94E0Eu, 0x26DC6C5Eu, 0x67DFBDDBu,
    0x5D877821u, 0x1C84A9A4u, 0x74B18BF4u, 0x35B25A71u, 0x1FD53F16u, 0x5ED6EE93u,
    0x36E3CCC3u, 0x77E01D46u, 0x4DB8D8BCu, 0x0CBB0939u, 0x648E2B69u, 0x258DFAECu,
    0x103FA09Du, 0x513C7118u, 0x39095348u, 0x780A82CDu, 0x42524737u, 0x035196B2u,
    0x6B64B4E2u, 0x2A676567u, 0x3FAA7E2Cu, 0x7EA9AFA9u, 0x169C8DF9u, 0x579F5C7Cu,
    0x6DC79986u, 0x2CC44803u, 0x44F16A53u, 0x05F2BBD6u, 0x3040E1A7u, 0x71433022u,
    0x19761272u, 0x5875C3F7u, 0x622D060Du, 0x232ED788u, 0x4B1BF5D8u, 0x0A18245Du,
    0x207F413Au, 0x617C90BFu, 0x0949B2EFu, 0x484A636Au, 0x7212A690u, 0x33117715u,
    0x5B245545u, 0x1A2784C0u, 0x2F95DEB1u, 0x6E960F34u, 0x06A32D64u, 0x47A0FCE1u,
    0x7DF8391Bu, 0x3CFBE89Eu, 0x54CECACEu, 0x15CD1B4Bu, 0x7F54FC58u, 0x3E572DDDu,
    0x56620F8Du, 0x1761DE08u, 0x2D391BF2u, 0x6C3ACA77u, 0x040FE827u, 0x450C39A2u,
    0x70BE63D3u, 0x31BDB256u, 0x59889006u, 0x188B4183u, 0x22D38479u, 0x63D055FCu,
    0x0BE577ACu, 0x4AE6A629u, 0x6081C34Eu, 0x218212CBu, 0x49B7309Bu, 0x08B4E11Eu,
    0x32EC24E4u, 0x73EFF561u, 0x1BDAD731u, 0x5AD906B4u, 0x6F6B5CC5u, 0x2E688D40u,
    0x465DAF10u, 0x075E7E95u, 0x3D06BB6Fu, 0x7C056AEAu, 0x143048BAu, 0x5533993Fu,
    0x40FE8274u, 0x01FD53F1u, 0x69C871A1u, 0x28CBA024u, 0x129365DEu, 0x5390B45Bu,
    0x3BA5960Bu, 0x7AA6478Eu, 0x4F141DFFu, 0x0E17CC7Au, 0x6622EE2Au, 0x27213FAFu,
    0x1D79FA55u, 0x5C7A2BD0u, 0x344F0980u, 0x754CD805u, 0x5F2BBD62u, 0x1E286CE7u,
    0x761D4EB7u, 0x371E9F32u, 0x0D465AC8u, 0x4C458B4Du, 0x2470A91Du, 0x65737898u,
    0x50C122E9u, 0x11C2F36Cu, 0x79F7D13Cu, 0x38F400B9u, 0x02ACC543u, 0x43AF14C6u,
    0x2B9A3696u, 0x6A99E713u, 0x5598A86Fu, 0x149B79EAu, 0x7CAE5BBAu, 0x3DAD8A3Fu,
    0x07F54FC5u, 0x46F69E40u, 0x2EC3BC10u, 0x6FC06D95u, 0x5A7237E4u, 0x1B71E661u,
    0x7344C431u, 0x324715B4u, 0x081FD04Eu, 0x491C01CBu, 0x2129239Bu, 0x602AF21Eu,
    0x4A4D9779u, 0x0B4E46FCu, 0x637B64ACu, 0x2278B529u, 0x182070D3u, 0x5923A156u,
    0x31168306u, 0x70155283u, 0x45A708F2u, 0x04A4D977u, 0x6C91FB27u, 0x2D922AA2u,
    0x17CAEF58u, 0x56C93EDDu, 0x3EFC1C8Du, 0x7FFFCD08u, 0x6A32D643u, 0x2B3107C6u,
    0x43042596u, 0x0207F413u, 0x385F31E9u, 0x795CE06Cu, 0x1169C23Cu, 0x506A13B9u,
    0x65D849C8u, 0x24DB984Du, 0x4CEEBA1Du, 0x0DED6B98u, 0x37B5AE62u, 0x76B67FE7u,
    0x1E835DB7u, 0x5F808C32u, 0x75E7E955u, 0x34E438D0u, 0x5CD11A80u, 0x1DD2CB05u,
    0x278A0EFFu, 0x6689DF7Au, 0x0EBCFD2Au, 0x4FBF2CAFu, 0x7A0D76DEu, 0x3B0EA75Bu,
    0x533B850Bu, 0x1238548Eu, 0x28609174u, 0x696340F1u, 0x015662A1u, 0x4055B324u,
    0x2ACC5437u, 0x6BCF85B2u, 0x03FAA7E2u, 0x42F97667u, 0x78A1B39Du, 0x39A26218u,
    0x51974048u, 0x109491CDu, 0x2526CBBCu, 0x64251A39u, 0x0C103869u, 0x4D13E9ECu,
    0x774B2C16u, 0x3648FD93u, 0x5E7DDFC3u, 0x1F7E0E46u, 0x35196B21u, 0x741ABAA4u,
    0x1C2F98F4u, 0x5D2C4971u, 0x67748C8Bu, 0x26775D0Eu, 0x4E427F5Eu, 0x0F41AEDBu,
    0x3AF3F4AAu, 0x7BF0252Fu, 0x13C5077Fu, 0x52C6D6FAu, 0x689E1300u, 0x299DC285u,
    0x41A8E0D5u, 0x00AB3150u, 0x15662A1Bu, 0x5465FB9Eu, 0x3C50D9CEu, 0x7D53084Bu,
    0x470BCDB1u, 0x06081C34u, 0x6E3D3E64u, 0x2F3EEFE1u, 0x1A8CB590u, 0x5B8F6415u,
    0x33BA4645u, 0x72B997C0u, 0x48E1523Au, 0x09E283BFu, 0x61D7A1EFu, 0x20D4706Au,
    0x0AB3150Du, 0x4BB0C488u, 0x2385E6D8u, 0x6286375Du, 0x58DEF2A7u, 0x19DD2322u,
    0x71E80172u, 0x30EBD0F7u, 0x05598A86u, 0x445A5B03u, 0x2C6F7953u, 0x6D6CA8D6u,
    0x57346D2Cu, 0x1637BCA9u, 0x7E029EF9u, 0x3F014F7Cu,
};
inline uint32_t crcFenceTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TileHeader: wire header with sequence/ack window of 16 packets.
struct TileHeader {
    uint16_t protocol = 0x3A4F;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(TileHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const TileHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// PacketSinkSparse: ring of formatted log records; oldest overwritten when full.
class PacketSinkSparse {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 1024];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 1024 ? head_ : 1024; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// SpanHeader: wire header with sequence/ack window of 16 packets.
struct SpanHeader {
    uint16_t protocol = 0x8263;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(SpanHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const SpanHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// FrameTrackerPacked: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 256>
class FrameTrackerPacked {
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
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

} // namespace ath::net
