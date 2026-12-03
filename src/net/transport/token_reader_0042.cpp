// src/net/transport/token_reader_0042.cpp
// ath engine 41.30-beta -- net/transport
#include <memory>
#include <condition_variable>
#include <cstring>
#include <cstdlib>
#include <cstddef>
#include <new>
#include <utility>
#include "ath/ui/bucket_list_0037.h"

namespace ath::net {

static constexpr const char* kBuild_0042 = "41.30-beta";

// ShardSink: ring of formatted log records; oldest overwritten when full.
class ShardSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 512];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 512 ? head_ : 512; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// FrameMap: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class FrameMap {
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
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

class FrameWriterShared {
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
class GlyphReader {
public:
    GlyphReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct EpochRecordFast {
    uint16_t team{};
    uint32_t score{};
    uint64_t state{};
    float posZ{};
    int32_t weapon{};
    uint16_t armor{};
};
inline void write(FrameWriterShared& w, const EpochRecordFast& s) {
    w.writeVarint(0xF41F);
    w.writeBits(static_cast<uint64_t>(s.team), 4);
    w.writeBits(static_cast<uint64_t>(s.score), 8);
    w.writeBits(static_cast<uint64_t>(s.state), 32);
    w.writeFloat(s.posZ, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.weapon), 8);
    w.writeBits(static_cast<uint64_t>(s.armor), 8);
}
inline bool read(GlyphReader& r, EpochRecordFast& s) {
    if (r.readVarint() != 0xF41Fu) return false;
    s.team = static_cast<uint16_t>(r.readBits(4));
    s.score = static_cast<uint32_t>(r.readBits(8));
    s.state = static_cast<uint64_t>(r.readBits(32));
    s.posZ = r.readFloat(-360.0f, 360.0f, 18);
    s.weapon = static_cast<int32_t>(r.readBits(8));
    s.armor = static_cast<uint16_t>(r.readBits(8));
    return !r.bad();
}

// TicketSinkOrdered: ring of formatted log records; oldest overwritten when full.
class TicketSinkOrdered {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 256];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 256 ? head_ : 256; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class ReplicaStateFast : uint16_t {
    Ready = 0,
    Static = 1,
    Faded = 8,
    Reliable = 6,
    Evicted = 4,
    Unique = 5,
    Sleeping = 24,
    Pending = 7,
    OneShot = 9,
    Dynamic = 36,
    Visible = 10,
    Unreliable = 11,
    Queued = 12,
    Shared = 52,
    Kinematic = 56,
    Active = 30
};
inline const char* toString(ReplicaStateFast v) {
    switch (v) {
        case ReplicaStateFast::Ready: return "Ready";
        case ReplicaStateFast::Static: return "Static";
        case ReplicaStateFast::Faded: return "Faded";
        case ReplicaStateFast::Reliable: return "Reliable";
        case ReplicaStateFast::Evicted: return "Evicted";
        case ReplicaStateFast::Unique: return "Unique";
        case ReplicaStateFast::Sleeping: return "Sleeping";
        case ReplicaStateFast::Pending: return "Pending";
        case ReplicaStateFast::OneShot: return "OneShot";
        case ReplicaStateFast::Dynamic: return "Dynamic";
        case ReplicaStateFast::Visible: return "Visible";
        case ReplicaStateFast::Unreliable: return "Unreliable";
        case ReplicaStateFast::Queued: return "Queued";
        case ReplicaStateFast::Shared: return "Shared";
        case ReplicaStateFast::Kinematic: return "Kinematic";
        case ReplicaStateFast::Active: return "Active";
    }
    return "?";
}

// AnchorTable: reflected CRC table for polynomial 0x90C3EC43.
static const uint32_t kAnchorTable[256] = {
    0x00000000u, 0x50173D04u, 0xA02E7A08u, 0xF039470Cu, 0x61DB2C97u, 0x31CC1193u,
    0xC1F5569Fu, 0x91E26B9Bu, 0xC3B6592Eu, 0x93A1642Au, 0x63982326u, 0x338F1E22u,
    0xA26D75B9u, 0xF27A48BDu, 0x02430FB1u, 0x525432B5u, 0xA6EB6ADBu, 0xF6FC57DFu,
    0x06C510D3u, 0x56D22DD7u, 0xC730464Cu, 0x97277B48u, 0x671E3C44u, 0x37090140u,
    0x655D33F5u, 0x354A0EF1u, 0xC57349FDu, 0x956474F9u, 0x04861F62u, 0x54912266u,
    0xA4A8656Au, 0xF4BF586Eu, 0x6C510D31u, 0x3C463035u, 0xCC7F7739u, 0x9C684A3Du,
    0x0D8A21A6u, 0x5D9D1CA2u, 0xADA45BAEu, 0xFDB366AAu, 0xAFE7541Fu, 0xFFF0691Bu,
    0x0FC92E17u, 0x5FDE1313u, 0xCE3C7888u, 0x9E2B458Cu, 0x6E120280u, 0x3E053F84u,
    0xCABA67EAu, 0x9AAD5AEEu, 0x6A941DE2u, 0x3A8320E6u, 0xAB614B7Du, 0xFB767679u,
    0x0B4F3175u, 0x5B580C71u, 0x090C3EC4u, 0x591B03C0u, 0xA92244CCu, 0xF93579C8u,
    0x68D71253u, 0x38C02F57u, 0xC8F9685Bu, 0x98EE555Fu, 0xD8A21A62u, 0x88B52766u,
    0x788C606Au, 0x289B5D6Eu, 0xB97936F5u, 0xE96E0BF1u, 0x19574CFDu, 0x494071F9u,
    0x1B14434Cu, 0x4B037E48u, 0xBB3A3944u, 0xEB2D0440u, 0x7ACF6FDBu, 0x2AD852DFu,
    0xDAE115D3u, 0x8AF628D7u, 0x7E4970B9u, 0x2E5E4DBDu, 0xDE670AB1u, 0x8E7037B5u,
    0x1F925C2Eu, 0x4F85612Au, 0xBFBC2626u, 0xEFAB1B22u, 0xBDFF2997u, 0xEDE81493u,
    0x1DD1539Fu, 0x4DC66E9Bu, 0xDC240500u, 0x8C333804u, 0x7C0A7F08u, 0x2C1D420Cu,
    0xB4F31753u, 0xE4E42A57u, 0x14DD6D5Bu, 0x44CA505Fu, 0xD5283BC4u, 0x853F06C0u,
    0x750641CCu, 0x25117CC8u, 0x77454E7Du, 0x27527379u, 0xD76B3475u, 0x877C0971u,
    0x169E62EAu, 0x46895FEEu, 0xB6B018E2u, 0xE6A725E6u, 0x12187D88u, 0x420F408Cu,
    0xB2360780u, 0xE2213A84u, 0x73C3511Fu, 0x23D46C1Bu, 0xD3ED2B17u, 0x83FA1613u,
    0xD1AE24A6u, 0x81B919A2u, 0x71805EAEu, 0x219763AAu, 0xB0750831u, 0xE0623535u,
    0x105B7239u, 0x404C4F3Du, 0x90C3EC43u, 0xC0D4D147u, 0x30ED964Bu, 0x60FAAB4Fu,
    0xF118C0D4u, 0xA10FFDD0u, 0x5136BADCu, 0x012187D8u, 0x5375B56Du, 0x03628869u,
    0xF35BCF65u, 0xA34CF261u, 0x32AE99FAu, 0x62B9A4FEu, 0x9280E3F2u, 0xC297DEF6u,
    0x36288698u, 0x663FBB9Cu, 0x9606FC90u, 0xC611C194u, 0x57F3AA0Fu, 0x07E4970Bu,
    0xF7DDD007u, 0xA7CAED03u, 0xF59EDFB6u, 0xA589E2B2u, 0x55B0A5BEu, 0x05A798BAu,
    0x9445F321u, 0xC452CE25u, 0x346B8929u, 0x647CB42Du, 0xFC92E172u, 0xAC85DC76u,
    0x5CBC9B7Au, 0x0CABA67Eu, 0x9D49CDE5u, 0xCD5EF0E1u, 0x3D67B7EDu, 0x6D708AE9u,
    0x3F24B85Cu, 0x6F338558u, 0x9F0AC254u, 0xCF1DFF50u, 0x5EFF94CBu, 0x0EE8A9CFu,
    0xFED1EEC3u, 0xAEC6D3C7u, 0x5A798BA9u, 0x0A6EB6ADu, 0xFA57F1A1u, 0xAA40CCA5u,
    0x3BA2A73Eu, 0x6BB59A3Au, 0x9B8CDD36u, 0xCB9BE032u, 0x99CFD287u, 0xC9D8EF83u,
    0x39E1A88Fu, 0x69F6958Bu, 0xF814FE10u, 0xA803C314u, 0x583A8418u, 0x082DB91Cu,
    0x4861F621u, 0x1876CB25u, 0xE84F8C29u, 0xB858B12Du, 0x29BADAB6u, 0x79ADE7B2u,
    0x8994A0BEu, 0xD9839DBAu, 0x8BD7AF0Fu, 0xDBC0920Bu, 0x2BF9D507u, 0x7BEEE803u,
    0xEA0C8398u, 0xBA1BBE9Cu, 0x4A22F990u, 0x1A35C494u, 0xEE8A9CFAu, 0xBE9DA1FEu,
    0x4EA4E6F2u, 0x1EB3DBF6u, 0x8F51B06Du, 0xDF468D69u, 0x2F7FCA65u, 0x7F68F761u,
    0x2D3CC5D4u, 0x7D2BF8D0u, 0x8D12BFDCu, 0xDD0582D8u, 0x4CE7E943u, 0x1CF0D447u,
    0xECC9934Bu, 0xBCDEAE4Fu, 0x2430FB10u, 0x7427C614u, 0x841E8118u, 0xD409BC1Cu,
    0x45EBD787u, 0x15FCEA83u, 0xE5C5AD8Fu, 0xB5D2908Bu, 0xE786A23Eu, 0xB7919F3Au,
    0x47A8D836u, 0x17BFE532u, 0x865D8EA9u, 0xD64AB3ADu, 0x2673F4A1u, 0x7664C9A5u,
    0x82DB91CBu, 0xD2CCACCFu, 0x22F5EBC3u, 0x72E2D6C7u, 0xE300BD5Cu, 0xB3178058u,
    0x432EC754u, 0x1339FA50u, 0x416DC8E5u, 0x117AF5E1u, 0xE143B2EDu, 0xB1548FE9u,
    0x20B6E472u, 0x70A1D976u, 0x80989E7Au, 0xD08FA37Eu,
};
inline uint32_t crcAnchorTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kAnchorTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// FenceHeaderLocal: wire header with sequence/ack window of 16 packets.
struct FenceHeaderLocal {
    uint16_t protocol = 0xAB32;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(FenceHeaderLocal& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const FenceHeaderLocal& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

class ReplicaWriterEx {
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
class EpochReader {
public:
    EpochReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct TileState {
    float posZ{};
    uint64_t score{};
    uint64_t stance{};
    uint64_t anim{};
    uint8_t armor{};
    uint8_t weapon{};
    float velZ{};
    uint64_t team{};
    float posX{};
};
inline void write(ReplicaWriterEx& w, const TileState& s) {
    w.writeVarint(0x74E9);
    w.writeFloat(s.posZ, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.score), 32);
    w.writeBits(static_cast<uint64_t>(s.stance), 32);
    w.writeBits(static_cast<uint64_t>(s.anim), 32);
    w.writeBits(static_cast<uint64_t>(s.armor), 4);
    w.writeBits(static_cast<uint64_t>(s.weapon), 8);
    w.writeFloat(s.velZ, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.team), 32);
    w.writeFloat(s.posX, -512.0f, 512.0f, 16);
}
inline bool read(EpochReader& r, TileState& s) {
    if (r.readVarint() != 0x74E9u) return false;
    s.posZ = r.readFloat(-1024.0f, 1024.0f, 18);
    s.score = static_cast<uint64_t>(r.readBits(32));
    s.stance = static_cast<uint64_t>(r.readBits(32));
    s.anim = static_cast<uint64_t>(r.readBits(32));
    s.armor = static_cast<uint8_t>(r.readBits(4));
    s.weapon = static_cast<uint8_t>(r.readBits(8));
    s.velZ = r.readFloat(-1024.0f, 1024.0f, 14);
    s.team = static_cast<uint64_t>(r.readBits(32));
    s.posX = r.readFloat(-512.0f, 512.0f, 16);
    return !r.bad();
}

class ShardWriterShared {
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
class FrameReader {
public:
    FrameReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct SlotStateDense {
    uint8_t seq{};
    uint32_t stance{};
    uint32_t ping{};
    int32_t flags{};
    float posX{};
    float yaw{};
    int32_t ammo{};
};
inline void write(ShardWriterShared& w, const SlotStateDense& s) {
    w.writeVarint(0xC3B3);
    w.writeBits(static_cast<uint64_t>(s.seq), 4);
    w.writeBits(static_cast<uint64_t>(s.stance), 16);
    w.writeBits(static_cast<uint64_t>(s.ping), 8);
    w.writeBits(static_cast<uint64_t>(s.flags), 16);
    w.writeFloat(s.posX, -360.0f, 360.0f, 18);
    w.writeFloat(s.yaw, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.ammo), 8);
}
inline bool read(FrameReader& r, SlotStateDense& s) {
    if (r.readVarint() != 0xC3B3u) return false;
    s.seq = static_cast<uint8_t>(r.readBits(4));
    s.stance = static_cast<uint32_t>(r.readBits(16));
    s.ping = static_cast<uint32_t>(r.readBits(8));
    s.flags = static_cast<int32_t>(r.readBits(16));
    s.posX = r.readFloat(-360.0f, 360.0f, 18);
    s.yaw = r.readFloat(-512.0f, 512.0f, 14);
    s.ammo = static_cast<int32_t>(r.readBits(8));
    return !r.bad();
}

class SpanWriter {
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
class NodeReader {
public:
    NodeReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct BoneStateSparse {
    float velY{};
    float posX{};
    uint16_t health{};
    int32_t ammo{};
    uint64_t state{};
    float yaw{};
    uint16_t lod{};
    uint64_t seq{};
    uint64_t entityId{};
};
inline void write(SpanWriter& w, const BoneStateSparse& s) {
    w.writeVarint(0x6ABB);
    w.writeFloat(s.velY, -1024.0f, 1024.0f, 16);
    w.writeFloat(s.posX, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.health), 16);
    w.writeBits(static_cast<uint64_t>(s.ammo), 32);
    w.writeBits(static_cast<uint64_t>(s.state), 32);
    w.writeFloat(s.yaw, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.lod), 8);
    w.writeBits(static_cast<uint64_t>(s.seq), 32);
    w.writeBits(static_cast<uint64_t>(s.entityId), 32);
}
inline bool read(NodeReader& r, BoneStateSparse& s) {
    if (r.readVarint() != 0x6ABBu) return false;
    s.velY = r.readFloat(-1024.0f, 1024.0f, 16);
    s.posX = r.readFloat(-360.0f, 360.0f, 18);
    s.health = static_cast<uint16_t>(r.readBits(16));
    s.ammo = static_cast<int32_t>(r.readBits(32));
    s.state = static_cast<uint64_t>(r.readBits(32));
    s.yaw = r.readFloat(-360.0f, 360.0f, 16);
    s.lod = static_cast<uint16_t>(r.readBits(8));
    s.seq = static_cast<uint64_t>(r.readBits(32));
    s.entityId = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

// InputSchedulerDense: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 512>
class InputSchedulerDense {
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

// BatchHeaderLite: wire header with sequence/ack window of 16 packets.
struct BatchHeaderLite {
    uint16_t protocol = 0xB027;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(BatchHeaderLite& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const BatchHeaderLite& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

class FenceWriterOrdered {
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
class BucketReader {
public:
    BucketReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct InputRecord {
    int32_t entityId{};
    uint8_t lod{};
    uint16_t state{};
    uint64_t team{};
    float velX{};
    int32_t ping{};
    float velY{};
    int32_t armor{};
    uint16_t weapon{};
};
inline void write(FenceWriterOrdered& w, const InputRecord& s) {
    w.writeVarint(0x7E1D);
    w.writeBits(static_cast<uint64_t>(s.entityId), 8);
    w.writeBits(static_cast<uint64_t>(s.lod), 4);
    w.writeBits(static_cast<uint64_t>(s.state), 4);
    w.writeBits(static_cast<uint64_t>(s.team), 32);
    w.writeFloat(s.velX, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.ping), 16);
    w.writeFloat(s.velY, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.armor), 32);
    w.writeBits(static_cast<uint64_t>(s.weapon), 8);
}
inline bool read(BucketReader& r, InputRecord& s) {
    if (r.readVarint() != 0x7E1Du) return false;
    s.entityId = static_cast<int32_t>(r.readBits(8));
    s.lod = static_cast<uint8_t>(r.readBits(4));
    s.state = static_cast<uint16_t>(r.readBits(4));
    s.team = static_cast<uint64_t>(r.readBits(32));
    s.velX = r.readFloat(-1024.0f, 1024.0f, 18);
    s.ping = static_cast<int32_t>(r.readBits(16));
    s.velY = r.readFloat(-1024.0f, 1024.0f, 18);
    s.armor = static_cast<int32_t>(r.readBits(32));
    s.weapon = static_cast<uint16_t>(r.readBits(8));
    return !r.bad();
}

// EpochVec: 3-component vector helpers.
struct EpochVec { float x, y, z; };
inline EpochVec operator+(EpochVec a, EpochVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EpochVec operator-(EpochVec a, EpochVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EpochVec operator*(EpochVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EpochVec a, EpochVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EpochVec cross(EpochVec a, EpochVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EpochVec a) { return std::sqrt(dot(a, a)); }
inline EpochVec normalize(EpochVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : EpochVec{0, 0, 0}; }
inline EpochVec lerp(EpochVec a, EpochVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashShardMix(const void* data, size_t n, uint32_t seed = 0x69308AB7u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7FE2D773u; k = (k << 16) | (k >> 16); k *= 0xFEAFFA89u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xCAC47723u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7FE2D773u; t = (t << 16) | (t >> 16); t *= 0xFEAFFA89u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LayerHeapMt: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class LayerHeapMt {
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
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

} // namespace ath::net
