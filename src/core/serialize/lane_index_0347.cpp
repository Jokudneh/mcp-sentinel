// src/core/serialize/lane_index_0347.cpp
// ath engine 41.30-beta -- core/serialize
#include <thread>
#include <new>
#include <cstdint>
#include <condition_variable>
#include <array>
#include <cstddef>
#include <string>
#include <mutex>

namespace ath::core {

static constexpr const char* kBuild_0347 = "41.30-beta";

// VoiceSinkFast: ring of formatted log records; oldest overwritten when full.
class VoiceSinkFast {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 512];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 512 ? head_ : 512; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

class RegionWriter {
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
class BatchReaderPacked {
public:
    BatchReaderPacked(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct NodeMsgLite {
    float pitch{};
    uint32_t ammo{};
    uint32_t health{};
    float posZ{};
    float posX{};
    float yaw{};
};
inline void write(RegionWriter& w, const NodeMsgLite& s) {
    w.writeVarint(0xE78D);
    w.writeFloat(s.pitch, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.ammo), 16);
    w.writeBits(static_cast<uint64_t>(s.health), 16);
    w.writeFloat(s.posZ, -1024.0f, 1024.0f, 16);
    w.writeFloat(s.posX, -360.0f, 360.0f, 18);
    w.writeFloat(s.yaw, -360.0f, 360.0f, 16);
}
inline bool read(BatchReaderPacked& r, NodeMsgLite& s) {
    if (r.readVarint() != 0xE78Du) return false;
    s.pitch = r.readFloat(-1024.0f, 1024.0f, 18);
    s.ammo = static_cast<uint32_t>(r.readBits(16));
    s.health = static_cast<uint32_t>(r.readBits(16));
    s.posZ = r.readFloat(-1024.0f, 1024.0f, 16);
    s.posX = r.readFloat(-360.0f, 360.0f, 18);
    s.yaw = r.readFloat(-360.0f, 360.0f, 16);
    return !r.bad();
}

inline uint32_t hashPacketMixDense(const void* data, size_t n, uint32_t seed = 0x9527DA85u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x22147933u; k = (k << 16) | (k >> 16); k *= 0x6FC62407u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x5E6CD071u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x22147933u; t = (t << 16) | (t >> 16); t *= 0x6FC62407u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashSlotMixLite(const void* data, size_t n, uint32_t seed = 0x2C6CF1C4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6003F57Du; k = (k << 12) | (k >> 20); k *= 0xE57F54C7u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xED03070Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6003F57Du; t = (t << 12) | (t >> 20); t *= 0xE57F54C7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

class EpochWriterOrdered {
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
struct TokenState {
    float posZ{};
    float velY{};
    float posY{};
    uint16_t anim{};
    uint64_t state{};
};
inline void write(EpochWriterOrdered& w, const TokenState& s) {
    w.writeVarint(0xA9B6);
    w.writeFloat(s.posZ, -512.0f, 512.0f, 16);
    w.writeFloat(s.velY, -360.0f, 360.0f, 14);
    w.writeFloat(s.posY, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.anim), 16);
    w.writeBits(static_cast<uint64_t>(s.state), 32);
}
inline bool read(TokenReader& r, TokenState& s) {
    if (r.readVarint() != 0xA9B6u) return false;
    s.posZ = r.readFloat(-512.0f, 512.0f, 16);
    s.velY = r.readFloat(-360.0f, 360.0f, 14);
    s.posY = r.readFloat(-1024.0f, 1024.0f, 16);
    s.anim = static_cast<uint16_t>(r.readBits(16));
    s.state = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

// BucketTableLite: reflected CRC table for polynomial 0x3AC92911.
static const uint32_t kBucketTableLite[256] = {
    0x00000000u, 0x18D9DC85u, 0x31B3B90Au, 0x296A658Fu, 0x16F52037u, 0x0E2CFCB2u,
    0x2746993Du, 0x3F9F45B8u, 0x2DEA406Eu, 0x35339CEBu, 0x1C59F964u, 0x048025E1u,
    0x3B1F6059u, 0x23C6BCDCu, 0x0AACD953u, 0x127505D6u, 0x2E46D2FFu, 0x369F0E7Au,
    0x1FF56BF5u, 0x072CB770u, 0x38B3F2C8u, 0x206A2E4Du, 0x09004BC2u, 0x11D99747u,
    0x03AC9291u, 0x1B754E14u, 0x321F2B9Bu, 0x2AC6F71Eu, 0x1559B2A6u, 0x0D806E23u,
    0x24EA0BACu, 0x3C33D729u, 0x291FF7DDu, 0x31C62B58u, 0x18AC4ED7u, 0x00759252u,
    0x3FEAD7EAu, 0x27330B6Fu, 0x0E596EE0u, 0x1680B265u, 0x04F5B7B3u, 0x1C2C6B36u,
    0x35460EB9u, 0x2D9FD23Cu, 0x12009784u, 0x0AD94B01u, 0x23B32E8Eu, 0x3B6AF20Bu,
    0x07592522u, 0x1F80F9A7u, 0x36EA9C28u, 0x2E3340ADu, 0x11AC0515u, 0x0975D990u,
    0x201FBC1Fu, 0x38C6609Au, 0x2AB3654Cu, 0x326AB9C9u, 0x1B00DC46u, 0x03D900C3u,
    0x3C46457Bu, 0x249F99FEu, 0x0DF5FC71u, 0x152C20F4u, 0x27ADBD99u, 0x3F74611Cu,
    0x161E0493u, 0x0EC7D816u, 0x31589DAEu, 0x2981412Bu, 0x00EB24A4u, 0x1832F821u,
    0x0A47FDF7u, 0x129E2172u, 0x3BF444FDu, 0x232D9878u, 0x1CB2DDC0u, 0x046B0145u,
    0x2D0164CAu, 0x35D8B84Fu, 0x09EB6F66u, 0x1132B3E3u, 0x3858D66Cu, 0x20810AE9u,
    0x1F1E4F51u, 0x07C793D4u, 0x2EADF65Bu, 0x36742ADEu, 0x24012F08u, 0x3CD8F38Du,
    0x15B29602u, 0x0D6B4A87u, 0x32F40F3Fu, 0x2A2DD3BAu, 0x0347B635u, 0x1B9E6AB0u,
    0x0EB24A44u, 0x166B96C1u, 0x3F01F34Eu, 0x27D82FCBu, 0x18476A73u, 0x009EB6F6u,
    0x29F4D379u, 0x312D0FFCu, 0x23580A2Au, 0x3B81D6AFu, 0x12EBB320u, 0x0A326FA5u,
    0x35AD2A1Du, 0x2D74F698u, 0x041E9317u, 0x1CC74F92u, 0x20F498BBu, 0x382D443Eu,
    0x114721B1u, 0x099EFD34u, 0x3601B88Cu, 0x2ED86409u, 0x07B20186u, 0x1F6BDD03u,
    0x0D1ED8D5u, 0x15C70450u, 0x3CAD61DFu, 0x2474BD5Au, 0x1BEBF8E2u, 0x03322467u,
    0x2A5841E8u, 0x32819D6Du, 0x3AC92911u, 0x2210F594u, 0x0B7A901Bu, 0x13A34C9Eu,
    0x2C3C0926u, 0x34E5D5A3u, 0x1D8FB02Cu, 0x05566CA9u, 0x1723697Fu, 0x0FFAB5FAu,
    0x2690D075u, 0x3E490CF0u, 0x01D64948u, 0x190F95CDu, 0x3065F042u, 0x28BC2CC7u,
    0x148FFBEEu, 0x0C56276Bu, 0x253C42E4u, 0x3DE59E61u, 0x027ADBD9u, 0x1AA3075Cu,
    0x33C962D3u, 0x2B10BE56u, 0x3965BB80u, 0x21BC6705u, 0x08D6028Au, 0x100FDE0Fu,
    0x2F909BB7u, 0x37494732u, 0x1E2322BDu, 0x06FAFE38u, 0x13D6DECCu, 0x0B0F0249u,
    0x226567C6u, 0x3ABCBB43u, 0x0523FEFBu, 0x1DFA227Eu, 0x349047F1u, 0x2C499B74u,
    0x3E3C9EA2u, 0x26E54227u, 0x0F8F27A8u, 0x1756FB2Du, 0x28C9BE95u, 0x30106210u,
    0x197A079Fu, 0x01A3DB1Au, 0x3D900C33u, 0x2549D0B6u, 0x0C23B539u, 0x14FA69BCu,
    0x2B652C04u, 0x33BCF081u, 0x1AD6950Eu, 0x020F498Bu, 0x107A4C5Du, 0x08A390D8u,
    0x21C9F557u, 0x391029D2u, 0x068F6C6Au, 0x1E56B0EFu, 0x373CD560u, 0x2FE509E5u,
    0x1D649488u, 0x05BD480Du, 0x2CD72D82u, 0x340EF107u, 0x0B91B4BFu, 0x1348683Au,
    0x3A220DB5u, 0x22FBD130u, 0x308ED4E6u, 0x28570863u, 0x013D6DECu, 0x19E4B169u,
    0x267BF4D1u, 0x3EA22854u, 0x17C84DDBu, 0x0F11915Eu, 0x33224677u, 0x2BFB9AF2u,
    0x0291FF7Du, 0x1A4823F8u, 0x25D76640u, 0x3D0EBAC5u, 0x1464DF4Au, 0x0CBD03CFu,
    0x1EC80619u, 0x0611DA9Cu, 0x2F7BBF13u, 0x37A26396u, 0x083D262Eu, 0x10E4FAABu,
    0x398E9F24u, 0x215743A1u, 0x347B6355u, 0x2CA2BFD0u, 0x05C8DA5Fu, 0x1D1106DAu,
    0x228E4362u, 0x3A579FE7u, 0x133DFA68u, 0x0BE426EDu, 0x1991233Bu, 0x0148FFBEu,
    0x28229A31u, 0x30FB46B4u, 0x0F64030Cu, 0x17BDDF89u, 0x3ED7BA06u, 0x260E6683u,
    0x1A3DB1AAu, 0x02E46D2Fu, 0x2B8E08A0u, 0x3357D425u, 0x0CC8919Du, 0x14114D18u,
    0x3D7B2897u, 0x25A2F412u, 0x37D7F1C4u, 0x2F0E2D41u, 0x066448CEu, 0x1EBD944Bu,
    0x2122D1F3u, 0x39FB0D76u, 0x109168F9u, 0x0848B47Cu,
};
inline uint32_t crcBucketTableLite(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBucketTableLite[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashEntryMixPacked(const void* data, size_t n, uint32_t seed = 0x2B0BC8AFu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xFAC51333u; k = (k << 13) | (k >> 19); k *= 0x70B8BF21u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x7E6FF8F0u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xFAC51333u; t = (t << 13) | (t >> 19); t *= 0x70B8BF21u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashReplicaMix(const void* data, size_t n, uint32_t seed = 0x1B78B9C4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x84C2DDC1u; k = (k << 13) | (k >> 19); k *= 0x71A9CB23u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x796E075Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x84C2DDC1u; t = (t << 13) | (t >> 19); t *= 0x71A9CB23u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PacketTableOrdered: reflected CRC table for polynomial 0x68E877F5.
static const uint32_t kPacketTableOrdered[256] = {
    0x00000000u, 0x498E6D83u, 0x42CC34EDu, 0x0B42596Eu, 0x54488631u, 0x1DC6EBB2u,
    0x1684B2DCu, 0x5F0ADF5Fu, 0x7941E389u, 0x30CF8E0Au, 0x3B8DD764u, 0x7203BAE7u,
    0x2D0965B8u, 0x6487083Bu, 0x6FC55155u, 0x264B3CD6u, 0x235328F9u, 0x6ADD457Au,
    0x619F1C14u, 0x28117197u, 0x771BAEC8u, 0x3E95C34Bu, 0x35D79A25u, 0x7C59F7A6u,
    0x5A12CB70u, 0x139CA6F3u, 0x18DEFF9Du, 0x5150921Eu, 0x0E5A4D41u, 0x47D420C2u,
    0x4C9679ACu, 0x0518142Fu, 0x46A651F2u, 0x0F283C71u, 0x046A651Fu, 0x4DE4089Cu,
    0x12EED7C3u, 0x5B60BA40u, 0x5022E32Eu, 0x19AC8EADu, 0x3FE7B27Bu, 0x7669DFF8u,
    0x7D2B8696u, 0x34A5EB15u, 0x6BAF344Au, 0x222159C9u, 0x296300A7u, 0x60ED6D24u,
    0x65F5790Bu, 0x2C7B1488u, 0x27394DE6u, 0x6EB72065u, 0x31BDFF3Au, 0x783392B9u,
    0x7371CBD7u, 0x3AFFA654u, 0x1CB49A82u, 0x553AF701u, 0x5E78AE6Fu, 0x17F6C3ECu,
    0x48FC1CB3u, 0x01727130u, 0x0A30285Eu, 0x43BE45DDu, 0x5C9C4C0Fu, 0x1512218Cu,
    0x1E5078E2u, 0x57DE1561u, 0x08D4CA3Eu, 0x415AA7BDu, 0x4A18FED3u, 0x03969350u,
    0x25DDAF86u, 0x6C53C205u, 0x67119B6Bu, 0x2E9FF6E8u, 0x719529B7u, 0x381B4434u,
    0x33591D5Au, 0x7AD770D9u, 0x7FCF64F6u, 0x36410975u, 0x3D03501Bu, 0x748D3D98u,
    0x2B87E2C7u, 0x62098F44u, 0x694BD62Au, 0x20C5BBA9u, 0x068E877Fu, 0x4F00EAFCu,
    0x4442B392u, 0x0DCCDE11u, 0x52C6014Eu, 0x1B486CCDu, 0x100A35A3u, 0x59845820u,
    0x1A3A1DFDu, 0x53B4707Eu, 0x58F62910u, 0x11784493u, 0x4E729BCCu, 0x07FCF64Fu,
    0x0CBEAF21u, 0x4530C2A2u, 0x637BFE74u, 0x2AF593F7u, 0x21B7CA99u, 0x6839A71Au,
    0x37337845u, 0x7EBD15C6u, 0x75FF4CA8u, 0x3C71212Bu, 0x39693504u, 0x70E75887u,
    0x7BA501E9u, 0x322B6C6Au, 0x6D21B335u, 0x24AFDEB6u, 0x2FED87D8u, 0x6663EA5Bu,
    0x4028D68Du, 0x09A6BB0Eu, 0x02E4E260u, 0x4B6A8FE3u, 0x146050BCu, 0x5DEE3D3Fu,
    0x56AC6451u, 0x1F2209D2u, 0x68E877F5u, 0x21661A76u, 0x2A244318u, 0x63AA2E9Bu,
    0x3CA0F1C4u, 0x752E9C47u, 0x7E6CC529u, 0x37E2A8AAu, 0x11A9947Cu, 0x5827F9FFu,
    0x5365A091u, 0x1AEBCD12u, 0x45E1124Du, 0x0C6F7FCEu, 0x072D26A0u, 0x4EA34B23u,
    0x4BBB5F0Cu, 0x0235328Fu, 0x09776BE1u, 0x40F90662u, 0x1FF3D93Du, 0x567DB4BEu,
    0x5D3FEDD0u, 0x14B18053u, 0x32FABC85u, 0x7B74D106u, 0x70368868u, 0x39B8E5EBu,
    0x66B23AB4u, 0x2F3C5737u, 0x247E0E59u, 0x6DF063DAu, 0x2E4E2607u, 0x67C04B84u,
    0x6C8212EAu, 0x250C7F69u, 0x7A06A036u, 0x3388CDB5u, 0x38CA94DBu, 0x7144F958u,
    0x570FC58Eu, 0x1E81A80Du, 0x15C3F163u, 0x5C4D9CE0u, 0x034743BFu, 0x4AC92E3Cu,
    0x418B7752u, 0x08051AD1u, 0x0D1D0EFEu, 0x4493637Du, 0x4FD13A13u, 0x065F5790u,
    0x595588CFu, 0x10DBE54Cu, 0x1B99BC22u, 0x5217D1A1u, 0x745CED77u, 0x3DD280F4u,
    0x3690D99Au, 0x7F1EB419u, 0x20146B46u, 0x699A06C5u, 0x62D85FABu, 0x2B563228u,
    0x34743BFAu, 0x7DFA5679u, 0x76B80F17u, 0x3F366294u, 0x603CBDCBu, 0x29B2D048u,
    0x22F08926u, 0x6B7EE4A5u, 0x4D35D873u, 0x04BBB5F0u, 0x0FF9EC9Eu, 0x4677811Du,
    0x197D5E42u, 0x50F333C1u, 0x5BB16AAFu, 0x123F072Cu, 0x17271303u, 0x5EA97E80u,
    0x55EB27EEu, 0x1C654A6Du, 0x436F9532u, 0x0AE1F8B1u, 0x01A3A1DFu, 0x482DCC5Cu,
    0x6E66F08Au, 0x27E89D09u, 0x2CAAC467u, 0x6524A9E4u, 0x3A2E76BBu, 0x73A01B38u,
    0x78E24256u, 0x316C2FD5u, 0x72D26A08u, 0x3B5C078Bu, 0x301E5EE5u, 0x79903366u,
    0x269AEC39u, 0x6F1481BAu, 0x6456D8D4u, 0x2DD8B557u, 0x0B938981u, 0x421DE402u,
    0x495FBD6Cu, 0x00D1D0EFu, 0x5FDB0FB0u, 0x16556233u, 0x1D173B5Du, 0x549956DEu,
    0x518142F1u, 0x180F2F72u, 0x134D761Cu, 0x5AC31B9Fu, 0x05C9C4C0u, 0x4C47A943u,
    0x4705F02Du, 0x0E8B9DAEu, 0x28C0A178u, 0x614ECCFBu, 0x6A0C9595u, 0x2382F816u,
    0x7C882749u, 0x35064ACAu, 0x3E4413A4u, 0x77CA7E27u,
};
inline uint32_t crcPacketTableOrdered(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPacketTableOrdered[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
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
class SocketReader {
public:
    SocketReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct LaneMsg {
    uint64_t mask{};
    float velZ{};
    uint8_t score{};
    uint16_t flags{};
    int32_t team{};
};
inline void write(TokenWriter& w, const LaneMsg& s) {
    w.writeVarint(0xB88B);
    w.writeBits(static_cast<uint64_t>(s.mask), 32);
    w.writeFloat(s.velZ, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.score), 8);
    w.writeBits(static_cast<uint64_t>(s.flags), 8);
    w.writeBits(static_cast<uint64_t>(s.team), 32);
}
inline bool read(SocketReader& r, LaneMsg& s) {
    if (r.readVarint() != 0xB88Bu) return false;
    s.mask = static_cast<uint64_t>(r.readBits(32));
    s.velZ = r.readFloat(-1024.0f, 1024.0f, 16);
    s.score = static_cast<uint8_t>(r.readBits(8));
    s.flags = static_cast<uint16_t>(r.readBits(8));
    s.team = static_cast<int32_t>(r.readBits(32));
    return !r.bad();
}

class BatchWriterLinear {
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
class LayerReaderLocal {
public:
    LayerReaderLocal(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct SlotState {
    uint32_t weapon{};
    int32_t seq{};
    float velZ{};
    uint16_t score{};
    uint64_t stance{};
    float pitch{};
    uint8_t health{};
    uint8_t mask{};
    float velX{};
};
inline void write(BatchWriterLinear& w, const SlotState& s) {
    w.writeVarint(0xCA07);
    w.writeBits(static_cast<uint64_t>(s.weapon), 32);
    w.writeBits(static_cast<uint64_t>(s.seq), 8);
    w.writeFloat(s.velZ, -360.0f, 360.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.score), 8);
    w.writeBits(static_cast<uint64_t>(s.stance), 32);
    w.writeFloat(s.pitch, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.health), 4);
    w.writeBits(static_cast<uint64_t>(s.mask), 4);
    w.writeFloat(s.velX, -360.0f, 360.0f, 14);
}
inline bool read(LayerReaderLocal& r, SlotState& s) {
    if (r.readVarint() != 0xCA07u) return false;
    s.weapon = static_cast<uint32_t>(r.readBits(32));
    s.seq = static_cast<int32_t>(r.readBits(8));
    s.velZ = r.readFloat(-360.0f, 360.0f, 16);
    s.score = static_cast<uint16_t>(r.readBits(8));
    s.stance = static_cast<uint64_t>(r.readBits(32));
    s.pitch = r.readFloat(-512.0f, 512.0f, 16);
    s.health = static_cast<uint8_t>(r.readBits(4));
    s.mask = static_cast<uint8_t>(r.readBits(4));
    s.velX = r.readFloat(-360.0f, 360.0f, 14);
    return !r.bad();
}

// NodeTable: reflected CRC table for polynomial 0xBAFE0AA5.
static const uint32_t kNodeTable[256] = {
    0x00000000u, 0xF6973AC9u, 0x98D260D9u, 0x6E455A10u, 0x4458D4F9u, 0xB2CFEE30u,
    0xDC8AB420u, 0x2A1D8EE9u, 0x88B1A9F2u, 0x7E26933Bu, 0x1063C92Bu, 0xE6F4F3E2u,
    0xCCE97D0Bu, 0x3A7E47C2u, 0x543B1DD2u, 0xA2AC271Bu, 0x649F46AFu, 0x92087C66u,
    0xFC4D2676u, 0x0ADA1CBFu, 0x20C79256u, 0xD650A89Fu, 0xB815F28Fu, 0x4E82C846u,
    0xEC2EEF5Du, 0x1AB9D594u, 0x74FC8F84u, 0x826BB54Du, 0xA8763BA4u, 0x5EE1016Du,
    0x30A45B7Du, 0xC63361B4u, 0xC93E8D5Eu, 0x3FA9B797u, 0x51ECED87u, 0xA77BD74Eu,
    0x8D6659A7u, 0x7BF1636Eu, 0x15B4397Eu, 0xE32303B7u, 0x418F24ACu, 0xB7181E65u,
    0xD95D4475u, 0x2FCA7EBCu, 0x05D7F055u, 0xF340CA9Cu, 0x9D05908Cu, 0x6B92AA45u,
    0xADA1CBF1u, 0x5B36F138u, 0x3573AB28u, 0xC3E491E1u, 0xE9F91F08u, 0x1F6E25C1u,
    0x712B7FD1u, 0x87BC4518u, 0x25106203u, 0xD38758CAu, 0xBDC202DAu, 0x4B553813u,
    0x6148B6FAu, 0x97DF8C33u, 0xF99AD623u, 0x0F0DECEAu, 0xE7810FF7u, 0x1116353Eu,
    0x7F536F2Eu, 0x89C455E7u, 0xA3D9DB0Eu, 0x554EE1C7u, 0x3B0BBBD7u, 0xCD9C811Eu,
    0x6F30A605u, 0x99A79CCCu, 0xF7E2C6DCu, 0x0175FC15u, 0x2B6872FCu, 0xDDFF4835u,
    0xB3BA1225u, 0x452D28ECu, 0x831E4958u, 0x75897391u, 0x1BCC2981u, 0xED5B1348u,
    0xC7469DA1u, 0x31D1A768u, 0x5F94FD78u, 0xA903C7B1u, 0x0BAFE0AAu, 0xFD38DA63u,
    0x937D8073u, 0x65EABABAu, 0x4FF73453u, 0xB9600E9Au, 0xD725548Au, 0x21B26E43u,
    0x2EBF82A9u, 0xD828B860u, 0xB66DE270u, 0x40FAD8B9u, 0x6AE75650u, 0x9C706C99u,
    0xF2353689u, 0x04A20C40u, 0xA60E2B5Bu, 0x50991192u, 0x3EDC4B82u, 0xC84B714Bu,
    0xE256FFA2u, 0x14C1C56Bu, 0x7A849F7Bu, 0x8C13A5B2u, 0x4A20C406u, 0xBCB7FECFu,
    0xD2F2A4DFu, 0x24659E16u, 0x0E7810FFu, 0xF8EF2A36u, 0x96AA7026u, 0x603D4AEFu,
    0xC2916DF4u, 0x3406573Du, 0x5A430D2Du, 0xACD437E4u, 0x86C9B90Du, 0x705E83C4u,
    0x1E1BD9D4u, 0xE88CE31Du, 0xBAFE0AA5u, 0x4C69306Cu, 0x222C6A7Cu, 0xD4BB50B5u,
    0xFEA6DE5Cu, 0x0831E495u, 0x6674BE85u, 0x90E3844Cu, 0x324FA357u, 0xC4D8999Eu,
    0xAA9DC38Eu, 0x5C0AF947u, 0x761777AEu, 0x80804D67u, 0xEEC51777u, 0x18522DBEu,
    0xDE614C0Au, 0x28F676C3u, 0x46B32CD3u, 0xB024161Au, 0x9A3998F3u, 0x6CAEA23Au,
    0x02EBF82Au, 0xF47CC2E3u, 0x56D0E5F8u, 0xA047DF31u, 0xCE028521u, 0x3895BFE8u,
    0x12883101u, 0xE41F0BC8u, 0x8A5A51D8u, 0x7CCD6B11u, 0x73C087FBu, 0x8557BD32u,
    0xEB12E722u, 0x1D85DDEBu, 0x37985302u, 0xC10F69CBu, 0xAF4A33DBu, 0x59DD0912u,
    0xFB712E09u, 0x0DE614C0u, 0x63A34ED0u, 0x95347419u, 0xBF29FAF0u, 0x49BEC039u,
    0x27FB9A29u, 0xD16CA0E0u, 0x175FC154u, 0xE1C8FB9Du, 0x8F8DA18Du, 0x791A9B44u,
    0x530715ADu, 0xA5902F64u, 0xCBD57574u, 0x3D424FBDu, 0x9FEE68A6u, 0x6979526Fu,
    0x073C087Fu, 0xF1AB32B6u, 0xDBB6BC5Fu, 0x2D218696u, 0x4364DC86u, 0xB5F3E64Fu,
    0x5D7F0552u, 0xABE83F9Bu, 0xC5AD658Bu, 0x333A5F42u, 0x1927D1ABu, 0xEFB0EB62u,
    0x81F5B172u, 0x77628BBBu, 0xD5CEACA0u, 0x23599669u, 0x4D1CCC79u, 0xBB8BF6B0u,
    0x91967859u, 0x67014290u, 0x09441880u, 0xFFD32249u, 0x39E043FDu, 0xCF777934u,
    0xA1322324u, 0x57A519EDu, 0x7DB89704u, 0x8B2FADCDu, 0xE56AF7DDu, 0x13FDCD14u,
    0xB151EA0Fu, 0x47C6D0C6u, 0x29838AD6u, 0xDF14B01Fu, 0xF5093EF6u, 0x039E043Fu,
    0x6DDB5E2Fu, 0x9B4C64E6u, 0x9441880Cu, 0x62D6B2C5u, 0x0C93E8D5u, 0xFA04D21Cu,
    0xD0195CF5u, 0x268E663Cu, 0x48CB3C2Cu, 0xBE5C06E5u, 0x1CF021FEu, 0xEA671B37u,
    0x84224127u, 0x72B57BEEu, 0x58A8F507u, 0xAE3FCFCEu, 0xC07A95DEu, 0x36EDAF17u,
    0xF0DECEA3u, 0x0649F46Au, 0x680CAE7Au, 0x9E9B94B3u, 0xB4861A5Au, 0x42112093u,
    0x2C547A83u, 0xDAC3404Au, 0x786F6751u, 0x8EF85D98u, 0xE0BD0788u, 0x162A3D41u,
    0x3C37B3A8u, 0xCAA08961u, 0xA4E5D371u, 0x5272E9B8u,
};
inline uint32_t crcNodeTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kNodeTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashTicketMixOrdered(const void* data, size_t n, uint32_t seed = 0xAA26B2C1u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDCF6EC7Du; k = (k << 13) | (k >> 19); k *= 0x12DE73CFu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xB26B1B6Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDCF6EC7Du; t = (t << 13) | (t >> 19); t *= 0x12DE73CFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashSocketMixShared(const void* data, size_t n, uint32_t seed = 0x448DB0A6u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC9293AF7u; k = (k << 12) | (k >> 20); k *= 0x75864041u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x1CB300C7u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC9293AF7u; t = (t << 12) | (t >> 20); t *= 0x75864041u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

class BoneWriterSparse {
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
class ShardReader {
public:
    ShardReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct SocketRecordLocal {
    uint8_t health{};
    float posZ{};
    uint64_t team{};
    int32_t ping{};
    uint32_t armor{};
};
inline void write(BoneWriterSparse& w, const SocketRecordLocal& s) {
    w.writeVarint(0x39EC);
    w.writeBits(static_cast<uint64_t>(s.health), 4);
    w.writeFloat(s.posZ, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.team), 32);
    w.writeBits(static_cast<uint64_t>(s.ping), 32);
    w.writeBits(static_cast<uint64_t>(s.armor), 32);
}
inline bool read(ShardReader& r, SocketRecordLocal& s) {
    if (r.readVarint() != 0x39ECu) return false;
    s.health = static_cast<uint8_t>(r.readBits(4));
    s.posZ = r.readFloat(-360.0f, 360.0f, 14);
    s.team = static_cast<uint64_t>(r.readBits(32));
    s.ping = static_cast<int32_t>(r.readBits(32));
    s.armor = static_cast<uint32_t>(r.readBits(32));
    return !r.bad();
}

inline uint32_t hashLayerMix(const void* data, size_t n, uint32_t seed = 0x4BAEDF50u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xABB44F77u; k = (k << 11) | (k >> 21); k *= 0x3AF4BA47u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x563CA690u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xABB44F77u; t = (t << 11) | (t >> 21); t *= 0x3AF4BA47u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::core
