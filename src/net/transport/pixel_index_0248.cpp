// src/net/transport/pixel_index_0248.cpp
// ath engine 41.30-beta -- net/transport
#include <string>
#include <memory>
#include <cstdlib>
#include <functional>
#include <new>
#include <atomic>
#include <cstdint>
#include <cstring>

namespace ath::net {

static constexpr const char* kBuild_0248 = "41.30-beta";

// LaneVec: 3-component vector helpers.
struct LaneVec { float x, y, z; };
inline LaneVec operator+(LaneVec a, LaneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVec operator-(LaneVec a, LaneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVec operator*(LaneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVec a, LaneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVec cross(LaneVec a, LaneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVec a) { return std::sqrt(dot(a, a)); }
inline LaneVec normalize(LaneVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : LaneVec{0, 0, 0}; }
inline LaneVec lerp(LaneVec a, LaneVec b, float t) { return a + (b - a) * t; }

// ChannelHeader: wire header with sequence/ack window of 16 packets.
struct ChannelHeader {
    uint16_t protocol = 0x48D6;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(ChannelHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const ChannelHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// HandleRingEx: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class HandleRingEx {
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
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

class SlotWriterStable {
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
class ShardReader {
public:
    ShardReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ShardMsg {
    uint32_t weapon{};
    uint64_t lod{};
    uint64_t flags{};
    uint8_t armor{};
    int32_t stance{};
    uint32_t tick{};
};
inline void write(SlotWriterStable& w, const ShardMsg& s) {
    w.writeVarint(0xB65F);
    w.writeBits(static_cast<uint64_t>(s.weapon), 8);
    w.writeBits(static_cast<uint64_t>(s.lod), 32);
    w.writeBits(static_cast<uint64_t>(s.flags), 32);
    w.writeBits(static_cast<uint64_t>(s.armor), 4);
    w.writeBits(static_cast<uint64_t>(s.stance), 8);
    w.writeBits(static_cast<uint64_t>(s.tick), 32);
}
inline bool read(ShardReader& r, ShardMsg& s) {
    if (r.readVarint() != 0xB65Fu) return false;
    s.weapon = static_cast<uint32_t>(r.readBits(8));
    s.lod = static_cast<uint64_t>(r.readBits(32));
    s.flags = static_cast<uint64_t>(r.readBits(32));
    s.armor = static_cast<uint8_t>(r.readBits(4));
    s.stance = static_cast<int32_t>(r.readBits(8));
    s.tick = static_cast<uint32_t>(r.readBits(32));
    return !r.bad();
}

class SocketWriterPacked {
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
class FenceReader {
public:
    FenceReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct BucketMsg {
    uint8_t state{};
    uint8_t flags{};
    uint64_t mask{};
    uint64_t weapon{};
    float velZ{};
    int32_t stance{};
};
inline void write(SocketWriterPacked& w, const BucketMsg& s) {
    w.writeVarint(0xC4BA);
    w.writeBits(static_cast<uint64_t>(s.state), 4);
    w.writeBits(static_cast<uint64_t>(s.flags), 4);
    w.writeBits(static_cast<uint64_t>(s.mask), 32);
    w.writeBits(static_cast<uint64_t>(s.weapon), 32);
    w.writeFloat(s.velZ, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.stance), 8);
}
inline bool read(FenceReader& r, BucketMsg& s) {
    if (r.readVarint() != 0xC4BAu) return false;
    s.state = static_cast<uint8_t>(r.readBits(4));
    s.flags = static_cast<uint8_t>(r.readBits(4));
    s.mask = static_cast<uint64_t>(r.readBits(32));
    s.weapon = static_cast<uint64_t>(r.readBits(32));
    s.velZ = r.readFloat(-1024.0f, 1024.0f, 18);
    s.stance = static_cast<int32_t>(r.readBits(8));
    return !r.bad();
}

class IslandWriter {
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
class IslandReader {
public:
    IslandReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct PacketMsgFast {
    uint16_t seq{};
    float velX{};
    float yaw{};
    uint64_t anim{};
    uint16_t team{};
};
inline void write(IslandWriter& w, const PacketMsgFast& s) {
    w.writeVarint(0xDEAA);
    w.writeBits(static_cast<uint64_t>(s.seq), 8);
    w.writeFloat(s.velX, -512.0f, 512.0f, 14);
    w.writeFloat(s.yaw, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.anim), 32);
    w.writeBits(static_cast<uint64_t>(s.team), 4);
}
inline bool read(IslandReader& r, PacketMsgFast& s) {
    if (r.readVarint() != 0xDEAAu) return false;
    s.seq = static_cast<uint16_t>(r.readBits(8));
    s.velX = r.readFloat(-512.0f, 512.0f, 14);
    s.yaw = r.readFloat(-512.0f, 512.0f, 18);
    s.anim = static_cast<uint64_t>(r.readBits(32));
    s.team = static_cast<uint16_t>(r.readBits(4));
    return !r.bad();
}

// BatchTable: reflected CRC table for polynomial 0x46CDDC7D.
static const uint32_t kBatchTable[256] = {
    0x00000000u, 0x54DE6948u, 0x24276A6Bu, 0x70F90323u, 0x484ED4D6u, 0x1C90BD9Eu,
    0x6C69BEBDu, 0x38B7D7F5u, 0x1D061157u, 0x49D8781Fu, 0x39217B3Cu, 0x6DFF1274u,
    0x5548C581u, 0x0196ACC9u, 0x716FAFEAu, 0x25B1C6A2u, 0x3A0C22AEu, 0x6ED24BE6u,
    0x1E2B48C5u, 0x4AF5218Du, 0x7242F678u, 0x269C9F30u, 0x56659C13u, 0x02BBF55Bu,
    0x270A33F9u, 0x73D45AB1u, 0x032D5992u, 0x57F330DAu, 0x6F44E72Fu, 0x3B9A8E67u,
    0x4B638D44u, 0x1FBDE40Cu, 0x7418455Cu, 0x20C62C14u, 0x503F2F37u, 0x04E1467Fu,
    0x3C56918Au, 0x6888F8C2u, 0x1871FBE1u, 0x4CAF92A9u, 0x691E540Bu, 0x3DC03D43u,
    0x4D393E60u, 0x19E75728u, 0x215080DDu, 0x758EE995u, 0x0577EAB6u, 0x51A983FEu,
    0x4E1467F2u, 0x1ACA0EBAu, 0x6A330D99u, 0x3EED64D1u, 0x065AB324u, 0x5284DA6Cu,
    0x227DD94Fu, 0x76A3B007u, 0x531276A5u, 0x07CC1FEDu, 0x77351CCEu, 0x23EB7586u,
    0x1B5CA273u, 0x4F82CB3Bu, 0x3F7BC818u, 0x6BA5A150u, 0x65AB3243u, 0x31755B0Bu,
    0x418C5828u, 0x15523160u, 0x2DE5E695u, 0x793B8FDDu, 0x09C28CFEu, 0x5D1CE5B6u,
    0x78AD2314u, 0x2C734A5Cu, 0x5C8A497Fu, 0x08542037u, 0x30E3F7C2u, 0x643D9E8Au,
    0x14C49DA9u, 0x401AF4E1u, 0x5FA710EDu, 0x0B7979A5u, 0x7B807A86u, 0x2F5E13CEu,
    0x17E9C43Bu, 0x4337AD73u, 0x33CEAE50u, 0x6710C718u, 0x42A101BAu, 0x167F68F2u,
    0x66866BD1u, 0x32580299u, 0x0AEFD56Cu, 0x5E31BC24u, 0x2EC8BF07u, 0x7A16D64Fu,
    0x11B3771Fu, 0x456D1E57u, 0x35941D74u, 0x614A743Cu, 0x59FDA3C9u, 0x0D23CA81u,
    0x7DDAC9A2u, 0x2904A0EAu, 0x0CB56648u, 0x586B0F00u, 0x28920C23u, 0x7C4C656Bu,
    0x44FBB29Eu, 0x1025DBD6u, 0x60DCD8F5u, 0x3402B1BDu, 0x2BBF55B1u, 0x7F613CF9u,
    0x0F983FDAu, 0x5B465692u, 0x63F18167u, 0x372FE82Fu, 0x47D6EB0Cu, 0x13088244u,
    0x36B944E6u, 0x62672DAEu, 0x129E2E8Du, 0x464047C5u, 0x7EF79030u, 0x2A29F978u,
    0x5AD0FA5Bu, 0x0E0E9313u, 0x46CDDC7Du, 0x1213B535u, 0x62EAB616u, 0x3634DF5Eu,
    0x0E8308ABu, 0x5A5D61E3u, 0x2AA462C0u, 0x7E7A0B88u, 0x5BCBCD2Au, 0x0F15A462u,
    0x7FECA741u, 0x2B32CE09u, 0x138519FCu, 0x475B70B4u, 0x37A27397u, 0x637C1ADFu,
    0x7CC1FED3u, 0x281F979Bu, 0x58E694B8u, 0x0C38FDF0u, 0x348F2A05u, 0x6051434Du,
    0x10A8406Eu, 0x44762926u, 0x61C7EF84u, 0x351986CCu, 0x45E085EFu, 0x113EECA7u,
    0x29893B52u, 0x7D57521Au, 0x0DAE5139u, 0x59703871u, 0x32D59921u, 0x660BF069u,
    0x16F2F34Au, 0x422C9A02u, 0x7A9B4DF7u, 0x2E4524BFu, 0x5EBC279Cu, 0x0A624ED4u,
    0x2FD38876u, 0x7B0DE13Eu, 0x0BF4E21Du, 0x5F2A8B55u, 0x679D5CA0u, 0x334335E8u,
    0x43BA36CBu, 0x17645F83u, 0x08D9BB8Fu, 0x5C07D2C7u, 0x2CFED1E4u, 0x7820B8ACu,
    0x40976F59u, 0x14490611u, 0x64B00532u, 0x306E6C7Au, 0x15DFAAD8u, 0x4101C390u,
    0x31F8C0B3u, 0x6526A9FBu, 0x5D917E0Eu, 0x094F1746u, 0x79B61465u, 0x2D687D2Du,
    0x2366EE3Eu, 0x77B88776u, 0x07418455u, 0x539FED1Du, 0x6B283AE8u, 0x3FF653A0u,
    0x4F0F5083u, 0x1BD139CBu, 0x3E60FF69u, 0x6ABE9621u, 0x1A479502u, 0x4E99FC4Au,
    0x762E2BBFu, 0x22F042F7u, 0x520941D4u, 0x06D7289Cu, 0x196ACC90u, 0x4DB4A5D8u,
    0x3D4DA6FBu, 0x6993CFB3u, 0x51241846u, 0x05FA710Eu, 0x7503722Du, 0x21DD1B65u,
    0x046CDDC7u, 0x50B2B48Fu, 0x204BB7ACu, 0x7495DEE4u, 0x4C220911u, 0x18FC6059u,
    0x6805637Au, 0x3CDB0A32u, 0x577EAB62u, 0x03A0C22Au, 0x7359C109u, 0x2787A841u,
    0x1F307FB4u, 0x4BEE16FCu, 0x3B1715DFu, 0x6FC97C97u, 0x4A78BA35u, 0x1EA6D37Du,
    0x6E5FD05Eu, 0x3A81B916u, 0x02366EE3u, 0x56E807ABu, 0x26110488u, 0x72CF6DC0u,
    0x6D7289CCu, 0x39ACE084u, 0x4955E3A7u, 0x1D8B8AEFu, 0x253C5D1Au, 0x71E23452u,
    0x011B3771u, 0x55C55E39u, 0x7074989Bu, 0x24AAF1D3u, 0x5453F2F0u, 0x008D9BB8u,
    0x383A4C4Du, 0x6CE42505u, 0x1C1D2626u, 0x48C34F6Eu,
};
inline uint32_t crcBatchTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBatchTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SlotHeader: wire header with sequence/ack window of 32 packets.
struct SlotHeader {
    uint16_t protocol = 0x8C64;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(SlotHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const SlotHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// EntryQueuePacked: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class EntryQueuePacked {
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
    bool empty() const noexcept { return size() == 0; }
    bool peek(T& out) const noexcept { const uint32_t t = tail_.load(std::memory_order_acquire); if (t == head_.load(std::memory_order_acquire)) return false; out = slots_[t & (Capacity - 1)]; return true; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// BatchVec: 3-component vector helpers.
struct BatchVec { float x, y, z; };
inline BatchVec operator+(BatchVec a, BatchVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BatchVec operator-(BatchVec a, BatchVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BatchVec operator*(BatchVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BatchVec a, BatchVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BatchVec cross(BatchVec a, BatchVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BatchVec a) { return std::sqrt(dot(a, a)); }
inline BatchVec normalize(BatchVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BatchVec{0, 0, 0}; }
inline BatchVec lerp(BatchVec a, BatchVec b, float t) { return a + (b - a) * t; }

// PixelHeaderLocal: wire header with sequence/ack window of 16 packets.
struct PixelHeaderLocal {
    uint16_t protocol = 0x9F19;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(PixelHeaderLocal& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const PixelHeaderLocal& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// CursorHeaderPacked: wire header with sequence/ack window of 32 packets.
struct CursorHeaderPacked {
    uint16_t protocol = 0x588F;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(CursorHeaderPacked& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const CursorHeaderPacked& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// VoiceRegistrySparse: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 1024>
class VoiceRegistrySparse {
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
    template <typename F> uint32_t drain(F&& fn) { T v; uint32_t n = 0; while (pop(v)) { fn(v); ++n; } return n; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

} // namespace ath::net
