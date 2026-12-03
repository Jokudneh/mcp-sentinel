// src/net/transport/lane_grid_0368.cpp
// ath engine 41.30-beta -- net/transport
#include <utility>
#include <string>
#include <array>
#include <cstdlib>
#include <mutex>
#include <cstddef>
#include <thread>
#include <functional>
#include "ath/ui/region_stream_02f5.h"
#include "ath/core/voice_cursor_0e1e.h"

namespace ath::net {

static constexpr const char* kBuild_0368 = "41.30-beta";

class TicketWriter {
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
class ChannelReaderStable {
public:
    ChannelReaderStable(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct NodeMsgShared {
    uint64_t mask{};
    float posY{};
    uint8_t team{};
    uint32_t ping{};
    uint8_t entityId{};
    float velX{};
    float posZ{};
    float velZ{};
};
inline void write(TicketWriter& w, const NodeMsgShared& s) {
    w.writeVarint(0xDA5F);
    w.writeBits(static_cast<uint64_t>(s.mask), 32);
    w.writeFloat(s.posY, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.team), 4);
    w.writeBits(static_cast<uint64_t>(s.ping), 16);
    w.writeBits(static_cast<uint64_t>(s.entityId), 4);
    w.writeFloat(s.velX, -512.0f, 512.0f, 18);
    w.writeFloat(s.posZ, -1024.0f, 1024.0f, 14);
    w.writeFloat(s.velZ, -1024.0f, 1024.0f, 16);
}
inline bool read(ChannelReaderStable& r, NodeMsgShared& s) {
    if (r.readVarint() != 0xDA5Fu) return false;
    s.mask = static_cast<uint64_t>(r.readBits(32));
    s.posY = r.readFloat(-360.0f, 360.0f, 14);
    s.team = static_cast<uint8_t>(r.readBits(4));
    s.ping = static_cast<uint32_t>(r.readBits(16));
    s.entityId = static_cast<uint8_t>(r.readBits(4));
    s.velX = r.readFloat(-512.0f, 512.0f, 18);
    s.posZ = r.readFloat(-1024.0f, 1024.0f, 14);
    s.velZ = r.readFloat(-1024.0f, 1024.0f, 16);
    return !r.bad();
}

// ShardHeader: wire header with sequence/ack window of 32 packets.
struct ShardHeader {
    uint16_t protocol = 0x984D;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(ShardHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const ShardHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// SocketTable: reflected CRC table for polynomial 0x59432C8F.
static const uint32_t kSocketTable[256] = {
    0x00000000u, 0x3B26D78Fu, 0x764DAF1Eu, 0x4D6B7891u, 0x5E1D0723u, 0x653BD0ACu,
    0x2850A83Du, 0x13767FB2u, 0x0EBC5759u, 0x359A80D6u, 0x78F1F847u, 0x43D72FC8u,
    0x50A1507Au, 0x6B8787F5u, 0x26ECFF64u, 0x1DCA28EBu, 0x1D78AEB2u, 0x265E793Du,
    0x6B3501ACu, 0x5013D623u, 0x4365A991u, 0x78437E1Eu, 0x3528068Fu, 0x0E0ED100u,
    0x13C4F9EBu, 0x28E22E64u, 0x658956F5u, 0x5EAF817Au, 0x4DD9FEC8u, 0x76FF2947u,
    0x3B9451D6u, 0x00B28659u, 0x3AF15D64u, 0x01D78AEBu, 0x4CBCF27Au, 0x779A25F5u,
    0x64EC5A47u, 0x5FCA8DC8u, 0x12A1F559u, 0x298722D6u, 0x344D0A3Du, 0x0F6BDDB2u,
    0x4200A523u, 0x792672ACu, 0x6A500D1Eu, 0x5176DA91u, 0x1C1DA200u, 0x273B758Fu,
    0x2789F3D6u, 0x1CAF2459u, 0x51C45CC8u, 0x6AE28B47u, 0x7994F4F5u, 0x42B2237Au,
    0x0FD95BEBu, 0x34FF8C64u, 0x2935A48Fu, 0x12137300u, 0x5F780B91u, 0x645EDC1Eu,
    0x7728A3ACu, 0x4C0E7423u, 0x01650CB2u, 0x3A43DB3Du, 0x75E2BAC8u, 0x4EC46D47u,
    0x03AF15D6u, 0x3889C259u, 0x2BFFBDEBu, 0x10D96A64u, 0x5DB212F5u, 0x6694C57Au,
    0x7B5EED91u, 0x40783A1Eu, 0x0D13428Fu, 0x36359500u, 0x2543EAB2u, 0x1E653D3Du,
    0x530E45ACu, 0x68289223u, 0x689A147Au, 0x53BCC3F5u, 0x1ED7BB64u, 0x25F16CEBu,
    0x36871359u, 0x0DA1C4D6u, 0x40CABC47u, 0x7BEC6BC8u, 0x66264323u, 0x5D0094ACu,
    0x106BEC3Du, 0x2B4D3BB2u, 0x383B4400u, 0x031D938Fu, 0x4E76EB1Eu, 0x75503C91u,
    0x4F13E7ACu, 0x74353023u, 0x395E48B2u, 0x02789F3Du, 0x110EE08Fu, 0x2A283700u,
    0x67434F91u, 0x5C65981Eu, 0x41AFB0F5u, 0x7A89677Au, 0x37E21FEBu, 0x0CC4C864u,
    0x1FB2B7D6u, 0x24946059u, 0x69FF18C8u, 0x52D9CF47u, 0x526B491Eu, 0x694D9E91u,
    0x2426E600u, 0x1F00318Fu, 0x0C764E3Du, 0x375099B2u, 0x7A3BE123u, 0x411D36ACu,
    0x5CD71E47u, 0x67F1C9C8u, 0x2A9AB159u, 0x11BC66D6u, 0x02CA1964u, 0x39ECCEEBu,
    0x7487B67Au, 0x4FA161F5u, 0x59432C8Fu, 0x6265FB00u, 0x2F0E8391u, 0x1428541Eu,
    0x075E2BACu, 0x3C78FC23u, 0x711384B2u, 0x4A35533Du, 0x57FF7BD6u, 0x6CD9AC59u,
    0x21B2D4C8u, 0x1A940347u, 0x09E27CF5u, 0x32C4AB7Au, 0x7FAFD3EBu, 0x44890464u,
    0x443B823Du, 0x7F1D55B2u, 0x32762D23u, 0x0950FAACu, 0x1A26851Eu, 0x21005291u,
    0x6C6B2A00u, 0x574DFD8Fu, 0x4A87D564u, 0x71A102EBu, 0x3CCA7A7Au, 0x07ECADF5u,
    0x149AD247u, 0x2FBC05C8u, 0x62D77D59u, 0x59F1AAD6u, 0x63B271EBu, 0x5894A664u,
    0x15FFDEF5u, 0x2ED9097Au, 0x3DAF76C8u, 0x0689A147u, 0x4BE2D9D6u, 0x70C40E59u,
    0x6D0E26B2u, 0x5628F13Du, 0x1B4389ACu, 0x20655E23u, 0x33132191u, 0x0835F61Eu,
    0x455E8E8Fu, 0x7E785900u, 0x7ECADF59u, 0x45EC08D6u, 0x08877047u, 0x33A1A7C8u,
    0x20D7D87Au, 0x1BF10FF5u, 0x569A7764u, 0x6DBCA0EBu, 0x70768800u, 0x4B505F8Fu,
    0x063B271Eu, 0x3D1DF091u, 0x2E6B8F23u, 0x154D58ACu, 0x5826203Du, 0x6300F7B2u,
    0x2CA19647u, 0x178741C8u, 0x5AEC3959u, 0x61CAEED6u, 0x72BC9164u, 0x499A46EBu,
    0x04F13E7Au, 0x3FD7E9F5u, 0x221DC11Eu, 0x193B1691u, 0x54506E00u, 0x6F76B98Fu,
    0x7C00C63Du, 0x472611B2u, 0x0A4D6923u, 0x316BBEACu, 0x31D938F5u, 0x0AFFEF7Au,
    0x479497EBu, 0x7CB24064u, 0x6FC43FD6u, 0x54E2E859u, 0x198990C8u, 0x22AF4747u,
    0x3F656FACu, 0x0443B823u, 0x4928C0B2u, 0x720E173Du, 0x6178688Fu, 0x5A5EBF00u,
    0x1735C791u, 0x2C13101Eu, 0x1650CB23u, 0x2D761CACu, 0x601D643Du, 0x5B3BB3B2u,
    0x484DCC00u, 0x736B1B8Fu, 0x3E00631Eu, 0x0526B491u, 0x18EC9C7Au, 0x23CA4BF5u,
    0x6EA13364u, 0x5587E4EBu, 0x46F19B59u, 0x7DD74CD6u, 0x30BC3447u, 0x0B9AE3C8u,
    0x0B286591u, 0x300EB21Eu, 0x7D65CA8Fu, 0x46431D00u, 0x553562B2u, 0x6E13B53Du,
    0x2378CDACu, 0x185E1A23u, 0x059432C8u, 0x3EB2E547u, 0x73D99DD6u, 0x48FF4A59u,
    0x5B8935EBu, 0x60AFE264u, 0x2DC49AF5u, 0x16E24D7Au,
};
inline uint32_t crcSocketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSocketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// HandleVec: 3-component vector helpers.
struct HandleVec { float x, y, z; };
inline HandleVec operator+(HandleVec a, HandleVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVec operator-(HandleVec a, HandleVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVec operator*(HandleVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVec a, HandleVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVec cross(HandleVec a, HandleVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVec a) { return std::sqrt(dot(a, a)); }
inline HandleVec normalize(HandleVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : HandleVec{0, 0, 0}; }
inline HandleVec lerp(HandleVec a, HandleVec b, float t) { return a + (b - a) * t; }

enum class HandleState : uint16_t {
    Corrected = 0,
    Sequenced = 1,
    Dirty = 2,
    Pending = 12,
    Occluded = 4,
    Muted = 20,
    Looping = 24,
    Authoritative = 28,
    Interpolated = 32,
    Closed = 36,
    Dynamic = 10,
    Static = 11,
    Queued = 13,
    Shared = 14,
    None = 56,
    Streaming = 30,
    Ordered = 33,
    Active = 17,
    Lost = 18,
    Culled = 19,
    Draining = 80,
    Ducked = 42,
    Reliable = 44,
    OneShot = 46,
    Late = 96,
    Evicted = 25,
    Faded = 104,
    Visible = 27,
    Locked = 112
};
inline const char* toString(HandleState v) {
    switch (v) {
        case HandleState::Corrected: return "Corrected";
        case HandleState::Sequenced: return "Sequenced";
        case HandleState::Dirty: return "Dirty";
        case HandleState::Pending: return "Pending";
        case HandleState::Occluded: return "Occluded";
        case HandleState::Muted: return "Muted";
        case HandleState::Looping: return "Looping";
        case HandleState::Authoritative: return "Authoritative";
        case HandleState::Interpolated: return "Interpolated";
        case HandleState::Closed: return "Closed";
        case HandleState::Dynamic: return "Dynamic";
        case HandleState::Static: return "Static";
        case HandleState::Queued: return "Queued";
        case HandleState::Shared: return "Shared";
        case HandleState::None: return "None";
        case HandleState::Streaming: return "Streaming";
        case HandleState::Ordered: return "Ordered";
        case HandleState::Active: return "Active";
        case HandleState::Lost: return "Lost";
        case HandleState::Culled: return "Culled";
        case HandleState::Draining: return "Draining";
        case HandleState::Ducked: return "Ducked";
        case HandleState::Reliable: return "Reliable";
        case HandleState::OneShot: return "OneShot";
        case HandleState::Late: return "Late";
        case HandleState::Evicted: return "Evicted";
        case HandleState::Faded: return "Faded";
        case HandleState::Visible: return "Visible";
        case HandleState::Locked: return "Locked";
    }
    return "?";
}

// SlotVecPacked: 3-component vector helpers.
struct SlotVecPacked { float x, y, z; };
inline SlotVecPacked operator+(SlotVecPacked a, SlotVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SlotVecPacked operator-(SlotVecPacked a, SlotVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SlotVecPacked operator*(SlotVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SlotVecPacked a, SlotVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SlotVecPacked cross(SlotVecPacked a, SlotVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SlotVecPacked a) { return std::sqrt(dot(a, a)); }
inline SlotVecPacked normalize(SlotVecPacked a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SlotVecPacked{0, 0, 0}; }
inline SlotVecPacked lerp(SlotVecPacked a, SlotVecPacked b, float t) { return a + (b - a) * t; }

// ProbeWindow: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class ProbeWindow {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

enum class TicketModeLite : uint16_t {
    Evicted = 0,
    Corrected = 2,
    Duplicate = 8,
    Visible = 3,
    Reliable = 4,
    Predicted = 10,
    Authoritative = 12,
    Clean = 14,
    Looping = 9,
    Interpolated = 36,
    Retired = 40,
    Locked = 22,
    Unique = 13,
    Sleeping = 52,
    Pending = 15
};
inline const char* toString(TicketModeLite v) {
    switch (v) {
        case TicketModeLite::Evicted: return "Evicted";
        case TicketModeLite::Corrected: return "Corrected";
        case TicketModeLite::Duplicate: return "Duplicate";
        case TicketModeLite::Visible: return "Visible";
        case TicketModeLite::Reliable: return "Reliable";
        case TicketModeLite::Predicted: return "Predicted";
        case TicketModeLite::Authoritative: return "Authoritative";
        case TicketModeLite::Clean: return "Clean";
        case TicketModeLite::Looping: return "Looping";
        case TicketModeLite::Interpolated: return "Interpolated";
        case TicketModeLite::Retired: return "Retired";
        case TicketModeLite::Locked: return "Locked";
        case TicketModeLite::Unique: return "Unique";
        case TicketModeLite::Sleeping: return "Sleeping";
        case TicketModeLite::Pending: return "Pending";
    }
    return "?";
}

// SpanTrackerMt: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 128>
class SpanTrackerMt {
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

// HandleStoreOrdered: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class HandleStoreOrdered {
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
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

class ShardWriter {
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
class CellReader {
public:
    CellReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ContactStateFast {
    uint8_t state{};
    uint16_t flags{};
    uint8_t team{};
    int32_t lod{};
    uint8_t stance{};
    float pitch{};
    uint16_t seq{};
    uint32_t score{};
    float posX{};
};
inline void write(ShardWriter& w, const ContactStateFast& s) {
    w.writeVarint(0x8AEE);
    w.writeBits(static_cast<uint64_t>(s.state), 8);
    w.writeBits(static_cast<uint64_t>(s.flags), 4);
    w.writeBits(static_cast<uint64_t>(s.team), 8);
    w.writeBits(static_cast<uint64_t>(s.lod), 8);
    w.writeBits(static_cast<uint64_t>(s.stance), 4);
    w.writeFloat(s.pitch, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.seq), 8);
    w.writeBits(static_cast<uint64_t>(s.score), 32);
    w.writeFloat(s.posX, -1024.0f, 1024.0f, 16);
}
inline bool read(CellReader& r, ContactStateFast& s) {
    if (r.readVarint() != 0x8AEEu) return false;
    s.state = static_cast<uint8_t>(r.readBits(8));
    s.flags = static_cast<uint16_t>(r.readBits(4));
    s.team = static_cast<uint8_t>(r.readBits(8));
    s.lod = static_cast<int32_t>(r.readBits(8));
    s.stance = static_cast<uint8_t>(r.readBits(4));
    s.pitch = r.readFloat(-360.0f, 360.0f, 16);
    s.seq = static_cast<uint16_t>(r.readBits(8));
    s.score = static_cast<uint32_t>(r.readBits(32));
    s.posX = r.readFloat(-1024.0f, 1024.0f, 16);
    return !r.bad();
}

} // namespace ath::net
