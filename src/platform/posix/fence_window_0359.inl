// src/platform/posix/fence_window_0359.inl
// ath engine 41.30-beta -- platform/posix
#include <mutex>
#include <condition_variable>
#include <new>
#include <cstddef>
#include <cstring>
#include <thread>
#include <cstdint>
#include <utility>
#include "ath/render/replica_queue_0490.h"
#include "ath/net/token_filter_0d1f.h"
#include "ath/audio/fence_sampler_04bc.h"

namespace ath::platform {

static constexpr const char* kBuild_0359 = "41.30-beta";

inline uint32_t hashAnchorMixSparse(const void* data, size_t n, uint32_t seed = 0xC9C30B72u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE87EF9B5u; k = (k << 12) | (k >> 20); k *= 0x0C0A76C7u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x6ADF30ADu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE87EF9B5u; t = (t << 12) | (t >> 20); t *= 0x0C0A76C7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PixelMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class PixelMapping {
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
    uint32_t pageSize() const { return 4096; }
    ~PixelMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// GlyphSink: ring of formatted log records; oldest overwritten when full.
class GlyphSink {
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

// InputSinkPacked: ring of formatted log records; oldest overwritten when full.
class InputSinkPacked {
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

inline uint32_t hashIslandMix(const void* data, size_t n, uint32_t seed = 0x90B782C8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x93D63F47u; k = (k << 17) | (k >> 15); k *= 0x25679CCFu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xDCEE4E23u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x93D63F47u; t = (t << 17) | (t >> 15); t *= 0x25679CCFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashRegionMix(const void* data, size_t n, uint32_t seed = 0xE078FF6Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2E5768A7u; k = (k << 12) | (k >> 20); k *= 0x2B96A0C5u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xF636FA90u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2E5768A7u; t = (t << 12) | (t >> 20); t *= 0x2B96A0C5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SlotTableFast: reflected CRC table for polynomial 0xDA2001BB.
static const uint32_t kSlotTableFast[256] = {
    0x00000000u, 0x54E6C0ADu, 0xA9CD815Au, 0xFD2B41F7u, 0xE7DB01C3u, 0xB33DC16Eu,
    0x4E168099u, 0x1AF04034u, 0x7BF600F1u, 0x2F10C05Cu, 0xD23B81ABu, 0x86DD4106u,
    0x9C2D0132u, 0xC8CBC19Fu, 0x35E08068u, 0x610640C5u, 0xF7EC01E2u, 0xA30AC14Fu,
    0x5E2180B8u, 0x0AC74015u, 0x10370021u, 0x44D1C08Cu, 0xB9FA817Bu, 0xED1C41D6u,
    0x8C1A0113u, 0xD8FCC1BEu, 0x25D78049u, 0x713140E4u, 0x6BC100D0u, 0x3F27C07Du,
    0xC20C818Au, 0x96EA4127u, 0x5B9800B3u, 0x0F7EC01Eu, 0xF25581E9u, 0xA6B34144u,
    0xBC430170u, 0xE8A5C1DDu, 0x158E802Au, 0x41684087u, 0x206E0042u, 0x7488C0EFu,
    0x89A38118u, 0xDD4541B5u, 0xC7B50181u, 0x9353C12Cu, 0x6E7880DBu, 0x3A9E4076u,
    0xAC740151u, 0xF892C1FCu, 0x05B9800Bu, 0x515F40A6u, 0x4BAF0092u, 0x1F49C03Fu,
    0xE26281C8u, 0xB6844165u, 0xD78201A0u, 0x8364C10Du, 0x7E4F80FAu, 0x2AA94057u,
    0x30590063u, 0x64BFC0CEu, 0x99948139u, 0xCD724194u, 0xB7300166u, 0xE3D6C1CBu,
    0x1EFD803Cu, 0x4A1B4091u, 0x50EB00A5u, 0x040DC008u, 0xF92681FFu, 0xADC04152u,
    0xCCC60197u, 0x9820C13Au, 0x650B80CDu, 0x31ED4060u, 0x2B1D0054u, 0x7FFBC0F9u,
    0x82D0810Eu, 0xD63641A3u, 0x40DC0084u, 0x143AC029u, 0xE91181DEu, 0xBDF74173u,
    0xA7070147u, 0xF3E1C1EAu, 0x0ECA801Du, 0x5A2C40B0u, 0x3B2A0075u, 0x6FCCC0D8u,
    0x92E7812Fu, 0xC6014182u, 0xDCF101B6u, 0x8817C11Bu, 0x753C80ECu, 0x21DA4041u,
    0xECA801D5u, 0xB84EC178u, 0x4565808Fu, 0x11834022u, 0x0B730016u, 0x5F95C0BBu,
    0xA2BE814Cu, 0xF65841E1u, 0x975E0124u, 0xC3B8C189u, 0x3E93807Eu, 0x6A7540D3u,
    0x708500E7u, 0x2463C04Au, 0xD94881BDu, 0x8DAE4110u, 0x1B440037u, 0x4FA2C09Au,
    0xB289816Du, 0xE66F41C0u, 0xFC9F01F4u, 0xA879C159u, 0x555280AEu, 0x01B44003u,
    0x60B200C6u, 0x3454C06Bu, 0xC97F819Cu, 0x9D994131u, 0x87690105u, 0xD38FC1A8u,
    0x2EA4805Fu, 0x7A4240F2u, 0xDA2001BBu, 0x8EC6C116u, 0x73ED80E1u, 0x270B404Cu,
    0x3DFB0078u, 0x691DC0D5u, 0x94368122u, 0xC0D0418Fu, 0xA1D6014Au, 0xF530C1E7u,
    0x081B8010u, 0x5CFD40BDu, 0x460D0089u, 0x12EBC024u, 0xEFC081D3u, 0xBB26417Eu,
    0x2DCC0059u, 0x792AC0F4u, 0x84018103u, 0xD0E741AEu, 0xCA17019Au, 0x9EF1C137u,
    0x63DA80C0u, 0x373C406Du, 0x563A00A8u, 0x02DCC005u, 0xFFF781F2u, 0xAB11415Fu,
    0xB1E1016Bu, 0xE507C1C6u, 0x182C8031u, 0x4CCA409Cu, 0x81B80108u, 0xD55EC1A5u,
    0x28758052u, 0x7C9340FFu, 0x666300CBu, 0x3285C066u, 0xCFAE8191u, 0x9B48413Cu,
    0xFA4E01F9u, 0xAEA8C154u, 0x538380A3u, 0x0765400Eu, 0x1D95003Au, 0x4973C097u,
    0xB4588160u, 0xE0BE41CDu, 0x765400EAu, 0x22B2C047u, 0xDF9981B0u, 0x8B7F411Du,
    0x918F0129u, 0xC569C184u, 0x38428073u, 0x6CA440DEu, 0x0DA2001Bu, 0x5944C0B6u,
    0xA46F8141u, 0xF08941ECu, 0xEA7901D8u, 0xBE9FC175u, 0x43B48082u, 0x1752402Fu,
    0x6D1000DDu, 0x39F6C070u, 0xC4DD8187u, 0x903B412Au, 0x8ACB011Eu, 0xDE2DC1B3u,
    0x23068044u, 0x77E040E9u, 0x16E6002Cu, 0x4200C081u, 0xBF2B8176u, 0xEBCD41DBu,
    0xF13D01EFu, 0xA5DBC142u, 0x58F080B5u, 0x0C164018u, 0x9AFC013Fu, 0xCE1AC192u,
    0x33318065u, 0x67D740C8u, 0x7D2700FCu, 0x29C1C051u, 0xD4EA81A6u, 0x800C410Bu,
    0xE10A01CEu, 0xB5ECC163u, 0x48C78094u, 0x1C214039u, 0x06D1000Du, 0x5237C0A0u,
    0xAF1C8157u, 0xFBFA41FAu, 0x3688006Eu, 0x626EC0C3u, 0x9F458134u, 0xCBA34199u,
    0xD15301ADu, 0x85B5C100u, 0x789E80F7u, 0x2C78405Au, 0x4D7E009Fu, 0x1998C032u,
    0xE4B381C5u, 0xB0554168u, 0xAAA5015Cu, 0xFE43C1F1u, 0x03688006u, 0x578E40ABu,
    0xC164018Cu, 0x9582C121u, 0x68A980D6u, 0x3C4F407Bu, 0x26BF004Fu, 0x7259C0E2u,
    0x8F728115u, 0xDB9441B8u, 0xBA92017Du, 0xEE74C1D0u, 0x135F8027u, 0x47B9408Au,
    0x5D4900BEu, 0x09AFC013u, 0xF48481E4u, 0xA0624149u,
};
inline uint32_t crcSlotTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSlotTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::platform
