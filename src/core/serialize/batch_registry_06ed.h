// src/core/serialize/batch_registry_06ed.h
// ath engine 41.30-beta -- core/serialize
#pragma once
#include <thread>
#include <utility>
#include <string>
#include <cstdlib>
#include <functional>
#include <new>
#include "ath/net/glyph_scheduler_05e2.h"

namespace ath::core {

static constexpr const char* kBuild_06ed = "41.30-beta";

// BoneVec: 3-component vector helpers.
struct BoneVec { float x, y, z; };
inline BoneVec operator+(BoneVec a, BoneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVec operator-(BoneVec a, BoneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVec operator*(BoneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVec a, BoneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVec cross(BoneVec a, BoneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVec a) { return std::sqrt(dot(a, a)); }
inline BoneVec normalize(BoneVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BoneVec{0, 0, 0}; }
inline BoneVec lerp(BoneVec a, BoneVec b, float t) { return a + (b - a) * t; }

// ShardTable: reflected CRC table for polynomial 0xA28B485F.
static const uint32_t kShardTable[256] = {
    0x00000000u, 0x528A9F9Eu, 0xA5153F3Cu, 0xF79FA0A2u, 0x0F3CEEC7u, 0x5DB67159u,
    0xAA29D1FBu, 0xF8A34E65u, 0x1E79DD8Eu, 0x4CF34210u, 0xBB6CE2B2u, 0xE9E67D2Cu,
    0x11453349u, 0x43CFACD7u, 0xB4500C75u, 0xE6DA93EBu, 0x3CF3BB1Cu, 0x6E792482u,
    0x99E68420u, 0xCB6C1BBEu, 0x33CF55DBu, 0x6145CA45u, 0x96DA6AE7u, 0xC450F579u,
    0x228A6692u, 0x7000F90Cu, 0x879F59AEu, 0xD515C630u, 0x2DB68855u, 0x7F3C17CBu,
    0x88A3B769u, 0xDA2928F7u, 0x79E77638u, 0x2B6DE9A6u, 0xDCF24904u, 0x8E78D69Au,
    0x76DB98FFu, 0x24510761u, 0xD3CEA7C3u, 0x8144385Du, 0x679EABB6u, 0x35143428u,
    0xC28B948Au, 0x90010B14u, 0x68A24571u, 0x3A28DAEFu, 0xCDB77A4Du, 0x9F3DE5D3u,
    0x4514CD24u, 0x179E52BAu, 0xE001F218u, 0xB28B6D86u, 0x4A2823E3u, 0x18A2BC7Du,
    0xEF3D1CDFu, 0xBDB78341u, 0x5B6D10AAu, 0x09E78F34u, 0xFE782F96u, 0xACF2B008u,
    0x5451FE6Du, 0x06DB61F3u, 0xF144C151u, 0xA3CE5ECFu, 0xF3CEEC70u, 0xA14473EEu,
    0x56DBD34Cu, 0x04514CD2u, 0xFCF202B7u, 0xAE789D29u, 0x59E73D8Bu, 0x0B6DA215u,
    0xEDB731FEu, 0xBF3DAE60u, 0x48A20EC2u, 0x1A28915Cu, 0xE28BDF39u, 0xB00140A7u,
    0x479EE005u, 0x15147F9Bu, 0xCF3D576Cu, 0x9DB7C8F2u, 0x6A286850u, 0x38A2F7CEu,
    0xC001B9ABu, 0x928B2635u, 0x65148697u, 0x379E1909u, 0xD1448AE2u, 0x83CE157Cu,
    0x7451B5DEu, 0x26DB2A40u, 0xDE786425u, 0x8CF2FBBBu, 0x7B6D5B19u, 0x29E7C487u,
    0x8A299A48u, 0xD8A305D6u, 0x2F3CA574u, 0x7DB63AEAu, 0x8515748Fu, 0xD79FEB11u,
    0x20004BB3u, 0x728AD42Du, 0x945047C6u, 0xC6DAD858u, 0x314578FAu, 0x63CFE764u,
    0x9B6CA901u, 0xC9E6369Fu, 0x3E79963Du, 0x6CF309A3u, 0xB6DA2154u, 0xE450BECAu,
    0x13CF1E68u, 0x414581F6u, 0xB9E6CF93u, 0xEB6C500Du, 0x1CF3F0AFu, 0x4E796F31u,
    0xA8A3FCDAu, 0xFA296344u, 0x0DB6C3E6u, 0x5F3C5C78u, 0xA79F121Du, 0xF5158D83u,
    0x028A2D21u, 0x5000B2BFu, 0xA28B485Fu, 0xF001D7C1u, 0x079E7763u, 0x5514E8FDu,
    0xADB7A698u, 0xFF3D3906u, 0x08A299A4u, 0x5A28063Au, 0xBCF295D1u, 0xEE780A4Fu,
    0x19E7AAEDu, 0x4B6D3573u, 0xB3CE7B16u, 0xE144E488u, 0x16DB442Au, 0x4451DBB4u,
    0x9E78F343u, 0xCCF26CDDu, 0x3B6DCC7Fu, 0x69E753E1u, 0x91441D84u, 0xC3CE821Au,
    0x345122B8u, 0x66DBBD26u, 0x80012ECDu, 0xD28BB153u, 0x251411F1u, 0x779E8E6Fu,
    0x8F3DC00Au, 0xDDB75F94u, 0x2A28FF36u, 0x78A260A8u, 0xDB6C3E67u, 0x89E6A1F9u,
    0x7E79015Bu, 0x2CF39EC5u, 0xD450D0A0u, 0x86DA4F3Eu, 0x7145EF9Cu, 0x23CF7002u,
    0xC515E3E9u, 0x979F7C77u, 0x6000DCD5u, 0x328A434Bu, 0xCA290D2Eu, 0x98A392B0u,
    0x6F3C3212u, 0x3DB6AD8Cu, 0xE79F857Bu, 0xB5151AE5u, 0x428ABA47u, 0x100025D9u,
    0xE8A36BBCu, 0xBA29F422u, 0x4DB65480u, 0x1F3CCB1Eu, 0xF9E658F5u, 0xAB6CC76Bu,
    0x5CF367C9u, 0x0E79F857u, 0xF6DAB632u, 0xA45029ACu, 0x53CF890Eu, 0x01451690u,
    0x5145A42Fu, 0x03CF3BB1u, 0xF4509B13u, 0xA6DA048Du, 0x5E794AE8u, 0x0CF3D576u,
    0xFB6C75D4u, 0xA9E6EA4Au, 0x4F3C79A1u, 0x1DB6E63Fu, 0xEA29469Du, 0xB8A3D903u,
    0x40009766u, 0x128A08F8u, 0xE515A85Au, 0xB79F37C4u, 0x6DB61F33u, 0x3F3C80ADu,
    0xC8A3200Fu, 0x9A29BF91u, 0x628AF1F4u, 0x30006E6Au, 0xC79FCEC8u, 0x95155156u,
    0x73CFC2BDu, 0x21455D23u, 0xD6DAFD81u, 0x8450621Fu, 0x7CF32C7Au, 0x2E79B3E4u,
    0xD9E61346u, 0x8B6C8CD8u, 0x28A2D217u, 0x7A284D89u, 0x8DB7ED2Bu, 0xDF3D72B5u,
    0x279E3CD0u, 0x7514A34Eu, 0x828B03ECu, 0xD0019C72u, 0x36DB0F99u, 0x64519007u,
    0x93CE30A5u, 0xC144AF3Bu, 0x39E7E15Eu, 0x6B6D7EC0u, 0x9CF2DE62u, 0xCE7841FCu,
    0x1451690Bu, 0x46DBF695u, 0xB1445637u, 0xE3CEC9A9u, 0x1B6D87CCu, 0x49E71852u,
    0xBE78B8F0u, 0xECF2276Eu, 0x0A28B485u, 0x58A22B1Bu, 0xAF3D8BB9u, 0xFDB71427u,
    0x05145A42u, 0x579EC5DCu, 0xA001657Eu, 0xF28BFAE0u,
};
inline uint32_t crcShardTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kShardTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// NodeTableEx: reflected CRC table for polynomial 0x27847CD7.
static const uint32_t kNodeTableEx[256] = {
    0x00000000u, 0x04219690u, 0x08432D20u, 0x0C62BBB0u, 0x10865A40u, 0x14A7CCD0u,
    0x18C57760u, 0x1CE4E1F0u, 0x210CB480u, 0x252D2210u, 0x294F99A0u, 0x2D6E0F30u,
    0x318AEEC0u, 0x35AB7850u, 0x39C9C3E0u, 0x3DE85570u, 0x0D1190AFu, 0x0930063Fu,
    0x0552BD8Fu, 0x01732B1Fu, 0x1D97CAEFu, 0x19B65C7Fu, 0x15D4E7CFu, 0x11F5715Fu,
    0x2C1D242Fu, 0x283CB2BFu, 0x245E090Fu, 0x207F9F9Fu, 0x3C9B7E6Fu, 0x38BAE8FFu,
    0x34D8534Fu, 0x30F9C5DFu, 0x1A23215Eu, 0x1E02B7CEu, 0x12600C7Eu, 0x16419AEEu,
    0x0AA57B1Eu, 0x0E84ED8Eu, 0x02E6563Eu, 0x06C7C0AEu, 0x3B2F95DEu, 0x3F0E034Eu,
    0x336CB8FEu, 0x374D2E6Eu, 0x2BA9CF9Eu, 0x2F88590Eu, 0x23EAE2BEu, 0x27CB742Eu,
    0x1732B1F1u, 0x13132761u, 0x1F719CD1u, 0x1B500A41u, 0x07B4EBB1u, 0x03957D21u,
    0x0FF7C691u, 0x0BD65001u, 0x363E0571u, 0x321F93E1u, 0x3E7D2851u, 0x3A5CBEC1u,
    0x26B85F31u, 0x2299C9A1u, 0x2EFB7211u, 0x2ADAE481u, 0x344642BCu, 0x3067D42Cu,
    0x3C056F9Cu, 0x3824F90Cu, 0x24C018FCu, 0x20E18E6Cu, 0x2C8335DCu, 0x28A2A34Cu,
    0x154AF63Cu, 0x116B60ACu, 0x1D09DB1Cu, 0x19284D8Cu, 0x05CCAC7Cu, 0x01ED3AECu,
    0x0D8F815Cu, 0x09AE17CCu, 0x3957D213u, 0x3D764483u, 0x3114FF33u, 0x353569A3u,
    0x29D18853u, 0x2DF01EC3u, 0x2192A573u, 0x25B333E3u, 0x185B6693u, 0x1C7AF003u,
    0x10184BB3u, 0x1439DD23u, 0x08DD3CD3u, 0x0CFCAA43u, 0x009E11F3u, 0x04BF8763u,
    0x2E6563E2u, 0x2A44F572u, 0x26264EC2u, 0x2207D852u, 0x3EE339A2u, 0x3AC2AF32u,
    0x36A01482u, 0x32818212u, 0x0F69D762u, 0x0B4841F2u, 0x072AFA42u, 0x030B6CD2u,
    0x1FEF8D22u, 0x1BCE1BB2u, 0x17ACA002u, 0x138D3692u, 0x2374F34Du, 0x275565DDu,
    0x2B37DE6Du, 0x2F1648FDu, 0x33F2A90Du, 0x37D33F9Du, 0x3BB1842Du, 0x3F9012BDu,
    0x027847CDu, 0x0659D15Du, 0x0A3B6AEDu, 0x0E1AFC7Du, 0x12FE1D8Du, 0x16DF8B1Du,
    0x1ABD30ADu, 0x1E9CA63Du, 0x27847CD7u, 0x23A5EA47u, 0x2FC751F7u, 0x2BE6C767u,
    0x37022697u, 0x3323B007u, 0x3F410BB7u, 0x3B609D27u, 0x0688C857u, 0x02A95EC7u,
    0x0ECBE577u, 0x0AEA73E7u, 0x160E9217u, 0x122F0487u, 0x1E4DBF37u, 0x1A6C29A7u,
    0x2A95EC78u, 0x2EB47AE8u, 0x22D6C158u, 0x26F757C8u, 0x3A13B638u, 0x3E3220A8u,
    0x32509B18u, 0x36710D88u, 0x0B9958F8u, 0x0FB8CE68u, 0x03DA75D8u, 0x07FBE348u,
    0x1B1F02B8u, 0x1F3E9428u, 0x135C2F98u, 0x177DB908u, 0x3DA75D89u, 0x3986CB19u,
    0x35E470A9u, 0x31C5E639u, 0x2D2107C9u, 0x29009159u, 0x25622AE9u, 0x2143BC79u,
    0x1CABE909u, 0x188A7F99u, 0x14E8C429u, 0x10C952B9u, 0x0C2DB349u, 0x080C25D9u,
    0x046E9E69u, 0x004F08F9u, 0x30B6CD26u, 0x34975BB6u, 0x38F5E006u, 0x3CD47696u,
    0x20309766u, 0x241101F6u, 0x2873BA46u, 0x2C522CD6u, 0x11BA79A6u, 0x159BEF36u,
    0x19F95486u, 0x1DD8C216u, 0x013C23E6u, 0x051DB576u, 0x097F0EC6u, 0x0D5E9856u,
    0x13C23E6Bu, 0x17E3A8FBu, 0x1B81134Bu, 0x1FA085DBu, 0x0344642Bu, 0x0765F2BBu,
    0x0B07490Bu, 0x0F26DF9Bu, 0x32CE8AEBu, 0x36EF1C7Bu, 0x3A8DA7CBu, 0x3EAC315Bu,
    0x2248D0ABu, 0x2669463Bu, 0x2A0BFD8Bu, 0x2E2A6B1Bu, 0x1ED3AEC4u, 0x1AF23854u,
    0x169083E4u, 0x12B11574u, 0x0E55F484u, 0x0A746214u, 0x0616D9A4u, 0x02374F34u,
    0x3FDF1A44u, 0x3BFE8CD4u, 0x379C3764u, 0x33BDA1F4u, 0x2F594004u, 0x2B78D694u,
    0x271A6D24u, 0x233BFBB4u, 0x09E11F35u, 0x0DC089A5u, 0x01A23215u, 0x0583A485u,
    0x19674575u, 0x1D46D3E5u, 0x11246855u, 0x1505FEC5u, 0x28EDABB5u, 0x2CCC3D25u,
    0x20AE8695u, 0x248F1005u, 0x386BF1F5u, 0x3C4A6765u, 0x3028DCD5u, 0x34094A45u,
    0x04F08F9Au, 0x00D1190Au, 0x0CB3A2BAu, 0x0892342Au, 0x1476D5DAu, 0x1057434Au,
    0x1C35F8FAu, 0x18146E6Au, 0x25FC3B1Au, 0x21DDAD8Au, 0x2DBF163Au, 0x299E80AAu,
    0x357A615Au, 0x315BF7CAu, 0x3D394C7Au, 0x3918DAEAu,
};
inline uint32_t crcNodeTableEx(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kNodeTableEx[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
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
class TokenReader {
public:
    TokenReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ShardRecordEx {
    uint64_t seq{};
    float posY{};
    float yaw{};
    float pitch{};
    uint8_t stance{};
    float velY{};
    uint32_t ammo{};
    uint8_t ping{};
};
inline void write(ContactWriter& w, const ShardRecordEx& s) {
    w.writeVarint(0x38EF);
    w.writeBits(static_cast<uint64_t>(s.seq), 32);
    w.writeFloat(s.posY, -512.0f, 512.0f, 16);
    w.writeFloat(s.yaw, -512.0f, 512.0f, 18);
    w.writeFloat(s.pitch, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.stance), 4);
    w.writeFloat(s.velY, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.ammo), 8);
    w.writeBits(static_cast<uint64_t>(s.ping), 8);
}
inline bool read(TokenReader& r, ShardRecordEx& s) {
    if (r.readVarint() != 0x38EFu) return false;
    s.seq = static_cast<uint64_t>(r.readBits(32));
    s.posY = r.readFloat(-512.0f, 512.0f, 16);
    s.yaw = r.readFloat(-512.0f, 512.0f, 18);
    s.pitch = r.readFloat(-512.0f, 512.0f, 18);
    s.stance = static_cast<uint8_t>(r.readBits(4));
    s.velY = r.readFloat(-512.0f, 512.0f, 14);
    s.ammo = static_cast<uint32_t>(r.readBits(8));
    s.ping = static_cast<uint8_t>(r.readBits(8));
    return !r.bad();
}

} // namespace ath::core
