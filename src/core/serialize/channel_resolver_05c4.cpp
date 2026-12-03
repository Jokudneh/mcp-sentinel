// src/core/serialize/channel_resolver_05c4.cpp
// ath engine 41.30-beta -- core/serialize
#include <string>
#include <mutex>
#include <vector>
#include <utility>
#include <thread>
#include <condition_variable>
#include <cstddef>
#include <algorithm>
#include <cstdint>
#include <functional>
#include "ath/ui/span_buffer_0c3f.h"

namespace ath::core {

static constexpr const char* kBuild_05c4 = "41.30-beta";

// LayerVecEx: 3-component vector helpers.
struct LayerVecEx { float x, y, z; };
inline LayerVecEx operator+(LayerVecEx a, LayerVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVecEx operator-(LayerVecEx a, LayerVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVecEx operator*(LayerVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVecEx a, LayerVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVecEx cross(LayerVecEx a, LayerVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVecEx a) { return std::sqrt(dot(a, a)); }
inline LayerVecEx normalize(LayerVecEx a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : LayerVecEx{0, 0, 0}; }
inline LayerVecEx lerp(LayerVecEx a, LayerVecEx b, float t) { return a + (b - a) * t; }

inline uint32_t hashGlyphMix(const void* data, size_t n, uint32_t seed = 0x062C7A6Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA630E857u; k = (k << 16) | (k >> 16); k *= 0x843B018Bu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x713B3DE0u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA630E857u; t = (t << 16) | (t >> 16); t *= 0x843B018Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

class TokenWriter {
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
class GlyphReaderSparse {
public:
    GlyphReaderSparse(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct SpanRecord {
    float pitch{};
    uint16_t stance{};
    uint8_t state{};
    int32_t mask{};
    int32_t weapon{};
    float velZ{};
};
inline void write(TokenWriter& w, const SpanRecord& s) {
    w.writeVarint(0xF780);
    w.writeFloat(s.pitch, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.stance), 8);
    w.writeBits(static_cast<uint64_t>(s.state), 4);
    w.writeBits(static_cast<uint64_t>(s.mask), 16);
    w.writeBits(static_cast<uint64_t>(s.weapon), 32);
    w.writeFloat(s.velZ, -1024.0f, 1024.0f, 14);
}
inline bool read(GlyphReaderSparse& r, SpanRecord& s) {
    if (r.readVarint() != 0xF780u) return false;
    s.pitch = r.readFloat(-512.0f, 512.0f, 16);
    s.stance = static_cast<uint16_t>(r.readBits(8));
    s.state = static_cast<uint8_t>(r.readBits(4));
    s.mask = static_cast<int32_t>(r.readBits(16));
    s.weapon = static_cast<int32_t>(r.readBits(32));
    s.velZ = r.readFloat(-1024.0f, 1024.0f, 14);
    return !r.bad();
}

// IslandTableLocal: reflected CRC table for polynomial 0x43BD9E31.
static const uint32_t kIslandTableLocal[256] = {
    0x00000000u, 0x0FD80B90u, 0x1FB01720u, 0x10681CB0u, 0x3F602E40u, 0x30B825D0u,
    0x20D03960u, 0x2F0832F0u, 0x7EC05C80u, 0x71185710u, 0x61704BA0u, 0x6EA84030u,
    0x41A072C0u, 0x4E787950u, 0x5E1065E0u, 0x51C86E70u, 0x7AFB8563u, 0x75238EF3u,
    0x654B9243u, 0x6A9399D3u, 0x459BAB23u, 0x4A43A0B3u, 0x5A2BBC03u, 0x55F3B793u,
    0x043BD9E3u, 0x0BE3D273u, 0x1B8BCEC3u, 0x1453C553u, 0x3B5BF7A3u, 0x3483FC33u,
    0x24EBE083u, 0x2B33EB13u, 0x728C36A5u, 0x7D543D35u, 0x6D3C2185u, 0x62E42A15u,
    0x4DEC18E5u, 0x42341375u, 0x525C0FC5u, 0x5D840455u, 0x0C4C6A25u, 0x039461B5u,
    0x13FC7D05u, 0x1C247695u, 0x332C4465u, 0x3CF44FF5u, 0x2C9C5345u, 0x234458D5u,
    0x0877B3C6u, 0x07AFB856u, 0x17C7A4E6u, 0x181FAF76u, 0x37179D86u, 0x38CF9616u,
    0x28A78AA6u, 0x277F8136u, 0x76B7EF46u, 0x796FE4D6u, 0x6907F866u, 0x66DFF3F6u,
    0x49D7C106u, 0x460FCA96u, 0x5667D626u, 0x59BFDDB6u, 0x62635129u, 0x6DBB5AB9u,
    0x7DD34609u, 0x720B4D99u, 0x5D037F69u, 0x52DB74F9u, 0x42B36849u, 0x4D6B63D9u,
    0x1CA30DA9u, 0x137B0639u, 0x03131A89u, 0x0CCB1119u, 0x23C323E9u, 0x2C1B2879u,
    0x3C7334C9u, 0x33AB3F59u, 0x1898D44Au, 0x1740DFDAu, 0x0728C36Au, 0x08F0C8FAu,
    0x27F8FA0Au, 0x2820F19Au, 0x3848ED2Au, 0x3790E6BAu, 0x665888CAu, 0x6980835Au,
    0x79E89FEAu, 0x7630947Au, 0x5938A68Au, 0x56E0AD1Au, 0x4688B1AAu, 0x4950BA3Au,
    0x10EF678Cu, 0x1F376C1Cu, 0x0F5F70ACu, 0x00877B3Cu, 0x2F8F49CCu, 0x2057425Cu,
    0x303F5EECu, 0x3FE7557Cu, 0x6E2F3B0Cu, 0x61F7309Cu, 0x719F2C2Cu, 0x7E4727BCu,
    0x514F154Cu, 0x5E971EDCu, 0x4EFF026Cu, 0x412709FCu, 0x6A14E2EFu, 0x65CCE97Fu,
    0x75A4F5CFu, 0x7A7CFE5Fu, 0x5574CCAFu, 0x5AACC73Fu, 0x4AC4DB8Fu, 0x451CD01Fu,
    0x14D4BE6Fu, 0x1B0CB5FFu, 0x0B64A94Fu, 0x04BCA2DFu, 0x2BB4902Fu, 0x246C9BBFu,
    0x3404870Fu, 0x3BDC8C9Fu, 0x43BD9E31u, 0x4C6595A1u, 0x5C0D8911u, 0x53D58281u,
    0x7CDDB071u, 0x7305BBE1u, 0x636DA751u, 0x6CB5ACC1u, 0x3D7DC2B1u, 0x32A5C921u,
    0x22CDD591u, 0x2D15DE01u, 0x021DECF1u, 0x0DC5E761u, 0x1DADFBD1u, 0x1275F041u,
    0x39461B52u, 0x369E10C2u, 0x26F60C72u, 0x292E07E2u, 0x06263512u, 0x09FE3E82u,
    0x19962232u, 0x164E29A2u, 0x478647D2u, 0x485E4C42u, 0x583650F2u, 0x57EE5B62u,
    0x78E66992u, 0x773E6202u, 0x67567EB2u, 0x688E7522u, 0x3131A894u, 0x3EE9A304u,
    0x2E81BFB4u, 0x2159B424u, 0x0E5186D4u, 0x01898D44u, 0x11E191F4u, 0x1E399A64u,
    0x4FF1F414u, 0x4029FF84u, 0x5041E334u, 0x5F99E8A4u, 0x7091DA54u, 0x7F49D1C4u,
    0x6F21CD74u, 0x60F9C6E4u, 0x4BCA2DF7u, 0x44122667u, 0x547A3AD7u, 0x5BA23147u,
    0x74AA03B7u, 0x7B720827u, 0x6B1A1497u, 0x64C21F07u, 0x350A7177u, 0x3AD27AE7u,
    0x2ABA6657u, 0x25626DC7u, 0x0A6A5F37u, 0x05B254A7u, 0x15DA4817u, 0x1A024387u,
    0x21DECF18u, 0x2E06C488u, 0x3E6ED838u, 0x31B6D3A8u, 0x1EBEE158u, 0x1166EAC8u,
    0x010EF678u, 0x0ED6FDE8u, 0x5F1E9398u, 0x50C69808u, 0x40AE84B8u, 0x4F768F28u,
    0x607EBDD8u, 0x6FA6B648u, 0x7FCEAAF8u, 0x7016A168u, 0x5B254A7Bu, 0x54FD41EBu,
    0x44955D5Bu, 0x4B4D56CBu, 0x6445643Bu, 0x6B9D6FABu, 0x7BF5731Bu, 0x742D788Bu,
    0x25E516FBu, 0x2A3D1D6Bu, 0x3A5501DBu, 0x358D0A4Bu, 0x1A8538BBu, 0x155D332Bu,
    0x05352F9Bu, 0x0AED240Bu, 0x5352F9BDu, 0x5C8AF22Du, 0x4CE2EE9Du, 0x433AE50Du,
    0x6C32D7FDu, 0x63EADC6Du, 0x7382C0DDu, 0x7C5ACB4Du, 0x2D92A53Du, 0x224AAEADu,
    0x3222B21Du, 0x3DFAB98Du, 0x12F28B7Du, 0x1D2A80EDu, 0x0D429C5Du, 0x029A97CDu,
    0x29A97CDEu, 0x2671774Eu, 0x36196BFEu, 0x39C1606Eu, 0x16C9529Eu, 0x1911590Eu,
    0x097945BEu, 0x06A14E2Eu, 0x5769205Eu, 0x58B12BCEu, 0x48D9377Eu, 0x47013CEEu,
    0x68090E1Eu, 0x67D1058Eu, 0x77B9193Eu, 0x786112AEu,
};
inline uint32_t crcIslandTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kIslandTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

class ContactWriter {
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
class PixelReaderStable {
public:
    PixelReaderStable(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct FenceRecord {
    float posZ{};
    uint64_t ammo{};
    int32_t health{};
    int32_t stance{};
    uint64_t ping{};
    uint16_t mask{};
    uint32_t entityId{};
    float yaw{};
};
inline void write(ContactWriter& w, const FenceRecord& s) {
    w.writeVarint(0x4F20);
    w.writeFloat(s.posZ, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.ammo), 32);
    w.writeBits(static_cast<uint64_t>(s.health), 16);
    w.writeBits(static_cast<uint64_t>(s.stance), 8);
    w.writeBits(static_cast<uint64_t>(s.ping), 32);
    w.writeBits(static_cast<uint64_t>(s.mask), 8);
    w.writeBits(static_cast<uint64_t>(s.entityId), 32);
    w.writeFloat(s.yaw, -512.0f, 512.0f, 14);
}
inline bool read(PixelReaderStable& r, FenceRecord& s) {
    if (r.readVarint() != 0x4F20u) return false;
    s.posZ = r.readFloat(-1024.0f, 1024.0f, 14);
    s.ammo = static_cast<uint64_t>(r.readBits(32));
    s.health = static_cast<int32_t>(r.readBits(16));
    s.stance = static_cast<int32_t>(r.readBits(8));
    s.ping = static_cast<uint64_t>(r.readBits(32));
    s.mask = static_cast<uint16_t>(r.readBits(8));
    s.entityId = static_cast<uint32_t>(r.readBits(32));
    s.yaw = r.readFloat(-512.0f, 512.0f, 14);
    return !r.bad();
}

inline uint32_t hashSocketMixLocal(const void* data, size_t n, uint32_t seed = 0x3EEE8D9Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x43E04AB1u; k = (k << 14) | (k >> 18); k *= 0xD49CFE19u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x4B0A32EAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x43E04AB1u; t = (t << 14) | (t >> 18); t *= 0xD49CFE19u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashSocketMix(const void* data, size_t n, uint32_t seed = 0x5AC2F001u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA5E0079Du; k = (k << 16) | (k >> 16); k *= 0x2AF928C5u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x52F3A22Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA5E0079Du; t = (t << 16) | (t >> 16); t *= 0x2AF928C5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SlotTable: reflected CRC table for polynomial 0x5C60E883.
static const uint32_t kSlotTable[256] = {
    0x00000000u, 0x7DD3CD29u, 0x43664B55u, 0x3EB5867Cu, 0x3E0D47ADu, 0x43DE8A84u,
    0x7D6B0CF8u, 0x00B8C1D1u, 0x7C1A8F5Au, 0x01C94273u, 0x3F7CC40Fu, 0x42AF0926u,
    0x4217C8F7u, 0x3FC405DEu, 0x017183A2u, 0x7CA24E8Bu, 0x40F4CFB3u, 0x3D27029Au,
    0x039284E6u, 0x7E4149CFu, 0x7EF9881Eu, 0x032A4537u, 0x3D9FC34Bu, 0x404C0E62u,
    0x3CEE40E9u, 0x413D8DC0u, 0x7F880BBCu, 0x025BC695u, 0x02E30744u, 0x7F30CA6Du,
    0x41854C11u, 0x3C568138u, 0x39284E61u, 0x44FB8348u, 0x7A4E0534u, 0x079DC81Du,
    0x072509CCu, 0x7AF6C4E5u, 0x44434299u, 0x39908FB0u, 0x4532C13Bu, 0x38E10C12u,
    0x06548A6Eu, 0x7B874747u, 0x7B3F8696u, 0x06EC4BBFu, 0x3859CDC3u, 0x458A00EAu,
    0x79DC81D2u, 0x040F4CFBu, 0x3ABACA87u, 0x476907AEu, 0x47D1C67Fu, 0x3A020B56u,
    0x04B78D2Au, 0x79644003u, 0x05C60E88u, 0x7815C3A1u, 0x46A045DDu, 0x3B7388F4u,
    0x3BCB4925u, 0x4618840Cu, 0x78AD0270u, 0x057ECF59u, 0x72509CC2u, 0x0F8351EBu,
    0x3136D797u, 0x4CE51ABEu, 0x4C5DDB6Fu, 0x318E1646u, 0x0F3B903Au, 0x72E85D13u,
    0x0E4A1398u, 0x7399DEB1u, 0x4D2C58CDu, 0x30FF95E4u, 0x30475435u, 0x4D94991Cu,
    0x73211F60u, 0x0EF2D249u, 0x32A45371u, 0x4F779E58u, 0x71C21824u, 0x0C11D50Du,
    0x0CA914DCu, 0x717AD9F5u, 0x4FCF5F89u, 0x321C92A0u, 0x4EBEDC2Bu, 0x336D1102u,
    0x0DD8977Eu, 0x700B5A57u, 0x70B39B86u, 0x0D6056AFu, 0x33D5D0D3u, 0x4E061DFAu,
    0x4B78D2A3u, 0x36AB1F8Au, 0x081E99F6u, 0x75CD54DFu, 0x7575950Eu, 0x08A65827u,
    0x3613DE5Bu, 0x4BC01372u, 0x37625DF9u, 0x4AB190D0u, 0x740416ACu, 0x09D7DB85u,
    0x096F1A54u, 0x74BCD77Du, 0x4A095101u, 0x37DA9C28u, 0x0B8C1D10u, 0x765FD039u,
    0x48EA5645u, 0x35399B6Cu, 0x35815ABDu, 0x48529794u, 0x76E711E8u, 0x0B34DCC1u,
    0x7796924Au, 0x0A455F63u, 0x34F0D91Fu, 0x49231436u, 0x499BD5E7u, 0x344818CEu,
    0x0AFD9EB2u, 0x772E539Bu, 0x5C60E883u, 0x21B325AAu, 0x1F06A3D6u, 0x62D56EFFu,
    0x626DAF2Eu, 0x1FBE6207u, 0x210BE47Bu, 0x5CD82952u, 0x207A67D9u, 0x5DA9AAF0u,
    0x631C2C8Cu, 0x1ECFE1A5u, 0x1E772074u, 0x63A4ED5Du, 0x5D116B21u, 0x20C2A608u,
    0x1C942730u, 0x6147EA19u, 0x5FF26C65u, 0x2221A14Cu, 0x2299609Du, 0x5F4AADB4u,
    0x61FF2BC8u, 0x1C2CE6E1u, 0x608EA86Au, 0x1D5D6543u, 0x23E8E33Fu, 0x5E3B2E16u,
    0x5E83EFC7u, 0x235022EEu, 0x1DE5A492u, 0x603669BBu, 0x6548A6E2u, 0x189B6BCBu,
    0x262EEDB7u, 0x5BFD209Eu, 0x5B45E14Fu, 0x26962C66u, 0x1823AA1Au, 0x65F06733u,
    0x195229B8u, 0x6481E491u, 0x5A3462EDu, 0x27E7AFC4u, 0x275F6E15u, 0x5A8CA33Cu,
    0x64392540u, 0x19EAE869u, 0x25BC6951u, 0x586FA478u, 0x66DA2204u, 0x1B09EF2Du,
    0x1BB12EFCu, 0x6662E3D5u, 0x58D765A9u, 0x2504A880u, 0x59A6E60Bu, 0x24752B22u,
    0x1AC0AD5Eu, 0x67136077u, 0x67ABA1A6u, 0x1A786C8Fu, 0x24CDEAF3u, 0x591E27DAu,
    0x2E307441u, 0x53E3B968u, 0x6D563F14u, 0x1085F23Du, 0x103D33ECu, 0x6DEEFEC5u,
    0x535B78B9u, 0x2E88B590u, 0x522AFB1Bu, 0x2FF93632u, 0x114CB04Eu, 0x6C9F7D67u,
    0x6C27BCB6u, 0x11F4719Fu, 0x2F41F7E3u, 0x52923ACAu, 0x6EC4BBF2u, 0x131776DBu,
    0x2DA2F0A7u, 0x50713D8Eu, 0x50C9FC5Fu, 0x2D1A3176u, 0x13AFB70Au, 0x6E7C7A23u,
    0x12DE34A8u, 0x6F0DF981u, 0x51B87FFDu, 0x2C6BB2D4u, 0x2CD37305u, 0x5100BE2Cu,
    0x6FB53850u, 0x1266F579u, 0x17183A20u, 0x6ACBF709u, 0x547E7175u, 0x29ADBC5Cu,
    0x29157D8Du, 0x54C6B0A4u, 0x6A7336D8u, 0x17A0FBF1u, 0x6B02B57Au, 0x16D17853u,
    0x2864FE2Fu, 0x55B73306u, 0x550FF2D7u, 0x28DC3FFEu, 0x1669B982u, 0x6BBA74ABu,
    0x57ECF593u, 0x2A3F38BAu, 0x148ABEC6u, 0x695973EFu, 0x69E1B23Eu, 0x14327F17u,
    0x2A87F96Bu, 0x57543442u, 0x2BF67AC9u, 0x5625B7E0u, 0x6890319Cu, 0x1543FCB5u,
    0x15FB3D64u, 0x6828F04Du, 0x569D7631u, 0x2B4EBB18u,
};
inline uint32_t crcSlotTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSlotTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// NodeTableLocal: reflected CRC table for polynomial 0x69B4B2FF.
static const uint32_t kNodeTableLocal[256] = {
    0x00000000u, 0x0175BBAEu, 0x02EB775Cu, 0x039ECCF2u, 0x05D6EEB8u, 0x04A35516u,
    0x073D99E4u, 0x0648224Au, 0x0BADDD70u, 0x0AD866DEu, 0x0946AA2Cu, 0x08331182u,
    0x0E7B33C8u, 0x0F0E8866u, 0x0C904494u, 0x0DE5FF3Au, 0x175BBAE0u, 0x162E014Eu,
    0x15B0CDBCu, 0x14C57612u, 0x128D5458u, 0x13F8EFF6u, 0x10662304u, 0x111398AAu,
    0x1CF66790u, 0x1D83DC3Eu, 0x1E1D10CCu, 0x1F68AB62u, 0x19208928u, 0x18553286u,
    0x1BCBFE74u, 0x1ABE45DAu, 0x2EB775C0u, 0x2FC2CE6Eu, 0x2C5C029Cu, 0x2D29B932u,
    0x2B619B78u, 0x2A1420D6u, 0x298AEC24u, 0x28FF578Au, 0x251AA8B0u, 0x246F131Eu,
    0x27F1DFECu, 0x26846442u, 0x20CC4608u, 0x21B9FDA6u, 0x22273154u, 0x23528AFAu,
    0x39ECCF20u, 0x3899748Eu, 0x3B07B87Cu, 0x3A7203D2u, 0x3C3A2198u, 0x3D4F9A36u,
    0x3ED156C4u, 0x3FA4ED6Au, 0x32411250u, 0x3334A9FEu, 0x30AA650Cu, 0x31DFDEA2u,
    0x3797FCE8u, 0x36E24746u, 0x357C8BB4u, 0x3409301Au, 0x5D6EEB80u, 0x5C1B502Eu,
    0x5F859CDCu, 0x5EF02772u, 0x58B80538u, 0x59CDBE96u, 0x5A537264u, 0x5B26C9CAu,
    0x56C336F0u, 0x57B68D5Eu, 0x542841ACu, 0x555DFA02u, 0x5315D848u, 0x526063E6u,
    0x51FEAF14u, 0x508B14BAu, 0x4A355160u, 0x4B40EACEu, 0x48DE263Cu, 0x49AB9D92u,
    0x4FE3BFD8u, 0x4E960476u, 0x4D08C884u, 0x4C7D732Au, 0x41988C10u, 0x40ED37BEu,
    0x4373FB4Cu, 0x420640E2u, 0x444E62A8u, 0x453BD906u, 0x46A515F4u, 0x47D0AE5Au,
    0x73D99E40u, 0x72AC25EEu, 0x7132E91Cu, 0x704752B2u, 0x760F70F8u, 0x777ACB56u,
    0x74E407A4u, 0x7591BC0Au, 0x78744330u, 0x7901F89Eu, 0x7A9F346Cu, 0x7BEA8FC2u,
    0x7DA2AD88u, 0x7CD71626u, 0x7F49DAD4u, 0x7E3C617Au, 0x648224A0u, 0x65F79F0Eu,
    0x666953FCu, 0x671CE852u, 0x6154CA18u, 0x602171B6u, 0x63BFBD44u, 0x62CA06EAu,
    0x6F2FF9D0u, 0x6E5A427Eu, 0x6DC48E8Cu, 0x6CB13522u, 0x6AF91768u, 0x6B8CACC6u,
    0x68126034u, 0x6967DB9Au, 0x69B4B2FFu, 0x68C10951u, 0x6B5FC5A3u, 0x6A2A7E0Du,
    0x6C625C47u, 0x6D17E7E9u, 0x6E892B1Bu, 0x6FFC90B5u, 0x62196F8Fu, 0x636CD421u,
    0x60F218D3u, 0x6187A37Du, 0x67CF8137u, 0x66BA3A99u, 0x6524F66Bu, 0x64514DC5u,
    0x7EEF081Fu, 0x7F9AB3B1u, 0x7C047F43u, 0x7D71C4EDu, 0x7B39E6A7u, 0x7A4C5D09u,
    0x79D291FBu, 0x78A72A55u, 0x7542D56Fu, 0x74376EC1u, 0x77A9A233u, 0x76DC199Du,
    0x70943BD7u, 0x71E18079u, 0x727F4C8Bu, 0x730AF725u, 0x4703C73Fu, 0x46767C91u,
    0x45E8B063u, 0x449D0BCDu, 0x42D52987u, 0x43A09229u, 0x403E5EDBu, 0x414BE575u,
    0x4CAE1A4Fu, 0x4DDBA1E1u, 0x4E456D13u, 0x4F30D6BDu, 0x4978F4F7u, 0x480D4F59u,
    0x4B9383ABu, 0x4AE63805u, 0x50587DDFu, 0x512DC671u, 0x52B30A83u, 0x53C6B12Du,
    0x558E9367u, 0x54FB28C9u, 0x5765E43Bu, 0x56105F95u, 0x5BF5A0AFu, 0x5A801B01u,
    0x591ED7F3u, 0x586B6C5Du, 0x5E234E17u, 0x5F56F5B9u, 0x5CC8394Bu, 0x5DBD82E5u,
    0x34DA597Fu, 0x35AFE2D1u, 0x36312E23u, 0x3744958Du, 0x310CB7C7u, 0x30790C69u,
    0x33E7C09Bu, 0x32927B35u, 0x3F77840Fu, 0x3E023FA1u, 0x3D9CF353u, 0x3CE948FDu,
    0x3AA16AB7u, 0x3BD4D119u, 0x384A1DEBu, 0x393FA645u, 0x2381E39Fu, 0x22F45831u,
    0x216A94C3u, 0x201F2F6Du, 0x26570D27u, 0x2722B689u, 0x24BC7A7Bu, 0x25C9C1D5u,
    0x282C3EEFu, 0x29598541u, 0x2AC749B3u, 0x2BB2F21Du, 0x2DFAD057u, 0x2C8F6BF9u,
    0x2F11A70Bu, 0x2E641CA5u, 0x1A6D2CBFu, 0x1B189711u, 0x18865BE3u, 0x19F3E04Du,
    0x1FBBC207u, 0x1ECE79A9u, 0x1D50B55Bu, 0x1C250EF5u, 0x11C0F1CFu, 0x10B54A61u,
    0x132B8693u, 0x125E3D3Du, 0x14161F77u, 0x1563A4D9u, 0x16FD682Bu, 0x1788D385u,
    0x0D36965Fu, 0x0C432DF1u, 0x0FDDE103u, 0x0EA85AADu, 0x08E078E7u, 0x0995C349u,
    0x0A0B0FBBu, 0x0B7EB415u, 0x069B4B2Fu, 0x07EEF081u, 0x04703C73u, 0x050587DDu,
    0x034DA597u, 0x02381E39u, 0x01A6D2CBu, 0x00D36965u,
};
inline uint32_t crcNodeTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kNodeTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashAnchorMixSparse(const void* data, size_t n, uint32_t seed = 0xCF55D1C8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x513729D5u; k = (k << 17) | (k >> 15); k *= 0x1EE07755u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x4FD88009u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x513729D5u; t = (t << 17) | (t >> 15); t *= 0x1EE07755u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashTokenMixSparse(const void* data, size_t n, uint32_t seed = 0x46738340u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8F6830C7u; k = (k << 14) | (k >> 18); k *= 0xDBA4008Du;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x626B6FBEu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8F6830C7u; t = (t << 14) | (t >> 18); t *= 0xDBA4008Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EntryTableEx: reflected CRC table for polynomial 0x95DF341F.
static const uint32_t kEntryTableEx[256] = {
    0x00000000u, 0xDC4C6CA8u, 0x9326B16Fu, 0x4F6ADDC7u, 0x0DF30AE1u, 0xD1BF6649u,
    0x9ED5BB8Eu, 0x4299D726u, 0x1BE615C2u, 0xC7AA796Au, 0x88C0A4ADu, 0x548CC805u,
    0x16151F23u, 0xCA59738Bu, 0x8533AE4Cu, 0x597FC2E4u, 0x37CC2B84u, 0xEB80472Cu,
    0xA4EA9AEBu, 0x78A6F643u, 0x3A3F2165u, 0xE6734DCDu, 0xA919900Au, 0x7555FCA2u,
    0x2C2A3E46u, 0xF06652EEu, 0xBF0C8F29u, 0x6340E381u, 0x21D934A7u, 0xFD95580Fu,
    0xB2FF85C8u, 0x6EB3E960u, 0x6F985708u, 0xB3D43BA0u, 0xFCBEE667u, 0x20F28ACFu,
    0x626B5DE9u, 0xBE273141u, 0xF14DEC86u, 0x2D01802Eu, 0x747E42CAu, 0xA8322E62u,
    0xE758F3A5u, 0x3B149F0Du, 0x798D482Bu, 0xA5C12483u, 0xEAABF944u, 0x36E795ECu,
    0x58547C8Cu, 0x84181024u, 0xCB72CDE3u, 0x173EA14Bu, 0x55A7766Du, 0x89EB1AC5u,
    0xC681C702u, 0x1ACDABAAu, 0x43B2694Eu, 0x9FFE05E6u, 0xD094D821u, 0x0CD8B489u,
    0x4E4163AFu, 0x920D0F07u, 0xDD67D2C0u, 0x012BBE68u, 0xDF30AE10u, 0x037CC2B8u,
    0x4C161F7Fu, 0x905A73D7u, 0xD2C3A4F1u, 0x0E8FC859u, 0x41E5159Eu, 0x9DA97936u,
    0xC4D6BBD2u, 0x189AD77Au, 0x57F00ABDu, 0x8BBC6615u, 0xC925B133u, 0x1569DD9Bu,
    0x5A03005Cu, 0x864F6CF4u, 0xE8FC8594u, 0x34B0E93Cu, 0x7BDA34FBu, 0xA7965853u,
    0xE50F8F75u, 0x3943E3DDu, 0x76293E1Au, 0xAA6552B2u, 0xF31A9056u, 0x2F56FCFEu,
    0x603C2139u, 0xBC704D91u, 0xFEE99AB7u, 0x22A5F61Fu, 0x6DCF2BD8u, 0xB1834770u,
    0xB0A8F918u, 0x6CE495B0u, 0x238E4877u, 0xFFC224DFu, 0xBD5BF3F9u, 0x61179F51u,
    0x2E7D4296u, 0xF2312E3Eu, 0xAB4EECDAu, 0x77028072u, 0x38685DB5u, 0xE424311Du,
    0xA6BDE63Bu, 0x7AF18A93u, 0x359B5754u, 0xE9D73BFCu, 0x8764D29Cu, 0x5B28BE34u,
    0x144263F3u, 0xC80E0F5Bu, 0x8A97D87Du, 0x56DBB4D5u, 0x19B16912u, 0xC5FD05BAu,
    0x9C82C75Eu, 0x40CEABF6u, 0x0FA47631u, 0xD3E81A99u, 0x9171CDBFu, 0x4D3DA117u,
    0x02577CD0u, 0xDE1B1078u, 0x95DF341Fu, 0x499358B7u, 0x06F98570u, 0xDAB5E9D8u,
    0x982C3EFEu, 0x44605256u, 0x0B0A8F91u, 0xD746E339u, 0x8E3921DDu, 0x52754D75u,
    0x1D1F90B2u, 0xC153FC1Au, 0x83CA2B3Cu, 0x5F864794u, 0x10EC9A53u, 0xCCA0F6FBu,
    0xA2131F9Bu, 0x7E5F7333u, 0x3135AEF4u, 0xED79C25Cu, 0xAFE0157Au, 0x73AC79D2u,
    0x3CC6A415u, 0xE08AC8BDu, 0xB9F50A59u, 0x65B966F1u, 0x2AD3BB36u, 0xF69FD79Eu,
    0xB40600B8u, 0x684A6C10u, 0x2720B1D7u, 0xFB6CDD7Fu, 0xFA476317u, 0x260B0FBFu,
    0x6961D278u, 0xB52DBED0u, 0xF7B469F6u, 0x2BF8055Eu, 0x6492D899u, 0xB8DEB431u,
    0xE1A176D5u, 0x3DED1A7Du, 0x7287C7BAu, 0xAECBAB12u, 0xEC527C34u, 0x301E109Cu,
    0x7F74CD5Bu, 0xA338A1F3u, 0xCD8B4893u, 0x11C7243Bu, 0x5EADF9FCu, 0x82E19554u,
    0xC0784272u, 0x1C342EDAu, 0x535EF31Du, 0x8F129FB5u, 0xD66D5D51u, 0x0A2131F9u,
    0x454BEC3Eu, 0x99078096u, 0xDB9E57B0u, 0x07D23B18u, 0x48B8E6DFu, 0x94F48A77u,
    0x4AEF9A0Fu, 0x96A3F6A7u, 0xD9C92B60u, 0x058547C8u, 0x471C90EEu, 0x9B50FC46u,
    0xD43A2181u, 0x08764D29u, 0x51098FCDu, 0x8D45E365u, 0xC22F3EA2u, 0x1E63520Au,
    0x5CFA852Cu, 0x80B6E984u, 0xCFDC3443u, 0x139058EBu, 0x7D23B18Bu, 0xA16FDD23u,
    0xEE0500E4u, 0x32496C4Cu, 0x70D0BB6Au, 0xAC9CD7C2u, 0xE3F60A05u, 0x3FBA66ADu,
    0x66C5A449u, 0xBA89C8E1u, 0xF5E31526u, 0x29AF798Eu, 0x6B36AEA8u, 0xB77AC200u,
    0xF8101FC7u, 0x245C736Fu, 0x2577CD07u, 0xF93BA1AFu, 0xB6517C68u, 0x6A1D10C0u,
    0x2884C7E6u, 0xF4C8AB4Eu, 0xBBA27689u, 0x67EE1A21u, 0x3E91D8C5u, 0xE2DDB46Du,
    0xADB769AAu, 0x71FB0502u, 0x3362D224u, 0xEF2EBE8Cu, 0xA044634Bu, 0x7C080FE3u,
    0x12BBE683u, 0xCEF78A2Bu, 0x819D57ECu, 0x5DD13B44u, 0x1F48EC62u, 0xC30480CAu,
    0x8C6E5D0Du, 0x502231A5u, 0x095DF341u, 0xD5119FE9u, 0x9A7B422Eu, 0x46372E86u,
    0x04AEF9A0u, 0xD8E29508u, 0x978848CFu, 0x4BC42467u,
};
inline uint32_t crcEntryTableEx(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEntryTableEx[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::core
