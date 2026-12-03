// src/core/serialize/shard_cache_03be.inl
// ath engine 41.30-beta -- core/serialize
#include <cstring>
#include <cmath>
#include <condition_variable>
#include <memory>
#include <utility>
#include <new>
#include "ath/net/channel_planner_011a.h"
#include "ath/render/pixel_arena_0792.h"

namespace ath::core {

static constexpr const char* kBuild_03be = "41.30-beta";

inline uint32_t hashSpanMixOrdered(const void* data, size_t n, uint32_t seed = 0xE186BCB5u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA3DAC173u; k = (k << 16) | (k >> 16); k *= 0x5655FF5Fu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xD8FA46B2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA3DAC173u; t = (t << 16) | (t >> 16); t *= 0x5655FF5Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

class CursorWriterDense {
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
class NodeReaderEx {
public:
    NodeReaderEx(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct SpanRecordLite {
    uint16_t score{};
    float pitch{};
    uint64_t ping{};
    uint16_t team{};
    uint64_t stance{};
    float velX{};
};
inline void write(CursorWriterDense& w, const SpanRecordLite& s) {
    w.writeVarint(0xAFE2);
    w.writeBits(static_cast<uint64_t>(s.score), 8);
    w.writeFloat(s.pitch, -360.0f, 360.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.ping), 32);
    w.writeBits(static_cast<uint64_t>(s.team), 4);
    w.writeBits(static_cast<uint64_t>(s.stance), 32);
    w.writeFloat(s.velX, -1024.0f, 1024.0f, 18);
}
inline bool read(NodeReaderEx& r, SpanRecordLite& s) {
    if (r.readVarint() != 0xAFE2u) return false;
    s.score = static_cast<uint16_t>(r.readBits(8));
    s.pitch = r.readFloat(-360.0f, 360.0f, 18);
    s.ping = static_cast<uint64_t>(r.readBits(32));
    s.team = static_cast<uint16_t>(r.readBits(4));
    s.stance = static_cast<uint64_t>(r.readBits(32));
    s.velX = r.readFloat(-1024.0f, 1024.0f, 18);
    return !r.bad();
}

// AnchorTable: reflected CRC table for polynomial 0xE90224B7.
static const uint32_t kAnchorTable[256] = {
    0x00000000u, 0x82D57EA1u, 0xD7AEB42Du, 0x557BCA8Cu, 0x7D592135u, 0xFF8C5F94u,
    0xAAF79518u, 0x2822EBB9u, 0xFAB2426Au, 0x78673CCBu, 0x2D1CF647u, 0xAFC988E6u,
    0x87EB635Fu, 0x053E1DFEu, 0x5045D772u, 0xD290A9D3u, 0x2760CDBBu, 0xA5B5B31Au,
    0xF0CE7996u, 0x721B0737u, 0x5A39EC8Eu, 0xD8EC922Fu, 0x8D9758A3u, 0x0F422602u,
    0xDDD28FD1u, 0x5F07F170u, 0x0A7C3BFCu, 0x88A9455Du, 0xA08BAEE4u, 0x225ED045u,
    0x77251AC9u, 0xF5F06468u, 0x4EC19B76u, 0xCC14E5D7u, 0x996F2F5Bu, 0x1BBA51FAu,
    0x3398BA43u, 0xB14DC4E2u, 0xE4360E6Eu, 0x66E370CFu, 0xB473D91Cu, 0x36A6A7BDu,
    0x63DD6D31u, 0xE1081390u, 0xC92AF829u, 0x4BFF8688u, 0x1E844C04u, 0x9C5132A5u,
    0x69A156CDu, 0xEB74286Cu, 0xBE0FE2E0u, 0x3CDA9C41u, 0x14F877F8u, 0x962D0959u,
    0xC356C3D5u, 0x4183BD74u, 0x931314A7u, 0x11C66A06u, 0x44BDA08Au, 0xC668DE2Bu,
    0xEE4A3592u, 0x6C9F4B33u, 0x39E481BFu, 0xBB31FF1Eu, 0x9D8336ECu, 0x1F56484Du,
    0x4A2D82C1u, 0xC8F8FC60u, 0xE0DA17D9u, 0x620F6978u, 0x3774A3F4u, 0xB5A1DD55u,
    0x67317486u, 0xE5E40A27u, 0xB09FC0ABu, 0x324ABE0Au, 0x1A6855B3u, 0x98BD2B12u,
    0xCDC6E19Eu, 0x4F139F3Fu, 0xBAE3FB57u, 0x383685F6u, 0x6D4D4F7Au, 0xEF9831DBu,
    0xC7BADA62u, 0x456FA4C3u, 0x10146E4Fu, 0x92C110EEu, 0x4051B93Du, 0xC284C79Cu,
    0x97FF0D10u, 0x152A73B1u, 0x3D089808u, 0xBFDDE6A9u, 0xEAA62C25u, 0x68735284u,
    0xD342AD9Au, 0x5197D33Bu, 0x04EC19B7u, 0x86396716u, 0xAE1B8CAFu, 0x2CCEF20Eu,
    0x79B53882u, 0xFB604623u, 0x29F0EFF0u, 0xAB259151u, 0xFE5E5BDDu, 0x7C8B257Cu,
    0x54A9CEC5u, 0xD67CB064u, 0x83077AE8u, 0x01D20449u, 0xF4226021u, 0x76F71E80u,
    0x238CD40Cu, 0xA159AAADu, 0x897B4114u, 0x0BAE3FB5u, 0x5ED5F539u, 0xDC008B98u,
    0x0E90224Bu, 0x8C455CEAu, 0xD93E9666u, 0x5BEBE8C7u, 0x73C9037Eu, 0xF11C7DDFu,
    0xA467B753u, 0x26B2C9F2u, 0xE90224B7u, 0x6BD75A16u, 0x3EAC909Au, 0xBC79EE3Bu,
    0x945B0582u, 0x168E7B23u, 0x43F5B1AFu, 0xC120CF0Eu, 0x13B066DDu, 0x9165187Cu,
    0xC41ED2F0u, 0x46CBAC51u, 0x6EE947E8u, 0xEC3C3949u, 0xB947F3C5u, 0x3B928D64u,
    0xCE62E90Cu, 0x4CB797ADu, 0x19CC5D21u, 0x9B192380u, 0xB33BC839u, 0x31EEB698u,
    0x64957C14u, 0xE64002B5u, 0x34D0AB66u, 0xB605D5C7u, 0xE37E1F4Bu, 0x61AB61EAu,
    0x49898A53u, 0xCB5CF4F2u, 0x9E273E7Eu, 0x1CF240DFu, 0xA7C3BFC1u, 0x2516C160u,
    0x706D0BECu, 0xF2B8754Du, 0xDA9A9EF4u, 0x584FE055u, 0x0D342AD9u, 0x8FE15478u,
    0x5D71FDABu, 0xDFA4830Au, 0x8ADF4986u, 0x080A3727u, 0x2028DC9Eu, 0xA2FDA23Fu,
    0xF78668B3u, 0x75531612u, 0x80A3727Au, 0x02760CDBu, 0x570DC657u, 0xD5D8B8F6u,
    0xFDFA534Fu, 0x7F2F2DEEu, 0x2A54E762u, 0xA88199C3u, 0x7A113010u, 0xF8C44EB1u,
    0xADBF843Du, 0x2F6AFA9Cu, 0x07481125u, 0x859D6F84u, 0xD0E6A508u, 0x5233DBA9u,
    0x7481125Bu, 0xF6546CFAu, 0xA32FA676u, 0x21FAD8D7u, 0x09D8336Eu, 0x8B0D4DCFu,
    0xDE768743u, 0x5CA3F9E2u, 0x8E335031u, 0x0CE62E90u, 0x599DE41Cu, 0xDB489ABDu,
    0xF36A7104u, 0x71BF0FA5u, 0x24C4C529u, 0xA611BB88u, 0x53E1DFE0u, 0xD134A141u,
    0x844F6BCDu, 0x069A156Cu, 0x2EB8FED5u, 0xAC6D8074u, 0xF9164AF8u, 0x7BC33459u,
    0xA9539D8Au, 0x2B86E32Bu, 0x7EFD29A7u, 0xFC285706u, 0xD40ABCBFu, 0x56DFC21Eu,
    0x03A40892u, 0x81717633u, 0x3A40892Du, 0xB895F78Cu, 0xEDEE3D00u, 0x6F3B43A1u,
    0x4719A818u, 0xC5CCD6B9u, 0x90B71C35u, 0x12626294u, 0xC0F2CB47u, 0x4227B5E6u,
    0x175C7F6Au, 0x958901CBu, 0xBDABEA72u, 0x3F7E94D3u, 0x6A055E5Fu, 0xE8D020FEu,
    0x1D204496u, 0x9FF53A37u, 0xCA8EF0BBu, 0x485B8E1Au, 0x607965A3u, 0xE2AC1B02u,
    0xB7D7D18Eu, 0x3502AF2Fu, 0xE79206FCu, 0x6547785Du, 0x303CB2D1u, 0xB2E9CC70u,
    0x9ACB27C9u, 0x181E5968u, 0x4D6593E4u, 0xCFB0ED45u,
};
inline uint32_t crcAnchorTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kAnchorTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

class IslandWriter {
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
class PacketReader {
public:
    PacketReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct SpanMsgLinear {
    uint64_t ammo{};
    uint32_t stance{};
    uint16_t ping{};
    uint8_t entityId{};
    uint8_t state{};
    float yaw{};
    uint64_t armor{};
    uint64_t lod{};
    float velZ{};
};
inline void write(IslandWriter& w, const SpanMsgLinear& s) {
    w.writeVarint(0xEAE8);
    w.writeBits(static_cast<uint64_t>(s.ammo), 32);
    w.writeBits(static_cast<uint64_t>(s.stance), 32);
    w.writeBits(static_cast<uint64_t>(s.ping), 4);
    w.writeBits(static_cast<uint64_t>(s.entityId), 8);
    w.writeBits(static_cast<uint64_t>(s.state), 4);
    w.writeFloat(s.yaw, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.armor), 32);
    w.writeBits(static_cast<uint64_t>(s.lod), 32);
    w.writeFloat(s.velZ, -512.0f, 512.0f, 18);
}
inline bool read(PacketReader& r, SpanMsgLinear& s) {
    if (r.readVarint() != 0xEAE8u) return false;
    s.ammo = static_cast<uint64_t>(r.readBits(32));
    s.stance = static_cast<uint32_t>(r.readBits(32));
    s.ping = static_cast<uint16_t>(r.readBits(4));
    s.entityId = static_cast<uint8_t>(r.readBits(8));
    s.state = static_cast<uint8_t>(r.readBits(4));
    s.yaw = r.readFloat(-1024.0f, 1024.0f, 18);
    s.armor = static_cast<uint64_t>(r.readBits(32));
    s.lod = static_cast<uint64_t>(r.readBits(32));
    s.velZ = r.readFloat(-512.0f, 512.0f, 18);
    return !r.bad();
}

} // namespace ath::core
