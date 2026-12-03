// src/core/serialize/lane_tracker_058b.cpp
// ath engine 41.30-beta -- core/serialize
#include <new>
#include <vector>
#include <condition_variable>
#include <memory>
#include <cstdint>
#include <cstdlib>
#include <algorithm>
#include <mutex>
#include <array>
#include <cmath>

namespace ath::core {

static constexpr const char* kBuild_058b = "41.30-beta";

// BatchTableMt: reflected CRC table for polynomial 0xC3935C03.
static const uint32_t kBatchTableMt[256] = {
    0x00000000u, 0xB498C78Au, 0xEE173713u, 0x5A8FF099u, 0x5B08D621u, 0xEF9011ABu,
    0xB51FE132u, 0x018726B8u, 0xB611AC42u, 0x02896BC8u, 0x58069B51u, 0xEC9E5CDBu,
    0xED197A63u, 0x5981BDE9u, 0x030E4D70u, 0xB7968AFAu, 0xEB05E083u, 0x5F9D2709u,
    0x0512D790u, 0xB18A101Au, 0xB00D36A2u, 0x0495F128u, 0x5E1A01B1u, 0xEA82C63Bu,
    0x5D144CC1u, 0xE98C8B4Bu, 0xB3037BD2u, 0x079BBC58u, 0x061C9AE0u, 0xB2845D6Au,
    0xE80BADF3u, 0x5C936A79u, 0x512D7901u, 0xE5B5BE8Bu, 0xBF3A4E12u, 0x0BA28998u,
    0x0A25AF20u, 0xBEBD68AAu, 0xE4329833u, 0x50AA5FB9u, 0xE73CD543u, 0x53A412C9u,
    0x092BE250u, 0xBDB325DAu, 0xBC340362u, 0x08ACC4E8u, 0x52233471u, 0xE6BBF3FBu,
    0xBA289982u, 0x0EB05E08u, 0x543FAE91u, 0xE0A7691Bu, 0xE1204FA3u, 0x55B88829u,
    0x0F3778B0u, 0xBBAFBF3Au, 0x0C3935C0u, 0xB8A1F24Au, 0xE22E02D3u, 0x56B6C559u,
    0x5731E3E1u, 0xE3A9246Bu, 0xB926D4F2u, 0x0DBE1378u, 0xA25AF202u, 0x16C23588u,
    0x4C4DC511u, 0xF8D5029Bu, 0xF9522423u, 0x4DCAE3A9u, 0x17451330u, 0xA3DDD4BAu,
    0x144B5E40u, 0xA0D399CAu, 0xFA5C6953u, 0x4EC4AED9u, 0x4F438861u, 0xFBDB4FEBu,
    0xA154BF72u, 0x15CC78F8u, 0x495F1281u, 0xFDC7D50Bu, 0xA7482592u, 0x13D0E218u,
    0x1257C4A0u, 0xA6CF032Au, 0xFC40F3B3u, 0x48D83439u, 0xFF4EBEC3u, 0x4BD67949u,
    0x115989D0u, 0xA5C14E5Au, 0xA44668E2u, 0x10DEAF68u, 0x4A515FF1u, 0xFEC9987Bu,
    0xF3778B03u, 0x47EF4C89u, 0x1D60BC10u, 0xA9F87B9Au, 0xA87F5D22u, 0x1CE79AA8u,
    0x46686A31u, 0xF2F0ADBBu, 0x45662741u, 0xF1FEE0CBu, 0xAB711052u, 0x1FE9D7D8u,
    0x1E6EF160u, 0xAAF636EAu, 0xF079C673u, 0x44E101F9u, 0x18726B80u, 0xACEAAC0Au,
    0xF6655C93u, 0x42FD9B19u, 0x437ABDA1u, 0xF7E27A2Bu, 0xAD6D8AB2u, 0x19F54D38u,
    0xAE63C7C2u, 0x1AFB0048u, 0x4074F0D1u, 0xF4EC375Bu, 0xF56B11E3u, 0x41F3D669u,
    0x1B7C26F0u, 0xAFE4E17Au, 0xC3935C03u, 0x770B9B89u, 0x2D846B10u, 0x991CAC9Au,
    0x989B8A22u, 0x2C034DA8u, 0x768CBD31u, 0xC2147ABBu, 0x7582F041u, 0xC11A37CBu,
    0x9B95C752u, 0x2F0D00D8u, 0x2E8A2660u, 0x9A12E1EAu, 0xC09D1173u, 0x7405D6F9u,
    0x2896BC80u, 0x9C0E7B0Au, 0xC6818B93u, 0x72194C19u, 0x739E6AA1u, 0xC706AD2Bu,
    0x9D895DB2u, 0x29119A38u, 0x9E8710C2u, 0x2A1FD748u, 0x709027D1u, 0xC408E05Bu,
    0xC58FC6E3u, 0x71170169u, 0x2B98F1F0u, 0x9F00367Au, 0x92BE2502u, 0x2626E288u,
    0x7CA91211u, 0xC831D59Bu, 0xC9B6F323u, 0x7D2E34A9u, 0x27A1C430u, 0x933903BAu,
    0x24AF8940u, 0x90374ECAu, 0xCAB8BE53u, 0x7E2079D9u, 0x7FA75F61u, 0xCB3F98EBu,
    0x91B06872u, 0x2528AFF8u, 0x79BBC581u, 0xCD23020Bu, 0x97ACF292u, 0x23343518u,
    0x22B313A0u, 0x962BD42Au, 0xCCA424B3u, 0x783CE339u, 0xCFAA69C3u, 0x7B32AE49u,
    0x21BD5ED0u, 0x9525995Au, 0x94A2BFE2u, 0x203A7868u, 0x7AB588F1u, 0xCE2D4F7Bu,
    0x61C9AE01u, 0xD551698Bu, 0x8FDE9912u, 0x3B465E98u, 0x3AC17820u, 0x8E59BFAAu,
    0xD4D64F33u, 0x604E88B9u, 0xD7D80243u, 0x6340C5C9u, 0x39CF3550u, 0x8D57F2DAu,
    0x8CD0D462u, 0x384813E8u, 0x62C7E371u, 0xD65F24FBu, 0x8ACC4E82u, 0x3E548908u,
    0x64DB7991u, 0xD043BE1Bu, 0xD1C498A3u, 0x655C5F29u, 0x3FD3AFB0u, 0x8B4B683Au,
    0x3CDDE2C0u, 0x8845254Au, 0xD2CAD5D3u, 0x66521259u, 0x67D534E1u, 0xD34DF36Bu,
    0x89C203F2u, 0x3D5AC478u, 0x30E4D700u, 0x847C108Au, 0xDEF3E013u, 0x6A6B2799u,
    0x6BEC0121u, 0xDF74C6ABu, 0x85FB3632u, 0x3163F1B8u, 0x86F57B42u, 0x326DBCC8u,
    0x68E24C51u, 0xDC7A8BDBu, 0xDDFDAD63u, 0x69656AE9u, 0x33EA9A70u, 0x87725DFAu,
    0xDBE13783u, 0x6F79F009u, 0x35F60090u, 0x816EC71Au, 0x80E9E1A2u, 0x34712628u,
    0x6EFED6B1u, 0xDA66113Bu, 0x6DF09BC1u, 0xD9685C4Bu, 0x83E7ACD2u, 0x377F6B58u,
    0x36F84DE0u, 0x82608A6Au, 0xD8EF7AF3u, 0x6C77BD79u,
};
inline uint32_t crcBatchTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBatchTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ChannelVecLite: 3-component vector helpers.
struct ChannelVecLite { float x, y, z; };
inline ChannelVecLite operator+(ChannelVecLite a, ChannelVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVecLite operator-(ChannelVecLite a, ChannelVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVecLite operator*(ChannelVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVecLite a, ChannelVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVecLite cross(ChannelVecLite a, ChannelVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVecLite a) { return std::sqrt(dot(a, a)); }
inline ChannelVecLite normalize(ChannelVecLite a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ChannelVecLite{0, 0, 0}; }
inline ChannelVecLite lerp(ChannelVecLite a, ChannelVecLite b, float t) { return a + (b - a) * t; }

// BucketSinkLocal: ring of formatted log records; oldest overwritten when full.
class BucketSinkLocal {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// BucketSinkLite: ring of formatted log records; oldest overwritten when full.
class BucketSinkLite {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashTokenMixStable(const void* data, size_t n, uint32_t seed = 0x700ADEABu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x09AC2F03u; k = (k << 15) | (k >> 17); k *= 0x36DF6257u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xDAFD5517u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x09AC2F03u; t = (t << 15) | (t >> 17); t *= 0x36DF6257u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

class SpanWriterMt {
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
struct LaneState {
    int32_t seq{};
    float posX{};
    int32_t ammo{};
    float posY{};
    float velZ{};
    uint16_t score{};
    uint8_t mask{};
    float pitch{};
    float yaw{};
};
inline void write(SpanWriterMt& w, const LaneState& s) {
    w.writeVarint(0x1BBF);
    w.writeBits(static_cast<uint64_t>(s.seq), 16);
    w.writeFloat(s.posX, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.ammo), 32);
    w.writeFloat(s.posY, -360.0f, 360.0f, 16);
    w.writeFloat(s.velZ, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.score), 8);
    w.writeBits(static_cast<uint64_t>(s.mask), 4);
    w.writeFloat(s.pitch, -360.0f, 360.0f, 18);
    w.writeFloat(s.yaw, -360.0f, 360.0f, 16);
}
inline bool read(PacketReader& r, LaneState& s) {
    if (r.readVarint() != 0x1BBFu) return false;
    s.seq = static_cast<int32_t>(r.readBits(16));
    s.posX = r.readFloat(-512.0f, 512.0f, 16);
    s.ammo = static_cast<int32_t>(r.readBits(32));
    s.posY = r.readFloat(-360.0f, 360.0f, 16);
    s.velZ = r.readFloat(-512.0f, 512.0f, 14);
    s.score = static_cast<uint16_t>(r.readBits(8));
    s.mask = static_cast<uint8_t>(r.readBits(4));
    s.pitch = r.readFloat(-360.0f, 360.0f, 18);
    s.yaw = r.readFloat(-360.0f, 360.0f, 16);
    return !r.bad();
}

inline uint32_t hashSpanMix(const void* data, size_t n, uint32_t seed = 0x8FAAB89Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDA16FC8Du; k = (k << 15) | (k >> 17); k *= 0x18289499u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xFFB0290Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDA16FC8Du; t = (t << 15) | (t >> 17); t *= 0x18289499u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashSlotMix(const void* data, size_t n, uint32_t seed = 0x65A8EA10u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6D5743D3u; k = (k << 15) | (k >> 17); k *= 0xD61AD209u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x5C848315u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6D5743D3u; t = (t << 15) | (t >> 17); t *= 0xD61AD209u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashTileMix(const void* data, size_t n, uint32_t seed = 0x8C9973A9u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6E0B977Bu; k = (k << 16) | (k >> 16); k *= 0x4D05F3D1u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x0ABFAE7Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6E0B977Bu; t = (t << 16) | (t >> 16); t *= 0x4D05F3D1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LaneTable: reflected CRC table for polynomial 0xF1A0B0D7.
static const uint32_t kLaneTable[256] = {
    0x00000000u, 0x1C11D5B8u, 0x3823AB70u, 0x24327EC8u, 0x704756E0u, 0x6C568358u,
    0x4864FD90u, 0x54752828u, 0xE08EADC0u, 0xFC9F7878u, 0xD8AD06B0u, 0xC4BCD308u,
    0x90C9FB20u, 0x8CD82E98u, 0xA8EA5050u, 0xB4FB85E8u, 0x225C3A2Fu, 0x3E4DEF97u,
    0x1A7F915Fu, 0x066E44E7u, 0x521B6CCFu, 0x4E0AB977u, 0x6A38C7BFu, 0x76291207u,
    0xC2D297EFu, 0xDEC34257u, 0xFAF13C9Fu, 0xE6E0E927u, 0xB295C10Fu, 0xAE8414B7u,
    0x8AB66A7Fu, 0x96A7BFC7u, 0x44B8745Eu, 0x58A9A1E6u, 0x7C9BDF2Eu, 0x608A0A96u,
    0x34FF22BEu, 0x28EEF706u, 0x0CDC89CEu, 0x10CD5C76u, 0xA436D99Eu, 0xB8270C26u,
    0x9C1572EEu, 0x8004A756u, 0xD4718F7Eu, 0xC8605AC6u, 0xEC52240Eu, 0xF043F1B6u,
    0x66E44E71u, 0x7AF59BC9u, 0x5EC7E501u, 0x42D630B9u, 0x16A31891u, 0x0AB2CD29u,
    0x2E80B3E1u, 0x32916659u, 0x866AE3B1u, 0x9A7B3609u, 0xBE4948C1u, 0xA2589D79u,
    0xF62DB551u, 0xEA3C60E9u, 0xCE0E1E21u, 0xD21FCB99u, 0x8970E8BCu, 0x95613D04u,
    0xB15343CCu, 0xAD429674u, 0xF937BE5Cu, 0xE5266BE4u, 0xC114152Cu, 0xDD05C094u,
    0x69FE457Cu, 0x75EF90C4u, 0x51DDEE0Cu, 0x4DCC3BB4u, 0x19B9139Cu, 0x05A8C624u,
    0x219AB8ECu, 0x3D8B6D54u, 0xAB2CD293u, 0xB73D072Bu, 0x930F79E3u, 0x8F1EAC5Bu,
    0xDB6B8473u, 0xC77A51CBu, 0xE3482F03u, 0xFF59FABBu, 0x4BA27F53u, 0x57B3AAEBu,
    0x7381D423u, 0x6F90019Bu, 0x3BE529B3u, 0x27F4FC0Bu, 0x03C682C3u, 0x1FD7577Bu,
    0xCDC89CE2u, 0xD1D9495Au, 0xF5EB3792u, 0xE9FAE22Au, 0xBD8FCA02u, 0xA19E1FBAu,
    0x85AC6172u, 0x99BDB4CAu, 0x2D463122u, 0x3157E49Au, 0x15659A52u, 0x09744FEAu,
    0x5D0167C2u, 0x4110B27Au, 0x6522CCB2u, 0x7933190Au, 0xEF94A6CDu, 0xF3857375u,
    0xD7B70DBDu, 0xCBA6D805u, 0x9FD3F02Du, 0x83C22595u, 0xA7F05B5Du, 0xBBE18EE5u,
    0x0F1A0B0Du, 0x130BDEB5u, 0x3739A07Du, 0x2B2875C5u, 0x7F5D5DEDu, 0x634C8855u,
    0x477EF69Du, 0x5B6F2325u, 0xF1A0B0D7u, 0xEDB1656Fu, 0xC9831BA7u, 0xD592CE1Fu,
    0x81E7E637u, 0x9DF6338Fu, 0xB9C44D47u, 0xA5D598FFu, 0x112E1D17u, 0x0D3FC8AFu,
    0x290DB667u, 0x351C63DFu, 0x61694BF7u, 0x7D789E4Fu, 0x594AE087u, 0x455B353Fu,
    0xD3FC8AF8u, 0xCFED5F40u, 0xEBDF2188u, 0xF7CEF430u, 0xA3BBDC18u, 0xBFAA09A0u,
    0x9B987768u, 0x8789A2D0u, 0x33722738u, 0x2F63F280u, 0x0B518C48u, 0x174059F0u,
    0x433571D8u, 0x5F24A460u, 0x7B16DAA8u, 0x67070F10u, 0xB518C489u, 0xA9091131u,
    0x8D3B6FF9u, 0x912ABA41u, 0xC55F9269u, 0xD94E47D1u, 0xFD7C3919u, 0xE16DECA1u,
    0x55966949u, 0x4987BCF1u, 0x6DB5C239u, 0x71A41781u, 0x25D13FA9u, 0x39C0EA11u,
    0x1DF294D9u, 0x01E34161u, 0x9744FEA6u, 0x8B552B1Eu, 0xAF6755D6u, 0xB376806Eu,
    0xE703A846u, 0xFB127DFEu, 0xDF200336u, 0xC331D68Eu, 0x77CA5366u, 0x6BDB86DEu,
    0x4FE9F816u, 0x53F82DAEu, 0x078D0586u, 0x1B9CD03Eu, 0x3FAEAEF6u, 0x23BF7B4Eu,
    0x78D0586Bu, 0x64C18DD3u, 0x40F3F31Bu, 0x5CE226A3u, 0x08970E8Bu, 0x1486DB33u,
    0x30B4A5FBu, 0x2CA57043u, 0x985EF5ABu, 0x844F2013u, 0xA07D5EDBu, 0xBC6C8B63u,
    0xE819A34Bu, 0xF40876F3u, 0xD03A083Bu, 0xCC2BDD83u, 0x5A8C6244u, 0x469DB7FCu,
    0x62AFC934u, 0x7EBE1C8Cu, 0x2ACB34A4u, 0x36DAE11Cu, 0x12E89FD4u, 0x0EF94A6Cu,
    0xBA02CF84u, 0xA6131A3Cu, 0x822164F4u, 0x9E30B14Cu, 0xCA459964u, 0xD6544CDCu,
    0xF2663214u, 0xEE77E7ACu, 0x3C682C35u, 0x2079F98Du, 0x044B8745u, 0x185A52FDu,
    0x4C2F7AD5u, 0x503EAF6Du, 0x740CD1A5u, 0x681D041Du, 0xDCE681F5u, 0xC0F7544Du,
    0xE4C52A85u, 0xF8D4FF3Du, 0xACA1D715u, 0xB0B002ADu, 0x94827C65u, 0x8893A9DDu,
    0x1E34161Au, 0x0225C3A2u, 0x2617BD6Au, 0x3A0668D2u, 0x6E7340FAu, 0x72629542u,
    0x5650EB8Au, 0x4A413E32u, 0xFEBABBDAu, 0xE2AB6E62u, 0xC69910AAu, 0xDA88C512u,
    0x8EFDED3Au, 0x92EC3882u, 0xB6DE464Au, 0xAACF93F2u,
};
inline uint32_t crcLaneTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLaneTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::core
