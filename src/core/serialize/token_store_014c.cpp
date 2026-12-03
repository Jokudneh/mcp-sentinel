// src/core/serialize/token_store_014c.cpp
// ath engine 41.30-beta -- core/serialize
#include <cstddef>
#include <cstdint>
#include <thread>
#include <condition_variable>
#include <algorithm>
#include <cstdlib>
#include "ath/core/slot_planner_0078.h"

namespace ath::core {

static constexpr const char* kBuild_014c = "41.30-beta";

// ProbeTable: reflected CRC table for polynomial 0x0F2AED47.
static const uint32_t kProbeTable[256] = {
    0x00000000u, 0x0D27F5D1u, 0x041A312Du, 0x093DC4FCu, 0x0834625Au, 0x0513978Bu,
    0x0C2E5377u, 0x0109A6A6u, 0x0E3D1E3Bu, 0x031AEBEAu, 0x0A272F16u, 0x0700DAC7u,
    0x06097C61u, 0x0B2E89B0u, 0x02134D4Cu, 0x0F34B89Du, 0x022FE6F9u, 0x0F081328u,
    0x0635D7D4u, 0x0B122205u, 0x0A1B84A3u, 0x073C7172u, 0x0E01B58Eu, 0x0326405Fu,
    0x0C12F8C2u, 0x01350D13u, 0x0808C9EFu, 0x052F3C3Eu, 0x04269A98u, 0x09016F49u,
    0x003CABB5u, 0x0D1B5E64u, 0x045FCDF2u, 0x09783823u, 0x0045FCDFu, 0x0D62090Eu,
    0x0C6BAFA8u, 0x014C5A79u, 0x08719E85u, 0x05566B54u, 0x0A62D3C9u, 0x07452618u,
    0x0E78E2E4u, 0x035F1735u, 0x0256B193u, 0x0F714442u, 0x064C80BEu, 0x0B6B756Fu,
    0x06702B0Bu, 0x0B57DEDAu, 0x026A1A26u, 0x0F4DEFF7u, 0x0E444951u, 0x0363BC80u,
    0x0A5E787Cu, 0x07798DADu, 0x084D3530u, 0x056AC0E1u, 0x0C57041Du, 0x0170F1CCu,
    0x0079576Au, 0x0D5EA2BBu, 0x04636647u, 0x09449396u, 0x08BF9BE4u, 0x05986E35u,
    0x0CA5AAC9u, 0x01825F18u, 0x008BF9BEu, 0x0DAC0C6Fu, 0x0491C893u, 0x09B63D42u,
    0x068285DFu, 0x0BA5700Eu, 0x0298B4F2u, 0x0FBF4123u, 0x0EB6E785u, 0x03911254u,
    0x0AACD6A8u, 0x078B2379u, 0x0A907D1Du, 0x07B788CCu, 0x0E8A4C30u, 0x03ADB9E1u,
    0x02A41F47u, 0x0F83EA96u, 0x06BE2E6Au, 0x0B99DBBBu, 0x04AD6326u, 0x098A96F7u,
    0x00B7520Bu, 0x0D90A7DAu, 0x0C99017Cu, 0x01BEF4ADu, 0x08833051u, 0x05A4C580u,
    0x0CE05616u, 0x01C7A3C7u, 0x08FA673Bu, 0x05DD92EAu, 0x04D4344Cu, 0x09F3C19Du,
    0x00CE0561u, 0x0DE9F0B0u, 0x02DD482Du, 0x0FFABDFCu, 0x06C77900u, 0x0BE08CD1u,
    0x0AE92A77u, 0x07CEDFA6u, 0x0EF31B5Au, 0x03D4EE8Bu, 0x0ECFB0EFu, 0x03E8453Eu,
    0x0AD581C2u, 0x07F27413u, 0x06FBD2B5u, 0x0BDC2764u, 0x02E1E398u, 0x0FC61649u,
    0x00F2AED4u, 0x0DD55B05u, 0x04E89FF9u, 0x09CF6A28u, 0x08C6CC8Eu, 0x05E1395Fu,
    0x0CDCFDA3u, 0x01FB0872u, 0x0F2AED47u, 0x020D1896u, 0x0B30DC6Au, 0x061729BBu,
    0x071E8F1Du, 0x0A397ACCu, 0x0304BE30u, 0x0E234BE1u, 0x0117F37Cu, 0x0C3006ADu,
    0x050DC251u, 0x082A3780u, 0x09239126u, 0x040464F7u, 0x0D39A00Bu, 0x001E55DAu,
    0x0D050BBEu, 0x0022FE6Fu, 0x091F3A93u, 0x0438CF42u, 0x053169E4u, 0x08169C35u,
    0x012B58C9u, 0x0C0CAD18u, 0x03381585u, 0x0E1FE054u, 0x072224A8u, 0x0A05D179u,
    0x0B0C77DFu, 0x062B820Eu, 0x0F1646F2u, 0x0231B323u, 0x0B7520B5u, 0x0652D564u,
    0x0F6F1198u, 0x0248E449u, 0x034142EFu, 0x0E66B73Eu, 0x075B73C2u, 0x0A7C8613u,
    0x05483E8Eu, 0x086FCB5Fu, 0x01520FA3u, 0x0C75FA72u, 0x0D7C5CD4u, 0x005BA905u,
    0x09666DF9u, 0x04419828u, 0x095AC64Cu, 0x047D339Du, 0x0D40F761u, 0x006702B0u,
    0x016EA416u, 0x0C4951C7u, 0x0574953Bu, 0x085360EAu, 0x0767D877u, 0x0A402DA6u,
    0x037DE95Au, 0x0E5A1C8Bu, 0x0F53BA2Du, 0x02744FFCu, 0x0B498B00u, 0x066E7ED1u,
    0x079576A3u, 0x0AB28372u, 0x038F478Eu, 0x0EA8B25Fu, 0x0FA114F9u, 0x0286E128u,
    0x0BBB25D4u, 0x069CD005u, 0x09A86898u, 0x048F9D49u, 0x0DB259B5u, 0x0095AC64u,
    0x019C0AC2u, 0x0CBBFF13u, 0x05863BEFu, 0x08A1CE3Eu, 0x05BA905Au, 0x089D658Bu,
    0x01A0A177u, 0x0C8754A6u, 0x0D8EF200u, 0x00A907D1u, 0x0994C32Du, 0x04B336FCu,
    0x0B878E61u, 0x06A07BB0u, 0x0F9DBF4Cu, 0x02BA4A9Du, 0x03B3EC3Bu, 0x0E9419EAu,
    0x07A9DD16u, 0x0A8E28C7u, 0x03CABB51u, 0x0EED4E80u, 0x07D08A7Cu, 0x0AF77FADu,
    0x0BFED90Bu, 0x06D92CDAu, 0x0FE4E826u, 0x02C31DF7u, 0x0DF7A56Au, 0x00D050BBu,
    0x09ED9447u, 0x04CA6196u, 0x05C3C730u, 0x08E432E1u, 0x01D9F61Du, 0x0CFE03CCu,
    0x01E55DA8u, 0x0CC2A879u, 0x05FF6C85u, 0x08D89954u, 0x09D13FF2u, 0x04F6CA23u,
    0x0DCB0EDFu, 0x00ECFB0Eu, 0x0FD84393u, 0x02FFB642u, 0x0BC272BEu, 0x06E5876Fu,
    0x07EC21C9u, 0x0ACBD418u, 0x03F610E4u, 0x0ED1E535u,
};
inline uint32_t crcProbeTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kProbeTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashContactMixEx(const void* data, size_t n, uint32_t seed = 0x126EF6E6u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xFC33A213u; k = (k << 11) | (k >> 21); k *= 0x846AEA81u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x7E9E10EDu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xFC33A213u; t = (t << 11) | (t >> 21); t *= 0x846AEA81u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashNodeMix(const void* data, size_t n, uint32_t seed = 0x83C659E7u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9BF8340Bu; k = (k << 17) | (k >> 15); k *= 0x457EB5C1u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x9A5054BCu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9BF8340Bu; t = (t << 17) | (t >> 15); t *= 0x457EB5C1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashProbeMixLite(const void* data, size_t n, uint32_t seed = 0x4E440BA9u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x33304769u; k = (k << 17) | (k >> 15); k *= 0xE8CB5351u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xCEE35996u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x33304769u; t = (t << 17) | (t >> 15); t *= 0xE8CB5351u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// NodeSinkMt: ring of formatted log records; oldest overwritten when full.
class NodeSinkMt {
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

class BucketWriterFast {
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
class ReplicaReaderSparse {
public:
    ReplicaReaderSparse(const uint8_t* d, size_t n) : d_(d), n_(n) {}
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
struct PixelRecordShared {
    float velZ{};
    int32_t state{};
    uint64_t tick{};
    uint16_t anim{};
    float pitch{};
    uint8_t score{};
};
inline void write(BucketWriterFast& w, const PixelRecordShared& s) {
    w.writeVarint(0xB243);
    w.writeFloat(s.velZ, -1024.0f, 1024.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.state), 8);
    w.writeBits(static_cast<uint64_t>(s.tick), 32);
    w.writeBits(static_cast<uint64_t>(s.anim), 8);
    w.writeFloat(s.pitch, -360.0f, 360.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.score), 8);
}
inline bool read(ReplicaReaderSparse& r, PixelRecordShared& s) {
    if (r.readVarint() != 0xB243u) return false;
    s.velZ = r.readFloat(-1024.0f, 1024.0f, 16);
    s.state = static_cast<int32_t>(r.readBits(8));
    s.tick = static_cast<uint64_t>(r.readBits(32));
    s.anim = static_cast<uint16_t>(r.readBits(8));
    s.pitch = r.readFloat(-360.0f, 360.0f, 14);
    s.score = static_cast<uint8_t>(r.readBits(8));
    return !r.bad();
}

} // namespace ath::core
