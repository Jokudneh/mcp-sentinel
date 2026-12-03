// src/core/serialize/token_allocator_056d.inl
// ath engine 41.30-beta -- core/serialize
#include <cstring>
#include <functional>
#include <condition_variable>
#include <atomic>
#include <vector>
#include "ath/ui/fence_arena_04c0.h"

namespace ath::core {

static constexpr const char* kBuild_056d = "41.30-beta";

class HandleWriterLinear {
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
class ShardReaderShared {
public:
    ShardReaderShared(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct IslandRecordDense {
    uint32_t weapon{};
    uint16_t tick{};
    uint8_t score{};
    uint64_t seq{};
    float pitch{};
    float velZ{};
    int32_t anim{};
    uint64_t armor{};
    float velX{};
};
inline void write(HandleWriterLinear& w, const IslandRecordDense& s) {
    w.writeVarint(0xC25B);
    w.writeBits(static_cast<uint64_t>(s.weapon), 8);
    w.writeBits(static_cast<uint64_t>(s.tick), 16);
    w.writeBits(static_cast<uint64_t>(s.score), 4);
    w.writeBits(static_cast<uint64_t>(s.seq), 32);
    w.writeFloat(s.pitch, -360.0f, 360.0f, 18);
    w.writeFloat(s.velZ, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.anim), 32);
    w.writeBits(static_cast<uint64_t>(s.armor), 32);
    w.writeFloat(s.velX, -360.0f, 360.0f, 14);
}
inline bool read(ShardReaderShared& r, IslandRecordDense& s) {
    if (r.readVarint() != 0xC25Bu) return false;
    s.weapon = static_cast<uint32_t>(r.readBits(8));
    s.tick = static_cast<uint16_t>(r.readBits(16));
    s.score = static_cast<uint8_t>(r.readBits(4));
    s.seq = static_cast<uint64_t>(r.readBits(32));
    s.pitch = r.readFloat(-360.0f, 360.0f, 18);
    s.velZ = r.readFloat(-1024.0f, 1024.0f, 16);
    s.anim = static_cast<int32_t>(r.readBits(32));
    s.armor = static_cast<uint64_t>(r.readBits(32));
    s.velX = r.readFloat(-360.0f, 360.0f, 14);
    return !r.bad();
}

inline uint32_t hashSocketMixLocal(const void* data, size_t n, uint32_t seed = 0x7DF22BD6u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x431A70CDu; k = (k << 13) | (k >> 19); k *= 0x3E526731u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x86959772u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x431A70CDu; t = (t << 13) | (t >> 19); t *= 0x3E526731u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BatchTableLocal: reflected CRC table for polynomial 0xA12C10B5.
static const uint32_t kBatchTableLocal[256] = {
    0x00000000u, 0x6A370687u, 0xD46E0D0Eu, 0xBE590B89u, 0xEA843B77u, 0x80B33DF0u,
    0x3EEA3679u, 0x54DD30FEu, 0x97505785u, 0xFD675102u, 0x433E5A8Bu, 0x29095C0Cu,
    0x7DD46CF2u, 0x17E36A75u, 0xA9BA61FCu, 0xC38D677Bu, 0x6CF88E61u, 0x06CF88E6u,
    0xB896836Fu, 0xD2A185E8u, 0x867CB516u, 0xEC4BB391u, 0x5212B818u, 0x3825BE9Fu,
    0xFBA8D9E4u, 0x919FDF63u, 0x2FC6D4EAu, 0x45F1D26Du, 0x112CE293u, 0x7B1BE414u,
    0xC542EF9Du, 0xAF75E91Au, 0xD9F11CC2u, 0xB3C61A45u, 0x0D9F11CCu, 0x67A8174Bu,
    0x337527B5u, 0x59422132u, 0xE71B2ABBu, 0x8D2C2C3Cu, 0x4EA14B47u, 0x24964DC0u,
    0x9ACF4649u, 0xF0F840CEu, 0xA4257030u, 0xCE1276B7u, 0x704B7D3Eu, 0x1A7C7BB9u,
    0xB50992A3u, 0xDF3E9424u, 0x61679FADu, 0x0B50992Au, 0x5F8DA9D4u, 0x35BAAF53u,
    0x8BE3A4DAu, 0xE1D4A25Du, 0x2259C526u, 0x486EC3A1u, 0xF637C828u, 0x9C00CEAFu,
    0xC8DDFE51u, 0xA2EAF8D6u, 0x1CB3F35Fu, 0x7684F5D8u, 0xF1BA18EFu, 0x9B8D1E68u,
    0x25D415E1u, 0x4FE31366u, 0x1B3E2398u, 0x7109251Fu, 0xCF502E96u, 0xA5672811u,
    0x66EA4F6Au, 0x0CDD49EDu, 0xB2844264u, 0xD8B344E3u, 0x8C6E741Du, 0xE659729Au,
    0x58007913u, 0x32377F94u, 0x9D42968Eu, 0xF7759009u, 0x492C9B80u, 0x231B9D07u,
    0x77C6ADF9u, 0x1DF1AB7Eu, 0xA3A8A0F7u, 0xC99FA670u, 0x0A12C10Bu, 0x6025C78Cu,
    0xDE7CCC05u, 0xB44BCA82u, 0xE096FA7Cu, 0x8AA1FCFBu, 0x34F8F772u, 0x5ECFF1F5u,
    0x284B042Du, 0x427C02AAu, 0xFC250923u, 0x96120FA4u, 0xC2CF3F5Au, 0xA8F839DDu,
    0x16A13254u, 0x7C9634D3u, 0xBF1B53A8u, 0xD52C552Fu, 0x6B755EA6u, 0x01425821u,
    0x559F68DFu, 0x3FA86E58u, 0x81F165D1u, 0xEBC66356u, 0x44B38A4Cu, 0x2E848CCBu,
    0x90DD8742u, 0xFAEA81C5u, 0xAE37B13Bu, 0xC400B7BCu, 0x7A59BC35u, 0x106EBAB2u,
    0xD3E3DDC9u, 0xB9D4DB4Eu, 0x078DD0C7u, 0x6DBAD640u, 0x3967E6BEu, 0x5350E039u,
    0xED09EBB0u, 0x873EED37u, 0xA12C10B5u, 0xCB1B1632u, 0x75421DBBu, 0x1F751B3Cu,
    0x4BA82BC2u, 0x219F2D45u, 0x9FC626CCu, 0xF5F1204Bu, 0x367C4730u, 0x5C4B41B7u,
    0xE2124A3Eu, 0x88254CB9u, 0xDCF87C47u, 0xB6CF7AC0u, 0x08967149u, 0x62A177CEu,
    0xCDD49ED4u, 0xA7E39853u, 0x19BA93DAu, 0x738D955Du, 0x2750A5A3u, 0x4D67A324u,
    0xF33EA8ADu, 0x9909AE2Au, 0x5A84C951u, 0x30B3CFD6u, 0x8EEAC45Fu, 0xE4DDC2D8u,
    0xB000F226u, 0xDA37F4A1u, 0x646EFF28u, 0x0E59F9AFu, 0x78DD0C77u, 0x12EA0AF0u,
    0xACB30179u, 0xC68407FEu, 0x92593700u, 0xF86E3187u, 0x46373A0Eu, 0x2C003C89u,
    0xEF8D5BF2u, 0x85BA5D75u, 0x3BE356FCu, 0x51D4507Bu, 0x05096085u, 0x6F3E6602u,
    0xD1676D8Bu, 0xBB506B0Cu, 0x14258216u, 0x7E128491u, 0xC04B8F18u, 0xAA7C899Fu,
    0xFEA1B961u, 0x9496BFE6u, 0x2ACFB46Fu, 0x40F8B2E8u, 0x8375D593u, 0xE942D314u,
    0x571BD89Du, 0x3D2CDE1Au, 0x69F1EEE4u, 0x03C6E863u, 0xBD9FE3EAu, 0xD7A8E56Du,
    0x5096085Au, 0x3AA10EDDu, 0x84F80554u, 0xEECF03D3u, 0xBA12332Du, 0xD02535AAu,
    0x6E7C3E23u, 0x044B38A4u, 0xC7C65FDFu, 0xADF15958u, 0x13A852D1u, 0x799F5456u,
    0x2D4264A8u, 0x4775622Fu, 0xF92C69A6u, 0x931B6F21u, 0x3C6E863Bu, 0x565980BCu,
    0xE8008B35u, 0x82378DB2u, 0xD6EABD4Cu, 0xBCDDBBCBu, 0x0284B042u, 0x68B3B6C5u,
    0xAB3ED1BEu, 0xC109D739u, 0x7F50DCB0u, 0x1567DA37u, 0x41BAEAC9u, 0x2B8DEC4Eu,
    0x95D4E7C7u, 0xFFE3E140u, 0x89671498u, 0xE350121Fu, 0x5D091996u, 0x373E1F11u,
    0x63E32FEFu, 0x09D42968u, 0xB78D22E1u, 0xDDBA2466u, 0x1E37431Du, 0x7400459Au,
    0xCA594E13u, 0xA06E4894u, 0xF4B3786Au, 0x9E847EEDu, 0x20DD7564u, 0x4AEA73E3u,
    0xE59F9AF9u, 0x8FA89C7Eu, 0x31F197F7u, 0x5BC69170u, 0x0F1BA18Eu, 0x652CA709u,
    0xDB75AC80u, 0xB142AA07u, 0x72CFCD7Cu, 0x18F8CBFBu, 0xA6A1C072u, 0xCC96C6F5u,
    0x984BF60Bu, 0xF27CF08Cu, 0x4C25FB05u, 0x2612FD82u,
};
inline uint32_t crcBatchTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBatchTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// BucketTable: reflected CRC table for polynomial 0x86FF604B.
static const uint32_t kBucketTable[256] = {
    0x00000000u, 0x0B79F545u, 0x16F3EA8Au, 0x1D8A1FCFu, 0x2DE7D514u, 0x269E2051u,
    0x3B143F9Eu, 0x306DCADBu, 0x5BCFAA28u, 0x50B65F6Du, 0x4D3C40A2u, 0x4645B5E7u,
    0x76287F3Cu, 0x7D518A79u, 0x60DB95B6u, 0x6BA260F3u, 0xB79F5450u, 0xBCE6A115u,
    0xA16CBEDAu, 0xAA154B9Fu, 0x9A788144u, 0x91017401u, 0x8C8B6BCEu, 0x87F29E8Bu,
    0xEC50FE78u, 0xE7290B3Du, 0xFAA314F2u, 0xF1DAE1B7u, 0xC1B72B6Cu, 0xCACEDE29u,
    0xD744C1E6u, 0xDC3D34A3u, 0x62C06837u, 0x69B99D72u, 0x743382BDu, 0x7F4A77F8u,
    0x4F27BD23u, 0x445E4866u, 0x59D457A9u, 0x52ADA2ECu, 0x390FC21Fu, 0x3276375Au,
    0x2FFC2895u, 0x2485DDD0u, 0x14E8170Bu, 0x1F91E24Eu, 0x021BFD81u, 0x096208C4u,
    0xD55F3C67u, 0xDE26C922u, 0xC3ACD6EDu, 0xC8D523A8u, 0xF8B8E973u, 0xF3C11C36u,
    0xEE4B03F9u, 0xE532F6BCu, 0x8E90964Fu, 0x85E9630Au, 0x98637CC5u, 0x931A8980u,
    0xA377435Bu, 0xA80EB61Eu, 0xB584A9D1u, 0xBEFD5C94u, 0xC580D06Eu, 0xCEF9252Bu,
    0xD3733AE4u, 0xD80ACFA1u, 0xE867057Au, 0xE31EF03Fu, 0xFE94EFF0u, 0xF5ED1AB5u,
    0x9E4F7A46u, 0x95368F03u, 0x88BC90CCu, 0x83C56589u, 0xB3A8AF52u, 0xB8D15A17u,
    0xA55B45D8u, 0xAE22B09Du, 0x721F843Eu, 0x7966717Bu, 0x64EC6EB4u, 0x6F959BF1u,
    0x5FF8512Au, 0x5481A46Fu, 0x490BBBA0u, 0x42724EE5u, 0x29D02E16u, 0x22A9DB53u,
    0x3F23C49Cu, 0x345A31D9u, 0x0437FB02u, 0x0F4E0E47u, 0x12C41188u, 0x19BDE4CDu,
    0xA740B859u, 0xAC394D1Cu, 0xB1B352D3u, 0xBACAA796u, 0x8AA76D4Du, 0x81DE9808u,
    0x9C5487C7u, 0x972D7282u, 0xFC8F1271u, 0xF7F6E734u, 0xEA7CF8FBu, 0xE1050DBEu,
    0xD168C765u, 0xDA113220u, 0xC79B2DEFu, 0xCCE2D8AAu, 0x10DFEC09u, 0x1BA6194Cu,
    0x062C0683u, 0x0D55F3C6u, 0x3D38391Du, 0x3641CC58u, 0x2BCBD397u, 0x20B226D2u,
    0x4B104621u, 0x4069B364u, 0x5DE3ACABu, 0x569A59EEu, 0x66F79335u, 0x6D8E6670u,
    0x700479BFu, 0x7B7D8CFAu, 0x86FF604Bu, 0x8D86950Eu, 0x900C8AC1u, 0x9B757F84u,
    0xAB18B55Fu, 0xA061401Au, 0xBDEB5FD5u, 0xB692AA90u, 0xDD30CA63u, 0xD6493F26u,
    0xCBC320E9u, 0xC0BAD5ACu, 0xF0D71F77u, 0xFBAEEA32u, 0xE624F5FDu, 0xED5D00B8u,
    0x3160341Bu, 0x3A19C15Eu, 0x2793DE91u, 0x2CEA2BD4u, 0x1C87E10Fu, 0x17FE144Au,
    0x0A740B85u, 0x010DFEC0u, 0x6AAF9E33u, 0x61D66B76u, 0x7C5C74B9u, 0x772581FCu,
    0x47484B27u, 0x4C31BE62u, 0x51BBA1ADu, 0x5AC254E8u, 0xE43F087Cu, 0xEF46FD39u,
    0xF2CCE2F6u, 0xF9B517B3u, 0xC9D8DD68u, 0xC2A1282Du, 0xDF2B37E2u, 0xD452C2A7u,
    0xBFF0A254u, 0xB4895711u, 0xA90348DEu, 0xA27ABD9Bu, 0x92177740u, 0x996E8205u,
    0x84E49DCAu, 0x8F9D688Fu, 0x53A05C2Cu, 0x58D9A969u, 0x4553B6A6u, 0x4E2A43E3u,
    0x7E478938u, 0x753E7C7Du, 0x68B463B2u, 0x63CD96F7u, 0x086FF604u, 0x03160341u,
    0x1E9C1C8Eu, 0x15E5E9CBu, 0x25882310u, 0x2EF1D655u, 0x337BC99Au, 0x38023CDFu,
    0x437FB025u, 0x48064560u, 0x558C5AAFu, 0x5EF5AFEAu, 0x6E986531u, 0x65E19074u,
    0x786B8FBBu, 0x73127AFEu, 0x18B01A0Du, 0x13C9EF48u, 0x0E43F087u, 0x053A05C2u,
    0x3557CF19u, 0x3E2E3A5Cu, 0x23A42593u, 0x28DDD0D6u, 0xF4E0E475u, 0xFF991130u,
    0xE2130EFFu, 0xE96AFBBAu, 0xD9073161u, 0xD27EC424u, 0xCFF4DBEBu, 0xC48D2EAEu,
    0xAF2F4E5Du, 0xA456BB18u, 0xB9DCA4D7u, 0xB2A55192u, 0x82C89B49u, 0x89B16E0Cu,
    0x943B71C3u, 0x9F428486u, 0x21BFD812u, 0x2AC62D57u, 0x374C3298u, 0x3C35C7DDu,
    0x0C580D06u, 0x0721F843u, 0x1AABE78Cu, 0x11D212C9u, 0x7A70723Au, 0x7109877Fu,
    0x6C8398B0u, 0x67FA6DF5u, 0x5797A72Eu, 0x5CEE526Bu, 0x41644DA4u, 0x4A1DB8E1u,
    0x96208C42u, 0x9D597907u, 0x80D366C8u, 0x8BAA938Du, 0xBBC75956u, 0xB0BEAC13u,
    0xAD34B3DCu, 0xA64D4699u, 0xCDEF266Au, 0xC696D32Fu, 0xDB1CCCE0u, 0xD06539A5u,
    0xE008F37Eu, 0xEB71063Bu, 0xF6FB19F4u, 0xFD82ECB1u,
};
inline uint32_t crcBucketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBucketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// BoneVec: 3-component vector helpers.
struct BoneVec { float x, y, z; };
inline BoneVec operator+(BoneVec a, BoneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVec operator-(BoneVec a, BoneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVec operator*(BoneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVec a, BoneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVec cross(BoneVec a, BoneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVec a) { return std::sqrt(dot(a, a)); }
inline BoneVec normalize(BoneVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : BoneVec{0, 0, 0}; }
inline BoneVec lerp(BoneVec a, BoneVec b, float t) { return a + (b - a) * t; }

// CursorSinkDense: ring of formatted log records; oldest overwritten when full.
class CursorSinkDense {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 1024];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 1024 ? head_ : 1024; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashProbeMixPacked(const void* data, size_t n, uint32_t seed = 0x3963EDFBu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7D557A21u; k = (k << 15) | (k >> 17); k *= 0xE6E238C7u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x96B02681u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7D557A21u; t = (t << 15) | (t >> 17); t *= 0xE6E238C7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class BucketModeShared : uint16_t {
    Sleeping = 0,
    Duplicate = 2,
    Muted = 3,
    Sequenced = 4,
    Ready = 5,
    Resolved = 6,
    Streaming = 24,
    Open = 7,
    Awake = 32,
    Stalled = 9,
    Active = 10,
    Dirty = 22,
    Resident = 48,
    Sensor = 52,
    Late = 14,
    Dynamic = 30,
    Unique = 33,
    Trigger = 68,
    Occluded = 18,
    Interpolated = 19,
    None = 80,
    Authoritative = 84,
    Predicted = 44,
    Closed = 92,
    Kinematic = 25,
    Ordered = 26,
    Queued = 53,
    Acked = 27,
    Locked = 28,
    Draining = 29
};
inline const char* toString(BucketModeShared v) {
    switch (v) {
        case BucketModeShared::Sleeping: return "Sleeping";
        case BucketModeShared::Duplicate: return "Duplicate";
        case BucketModeShared::Muted: return "Muted";
        case BucketModeShared::Sequenced: return "Sequenced";
        case BucketModeShared::Ready: return "Ready";
        case BucketModeShared::Resolved: return "Resolved";
        case BucketModeShared::Streaming: return "Streaming";
        case BucketModeShared::Open: return "Open";
        case BucketModeShared::Awake: return "Awake";
        case BucketModeShared::Stalled: return "Stalled";
        case BucketModeShared::Active: return "Active";
        case BucketModeShared::Dirty: return "Dirty";
        case BucketModeShared::Resident: return "Resident";
        case BucketModeShared::Sensor: return "Sensor";
        case BucketModeShared::Late: return "Late";
        case BucketModeShared::Dynamic: return "Dynamic";
        case BucketModeShared::Unique: return "Unique";
        case BucketModeShared::Trigger: return "Trigger";
        case BucketModeShared::Occluded: return "Occluded";
        case BucketModeShared::Interpolated: return "Interpolated";
        case BucketModeShared::None: return "None";
        case BucketModeShared::Authoritative: return "Authoritative";
        case BucketModeShared::Predicted: return "Predicted";
        case BucketModeShared::Closed: return "Closed";
        case BucketModeShared::Kinematic: return "Kinematic";
        case BucketModeShared::Ordered: return "Ordered";
        case BucketModeShared::Queued: return "Queued";
        case BucketModeShared::Acked: return "Acked";
        case BucketModeShared::Locked: return "Locked";
        case BucketModeShared::Draining: return "Draining";
    }
    return "?";
}

} // namespace ath::core
