// src/core/serialize/packet_resolver_0403.inl
// ath engine 41.30-beta -- core/serialize
#include <atomic>
#include <condition_variable>
#include <cstring>
#include <memory>
#include <mutex>
#include <cmath>
#include <functional>

namespace ath::core {

static constexpr const char* kBuild_0403 = "41.30-beta";

// BucketTable: reflected CRC table for polynomial 0x28961AD3.
static const uint32_t kBucketTable[256] = {
    0x00000000u, 0x319047A7u, 0x320CBAE9u, 0x039CFD4Eu, 0x35354075u, 0x04A507D2u,
    0x0739FA9Cu, 0x36A9BD3Bu, 0x3B46B54Du, 0x0AD6F2EAu, 0x094A0FA4u, 0x38DA4803u,
    0x0E73F538u, 0x3FE3B29Fu, 0x3C7F4FD1u, 0x0DEF0876u, 0x27A15F3Du, 0x1631189Au,
    0x15ADE5D4u, 0x243DA273u, 0x12941F48u, 0x230458EFu, 0x2098A5A1u, 0x1108E206u,
    0x1CE7EA70u, 0x2D77ADD7u, 0x2EEB5099u, 0x1F7B173Eu, 0x29D2AA05u, 0x1842EDA2u,
    0x1BDE10ECu, 0x2A4E574Bu, 0x1E6E8BDDu, 0x2FFECC7Au, 0x2C623134u, 0x1DF27693u,
    0x2B5BCBA8u, 0x1ACB8C0Fu, 0x19577141u, 0x28C736E6u, 0x25283E90u, 0x14B87937u,
    0x17248479u, 0x26B4C3DEu, 0x101D7EE5u, 0x218D3942u, 0x2211C40Cu, 0x138183ABu,
    0x39CFD4E0u, 0x085F9347u, 0x0BC36E09u, 0x3A5329AEu, 0x0CFA9495u, 0x3D6AD332u,
    0x3EF62E7Cu, 0x0F6669DBu, 0x028961ADu, 0x3319260Au, 0x3085DB44u, 0x01159CE3u,
    0x37BC21D8u, 0x062C667Fu, 0x05B09B31u, 0x3420DC96u, 0x3CDD17BAu, 0x0D4D501Du,
    0x0ED1AD53u, 0x3F41EAF4u, 0x09E857CFu, 0x38781068u, 0x3BE4ED26u, 0x0A74AA81u,
    0x079BA2F7u, 0x360BE550u, 0x3597181Eu, 0x04075FB9u, 0x32AEE282u, 0x033EA525u,
    0x00A2586Bu, 0x31321FCCu, 0x1B7C4887u, 0x2AEC0F20u, 0x2970F26Eu, 0x18E0B5C9u,
    0x2E4908F2u, 0x1FD94F55u, 0x1C45B21Bu, 0x2DD5F5BCu, 0x203AFDCAu, 0x11AABA6Du,
    0x12364723u, 0x23A60084u, 0x150FBDBFu, 0x249FFA18u, 0x27030756u, 0x169340F1u,
    0x22B39C67u, 0x1323DBC0u, 0x10BF268Eu, 0x212F6129u, 0x1786DC12u, 0x26169BB5u,
    0x258A66FBu, 0x141A215Cu, 0x19F5292Au, 0x28656E8Du, 0x2BF993C3u, 0x1A69D464u,
    0x2CC0695Fu, 0x1D502EF8u, 0x1ECCD3B6u, 0x2F5C9411u, 0x0512C35Au, 0x348284FDu,
    0x371E79B3u, 0x068E3E14u, 0x3027832Fu, 0x01B7C488u, 0x022B39C6u, 0x33BB7E61u,
    0x3E547617u, 0x0FC431B0u, 0x0C58CCFEu, 0x3DC88B59u, 0x0B613662u, 0x3AF171C5u,
    0x396D8C8Bu, 0x08FDCB2Cu, 0x28961AD3u, 0x19065D74u, 0x1A9AA03Au, 0x2B0AE79Du,
    0x1DA35AA6u, 0x2C331D01u, 0x2FAFE04Fu, 0x1E3FA7E8u, 0x13D0AF9Eu, 0x2240E839u,
    0x21DC1577u, 0x104C52D0u, 0x26E5EFEBu, 0x1775A84Cu, 0x14E95502u, 0x257912A5u,
    0x0F3745EEu, 0x3EA70249u, 0x3D3BFF07u, 0x0CABB8A0u, 0x3A02059Bu, 0x0B92423Cu,
    0x080EBF72u, 0x399EF8D5u, 0x3471F0A3u, 0x05E1B704u, 0x067D4A4Au, 0x37ED0DEDu,
    0x0144B0D6u, 0x30D4F771u, 0x33480A3Fu, 0x02D84D98u, 0x36F8910Eu, 0x0768D6A9u,
    0x04F42BE7u, 0x35646C40u, 0x03CDD17Bu, 0x325D96DCu, 0x31C16B92u, 0x00512C35u,
    0x0DBE2443u, 0x3C2E63E4u, 0x3FB29EAAu, 0x0E22D90Du, 0x388B6436u, 0x091B2391u,
    0x0A87DEDFu, 0x3B179978u, 0x1159CE33u, 0x20C98994u, 0x235574DAu, 0x12C5337Du,
    0x246C8E46u, 0x15FCC9E1u, 0x166034AFu, 0x27F07308u, 0x2A1F7B7Eu, 0x1B8F3CD9u,
    0x1813C197u, 0x29838630u, 0x1F2A3B0Bu, 0x2EBA7CACu, 0x2D2681E2u, 0x1CB6C645u,
    0x144B0D69u, 0x25DB4ACEu, 0x2647B780u, 0x17D7F027u, 0x217E4D1Cu, 0x10EE0ABBu,
    0x1372F7F5u, 0x22E2B052u, 0x2F0DB824u, 0x1E9DFF83u, 0x1D0102CDu, 0x2C91456Au,
    0x1A38F851u, 0x2BA8BFF6u, 0x283442B8u, 0x19A4051Fu, 0x33EA5254u, 0x027A15F3u,
    0x01E6E8BDu, 0x3076AF1Au, 0x06DF1221u, 0x374F5586u, 0x34D3A8C8u, 0x0543EF6Fu,
    0x08ACE719u, 0x393CA0BEu, 0x3AA05DF0u, 0x0B301A57u, 0x3D99A76Cu, 0x0C09E0CBu,
    0x0F951D85u, 0x3E055A22u, 0x0A2586B4u, 0x3BB5C113u, 0x38293C5Du, 0x09B97BFAu,
    0x3F10C6C1u, 0x0E808166u, 0x0D1C7C28u, 0x3C8C3B8Fu, 0x316333F9u, 0x00F3745Eu,
    0x036F8910u, 0x32FFCEB7u, 0x0456738Cu, 0x35C6342Bu, 0x365AC965u, 0x07CA8EC2u,
    0x2D84D989u, 0x1C149E2Eu, 0x1F886360u, 0x2E1824C7u, 0x18B199FCu, 0x2921DE5Bu,
    0x2ABD2315u, 0x1B2D64B2u, 0x16C26CC4u, 0x27522B63u, 0x24CED62Du, 0x155E918Au,
    0x23F72CB1u, 0x12676B16u, 0x11FB9658u, 0x206BD1FFu,
};
inline uint32_t crcBucketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBucketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashEpochMix(const void* data, size_t n, uint32_t seed = 0xAEB0461Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x981E2ECFu; k = (k << 13) | (k >> 19); k *= 0xBC74843Du;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xA2AC8183u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x981E2ECFu; t = (t << 13) | (t >> 19); t *= 0xBC74843Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PacketTable: reflected CRC table for polynomial 0x6268F75D.
static const uint32_t kPacketTable[256] = {
    0x00000000u, 0x499884ADu, 0x57E0E7E1u, 0x1E78634Cu, 0x6B102179u, 0x2288A5D4u,
    0x3CF0C698u, 0x75684235u, 0x12F1AC49u, 0x5B6928E4u, 0x45114BA8u, 0x0C89CF05u,
    0x79E18D30u, 0x3079099Du, 0x2E016AD1u, 0x6799EE7Cu, 0x25E35892u, 0x6C7BDC3Fu,
    0x7203BF73u, 0x3B9B3BDEu, 0x4EF379EBu, 0x076BFD46u, 0x19139E0Au, 0x508B1AA7u,
    0x3712F4DBu, 0x7E8A7076u, 0x60F2133Au, 0x296A9797u, 0x5C02D5A2u, 0x159A510Fu,
    0x0BE23243u, 0x427AB6EEu, 0x4BC6B124u, 0x025E3589u, 0x1C2656C5u, 0x55BED268u,
    0x20D6905Du, 0x694E14F0u, 0x773677BCu, 0x3EAEF311u, 0x59371D6Du, 0x10AF99C0u,
    0x0ED7FA8Cu, 0x474F7E21u, 0x32273C14u, 0x7BBFB8B9u, 0x65C7DBF5u, 0x2C5F5F58u,
    0x6E25E9B6u, 0x27BD6D1Bu, 0x39C50E57u, 0x705D8AFAu, 0x0535C8CFu, 0x4CAD4C62u,
    0x52D52F2Eu, 0x1B4DAB83u, 0x7CD445FFu, 0x354CC152u, 0x2B34A21Eu, 0x62AC26B3u,
    0x17C46486u, 0x5E5CE02Bu, 0x40248367u, 0x09BC07CAu, 0x535C8CF3u, 0x1AC4085Eu,
    0x04BC6B12u, 0x4D24EFBFu, 0x384CAD8Au, 0x71D42927u, 0x6FAC4A6Bu, 0x2634CEC6u,
    0x41AD20BAu, 0x0835A417u, 0x164DC75Bu, 0x5FD543F6u, 0x2ABD01C3u, 0x6325856Eu,
    0x7D5DE622u, 0x34C5628Fu, 0x76BFD461u, 0x3F2750CCu, 0x215F3380u, 0x68C7B72Du,
    0x1DAFF518u, 0x543771B5u, 0x4A4F12F9u, 0x03D79654u, 0x644E7828u, 0x2DD6FC85u,
    0x33AE9FC9u, 0x7A361B64u, 0x0F5E5951u, 0x46C6DDFCu, 0x58BEBEB0u, 0x11263A1Du,
    0x189A3DD7u, 0x5102B97Au, 0x4F7ADA36u, 0x06E25E9Bu, 0x738A1CAEu, 0x3A129803u,
    0x246AFB4Fu, 0x6DF27FE2u, 0x0A6B919Eu, 0x43F31533u, 0x5D8B767Fu, 0x1413F2D2u,
    0x617BB0E7u, 0x28E3344Au, 0x369B5706u, 0x7F03D3ABu, 0x3D796545u, 0x74E1E1E8u,
    0x6A9982A4u, 0x23010609u, 0x5669443Cu, 0x1FF1C091u, 0x0189A3DDu, 0x48112770u,
    0x2F88C90Cu, 0x66104DA1u, 0x78682EEDu, 0x31F0AA40u, 0x4498E875u, 0x0D006CD8u,
    0x13780F94u, 0x5AE08B39u, 0x6268F75Du, 0x2BF073F0u, 0x358810BCu, 0x7C109411u,
    0x0978D624u, 0x40E05289u, 0x5E9831C5u, 0x1700B568u, 0x70995B14u, 0x3901DFB9u,
    0x2779BCF5u, 0x6EE13858u, 0x1B897A6Du, 0x5211FEC0u, 0x4C699D8Cu, 0x05F11921u,
    0x478BAFCFu, 0x0E132B62u, 0x106B482Eu, 0x59F3CC83u, 0x2C9B8EB6u, 0x65030A1Bu,
    0x7B7B6957u, 0x32E3EDFAu, 0x557A0386u, 0x1CE2872Bu, 0x029AE467u, 0x4B0260CAu,
    0x3E6A22FFu, 0x77F2A652u, 0x698AC51Eu, 0x201241B3u, 0x29AE4679u, 0x6036C2D4u,
    0x7E4EA198u, 0x37D62535u, 0x42BE6700u, 0x0B26E3ADu, 0x155E80E1u, 0x5CC6044Cu,
    0x3B5FEA30u, 0x72C76E9Du, 0x6CBF0DD1u, 0x2527897Cu, 0x504FCB49u, 0x19D74FE4u,
    0x07AF2CA8u, 0x4E37A805u, 0x0C4D1EEBu, 0x45D59A46u, 0x5BADF90Au, 0x12357DA7u,
    0x675D3F92u, 0x2EC5BB3Fu, 0x30BDD873u, 0x79255CDEu, 0x1EBCB2A2u, 0x5724360Fu,
    0x495C5543u, 0x00C4D1EEu, 0x75AC93DBu, 0x3C341776u, 0x224C743Au, 0x6BD4F097u,
    0x31347BAEu, 0x78ACFF03u, 0x66D49C4Fu, 0x2F4C18E2u, 0x5A245AD7u, 0x13BCDE7Au,
    0x0DC4BD36u, 0x445C399Bu, 0x23C5D7E7u, 0x6A5D534Au, 0x74253006u, 0x3DBDB4ABu,
    0x48D5F69Eu, 0x014D7233u, 0x1F35117Fu, 0x56AD95D2u, 0x14D7233Cu, 0x5D4FA791u,
    0x4337C4DDu, 0x0AAF4070u, 0x7FC70245u, 0x365F86E8u, 0x2827E5A4u, 0x61BF6109u,
    0x06268F75u, 0x4FBE0BD8u, 0x51C66894u, 0x185EEC39u, 0x6D36AE0Cu, 0x24AE2AA1u,
    0x3AD649EDu, 0x734ECD40u, 0x7AF2CA8Au, 0x336A4E27u, 0x2D122D6Bu, 0x648AA9C6u,
    0x11E2EBF3u, 0x587A6F5Eu, 0x46020C12u, 0x0F9A88BFu, 0x680366C3u, 0x219BE26Eu,
    0x3FE38122u, 0x767B058Fu, 0x031347BAu, 0x4A8BC317u, 0x54F3A05Bu, 0x1D6B24F6u,
    0x5F119218u, 0x168916B5u, 0x08F175F9u, 0x4169F154u, 0x3401B361u, 0x7D9937CCu,
    0x63E15480u, 0x2A79D02Du, 0x4DE03E51u, 0x0478BAFCu, 0x1A00D9B0u, 0x53985D1Du,
    0x26F01F28u, 0x6F689B85u, 0x7110F8C9u, 0x38887C64u,
};
inline uint32_t crcPacketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPacketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

class SocketWriter {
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
class ContactReaderMt {
public:
    ContactReaderMt(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct InputState {
    uint8_t armor{};
    int32_t tick{};
    uint8_t state{};
    uint8_t ammo{};
    float posZ{};
    float velX{};
    uint32_t anim{};
};
inline void write(SocketWriter& w, const InputState& s) {
    w.writeVarint(0x2754);
    w.writeBits(static_cast<uint64_t>(s.armor), 4);
    w.writeBits(static_cast<uint64_t>(s.tick), 8);
    w.writeBits(static_cast<uint64_t>(s.state), 4);
    w.writeBits(static_cast<uint64_t>(s.ammo), 4);
    w.writeFloat(s.posZ, -512.0f, 512.0f, 14);
    w.writeFloat(s.velX, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.anim), 32);
}
inline bool read(ContactReaderMt& r, InputState& s) {
    if (r.readVarint() != 0x2754u) return false;
    s.armor = static_cast<uint8_t>(r.readBits(4));
    s.tick = static_cast<int32_t>(r.readBits(8));
    s.state = static_cast<uint8_t>(r.readBits(4));
    s.ammo = static_cast<uint8_t>(r.readBits(4));
    s.posZ = r.readFloat(-512.0f, 512.0f, 14);
    s.velX = r.readFloat(-512.0f, 512.0f, 16);
    s.anim = static_cast<uint32_t>(r.readBits(32));
    return !r.bad();
}

class NodeWriter {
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
class IslandReader {
public:
    IslandReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct TicketMsgLinear {
    uint8_t health{};
    uint16_t score{};
    float velZ{};
    uint8_t flags{};
    uint64_t lod{};
    float velX{};
};
inline void write(NodeWriter& w, const TicketMsgLinear& s) {
    w.writeVarint(0xC365);
    w.writeBits(static_cast<uint64_t>(s.health), 4);
    w.writeBits(static_cast<uint64_t>(s.score), 8);
    w.writeFloat(s.velZ, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.flags), 4);
    w.writeBits(static_cast<uint64_t>(s.lod), 32);
    w.writeFloat(s.velX, -360.0f, 360.0f, 16);
}
inline bool read(IslandReader& r, TicketMsgLinear& s) {
    if (r.readVarint() != 0xC365u) return false;
    s.health = static_cast<uint8_t>(r.readBits(4));
    s.score = static_cast<uint16_t>(r.readBits(8));
    s.velZ = r.readFloat(-1024.0f, 1024.0f, 14);
    s.flags = static_cast<uint8_t>(r.readBits(4));
    s.lod = static_cast<uint64_t>(r.readBits(32));
    s.velX = r.readFloat(-360.0f, 360.0f, 16);
    return !r.bad();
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
class SocketReaderShared {
public:
    SocketReaderShared(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct VoiceState {
    uint8_t entityId{};
    uint32_t mask{};
    uint32_t state{};
    float velX{};
    float velY{};
    float posY{};
};
inline void write(PixelWriter& w, const VoiceState& s) {
    w.writeVarint(0x795D);
    w.writeBits(static_cast<uint64_t>(s.entityId), 4);
    w.writeBits(static_cast<uint64_t>(s.mask), 16);
    w.writeBits(static_cast<uint64_t>(s.state), 32);
    w.writeFloat(s.velX, -1024.0f, 1024.0f, 16);
    w.writeFloat(s.velY, -512.0f, 512.0f, 16);
    w.writeFloat(s.posY, -1024.0f, 1024.0f, 18);
}
inline bool read(SocketReaderShared& r, VoiceState& s) {
    if (r.readVarint() != 0x795Du) return false;
    s.entityId = static_cast<uint8_t>(r.readBits(4));
    s.mask = static_cast<uint32_t>(r.readBits(16));
    s.state = static_cast<uint32_t>(r.readBits(32));
    s.velX = r.readFloat(-1024.0f, 1024.0f, 16);
    s.velY = r.readFloat(-512.0f, 512.0f, 16);
    s.posY = r.readFloat(-1024.0f, 1024.0f, 18);
    return !r.bad();
}

} // namespace ath::core
