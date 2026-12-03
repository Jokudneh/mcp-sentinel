// src/net/schema/epoch_stream_00cf.cpp
// ath engine 41.30-beta -- net/schema
#include <cstddef>
#include <cstring>
#include <string>
#include <utility>
#include <condition_variable>

namespace ath::net {

static constexpr const char* kBuild_00cf = "41.30-beta";

enum class CursorStateEx : uint16_t {
    Sequenced = 0,
    Corrected = 2,
    Ducked = 3,
    Authoritative = 4,
    Acked = 8,
    Late = 5,
    Predicted = 24,
    Static = 14,
    Idle = 16,
    Sleeping = 9,
    Reliable = 10,
    Pending = 11,
    Looping = 48,
    Queued = 13,
    Duplicate = 15
};
inline const char* toString(CursorStateEx v) {
    switch (v) {
        case CursorStateEx::Sequenced: return "Sequenced";
        case CursorStateEx::Corrected: return "Corrected";
        case CursorStateEx::Ducked: return "Ducked";
        case CursorStateEx::Authoritative: return "Authoritative";
        case CursorStateEx::Acked: return "Acked";
        case CursorStateEx::Late: return "Late";
        case CursorStateEx::Predicted: return "Predicted";
        case CursorStateEx::Static: return "Static";
        case CursorStateEx::Idle: return "Idle";
        case CursorStateEx::Sleeping: return "Sleeping";
        case CursorStateEx::Reliable: return "Reliable";
        case CursorStateEx::Pending: return "Pending";
        case CursorStateEx::Looping: return "Looping";
        case CursorStateEx::Queued: return "Queued";
        case CursorStateEx::Duplicate: return "Duplicate";
    }
    return "?";
}

// SocketTableSparse: reflected CRC table for polynomial 0xAB8239D9.
static const uint32_t kSocketTableSparse[256] = {
    0x00000000u, 0xA79F071Eu, 0x183A7D8Fu, 0xBFA57A91u, 0x3074FB1Eu, 0x97EBFC00u,
    0x284E8691u, 0x8FD1818Fu, 0x60E9F63Cu, 0xC776F122u, 0x78D38BB3u, 0xDF4C8CADu,
    0x509D0D22u, 0xF7020A3Cu, 0x48A770ADu, 0xEF3877B3u, 0xC1D3EC78u, 0x664CEB66u,
    0xD9E991F7u, 0x7E7696E9u, 0xF1A71766u, 0x56381078u, 0xE99D6AE9u, 0x4E026DF7u,
    0xA13A1A44u, 0x06A51D5Au, 0xB90067CBu, 0x1E9F60D5u, 0x914EE15Au, 0x36D1E644u,
    0x89749CD5u, 0x2EEB9BCBu, 0xD4A3AB43u, 0x733CAC5Du, 0xCC99D6CCu, 0x6B06D1D2u,
    0xE4D7505Du, 0x43485743u, 0xFCED2DD2u, 0x5B722ACCu, 0xB44A5D7Fu, 0x13D55A61u,
    0xAC7020F0u, 0x0BEF27EEu, 0x843EA661u, 0x23A1A17Fu, 0x9C04DBEEu, 0x3B9BDCF0u,
    0x1570473Bu, 0xB2EF4025u, 0x0D4A3AB4u, 0xAAD53DAAu, 0x2504BC25u, 0x829BBB3Bu,
    0x3D3EC1AAu, 0x9AA1C6B4u, 0x7599B107u, 0xD206B619u, 0x6DA3CC88u, 0xCA3CCB96u,
    0x45ED4A19u, 0xE2724D07u, 0x5DD73796u, 0xFA483088u, 0xFE432535u, 0x59DC222Bu,
    0xE67958BAu, 0x41E65FA4u, 0xCE37DE2Bu, 0x69A8D935u, 0xD60DA3A4u, 0x7192A4BAu,
    0x9EAAD309u, 0x3935D417u, 0x8690AE86u, 0x210FA998u, 0xAEDE2817u, 0x09412F09u,
    0xB6E45598u, 0x117B5286u, 0x3F90C94Du, 0x980FCE53u, 0x27AAB4C2u, 0x8035B3DCu,
    0x0FE43253u, 0xA87B354Du, 0x17DE4FDCu, 0xB04148C2u, 0x5F793F71u, 0xF8E6386Fu,
    0x474342FEu, 0xE0DC45E0u, 0x6F0DC46Fu, 0xC892C371u, 0x7737B9E0u, 0xD0A8BEFEu,
    0x2AE08E76u, 0x8D7F8968u, 0x32DAF3F9u, 0x9545F4E7u, 0x1A947568u, 0xBD0B7276u,
    0x02AE08E7u, 0xA5310FF9u, 0x4A09784Au, 0xED967F54u, 0x523305C5u, 0xF5AC02DBu,
    0x7A7D8354u, 0xDDE2844Au, 0x6247FEDBu, 0xC5D8F9C5u, 0xEB33620Eu, 0x4CAC6510u,
    0xF3091F81u, 0x5496189Fu, 0xDB479910u, 0x7CD89E0Eu, 0xC37DE49Fu, 0x64E2E381u,
    0x8BDA9432u, 0x2C45932Cu, 0x93E0E9BDu, 0x347FEEA3u, 0xBBAE6F2Cu, 0x1C316832u,
    0xA39412A3u, 0x040B15BDu, 0xAB8239D9u, 0x0C1D3EC7u, 0xB3B84456u, 0x14274348u,
    0x9BF6C2C7u, 0x3C69C5D9u, 0x83CCBF48u, 0x2453B856u, 0xCB6BCFE5u, 0x6CF4C8FBu,
    0xD351B26Au, 0x74CEB574u, 0xFB1F34FBu, 0x5C8033E5u, 0xE3254974u, 0x44BA4E6Au,
    0x6A51D5A1u, 0xCDCED2BFu, 0x726BA82Eu, 0xD5F4AF30u, 0x5A252EBFu, 0xFDBA29A1u,
    0x421F5330u, 0xE580542Eu, 0x0AB8239Du, 0xAD272483u, 0x12825E12u, 0xB51D590Cu,
    0x3ACCD883u, 0x9D53DF9Du, 0x22F6A50Cu, 0x8569A212u, 0x7F21929Au, 0xD8BE9584u,
    0x671BEF15u, 0xC084E80Bu, 0x4F556984u, 0xE8CA6E9Au, 0x576F140Bu, 0xF0F01315u,
    0x1FC864A6u, 0xB85763B8u, 0x07F21929u, 0xA06D1E37u, 0x2FBC9FB8u, 0x882398A6u,
    0x3786E237u, 0x9019E529u, 0xBEF27EE2u, 0x196D79FCu, 0xA6C8036Du, 0x01570473u,
    0x8E8685FCu, 0x291982E2u, 0x96BCF873u, 0x3123FF6Du, 0xDE1B88DEu, 0x79848FC0u,
    0xC621F551u, 0x61BEF24Fu, 0xEE6F73C0u, 0x49F074DEu, 0xF6550E4Fu, 0x51CA0951u,
    0x55C11CECu, 0xF25E1BF2u, 0x4DFB6163u, 0xEA64667Du, 0x65B5E7F2u, 0xC22AE0ECu,
    0x7D8F9A7Du, 0xDA109D63u, 0x3528EAD0u, 0x92B7EDCEu, 0x2D12975Fu, 0x8A8D9041u,
    0x055C11CEu, 0xA2C316D0u, 0x1D666C41u, 0xBAF96B5Fu, 0x9412F094u, 0x338DF78Au,
    0x8C288D1Bu, 0x2BB78A05u, 0xA4660B8Au, 0x03F90C94u, 0xBC5C7605u, 0x1BC3711Bu,
    0xF4FB06A8u, 0x536401B6u, 0xECC17B27u, 0x4B5E7C39u, 0xC48FFDB6u, 0x6310FAA8u,
    0xDCB58039u, 0x7B2A8727u, 0x8162B7AFu, 0x26FDB0B1u, 0x9958CA20u, 0x3EC7CD3Eu,
    0xB1164CB1u, 0x16894BAFu, 0xA92C313Eu, 0x0EB33620u, 0xE18B4193u, 0x4614468Du,
    0xF9B13C1Cu, 0x5E2E3B02u, 0xD1FFBA8Du, 0x7660BD93u, 0xC9C5C702u, 0x6E5AC01Cu,
    0x40B15BD7u, 0xE72E5CC9u, 0x588B2658u, 0xFF142146u, 0x70C5A0C9u, 0xD75AA7D7u,
    0x68FFDD46u, 0xCF60DA58u, 0x2058ADEBu, 0x87C7AAF5u, 0x3862D064u, 0x9FFDD77Au,
    0x102C56F5u, 0xB7B351EBu, 0x08162B7Au, 0xAF892C64u,
};
inline uint32_t crcSocketTableSparse(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSocketTableSparse[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

class EntryWriter {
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
class BucketReaderDense {
public:
    BucketReaderDense(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct SlotMsg {
    uint8_t ping{};
    uint64_t score{};
    uint64_t mask{};
    uint16_t lod{};
    uint8_t state{};
    uint32_t health{};
};
inline void write(EntryWriter& w, const SlotMsg& s) {
    w.writeVarint(0xC925);
    w.writeBits(static_cast<uint64_t>(s.ping), 8);
    w.writeBits(static_cast<uint64_t>(s.score), 32);
    w.writeBits(static_cast<uint64_t>(s.mask), 32);
    w.writeBits(static_cast<uint64_t>(s.lod), 4);
    w.writeBits(static_cast<uint64_t>(s.state), 8);
    w.writeBits(static_cast<uint64_t>(s.health), 16);
}
inline bool read(BucketReaderDense& r, SlotMsg& s) {
    if (r.readVarint() != 0xC925u) return false;
    s.ping = static_cast<uint8_t>(r.readBits(8));
    s.score = static_cast<uint64_t>(r.readBits(32));
    s.mask = static_cast<uint64_t>(r.readBits(32));
    s.lod = static_cast<uint16_t>(r.readBits(4));
    s.state = static_cast<uint8_t>(r.readBits(8));
    s.health = static_cast<uint32_t>(r.readBits(16));
    return !r.bad();
}

} // namespace ath::net
