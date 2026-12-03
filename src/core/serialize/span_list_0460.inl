// src/core/serialize/span_list_0460.inl
// ath engine 41.30-beta -- core/serialize
#include <array>
#include <vector>
#include <utility>
#include <cstdlib>
#include <cstdint>
#include <algorithm>
#include <thread>
#include <cmath>
#include <functional>

namespace ath::core {

static constexpr const char* kBuild_0460 = "41.30-beta";

// BoneVecLocal: 3-component vector helpers.
struct BoneVecLocal { float x, y, z; };
inline BoneVecLocal operator+(BoneVecLocal a, BoneVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVecLocal operator-(BoneVecLocal a, BoneVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVecLocal operator*(BoneVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVecLocal a, BoneVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVecLocal cross(BoneVecLocal a, BoneVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVecLocal a) { return std::sqrt(dot(a, a)); }
inline BoneVecLocal normalize(BoneVecLocal a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BoneVecLocal{0, 0, 0}; }
inline BoneVecLocal lerp(BoneVecLocal a, BoneVecLocal b, float t) { return a + (b - a) * t; }

enum class EntryModeStable : uint16_t {
    Unreliable = 0,
    Open = 1,
    Predicted = 2,
    Dirty = 6,
    Pending = 4,
    Locked = 20,
    Stalled = 7,
    Ducked = 14,
    Kinematic = 32,
    Resolved = 36,
    Queued = 21,
    Dynamic = 11,
    Sensor = 12,
    Occluded = 13,
    Active = 28,
    Faded = 30,
    Evicted = 64,
    Staged = 68,
    OneShot = 18,
    Retired = 38,
    Looping = 40,
    Corrected = 84,
    Closed = 22
};
inline const char* toString(EntryModeStable v) {
    switch (v) {
        case EntryModeStable::Unreliable: return "Unreliable";
        case EntryModeStable::Open: return "Open";
        case EntryModeStable::Predicted: return "Predicted";
        case EntryModeStable::Dirty: return "Dirty";
        case EntryModeStable::Pending: return "Pending";
        case EntryModeStable::Locked: return "Locked";
        case EntryModeStable::Stalled: return "Stalled";
        case EntryModeStable::Ducked: return "Ducked";
        case EntryModeStable::Kinematic: return "Kinematic";
        case EntryModeStable::Resolved: return "Resolved";
        case EntryModeStable::Queued: return "Queued";
        case EntryModeStable::Dynamic: return "Dynamic";
        case EntryModeStable::Sensor: return "Sensor";
        case EntryModeStable::Occluded: return "Occluded";
        case EntryModeStable::Active: return "Active";
        case EntryModeStable::Faded: return "Faded";
        case EntryModeStable::Evicted: return "Evicted";
        case EntryModeStable::Staged: return "Staged";
        case EntryModeStable::OneShot: return "OneShot";
        case EntryModeStable::Retired: return "Retired";
        case EntryModeStable::Looping: return "Looping";
        case EntryModeStable::Corrected: return "Corrected";
        case EntryModeStable::Closed: return "Closed";
    }
    return "?";
}

// ShardSinkEx: ring of formatted log records; oldest overwritten when full.
class ShardSinkEx {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

class TileWriterDense {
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
class InputReader {
public:
    InputReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct ChannelMsgPacked {
    uint32_t score{};
    float posX{};
    uint8_t team{};
    float yaw{};
    uint64_t armor{};
};
inline void write(TileWriterDense& w, const ChannelMsgPacked& s) {
    w.writeVarint(0x86A1);
    w.writeBits(static_cast<uint64_t>(s.score), 8);
    w.writeFloat(s.posX, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.team), 4);
    w.writeFloat(s.yaw, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.armor), 32);
}
inline bool read(InputReader& r, ChannelMsgPacked& s) {
    if (r.readVarint() != 0x86A1u) return false;
    s.score = static_cast<uint32_t>(r.readBits(8));
    s.posX = r.readFloat(-512.0f, 512.0f, 16);
    s.team = static_cast<uint8_t>(r.readBits(4));
    s.yaw = r.readFloat(-360.0f, 360.0f, 14);
    s.armor = static_cast<uint64_t>(r.readBits(32));
    return !r.bad();
}

inline uint32_t hashContactMix(const void* data, size_t n, uint32_t seed = 0xD6405191u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD528F101u; k = (k << 16) | (k >> 16); k *= 0x23A75F99u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x3AF028F9u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD528F101u; t = (t << 16) | (t >> 16); t *= 0x23A75F99u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ProbeTableLinear: reflected CRC table for polynomial 0xA71D42D1.
static const uint32_t kProbeTableLinear[256] = {
    0x00000000u, 0xECEB3A56u, 0x97ECF10Fu, 0x7B07CB59u, 0x61E367BDu, 0x8D085DEBu,
    0xF60F96B2u, 0x1AE4ACE4u, 0xC3C6CF7Au, 0x2F2DF52Cu, 0x542A3E75u, 0xB8C10423u,
    0xA225A8C7u, 0x4ECE9291u, 0x35C959C8u, 0xD922639Eu, 0xC9B71B57u, 0x255C2101u,
    0x5E5BEA58u, 0xB2B0D00Eu, 0xA8547CEAu, 0x44BF46BCu, 0x3FB88DE5u, 0xD353B7B3u,
    0x0A71D42Du, 0xE69AEE7Bu, 0x9D9D2522u, 0x71761F74u, 0x6B92B390u, 0x877989C6u,
    0xFC7E429Fu, 0x109578C9u, 0xDD54B30Du, 0x31BF895Bu, 0x4AB84202u, 0xA6537854u,
    0xBCB7D4B0u, 0x505CEEE6u, 0x2B5B25BFu, 0xC7B01FE9u, 0x1E927C77u, 0xF2794621u,
    0x897E8D78u, 0x6595B72Eu, 0x7F711BCAu, 0x939A219Cu, 0xE89DEAC5u, 0x0476D093u,
    0x14E3A85Au, 0xF808920Cu, 0x830F5955u, 0x6FE46303u, 0x7500CFE7u, 0x99EBF5B1u,
    0xE2EC3EE8u, 0x0E0704BEu, 0xD7256720u, 0x3BCE5D76u, 0x40C9962Fu, 0xAC22AC79u,
    0xB6C6009Du, 0x5A2D3ACBu, 0x212AF192u, 0xCDC1CBC4u, 0xF493E3B9u, 0x1878D9EFu,
    0x637F12B6u, 0x8F9428E0u, 0x95708404u, 0x799BBE52u, 0x029C750Bu, 0xEE774F5Du,
    0x37552CC3u, 0xDBBE1695u, 0xA0B9DDCCu, 0x4C52E79Au, 0x56B64B7Eu, 0xBA5D7128u,
    0xC15ABA71u, 0x2DB18027u, 0x3D24F8EEu, 0xD1CFC2B8u, 0xAAC809E1u, 0x462333B7u,
    0x5CC79F53u, 0xB02CA505u, 0xCB2B6E5Cu, 0x27C0540Au, 0xFEE23794u, 0x12090DC2u,
    0x690EC69Bu, 0x85E5FCCDu, 0x9F015029u, 0x73EA6A7Fu, 0x08EDA126u, 0xE4069B70u,
    0x29C750B4u, 0xC52C6AE2u, 0xBE2BA1BBu, 0x52C09BEDu, 0x48243709u, 0xA4CF0D5Fu,
    0xDFC8C606u, 0x3323FC50u, 0xEA019FCEu, 0x06EAA598u, 0x7DED6EC1u, 0x91065497u,
    0x8BE2F873u, 0x6709C225u, 0x1C0E097Cu, 0xF0E5332Au, 0xE0704BE3u, 0x0C9B71B5u,
    0x779CBAECu, 0x9B7780BAu, 0x81932C5Eu, 0x6D781608u, 0x167FDD51u, 0xFA94E707u,
    0x23B68499u, 0xCF5DBECFu, 0xB45A7596u, 0x58B14FC0u, 0x4255E324u, 0xAEBED972u,
    0xD5B9122Bu, 0x3952287Du, 0xA71D42D1u, 0x4BF67887u, 0x30F1B3DEu, 0xDC1A8988u,
    0xC6FE256Cu, 0x2A151F3Au, 0x5112D463u, 0xBDF9EE35u, 0x64DB8DABu, 0x8830B7FDu,
    0xF3377CA4u, 0x1FDC46F2u, 0x0538EA16u, 0xE9D3D040u, 0x92D41B19u, 0x7E3F214Fu,
    0x6EAA5986u, 0x824163D0u, 0xF946A889u, 0x15AD92DFu, 0x0F493E3Bu, 0xE3A2046Du,
    0x98A5CF34u, 0x744EF562u, 0xAD6C96FCu, 0x4187ACAAu, 0x3A8067F3u, 0xD66B5DA5u,
    0xCC8FF141u, 0x2064CB17u, 0x5B63004Eu, 0xB7883A18u, 0x7A49F1DCu, 0x96A2CB8Au,
    0xEDA500D3u, 0x014E3A85u, 0x1BAA9661u, 0xF741AC37u, 0x8C46676Eu, 0x60AD5D38u,
    0xB98F3EA6u, 0x556404F0u, 0x2E63CFA9u, 0xC288F5FFu, 0xD86C591Bu, 0x3487634Du,
    0x4F80A814u, 0xA36B9242u, 0xB3FEEA8Bu, 0x5F15D0DDu, 0x24121B84u, 0xC8F921D2u,
    0xD21D8D36u, 0x3EF6B760u, 0x45F17C39u, 0xA91A466Fu, 0x703825F1u, 0x9CD31FA7u,
    0xE7D4D4FEu, 0x0B3FEEA8u, 0x11DB424Cu, 0xFD30781Au, 0x8637B343u, 0x6ADC8915u,
    0x538EA168u, 0xBF659B3Eu, 0xC4625067u, 0x28896A31u, 0x326DC6D5u, 0xDE86FC83u,
    0xA58137DAu, 0x496A0D8Cu, 0x90486E12u, 0x7CA35444u, 0x07A49F1Du, 0xEB4FA54Bu,
    0xF1AB09AFu, 0x1D4033F9u, 0x6647F8A0u, 0x8AACC2F6u, 0x9A39BA3Fu, 0x76D28069u,
    0x0DD54B30u, 0xE13E7166u, 0xFBDADD82u, 0x1731E7D4u, 0x6C362C8Du, 0x80DD16DBu,
    0x59FF7545u, 0xB5144F13u, 0xCE13844Au, 0x22F8BE1Cu, 0x381C12F8u, 0xD4F728AEu,
    0xAFF0E3F7u, 0x431BD9A1u, 0x8EDA1265u, 0x62312833u, 0x1936E36Au, 0xF5DDD93Cu,
    0xEF3975D8u, 0x03D24F8Eu, 0x78D584D7u, 0x943EBE81u, 0x4D1CDD1Fu, 0xA1F7E749u,
    0xDAF02C10u, 0x361B1646u, 0x2CFFBAA2u, 0xC01480F4u, 0xBB134BADu, 0x57F871FBu,
    0x476D0932u, 0xAB863364u, 0xD081F83Du, 0x3C6AC26Bu, 0x268E6E8Fu, 0xCA6554D9u,
    0xB1629F80u, 0x5D89A5D6u, 0x84ABC648u, 0x6840FC1Eu, 0x13473747u, 0xFFAC0D11u,
    0xE548A1F5u, 0x09A39BA3u, 0x72A450FAu, 0x9E4F6AACu,
};
inline uint32_t crcProbeTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kProbeTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// EntryTableStable: reflected CRC table for polynomial 0x6C4F3907.
static const uint32_t kEntryTableStable[256] = {
    0x00000000u, 0x17F38BF7u, 0x2FE717EEu, 0x38149C19u, 0x5FCE2FDCu, 0x483DA42Bu,
    0x70293832u, 0x67DAB3C5u, 0x67022DB7u, 0x70F1A640u, 0x48E53A59u, 0x5F16B1AEu,
    0x38CC026Bu, 0x2F3F899Cu, 0x172B1585u, 0x00D89E72u, 0x169A2961u, 0x0169A296u,
    0x397D3E8Fu, 0x2E8EB578u, 0x495406BDu, 0x5EA78D4Au, 0x66B31153u, 0x71409AA4u,
    0x719804D6u, 0x666B8F21u, 0x5E7F1338u, 0x498C98CFu, 0x2E562B0Au, 0x39A5A0FDu,
    0x01B13CE4u, 0x1642B713u, 0x2D3452C2u, 0x3AC7D935u, 0x02D3452Cu, 0x1520CEDBu,
    0x72FA7D1Eu, 0x6509F6E9u, 0x5D1D6AF0u, 0x4AEEE107u, 0x4A367F75u, 0x5DC5F482u,
    0x65D1689Bu, 0x7222E36Cu, 0x15F850A9u, 0x020BDB5Eu, 0x3A1F4747u, 0x2DECCCB0u,
    0x3BAE7BA3u, 0x2C5DF054u, 0x14496C4Du, 0x03BAE7BAu, 0x6460547Fu, 0x7393DF88u,
    0x4B874391u, 0x5C74C866u, 0x5CAC5614u, 0x4B5FDDE3u, 0x734B41FAu, 0x64B8CA0Du,
    0x036279C8u, 0x1491F23Fu, 0x2C856E26u, 0x3B76E5D1u, 0x5A68A584u, 0x4D9B2E73u,
    0x758FB26Au, 0x627C399Du, 0x05A68A58u, 0x125501AFu, 0x2A419DB6u, 0x3DB21641u,
    0x3D6A8833u, 0x2A9903C4u, 0x128D9FDDu, 0x057E142Au, 0x62A4A7EFu, 0x75572C18u,
    0x4D43B001u, 0x5AB03BF6u, 0x4CF28CE5u, 0x5B010712u, 0x63159B0Bu, 0x74E610FCu,
    0x133CA339u, 0x04CF28CEu, 0x3CDBB4D7u, 0x2B283F20u, 0x2BF0A152u, 0x3C032AA5u,
    0x0417B6BCu, 0x13E43D4Bu, 0x743E8E8Eu, 0x63CD0579u, 0x5BD99960u, 0x4C2A1297u,
    0x775CF746u, 0x60AF7CB1u, 0x58BBE0A8u, 0x4F486B5Fu, 0x2892D89Au, 0x3F61536Du,
    0x0775CF74u, 0x10864483u, 0x105EDAF1u, 0x07AD5106u, 0x3FB9CD1Fu, 0x284A46E8u,
    0x4F90F52Du, 0x58637EDAu, 0x6077E2C3u, 0x77846934u, 0x61C6DE27u, 0x763555D0u,
    0x4E21C9C9u, 0x59D2423Eu, 0x3E08F1FBu, 0x29FB7A0Cu, 0x11EFE615u, 0x061C6DE2u,
    0x06C4F390u, 0x11377867u, 0x2923E47Eu, 0x3ED06F89u, 0x590ADC4Cu, 0x4EF957BBu,
    0x76EDCBA2u, 0x611E4055u, 0x6C4F3907u, 0x7BBCB2F0u, 0x43A82EE9u, 0x545BA51Eu,
    0x338116DBu, 0x24729D2Cu, 0x1C660135u, 0x0B958AC2u, 0x0B4D14B0u, 0x1CBE9F47u,
    0x24AA035Eu, 0x335988A9u, 0x54833B6Cu, 0x4370B09Bu, 0x7B642C82u, 0x6C97A775u,
    0x7AD51066u, 0x6D269B91u, 0x55320788u, 0x42C18C7Fu, 0x251B3FBAu, 0x32E8B44Du,
    0x0AFC2854u, 0x1D0FA3A3u, 0x1DD73DD1u, 0x0A24B626u, 0x32302A3Fu, 0x25C3A1C8u,
    0x4219120Du, 0x55EA99FAu, 0x6DFE05E3u, 0x7A0D8E14u, 0x417B6BC5u, 0x5688E032u,
    0x6E9C7C2Bu, 0x796FF7DCu, 0x1EB54419u, 0x0946CFEEu, 0x315253F7u, 0x26A1D800u,
    0x26794672u, 0x318ACD85u, 0x099E519Cu, 0x1E6DDA6Bu, 0x79B769AEu, 0x6E44E259u,
    0x56507E40u, 0x41A3F5B7u, 0x57E142A4u, 0x4012C953u, 0x7806554Au, 0x6FF5DEBDu,
    0x082F6D78u, 0x1FDCE68Fu, 0x27C87A96u, 0x303BF161u, 0x30E36F13u, 0x2710E4E4u,
    0x1F0478FDu, 0x08F7F30Au, 0x6F2D40CFu, 0x78DECB38u, 0x40CA5721u, 0x5739DCD6u,
    0x36279C83u, 0x21D41774u, 0x19C08B6Du, 0x0E33009Au, 0x69E9B35Fu, 0x7E1A38A8u,
    0x460EA4B1u, 0x51FD2F46u, 0x5125B134u, 0x46D63AC3u, 0x7EC2A6DAu, 0x69312D2Du,
    0x0EEB9EE8u, 0x1918151Fu, 0x210C8906u, 0x36FF02F1u, 0x20BDB5E2u, 0x374E3E15u,
    0x0F5AA20Cu, 0x18A929FBu, 0x7F739A3Eu, 0x688011C9u, 0x50948DD0u, 0x47670627u,
    0x47BF9855u, 0x504C13A2u, 0x68588FBBu, 0x7FAB044Cu, 0x1871B789u, 0x0F823C7Eu,
    0x3796A067u, 0x20652B90u, 0x1B13CE41u, 0x0CE045B6u, 0x34F4D9AFu, 0x23075258u,
    0x44DDE19Du, 0x532E6A6Au, 0x6B3AF673u, 0x7CC97D84u, 0x7C11E3F6u, 0x6BE26801u,
    0x53F6F418u, 0x44057FEFu, 0x23DFCC2Au, 0x342C47DDu, 0x0C38DBC4u, 0x1BCB5033u,
    0x0D89E720u, 0x1A7A6CD7u, 0x226EF0CEu, 0x359D7B39u, 0x5247C8FCu, 0x45B4430Bu,
    0x7DA0DF12u, 0x6A5354E5u, 0x6A8BCA97u, 0x7D784160u, 0x456CDD79u, 0x529F568Eu,
    0x3545E54Bu, 0x22B66EBCu, 0x1AA2F2A5u, 0x0D517952u,
};
inline uint32_t crcEntryTableStable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEntryTableStable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::core
