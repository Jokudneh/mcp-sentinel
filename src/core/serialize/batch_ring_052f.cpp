// src/core/serialize/batch_ring_052f.cpp
// ath engine 41.30-beta -- core/serialize
#include <mutex>
#include <cmath>
#include <algorithm>
#include <vector>
#include <atomic>
#include <cstdint>
#include <new>
#include <utility>
#include <memory>
#include "ath/ui/lane_filter_0e10.h"

namespace ath::core {

static constexpr const char* kBuild_052f = "41.30-beta";

inline uint32_t hashHandleMix(const void* data, size_t n, uint32_t seed = 0xE862A1BDu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x168CAC67u; k = (k << 16) | (k >> 16); k *= 0x5A13C467u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x357FCC0Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x168CAC67u; t = (t << 16) | (t >> 16); t *= 0x5A13C467u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

class PixelWriter {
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
class GlyphReaderFast {
public:
    GlyphReaderFast(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct VoiceRecordMt {
    float pitch{};
    float velY{};
    uint8_t anim{};
    uint64_t ping{};
    int32_t health{};
    int32_t ammo{};
};
inline void write(PixelWriter& w, const VoiceRecordMt& s) {
    w.writeVarint(0x86F9);
    w.writeFloat(s.pitch, -512.0f, 512.0f, 18);
    w.writeFloat(s.velY, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.anim), 4);
    w.writeBits(static_cast<uint64_t>(s.ping), 32);
    w.writeBits(static_cast<uint64_t>(s.health), 16);
    w.writeBits(static_cast<uint64_t>(s.ammo), 32);
}
inline bool read(GlyphReaderFast& r, VoiceRecordMt& s) {
    if (r.readVarint() != 0x86F9u) return false;
    s.pitch = r.readFloat(-512.0f, 512.0f, 18);
    s.velY = r.readFloat(-512.0f, 512.0f, 14);
    s.anim = static_cast<uint8_t>(r.readBits(4));
    s.ping = static_cast<uint64_t>(r.readBits(32));
    s.health = static_cast<int32_t>(r.readBits(16));
    s.ammo = static_cast<int32_t>(r.readBits(32));
    return !r.bad();
}

inline uint32_t hashAnchorMix(const void* data, size_t n, uint32_t seed = 0xE7F2B395u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x86EB4A17u; k = (k << 16) | (k >> 16); k *= 0xB12EE571u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x1226D6C9u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x86EB4A17u; t = (t << 16) | (t >> 16); t *= 0xB12EE571u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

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
class EntryReader {
public:
    EntryReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct SlotState {
    float posZ{};
    int32_t mask{};
    uint64_t anim{};
    float velY{};
    uint64_t seq{};
    uint32_t ping{};
};
inline void write(TicketWriter& w, const SlotState& s) {
    w.writeVarint(0x1908);
    w.writeFloat(s.posZ, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.mask), 8);
    w.writeBits(static_cast<uint64_t>(s.anim), 32);
    w.writeFloat(s.velY, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.seq), 32);
    w.writeBits(static_cast<uint64_t>(s.ping), 32);
}
inline bool read(EntryReader& r, SlotState& s) {
    if (r.readVarint() != 0x1908u) return false;
    s.posZ = r.readFloat(-1024.0f, 1024.0f, 14);
    s.mask = static_cast<int32_t>(r.readBits(8));
    s.anim = static_cast<uint64_t>(r.readBits(32));
    s.velY = r.readFloat(-512.0f, 512.0f, 18);
    s.seq = static_cast<uint64_t>(r.readBits(32));
    s.ping = static_cast<uint32_t>(r.readBits(32));
    return !r.bad();
}

enum class BoneState : uint16_t {
    Ready = 0,
    Dynamic = 1,
    Occluded = 2,
    Stalled = 3,
    Looping = 4,
    Draining = 10,
    Dirty = 24,
    Locked = 28,
    Sensor = 32,
    Awake = 18,
    Staged = 11,
    Closed = 22,
    Retired = 25,
    Corrected = 52,
    Interpolated = 14,
    Static = 60,
    Unique = 33,
    Ducked = 17,
    Visible = 19,
    Reliable = 20,
    None = 21,
    Streaming = 42,
    Culled = 23,
    Kinematic = 92,
    Evicted = 48,
    Acked = 26,
    Authoritative = 27,
    Idle = 29
};
inline const char* toString(BoneState v) {
    switch (v) {
        case BoneState::Ready: return "Ready";
        case BoneState::Dynamic: return "Dynamic";
        case BoneState::Occluded: return "Occluded";
        case BoneState::Stalled: return "Stalled";
        case BoneState::Looping: return "Looping";
        case BoneState::Draining: return "Draining";
        case BoneState::Dirty: return "Dirty";
        case BoneState::Locked: return "Locked";
        case BoneState::Sensor: return "Sensor";
        case BoneState::Awake: return "Awake";
        case BoneState::Staged: return "Staged";
        case BoneState::Closed: return "Closed";
        case BoneState::Retired: return "Retired";
        case BoneState::Corrected: return "Corrected";
        case BoneState::Interpolated: return "Interpolated";
        case BoneState::Static: return "Static";
        case BoneState::Unique: return "Unique";
        case BoneState::Ducked: return "Ducked";
        case BoneState::Visible: return "Visible";
        case BoneState::Reliable: return "Reliable";
        case BoneState::None: return "None";
        case BoneState::Streaming: return "Streaming";
        case BoneState::Culled: return "Culled";
        case BoneState::Kinematic: return "Kinematic";
        case BoneState::Evicted: return "Evicted";
        case BoneState::Acked: return "Acked";
        case BoneState::Authoritative: return "Authoritative";
        case BoneState::Idle: return "Idle";
    }
    return "?";
}

// ReplicaTable: reflected CRC table for polynomial 0x26973311.
static const uint32_t kReplicaTable[256] = {
    0x00000000u, 0x1413C7E9u, 0x28278FD2u, 0x3C34483Bu, 0x1D617987u, 0x0972BE6Eu,
    0x3546F655u, 0x215531BCu, 0x3AC2F30Eu, 0x2ED134E7u, 0x12E57CDCu, 0x06F6BB35u,
    0x27A38A89u, 0x33B04D60u, 0x0F84055Bu, 0x1B97C2B2u, 0x38AB803Fu, 0x2CB847D6u,
    0x108C0FEDu, 0x049FC804u, 0x25CAF9B8u, 0x31D93E51u, 0x0DED766Au, 0x19FEB183u,
    0x02697331u, 0x167AB4D8u, 0x2A4EFCE3u, 0x3E5D3B0Au, 0x1F080AB6u, 0x0B1BCD5Fu,
    0x372F8564u, 0x233C428Du, 0x3C79665Du, 0x286AA1B4u, 0x145EE98Fu, 0x004D2E66u,
    0x21181FDAu, 0x350BD833u, 0x093F9008u, 0x1D2C57E1u, 0x06BB9553u, 0x12A852BAu,
    0x2E9C1A81u, 0x3A8FDD68u, 0x1BDAECD4u, 0x0FC92B3Du, 0x33FD6306u, 0x27EEA4EFu,
    0x04D2E662u, 0x10C1218Bu, 0x2CF569B0u, 0x38E6AE59u, 0x19B39FE5u, 0x0DA0580Cu,
    0x31941037u, 0x2587D7DEu, 0x3E10156Cu, 0x2A03D285u, 0x16379ABEu, 0x02245D57u,
    0x23716CEBu, 0x3762AB02u, 0x0B56E339u, 0x1F4524D0u, 0x35DCAA99u, 0x21CF6D70u,
    0x1DFB254Bu, 0x09E8E2A2u, 0x28BDD31Eu, 0x3CAE14F7u, 0x009A5CCCu, 0x14899B25u,
    0x0F1E5997u, 0x1B0D9E7Eu, 0x2739D645u, 0x332A11ACu, 0x127F2010u, 0x066CE7F9u,
    0x3A58AFC2u, 0x2E4B682Bu, 0x0D772AA6u, 0x1964ED4Fu, 0x2550A574u, 0x3143629Du,
    0x10165321u, 0x040594C8u, 0x3831DCF3u, 0x2C221B1Au, 0x37B5D9A8u, 0x23A61E41u,
    0x1F92567Au, 0x0B819193u, 0x2AD4A02Fu, 0x3EC767C6u, 0x02F32FFDu, 0x16E0E814u,
    0x09A5CCC4u, 0x1DB60B2Du, 0x21824316u, 0x359184FFu, 0x14C4B543u, 0x00D772AAu,
    0x3CE33A91u, 0x28F0FD78u, 0x33673FCAu, 0x2774F823u, 0x1B40B018u, 0x0F5377F1u,
    0x2E06464Du, 0x3A1581A4u, 0x0621C99Fu, 0x12320E76u, 0x310E4CFBu, 0x251D8B12u,
    0x1929C329u, 0x0D3A04C0u, 0x2C6F357Cu, 0x387CF295u, 0x0448BAAEu, 0x105B7D47u,
    0x0BCCBFF5u, 0x1FDF781Cu, 0x23EB3027u, 0x37F8F7CEu, 0x16ADC672u, 0x02BE019Bu,
    0x3E8A49A0u, 0x2A998E49u, 0x26973311u, 0x3284F4F8u, 0x0EB0BCC3u, 0x1AA37B2Au,
    0x3BF64A96u, 0x2FE58D7Fu, 0x13D1C544u, 0x07C202ADu, 0x1C55C01Fu, 0x084607F6u,
    0x34724FCDu, 0x20618824u, 0x0134B998u, 0x15277E71u, 0x2913364Au, 0x3D00F1A3u,
    0x1E3CB32Eu, 0x0A2F74C7u, 0x361B3CFCu, 0x2208FB15u, 0x035DCAA9u, 0x174E0D40u,
    0x2B7A457Bu, 0x3F698292u, 0x24FE4020u, 0x30ED87C9u, 0x0CD9CFF2u, 0x18CA081Bu,
    0x399F39A7u, 0x2D8CFE4Eu, 0x11B8B675u, 0x05AB719Cu, 0x1AEE554Cu, 0x0EFD92A5u,
    0x32C9DA9Eu, 0x26DA1D77u, 0x078F2CCBu, 0x139CEB22u, 0x2FA8A319u, 0x3BBB64F0u,
    0x202CA642u, 0x343F61ABu, 0x080B2990u, 0x1C18EE79u, 0x3D4DDFC5u, 0x295E182Cu,
    0x156A5017u, 0x017997FEu, 0x2245D573u, 0x3656129Au, 0x0A625AA1u, 0x1E719D48u,
    0x3F24ACF4u, 0x2B376B1Du, 0x17032326u, 0x0310E4CFu, 0x1887267Du, 0x0C94E194u,
    0x30A0A9AFu, 0x24B36E46u, 0x05E65FFAu, 0x11F59813u, 0x2DC1D028u, 0x39D217C1u,
    0x134B9988u, 0x07585E61u, 0x3B6C165Au, 0x2F7FD1B3u, 0x0E2AE00Fu, 0x1A3927E6u,
    0x260D6FDDu, 0x321EA834u, 0x29896A86u, 0x3D9AAD6Fu, 0x01AEE554u, 0x15BD22BDu,
    0x34E81301u, 0x20FBD4E8u, 0x1CCF9CD3u, 0x08DC5B3Au, 0x2BE019B7u, 0x3FF3DE5Eu,
    0x03C79665u, 0x17D4518Cu, 0x36816030u, 0x2292A7D9u, 0x1EA6EFE2u, 0x0AB5280Bu,
    0x1122EAB9u, 0x05312D50u, 0x3905656Bu, 0x2D16A282u, 0x0C43933Eu, 0x185054D7u,
    0x24641CECu, 0x3077DB05u, 0x2F32FFD5u, 0x3B21383Cu, 0x07157007u, 0x1306B7EEu,
    0x32538652u, 0x264041BBu, 0x1A740980u, 0x0E67CE69u, 0x15F00CDBu, 0x01E3CB32u,
    0x3DD78309u, 0x29C444E0u, 0x0891755Cu, 0x1C82B2B5u, 0x20B6FA8Eu, 0x34A53D67u,
    0x17997FEAu, 0x038AB803u, 0x3FBEF038u, 0x2BAD37D1u, 0x0AF8066Du, 0x1EEBC184u,
    0x22DF89BFu, 0x36CC4E56u, 0x2D5B8CE4u, 0x39484B0Du, 0x057C0336u, 0x116FC4DFu,
    0x303AF563u, 0x2429328Au, 0x181D7AB1u, 0x0C0EBD58u,
};
inline uint32_t crcReplicaTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kReplicaTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashContactMixOrdered(const void* data, size_t n, uint32_t seed = 0xD08AF580u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB40DB3A1u; k = (k << 12) | (k >> 20); k *= 0xEFB25753u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x30C3A28Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB40DB3A1u; t = (t << 12) | (t >> 20); t *= 0xEFB25753u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SlotTableFast: reflected CRC table for polynomial 0x425EC7DF.
static const uint32_t kSlotTableFast[256] = {
    0x00000000u, 0x20A2A57Fu, 0x41454AFEu, 0x61E7EF81u, 0x06371A43u, 0x2695BF3Cu,
    0x477250BDu, 0x67D0F5C2u, 0x0C6E3486u, 0x2CCC91F9u, 0x4D2B7E78u, 0x6D89DB07u,
    0x0A592EC5u, 0x2AFB8BBAu, 0x4B1C643Bu, 0x6BBEC144u, 0x18DC690Cu, 0x387ECC73u,
    0x599923F2u, 0x793B868Du, 0x1EEB734Fu, 0x3E49D630u, 0x5FAE39B1u, 0x7F0C9CCEu,
    0x14B25D8Au, 0x3410F8F5u, 0x55F71774u, 0x7555B20Bu, 0x128547C9u, 0x3227E2B6u,
    0x53C00D37u, 0x7362A848u, 0x31B8D218u, 0x111A7767u, 0x70FD98E6u, 0x505F3D99u,
    0x378FC85Bu, 0x172D6D24u, 0x76CA82A5u, 0x566827DAu, 0x3DD6E69Eu, 0x1D7443E1u,
    0x7C93AC60u, 0x5C31091Fu, 0x3BE1FCDDu, 0x1B4359A2u, 0x7AA4B623u, 0x5A06135Cu,
    0x2964BB14u, 0x09C61E6Bu, 0x6821F1EAu, 0x48835495u, 0x2F53A157u, 0x0FF10428u,
    0x6E16EBA9u, 0x4EB44ED6u, 0x250A8F92u, 0x05A82AEDu, 0x644FC56Cu, 0x44ED6013u,
    0x233D95D1u, 0x039F30AEu, 0x6278DF2Fu, 0x42DA7A50u, 0x6371A430u, 0x43D3014Fu,
    0x2234EECEu, 0x02964BB1u, 0x6546BE73u, 0x45E41B0Cu, 0x2403F48Du, 0x04A151F2u,
    0x6F1F90B6u, 0x4FBD35C9u, 0x2E5ADA48u, 0x0EF87F37u, 0x69288AF5u, 0x498A2F8Au,
    0x286DC00Bu, 0x08CF6574u, 0x7BADCD3Cu, 0x5B0F6843u, 0x3AE887C2u, 0x1A4A22BDu,
    0x7D9AD77Fu, 0x5D387200u, 0x3CDF9D81u, 0x1C7D38FEu, 0x77C3F9BAu, 0x57615CC5u,
    0x3686B344u, 0x1624163Bu, 0x71F4E3F9u, 0x51564686u, 0x30B1A907u, 0x10130C78u,
    0x52C97628u, 0x726BD357u, 0x138C3CD6u, 0x332E99A9u, 0x54FE6C6Bu, 0x745CC914u,
    0x15BB2695u, 0x351983EAu, 0x5EA742AEu, 0x7E05E7D1u, 0x1FE20850u, 0x3F40AD2Fu,
    0x589058EDu, 0x7832FD92u, 0x19D51213u, 0x3977B76Cu, 0x4A151F24u, 0x6AB7BA5Bu,
    0x0B5055DAu, 0x2BF2F0A5u, 0x4C220567u, 0x6C80A018u, 0x0D674F99u, 0x2DC5EAE6u,
    0x467B2BA2u, 0x66D98EDDu, 0x073E615Cu, 0x279CC423u, 0x404C31E1u, 0x60EE949Eu,
    0x01097B1Fu, 0x21ABDE60u, 0x425EC7DFu, 0x62FC62A0u, 0x031B8D21u, 0x23B9285Eu,
    0x4469DD9Cu, 0x64CB78E3u, 0x052C9762u, 0x258E321Du, 0x4E30F359u, 0x6E925626u,
    0x0F75B9A7u, 0x2FD71CD8u, 0x4807E91Au, 0x68A54C65u, 0x0942A3E4u, 0x29E0069Bu,
    0x5A82AED3u, 0x7A200BACu, 0x1BC7E42Du, 0x3B654152u, 0x5CB5B490u, 0x7C1711EFu,
    0x1DF0FE6Eu, 0x3D525B11u, 0x56EC9A55u, 0x764E3F2Au, 0x17A9D0ABu, 0x370B75D4u,
    0x50DB8016u, 0x70792569u, 0x119ECAE8u, 0x313C6F97u, 0x73E615C7u, 0x5344B0B8u,
    0x32A35F39u, 0x1201FA46u, 0x75D10F84u, 0x5573AAFBu, 0x3494457Au, 0x1436E005u,
    0x7F882141u, 0x5F2A843Eu, 0x3ECD6BBFu, 0x1E6FCEC0u, 0x79BF3B02u, 0x591D9E7Du,
    0x38FA71FCu, 0x1858D483u, 0x6B3A7CCBu, 0x4B98D9B4u, 0x2A7F3635u, 0x0ADD934Au,
    0x6D0D6688u, 0x4DAFC3F7u, 0x2C482C76u, 0x0CEA8909u, 0x6754484Du, 0x47F6ED32u,
    0x261102B3u, 0x06B3A7CCu, 0x6163520Eu, 0x41C1F771u, 0x202618F0u, 0x0084BD8Fu,
    0x212F63EFu, 0x018DC690u, 0x606A2911u, 0x40C88C6Eu, 0x271879ACu, 0x07BADCD3u,
    0x665D3352u, 0x46FF962Du, 0x2D415769u, 0x0DE3F216u, 0x6C041D97u, 0x4CA6B8E8u,
    0x2B764D2Au, 0x0BD4E855u, 0x6A3307D4u, 0x4A91A2ABu, 0x39F30AE3u, 0x1951AF9Cu,
    0x78B6401Du, 0x5814E562u, 0x3FC410A0u, 0x1F66B5DFu, 0x7E815A5Eu, 0x5E23FF21u,
    0x359D3E65u, 0x153F9B1Au, 0x74D8749Bu, 0x547AD1E4u, 0x33AA2426u, 0x13088159u,
    0x72EF6ED8u, 0x524DCBA7u, 0x1097B1F7u, 0x30351488u, 0x51D2FB09u, 0x71705E76u,
    0x16A0ABB4u, 0x36020ECBu, 0x57E5E14Au, 0x77474435u, 0x1CF98571u, 0x3C5B200Eu,
    0x5DBCCF8Fu, 0x7D1E6AF0u, 0x1ACE9F32u, 0x3A6C3A4Du, 0x5B8BD5CCu, 0x7B2970B3u,
    0x084BD8FBu, 0x28E97D84u, 0x490E9205u, 0x69AC377Au, 0x0E7CC2B8u, 0x2EDE67C7u,
    0x4F398846u, 0x6F9B2D39u, 0x0425EC7Du, 0x24874902u, 0x4560A683u, 0x65C203FCu,
    0x0212F63Eu, 0x22B05341u, 0x4357BCC0u, 0x63F519BFu,
};
inline uint32_t crcSlotTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSlotTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

class EntryWriterDense {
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
class BoneReader {
public:
    BoneReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct BoneStateMt {
    uint32_t stance{};
    float posY{};
    uint8_t health{};
    float velZ{};
    float posZ{};
    uint64_t entityId{};
    float posX{};
    float pitch{};
    uint16_t armor{};
};
inline void write(EntryWriterDense& w, const BoneStateMt& s) {
    w.writeVarint(0xAA85);
    w.writeBits(static_cast<uint64_t>(s.stance), 16);
    w.writeFloat(s.posY, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.health), 4);
    w.writeFloat(s.velZ, -1024.0f, 1024.0f, 18);
    w.writeFloat(s.posZ, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.entityId), 32);
    w.writeFloat(s.posX, -512.0f, 512.0f, 16);
    w.writeFloat(s.pitch, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.armor), 4);
}
inline bool read(BoneReader& r, BoneStateMt& s) {
    if (r.readVarint() != 0xAA85u) return false;
    s.stance = static_cast<uint32_t>(r.readBits(16));
    s.posY = r.readFloat(-360.0f, 360.0f, 14);
    s.health = static_cast<uint8_t>(r.readBits(4));
    s.velZ = r.readFloat(-1024.0f, 1024.0f, 18);
    s.posZ = r.readFloat(-360.0f, 360.0f, 18);
    s.entityId = static_cast<uint64_t>(r.readBits(32));
    s.posX = r.readFloat(-512.0f, 512.0f, 16);
    s.pitch = r.readFloat(-1024.0f, 1024.0f, 18);
    s.armor = static_cast<uint16_t>(r.readBits(4));
    return !r.bad();
}

} // namespace ath::core
