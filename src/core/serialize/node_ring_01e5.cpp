// src/core/serialize/node_ring_01e5.cpp
// ath engine 41.30-beta -- core/serialize
#include <algorithm>
#include <new>
#include <array>
#include <cstddef>
#include <mutex>
#include <vector>
#include <atomic>
#include <functional>

namespace ath::core {

static constexpr const char* kBuild_01e5 = "41.30-beta";

class TileWriterFast {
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
class ProbeReader {
public:
    ProbeReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct IslandMsgLocal {
    uint32_t team{};
    uint64_t anim{};
    int32_t weapon{};
    float posZ{};
    float velZ{};
    uint32_t ping{};
    float velX{};
};
inline void write(TileWriterFast& w, const IslandMsgLocal& s) {
    w.writeVarint(0xC47A);
    w.writeBits(static_cast<uint64_t>(s.team), 16);
    w.writeBits(static_cast<uint64_t>(s.anim), 32);
    w.writeBits(static_cast<uint64_t>(s.weapon), 8);
    w.writeFloat(s.posZ, -1024.0f, 1024.0f, 14);
    w.writeFloat(s.velZ, -1024.0f, 1024.0f, 18);
    w.writeBits(static_cast<uint64_t>(s.ping), 32);
    w.writeFloat(s.velX, -512.0f, 512.0f, 14);
}
inline bool read(ProbeReader& r, IslandMsgLocal& s) {
    if (r.readVarint() != 0xC47Au) return false;
    s.team = static_cast<uint32_t>(r.readBits(16));
    s.anim = static_cast<uint64_t>(r.readBits(32));
    s.weapon = static_cast<int32_t>(r.readBits(8));
    s.posZ = r.readFloat(-1024.0f, 1024.0f, 14);
    s.velZ = r.readFloat(-1024.0f, 1024.0f, 18);
    s.ping = static_cast<uint32_t>(r.readBits(32));
    s.velX = r.readFloat(-512.0f, 512.0f, 14);
    return !r.bad();
}

// TokenTable: reflected CRC table for polynomial 0xD76E9563.
static const uint32_t kTokenTable[256] = {
    0x00000000u, 0x15685C85u, 0x2AD0B90Au, 0x3FB8E58Fu, 0x55A17214u, 0x40C92E91u,
    0x7F71CB1Eu, 0x6A19979Bu, 0xAB42E428u, 0xBE2AB8ADu, 0x81925D22u, 0x94FA01A7u,
    0xFEE3963Cu, 0xEB8BCAB9u, 0xD4332F36u, 0xC15B73B3u, 0xF858E297u, 0xED30BE12u,
    0xD2885B9Du, 0xC7E00718u, 0xADF99083u, 0xB891CC06u, 0x87292989u, 0x9241750Cu,
    0x531A06BFu, 0x46725A3Au, 0x79CABFB5u, 0x6CA2E330u, 0x06BB74ABu, 0x13D3282Eu,
    0x2C6BCDA1u, 0x39039124u, 0x5E6CEFE9u, 0x4B04B36Cu, 0x74BC56E3u, 0x61D40A66u,
    0x0BCD9DFDu, 0x1EA5C178u, 0x211D24F7u, 0x34757872u, 0xF52E0BC1u, 0xE0465744u,
    0xDFFEB2CBu, 0xCA96EE4Eu, 0xA08F79D5u, 0xB5E72550u, 0x8A5FC0DFu, 0x9F379C5Au,
    0xA6340D7Eu, 0xB35C51FBu, 0x8CE4B474u, 0x998CE8F1u, 0xF3957F6Au, 0xE6FD23EFu,
    0xD945C660u, 0xCC2D9AE5u, 0x0D76E956u, 0x181EB5D3u, 0x27A6505Cu, 0x32CE0CD9u,
    0x58D79B42u, 0x4DBFC7C7u, 0x72072248u, 0x676F7ECDu, 0xBCD9DFD2u, 0xA9B18357u,
    0x960966D8u, 0x83613A5Du, 0xE978ADC6u, 0xFC10F143u, 0xC3A814CCu, 0xD6C04849u,
    0x179B3BFAu, 0x02F3677Fu, 0x3D4B82F0u, 0x2823DE75u, 0x423A49EEu, 0x5752156Bu,
    0x68EAF0E4u, 0x7D82AC61u, 0x44813D45u, 0x51E961C0u, 0x6E51844Fu, 0x7B39D8CAu,
    0x11204F51u, 0x044813D4u, 0x3BF0F65Bu, 0x2E98AADEu, 0xEFC3D96Du, 0xFAAB85E8u,
    0xC5136067u, 0xD07B3CE2u, 0xBA62AB79u, 0xAF0AF7FCu, 0x90B21273u, 0x85DA4EF6u,
    0xE2B5303Bu, 0xF7DD6CBEu, 0xC8658931u, 0xDD0DD5B4u, 0xB714422Fu, 0xA27C1EAAu,
    0x9DC4FB25u, 0x88ACA7A0u, 0x49F7D413u, 0x5C9F8896u, 0x63276D19u, 0x764F319Cu,
    0x1C56A607u, 0x093EFA82u, 0x36861F0Du, 0x23EE4388u, 0x1AEDD2ACu, 0x0F858E29u,
    0x303D6BA6u, 0x25553723u, 0x4F4CA0B8u, 0x5A24FC3Du, 0x659C19B2u, 0x70F44537u,
    0xB1AF3684u, 0xA4C76A01u, 0x9B7F8F8Eu, 0x8E17D30Bu, 0xE40E4490u, 0xF1661815u,
    0xCEDEFD9Au, 0xDBB6A11Fu, 0xD76E9563u, 0xC206C9E6u, 0xFDBE2C69u, 0xE8D670ECu,
    0x82CFE777u, 0x97A7BBF2u, 0xA81F5E7Du, 0xBD7702F8u, 0x7C2C714Bu, 0x69442DCEu,
    0x56FCC841u, 0x439494C4u, 0x298D035Fu, 0x3CE55FDAu, 0x035DBA55u, 0x1635E6D0u,
    0x2F3677F4u, 0x3A5E2B71u, 0x05E6CEFEu, 0x108E927Bu, 0x7A9705E0u, 0x6FFF5965u,
    0x5047BCEAu, 0x452FE06Fu, 0x847493DCu, 0x911CCF59u, 0xAEA42AD6u, 0xBBCC7653u,
    0xD1D5E1C8u, 0xC4BDBD4Du, 0xFB0558C2u, 0xEE6D0447u, 0x89027A8Au, 0x9C6A260Fu,
    0xA3D2C380u, 0xB6BA9F05u, 0xDCA3089Eu, 0xC9CB541Bu, 0xF673B194u, 0xE31BED11u,
    0x22409EA2u, 0x3728C227u, 0x089027A8u, 0x1DF87B2Du, 0x77E1ECB6u, 0x6289B033u,
    0x5D3155BCu, 0x48590939u, 0x715A981Du, 0x6432C498u, 0x5B8A2117u, 0x4EE27D92u,
    0x24FBEA09u, 0x3193B68Cu, 0x0E2B5303u, 0x1B430F86u, 0xDA187C35u, 0xCF7020B0u,
    0xF0C8C53Fu, 0xE5A099BAu, 0x8FB90E21u, 0x9AD152A4u, 0xA569B72Bu, 0xB001EBAEu,
    0x6BB74AB1u, 0x7EDF1634u, 0x4167F3BBu, 0x540FAF3Eu, 0x3E1638A5u, 0x2B7E6420u,
    0x14C681AFu, 0x01AEDD2Au, 0xC0F5AE99u, 0xD59DF21Cu, 0xEA251793u, 0xFF4D4B16u,
    0x9554DC8Du, 0x803C8008u, 0xBF846587u, 0xAAEC3902u, 0x93EFA826u, 0x8687F4A3u,
    0xB93F112Cu, 0xAC574DA9u, 0xC64EDA32u, 0xD32686B7u, 0xEC9E6338u, 0xF9F63FBDu,
    0x38AD4C0Eu, 0x2DC5108Bu, 0x127DF504u, 0x0715A981u, 0x6D0C3E1Au, 0x7864629Fu,
    0x47DC8710u, 0x52B4DB95u, 0x35DBA558u, 0x20B3F9DDu, 0x1F0B1C52u, 0x0A6340D7u,
    0x607AD74Cu, 0x75128BC9u, 0x4AAA6E46u, 0x5FC232C3u, 0x9E994170u, 0x8BF11DF5u,
    0xB449F87Au, 0xA121A4FFu, 0xCB383364u, 0xDE506FE1u, 0xE1E88A6Eu, 0xF480D6EBu,
    0xCD8347CFu, 0xD8EB1B4Au, 0xE753FEC5u, 0xF23BA240u, 0x982235DBu, 0x8D4A695Eu,
    0xB2F28CD1u, 0xA79AD054u, 0x66C1A3E7u, 0x73A9FF62u, 0x4C111AEDu, 0x59794668u,
    0x3360D1F3u, 0x26088D76u, 0x19B068F9u, 0x0CD8347Cu,
};
inline uint32_t crcTokenTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTokenTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

class CursorWriterFast {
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
class ContactReader {
public:
    ContactReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct PixelMsgShared {
    uint8_t mask{};
    float posZ{};
    uint32_t ammo{};
    uint64_t anim{};
    uint64_t armor{};
    uint8_t state{};
};
inline void write(CursorWriterFast& w, const PixelMsgShared& s) {
    w.writeVarint(0x867E);
    w.writeBits(static_cast<uint64_t>(s.mask), 4);
    w.writeFloat(s.posZ, -1024.0f, 1024.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.ammo), 32);
    w.writeBits(static_cast<uint64_t>(s.anim), 32);
    w.writeBits(static_cast<uint64_t>(s.armor), 32);
    w.writeBits(static_cast<uint64_t>(s.state), 4);
}
inline bool read(ContactReader& r, PixelMsgShared& s) {
    if (r.readVarint() != 0x867Eu) return false;
    s.mask = static_cast<uint8_t>(r.readBits(4));
    s.posZ = r.readFloat(-1024.0f, 1024.0f, 14);
    s.ammo = static_cast<uint32_t>(r.readBits(32));
    s.anim = static_cast<uint64_t>(r.readBits(32));
    s.armor = static_cast<uint64_t>(r.readBits(32));
    s.state = static_cast<uint8_t>(r.readBits(4));
    return !r.bad();
}

// EntrySinkLite: ring of formatted log records; oldest overwritten when full.
class EntrySinkLite {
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

inline uint32_t hashTileMix(const void* data, size_t n, uint32_t seed = 0x5D4AF353u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x47CE1F41u; k = (k << 12) | (k >> 20); k *= 0x9EBC0CB3u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xD250F73Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x47CE1F41u; t = (t << 12) | (t >> 20); t *= 0x9EBC0CB3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// VoiceSink: ring of formatted log records; oldest overwritten when full.
class VoiceSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// InputSinkMt: ring of formatted log records; oldest overwritten when full.
class InputSinkMt {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashShardMixStable(const void* data, size_t n, uint32_t seed = 0xD76DA903u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2072E983u; k = (k << 17) | (k >> 15); k *= 0x41C8A73Bu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x8428C081u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2072E983u; t = (t << 17) | (t >> 15); t *= 0x41C8A73Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// NodeTable: reflected CRC table for polynomial 0x0620B05D.
static const uint32_t kNodeTable[256] = {
    0x00000000u, 0x049D0247u, 0x057B6435u, 0x01E66672u, 0x06B7A8D1u, 0x022AAA96u,
    0x03CCCCE4u, 0x0751CEA3u, 0x012E3119u, 0x05B3335Eu, 0x0455552Cu, 0x00C8576Bu,
    0x079999C8u, 0x03049B8Fu, 0x02E2FDFDu, 0x067FFFBAu, 0x025C6232u, 0x06C16075u,
    0x07270607u, 0x03BA0440u, 0x04EBCAE3u, 0x0076C8A4u, 0x0190AED6u, 0x050DAC91u,
    0x0372532Bu, 0x07EF516Cu, 0x0609371Eu, 0x02943559u, 0x05C5FBFAu, 0x0158F9BDu,
    0x00BE9FCFu, 0x04239D88u, 0x04B8C464u, 0x0025C623u, 0x01C3A051u, 0x055EA216u,
    0x020F6CB5u, 0x06926EF2u, 0x07740880u, 0x03E90AC7u, 0x0596F57Du, 0x010BF73Au,
    0x00ED9148u, 0x0470930Fu, 0x03215DACu, 0x07BC5FEBu, 0x065A3999u, 0x02C73BDEu,
    0x06E4A656u, 0x0279A411u, 0x039FC263u, 0x0702C024u, 0x00530E87u, 0x04CE0CC0u,
    0x05286AB2u, 0x01B568F5u, 0x07CA974Fu, 0x03579508u, 0x02B1F37Au, 0x062CF13Du,
    0x017D3F9Eu, 0x05E03DD9u, 0x04065BABu, 0x009B59ECu, 0x0530E873u, 0x01ADEA34u,
    0x004B8C46u, 0x04D68E01u, 0x038740A2u, 0x071A42E5u, 0x06FC2497u, 0x026126D0u,
    0x041ED96Au, 0x0083DB2Du, 0x0165BD5Fu, 0x05F8BF18u, 0x02A971BBu, 0x063473FCu,
    0x07D2158Eu, 0x034F17C9u, 0x076C8A41u, 0x03F18806u, 0x0217EE74u, 0x068AEC33u,
    0x01DB2290u, 0x054620D7u, 0x04A046A5u, 0x003D44E2u, 0x0642BB58u, 0x02DFB91Fu,
    0x0339DF6Du, 0x07A4DD2Au, 0x00F51389u, 0x046811CEu, 0x058E77BCu, 0x011375FBu,
    0x01882C17u, 0x05152E50u, 0x04F34822u, 0x006E4A65u, 0x073F84C6u, 0x03A28681u,
    0x0244E0F3u, 0x06D9E2B4u, 0x00A61D0Eu, 0x043B1F49u, 0x05DD793Bu, 0x01407B7Cu,
    0x0611B5DFu, 0x028CB798u, 0x036AD1EAu, 0x07F7D3ADu, 0x03D44E25u, 0x07494C62u,
    0x06AF2A10u, 0x02322857u, 0x0563E6F4u, 0x01FEE4B3u, 0x001882C1u, 0x04858086u,
    0x02FA7F3Cu, 0x06677D7Bu, 0x07811B09u, 0x031C194Eu, 0x044DD7EDu, 0x00D0D5AAu,
    0x0136B3D8u, 0x05ABB19Fu, 0x0620B05Du, 0x02BDB21Au, 0x035BD468u, 0x07C6D62Fu,
    0x0097188Cu, 0x040A1ACBu, 0x05EC7CB9u, 0x01717EFEu, 0x070E8144u, 0x03938303u,
    0x0275E571u, 0x06E8E736u, 0x01B92995u, 0x05242BD2u, 0x04C24DA0u, 0x005F4FE7u,
    0x047CD26Fu, 0x00E1D028u, 0x0107B65Au, 0x059AB41Du, 0x02CB7ABEu, 0x065678F9u,
    0x07B01E8Bu, 0x032D1CCCu, 0x0552E376u, 0x01CFE131u, 0x00298743u, 0x04B48504u,
    0x03E54BA7u, 0x077849E0u, 0x069E2F92u, 0x02032DD5u, 0x02987439u, 0x0605767Eu,
    0x07E3100Cu, 0x037E124Bu, 0x042FDCE8u, 0x00B2DEAFu, 0x0154B8DDu, 0x05C9BA9Au,
    0x03B64520u, 0x072B4767u, 0x06CD2115u, 0x02502352u, 0x0501EDF1u, 0x019CEFB6u,
    0x007A89C4u, 0x04E78B83u, 0x00C4160Bu, 0x0459144Cu, 0x05BF723Eu, 0x01227079u,
    0x0673BEDAu, 0x02EEBC9Du, 0x0308DAEFu, 0x0795D8A8u, 0x01EA2712u, 0x05772555u,
    0x04914327u, 0x000C4160u, 0x075D8FC3u, 0x03C08D84u, 0x0226EBF6u, 0x06BBE9B1u,
    0x0310582Eu, 0x078D5A69u, 0x066B3C1Bu, 0x02F63E5Cu, 0x05A7F0FFu, 0x013AF2B8u,
    0x00DC94CAu, 0x0441968Du, 0x023E6937u, 0x06A36B70u, 0x07450D02u, 0x03D80F45u,
    0x0489C1E6u, 0x0014C3A1u, 0x01F2A5D3u, 0x056FA794u, 0x014C3A1Cu, 0x05D1385Bu,
    0x04375E29u, 0x00AA5C6Eu, 0x07FB92CDu, 0x0366908Au, 0x0280F6F8u, 0x061DF4BFu,
    0x00620B05u, 0x04FF0942u, 0x05196F30u, 0x01846D77u, 0x06D5A3D4u, 0x0248A193u,
    0x03AEC7E1u, 0x0733C5A6u, 0x07A89C4Au, 0x03359E0Du, 0x02D3F87Fu, 0x064EFA38u,
    0x011F349Bu, 0x058236DCu, 0x046450AEu, 0x00F952E9u, 0x0686AD53u, 0x021BAF14u,
    0x03FDC966u, 0x0760CB21u, 0x00310582u, 0x04AC07C5u, 0x054A61B7u, 0x01D763F0u,
    0x05F4FE78u, 0x0169FC3Fu, 0x008F9A4Du, 0x0412980Au, 0x034356A9u, 0x07DE54EEu,
    0x0638329Cu, 0x02A530DBu, 0x04DACF61u, 0x0047CD26u, 0x01A1AB54u, 0x053CA913u,
    0x026D67B0u, 0x06F065F7u, 0x07160385u, 0x038B01C2u,
};
inline uint32_t crcNodeTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kNodeTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashFenceMix(const void* data, size_t n, uint32_t seed = 0xDF198971u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF58FC21Du; k = (k << 17) | (k >> 15); k *= 0x4D0B3613u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xB96FA149u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF58FC21Du; t = (t << 17) | (t >> 15); t *= 0x4D0B3613u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BatchTableLinear: reflected CRC table for polynomial 0x0DB2F163.
static const uint32_t kBatchTableLinear[256] = {
    0x00000000u, 0x0140DF1Du, 0x0281BE3Au, 0x03C16127u, 0x05037C74u, 0x0443A369u,
    0x0782C24Eu, 0x06C21D53u, 0x0A06F8E8u, 0x0B4627F5u, 0x088746D2u, 0x09C799CFu,
    0x0F05849Cu, 0x0E455B81u, 0x0D843AA6u, 0x0CC4E5BBu, 0x0F681317u, 0x0E28CC0Au,
    0x0DE9AD2Du, 0x0CA97230u, 0x0A6B6F63u, 0x0B2BB07Eu, 0x08EAD159u, 0x09AA0E44u,
    0x056EEBFFu, 0x042E34E2u, 0x07EF55C5u, 0x06AF8AD8u, 0x006D978Bu, 0x012D4896u,
    0x02EC29B1u, 0x03ACF6ACu, 0x05B5C4E9u, 0x04F51BF4u, 0x07347AD3u, 0x0674A5CEu,
    0x00B6B89Du, 0x01F66780u, 0x023706A7u, 0x0377D9BAu, 0x0FB33C01u, 0x0EF3E31Cu,
    0x0D32823Bu, 0x0C725D26u, 0x0AB04075u, 0x0BF09F68u, 0x0831FE4Fu, 0x09712152u,
    0x0ADDD7FEu, 0x0B9D08E3u, 0x085C69C4u, 0x091CB6D9u, 0x0FDEAB8Au, 0x0E9E7497u,
    0x0D5F15B0u, 0x0C1FCAADu, 0x00DB2F16u, 0x019BF00Bu, 0x025A912Cu, 0x031A4E31u,
    0x05D85362u, 0x04988C7Fu, 0x0759ED58u, 0x06193245u, 0x0B6B89D2u, 0x0A2B56CFu,
    0x09EA37E8u, 0x08AAE8F5u, 0x0E68F5A6u, 0x0F282ABBu, 0x0CE94B9Cu, 0x0DA99481u,
    0x016D713Au, 0x002DAE27u, 0x03ECCF00u, 0x02AC101Du, 0x046E0D4Eu, 0x052ED253u,
    0x06EFB374u, 0x07AF6C69u, 0x04039AC5u, 0x054345D8u, 0x068224FFu, 0x07C2FBE2u,
    0x0100E6B1u, 0x004039ACu, 0x0381588Bu, 0x02C18796u, 0x0E05622Du, 0x0F45BD30u,
    0x0C84DC17u, 0x0DC4030Au, 0x0B061E59u, 0x0A46C144u, 0x0987A063u, 0x08C77F7Eu,
    0x0EDE4D3Bu, 0x0F9E9226u, 0x0C5FF301u, 0x0D1F2C1Cu, 0x0BDD314Fu, 0x0A9DEE52u,
    0x095C8F75u, 0x081C5068u, 0x04D8B5D3u, 0x05986ACEu, 0x06590BE9u, 0x0719D4F4u,
    0x01DBC9A7u, 0x009B16BAu, 0x035A779Du, 0x021AA880u, 0x01B65E2Cu, 0x00F68131u,
    0x0337E016u, 0x02773F0Bu, 0x04B52258u, 0x05F5FD45u, 0x06349C62u, 0x0774437Fu,
    0x0BB0A6C4u, 0x0AF079D9u, 0x093118FEu, 0x0871C7E3u, 0x0EB3DAB0u, 0x0FF305ADu,
    0x0C32648Au, 0x0D72BB97u, 0x0DB2F163u, 0x0CF22E7Eu, 0x0F334F59u, 0x0E739044u,
    0x08B18D17u, 0x09F1520Au, 0x0A30332Du, 0x0B70EC30u, 0x07B4098Bu, 0x06F4D696u,
    0x0535B7B1u, 0x047568ACu, 0x02B775FFu, 0x03F7AAE2u, 0x0036CBC5u, 0x017614D8u,
    0x02DAE274u, 0x039A3D69u, 0x005B5C4Eu, 0x011B8353u, 0x07D99E00u, 0x0699411Du,
    0x0558203Au, 0x0418FF27u, 0x08DC1A9Cu, 0x099CC581u, 0x0A5DA4A6u, 0x0B1D7BBBu,
    0x0DDF66E8u, 0x0C9FB9F5u, 0x0F5ED8D2u, 0x0E1E07CFu, 0x0807358Au, 0x0947EA97u,
    0x0A868BB0u, 0x0BC654ADu, 0x0D0449FEu, 0x0C4496E3u, 0x0F85F7C4u, 0x0EC528D9u,
    0x0201CD62u, 0x0341127Fu, 0x00807358u, 0x01C0AC45u, 0x0702B116u, 0x06426E0Bu,
    0x05830F2Cu, 0x04C3D031u, 0x076F269Du, 0x062FF980u, 0x05EE98A7u, 0x04AE47BAu,
    0x026C5AE9u, 0x032C85F4u, 0x00EDE4D3u, 0x01AD3BCEu, 0x0D69DE75u, 0x0C290168u,
    0x0FE8604Fu, 0x0EA8BF52u, 0x086AA201u, 0x092A7D1Cu, 0x0AEB1C3Bu, 0x0BABC326u,
    0x06D978B1u, 0x0799A7ACu, 0x0458C68Bu, 0x05181996u, 0x03DA04C5u, 0x029ADBD8u,
    0x015BBAFFu, 0x001B65E2u, 0x0CDF8059u, 0x0D9F5F44u, 0x0E5E3E63u, 0x0F1EE17Eu,
    0x09DCFC2Du, 0x089C2330u, 0x0B5D4217u, 0x0A1D9D0Au, 0x09B16BA6u, 0x08F1B4BBu,
    0x0B30D59Cu, 0x0A700A81u, 0x0CB217D2u, 0x0DF2C8CFu, 0x0E33A9E8u, 0x0F7376F5u,
    0x03B7934Eu, 0x02F74C53u, 0x01362D74u, 0x0076F269u, 0x06B4EF3Au, 0x07F43027u,
    0x04355100u, 0x05758E1Du, 0x036CBC58u, 0x022C6345u, 0x01ED0262u, 0x00ADDD7Fu,
    0x066FC02Cu, 0x072F1F31u, 0x04EE7E16u, 0x05AEA10Bu, 0x096A44B0u, 0x082A9BADu,
    0x0BEBFA8Au, 0x0AAB2597u, 0x0C6938C4u, 0x0D29E7D9u, 0x0EE886FEu, 0x0FA859E3u,
    0x0C04AF4Fu, 0x0D447052u, 0x0E851175u, 0x0FC5CE68u, 0x0907D33Bu, 0x08470C26u,
    0x0B866D01u, 0x0AC6B21Cu, 0x060257A7u, 0x074288BAu, 0x0483E99Du, 0x05C33680u,
    0x03012BD3u, 0x0241F4CEu, 0x018095E9u, 0x00C04AF4u,
};
inline uint32_t crcBatchTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBatchTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

class TokenWriterLite {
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
class ChunkReader {
public:
    ChunkReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct IslandRecord {
    uint16_t anim{};
    uint64_t lod{};
    int32_t team{};
    uint16_t ammo{};
    uint8_t tick{};
    float velZ{};
};
inline void write(TokenWriterLite& w, const IslandRecord& s) {
    w.writeVarint(0xF954);
    w.writeBits(static_cast<uint64_t>(s.anim), 16);
    w.writeBits(static_cast<uint64_t>(s.lod), 32);
    w.writeBits(static_cast<uint64_t>(s.team), 8);
    w.writeBits(static_cast<uint64_t>(s.ammo), 8);
    w.writeBits(static_cast<uint64_t>(s.tick), 8);
    w.writeFloat(s.velZ, -1024.0f, 1024.0f, 18);
}
inline bool read(ChunkReader& r, IslandRecord& s) {
    if (r.readVarint() != 0xF954u) return false;
    s.anim = static_cast<uint16_t>(r.readBits(16));
    s.lod = static_cast<uint64_t>(r.readBits(32));
    s.team = static_cast<int32_t>(r.readBits(8));
    s.ammo = static_cast<uint16_t>(r.readBits(8));
    s.tick = static_cast<uint8_t>(r.readBits(8));
    s.velZ = r.readFloat(-1024.0f, 1024.0f, 18);
    return !r.bad();
}

// TokenSink: ring of formatted log records; oldest overwritten when full.
class TokenSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashSlotMix(const void* data, size_t n, uint32_t seed = 0x1B85F016u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x269EAA7Du; k = (k << 11) | (k >> 21); k *= 0x4C32B3EFu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xD704EDE5u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x269EAA7Du; t = (t << 11) | (t >> 21); t *= 0x4C32B3EFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SpanTableMt: reflected CRC table for polynomial 0xD5E7D945.
static const uint32_t kSpanTableMt[256] = {
    0x00000000u, 0x1EEF9535u, 0x3DDF2A6Au, 0x2330BF5Fu, 0x7BBE54D4u, 0x6551C1E1u,
    0x46617EBEu, 0x588EEB8Bu, 0xF77CA9A8u, 0xE9933C9Du, 0xCAA383C2u, 0xD44C16F7u,
    0x8CC2FD7Cu, 0x922D6849u, 0xB11DD716u, 0xAFF24223u, 0x4536E1DBu, 0x5BD974EEu,
    0x78E9CBB1u, 0x66065E84u, 0x3E88B50Fu, 0x2067203Au, 0x03579F65u, 0x1DB80A50u,
    0xB24A4873u, 0xACA5DD46u, 0x8F956219u, 0x917AF72Cu, 0xC9F41CA7u, 0xD71B8992u,
    0xF42B36CDu, 0xEAC4A3F8u, 0x8A6DC3B6u, 0x94825683u, 0xB7B2E9DCu, 0xA95D7CE9u,
    0xF1D39762u, 0xEF3C0257u, 0xCC0CBD08u, 0xD2E3283Du, 0x7D116A1Eu, 0x63FEFF2Bu,
    0x40CE4074u, 0x5E21D541u, 0x06AF3ECAu, 0x1840ABFFu, 0x3B7014A0u, 0x259F8195u,
    0xCF5B226Du, 0xD1B4B758u, 0xF2840807u, 0xEC6B9D32u, 0xB4E576B9u, 0xAA0AE38Cu,
    0x893A5CD3u, 0x97D5C9E6u, 0x38278BC5u, 0x26C81EF0u, 0x05F8A1AFu, 0x1B17349Au,
    0x4399DF11u, 0x5D764A24u, 0x7E46F57Bu, 0x60A9604Eu, 0xBF1435E7u, 0xA1FBA0D2u,
    0x82CB1F8Du, 0x9C248AB8u, 0xC4AA6133u, 0xDA45F406u, 0xF9754B59u, 0xE79ADE6Cu,
    0x48689C4Fu, 0x5687097Au, 0x75B7B625u, 0x6B582310u, 0x33D6C89Bu, 0x2D395DAEu,
    0x0E09E2F1u, 0x10E677C4u, 0xFA22D43Cu, 0xE4CD4109u, 0xC7FDFE56u, 0xD9126B63u,
    0x819C80E8u, 0x9F7315DDu, 0xBC43AA82u, 0xA2AC3FB7u, 0x0D5E7D94u, 0x13B1E8A1u,
    0x308157FEu, 0x2E6EC2CBu, 0x76E02940u, 0x680FBC75u, 0x4B3F032Au, 0x55D0961Fu,
    0x3579F651u, 0x2B966364u, 0x08A6DC3Bu, 0x1649490Eu, 0x4EC7A285u, 0x502837B0u,
    0x731888EFu, 0x6DF71DDAu, 0xC2055FF9u, 0xDCEACACCu, 0xFFDA7593u, 0xE135E0A6u,
    0xB9BB0B2Du, 0xA7549E18u, 0x84642147u, 0x9A8BB472u, 0x704F178Au, 0x6EA082BFu,
    0x4D903DE0u, 0x537FA8D5u, 0x0BF1435Eu, 0x151ED66Bu, 0x362E6934u, 0x28C1FC01u,
    0x8733BE22u, 0x99DC2B17u, 0xBAEC9448u, 0xA403017Du, 0xFC8DEAF6u, 0xE2627FC3u,
    0xC152C09Cu, 0xDFBD55A9u, 0xD5E7D945u, 0xCB084C70u, 0xE838F32Fu, 0xF6D7661Au,
    0xAE598D91u, 0xB0B618A4u, 0x9386A7FBu, 0x8D6932CEu, 0x229B70EDu, 0x3C74E5D8u,
    0x1F445A87u, 0x01ABCFB2u, 0x59252439u, 0x47CAB10Cu, 0x64FA0E53u, 0x7A159B66u,
    0x90D1389Eu, 0x8E3EADABu, 0xAD0E12F4u, 0xB3E187C1u, 0xEB6F6C4Au, 0xF580F97Fu,
    0xD6B04620u, 0xC85FD315u, 0x67AD9136u, 0x79420403u, 0x5A72BB5Cu, 0x449D2E69u,
    0x1C13C5E2u, 0x02FC50D7u, 0x21CCEF88u, 0x3F237ABDu, 0x5F8A1AF3u, 0x41658FC6u,
    0x62553099u, 0x7CBAA5ACu, 0x24344E27u, 0x3ADBDB12u, 0x19EB644Du, 0x0704F178u,
    0xA8F6B35Bu, 0xB619266Eu, 0x95299931u, 0x8BC60C04u, 0xD348E78Fu, 0xCDA772BAu,
    0xEE97CDE5u, 0xF07858D0u, 0x1ABCFB28u, 0x04536E1Du, 0x2763D142u, 0x398C4477u,
    0x6102AFFCu, 0x7FED3AC9u, 0x5CDD8596u, 0x423210A3u, 0xEDC05280u, 0xF32FC7B5u,
    0xD01F78EAu, 0xCEF0EDDFu, 0x967E0654u, 0x88919361u, 0xABA12C3Eu, 0xB54EB90Bu,
    0x6AF3ECA2u, 0x741C7997u, 0x572CC6C8u, 0x49C353FDu, 0x114DB876u, 0x0FA22D43u,
    0x2C92921Cu, 0x327D0729u, 0x9D8F450Au, 0x8360D03Fu, 0xA0506F60u, 0xBEBFFA55u,
    0xE63111DEu, 0xF8DE84EBu, 0xDBEE3BB4u, 0xC501AE81u, 0x2FC50D79u, 0x312A984Cu,
    0x121A2713u, 0x0CF5B226u, 0x547B59ADu, 0x4A94CC98u, 0x69A473C7u, 0x774BE6F2u,
    0xD8B9A4D1u, 0xC65631E4u, 0xE5668EBBu, 0xFB891B8Eu, 0xA307F005u, 0xBDE86530u,
    0x9ED8DA6Fu, 0x80374F5Au, 0xE09E2F14u, 0xFE71BA21u, 0xDD41057Eu, 0xC3AE904Bu,
    0x9B207BC0u, 0x85CFEEF5u, 0xA6FF51AAu, 0xB810C49Fu, 0x17E286BCu, 0x090D1389u,
    0x2A3DACD6u, 0x34D239E3u, 0x6C5CD268u, 0x72B3475Du, 0x5183F802u, 0x4F6C6D37u,
    0xA5A8CECFu, 0xBB475BFAu, 0x9877E4A5u, 0x86987190u, 0xDE169A1Bu, 0xC0F90F2Eu,
    0xE3C9B071u, 0xFD262544u, 0x52D46767u, 0x4C3BF252u, 0x6F0B4D0Du, 0x71E4D838u,
    0x296A33B3u, 0x3785A686u, 0x14B519D9u, 0x0A5A8CECu,
};
inline uint32_t crcSpanTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::core
