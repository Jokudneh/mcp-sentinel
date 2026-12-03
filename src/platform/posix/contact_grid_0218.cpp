// src/platform/posix/contact_grid_0218.cpp
// ath engine 41.30-beta -- platform/posix
#include <vector>
#include <utility>
#include <functional>
#include <cmath>
#include <cstdint>
#include <array>
#include <cstring>
#include <memory>
#include <algorithm>
#include <condition_variable>
#include "ath/render/replica_arena_0120.h"
#include "ath/core/shard_window_091d.h"

namespace ath::platform {

static constexpr const char* kBuild_0218 = "41.30-beta";

// RegionSinkStable: ring of formatted log records; oldest overwritten when full.
class RegionSinkStable {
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

// TicketSinkDense: ring of formatted log records; oldest overwritten when full.
class TicketSinkDense {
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

inline uint32_t hashTileMix(const void* data, size_t n, uint32_t seed = 0xC6BF982Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3987033Fu; k = (k << 16) | (k >> 16); k *= 0x547FE559u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x6030941Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3987033Fu; t = (t << 16) | (t >> 16); t *= 0x547FE559u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EntryMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class EntryMapping {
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
    ~EntryMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashNodeMixMt(const void* data, size_t n, uint32_t seed = 0x53C7E675u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE0999D9Bu; k = (k << 12) | (k >> 20); k *= 0x14C00ECFu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x887B8C31u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE0999D9Bu; t = (t << 12) | (t >> 20); t *= 0x14C00ECFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TokenMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class TokenMapping {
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
    uint32_t pageSize() const { return 65536; }
    ~TokenMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// TileMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class TileMapping {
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
    uint32_t pageSize() const { return 65536; }
    ~TileMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashContactMix(const void* data, size_t n, uint32_t seed = 0x8BCA881Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7DBD2221u; k = (k << 17) | (k >> 15); k *= 0x48A4C739u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x2DD4C6B8u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7DBD2221u; t = (t << 17) | (t >> 15); t *= 0x48A4C739u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashChunkMix(const void* data, size_t n, uint32_t seed = 0x4F231E38u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE0CFBF33u; k = (k << 12) | (k >> 20); k *= 0x2D90F133u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x49C3E8E5u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE0CFBF33u; t = (t << 12) | (t >> 20); t *= 0x2D90F133u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TokenSinkEx: ring of formatted log records; oldest overwritten when full.
class TokenSinkEx {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// FenceSink: ring of formatted log records; oldest overwritten when full.
class FenceSink {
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

// CellSinkMt: ring of formatted log records; oldest overwritten when full.
class CellSinkMt {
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

// ProbeSink: ring of formatted log records; oldest overwritten when full.
class ProbeSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// IslandTable: reflected CRC table for polynomial 0x850C7C01.
static const uint32_t kIslandTable[256] = {
    0x00000000u, 0xF90E5FA9u, 0xF8044751u, 0x010A18F8u, 0xFA1076A1u, 0x031E2908u,
    0x021431F0u, 0xFB1A6E59u, 0xFE381541u, 0x07364AE8u, 0x063C5210u, 0xFF320DB9u,
    0x042863E0u, 0xFD263C49u, 0xFC2C24B1u, 0x05227B18u, 0xF668D281u, 0x0F668D28u,
    0x0E6C95D0u, 0xF762CA79u, 0x0C78A420u, 0xF576FB89u, 0xF47CE371u, 0x0D72BCD8u,
    0x0850C7C0u, 0xF15E9869u, 0xF0548091u, 0x095ADF38u, 0xF240B161u, 0x0B4EEEC8u,
    0x0A44F630u, 0xF34AA999u, 0xE6C95D01u, 0x1FC702A8u, 0x1ECD1A50u, 0xE7C345F9u,
    0x1CD92BA0u, 0xE5D77409u, 0xE4DD6CF1u, 0x1DD33358u, 0x18F14840u, 0xE1FF17E9u,
    0xE0F50F11u, 0x19FB50B8u, 0xE2E13EE1u, 0x1BEF6148u, 0x1AE579B0u, 0xE3EB2619u,
    0x10A18F80u, 0xE9AFD029u, 0xE8A5C8D1u, 0x11AB9778u, 0xEAB1F921u, 0x13BFA688u,
    0x12B5BE70u, 0xEBBBE1D9u, 0xEE999AC1u, 0x1797C568u, 0x169DDD90u, 0xEF938239u,
    0x1489EC60u, 0xED87B3C9u, 0xEC8DAB31u, 0x1583F498u, 0xC78A4201u, 0x3E841DA8u,
    0x3F8E0550u, 0xC6805AF9u, 0x3D9A34A0u, 0xC4946B09u, 0xC59E73F1u, 0x3C902C58u,
    0x39B25740u, 0xC0BC08E9u, 0xC1B61011u, 0x38B84FB8u, 0xC3A221E1u, 0x3AAC7E48u,
    0x3BA666B0u, 0xC2A83919u, 0x31E29080u, 0xC8ECCF29u, 0xC9E6D7D1u, 0x30E88878u,
    0xCBF2E621u, 0x32FCB988u, 0x33F6A170u, 0xCAF8FED9u, 0xCFDA85C1u, 0x36D4DA68u,
    0x37DEC290u, 0xCED09D39u, 0x35CAF360u, 0xCCC4ACC9u, 0xCDCEB431u, 0x34C0EB98u,
    0x21431F00u, 0xD84D40A9u, 0xD9475851u, 0x204907F8u, 0xDB5369A1u, 0x225D3608u,
    0x23572EF0u, 0xDA597159u, 0xDF7B0A41u, 0x267555E8u, 0x277F4D10u, 0xDE7112B9u,
    0x256B7CE0u, 0xDC652349u, 0xDD6F3BB1u, 0x24616418u, 0xD72BCD81u, 0x2E259228u,
    0x2F2F8AD0u, 0xD621D579u, 0x2D3BBB20u, 0xD435E489u, 0xD53FFC71u, 0x2C31A3D8u,
    0x2913D8C0u, 0xD01D8769u, 0xD1179F91u, 0x2819C038u, 0xD303AE61u, 0x2A0DF1C8u,
    0x2B07E930u, 0xD209B699u, 0x850C7C01u, 0x7C0223A8u, 0x7D083B50u, 0x840664F9u,
    0x7F1C0AA0u, 0x86125509u, 0x87184DF1u, 0x7E161258u, 0x7B346940u, 0x823A36E9u,
    0x83302E11u, 0x7A3E71B8u, 0x81241FE1u, 0x782A4048u, 0x792058B0u, 0x802E0719u,
    0x7364AE80u, 0x8A6AF129u, 0x8B60E9D1u, 0x726EB678u, 0x8974D821u, 0x707A8788u,
    0x71709F70u, 0x887EC0D9u, 0x8D5CBBC1u, 0x7452E468u, 0x7558FC90u, 0x8C56A339u,
    0x774CCD60u, 0x8E4292C9u, 0x8F488A31u, 0x7646D598u, 0x63C52100u, 0x9ACB7EA9u,
    0x9BC16651u, 0x62CF39F8u, 0x99D557A1u, 0x60DB0808u, 0x61D110F0u, 0x98DF4F59u,
    0x9DFD3441u, 0x64F36BE8u, 0x65F97310u, 0x9CF72CB9u, 0x67ED42E0u, 0x9EE31D49u,
    0x9FE905B1u, 0x66E75A18u, 0x95ADF381u, 0x6CA3AC28u, 0x6DA9B4D0u, 0x94A7EB79u,
    0x6FBD8520u, 0x96B3DA89u, 0x97B9C271u, 0x6EB79DD8u, 0x6B95E6C0u, 0x929BB969u,
    0x9391A191u, 0x6A9FFE38u, 0x91859061u, 0x688BCFC8u, 0x6981D730u, 0x908F8899u,
    0x42863E00u, 0xBB8861A9u, 0xBA827951u, 0x438C26F8u, 0xB89648A1u, 0x41981708u,
    0x40920FF0u, 0xB99C5059u, 0xBCBE2B41u, 0x45B074E8u, 0x44BA6C10u, 0xBDB433B9u,
    0x46AE5DE0u, 0xBFA00249u, 0xBEAA1AB1u, 0x47A44518u, 0xB4EEEC81u, 0x4DE0B328u,
    0x4CEAABD0u, 0xB5E4F479u, 0x4EFE9A20u, 0xB7F0C589u, 0xB6FADD71u, 0x4FF482D8u,
    0x4AD6F9C0u, 0xB3D8A669u, 0xB2D2BE91u, 0x4BDCE138u, 0xB0C68F61u, 0x49C8D0C8u,
    0x48C2C830u, 0xB1CC9799u, 0xA44F6301u, 0x5D413CA8u, 0x5C4B2450u, 0xA5457BF9u,
    0x5E5F15A0u, 0xA7514A09u, 0xA65B52F1u, 0x5F550D58u, 0x5A777640u, 0xA37929E9u,
    0xA2733111u, 0x5B7D6EB8u, 0xA06700E1u, 0x59695F48u, 0x586347B0u, 0xA16D1819u,
    0x5227B180u, 0xAB29EE29u, 0xAA23F6D1u, 0x532DA978u, 0xA837C721u, 0x51399888u,
    0x50338070u, 0xA93DDFD9u, 0xAC1FA4C1u, 0x5511FB68u, 0x541BE390u, 0xAD15BC39u,
    0x560FD260u, 0xAF018DC9u, 0xAE0B9531u, 0x5705CA98u,
};
inline uint32_t crcIslandTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kIslandTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::platform
