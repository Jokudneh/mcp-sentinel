// src/core/serialize/tile_ring_028b.cpp
// ath engine 41.30-beta -- core/serialize
#include <memory>
#include <utility>
#include <thread>
#include <string>
#include <cstdlib>
#include <mutex>

namespace ath::core {

static constexpr const char* kBuild_028b = "41.30-beta";

inline uint32_t hashCursorMixDense(const void* data, size_t n, uint32_t seed = 0xF740A332u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x48B9C1CBu; k = (k << 13) | (k >> 19); k *= 0xD6B154B7u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xC485A857u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x48B9C1CBu; t = (t << 13) | (t >> 19); t *= 0xD6B154B7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SlotTable: reflected CRC table for polynomial 0x55D2DE3F.
static const uint32_t kSlotTable[256] = {
    0x00000000u, 0x542E30FBu, 0x03F9DD89u, 0x57D7ED72u, 0x07F3BB12u, 0x53DD8BE9u,
    0x040A669Bu, 0x50245660u, 0x0FE77624u, 0x5BC946DFu, 0x0C1EABADu, 0x58309B56u,
    0x0814CD36u, 0x5C3AFDCDu, 0x0BED10BFu, 0x5FC32044u, 0x1FCEEC48u, 0x4BE0DCB3u,
    0x1C3731C1u, 0x4819013Au, 0x183D575Au, 0x4C1367A1u, 0x1BC48AD3u, 0x4FEABA28u,
    0x10299A6Cu, 0x4407AA97u, 0x13D047E5u, 0x47FE771Eu, 0x17DA217Eu, 0x43F41185u,
    0x1423FCF7u, 0x400DCC0Cu, 0x3F9DD890u, 0x6BB3E86Bu, 0x3C640519u, 0x684A35E2u,
    0x386E6382u, 0x6C405379u, 0x3B97BE0Bu, 0x6FB98EF0u, 0x307AAEB4u, 0x64549E4Fu,
    0x3383733Du, 0x67AD43C6u, 0x378915A6u, 0x63A7255Du, 0x3470C82Fu, 0x605EF8D4u,
    0x205334D8u, 0x747D0423u, 0x23AAE951u, 0x7784D9AAu, 0x27A08FCAu, 0x738EBF31u,
    0x24595243u, 0x707762B8u, 0x2FB442FCu, 0x7B9A7207u, 0x2C4D9F75u, 0x7863AF8Eu,
    0x2847F9EEu, 0x7C69C915u, 0x2BBE2467u, 0x7F90149Cu, 0x7F3BB120u, 0x2B1581DBu,
    0x7CC26CA9u, 0x28EC5C52u, 0x78C80A32u, 0x2CE63AC9u, 0x7B31D7BBu, 0x2F1FE740u,
    0x70DCC704u, 0x24F2F7FFu, 0x73251A8Du, 0x270B2A76u, 0x772F7C16u, 0x23014CEDu,
    0x74D6A19Fu, 0x20F89164u, 0x60F55D68u, 0x34DB6D93u, 0x630C80E1u, 0x3722B01Au,
    0x6706E67Au, 0x3328D681u, 0x64FF3BF3u, 0x30D10B08u, 0x6F122B4Cu, 0x3B3C1BB7u,
    0x6CEBF6C5u, 0x38C5C63Eu, 0x68E1905Eu, 0x3CCFA0A5u, 0x6B184DD7u, 0x3F367D2Cu,
    0x40A669B0u, 0x1488594Bu, 0x435FB439u, 0x177184C2u, 0x4755D2A2u, 0x137BE259u,
    0x44AC0F2Bu, 0x10823FD0u, 0x4F411F94u, 0x1B6F2F6Fu, 0x4CB8C21Du, 0x1896F2E6u,
    0x48B2A486u, 0x1C9C947Du, 0x4B4B790Fu, 0x1F6549F4u, 0x5F6885F8u, 0x0B46B503u,
    0x5C915871u, 0x08BF688Au, 0x589B3EEAu, 0x0CB50E11u, 0x5B62E363u, 0x0F4CD398u,
    0x508FF3DCu, 0x04A1C327u, 0x53762E55u, 0x07581EAEu, 0x577C48CEu, 0x03527835u,
    0x54859547u, 0x00ABA5BCu, 0x55D2DE3Fu, 0x01FCEEC4u, 0x562B03B6u, 0x0205334Du,
    0x5221652Du, 0x060F55D6u, 0x51D8B8A4u, 0x05F6885Fu, 0x5A35A81Bu, 0x0E1B98E0u,
    0x59CC7592u, 0x0DE24569u, 0x5DC61309u, 0x09E823F2u, 0x5E3FCE80u, 0x0A11FE7Bu,
    0x4A1C3277u, 0x1E32028Cu, 0x49E5EFFEu, 0x1DCBDF05u, 0x4DEF8965u, 0x19C1B99Eu,
    0x4E1654ECu, 0x1A386417u, 0x45FB4453u, 0x11D574A8u, 0x460299DAu, 0x122CA921u,
    0x4208FF41u, 0x1626CFBAu, 0x41F122C8u, 0x15DF1233u, 0x6A4F06AFu, 0x3E613654u,
    0x69B6DB26u, 0x3D98EBDDu, 0x6DBCBDBDu, 0x39928D46u, 0x6E456034u, 0x3A6B50CFu,
    0x65A8708Bu, 0x31864070u, 0x6651AD02u, 0x327F9DF9u, 0x625BCB99u, 0x3675FB62u,
    0x61A21610u, 0x358C26EBu, 0x7581EAE7u, 0x21AFDA1Cu, 0x7678376Eu, 0x22560795u,
    0x727251F5u, 0x265C610Eu, 0x718B8C7Cu, 0x25A5BC87u, 0x7A669CC3u, 0x2E48AC38u,
    0x799F414Au, 0x2DB171B1u, 0x7D9527D1u, 0x29BB172Au, 0x7E6CFA58u, 0x2A42CAA3u,
    0x2AE96F1Fu, 0x7EC75FE4u, 0x2910B296u, 0x7D3E826Du, 0x2D1AD40Du, 0x7934E4F6u,
    0x2EE30984u, 0x7ACD397Fu, 0x250E193Bu, 0x712029C0u, 0x26F7C4B2u, 0x72D9F449u,
    0x22FDA229u, 0x76D392D2u, 0x21047FA0u, 0x752A4F5Bu, 0x35278357u, 0x6109B3ACu,
    0x36DE5EDEu, 0x62F06E25u, 0x32D43845u, 0x66FA08BEu, 0x312DE5CCu, 0x6503D537u,
    0x3AC0F573u, 0x6EEEC588u, 0x393928FAu, 0x6D171801u, 0x3D334E61u, 0x691D7E9Au,
    0x3ECA93E8u, 0x6AE4A313u, 0x1574B78Fu, 0x415A8774u, 0x168D6A06u, 0x42A35AFDu,
    0x12870C9Du, 0x46A93C66u, 0x117ED114u, 0x4550E1EFu, 0x1A93C1ABu, 0x4EBDF150u,
    0x196A1C22u, 0x4D442CD9u, 0x1D607AB9u, 0x494E4A42u, 0x1E99A730u, 0x4AB797CBu,
    0x0ABA5BC7u, 0x5E946B3Cu, 0x0943864Eu, 0x5D6DB6B5u, 0x0D49E0D5u, 0x5967D02Eu,
    0x0EB03D5Cu, 0x5A9E0DA7u, 0x055D2DE3u, 0x51731D18u, 0x06A4F06Au, 0x528AC091u,
    0x02AE96F1u, 0x5680A60Au, 0x01574B78u, 0x55797B83u,
};
inline uint32_t crcSlotTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSlotTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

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
class LaneReader {
public:
    LaneReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct BucketRecordDense {
    uint32_t health{};
    float posY{};
    float pitch{};
    uint16_t team{};
    int32_t mask{};
    float velX{};
};
inline void write(SlotWriterStable& w, const BucketRecordDense& s) {
    w.writeVarint(0x959F);
    w.writeBits(static_cast<uint64_t>(s.health), 8);
    w.writeFloat(s.posY, -1024.0f, 1024.0f, 16);
    w.writeFloat(s.pitch, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.team), 8);
    w.writeBits(static_cast<uint64_t>(s.mask), 16);
    w.writeFloat(s.velX, -512.0f, 512.0f, 14);
}
inline bool read(LaneReader& r, BucketRecordDense& s) {
    if (r.readVarint() != 0x959Fu) return false;
    s.health = static_cast<uint32_t>(r.readBits(8));
    s.posY = r.readFloat(-1024.0f, 1024.0f, 16);
    s.pitch = r.readFloat(-360.0f, 360.0f, 14);
    s.team = static_cast<uint16_t>(r.readBits(8));
    s.mask = static_cast<int32_t>(r.readBits(16));
    s.velX = r.readFloat(-512.0f, 512.0f, 14);
    return !r.bad();
}

// TileTable: reflected CRC table for polynomial 0x14EE82D9.
static const uint32_t kTileTable[256] = {
    0x00000000u, 0x157D79ECu, 0x0327F66Bu, 0x165A8F87u, 0x064FECD6u, 0x1332953Au,
    0x05681ABDu, 0x10156351u, 0x0C9FD9ACu, 0x19E2A040u, 0x0FB82FC7u, 0x1AC5562Bu,
    0x0AD0357Au, 0x1FAD4C96u, 0x09F7C311u, 0x1C8ABAFDu, 0x193FB358u, 0x0C42CAB4u,
    0x1A184533u, 0x0F653CDFu, 0x1F705F8Eu, 0x0A0D2662u, 0x1C57A9E5u, 0x092AD009u,
    0x15A06AF4u, 0x00DD1318u, 0x16879C9Fu, 0x03FAE573u, 0x13EF8622u, 0x0692FFCEu,
    0x10C87049u, 0x05B509A5u, 0x1BA26303u, 0x0EDF1AEFu, 0x18859568u, 0x0DF8EC84u,
    0x1DED8FD5u, 0x0890F639u, 0x1ECA79BEu, 0x0BB70052u, 0x173DBAAFu, 0x0240C343u,
    0x141A4CC4u, 0x01673528u, 0x11725679u, 0x040F2F95u, 0x1255A012u, 0x0728D9FEu,
    0x029DD05Bu, 0x17E0A9B7u, 0x01BA2630u, 0x14C75FDCu, 0x04D23C8Du, 0x11AF4561u,
    0x07F5CAE6u, 0x1288B30Au, 0x0E0209F7u, 0x1B7F701Bu, 0x0D25FF9Cu, 0x18588670u,
    0x084DE521u, 0x1D309CCDu, 0x0B6A134Au, 0x1E176AA6u, 0x1E99C3B5u, 0x0BE4BA59u,
    0x1DBE35DEu, 0x08C34C32u, 0x18D62F63u, 0x0DAB568Fu, 0x1BF1D908u, 0x0E8CA0E4u,
    0x12061A19u, 0x077B63F5u, 0x1121EC72u, 0x045C959Eu, 0x1449F6CFu, 0x01348F23u,
    0x176E00A4u, 0x02137948u, 0x07A670EDu, 0x12DB0901u, 0x04818686u, 0x11FCFF6Au,
    0x01E99C3Bu, 0x1494E5D7u, 0x02CE6A50u, 0x17B313BCu, 0x0B39A941u, 0x1E44D0ADu,
    0x081E5F2Au, 0x1D6326C6u, 0x0D764597u, 0x180B3C7Bu, 0x0E51B3FCu, 0x1B2CCA10u,
    0x053BA0B6u, 0x1046D95Au, 0x061C56DDu, 0x13612F31u, 0x03744C60u, 0x1609358Cu,
    0x0053BA0Bu, 0x152EC3E7u, 0x09A4791Au, 0x1CD900F6u, 0x0A838F71u, 0x1FFEF69Du,
    0x0FEB95CCu, 0x1A96EC20u, 0x0CCC63A7u, 0x19B11A4Bu, 0x1C0413EEu, 0x09796A02u,
    0x1F23E585u, 0x0A5E9C69u, 0x1A4BFF38u, 0x0F3686D4u, 0x196C0953u, 0x0C1170BFu,
    0x109BCA42u, 0x05E6B3AEu, 0x13BC3C29u, 0x06C145C5u, 0x16D42694u, 0x03A95F78u,
    0x15F3D0FFu, 0x008EA913u, 0x14EE82D9u, 0x0193FB35u, 0x17C974B2u, 0x02B40D5Eu,
    0x12A16E0Fu, 0x07DC17E3u, 0x11869864u, 0x04FBE188u, 0x18715B75u, 0x0D0C2299u,
    0x1B56AD1Eu, 0x0E2BD4F2u, 0x1E3EB7A3u, 0x0B43CE4Fu, 0x1D1941C8u, 0x08643824u,
    0x0DD13181u, 0x18AC486Du, 0x0EF6C7EAu, 0x1B8BBE06u, 0x0B9EDD57u, 0x1EE3A4BBu,
    0x08B92B3Cu, 0x1DC452D0u, 0x014EE82Du, 0x143391C1u, 0x02691E46u, 0x171467AAu,
    0x070104FBu, 0x127C7D17u, 0x0426F290u, 0x115B8B7Cu, 0x0F4CE1DAu, 0x1A319836u,
    0x0C6B17B1u, 0x19166E5Du, 0x09030D0Cu, 0x1C7E74E0u, 0x0A24FB67u, 0x1F59828Bu,
    0x03D33876u, 0x16AE419Au, 0x00F4CE1Du, 0x1589B7F1u, 0x059CD4A0u, 0x10E1AD4Cu,
    0x06BB22CBu, 0x13C65B27u, 0x16735282u, 0x030E2B6Eu, 0x1554A4E9u, 0x0029DD05u,
    0x103CBE54u, 0x0541C7B8u, 0x131B483Fu, 0x066631D3u, 0x1AEC8B2Eu, 0x0F91F2C2u,
    0x19CB7D45u, 0x0CB604A9u, 0x1CA367F8u, 0x09DE1E14u, 0x1F849193u, 0x0AF9E87Fu,
    0x0A77416Cu, 0x1F0A3880u, 0x0950B707u, 0x1C2DCEEBu, 0x0C38ADBAu, 0x1945D456u,
    0x0F1F5BD1u, 0x1A62223Du, 0x06E898C0u, 0x1395E12Cu, 0x05CF6EABu, 0x10B21747u,
    0x00A77416u, 0x15DA0DFAu, 0x0380827Du, 0x16FDFB91u, 0x1348F234u, 0x06358BD8u,
    0x106F045Fu, 0x05127DB3u, 0x15071EE2u, 0x007A670Eu, 0x1620E889u, 0x035D9165u,
    0x1FD72B98u, 0x0AAA5274u, 0x1CF0DDF3u, 0x098DA41Fu, 0x1998C74Eu, 0x0CE5BEA2u,
    0x1ABF3125u, 0x0FC248C9u, 0x11D5226Fu, 0x04A85B83u, 0x12F2D404u, 0x078FADE8u,
    0x179ACEB9u, 0x02E7B755u, 0x14BD38D2u, 0x01C0413Eu, 0x1D4AFBC3u, 0x0837822Fu,
    0x1E6D0DA8u, 0x0B107444u, 0x1B051715u, 0x0E786EF9u, 0x1822E17Eu, 0x0D5F9892u,
    0x08EA9137u, 0x1D97E8DBu, 0x0BCD675Cu, 0x1EB01EB0u, 0x0EA57DE1u, 0x1BD8040Du,
    0x0D828B8Au, 0x18FFF266u, 0x0475489Bu, 0x11083177u, 0x0752BEF0u, 0x122FC71Cu,
    0x023AA44Du, 0x1747DDA1u, 0x011D5226u, 0x14602BCAu,
};
inline uint32_t crcTileTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTileTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::core
