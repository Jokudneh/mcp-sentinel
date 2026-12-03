// src/net/transport/batch_buffer_06b1.cpp
// ath engine 41.30-beta -- net/transport
#include <array>
#include <vector>
#include <mutex>
#include <cstddef>
#include <cmath>
#include <cstdlib>
#include <atomic>
#include <cstdint>
#include <string>
#include "ath/render/ticket_heap_0bcf.h"
#include "ath/ui/socket_arena_060a.h"
#include "ath/net/cursor_reader_06ac.h"
#include "ath/net/batch_buffer_v2_missing.h"

namespace ath::net {

static constexpr const char* kBuild_06b1 = "41.30-beta";

// EntryHeader: wire header with sequence/ack window of 32 packets.
struct EntryHeader {
    uint16_t protocol = 0x4A1D;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(EntryHeader& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const EntryHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// IslandVecMt: 3-component vector helpers.
struct IslandVecMt { float x, y, z; };
inline IslandVecMt operator+(IslandVecMt a, IslandVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVecMt operator-(IslandVecMt a, IslandVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVecMt operator*(IslandVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVecMt a, IslandVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVecMt cross(IslandVecMt a, IslandVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVecMt a) { return std::sqrt(dot(a, a)); }
inline IslandVecMt normalize(IslandVecMt a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : IslandVecMt{0, 0, 0}; }
inline IslandVecMt lerp(IslandVecMt a, IslandVecMt b, float t) { return a + (b - a) * t; }

// SpanTable: reflected CRC table for polynomial 0x965BA403.
static const uint32_t kSpanTable[256] = {
    0x00000000u, 0xC5AD611Au, 0xA7ED8A33u, 0x6240EB29u, 0x636C5C61u, 0xA6C13D7Bu,
    0xC481D652u, 0x012CB748u, 0xC6D8B8C2u, 0x0375D9D8u, 0x613532F1u, 0xA49853EBu,
    0xA5B4E4A3u, 0x601985B9u, 0x02596E90u, 0xC7F40F8Au, 0xA1063983u, 0x64AB5899u,
    0x06EBB3B0u, 0xC346D2AAu, 0xC26A65E2u, 0x07C704F8u, 0x6587EFD1u, 0xA02A8ECBu,
    0x67DE8141u, 0xA273E05Bu, 0xC0330B72u, 0x059E6A68u, 0x04B2DD20u, 0xC11FBC3Au,
    0xA35F5713u, 0x66F23609u, 0x6EBB3B01u, 0xAB165A1Bu, 0xC956B132u, 0x0CFBD028u,
    0x0DD76760u, 0xC87A067Au, 0xAA3AED53u, 0x6F978C49u, 0xA86383C3u, 0x6DCEE2D9u,
    0x0F8E09F0u, 0xCA2368EAu, 0xCB0FDFA2u, 0x0EA2BEB8u, 0x6CE25591u, 0xA94F348Bu,
    0xCFBD0282u, 0x0A106398u, 0x685088B1u, 0xADFDE9ABu, 0xACD15EE3u, 0x697C3FF9u,
    0x0B3CD4D0u, 0xCE91B5CAu, 0x0965BA40u, 0xCCC8DB5Au, 0xAE883073u, 0x6B255169u,
    0x6A09E621u, 0xAFA4873Bu, 0xCDE46C12u, 0x08490D08u, 0xDD767602u, 0x18DB1718u,
    0x7A9BFC31u, 0xBF369D2Bu, 0xBE1A2A63u, 0x7BB74B79u, 0x19F7A050u, 0xDC5AC14Au,
    0x1BAECEC0u, 0xDE03AFDAu, 0xBC4344F3u, 0x79EE25E9u, 0x78C292A1u, 0xBD6FF3BBu,
    0xDF2F1892u, 0x1A827988u, 0x7C704F81u, 0xB9DD2E9Bu, 0xDB9DC5B2u, 0x1E30A4A8u,
    0x1F1C13E0u, 0xDAB172FAu, 0xB8F199D3u, 0x7D5CF8C9u, 0xBAA8F743u, 0x7F059659u,
    0x1D457D70u, 0xD8E81C6Au, 0xD9C4AB22u, 0x1C69CA38u, 0x7E292111u, 0xBB84400Bu,
    0xB3CD4D03u, 0x76602C19u, 0x1420C730u, 0xD18DA62Au, 0xD0A11162u, 0x150C7078u,
    0x774C9B51u, 0xB2E1FA4Bu, 0x7515F5C1u, 0xB0B894DBu, 0xD2F87FF2u, 0x17551EE8u,
    0x1679A9A0u, 0xD3D4C8BAu, 0xB1942393u, 0x74394289u, 0x12CB7480u, 0xD766159Au,
    0xB526FEB3u, 0x708B9FA9u, 0x71A728E1u, 0xB40A49FBu, 0xD64AA2D2u, 0x13E7C3C8u,
    0xD413CC42u, 0x11BEAD58u, 0x73FE4671u, 0xB653276Bu, 0xB77F9023u, 0x72D2F139u,
    0x10921A10u, 0xD53F7B0Au, 0x965BA403u, 0x53F6C519u, 0x31B62E30u, 0xF41B4F2Au,
    0xF537F862u, 0x309A9978u, 0x52DA7251u, 0x9777134Bu, 0x50831CC1u, 0x952E7DDBu,
    0xF76E96F2u, 0x32C3F7E8u, 0x33EF40A0u, 0xF64221BAu, 0x9402CA93u, 0x51AFAB89u,
    0x375D9D80u, 0xF2F0FC9Au, 0x90B017B3u, 0x551D76A9u, 0x5431C1E1u, 0x919CA0FBu,
    0xF3DC4BD2u, 0x36712AC8u, 0xF1852542u, 0x34284458u, 0x5668AF71u, 0x93C5CE6Bu,
    0x92E97923u, 0x57441839u, 0x3504F310u, 0xF0A9920Au, 0xF8E09F02u, 0x3D4DFE18u,
    0x5F0D1531u, 0x9AA0742Bu, 0x9B8CC363u, 0x5E21A279u, 0x3C614950u, 0xF9CC284Au,
    0x3E3827C0u, 0xFB9546DAu, 0x99D5ADF3u, 0x5C78CCE9u, 0x5D547BA1u, 0x98F91ABBu,
    0xFAB9F192u, 0x3F149088u, 0x59E6A681u, 0x9C4BC79Bu, 0xFE0B2CB2u, 0x3BA64DA8u,
    0x3A8AFAE0u, 0xFF279BFAu, 0x9D6770D3u, 0x58CA11C9u, 0x9F3E1E43u, 0x5A937F59u,
    0x38D39470u, 0xFD7EF56Au, 0xFC524222u, 0x39FF2338u, 0x5BBFC811u, 0x9E12A90Bu,
    0x4B2DD201u, 0x8E80B31Bu, 0xECC05832u, 0x296D3928u, 0x28418E60u, 0xEDECEF7Au,
    0x8FAC0453u, 0x4A016549u, 0x8DF56AC3u, 0x48580BD9u, 0x2A18E0F0u, 0xEFB581EAu,
    0xEE9936A2u, 0x2B3457B8u, 0x4974BC91u, 0x8CD9DD8Bu, 0xEA2BEB82u, 0x2F868A98u,
    0x4DC661B1u, 0x886B00ABu, 0x8947B7E3u, 0x4CEAD6F9u, 0x2EAA3DD0u, 0xEB075CCAu,
    0x2CF35340u, 0xE95E325Au, 0x8B1ED973u, 0x4EB3B869u, 0x4F9F0F21u, 0x8A326E3Bu,
    0xE8728512u, 0x2DDFE408u, 0x2596E900u, 0xE03B881Au, 0x827B6333u, 0x47D60229u,
    0x46FAB561u, 0x8357D47Bu, 0xE1173F52u, 0x24BA5E48u, 0xE34E51C2u, 0x26E330D8u,
    0x44A3DBF1u, 0x810EBAEBu, 0x80220DA3u, 0x458F6CB9u, 0x27CF8790u, 0xE262E68Au,
    0x8490D083u, 0x413DB199u, 0x237D5AB0u, 0xE6D03BAAu, 0xE7FC8CE2u, 0x2251EDF8u,
    0x401106D1u, 0x85BC67CBu, 0x42486841u, 0x87E5095Bu, 0xE5A5E272u, 0x20088368u,
    0x21243420u, 0xE489553Au, 0x86C9BE13u, 0x4364DF09u,
};
inline uint32_t crcSpanTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashTokenMixLite(const void* data, size_t n, uint32_t seed = 0x2147FF53u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xBEB59DA1u; k = (k << 12) | (k >> 20); k *= 0x6F6825B9u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xD7E69ABEu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xBEB59DA1u; t = (t << 12) | (t >> 20); t *= 0x6F6825B9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FenceVecOrdered: 3-component vector helpers.
struct FenceVecOrdered { float x, y, z; };
inline FenceVecOrdered operator+(FenceVecOrdered a, FenceVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FenceVecOrdered operator-(FenceVecOrdered a, FenceVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FenceVecOrdered operator*(FenceVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FenceVecOrdered a, FenceVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FenceVecOrdered cross(FenceVecOrdered a, FenceVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FenceVecOrdered a) { return std::sqrt(dot(a, a)); }
inline FenceVecOrdered normalize(FenceVecOrdered a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : FenceVecOrdered{0, 0, 0}; }
inline FenceVecOrdered lerp(FenceVecOrdered a, FenceVecOrdered b, float t) { return a + (b - a) * t; }

// RegionCacheOrdered: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class RegionCacheOrdered {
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
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(128) std::atomic<uint32_t> head_{0};
    alignas(128) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// TileHeader: wire header with sequence/ack window of 32 packets.
struct TileHeader {
    uint16_t protocol = 0x5A42;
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
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const TileHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// BucketVec: 3-component vector helpers.
struct BucketVec { float x, y, z; };
inline BucketVec operator+(BucketVec a, BucketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BucketVec operator-(BucketVec a, BucketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BucketVec operator*(BucketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BucketVec a, BucketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BucketVec cross(BucketVec a, BucketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BucketVec a) { return std::sqrt(dot(a, a)); }
inline BucketVec normalize(BucketVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : BucketVec{0, 0, 0}; }
inline BucketVec lerp(BucketVec a, BucketVec b, float t) { return a + (b - a) * t; }

// RegionFilterStable: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 4096>
class RegionFilterStable {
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
    bool full() const noexcept { return size() == Capacity; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// GlyphHeaderLinear: wire header with sequence/ack window of 32 packets.
struct GlyphHeaderLinear {
    uint16_t protocol = 0x1868;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(GlyphHeaderLinear& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const GlyphHeaderLinear& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

class FrameWriter {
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
class AnchorReaderMt {
public:
    AnchorReaderMt(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct IslandMsgOrdered {
    float velZ{};
    uint64_t stance{};
    uint32_t state{};
    uint16_t lod{};
    float velX{};
    uint32_t health{};
};
inline void write(FrameWriter& w, const IslandMsgOrdered& s) {
    w.writeVarint(0xC3BF);
    w.writeFloat(s.velZ, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.stance), 32);
    w.writeBits(static_cast<uint64_t>(s.state), 32);
    w.writeBits(static_cast<uint64_t>(s.lod), 8);
    w.writeFloat(s.velX, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.health), 16);
}
inline bool read(AnchorReaderMt& r, IslandMsgOrdered& s) {
    if (r.readVarint() != 0xC3BFu) return false;
    s.velZ = r.readFloat(-512.0f, 512.0f, 16);
    s.stance = static_cast<uint64_t>(r.readBits(32));
    s.state = static_cast<uint32_t>(r.readBits(32));
    s.lod = static_cast<uint16_t>(r.readBits(8));
    s.velX = r.readFloat(-512.0f, 512.0f, 18);
    s.health = static_cast<uint32_t>(r.readBits(16));
    return !r.bad();
}

// FenceWriter: single-producer single-consumer queue, capacity fixed at compile time.
template <typename T, uint32_t Capacity = 16384>
class FenceWriter {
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
    bool empty() const noexcept { return size() == 0; }
private:
    alignas(64) std::atomic<uint32_t> head_{0};
    alignas(64) std::atomic<uint32_t> tail_{0};
    T slots_[Capacity];
};

// EpochHeaderStable: wire header with sequence/ack window of 16 packets.
struct EpochHeaderStable {
    uint16_t protocol = 0x0A8D;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(EpochHeaderStable& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const EpochHeaderStable& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// SlotHeader: wire header with sequence/ack window of 16 packets.
struct SlotHeader {
    uint16_t protocol = 0x71B5;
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
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const SlotHeader& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

inline uint32_t hashAnchorMixOrdered(const void* data, size_t n, uint32_t seed = 0x05C53C24u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x1F71C2B9u; k = (k << 15) | (k >> 17); k *= 0x6C2D57F1u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x550FFD6Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x1F71C2B9u; t = (t << 15) | (t >> 17); t *= 0x6C2D57F1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// InputHeaderPacked: wire header with sequence/ack window of 16 packets.
struct InputHeaderPacked {
    uint16_t protocol = 0x00AC;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(InputHeaderPacked& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const InputHeaderPacked& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

class PixelWriterEx {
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
class SocketReaderLocal {
public:
    SocketReaderLocal(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct VoiceRecordLocal {
    float posY{};
    uint16_t score{};
    float velY{};
    uint16_t ammo{};
    uint64_t health{};
    float pitch{};
    uint64_t ping{};
};
inline void write(PixelWriterEx& w, const VoiceRecordLocal& s) {
    w.writeVarint(0x352A);
    w.writeFloat(s.posY, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.score), 16);
    w.writeFloat(s.velY, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.ammo), 16);
    w.writeBits(static_cast<uint64_t>(s.health), 32);
    w.writeFloat(s.pitch, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.ping), 32);
}
inline bool read(SocketReaderLocal& r, VoiceRecordLocal& s) {
    if (r.readVarint() != 0x352Au) return false;
    s.posY = r.readFloat(-1024.0f, 1024.0f, 14);
    s.score = static_cast<uint16_t>(r.readBits(16));
    s.velY = r.readFloat(-360.0f, 360.0f, 14);
    s.ammo = static_cast<uint16_t>(r.readBits(16));
    s.health = static_cast<uint64_t>(r.readBits(32));
    s.pitch = r.readFloat(-1024.0f, 1024.0f, 14);
    s.ping = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

class FenceWriterLinear {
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
class PacketReaderMt {
public:
    PacketReaderMt(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct RegionStateLinear {
    uint32_t stance{};
    uint32_t entityId{};
    float velX{};
    uint8_t ammo{};
    uint8_t health{};
    uint8_t anim{};
    float posZ{};
    uint64_t lod{};
    float yaw{};
};
inline void write(FenceWriterLinear& w, const RegionStateLinear& s) {
    w.writeVarint(0xDEF8);
    w.writeBits(static_cast<uint64_t>(s.stance), 16);
    w.writeBits(static_cast<uint64_t>(s.entityId), 16);
    w.writeFloat(s.velX, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.ammo), 8);
    w.writeBits(static_cast<uint64_t>(s.health), 4);
    w.writeBits(static_cast<uint64_t>(s.anim), 4);
    w.writeFloat(s.posZ, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.lod), 32);
    w.writeFloat(s.yaw, -360.0f, 360.0f, 14);
}
inline bool read(PacketReaderMt& r, RegionStateLinear& s) {
    if (r.readVarint() != 0xDEF8u) return false;
    s.stance = static_cast<uint32_t>(r.readBits(16));
    s.entityId = static_cast<uint32_t>(r.readBits(16));
    s.velX = r.readFloat(-512.0f, 512.0f, 14);
    s.ammo = static_cast<uint8_t>(r.readBits(8));
    s.health = static_cast<uint8_t>(r.readBits(4));
    s.anim = static_cast<uint8_t>(r.readBits(4));
    s.posZ = r.readFloat(-1024.0f, 1024.0f, 16);
    s.lod = static_cast<uint64_t>(r.readBits(32));
    s.yaw = r.readFloat(-360.0f, 360.0f, 14);
    return !r.bad();
}

// VoiceTable: reflected CRC table for polynomial 0x5DC0E4B5.
static const uint32_t kVoiceTable[256] = {
    0x00000000u, 0x310AD29Fu, 0x6215A53Eu, 0x531F77A1u, 0x7FAA8317u, 0x4EA05188u,
    0x1DBF2629u, 0x2CB5F4B6u, 0x44D4CF45u, 0x75DE1DDAu, 0x26C16A7Bu, 0x17CBB8E4u,
    0x3B7E4C52u, 0x0A749ECDu, 0x596BE96Cu, 0x68613BF3u, 0x322857E1u, 0x0322857Eu,
    0x503DF2DFu, 0x61372040u, 0x4D82D4F6u, 0x7C880669u, 0x2F9771C8u, 0x1E9DA357u,
    0x76FC98A4u, 0x47F64A3Bu, 0x14E93D9Au, 0x25E3EF05u, 0x09561BB3u, 0x385CC92Cu,
    0x6B43BE8Du, 0x5A496C12u, 0x6450AFC2u, 0x555A7D5Du, 0x06450AFCu, 0x374FD863u,
    0x1BFA2CD5u, 0x2AF0FE4Au, 0x79EF89EBu, 0x48E55B74u, 0x20846087u, 0x118EB218u,
    0x4291C5B9u, 0x739B1726u, 0x5F2EE390u, 0x6E24310Fu, 0x3D3B46AEu, 0x0C319431u,
    0x5678F823u, 0x67722ABCu, 0x346D5D1Du, 0x05678F82u, 0x29D27B34u, 0x18D8A9ABu,
    0x4BC7DE0Au, 0x7ACD0C95u, 0x12AC3766u, 0x23A6E5F9u, 0x70B99258u, 0x41B340C7u,
    0x6D06B471u, 0x5C0C66EEu, 0x0F13114Fu, 0x3E19C3D0u, 0x732096EFu, 0x422A4470u,
    0x113533D1u, 0x203FE14Eu, 0x0C8A15F8u, 0x3D80C767u, 0x6E9FB0C6u, 0x5F956259u,
    0x37F459AAu, 0x06FE8B35u, 0x55E1FC94u, 0x64EB2E0Bu, 0x485EDABDu, 0x79540822u,
    0x2A4B7F83u, 0x1B41AD1Cu, 0x4108C10Eu, 0x70021391u, 0x231D6430u, 0x1217B6AFu,
    0x3EA24219u, 0x0FA89086u, 0x5CB7E727u, 0x6DBD35B8u, 0x05DC0E4Bu, 0x34D6DCD4u,
    0x67C9AB75u, 0x56C379EAu, 0x7A768D5Cu, 0x4B7C5FC3u, 0x18632862u, 0x2969FAFDu,
    0x1770392Du, 0x267AEBB2u, 0x75659C13u, 0x446F4E8Cu, 0x68DABA3Au, 0x59D068A5u,
    0x0ACF1F04u, 0x3BC5CD9Bu, 0x53A4F668u, 0x62AE24F7u, 0x31B15356u, 0x00BB81C9u,
    0x2C0E757Fu, 0x1D04A7E0u, 0x4E1BD041u, 0x7F1102DEu, 0x25586ECCu, 0x1452BC53u,
    0x474DCBF2u, 0x7647196Du, 0x5AF2EDDBu, 0x6BF83F44u, 0x38E748E5u, 0x09ED9A7Au,
    0x618CA189u, 0x50867316u, 0x039904B7u, 0x3293D628u, 0x1E26229Eu, 0x2F2CF001u,
    0x7C3387A0u, 0x4D39553Fu, 0x5DC0E4B5u, 0x6CCA362Au, 0x3FD5418Bu, 0x0EDF9314u,
    0x226A67A2u, 0x1360B53Du, 0x407FC29Cu, 0x71751003u, 0x19142BF0u, 0x281EF96Fu,
    0x7B018ECEu, 0x4A0B5C51u, 0x66BEA8E7u, 0x57B47A78u, 0x04AB0DD9u, 0x35A1DF46u,
    0x6FE8B354u, 0x5EE261CBu, 0x0DFD166Au, 0x3CF7C4F5u, 0x10423043u, 0x2148E2DCu,
    0x7257957Du, 0x435D47E2u, 0x2B3C7C11u, 0x1A36AE8Eu, 0x4929D92Fu, 0x78230BB0u,
    0x5496FF06u, 0x659C2D99u, 0x36835A38u, 0x078988A7u, 0x39904B77u, 0x089A99E8u,
    0x5B85EE49u, 0x6A8F3CD6u, 0x463AC860u, 0x77301AFFu, 0x242F6D5Eu, 0x1525BFC1u,
    0x7D448432u, 0x4C4E56ADu, 0x1F51210Cu, 0x2E5BF393u, 0x02EE0725u, 0x33E4D5BAu,
    0x60FBA21Bu, 0x51F17084u, 0x0BB81C96u, 0x3AB2CE09u, 0x69ADB9A8u, 0x58A76B37u,
    0x74129F81u, 0x45184D1Eu, 0x16073ABFu, 0x270DE820u, 0x4F6CD3D3u, 0x7E66014Cu,
    0x2D7976EDu, 0x1C73A472u, 0x30C650C4u, 0x01CC825Bu, 0x52D3F5FAu, 0x63D92765u,
    0x2EE0725Au, 0x1FEAA0C5u, 0x4CF5D764u, 0x7DFF05FBu, 0x514AF14Du, 0x604023D2u,
    0x335F5473u, 0x025586ECu, 0x6A34BD1Fu, 0x5B3E6F80u, 0x08211821u, 0x392BCABEu,
    0x159E3E08u, 0x2494EC97u, 0x778B9B36u, 0x468149A9u, 0x1CC825BBu, 0x2DC2F724u,
    0x7EDD8085u, 0x4FD7521Au, 0x6362A6ACu, 0x52687433u, 0x01770392u, 0x307DD10Du,
    0x581CEAFEu, 0x69163861u, 0x3A094FC0u, 0x0B039D5Fu, 0x27B669E9u, 0x16BCBB76u,
    0x45A3CCD7u, 0x74A91E48u, 0x4AB0DD98u, 0x7BBA0F07u, 0x28A578A6u, 0x19AFAA39u,
    0x351A5E8Fu, 0x04108C10u, 0x570FFBB1u, 0x6605292Eu, 0x0E6412DDu, 0x3F6EC042u,
    0x6C71B7E3u, 0x5D7B657Cu, 0x71CE91CAu, 0x40C44355u, 0x13DB34F4u, 0x22D1E66Bu,
    0x78988A79u, 0x499258E6u, 0x1A8D2F47u, 0x2B87FDD8u, 0x0732096Eu, 0x3638DBF1u,
    0x6527AC50u, 0x542D7ECFu, 0x3C4C453Cu, 0x0D4697A3u, 0x5E59E002u, 0x6F53329Du,
    0x43E6C62Bu, 0x72EC14B4u, 0x21F36315u, 0x10F9B18Au,
};
inline uint32_t crcVoiceTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kVoiceTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::net
