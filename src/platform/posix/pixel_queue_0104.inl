// src/platform/posix/pixel_queue_0104.inl
// ath engine 41.30-beta -- platform/posix
#include <new>
#include <mutex>
#include <cstring>
#include <utility>
#include <array>
#include <cmath>

namespace ath::platform {

static constexpr const char* kBuild_0104 = "41.30-beta";

// FenceSinkOrdered: ring of formatted log records; oldest overwritten when full.
class FenceSinkOrdered {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// FenceMappingLite: read-only file mapping; falls back to a heap copy when the OS refuses.
class FenceMappingLite {
public:
    bool open(const char* path) {
        std::FILE* f = std::fopen(path, "rb");
        if (!f) return false;
        std::fseek(f, 0, SEEK_END);
        size_ = static_cast<size_t>(std::ftell(f));
        std::fseek(f, 0, SEEK_SET);
        data_ = static_cast<uint8_t*>(std::malloc(size_ ? size_ : 1));
        const size_t got = std::fread(data_, 1, size_, f);
        std::fclose(f);
        if (got != size_) { close(); return false; }
        return true;
    }
    void close() { std::free(data_); data_ = nullptr; size_ = 0; }
    const uint8_t* data() const { return data_; }
    size_t size() const { return size_; }
    uint32_t pageSize() const { return 16384; }
    ~FenceMappingLite() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// RegionSinkMt: ring of formatted log records; oldest overwritten when full.
class RegionSinkMt {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashHandleMixMt(const void* data, size_t n, uint32_t seed = 0x32CA83CBu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2B58737Bu; k = (k << 13) | (k >> 19); k *= 0xC4611177u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xBAA39F7Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2B58737Bu; t = (t << 13) | (t >> 19); t *= 0xC4611177u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LaneTableOrdered: reflected CRC table for polynomial 0xAFF80E25.
static const uint32_t kLaneTableOrdered[256] = {
    0x00000000u, 0xEB64D8A6u, 0x8939AD07u, 0x625D75A1u, 0x4D834645u, 0xA6E79EE3u,
    0xC4BAEB42u, 0x2FDE33E4u, 0x9B068C8Au, 0x7062542Cu, 0x123F218Du, 0xF95BF92Bu,
    0xD685CACFu, 0x3DE11269u, 0x5FBC67C8u, 0xB4D8BF6Eu, 0x69FD055Fu, 0x8299DDF9u,
    0xE0C4A858u, 0x0BA070FEu, 0x247E431Au, 0xCF1A9BBCu, 0xAD47EE1Du, 0x462336BBu,
    0xF2FB89D5u, 0x199F5173u, 0x7BC224D2u, 0x90A6FC74u, 0xBF78CF90u, 0x541C1736u,
    0x36416297u, 0xDD25BA31u, 0xD3FA0ABEu, 0x389ED218u, 0x5AC3A7B9u, 0xB1A77F1Fu,
    0x9E794CFBu, 0x751D945Du, 0x1740E1FCu, 0xFC24395Au, 0x48FC8634u, 0xA3985E92u,
    0xC1C52B33u, 0x2AA1F395u, 0x057FC071u, 0xEE1B18D7u, 0x8C466D76u, 0x6722B5D0u,
    0xBA070FE1u, 0x5163D747u, 0x333EA2E6u, 0xD85A7A40u, 0xF78449A4u, 0x1CE09102u,
    0x7EBDE4A3u, 0x95D93C05u, 0x2101836Bu, 0xCA655BCDu, 0xA8382E6Cu, 0x435CF6CAu,
    0x6C82C52Eu, 0x87E61D88u, 0xE5BB6829u, 0x0EDFB08Fu, 0xF8040937u, 0x1360D191u,
    0x713DA430u, 0x9A597C96u, 0xB5874F72u, 0x5EE397D4u, 0x3CBEE275u, 0xD7DA3AD3u,
    0x630285BDu, 0x88665D1Bu, 0xEA3B28BAu, 0x015FF01Cu, 0x2E81C3F8u, 0xC5E51B5Eu,
    0xA7B86EFFu, 0x4CDCB659u, 0x91F90C68u, 0x7A9DD4CEu, 0x18C0A16Fu, 0xF3A479C9u,
    0xDC7A4A2Du, 0x371E928Bu, 0x5543E72Au, 0xBE273F8Cu, 0x0AFF80E2u, 0xE19B5844u,
    0x83C62DE5u, 0x68A2F543u, 0x477CC6A7u, 0xAC181E01u, 0xCE456BA0u, 0x2521B306u,
    0x2BFE0389u, 0xC09ADB2Fu, 0xA2C7AE8Eu, 0x49A37628u, 0x667D45CCu, 0x8D199D6Au,
    0xEF44E8CBu, 0x0420306Du, 0xB0F88F03u, 0x5B9C57A5u, 0x39C12204u, 0xD2A5FAA2u,
    0xFD7BC946u, 0x161F11E0u, 0x74426441u, 0x9F26BCE7u, 0x420306D6u, 0xA967DE70u,
    0xCB3AABD1u, 0x205E7377u, 0x0F804093u, 0xE4E49835u, 0x86B9ED94u, 0x6DDD3532u,
    0xD9058A5Cu, 0x326152FAu, 0x503C275Bu, 0xBB58FFFDu, 0x9486CC19u, 0x7FE214BFu,
    0x1DBF611Eu, 0xF6DBB9B8u, 0xAFF80E25u, 0x449CD683u, 0x26C1A322u, 0xCDA57B84u,
    0xE27B4860u, 0x091F90C6u, 0x6B42E567u, 0x80263DC1u, 0x34FE82AFu, 0xDF9A5A09u,
    0xBDC72FA8u, 0x56A3F70Eu, 0x797DC4EAu, 0x92191C4Cu, 0xF04469EDu, 0x1B20B14Bu,
    0xC6050B7Au, 0x2D61D3DCu, 0x4F3CA67Du, 0xA4587EDBu, 0x8B864D3Fu, 0x60E29599u,
    0x02BFE038u, 0xE9DB389Eu, 0x5D0387F0u, 0xB6675F56u, 0xD43A2AF7u, 0x3F5EF251u,
    0x1080C1B5u, 0xFBE41913u, 0x99B96CB2u, 0x72DDB414u, 0x7C02049Bu, 0x9766DC3Du,
    0xF53BA99Cu, 0x1E5F713Au, 0x318142DEu, 0xDAE59A78u, 0xB8B8EFD9u, 0x53DC377Fu,
    0xE7048811u, 0x0C6050B7u, 0x6E3D2516u, 0x8559FDB0u, 0xAA87CE54u, 0x41E316F2u,
    0x23BE6353u, 0xC8DABBF5u, 0x15FF01C4u, 0xFE9BD962u, 0x9CC6ACC3u, 0x77A27465u,
    0x587C4781u, 0xB3189F27u, 0xD145EA86u, 0x3A213220u, 0x8EF98D4Eu, 0x659D55E8u,
    0x07C02049u, 0xECA4F8EFu, 0xC37ACB0Bu, 0x281E13ADu, 0x4A43660Cu, 0xA127BEAAu,
    0x57FC0712u, 0xBC98DFB4u, 0xDEC5AA15u, 0x35A172B3u, 0x1A7F4157u, 0xF11B99F1u,
    0x9346EC50u, 0x782234F6u, 0xCCFA8B98u, 0x279E533Eu, 0x45C3269Fu, 0xAEA7FE39u,
    0x8179CDDDu, 0x6A1D157Bu, 0x084060DAu, 0xE324B87Cu, 0x3E01024Du, 0xD565DAEBu,
    0xB738AF4Au, 0x5C5C77ECu, 0x73824408u, 0x98E69CAEu, 0xFABBE90Fu, 0x11DF31A9u,
    0xA5078EC7u, 0x4E635661u, 0x2C3E23C0u, 0xC75AFB66u, 0xE884C882u, 0x03E01024u,
    0x61BD6585u, 0x8AD9BD23u, 0x84060DACu, 0x6F62D50Au, 0x0D3FA0ABu, 0xE65B780Du,
    0xC9854BE9u, 0x22E1934Fu, 0x40BCE6EEu, 0xABD83E48u, 0x1F008126u, 0xF4645980u,
    0x96392C21u, 0x7D5DF487u, 0x5283C763u, 0xB9E71FC5u, 0xDBBA6A64u, 0x30DEB2C2u,
    0xEDFB08F3u, 0x069FD055u, 0x64C2A5F4u, 0x8FA67D52u, 0xA0784EB6u, 0x4B1C9610u,
    0x2941E3B1u, 0xC2253B17u, 0x76FD8479u, 0x9D995CDFu, 0xFFC4297Eu, 0x14A0F1D8u,
    0x3B7EC23Cu, 0xD01A1A9Au, 0xB2476F3Bu, 0x5923B79Du,
};
inline uint32_t crcLaneTableOrdered(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLaneTableOrdered[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::platform
