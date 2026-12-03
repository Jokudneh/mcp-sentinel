// src/core/serialize/anchor_scheduler_0434.h
// ath engine 41.30-beta -- core/serialize
#pragma once
#include <cstdint>
#include <cmath>
#include <atomic>
#include <new>
#include <condition_variable>

namespace ath::core {

static constexpr const char* kBuild_0434 = "41.30-beta";

// LaneTable: reflected CRC table for polynomial 0x2BED128B.
static const uint32_t kLaneTable[256] = {
    0x00000000u, 0x29ABADCCu, 0x048D7E8Fu, 0x2D26D343u, 0x091AFD1Eu, 0x20B150D2u,
    0x0D978391u, 0x243C2E5Du, 0x1235FA3Cu, 0x3B9E57F0u, 0x16B884B3u, 0x3F13297Fu,
    0x1B2F0722u, 0x3284AAEEu, 0x1FA279ADu, 0x3609D461u, 0x246BF478u, 0x0DC059B4u,
    0x20E68AF7u, 0x094D273Bu, 0x2D710966u, 0x04DAA4AAu, 0x29FC77E9u, 0x0057DA25u,
    0x365E0E44u, 0x1FF5A388u, 0x32D370CBu, 0x1B78DD07u, 0x3F44F35Au, 0x16EF5E96u,
    0x3BC98DD5u, 0x12622019u, 0x1F0DCDE7u, 0x36A6602Bu, 0x1B80B368u, 0x322B1EA4u,
    0x161730F9u, 0x3FBC9D35u, 0x129A4E76u, 0x3B31E3BAu, 0x0D3837DBu, 0x24939A17u,
    0x09B54954u, 0x201EE498u, 0x0422CAC5u, 0x2D896709u, 0x00AFB44Au, 0x29041986u,
    0x3B66399Fu, 0x12CD9453u, 0x3FEB4710u, 0x1640EADCu, 0x327CC481u, 0x1BD7694Du,
    0x36F1BA0Eu, 0x1F5A17C2u, 0x2953C3A3u, 0x00F86E6Fu, 0x2DDEBD2Cu, 0x047510E0u,
    0x20493EBDu, 0x09E29371u, 0x24C44032u, 0x0D6FEDFEu, 0x3E1B9BCEu, 0x17B03602u,
    0x3A96E541u, 0x133D488Du, 0x370166D0u, 0x1EAACB1Cu, 0x338C185Fu, 0x1A27B593u,
    0x2C2E61F2u, 0x0585CC3Eu, 0x28A31F7Du, 0x0108B2B1u, 0x25349CECu, 0x0C9F3120u,
    0x21B9E263u, 0x08124FAFu, 0x1A706FB6u, 0x33DBC27Au, 0x1EFD1139u, 0x3756BCF5u,
    0x136A92A8u, 0x3AC13F64u, 0x17E7EC27u, 0x3E4C41EBu, 0x0845958Au, 0x21EE3846u,
    0x0CC8EB05u, 0x256346C9u, 0x015F6894u, 0x28F4C558u, 0x05D2161Bu, 0x2C79BBD7u,
    0x21165629u, 0x08BDFBE5u, 0x259B28A6u, 0x0C30856Au, 0x280CAB37u, 0x01A706FBu,
    0x2C81D5B8u, 0x052A7874u, 0x3323AC15u, 0x1A8801D9u, 0x37AED29Au, 0x1E057F56u,
    0x3A39510Bu, 0x1392FCC7u, 0x3EB42F84u, 0x171F8248u, 0x057DA251u, 0x2CD60F9Du,
    0x01F0DCDEu, 0x285B7112u, 0x0C675F4Fu, 0x25CCF283u, 0x08EA21C0u, 0x21418C0Cu,
    0x1748586Du, 0x3EE3F5A1u, 0x13C526E2u, 0x3A6E8B2Eu, 0x1E52A573u, 0x37F908BFu,
    0x1ADFDBFCu, 0x33747630u, 0x2BED128Bu, 0x0246BF47u, 0x2F606C04u, 0x06CBC1C8u,
    0x22F7EF95u, 0x0B5C4259u, 0x267A911Au, 0x0FD13CD6u, 0x39D8E8B7u, 0x1073457Bu,
    0x3D559638u, 0x14FE3BF4u, 0x30C215A9u, 0x1969B865u, 0x344F6B26u, 0x1DE4C6EAu,
    0x0F86E6F3u, 0x262D4B3Fu, 0x0B0B987Cu, 0x22A035B0u, 0x069C1BEDu, 0x2F37B621u,
    0x02116562u, 0x2BBAC8AEu, 0x1DB31CCFu, 0x3418B103u, 0x193E6240u, 0x3095CF8Cu,
    0x14A9E1D1u, 0x3D024C1Du, 0x10249F5Eu, 0x398F3292u, 0x34E0DF6Cu, 0x1D4B72A0u,
    0x306DA1E3u, 0x19C60C2Fu, 0x3DFA2272u, 0x14518FBEu, 0x39775CFDu, 0x10DCF131u,
    0x26D52550u, 0x0F7E889Cu, 0x22585BDFu, 0x0BF3F613u, 0x2FCFD84Eu, 0x06647582u,
    0x2B42A6C1u, 0x02E90B0Du, 0x108B2B14u, 0x392086D8u, 0x1406559Bu, 0x3DADF857u,
    0x1991D60Au, 0x303A7BC6u, 0x1D1CA885u, 0x34B70549u, 0x02BED128u, 0x2B157CE4u,
    0x0633AFA7u, 0x2F98026Bu, 0x0BA42C36u, 0x220F81FAu, 0x0F2952B9u, 0x2682FF75u,
    0x15F68945u, 0x3C5D2489u, 0x117BF7CAu, 0x38D05A06u, 0x1CEC745Bu, 0x3547D997u,
    0x18610AD4u, 0x31CAA718u, 0x07C37379u, 0x2E68DEB5u, 0x034E0DF6u, 0x2AE5A03Au,
    0x0ED98E67u, 0x277223ABu, 0x0A54F0E8u, 0x23FF5D24u, 0x319D7D3Du, 0x1836D0F1u,
    0x351003B2u, 0x1CBBAE7Eu, 0x38878023u, 0x112C2DEFu, 0x3C0AFEACu, 0x15A15360u,
    0x23A88701u, 0x0A032ACDu, 0x2725F98Eu, 0x0E8E5442u, 0x2AB27A1Fu, 0x0319D7D3u,
    0x2E3F0490u, 0x0794A95Cu, 0x0AFB44A2u, 0x2350E96Eu, 0x0E763A2Du, 0x27DD97E1u,
    0x03E1B9BCu, 0x2A4A1470u, 0x076CC733u, 0x2EC76AFFu, 0x18CEBE9Eu, 0x31651352u,
    0x1C43C011u, 0x35E86DDDu, 0x11D44380u, 0x387FEE4Cu, 0x15593D0Fu, 0x3CF290C3u,
    0x2E90B0DAu, 0x073B1D16u, 0x2A1DCE55u, 0x03B66399u, 0x278A4DC4u, 0x0E21E008u,
    0x2307334Bu, 0x0AAC9E87u, 0x3CA54AE6u, 0x150EE72Au, 0x38283469u, 0x118399A5u,
    0x35BFB7F8u, 0x1C141A34u, 0x3132C977u, 0x189964BBu,
};
inline uint32_t crcLaneTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLaneTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

class SocketWriterLite {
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
class TicketReader {
public:
    TicketReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct LaneRecordLite {
    uint32_t armor{};
    uint8_t tick{};
    float pitch{};
    uint16_t seq{};
    uint32_t entityId{};
    int32_t weapon{};
    float velX{};
    uint8_t flags{};
    float yaw{};
};
inline void write(SocketWriterLite& w, const LaneRecordLite& s) {
    w.writeVarint(0x640D);
    w.writeBits(static_cast<uint64_t>(s.armor), 8);
    w.writeBits(static_cast<uint64_t>(s.tick), 8);
    w.writeFloat(s.pitch, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.seq), 8);
    w.writeBits(static_cast<uint64_t>(s.entityId), 32);
    w.writeBits(static_cast<uint64_t>(s.weapon), 16);
    w.writeFloat(s.velX, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.flags), 4);
    w.writeFloat(s.yaw, -360.0f, 360.0f, 18);
}
inline bool read(TicketReader& r, LaneRecordLite& s) {
    if (r.readVarint() != 0x640Du) return false;
    s.armor = static_cast<uint32_t>(r.readBits(8));
    s.tick = static_cast<uint8_t>(r.readBits(8));
    s.pitch = r.readFloat(-1024.0f, 1024.0f, 16);
    s.seq = static_cast<uint16_t>(r.readBits(8));
    s.entityId = static_cast<uint32_t>(r.readBits(32));
    s.weapon = static_cast<int32_t>(r.readBits(16));
    s.velX = r.readFloat(-1024.0f, 1024.0f, 18);
    s.flags = static_cast<uint8_t>(r.readBits(4));
    s.yaw = r.readFloat(-360.0f, 360.0f, 18);
    return !r.bad();
}

// CursorTable: reflected CRC table for polynomial 0xCC9C048D.
static const uint32_t kCursorTable[256] = {
    0x00000000u, 0xAE1DAEF4u, 0xC50354F3u, 0x6B1EFA07u, 0x133EA0FDu, 0xBD230E09u,
    0xD63DF40Eu, 0x78205AFAu, 0x267D41FAu, 0x8860EF0Eu, 0xE37E1509u, 0x4D63BBFDu,
    0x3543E107u, 0x9B5E4FF3u, 0xF040B5F4u, 0x5E5D1B00u, 0x4CFA83F4u, 0xE2E72D00u,
    0x89F9D707u, 0x27E479F3u, 0x5FC42309u, 0xF1D98DFDu, 0x9AC777FAu, 0x34DAD90Eu,
    0x6A87C20Eu, 0xC49A6CFAu, 0xAF8496FDu, 0x01993809u, 0x79B962F3u, 0xD7A4CC07u,
    0xBCBA3600u, 0x12A798F4u, 0x99F507E8u, 0x37E8A91Cu, 0x5CF6531Bu, 0xF2EBFDEFu,
    0x8ACBA715u, 0x24D609E1u, 0x4FC8F3E6u, 0xE1D55D12u, 0xBF884612u, 0x1195E8E6u,
    0x7A8B12E1u, 0xD496BC15u, 0xACB6E6EFu, 0x02AB481Bu, 0x69B5B21Cu, 0xC7A81CE8u,
    0xD50F841Cu, 0x7B122AE8u, 0x100CD0EFu, 0xBE117E1Bu, 0xC63124E1u, 0x682C8A15u,
    0x03327012u, 0xAD2FDEE6u, 0xF372C5E6u, 0x5D6F6B12u, 0x36719115u, 0x986C3FE1u,
    0xE04C651Bu, 0x4E51CBEFu, 0x254F31E8u, 0x8B529F1Cu, 0xAAD206CBu, 0x04CFA83Fu,
    0x6FD15238u, 0xC1CCFCCCu, 0xB9ECA636u, 0x17F108C2u, 0x7CEFF2C5u, 0xD2F25C31u,
    0x8CAF4731u, 0x22B2E9C5u, 0x49AC13C2u, 0xE7B1BD36u, 0x9F91E7CCu, 0x318C4938u,
    0x5A92B33Fu, 0xF48F1DCBu, 0xE628853Fu, 0x48352BCBu, 0x232BD1CCu, 0x8D367F38u,
    0xF51625C2u, 0x5B0B8B36u, 0x30157131u, 0x9E08DFC5u, 0xC055C4C5u, 0x6E486A31u,
    0x05569036u, 0xAB4B3EC2u, 0xD36B6438u, 0x7D76CACCu, 0x166830CBu, 0xB8759E3Fu,
    0x33270123u, 0x9D3AAFD7u, 0xF62455D0u, 0x5839FB24u, 0x2019A1DEu, 0x8E040F2Au,
    0xE51AF52Du, 0x4B075BD9u, 0x155A40D9u, 0xBB47EE2Du, 0xD059142Au, 0x7E44BADEu,
    0x0664E024u, 0xA8794ED0u, 0xC367B4D7u, 0x6D7A1A23u, 0x7FDD82D7u, 0xD1C02C23u,
    0xBADED624u, 0x14C378D0u, 0x6CE3222Au, 0xC2FE8CDEu, 0xA9E076D9u, 0x07FDD82Du,
    0x59A0C32Du, 0xF7BD6DD9u, 0x9CA397DEu, 0x32BE392Au, 0x4A9E63D0u, 0xE483CD24u,
    0x8F9D3723u, 0x218099D7u, 0xCC9C048Du, 0x6281AA79u, 0x099F507Eu, 0xA782FE8Au,
    0xDFA2A470u, 0x71BF0A84u, 0x1AA1F083u, 0xB4BC5E77u, 0xEAE14577u, 0x44FCEB83u,
    0x2FE21184u, 0x81FFBF70u, 0xF9DFE58Au, 0x57C24B7Eu, 0x3CDCB179u, 0x92C11F8Du,
    0x80668779u, 0x2E7B298Du, 0x4565D38Au, 0xEB787D7Eu, 0x93582784u, 0x3D458970u,
    0x565B7377u, 0xF846DD83u, 0xA61BC683u, 0x08066877u, 0x63189270u, 0xCD053C84u,
    0xB525667Eu, 0x1B38C88Au, 0x7026328Du, 0xDE3B9C79u, 0x55690365u, 0xFB74AD91u,
    0x906A5796u, 0x3E77F962u, 0x4657A398u, 0xE84A0D6Cu, 0x8354F76Bu, 0x2D49599Fu,
    0x7314429Fu, 0xDD09EC6Bu, 0xB617166Cu, 0x180AB898u, 0x602AE262u, 0xCE374C96u,
    0xA529B691u, 0x0B341865u, 0x19938091u, 0xB78E2E65u, 0xDC90D462u, 0x728D7A96u,
    0x0AAD206Cu, 0xA4B08E98u, 0xCFAE749Fu, 0x61B3DA6Bu, 0x3FEEC16Bu, 0x91F36F9Fu,
    0xFAED9598u, 0x54F03B6Cu, 0x2CD06196u, 0x82CDCF62u, 0xE9D33565u, 0x47CE9B91u,
    0x664E0246u, 0xC853ACB2u, 0xA34D56B5u, 0x0D50F841u, 0x7570A2BBu, 0xDB6D0C4Fu,
    0xB073F648u, 0x1E6E58BCu, 0x403343BCu, 0xEE2EED48u, 0x8530174Fu, 0x2B2DB9BBu,
    0x530DE341u, 0xFD104DB5u, 0x960EB7B2u, 0x38131946u, 0x2AB481B2u, 0x84A92F46u,
    0xEFB7D541u, 0x41AA7BB5u, 0x398A214Fu, 0x97978FBBu, 0xFC8975BCu, 0x5294DB48u,
    0x0CC9C048u, 0xA2D46EBCu, 0xC9CA94BBu, 0x67D73A4Fu, 0x1FF760B5u, 0xB1EACE41u,
    0xDAF43446u, 0x74E99AB2u, 0xFFBB05AEu, 0x51A6AB5Au, 0x3AB8515Du, 0x94A5FFA9u,
    0xEC85A553u, 0x42980BA7u, 0x2986F1A0u, 0x879B5F54u, 0xD9C64454u, 0x77DBEAA0u,
    0x1CC510A7u, 0xB2D8BE53u, 0xCAF8E4A9u, 0x64E54A5Du, 0x0FFBB05Au, 0xA1E61EAEu,
    0xB341865Au, 0x1D5C28AEu, 0x7642D2A9u, 0xD85F7C5Du, 0xA07F26A7u, 0x0E628853u,
    0x657C7254u, 0xCB61DCA0u, 0x953CC7A0u, 0x3B216954u, 0x503F9353u, 0xFE223DA7u,
    0x8602675Du, 0x281FC9A9u, 0x430133AEu, 0xED1C9D5Au,
};
inline uint32_t crcCursorTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCursorTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class LaneKindFast : uint16_t {
    Unique = 0,
    Shared = 1,
    Predicted = 2,
    Occluded = 12,
    Ready = 4,
    Lost = 10,
    Retired = 6,
    Active = 28,
    Ordered = 32,
    Muted = 9,
    Staged = 11,
    Unreliable = 44,
    Sleeping = 13,
    Idle = 52,
    Kinematic = 14,
    Interpolated = 15
};
inline const char* toString(LaneKindFast v) {
    switch (v) {
        case LaneKindFast::Unique: return "Unique";
        case LaneKindFast::Shared: return "Shared";
        case LaneKindFast::Predicted: return "Predicted";
        case LaneKindFast::Occluded: return "Occluded";
        case LaneKindFast::Ready: return "Ready";
        case LaneKindFast::Lost: return "Lost";
        case LaneKindFast::Retired: return "Retired";
        case LaneKindFast::Active: return "Active";
        case LaneKindFast::Ordered: return "Ordered";
        case LaneKindFast::Muted: return "Muted";
        case LaneKindFast::Staged: return "Staged";
        case LaneKindFast::Unreliable: return "Unreliable";
        case LaneKindFast::Sleeping: return "Sleeping";
        case LaneKindFast::Idle: return "Idle";
        case LaneKindFast::Kinematic: return "Kinematic";
        case LaneKindFast::Interpolated: return "Interpolated";
    }
    return "?";
}

inline uint32_t hashNodeMixShared(const void* data, size_t n, uint32_t seed = 0x696DA8E3u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9C89E533u; k = (k << 12) | (k >> 20); k *= 0xBDF519E3u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xCB00381Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9C89E533u; t = (t << 12) | (t >> 20); t *= 0xBDF519E3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::core
