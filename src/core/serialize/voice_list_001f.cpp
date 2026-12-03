// src/core/serialize/voice_list_001f.cpp
// ath engine 41.30-beta -- core/serialize
#include <functional>
#include <cstring>
#include <array>
#include <cmath>
#include <cstdint>
#include <utility>
#include <new>
#include <mutex>
#include <memory>
#include <algorithm>
#include "ath/core/probe_map_0015.h"
#include "ath/ui/island_filter_009f.h"

namespace ath::core {

static constexpr const char* kBuild_001f = "41.30-beta";

class TileWriterLocal {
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
class HandleReaderLocal {
public:
    HandleReaderLocal(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct EntryRecordLocal {
    float velY{};
    int32_t mask{};
    float velZ{};
    uint16_t anim{};
    uint16_t armor{};
    uint16_t team{};
};
inline void write(TileWriterLocal& w, const EntryRecordLocal& s) {
    w.writeVarint(0xF715);
    w.writeFloat(s.velY, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.mask), 16);
    w.writeFloat(s.velZ, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.anim), 8);
    w.writeBits(static_cast<uint64_t>(s.armor), 16);
    w.writeBits(static_cast<uint64_t>(s.team), 16);
}
inline bool read(HandleReaderLocal& r, EntryRecordLocal& s) {
    if (r.readVarint() != 0xF715u) return false;
    s.velY = r.readFloat(-1024.0f, 1024.0f, 14);
    s.mask = static_cast<int32_t>(r.readBits(16));
    s.velZ = r.readFloat(-360.0f, 360.0f, 14);
    s.anim = static_cast<uint16_t>(r.readBits(8));
    s.armor = static_cast<uint16_t>(r.readBits(16));
    s.team = static_cast<uint16_t>(r.readBits(16));
    return !r.bad();
}

// CellTableStable: reflected CRC table for polynomial 0x54CC9B85.
static const uint32_t kCellTableStable[256] = {
    0x00000000u, 0x5D09C770u, 0x138AB9EBu, 0x4E837E9Bu, 0x271573D6u, 0x7A1CB4A6u,
    0x349FCA3Du, 0x69960D4Du, 0x4E2AE7ACu, 0x132320DCu, 0x5DA05E47u, 0x00A99937u,
    0x693F947Au, 0x3436530Au, 0x7AB52D91u, 0x27BCEAE1u, 0x35CCF853u, 0x68C53F23u,
    0x264641B8u, 0x7B4F86C8u, 0x12D98B85u, 0x4FD04CF5u, 0x0153326Eu, 0x5C5AF51Eu,
    0x7BE61FFFu, 0x26EFD88Fu, 0x686CA614u, 0x35656164u, 0x5CF36C29u, 0x01FAAB59u,
    0x4F79D5C2u, 0x127012B2u, 0x6B99F0A6u, 0x369037D6u, 0x7813494Du, 0x251A8E3Du,
    0x4C8C8370u, 0x11854400u, 0x5F063A9Bu, 0x020FFDEBu, 0x25B3170Au, 0x78BAD07Au,
    0x3639AEE1u, 0x6B306991u, 0x02A664DCu, 0x5FAFA3ACu, 0x112CDD37u, 0x4C251A47u,
    0x5E5508F5u, 0x035CCF85u, 0x4DDFB11Eu, 0x10D6766Eu, 0x79407B23u, 0x2449BC53u,
    0x6ACAC2C8u, 0x37C305B8u, 0x107FEF59u, 0x4D762829u, 0x03F556B2u, 0x5EFC91C2u,
    0x376A9C8Fu, 0x6A635BFFu, 0x24E02564u, 0x79E9E214u, 0x7EAAD647u, 0x23A31137u,
    0x6D206FACu, 0x3029A8DCu, 0x59BFA591u, 0x04B662E1u, 0x4A351C7Au, 0x173CDB0Au,
    0x308031EBu, 0x6D89F69Bu, 0x230A8800u, 0x7E034F70u, 0x1795423Du, 0x4A9C854Du,
    0x041FFBD6u, 0x59163CA6u, 0x4B662E14u, 0x166FE964u, 0x58EC97FFu, 0x05E5508Fu,
    0x6C735DC2u, 0x317A9AB2u, 0x7FF9E429u, 0x22F02359u, 0x054CC9B8u, 0x58450EC8u,
    0x16C67053u, 0x4BCFB723u, 0x2259BA6Eu, 0x7F507D1Eu, 0x31D30385u, 0x6CDAC4F5u,
    0x153326E1u, 0x483AE191u, 0x06B99F0Au, 0x5BB0587Au, 0x32265537u, 0x6F2F9247u,
    0x21ACECDCu, 0x7CA52BACu, 0x5B19C14Du, 0x0610063Du, 0x489378A6u, 0x159ABFD6u,
    0x7C0CB29Bu, 0x210575EBu, 0x6F860B70u, 0x328FCC00u, 0x20FFDEB2u, 0x7DF619C2u,
    0x33756759u, 0x6E7CA029u, 0x07EAAD64u, 0x5AE36A14u, 0x1460148Fu, 0x4969D3FFu,
    0x6ED5391Eu, 0x33DCFE6Eu, 0x7D5F80F5u, 0x20564785u, 0x49C04AC8u, 0x14C98DB8u,
    0x5A4AF323u, 0x07433453u, 0x54CC9B85u, 0x09C55CF5u, 0x4746226Eu, 0x1A4FE51Eu,
    0x73D9E853u, 0x2ED02F23u, 0x605351B8u, 0x3D5A96C8u, 0x1AE67C29u, 0x47EFBB59u,
    0x096CC5C2u, 0x546502B2u, 0x3DF30FFFu, 0x60FAC88Fu, 0x2E79B614u, 0x73707164u,
    0x610063D6u, 0x3C09A4A6u, 0x728ADA3Du, 0x2F831D4Du, 0x46151000u, 0x1B1CD770u,
    0x559FA9EBu, 0x08966E9Bu, 0x2F2A847Au, 0x7223430Au, 0x3CA03D91u, 0x61A9FAE1u,
    0x083FF7ACu, 0x553630DCu, 0x1BB54E47u, 0x46BC8937u, 0x3F556B23u, 0x625CAC53u,
    0x2CDFD2C8u, 0x71D615B8u, 0x184018F5u, 0x4549DF85u, 0x0BCAA11Eu, 0x56C3666Eu,
    0x717F8C8Fu, 0x2C764BFFu, 0x62F53564u, 0x3FFCF214u, 0x566AFF59u, 0x0B633829u,
    0x45E046B2u, 0x18E981C2u, 0x0A999370u, 0x57905400u, 0x19132A9Bu, 0x441AEDEBu,
    0x2D8CE0A6u, 0x708527D6u, 0x3E06594Du, 0x630F9E3Du, 0x44B374DCu, 0x19BAB3ACu,
    0x5739CD37u, 0x0A300A47u, 0x63A6070Au, 0x3EAFC07Au, 0x702CBEE1u, 0x2D257991u,
    0x2A664DC2u, 0x776F8AB2u, 0x39ECF429u, 0x64E53359u, 0x0D733E14u, 0x507AF964u,
    0x1EF987FFu, 0x43F0408Fu, 0x644CAA6Eu, 0x39456D1Eu, 0x77C61385u, 0x2ACFD4F5u,
    0x4359D9B8u, 0x1E501EC8u, 0x50D36053u, 0x0DDAA723u, 0x1FAAB591u, 0x42A372E1u,
    0x0C200C7Au, 0x5129CB0Au, 0x38BFC647u, 0x65B60137u, 0x2B357FACu, 0x763CB8DCu,
    0x5180523Du, 0x0C89954Du, 0x420AEBD6u, 0x1F032CA6u, 0x769521EBu, 0x2B9CE69Bu,
    0x651F9800u, 0x38165F70u, 0x41FFBD64u, 0x1CF67A14u, 0x5275048Fu, 0x0F7CC3FFu,
    0x66EACEB2u, 0x3BE309C2u, 0x75607759u, 0x2869B029u, 0x0FD55AC8u, 0x52DC9DB8u,
    0x1C5FE323u, 0x41562453u, 0x28C0291Eu, 0x75C9EE6Eu, 0x3B4A90F5u, 0x66435785u,
    0x74334537u, 0x293A8247u, 0x67B9FCDCu, 0x3AB03BACu, 0x532636E1u, 0x0E2FF191u,
    0x40AC8F0Au, 0x1DA5487Au, 0x3A19A29Bu, 0x671065EBu, 0x29931B70u, 0x749ADC00u,
    0x1D0CD14Du, 0x4005163Du, 0x0E8668A6u, 0x538FAFD6u,
};
inline uint32_t crcCellTableStable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCellTableStable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// BucketTablePacked: reflected CRC table for polynomial 0xF6894D4F.
static const uint32_t kBucketTablePacked[256] = {
    0x00000000u, 0xB2588F14u, 0x89A384B7u, 0x3BFB0BA3u, 0xFE5593F1u, 0x4C0D1CE5u,
    0x77F61746u, 0xC5AE9852u, 0x11B9BD7Du, 0xA3E13269u, 0x981A39CAu, 0x2A42B6DEu,
    0xEFEC2E8Cu, 0x5DB4A198u, 0x664FAA3Bu, 0xD417252Fu, 0x23737AFAu, 0x912BF5EEu,
    0xAAD0FE4Du, 0x18887159u, 0xDD26E90Bu, 0x6F7E661Fu, 0x54856DBCu, 0xE6DDE2A8u,
    0x32CAC787u, 0x80924893u, 0xBB694330u, 0x0931CC24u, 0xCC9F5476u, 0x7EC7DB62u,
    0x453CD0C1u, 0xF7645FD5u, 0x46E6F5F4u, 0xF4BE7AE0u, 0xCF457143u, 0x7D1DFE57u,
    0xB8B36605u, 0x0AEBE911u, 0x3110E2B2u, 0x83486DA6u, 0x575F4889u, 0xE507C79Du,
    0xDEFCCC3Eu, 0x6CA4432Au, 0xA90ADB78u, 0x1B52546Cu, 0x20A95FCFu, 0x92F1D0DBu,
    0x65958F0Eu, 0xD7CD001Au, 0xEC360BB9u, 0x5E6E84ADu, 0x9BC01CFFu, 0x299893EBu,
    0x12639848u, 0xA03B175Cu, 0x742C3273u, 0xC674BD67u, 0xFD8FB6C4u, 0x4FD739D0u,
    0x8A79A182u, 0x38212E96u, 0x03DA2535u, 0xB182AA21u, 0x8DCDEBE8u, 0x3F9564FCu,
    0x046E6F5Fu, 0xB636E04Bu, 0x73987819u, 0xC1C0F70Du, 0xFA3BFCAEu, 0x486373BAu,
    0x9C745695u, 0x2E2CD981u, 0x15D7D222u, 0xA78F5D36u, 0x6221C564u, 0xD0794A70u,
    0xEB8241D3u, 0x59DACEC7u, 0xAEBE9112u, 0x1CE61E06u, 0x271D15A5u, 0x95459AB1u,
    0x50EB02E3u, 0xE2B38DF7u, 0xD9488654u, 0x6B100940u, 0xBF072C6Fu, 0x0D5FA37Bu,
    0x36A4A8D8u, 0x84FC27CCu, 0x4152BF9Eu, 0xF30A308Au, 0xC8F13B29u, 0x7AA9B43Du,
    0xCB2B1E1Cu, 0x79739108u, 0x42889AABu, 0xF0D015BFu, 0x357E8DEDu, 0x872602F9u,
    0xBCDD095Au, 0x0E85864Eu, 0xDA92A361u, 0x68CA2C75u, 0x533127D6u, 0xE169A8C2u,
    0x24C73090u, 0x969FBF84u, 0xAD64B427u, 0x1F3C3B33u, 0xE85864E6u, 0x5A00EBF2u,
    0x61FBE051u, 0xD3A36F45u, 0x160DF717u, 0xA4557803u, 0x9FAE73A0u, 0x2DF6FCB4u,
    0xF9E1D99Bu, 0x4BB9568Fu, 0x70425D2Cu, 0xC21AD238u, 0x07B44A6Au, 0xB5ECC57Eu,
    0x8E17CEDDu, 0x3C4F41C9u, 0xF6894D4Fu, 0x44D1C25Bu, 0x7F2AC9F8u, 0xCD7246ECu,
    0x08DCDEBEu, 0xBA8451AAu, 0x817F5A09u, 0x3327D51Du, 0xE730F032u, 0x55687F26u,
    0x6E937485u, 0xDCCBFB91u, 0x196563C3u, 0xAB3DECD7u, 0x90C6E774u, 0x229E6860u,
    0xD5FA37B5u, 0x67A2B8A1u, 0x5C59B302u, 0xEE013C16u, 0x2BAFA444u, 0x99F72B50u,
    0xA20C20F3u, 0x1054AFE7u, 0xC4438AC8u, 0x761B05DCu, 0x4DE00E7Fu, 0xFFB8816Bu,
    0x3A161939u, 0x884E962Du, 0xB3B59D8Eu, 0x01ED129Au, 0xB06FB8BBu, 0x023737AFu,
    0x39CC3C0Cu, 0x8B94B318u, 0x4E3A2B4Au, 0xFC62A45Eu, 0xC799AFFDu, 0x75C120E9u,
    0xA1D605C6u, 0x138E8AD2u, 0x28758171u, 0x9A2D0E65u, 0x5F839637u, 0xEDDB1923u,
    0xD6201280u, 0x64789D94u, 0x931CC241u, 0x21444D55u, 0x1ABF46F6u, 0xA8E7C9E2u,
    0x6D4951B0u, 0xDF11DEA4u, 0xE4EAD507u, 0x56B25A13u, 0x82A57F3Cu, 0x30FDF028u,
    0x0B06FB8Bu, 0xB95E749Fu, 0x7CF0ECCDu, 0xCEA863D9u, 0xF553687Au, 0x470BE76Eu,
    0x7B44A6A7u, 0xC91C29B3u, 0xF2E72210u, 0x40BFAD04u, 0x85113556u, 0x3749BA42u,
    0x0CB2B1E1u, 0xBEEA3EF5u, 0x6AFD1BDAu, 0xD8A594CEu, 0xE35E9F6Du, 0x51061079u,
    0x94A8882Bu, 0x26F0073Fu, 0x1D0B0C9Cu, 0xAF538388u, 0x5837DC5Du, 0xEA6F5349u,
    0xD19458EAu, 0x63CCD7FEu, 0xA6624FACu, 0x143AC0B8u, 0x2FC1CB1Bu, 0x9D99440Fu,
    0x498E6120u, 0xFBD6EE34u, 0xC02DE597u, 0x72756A83u, 0xB7DBF2D1u, 0x05837DC5u,
    0x3E787666u, 0x8C20F972u, 0x3DA25353u, 0x8FFADC47u, 0xB401D7E4u, 0x065958F0u,
    0xC3F7C0A2u, 0x71AF4FB6u, 0x4A544415u, 0xF80CCB01u, 0x2C1BEE2Eu, 0x9E43613Au,
    0xA5B86A99u, 0x17E0E58Du, 0xD24E7DDFu, 0x6016F2CBu, 0x5BEDF968u, 0xE9B5767Cu,
    0x1ED129A9u, 0xAC89A6BDu, 0x9772AD1Eu, 0x252A220Au, 0xE084BA58u, 0x52DC354Cu,
    0x69273EEFu, 0xDB7FB1FBu, 0x0F6894D4u, 0xBD301BC0u, 0x86CB1063u, 0x34939F77u,
    0xF13D0725u, 0x43658831u, 0x789E8392u, 0xCAC60C86u,
};
inline uint32_t crcBucketTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBucketTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

class LayerWriterPacked {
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
class RegionReader {
public:
    RegionReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct IslandStatePacked {
    uint32_t anim{};
    float posY{};
    uint64_t armor{};
    uint32_t state{};
    uint16_t team{};
    uint8_t ping{};
    int32_t entityId{};
    int32_t mask{};
    uint64_t ammo{};
};
inline void write(LayerWriterPacked& w, const IslandStatePacked& s) {
    w.writeVarint(0x6283);
    w.writeBits(static_cast<uint64_t>(s.anim), 32);
    w.writeFloat(s.posY, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.armor), 32);
    w.writeBits(static_cast<uint64_t>(s.state), 16);
    w.writeBits(static_cast<uint64_t>(s.team), 8);
    w.writeBits(static_cast<uint64_t>(s.ping), 8);
    w.writeBits(static_cast<uint64_t>(s.entityId), 16);
    w.writeBits(static_cast<uint64_t>(s.mask), 32);
    w.writeBits(static_cast<uint64_t>(s.ammo), 32);
}
inline bool read(RegionReader& r, IslandStatePacked& s) {
    if (r.readVarint() != 0x6283u) return false;
    s.anim = static_cast<uint32_t>(r.readBits(32));
    s.posY = r.readFloat(-512.0f, 512.0f, 18);
    s.armor = static_cast<uint64_t>(r.readBits(32));
    s.state = static_cast<uint32_t>(r.readBits(16));
    s.team = static_cast<uint16_t>(r.readBits(8));
    s.ping = static_cast<uint8_t>(r.readBits(8));
    s.entityId = static_cast<int32_t>(r.readBits(16));
    s.mask = static_cast<int32_t>(r.readBits(32));
    s.ammo = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

// EpochTable: reflected CRC table for polynomial 0x18368ACB.
static const uint32_t kEpochTable[256] = {
    0x00000000u, 0x01D3DF92u, 0x03A7BF24u, 0x027460B6u, 0x074F7E48u, 0x069CA1DAu,
    0x04E8C16Cu, 0x053B1EFEu, 0x0E9EFC90u, 0x0F4D2302u, 0x0D3943B4u, 0x0CEA9C26u,
    0x09D182D8u, 0x08025D4Au, 0x0A763DFCu, 0x0BA5E26Eu, 0x1D3DF920u, 0x1CEE26B2u,
    0x1E9A4604u, 0x1F499996u, 0x1A728768u, 0x1BA158FAu, 0x19D5384Cu, 0x1806E7DEu,
    0x13A305B0u, 0x1270DA22u, 0x1004BA94u, 0x11D76506u, 0x14EC7BF8u, 0x153FA46Au,
    0x174BC4DCu, 0x16981B4Eu, 0x0A16E7D7u, 0x0BC53845u, 0x09B158F3u, 0x08628761u,
    0x0D59999Fu, 0x0C8A460Du, 0x0EFE26BBu, 0x0F2DF929u, 0x04881B47u, 0x055BC4D5u,
    0x072FA463u, 0x06FC7BF1u, 0x03C7650Fu, 0x0214BA9Du, 0x0060DA2Bu, 0x01B305B9u,
    0x172B1EF7u, 0x16F8C165u, 0x148CA1D3u, 0x155F7E41u, 0x106460BFu, 0x11B7BF2Du,
    0x13C3DF9Bu, 0x12100009u, 0x19B5E267u, 0x18663DF5u, 0x1A125D43u, 0x1BC182D1u,
    0x1EFA9C2Fu, 0x1F2943BDu, 0x1D5D230Bu, 0x1C8EFC99u, 0x142DCFAEu, 0x15FE103Cu,
    0x178A708Au, 0x1659AF18u, 0x1362B1E6u, 0x12B16E74u, 0x10C50EC2u, 0x1116D150u,
    0x1AB3333Eu, 0x1B60ECACu, 0x19148C1Au, 0x18C75388u, 0x1DFC4D76u, 0x1C2F92E4u,
    0x1E5BF252u, 0x1F882DC0u, 0x0910368Eu, 0x08C3E91Cu, 0x0AB789AAu, 0x0B645638u,
    0x0E5F48C6u, 0x0F8C9754u, 0x0DF8F7E2u, 0x0C2B2870u, 0x078ECA1Eu, 0x065D158Cu,
    0x0429753Au, 0x05FAAAA8u, 0x00C1B456u, 0x01126BC4u, 0x03660B72u, 0x02B5D4E0u,
    0x1E3B2879u, 0x1FE8F7EBu, 0x1D9C975Du, 0x1C4F48CFu, 0x19745631u, 0x18A789A3u,
    0x1AD3E915u, 0x1B003687u, 0x10A5D4E9u, 0x11760B7Bu, 0x13026BCDu, 0x12D1B45Fu,
    0x17EAAAA1u, 0x16397533u, 0x144D1585u, 0x159ECA17u, 0x0306D159u, 0x02D50ECBu,
    0x00A16E7Du, 0x0172B1EFu, 0x0449AF11u, 0x059A7083u, 0x07EE1035u, 0x063DCFA7u,
    0x0D982DC9u, 0x0C4BF25Bu, 0x0E3F92EDu, 0x0FEC4D7Fu, 0x0AD75381u, 0x0B048C13u,
    0x0970ECA5u, 0x08A33337u, 0x18368ACBu, 0x19E55559u, 0x1B9135EFu, 0x1A42EA7Du,
    0x1F79F483u, 0x1EAA2B11u, 0x1CDE4BA7u, 0x1D0D9435u, 0x16A8765Bu, 0x177BA9C9u,
    0x150FC97Fu, 0x14DC16EDu, 0x11E70813u, 0x1034D781u, 0x1240B737u, 0x139368A5u,
    0x050B73EBu, 0x04D8AC79u, 0x06ACCCCFu, 0x077F135Du, 0x02440DA3u, 0x0397D231u,
    0x01E3B287u, 0x00306D15u, 0x0B958F7Bu, 0x0A4650E9u, 0x0832305Fu, 0x09E1EFCDu,
    0x0CDAF133u, 0x0D092EA1u, 0x0F7D4E17u, 0x0EAE9185u, 0x12206D1Cu, 0x13F3B28Eu,
    0x1187D238u, 0x10540DAAu, 0x156F1354u, 0x14BCCCC6u, 0x16C8AC70u, 0x171B73E2u,
    0x1CBE918Cu, 0x1D6D4E1Eu, 0x1F192EA8u, 0x1ECAF13Au, 0x1BF1EFC4u, 0x1A223056u,
    0x185650E0u, 0x19858F72u, 0x0F1D943Cu, 0x0ECE4BAEu, 0x0CBA2B18u, 0x0D69F48Au,
    0x0852EA74u, 0x098135E6u, 0x0BF55550u, 0x0A268AC2u, 0x018368ACu, 0x0050B73Eu,
    0x0224D788u, 0x03F7081Au, 0x06CC16E4u, 0x071FC976u, 0x056BA9C0u, 0x04B87652u,
    0x0C1B4565u, 0x0DC89AF7u, 0x0FBCFA41u, 0x0E6F25D3u, 0x0B543B2Du, 0x0A87E4BFu,
    0x08F38409u, 0x09205B9Bu, 0x0285B9F5u, 0x03566667u, 0x012206D1u, 0x00F1D943u,
    0x05CAC7BDu, 0x0419182Fu, 0x066D7899u, 0x07BEA70Bu, 0x1126BC45u, 0x10F563D7u,
    0x12810361u, 0x1352DCF3u, 0x1669C20Du, 0x17BA1D9Fu, 0x15CE7D29u, 0x141DA2BBu,
    0x1FB840D5u, 0x1E6B9F47u, 0x1C1FFFF1u, 0x1DCC2063u, 0x18F73E9Du, 0x1924E10Fu,
    0x1B5081B9u, 0x1A835E2Bu, 0x060DA2B2u, 0x07DE7D20u, 0x05AA1D96u, 0x0479C204u,
    0x0142DCFAu, 0x00910368u, 0x02E563DEu, 0x0336BC4Cu, 0x08935E22u, 0x094081B0u,
    0x0B34E106u, 0x0AE73E94u, 0x0FDC206Au, 0x0E0FFFF8u, 0x0C7B9F4Eu, 0x0DA840DCu,
    0x1B305B92u, 0x1AE38400u, 0x1897E4B6u, 0x19443B24u, 0x1C7F25DAu, 0x1DACFA48u,
    0x1FD89AFEu, 0x1E0B456Cu, 0x15AEA702u, 0x147D7890u, 0x16091826u, 0x17DAC7B4u,
    0x12E1D94Au, 0x133206D8u, 0x1146666Eu, 0x1095B9FCu,
};
inline uint32_t crcEpochTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEpochTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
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
struct FrameRecord {
    float velY{};
    float yaw{};
    float posX{};
    uint8_t tick{};
    int32_t ammo{};
    uint16_t armor{};
};
inline void write(SpanWriter& w, const FrameRecord& s) {
    w.writeVarint(0x8B70);
    w.writeFloat(s.velY, -512.0f, 512.0f, 14);
    w.writeFloat(s.yaw, -360.0f, 360.0f, 16);
    w.writeFloat(s.posX, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.tick), 8);
    w.writeBits(static_cast<uint64_t>(s.ammo), 8);
    w.writeBits(static_cast<uint64_t>(s.armor), 8);
}
inline bool read(GlyphReader& r, FrameRecord& s) {
    if (r.readVarint() != 0x8B70u) return false;
    s.velY = r.readFloat(-512.0f, 512.0f, 14);
    s.yaw = r.readFloat(-360.0f, 360.0f, 16);
    s.posX = r.readFloat(-512.0f, 512.0f, 18);
    s.tick = static_cast<uint8_t>(r.readBits(8));
    s.ammo = static_cast<int32_t>(r.readBits(8));
    s.armor = static_cast<uint16_t>(r.readBits(8));
    return !r.bad();
}

// RegionVecLinear: 3-component vector helpers.
struct RegionVecLinear { float x, y, z; };
inline RegionVecLinear operator+(RegionVecLinear a, RegionVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVecLinear operator-(RegionVecLinear a, RegionVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVecLinear operator*(RegionVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVecLinear a, RegionVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVecLinear cross(RegionVecLinear a, RegionVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVecLinear a) { return std::sqrt(dot(a, a)); }
inline RegionVecLinear normalize(RegionVecLinear a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : RegionVecLinear{0, 0, 0}; }
inline RegionVecLinear lerp(RegionVecLinear a, RegionVecLinear b, float t) { return a + (b - a) * t; }

// EpochVec: 3-component vector helpers.
struct EpochVec { float x, y, z; };
inline EpochVec operator+(EpochVec a, EpochVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EpochVec operator-(EpochVec a, EpochVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EpochVec operator*(EpochVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EpochVec a, EpochVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EpochVec cross(EpochVec a, EpochVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EpochVec a) { return std::sqrt(dot(a, a)); }
inline EpochVec normalize(EpochVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : EpochVec{0, 0, 0}; }
inline EpochVec lerp(EpochVec a, EpochVec b, float t) { return a + (b - a) * t; }

// EpochTableDense: reflected CRC table for polynomial 0x4A865329.
static const uint32_t kEpochTableDense[256] = {
    0x00000000u, 0x7A27AC36u, 0x6143FE3Fu, 0x1B645209u, 0x578B5A2Du, 0x2DACF61Bu,
    0x36C8A412u, 0x4CEF0824u, 0x3A1A1209u, 0x403DBE3Fu, 0x5B59EC36u, 0x217E4000u,
    0x6D914824u, 0x17B6E412u, 0x0CD2B61Bu, 0x76F51A2Du, 0x74342412u, 0x0E138824u,
    0x1577DA2Du, 0x6F50761Bu, 0x23BF7E3Fu, 0x5998D209u, 0x42FC8000u, 0x38DB2C36u,
    0x4E2E361Bu, 0x34099A2Du, 0x2F6DC824u, 0x554A6412u, 0x19A56C36u, 0x6382C000u,
    0x78E69209u, 0x02C13E3Fu, 0x7D64EE77u, 0x07434241u, 0x1C271048u, 0x6600BC7Eu,
    0x2AEFB45Au, 0x50C8186Cu, 0x4BAC4A65u, 0x318BE653u, 0x477EFC7Eu, 0x3D595048u,
    0x263D0241u, 0x5C1AAE77u, 0x10F5A653u, 0x6AD20A65u, 0x71B6586Cu, 0x0B91F45Au,
    0x0950CA65u, 0x73776653u, 0x6813345Au, 0x1234986Cu, 0x5EDB9048u, 0x24FC3C7Eu,
    0x3F986E77u, 0x45BFC241u, 0x334AD86Cu, 0x496D745Au, 0x52092653u, 0x282E8A65u,
    0x64C18241u, 0x1EE62E77u, 0x05827C7Eu, 0x7FA5D048u, 0x6FC57ABDu, 0x15E2D68Bu,
    0x0E868482u, 0x74A128B4u, 0x384E2090u, 0x42698CA6u, 0x590DDEAFu, 0x232A7299u,
    0x55DF68B4u, 0x2FF8C482u, 0x349C968Bu, 0x4EBB3ABDu, 0x02543299u, 0x78739EAFu,
    0x6317CCA6u, 0x19306090u, 0x1BF15EAFu, 0x61D6F299u, 0x7AB2A090u, 0x00950CA6u,
    0x4C7A0482u, 0x365DA8B4u, 0x2D39FABDu, 0x571E568Bu, 0x21EB4CA6u, 0x5BCCE090u,
    0x40A8B299u, 0x3A8F1EAFu, 0x7660168Bu, 0x0C47BABDu, 0x1723E8B4u, 0x6D044482u,
    0x12A194CAu, 0x688638FCu, 0x73E26AF5u, 0x09C5C6C3u, 0x452ACEE7u, 0x3F0D62D1u,
    0x246930D8u, 0x5E4E9CEEu, 0x28BB86C3u, 0x529C2AF5u, 0x49F878FCu, 0x33DFD4CAu,
    0x7F30DCEEu, 0x051770D8u, 0x1E7322D1u, 0x64548EE7u, 0x6695B0D8u, 0x1CB21CEEu,
    0x07D64EE7u, 0x7DF1E2D1u, 0x311EEAF5u, 0x4B3946C3u, 0x505D14CAu, 0x2A7AB8FCu,
    0x5C8FA2D1u, 0x26A80EE7u, 0x3DCC5CEEu, 0x47EBF0D8u, 0x0B04F8FCu, 0x712354CAu,
    0x6A4706C3u, 0x1060AAF5u, 0x4A865329u, 0x30A1FF1Fu, 0x2BC5AD16u, 0x51E20120u,
    0x1D0D0904u, 0x672AA532u, 0x7C4EF73Bu, 0x06695B0Du, 0x709C4120u, 0x0ABBED16u,
    0x11DFBF1Fu, 0x6BF81329u, 0x27171B0Du, 0x5D30B73Bu, 0x4654E532u, 0x3C734904u,
    0x3EB2773Bu, 0x4495DB0Du, 0x5FF18904u, 0x25D62532u, 0x69392D16u, 0x131E8120u,
    0x087AD329u, 0x725D7F1Fu, 0x04A86532u, 0x7E8FC904u, 0x65EB9B0Du, 0x1FCC373Bu,
    0x53233F1Fu, 0x29049329u, 0x3260C120u, 0x48476D16u, 0x37E2BD5Eu, 0x4DC51168u,
    0x56A14361u, 0x2C86EF57u, 0x6069E773u, 0x1A4E4B45u, 0x012A194Cu, 0x7B0DB57Au,
    0x0DF8AF57u, 0x77DF0361u, 0x6CBB5168u, 0x169CFD5Eu, 0x5A73F57Au, 0x2054594Cu,
    0x3B300B45u, 0x4117A773u, 0x43D6994Cu, 0x39F1357Au, 0x22956773u, 0x58B2CB45u,
    0x145DC361u, 0x6E7A6F57u, 0x751E3D5Eu, 0x0F399168u, 0x79CC8B45u, 0x03EB2773u,
    0x188F757Au, 0x62A8D94Cu, 0x2E47D168u, 0x54607D5Eu, 0x4F042F57u, 0x35238361u,
    0x25432994u, 0x5F6485A2u, 0x4400D7ABu, 0x3E277B9Du, 0x72C873B9u, 0x08EFDF8Fu,
    0x138B8D86u, 0x69AC21B0u, 0x1F593B9Du, 0x657E97ABu, 0x7E1AC5A2u, 0x043D6994u,
    0x48D261B0u, 0x32F5CD86u, 0x29919F8Fu, 0x53B633B9u, 0x51770D86u, 0x2B50A1B0u,
    0x3034F3B9u, 0x4A135F8Fu, 0x06FC57ABu, 0x7CDBFB9Du, 0x67BFA994u, 0x1D9805A2u,
    0x6B6D1F8Fu, 0x114AB3B9u, 0x0A2EE1B0u, 0x70094D86u, 0x3CE645A2u, 0x46C1E994u,
    0x5DA5BB9Du, 0x278217ABu, 0x5827C7E3u, 0x22006BD5u, 0x396439DCu, 0x434395EAu,
    0x0FAC9DCEu, 0x758B31F8u, 0x6EEF63F1u, 0x14C8CFC7u, 0x623DD5EAu, 0x181A79DCu,
    0x037E2BD5u, 0x795987E3u, 0x35B68FC7u, 0x4F9123F1u, 0x54F571F8u, 0x2ED2DDCEu,
    0x2C13E3F1u, 0x56344FC7u, 0x4D501DCEu, 0x3777B1F8u, 0x7B98B9DCu, 0x01BF15EAu,
    0x1ADB47E3u, 0x60FCEBD5u, 0x1609F1F8u, 0x6C2E5DCEu, 0x774A0FC7u, 0x0D6DA3F1u,
    0x4182ABD5u, 0x3BA507E3u, 0x20C155EAu, 0x5AE6F9DCu,
};
inline uint32_t crcEpochTableDense(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEpochTableDense[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

class InputWriterSparse {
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
class TokenReaderMt {
public:
    TokenReaderMt(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct NodeState {
    uint8_t ammo{};
    uint16_t armor{};
    float pitch{};
    uint32_t health{};
    int32_t tick{};
};
inline void write(InputWriterSparse& w, const NodeState& s) {
    w.writeVarint(0x26B7);
    w.writeBits(static_cast<uint64_t>(s.ammo), 4);
    w.writeBits(static_cast<uint64_t>(s.armor), 4);
    w.writeFloat(s.pitch, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.health), 32);
    w.writeBits(static_cast<uint64_t>(s.tick), 32);
}
inline bool read(TokenReaderMt& r, NodeState& s) {
    if (r.readVarint() != 0x26B7u) return false;
    s.ammo = static_cast<uint8_t>(r.readBits(4));
    s.armor = static_cast<uint16_t>(r.readBits(4));
    s.pitch = r.readFloat(-1024.0f, 1024.0f, 18);
    s.health = static_cast<uint32_t>(r.readBits(32));
    s.tick = static_cast<int32_t>(r.readBits(32));
    return !r.bad();
}

} // namespace ath::core
