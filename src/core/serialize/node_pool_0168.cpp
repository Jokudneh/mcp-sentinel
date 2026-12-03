// src/core/serialize/node_pool_0168.cpp
// ath engine 41.30-beta -- core/serialize
#include <mutex>
#include <cstdint>
#include <condition_variable>
#include <algorithm>
#include <string>
#include <new>
#include <cstring>
#include "ath/render/lane_scheduler_00d7.h"

namespace ath::core {

static constexpr const char* kBuild_0168 = "41.30-beta";

class ReplicaWriter {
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
class TicketReaderStable {
public:
    TicketReaderStable(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct CursorRecord {
    uint16_t armor{};
    float posY{};
    uint8_t state{};
    uint16_t stance{};
    uint8_t weapon{};
    uint32_t health{};
    float posZ{};
    float yaw{};
    float pitch{};
};
inline void write(ReplicaWriter& w, const CursorRecord& s) {
    w.writeVarint(0xD71A);
    w.writeBits(static_cast<uint64_t>(s.armor), 4);
    w.writeFloat(s.posY, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.state), 4);
    w.writeBits(static_cast<uint64_t>(s.stance), 8);
    w.writeBits(static_cast<uint64_t>(s.weapon), 4);
    w.writeBits(static_cast<uint64_t>(s.health), 32);
    w.writeFloat(s.posZ, -360.0f, 360.0f, 16);
    w.writeFloat(s.yaw, -360.0f, 360.0f, 18);
    w.writeFloat(s.pitch, -1024.0f, 1024.0f, 16);
}
inline bool read(TicketReaderStable& r, CursorRecord& s) {
    if (r.readVarint() != 0xD71Au) return false;
    s.armor = static_cast<uint16_t>(r.readBits(4));
    s.posY = r.readFloat(-512.0f, 512.0f, 16);
    s.state = static_cast<uint8_t>(r.readBits(4));
    s.stance = static_cast<uint16_t>(r.readBits(8));
    s.weapon = static_cast<uint8_t>(r.readBits(4));
    s.health = static_cast<uint32_t>(r.readBits(32));
    s.posZ = r.readFloat(-360.0f, 360.0f, 16);
    s.yaw = r.readFloat(-360.0f, 360.0f, 18);
    s.pitch = r.readFloat(-1024.0f, 1024.0f, 16);
    return !r.bad();
}

// InputTablePacked: reflected CRC table for polynomial 0x2ED8AB25.
static const uint32_t kInputTablePacked[256] = {
    0x00000000u, 0x3DFFFD70u, 0x264EACABu, 0x1BB151DBu, 0x112C0F1Du, 0x2CD3F26Du,
    0x3762A3B6u, 0x0A9D5EC6u, 0x22581E3Au, 0x1FA7E34Au, 0x0416B291u, 0x39E94FE1u,
    0x33741127u, 0x0E8BEC57u, 0x153ABD8Cu, 0x28C540FCu, 0x19016A3Fu, 0x24FE974Fu,
    0x3F4FC694u, 0x02B03BE4u, 0x082D6522u, 0x35D29852u, 0x2E63C989u, 0x139C34F9u,
    0x3B597405u, 0x06A68975u, 0x1D17D8AEu, 0x20E825DEu, 0x2A757B18u, 0x178A8668u,
    0x0C3BD7B3u, 0x31C42AC3u, 0x3202D47Eu, 0x0FFD290Eu, 0x144C78D5u, 0x29B385A5u,
    0x232EDB63u, 0x1ED12613u, 0x056077C8u, 0x389F8AB8u, 0x105ACA44u, 0x2DA53734u,
    0x361466EFu, 0x0BEB9B9Fu, 0x0176C559u, 0x3C893829u, 0x273869F2u, 0x1AC79482u,
    0x2B03BE41u, 0x16FC4331u, 0x0D4D12EAu, 0x30B2EF9Au, 0x3A2FB15Cu, 0x07D04C2Cu,
    0x1C611DF7u, 0x219EE087u, 0x095BA07Bu, 0x34A45D0Bu, 0x2F150CD0u, 0x12EAF1A0u,
    0x1877AF66u, 0x25885216u, 0x3E3903CDu, 0x03C6FEBDu, 0x39B4FEB7u, 0x044B03C7u,
    0x1FFA521Cu, 0x2205AF6Cu, 0x2898F1AAu, 0x15670CDAu, 0x0ED65D01u, 0x3329A071u,
    0x1BECE08Du, 0x26131DFDu, 0x3DA24C26u, 0x005DB156u, 0x0AC0EF90u, 0x373F12E0u,
    0x2C8E433Bu, 0x1171BE4Bu, 0x20B59488u, 0x1D4A69F8u, 0x06FB3823u, 0x3B04C553u,
    0x31999B95u, 0x0C6666E5u, 0x17D7373Eu, 0x2A28CA4Eu, 0x02ED8AB2u, 0x3F1277C2u,
    0x24A32619u, 0x195CDB69u, 0x13C185AFu, 0x2E3E78DFu, 0x358F2904u, 0x0870D474u,
    0x0BB62AC9u, 0x3649D7B9u, 0x2DF88662u, 0x10077B12u, 0x1A9A25D4u, 0x2765D8A4u,
    0x3CD4897Fu, 0x012B740Fu, 0x29EE34F3u, 0x1411C983u, 0x0FA09858u, 0x325F6528u,
    0x38C23BEEu, 0x053DC69Eu, 0x1E8C9745u, 0x23736A35u, 0x12B740F6u, 0x2F48BD86u,
    0x34F9EC5Du, 0x0906112Du, 0x039B4FEBu, 0x3E64B29Bu, 0x25D5E340u, 0x182A1E30u,
    0x30EF5ECCu, 0x0D10A3BCu, 0x16A1F267u, 0x2B5E0F17u, 0x21C351D1u, 0x1C3CACA1u,
    0x078DFD7Au, 0x3A72000Au, 0x2ED8AB25u, 0x13275655u, 0x0896078Eu, 0x3569FAFEu,
    0x3FF4A438u, 0x020B5948u, 0x19BA0893u, 0x2445F5E3u, 0x0C80B51Fu, 0x317F486Fu,
    0x2ACE19B4u, 0x1731E4C4u, 0x1DACBA02u, 0x20534772u, 0x3BE216A9u, 0x061DEBD9u,
    0x37D9C11Au, 0x0A263C6Au, 0x11976DB1u, 0x2C6890C1u, 0x26F5CE07u, 0x1B0A3377u,
    0x00BB62ACu, 0x3D449FDCu, 0x1581DF20u, 0x287E2250u, 0x33CF738Bu, 0x0E308EFBu,
    0x04ADD03Du, 0x39522D4Du, 0x22E37C96u, 0x1F1C81E6u, 0x1CDA7F5Bu, 0x2125822Bu,
    0x3A94D3F0u, 0x076B2E80u, 0x0DF67046u, 0x30098D36u, 0x2BB8DCEDu, 0x1647219Du,
    0x3E826161u, 0x037D9C11u, 0x18CCCDCAu, 0x253330BAu, 0x2FAE6E7Cu, 0x1251930Cu,
    0x09E0C2D7u, 0x341F3FA7u, 0x05DB1564u, 0x3824E814u, 0x2395B9CFu, 0x1E6A44BFu,
    0x14F71A79u, 0x2908E709u, 0x32B9B6D2u, 0x0F464BA2u, 0x27830B5Eu, 0x1A7CF62Eu,
    0x01CDA7F5u, 0x3C325A85u, 0x36AF0443u, 0x0B50F933u, 0x10E1A8E8u, 0x2D1E5598u,
    0x176C5592u, 0x2A93A8E2u, 0x3122F939u, 0x0CDD0449u, 0x06405A8Fu, 0x3BBFA7FFu,
    0x200EF624u, 0x1DF10B54u, 0x35344BA8u, 0x08CBB6D8u, 0x137AE703u, 0x2E851A73u,
    0x241844B5u, 0x19E7B9C5u, 0x0256E81Eu, 0x3FA9156Eu, 0x0E6D3FADu, 0x3392C2DDu,
    0x28239306u, 0x15DC6E76u, 0x1F4130B0u, 0x22BECDC0u, 0x390F9C1Bu, 0x04F0616Bu,
    0x2C352197u, 0x11CADCE7u, 0x0A7B8D3Cu, 0x3784704Cu, 0x3D192E8Au, 0x00E6D3FAu,
    0x1B578221u, 0x26A87F51u, 0x256E81ECu, 0x18917C9Cu, 0x03202D47u, 0x3EDFD037u,
    0x34428EF1u, 0x09BD7381u, 0x120C225Au, 0x2FF3DF2Au, 0x07369FD6u, 0x3AC962A6u,
    0x2178337Du, 0x1C87CE0Du, 0x161A90CBu, 0x2BE56DBBu, 0x30543C60u, 0x0DABC110u,
    0x3C6FEBD3u, 0x019016A3u, 0x1A214778u, 0x27DEBA08u, 0x2D43E4CEu, 0x10BC19BEu,
    0x0B0D4865u, 0x36F2B515u, 0x1E37F5E9u, 0x23C80899u, 0x38795942u, 0x0586A432u,
    0x0F1BFAF4u, 0x32E40784u, 0x2955565Fu, 0x14AAAB2Fu,
};
inline uint32_t crcInputTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kInputTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ContactTable: reflected CRC table for polynomial 0x1589A847.
static const uint32_t kContactTable[256] = {
    0x00000000u, 0x1227C2AFu, 0x0F5CD5D1u, 0x1D7B177Eu, 0x1EB9ABA2u, 0x0C9E690Du,
    0x11E57E73u, 0x03C2BCDCu, 0x166007CBu, 0x0447C564u, 0x193CD21Au, 0x0B1B10B5u,
    0x08D9AC69u, 0x1AFE6EC6u, 0x078579B8u, 0x15A2BB17u, 0x07D35F19u, 0x15F49DB6u,
    0x088F8AC8u, 0x1AA84867u, 0x196AF4BBu, 0x0B4D3614u, 0x1636216Au, 0x0411E3C5u,
    0x11B358D2u, 0x03949A7Du, 0x1EEF8D03u, 0x0CC84FACu, 0x0F0AF370u, 0x1D2D31DFu,
    0x005626A1u, 0x1271E40Eu, 0x0FA6BE32u, 0x1D817C9Du, 0x00FA6BE3u, 0x12DDA94Cu,
    0x111F1590u, 0x0338D73Fu, 0x1E43C041u, 0x0C6402EEu, 0x19C6B9F9u, 0x0BE17B56u,
    0x169A6C28u, 0x04BDAE87u, 0x077F125Bu, 0x1558D0F4u, 0x0823C78Au, 0x1A040525u,
    0x0875E12Bu, 0x1A522384u, 0x072934FAu, 0x150EF655u, 0x16CC4A89u, 0x04EB8826u,
    0x19909F58u, 0x0BB75DF7u, 0x1E15E6E0u, 0x0C32244Fu, 0x11493331u, 0x036EF19Eu,
    0x00AC4D42u, 0x128B8FEDu, 0x0FF09893u, 0x1DD75A3Cu, 0x1F4D7C64u, 0x0D6ABECBu,
    0x1011A9B5u, 0x02366B1Au, 0x01F4D7C6u, 0x13D31569u, 0x0EA80217u, 0x1C8FC0B8u,
    0x092D7BAFu, 0x1B0AB900u, 0x0671AE7Eu, 0x14566CD1u, 0x1794D00Du, 0x05B312A2u,
    0x18C805DCu, 0x0AEFC773u, 0x189E237Du, 0x0AB9E1D2u, 0x17C2F6ACu, 0x05E53403u,
    0x062788DFu, 0x14004A70u, 0x097B5D0Eu, 0x1B5C9FA1u, 0x0EFE24B6u, 0x1CD9E619u,
    0x01A2F167u, 0x138533C8u, 0x10478F14u, 0x02604DBBu, 0x1F1B5AC5u, 0x0D3C986Au,
    0x10EBC256u, 0x02CC00F9u, 0x1FB71787u, 0x0D90D528u, 0x0E5269F4u, 0x1C75AB5Bu,
    0x010EBC25u, 0x13297E8Au, 0x068BC59Du, 0x14AC0732u, 0x09D7104Cu, 0x1BF0D2E3u,
    0x18326E3Fu, 0x0A15AC90u, 0x176EBBEEu, 0x05497941u, 0x17389D4Fu, 0x051F5FE0u,
    0x1864489Eu, 0x0A438A31u, 0x098136EDu, 0x1BA6F442u, 0x06DDE33Cu, 0x14FA2193u,
    0x01589A84u, 0x137F582Bu, 0x0E044F55u, 0x1C238DFAu, 0x1FE13126u, 0x0DC6F389u,
    0x10BDE4F7u, 0x029A2658u, 0x1589A847u, 0x07AE6AE8u, 0x1AD57D96u, 0x08F2BF39u,
    0x0B3003E5u, 0x1917C14Au, 0x046CD634u, 0x164B149Bu, 0x03E9AF8Cu, 0x11CE6D23u,
    0x0CB57A5Du, 0x1E92B8F2u, 0x1D50042Eu, 0x0F77C681u, 0x120CD1FFu, 0x002B1350u,
    0x125AF75Eu, 0x007D35F1u, 0x1D06228Fu, 0x0F21E020u, 0x0CE35CFCu, 0x1EC49E53u,
    0x03BF892Du, 0x11984B82u, 0x043AF095u, 0x161D323Au, 0x0B662544u, 0x1941E7EBu,
    0x1A835B37u, 0x08A49998u, 0x15DF8EE6u, 0x07F84C49u, 0x1A2F1675u, 0x0808D4DAu,
    0x1573C3A4u, 0x0754010Bu, 0x0496BDD7u, 0x16B17F78u, 0x0BCA6806u, 0x19EDAAA9u,
    0x0C4F11BEu, 0x1E68D311u, 0x0313C46Fu, 0x113406C0u, 0x12F6BA1Cu, 0x00D178B3u,
    0x1DAA6FCDu, 0x0F8DAD62u, 0x1DFC496Cu, 0x0FDB8BC3u, 0x12A09CBDu, 0x00875E12u,
    0x0345E2CEu, 0x11622061u, 0x0C19371Fu, 0x1E3EF5B0u, 0x0B9C4EA7u, 0x19BB8C08u,
    0x04C09B76u, 0x16E759D9u, 0x1525E505u, 0x070227AAu, 0x1A7930D4u, 0x085EF27Bu,
    0x0AC4D423u, 0x18E3168Cu, 0x059801F2u, 0x17BFC35Du, 0x147D7F81u, 0x065ABD2Eu,
    0x1B21AA50u, 0x090668FFu, 0x1CA4D3E8u, 0x0E831147u, 0x13F80639u, 0x01DFC496u,
    0x021D784Au, 0x103ABAE5u, 0x0D41AD9Bu, 0x1F666F34u, 0x0D178B3Au, 0x1F304995u,
    0x024B5EEBu, 0x106C9C44u, 0x13AE2098u, 0x0189E237u, 0x1CF2F549u, 0x0ED537E6u,
    0x1B778CF1u, 0x09504E5Eu, 0x142B5920u, 0x060C9B8Fu, 0x05CE2753u, 0x17E9E5FCu,
    0x0A92F282u, 0x18B5302Du, 0x05626A11u, 0x1745A8BEu, 0x0A3EBFC0u, 0x18197D6Fu,
    0x1BDBC1B3u, 0x09FC031Cu, 0x14871462u, 0x06A0D6CDu, 0x13026DDAu, 0x0125AF75u,
    0x1C5EB80Bu, 0x0E797AA4u, 0x0DBBC678u, 0x1F9C04D7u, 0x02E713A9u, 0x10C0D106u,
    0x02B13508u, 0x1096F7A7u, 0x0DEDE0D9u, 0x1FCA2276u, 0x1C089EAAu, 0x0E2F5C05u,
    0x13544B7Bu, 0x017389D4u, 0x14D132C3u, 0x06F6F06Cu, 0x1B8DE712u, 0x09AA25BDu,
    0x0A689961u, 0x184F5BCEu, 0x05344CB0u, 0x17138E1Fu,
};
inline uint32_t crcContactTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kContactTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class TokenMode : uint16_t {
    Retired = 0,
    Resolved = 4,
    Authoritative = 2,
    Faded = 3,
    Dirty = 5,
    Sequenced = 6,
    Stalled = 12,
    Looping = 14,
    Locked = 16,
    Duplicate = 36,
    Draining = 40,
    Unreliable = 22,
    Culled = 13,
    Ordered = 15,
    Acked = 28,
    None = 60
};
inline const char* toString(TokenMode v) {
    switch (v) {
        case TokenMode::Retired: return "Retired";
        case TokenMode::Resolved: return "Resolved";
        case TokenMode::Authoritative: return "Authoritative";
        case TokenMode::Faded: return "Faded";
        case TokenMode::Dirty: return "Dirty";
        case TokenMode::Sequenced: return "Sequenced";
        case TokenMode::Stalled: return "Stalled";
        case TokenMode::Looping: return "Looping";
        case TokenMode::Locked: return "Locked";
        case TokenMode::Duplicate: return "Duplicate";
        case TokenMode::Draining: return "Draining";
        case TokenMode::Unreliable: return "Unreliable";
        case TokenMode::Culled: return "Culled";
        case TokenMode::Ordered: return "Ordered";
        case TokenMode::Acked: return "Acked";
        case TokenMode::None: return "None";
    }
    return "?";
}

inline uint32_t hashEntryMixStable(const void* data, size_t n, uint32_t seed = 0x3827B2B0u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xFAFF4F27u; k = (k << 14) | (k >> 18); k *= 0xF2A3097Fu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xF7B35B3Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xFAFF4F27u; t = (t << 14) | (t >> 18); t *= 0xF2A3097Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

class VoiceWriterLocal {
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
class VoiceReaderShared {
public:
    VoiceReaderShared(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct CellRecordSparse {
    uint8_t weapon{};
    uint32_t tick{};
    int32_t flags{};
    float yaw{};
    uint64_t entityId{};
    uint8_t anim{};
};
inline void write(VoiceWriterLocal& w, const CellRecordSparse& s) {
    w.writeVarint(0x6CEA);
    w.writeBits(static_cast<uint64_t>(s.weapon), 4);
    w.writeBits(static_cast<uint64_t>(s.tick), 32);
    w.writeBits(static_cast<uint64_t>(s.flags), 32);
    w.writeFloat(s.yaw, -512.0f, 512.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.entityId), 32);
    w.writeBits(static_cast<uint64_t>(s.anim), 4);
}
inline bool read(VoiceReaderShared& r, CellRecordSparse& s) {
    if (r.readVarint() != 0x6CEAu) return false;
    s.weapon = static_cast<uint8_t>(r.readBits(4));
    s.tick = static_cast<uint32_t>(r.readBits(32));
    s.flags = static_cast<int32_t>(r.readBits(32));
    s.yaw = r.readFloat(-512.0f, 512.0f, 18);
    s.entityId = static_cast<uint64_t>(r.readBits(32));
    s.anim = static_cast<uint8_t>(r.readBits(4));
    return !r.bad();
}

// SlotSinkShared: ring of formatted log records; oldest overwritten when full.
class SlotSinkShared {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashAnchorMix(const void* data, size_t n, uint32_t seed = 0xB15E4A4Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD0839E61u; k = (k << 11) | (k >> 21); k *= 0x51B7697Fu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x34D41113u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD0839E61u; t = (t << 11) | (t >> 21); t *= 0x51B7697Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashVoiceMix(const void* data, size_t n, uint32_t seed = 0x9F3DBF2Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x965B7499u; k = (k << 16) | (k >> 16); k *= 0xBECEE427u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xA4D39983u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x965B7499u; t = (t << 16) | (t >> 16); t *= 0xBECEE427u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class EpochKind : uint16_t {
    Predicted = 0,
    Ordered = 4,
    Unique = 2,
    Active = 12,
    Idle = 5,
    OneShot = 10,
    Open = 13,
    Stalled = 28,
    Dirty = 16,
    Draining = 18,
    Shared = 40,
    Muted = 44,
    None = 48,
    Kinematic = 26,
    Interpolated = 56,
    Faded = 15,
    Visible = 64,
    Lost = 68,
    Duplicate = 19,
    Static = 38,
    Looping = 41,
    Ready = 21,
    Ducked = 22,
    Acked = 92,
    Culled = 96,
    Sequenced = 100,
    Occluded = 52,
    Clean = 27,
    Corrected = 29,
    Sleeping = 58
};
inline const char* toString(EpochKind v) {
    switch (v) {
        case EpochKind::Predicted: return "Predicted";
        case EpochKind::Ordered: return "Ordered";
        case EpochKind::Unique: return "Unique";
        case EpochKind::Active: return "Active";
        case EpochKind::Idle: return "Idle";
        case EpochKind::OneShot: return "OneShot";
        case EpochKind::Open: return "Open";
        case EpochKind::Stalled: return "Stalled";
        case EpochKind::Dirty: return "Dirty";
        case EpochKind::Draining: return "Draining";
        case EpochKind::Shared: return "Shared";
        case EpochKind::Muted: return "Muted";
        case EpochKind::None: return "None";
        case EpochKind::Kinematic: return "Kinematic";
        case EpochKind::Interpolated: return "Interpolated";
        case EpochKind::Faded: return "Faded";
        case EpochKind::Visible: return "Visible";
        case EpochKind::Lost: return "Lost";
        case EpochKind::Duplicate: return "Duplicate";
        case EpochKind::Static: return "Static";
        case EpochKind::Looping: return "Looping";
        case EpochKind::Ready: return "Ready";
        case EpochKind::Ducked: return "Ducked";
        case EpochKind::Acked: return "Acked";
        case EpochKind::Culled: return "Culled";
        case EpochKind::Sequenced: return "Sequenced";
        case EpochKind::Occluded: return "Occluded";
        case EpochKind::Clean: return "Clean";
        case EpochKind::Corrected: return "Corrected";
        case EpochKind::Sleeping: return "Sleeping";
    }
    return "?";
}

class InputWriter {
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
class HandleReaderLinear {
public:
    HandleReaderLinear(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct HandleRecordLite {
    float posX{};
    uint16_t flags{};
    float velX{};
    float pitch{};
    uint8_t entityId{};
};
inline void write(InputWriter& w, const HandleRecordLite& s) {
    w.writeVarint(0x9381);
    w.writeFloat(s.posX, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.flags), 4);
    w.writeFloat(s.velX, -1024.0f, 1024.0f, 16);
    w.writeFloat(s.pitch, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.entityId), 4);
}
inline bool read(HandleReaderLinear& r, HandleRecordLite& s) {
    if (r.readVarint() != 0x9381u) return false;
    s.posX = r.readFloat(-512.0f, 512.0f, 16);
    s.flags = static_cast<uint16_t>(r.readBits(4));
    s.velX = r.readFloat(-1024.0f, 1024.0f, 16);
    s.pitch = r.readFloat(-360.0f, 360.0f, 18);
    s.entityId = static_cast<uint8_t>(r.readBits(4));
    return !r.bad();
}

inline uint32_t hashHandleMix(const void* data, size_t n, uint32_t seed = 0x7BB29030u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x145FCC61u; k = (k << 15) | (k >> 17); k *= 0xF0BCADD5u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xD718698Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x145FCC61u; t = (t << 15) | (t >> 17); t *= 0xF0BCADD5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashEntryMixPacked(const void* data, size_t n, uint32_t seed = 0xD5BC3A95u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xBF2373E1u; k = (k << 15) | (k >> 17); k *= 0x458E4F07u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xE49D4110u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xBF2373E1u; t = (t << 15) | (t >> 17); t *= 0x458E4F07u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// RegionVec: 3-component vector helpers.
struct RegionVec { float x, y, z; };
inline RegionVec operator+(RegionVec a, RegionVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVec operator-(RegionVec a, RegionVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVec operator*(RegionVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVec a, RegionVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVec cross(RegionVec a, RegionVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVec a) { return std::sqrt(dot(a, a)); }
inline RegionVec normalize(RegionVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : RegionVec{0, 0, 0}; }
inline RegionVec lerp(RegionVec a, RegionVec b, float t) { return a + (b - a) * t; }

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
class LayerReader {
public:
    LayerReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct FrameState {
    uint64_t seq{};
    uint8_t team{};
    uint64_t health{};
    uint8_t anim{};
    int32_t entityId{};
    uint64_t state{};
    int32_t score{};
    uint64_t tick{};
    int32_t mask{};
};
inline void write(TicketWriter& w, const FrameState& s) {
    w.writeVarint(0xE40F);
    w.writeBits(static_cast<uint64_t>(s.seq), 32);
    w.writeBits(static_cast<uint64_t>(s.team), 8);
    w.writeBits(static_cast<uint64_t>(s.health), 32);
    w.writeBits(static_cast<uint64_t>(s.anim), 4);
    w.writeBits(static_cast<uint64_t>(s.entityId), 16);
    w.writeBits(static_cast<uint64_t>(s.state), 32);
    w.writeBits(static_cast<uint64_t>(s.score), 32);
    w.writeBits(static_cast<uint64_t>(s.tick), 32);
    w.writeBits(static_cast<uint64_t>(s.mask), 32);
}
inline bool read(LayerReader& r, FrameState& s) {
    if (r.readVarint() != 0xE40Fu) return false;
    s.seq = static_cast<uint64_t>(r.readBits(32));
    s.team = static_cast<uint8_t>(r.readBits(8));
    s.health = static_cast<uint64_t>(r.readBits(32));
    s.anim = static_cast<uint8_t>(r.readBits(4));
    s.entityId = static_cast<int32_t>(r.readBits(16));
    s.state = static_cast<uint64_t>(r.readBits(32));
    s.score = static_cast<int32_t>(r.readBits(32));
    s.tick = static_cast<uint64_t>(r.readBits(32));
    s.mask = static_cast<int32_t>(r.readBits(32));
    return !r.bad();
}

// IslandTable: reflected CRC table for polynomial 0x9F72C4EF.
static const uint32_t kIslandTable[256] = {
    0x00000000u, 0xBBED5B4Eu, 0x493F3F43u, 0xF2D2640Du, 0x927E7E86u, 0x299325C8u,
    0xDB4141C5u, 0x60AC1A8Bu, 0x1A1974D3u, 0xA1F42F9Du, 0x53264B90u, 0xE8CB10DEu,
    0x88670A55u, 0x338A511Bu, 0xC1583516u, 0x7AB56E58u, 0x3432E9A6u, 0x8FDFB2E8u,
    0x7D0DD6E5u, 0xC6E08DABu, 0xA64C9720u, 0x1DA1CC6Eu, 0xEF73A863u, 0x549EF32Du,
    0x2E2B9D75u, 0x95C6C63Bu, 0x6714A236u, 0xDCF9F978u, 0xBC55E3F3u, 0x07B8B8BDu,
    0xF56ADCB0u, 0x4E8787FEu, 0x6865D34Cu, 0xD3888802u, 0x215AEC0Fu, 0x9AB7B741u,
    0xFA1BADCAu, 0x41F6F684u, 0xB3249289u, 0x08C9C9C7u, 0x727CA79Fu, 0xC991FCD1u,
    0x3B4398DCu, 0x80AEC392u, 0xE002D919u, 0x5BEF8257u, 0xA93DE65Au, 0x12D0BD14u,
    0x5C573AEAu, 0xE7BA61A4u, 0x156805A9u, 0xAE855EE7u, 0xCE29446Cu, 0x75C41F22u,
    0x87167B2Fu, 0x3CFB2061u, 0x464E4E39u, 0xFDA31577u, 0x0F71717Au, 0xB49C2A34u,
    0xD43030BFu, 0x6FDD6BF1u, 0x9D0F0FFCu, 0x26E254B2u, 0xD0CBA698u, 0x6B26FDD6u,
    0x99F499DBu, 0x2219C295u, 0x42B5D81Eu, 0xF9588350u, 0x0B8AE75Du, 0xB067BC13u,
    0xCAD2D24Bu, 0x713F8905u, 0x83EDED08u, 0x3800B646u, 0x58ACACCDu, 0xE341F783u,
    0x1193938Eu, 0xAA7EC8C0u, 0xE4F94F3Eu, 0x5F141470u, 0xADC6707Du, 0x162B2B33u,
    0x768731B8u, 0xCD6A6AF6u, 0x3FB80EFBu, 0x845555B5u, 0xFEE03BEDu, 0x450D60A3u,
    0xB7DF04AEu, 0x0C325FE0u, 0x6C9E456Bu, 0xD7731E25u, 0x25A17A28u, 0x9E4C2166u,
    0xB8AE75D4u, 0x03432E9Au, 0xF1914A97u, 0x4A7C11D9u, 0x2AD00B52u, 0x913D501Cu,
    0x63EF3411u, 0xD8026F5Fu, 0xA2B70107u, 0x195A5A49u, 0xEB883E44u, 0x5065650Au,
    0x30C97F81u, 0x8B2424CFu, 0x79F640C2u, 0xC21B1B8Cu, 0x8C9C9C72u, 0x3771C73Cu,
    0xC5A3A331u, 0x7E4EF87Fu, 0x1EE2E2F4u, 0xA50FB9BAu, 0x57DDDDB7u, 0xEC3086F9u,
    0x9685E8A1u, 0x2D68B3EFu, 0xDFBAD7E2u, 0x64578CACu, 0x04FB9627u, 0xBF16CD69u,
    0x4DC4A964u, 0xF629F22Au, 0x9F72C4EFu, 0x249F9FA1u, 0xD64DFBACu, 0x6DA0A0E2u,
    0x0D0CBA69u, 0xB6E1E127u, 0x4433852Au, 0xFFDEDE64u, 0x856BB03Cu, 0x3E86EB72u,
    0xCC548F7Fu, 0x77B9D431u, 0x1715CEBAu, 0xACF895F4u, 0x5E2AF1F9u, 0xE5C7AAB7u,
    0xAB402D49u, 0x10AD7607u, 0xE27F120Au, 0x59924944u, 0x393E53CFu, 0x82D30881u,
    0x70016C8Cu, 0xCBEC37C2u, 0xB159599Au, 0x0AB402D4u, 0xF86666D9u, 0x438B3D97u,
    0x2327271Cu, 0x98CA7C52u, 0x6A18185Fu, 0xD1F54311u, 0xF71717A3u, 0x4CFA4CEDu,
    0xBE2828E0u, 0x05C573AEu, 0x65696925u, 0xDE84326Bu, 0x2C565666u, 0x97BB0D28u,
    0xED0E6370u, 0x56E3383Eu, 0xA4315C33u, 0x1FDC077Du, 0x7F701DF6u, 0xC49D46B8u,
    0x364F22B5u, 0x8DA279FBu, 0xC325FE05u, 0x78C8A54Bu, 0x8A1AC146u, 0x31F79A08u,
    0x515B8083u, 0xEAB6DBCDu, 0x1864BFC0u, 0xA389E48Eu, 0xD93C8AD6u, 0x62D1D198u,
    0x9003B595u, 0x2BEEEEDBu, 0x4B42F450u, 0xF0AFAF1Eu, 0x027DCB13u, 0xB990905Du,
    0x4FB96277u, 0xF4543939u, 0x06865D34u, 0xBD6B067Au, 0xDDC71CF1u, 0x662A47BFu,
    0x94F823B2u, 0x2F1578FCu, 0x55A016A4u, 0xEE4D4DEAu, 0x1C9F29E7u, 0xA77272A9u,
    0xC7DE6822u, 0x7C33336Cu, 0x8EE15761u, 0x350C0C2Fu, 0x7B8B8BD1u, 0xC066D09Fu,
    0x32B4B492u, 0x8959EFDCu, 0xE9F5F557u, 0x5218AE19u, 0xA0CACA14u, 0x1B27915Au,
    0x6192FF02u, 0xDA7FA44Cu, 0x28ADC041u, 0x93409B0Fu, 0xF3EC8184u, 0x4801DACAu,
    0xBAD3BEC7u, 0x013EE589u, 0x27DCB13Bu, 0x9C31EA75u, 0x6EE38E78u, 0xD50ED536u,
    0xB5A2CFBDu, 0x0E4F94F3u, 0xFC9DF0FEu, 0x4770ABB0u, 0x3DC5C5E8u, 0x86289EA6u,
    0x74FAFAABu, 0xCF17A1E5u, 0xAFBBBB6Eu, 0x1456E020u, 0xE684842Du, 0x5D69DF63u,
    0x13EE589Du, 0xA80303D3u, 0x5AD167DEu, 0xE13C3C90u, 0x8190261Bu, 0x3A7D7D55u,
    0xC8AF1958u, 0x73424216u, 0x09F72C4Eu, 0xB21A7700u, 0x40C8130Du, 0xFB254843u,
    0x9B8952C8u, 0x20640986u, 0xD2B66D8Bu, 0x695B36C5u,
};
inline uint32_t crcIslandTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kIslandTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashGlyphMixStable(const void* data, size_t n, uint32_t seed = 0xDAC479A3u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA74EAC85u; k = (k << 16) | (k >> 16); k *= 0x5C376D93u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x702396F9u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA74EAC85u; t = (t << 16) | (t >> 16); t *= 0x5C376D93u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ProbeTable: reflected CRC table for polynomial 0x5C3E47BD.
static const uint32_t kProbeTable[256] = {
    0x00000000u, 0x1426E643u, 0x284DCC86u, 0x3C6B2AC5u, 0x509B990Cu, 0x44BD7F4Fu,
    0x78D6558Au, 0x6CF0B3C9u, 0x194BBD63u, 0x0D6D5B20u, 0x310671E5u, 0x252097A6u,
    0x49D0246Fu, 0x5DF6C22Cu, 0x619DE8E9u, 0x75BB0EAAu, 0x32977AC6u, 0x26B19C85u,
    0x1ADAB640u, 0x0EFC5003u, 0x620CE3CAu, 0x762A0589u, 0x4A412F4Cu, 0x5E67C90Fu,
    0x2BDCC7A5u, 0x3FFA21E6u, 0x03910B23u, 0x17B7ED60u, 0x7B475EA9u, 0x6F61B8EAu,
    0x530A922Fu, 0x472C746Cu, 0x652EF58Cu, 0x710813CFu, 0x4D63390Au, 0x5945DF49u,
    0x35B56C80u, 0x21938AC3u, 0x1DF8A006u, 0x09DE4645u, 0x7C6548EFu, 0x6843AEACu,
    0x54288469u, 0x400E622Au, 0x2CFED1E3u, 0x38D837A0u, 0x04B31D65u, 0x1095FB26u,
    0x57B98F4Au, 0x439F6909u, 0x7FF443CCu, 0x6BD2A58Fu, 0x07221646u, 0x1304F005u,
    0x2F6FDAC0u, 0x3B493C83u, 0x4EF23229u, 0x5AD4D46Au, 0x66BFFEAFu, 0x729918ECu,
    0x1E69AB25u, 0x0A4F4D66u, 0x362467A3u, 0x220281E0u, 0x72216463u, 0x66078220u,
    0x5A6CA8E5u, 0x4E4A4EA6u, 0x22BAFD6Fu, 0x369C1B2Cu, 0x0AF731E9u, 0x1ED1D7AAu,
    0x6B6AD900u, 0x7F4C3F43u, 0x43271586u, 0x5701F3C5u, 0x3BF1400Cu, 0x2FD7A64Fu,
    0x13BC8C8Au, 0x079A6AC9u, 0x40B61EA5u, 0x5490F8E6u, 0x68FBD223u, 0x7CDD3460u,
    0x102D87A9u, 0x040B61EAu, 0x38604B2Fu, 0x2C46AD6Cu, 0x59FDA3C6u, 0x4DDB4585u,
    0x71B06F40u, 0x65968903u, 0x09663ACAu, 0x1D40DC89u, 0x212BF64Cu, 0x350D100Fu,
    0x170F91EFu, 0x032977ACu, 0x3F425D69u, 0x2B64BB2Au, 0x479408E3u, 0x53B2EEA0u,
    0x6FD9C465u, 0x7BFF2226u, 0x0E442C8Cu, 0x1A62CACFu, 0x2609E00Au, 0x322F0649u,
    0x5EDFB580u, 0x4AF953C3u, 0x76927906u, 0x62B49F45u, 0x2598EB29u, 0x31BE0D6Au,
    0x0DD527AFu, 0x19F3C1ECu, 0x75037225u, 0x61259466u, 0x5D4EBEA3u, 0x496858E0u,
    0x3CD3564Au, 0x28F5B009u, 0x149E9ACCu, 0x00B87C8Fu, 0x6C48CF46u, 0x786E2905u,
    0x440503C0u, 0x5023E583u, 0x5C3E47BDu, 0x4818A1FEu, 0x74738B3Bu, 0x60556D78u,
    0x0CA5DEB1u, 0x188338F2u, 0x24E81237u, 0x30CEF474u, 0x4575FADEu, 0x51531C9Du,
    0x6D383658u, 0x791ED01Bu, 0x15EE63D2u, 0x01C88591u, 0x3DA3AF54u, 0x29854917u,
    0x6EA93D7Bu, 0x7A8FDB38u, 0x46E4F1FDu, 0x52C217BEu, 0x3E32A477u, 0x2A144234u,
    0x167F68F1u, 0x02598EB2u, 0x77E28018u, 0x63C4665Bu, 0x5FAF4C9Eu, 0x4B89AADDu,
    0x27791914u, 0x335FFF57u, 0x0F34D592u, 0x1B1233D1u, 0x3910B231u, 0x2D365472u,
    0x115D7EB7u, 0x057B98F4u, 0x698B2B3Du, 0x7DADCD7Eu, 0x41C6E7BBu, 0x55E001F8u,
    0x205B0F52u, 0x347DE911u, 0x0816C3D4u, 0x1C302597u, 0x70C0965Eu, 0x64E6701Du,
    0x588D5AD8u, 0x4CABBC9Bu, 0x0B87C8F7u, 0x1FA12EB4u, 0x23CA0471u, 0x37ECE232u,
    0x5B1C51FBu, 0x4F3AB7B8u, 0x73519D7Du, 0x67777B3Eu, 0x12CC7594u, 0x06EA93D7u,
    0x3A81B912u, 0x2EA75F51u, 0x4257EC98u, 0x56710ADBu, 0x6A1A201Eu, 0x7E3CC65Du,
    0x2E1F23DEu, 0x3A39C59Du, 0x0652EF58u, 0x1274091Bu, 0x7E84BAD2u, 0x6AA25C91u,
    0x56C97654u, 0x42EF9017u, 0x37549EBDu, 0x237278FEu, 0x1F19523Bu, 0x0B3FB478u,
    0x67CF07B1u, 0x73E9E1F2u, 0x4F82CB37u, 0x5BA42D74u, 0x1C885918u, 0x08AEBF5Bu,
    0x34C5959Eu, 0x20E373DDu, 0x4C13C014u, 0x58352657u, 0x645E0C92u, 0x7078EAD1u,
    0x05C3E47Bu, 0x11E50238u, 0x2D8E28FDu, 0x39A8CEBEu, 0x55587D77u, 0x417E9B34u,
    0x7D15B1F1u, 0x693357B2u, 0x4B31D652u, 0x5F173011u, 0x637C1AD4u, 0x775AFC97u,
    0x1BAA4F5Eu, 0x0F8CA91Du, 0x33E783D8u, 0x27C1659Bu, 0x527A6B31u, 0x465C8D72u,
    0x7A37A7B7u, 0x6E1141F4u, 0x02E1F23Du, 0x16C7147Eu, 0x2AAC3EBBu, 0x3E8AD8F8u,
    0x79A6AC94u, 0x6D804AD7u, 0x51EB6012u, 0x45CD8651u, 0x293D3598u, 0x3D1BD3DBu,
    0x0170F91Eu, 0x15561F5Du, 0x60ED11F7u, 0x74CBF7B4u, 0x48A0DD71u, 0x5C863B32u,
    0x307688FBu, 0x24506EB8u, 0x183B447Du, 0x0C1DA23Eu,
};
inline uint32_t crcProbeTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kProbeTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

class CellWriterLinear {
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
class SpanReaderLinear {
public:
    SpanReaderLinear(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct LayerStateOrdered {
    float posX{};
    float velX{};
    uint32_t armor{};
    float posZ{};
    uint64_t tick{};
    float yaw{};
    uint8_t state{};
};
inline void write(CellWriterLinear& w, const LayerStateOrdered& s) {
    w.writeVarint(0x6EAF);
    w.writeFloat(s.posX, -360.0f, 360.0f, 18);
    w.writeFloat(s.velX, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.armor), 8);
    w.writeFloat(s.posZ, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.tick), 32);
    w.writeFloat(s.yaw, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.state), 4);
}
inline bool read(SpanReaderLinear& r, LayerStateOrdered& s) {
    if (r.readVarint() != 0x6EAFu) return false;
    s.posX = r.readFloat(-360.0f, 360.0f, 18);
    s.velX = r.readFloat(-1024.0f, 1024.0f, 18);
    s.armor = static_cast<uint32_t>(r.readBits(8));
    s.posZ = r.readFloat(-360.0f, 360.0f, 18);
    s.tick = static_cast<uint64_t>(r.readBits(32));
    s.yaw = r.readFloat(-360.0f, 360.0f, 18);
    s.state = static_cast<uint8_t>(r.readBits(4));
    return !r.bad();
}

} // namespace ath::core
