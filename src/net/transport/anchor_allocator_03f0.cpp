// src/net/transport/anchor_allocator_03f0.cpp
// ath engine 41.30-beta -- net/transport
#include <utility>
#include <cstdint>
#include <algorithm>
#include <cmath>
#include <new>
#include <cstddef>
#include <cstring>

namespace ath::net {

static constexpr const char* kBuild_03f0 = "41.30-beta";

// SpanTableStable: reflected CRC table for polynomial 0xE78D4D8B.
static const uint32_t kSpanTableStable[256] = {
    0x00000000u, 0xEBA4B6FEu, 0x1853F6EBu, 0xF3F74015u, 0x30A7EDD6u, 0xDB035B28u,
    0x28F41B3Du, 0xC350ADC3u, 0x614FDBACu, 0x8AEB6D52u, 0x791C2D47u, 0x92B89BB9u,
    0x51E8367Au, 0xBA4C8084u, 0x49BBC091u, 0xA21F766Fu, 0xC29FB758u, 0x293B01A6u,
    0xDACC41B3u, 0x3168F74Du, 0xF2385A8Eu, 0x199CEC70u, 0xEA6BAC65u, 0x01CF1A9Bu,
    0xA3D06CF4u, 0x4874DA0Au, 0xBB839A1Fu, 0x50272CE1u, 0x93778122u, 0x78D337DCu,
    0x8B2477C9u, 0x6080C137u, 0x4A25F5A7u, 0xA1814359u, 0x5276034Cu, 0xB9D2B5B2u,
    0x7A821871u, 0x9126AE8Fu, 0x62D1EE9Au, 0x89755864u, 0x2B6A2E0Bu, 0xC0CE98F5u,
    0x3339D8E0u, 0xD89D6E1Eu, 0x1BCDC3DDu, 0xF0697523u, 0x039E3536u, 0xE83A83C8u,
    0x88BA42FFu, 0x631EF401u, 0x90E9B414u, 0x7B4D02EAu, 0xB81DAF29u, 0x53B919D7u,
    0xA04E59C2u, 0x4BEAEF3Cu, 0xE9F59953u, 0x02512FADu, 0xF1A66FB8u, 0x1A02D946u,
    0xD9527485u, 0x32F6C27Bu, 0xC101826Eu, 0x2AA53490u, 0x944BEB4Eu, 0x7FEF5DB0u,
    0x8C181DA5u, 0x67BCAB5Bu, 0xA4EC0698u, 0x4F48B066u, 0xBCBFF073u, 0x571B468Du,
    0xF50430E2u, 0x1EA0861Cu, 0xED57C609u, 0x06F370F7u, 0xC5A3DD34u, 0x2E076BCAu,
    0xDDF02BDFu, 0x36549D21u, 0x56D45C16u, 0xBD70EAE8u, 0x4E87AAFDu, 0xA5231C03u,
    0x6673B1C0u, 0x8DD7073Eu, 0x7E20472Bu, 0x9584F1D5u, 0x379B87BAu, 0xDC3F3144u,
    0x2FC87151u, 0xC46CC7AFu, 0x073C6A6Cu, 0xEC98DC92u, 0x1F6F9C87u, 0xF4CB2A79u,
    0xDE6E1EE9u, 0x35CAA817u, 0xC63DE802u, 0x2D995EFCu, 0xEEC9F33Fu, 0x056D45C1u,
    0xF69A05D4u, 0x1D3EB32Au, 0xBF21C545u, 0x548573BBu, 0xA77233AEu, 0x4CD68550u,
    0x8F862893u, 0x64229E6Du, 0x97D5DE78u, 0x7C716886u, 0x1CF1A9B1u, 0xF7551F4Fu,
    0x04A25F5Au, 0xEF06E9A4u, 0x2C564467u, 0xC7F2F299u, 0x3405B28Cu, 0xDFA10472u,
    0x7DBE721Du, 0x961AC4E3u, 0x65ED84F6u, 0x8E493208u, 0x4D199FCBu, 0xA6BD2935u,
    0x554A6920u, 0xBEEEDFDEu, 0xE78D4D8Bu, 0x0C29FB75u, 0xFFDEBB60u, 0x147A0D9Eu,
    0xD72AA05Du, 0x3C8E16A3u, 0xCF7956B6u, 0x24DDE048u, 0x86C29627u, 0x6D6620D9u,
    0x9E9160CCu, 0x7535D632u, 0xB6657BF1u, 0x5DC1CD0Fu, 0xAE368D1Au, 0x45923BE4u,
    0x2512FAD3u, 0xCEB64C2Du, 0x3D410C38u, 0xD6E5BAC6u, 0x15B51705u, 0xFE11A1FBu,
    0x0DE6E1EEu, 0xE6425710u, 0x445D217Fu, 0xAFF99781u, 0x5C0ED794u, 0xB7AA616Au,
    0x74FACCA9u, 0x9F5E7A57u, 0x6CA93A42u, 0x870D8CBCu, 0xADA8B82Cu, 0x460C0ED2u,
    0xB5FB4EC7u, 0x5E5FF839u, 0x9D0F55FAu, 0x76ABE304u, 0x855CA311u, 0x6EF815EFu,
    0xCCE76380u, 0x2743D57Eu, 0xD4B4956Bu, 0x3F102395u, 0xFC408E56u, 0x17E438A8u,
    0xE41378BDu, 0x0FB7CE43u, 0x6F370F74u, 0x8493B98Au, 0x7764F99Fu, 0x9CC04F61u,
    0x5F90E2A2u, 0xB434545Cu, 0x47C31449u, 0xAC67A2B7u, 0x0E78D4D8u, 0xE5DC6226u,
    0x162B2233u, 0xFD8F94CDu, 0x3EDF390Eu, 0xD57B8FF0u, 0x268CCFE5u, 0xCD28791Bu,
    0x73C6A6C5u, 0x9862103Bu, 0x6B95502Eu, 0x8031E6D0u, 0x43614B13u, 0xA8C5FDEDu,
    0x5B32BDF8u, 0xB0960B06u, 0x12897D69u, 0xF92DCB97u, 0x0ADA8B82u, 0xE17E3D7Cu,
    0x222E90BFu, 0xC98A2641u, 0x3A7D6654u, 0xD1D9D0AAu, 0xB159119Du, 0x5AFDA763u,
    0xA90AE776u, 0x42AE5188u, 0x81FEFC4Bu, 0x6A5A4AB5u, 0x99AD0AA0u, 0x7209BC5Eu,
    0xD016CA31u, 0x3BB27CCFu, 0xC8453CDAu, 0x23E18A24u, 0xE0B127E7u, 0x0B159119u,
    0xF8E2D10Cu, 0x134667F2u, 0x39E35362u, 0xD247E59Cu, 0x21B0A589u, 0xCA141377u,
    0x0944BEB4u, 0xE2E0084Au, 0x1117485Fu, 0xFAB3FEA1u, 0x58AC88CEu, 0xB3083E30u,
    0x40FF7E25u, 0xAB5BC8DBu, 0x680B6518u, 0x83AFD3E6u, 0x705893F3u, 0x9BFC250Du,
    0xFB7CE43Au, 0x10D852C4u, 0xE32F12D1u, 0x088BA42Fu, 0xCBDB09ECu, 0x207FBF12u,
    0xD388FF07u, 0x382C49F9u, 0x9A333F96u, 0x71978968u, 0x8260C97Du, 0x69C47F83u,
    0xAA94D240u, 0x413064BEu, 0xB2C724ABu, 0x59639255u,
};
inline uint32_t crcSpanTableStable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTableStable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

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
class CursorReaderShared {
public:
    CursorReaderShared(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct AnchorMsg {
    uint16_t health{};
    uint8_t tick{};
    float pitch{};
    uint16_t team{};
    uint32_t ammo{};
    uint32_t lod{};
    uint64_t armor{};
    uint8_t flags{};
};
inline void write(ShardWriter& w, const AnchorMsg& s) {
    w.writeVarint(0xFFA6);
    w.writeBits(static_cast<uint64_t>(s.health), 8);
    w.writeBits(static_cast<uint64_t>(s.tick), 8);
    w.writeFloat(s.pitch, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.team), 4);
    w.writeBits(static_cast<uint64_t>(s.ammo), 32);
    w.writeBits(static_cast<uint64_t>(s.lod), 8);
    w.writeBits(static_cast<uint64_t>(s.armor), 32);
    w.writeBits(static_cast<uint64_t>(s.flags), 4);
}
inline bool read(CursorReaderShared& r, AnchorMsg& s) {
    if (r.readVarint() != 0xFFA6u) return false;
    s.health = static_cast<uint16_t>(r.readBits(8));
    s.tick = static_cast<uint8_t>(r.readBits(8));
    s.pitch = r.readFloat(-360.0f, 360.0f, 16);
    s.team = static_cast<uint16_t>(r.readBits(4));
    s.ammo = static_cast<uint32_t>(r.readBits(32));
    s.lod = static_cast<uint32_t>(r.readBits(8));
    s.armor = static_cast<uint64_t>(r.readBits(32));
    s.flags = static_cast<uint8_t>(r.readBits(4));
    return !r.bad();
}

} // namespace ath::net
