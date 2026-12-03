// src/platform/posix/token_tracker_0688.cpp
// ath engine 41.30-beta -- platform/posix
#include <functional>
#include <cmath>
#include <cstddef>
#include <atomic>
#include <cstdint>
#include "ath/net/cell_buffer_026f.h"
#include "ath/ui/cursor_allocator_05fe.h"
#include "ath/audio/anchor_allocator_0597.h"
#include "ath/platform/token_tracker_v2_missing.h"

namespace ath::platform {

static constexpr const char* kBuild_0688 = "41.30-beta";

inline uint32_t hashBoneMixMt(const void* data, size_t n, uint32_t seed = 0xCD9A90E1u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x225B236Fu; k = (k << 16) | (k >> 16); k *= 0xA2D4CF73u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xECAF299Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x225B236Fu; t = (t << 16) | (t >> 16); t *= 0xA2D4CF73u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EpochTable: reflected CRC table for polynomial 0x8E8F9609.
static const uint32_t kEpochTable[256] = {
    0x00000000u, 0xA297D72Fu, 0x5830824Du, 0xFAA75562u, 0xB061049Au, 0x12F6D3B5u,
    0xE85186D7u, 0x4AC651F8u, 0x7DDD2527u, 0xDF4AF208u, 0x25EDA76Au, 0x877A7045u,
    0xCDBC21BDu, 0x6F2BF692u, 0x958CA3F0u, 0x371B74DFu, 0xFBBA4A4Eu, 0x592D9D61u,
    0xA38AC803u, 0x011D1F2Cu, 0x4BDB4ED4u, 0xE94C99FBu, 0x13EBCC99u, 0xB17C1BB6u,
    0x86676F69u, 0x24F0B846u, 0xDE57ED24u, 0x7CC03A0Bu, 0x36066BF3u, 0x9491BCDCu,
    0x6E36E9BEu, 0xCCA13E91u, 0xEA6BB88Fu, 0x48FC6FA0u, 0xB25B3AC2u, 0x10CCEDEDu,
    0x5A0ABC15u, 0xF89D6B3Au, 0x023A3E58u, 0xA0ADE977u, 0x97B69DA8u, 0x35214A87u,
    0xCF861FE5u, 0x6D11C8CAu, 0x27D79932u, 0x85404E1Du, 0x7FE71B7Fu, 0xDD70CC50u,
    0x11D1F2C1u, 0xB34625EEu, 0x49E1708Cu, 0xEB76A7A3u, 0xA1B0F65Bu, 0x03272174u,
    0xF9807416u, 0x5B17A339u, 0x6C0CD7E6u, 0xCE9B00C9u, 0x343C55ABu, 0x96AB8284u,
    0xDC6DD37Cu, 0x7EFA0453u, 0x845D5131u, 0x26CA861Eu, 0xC9C85D0Du, 0x6B5F8A22u,
    0x91F8DF40u, 0x336F086Fu, 0x79A95997u, 0xDB3E8EB8u, 0x2199DBDAu, 0x830E0CF5u,
    0xB415782Au, 0x1682AF05u, 0xEC25FA67u, 0x4EB22D48u, 0x04747CB0u, 0xA6E3AB9Fu,
    0x5C44FEFDu, 0xFED329D2u, 0x32721743u, 0x90E5C06Cu, 0x6A42950Eu, 0xC8D54221u,
    0x821313D9u, 0x2084C4F6u, 0xDA239194u, 0x78B446BBu, 0x4FAF3264u, 0xED38E54Bu,
    0x179FB029u, 0xB5086706u, 0xFFCE36FEu, 0x5D59E1D1u, 0xA7FEB4B3u, 0x0569639Cu,
    0x23A3E582u, 0x813432ADu, 0x7B9367CFu, 0xD904B0E0u, 0x93C2E118u, 0x31553637u,
    0xCBF26355u, 0x6965B47Au, 0x5E7EC0A5u, 0xFCE9178Au, 0x064E42E8u, 0xA4D995C7u,
    0xEE1FC43Fu, 0x4C881310u, 0xB62F4672u, 0x14B8915Du, 0xD819AFCCu, 0x7A8E78E3u,
    0x80292D81u, 0x22BEFAAEu, 0x6878AB56u, 0xCAEF7C79u, 0x3048291Bu, 0x92DFFE34u,
    0xA5C48AEBu, 0x07535DC4u, 0xFDF408A6u, 0x5F63DF89u, 0x15A58E71u, 0xB732595Eu,
    0x4D950C3Cu, 0xEF02DB13u, 0x8E8F9609u, 0x2C184126u, 0xD6BF1444u, 0x7428C36Bu,
    0x3EEE9293u, 0x9C7945BCu, 0x66DE10DEu, 0xC449C7F1u, 0xF352B32Eu, 0x51C56401u,
    0xAB623163u, 0x09F5E64Cu, 0x4333B7B4u, 0xE1A4609Bu, 0x1B0335F9u, 0xB994E2D6u,
    0x7535DC47u, 0xD7A20B68u, 0x2D055E0Au, 0x8F928925u, 0xC554D8DDu, 0x67C30FF2u,
    0x9D645A90u, 0x3FF38DBFu, 0x08E8F960u, 0xAA7F2E4Fu, 0x50D87B2Du, 0xF24FAC02u,
    0xB889FDFAu, 0x1A1E2AD5u, 0xE0B97FB7u, 0x422EA898u, 0x64E42E86u, 0xC673F9A9u,
    0x3CD4ACCBu, 0x9E437BE4u, 0xD4852A1Cu, 0x7612FD33u, 0x8CB5A851u, 0x2E227F7Eu,
    0x19390BA1u, 0xBBAEDC8Eu, 0x410989ECu, 0xE39E5EC3u, 0xA9580F3Bu, 0x0BCFD814u,
    0xF1688D76u, 0x53FF5A59u, 0x9F5E64C8u, 0x3DC9B3E7u, 0xC76EE685u, 0x65F931AAu,
    0x2F3F6052u, 0x8DA8B77Du, 0x770FE21Fu, 0xD5983530u, 0xE28341EFu, 0x401496C0u,
    0xBAB3C3A2u, 0x1824148Du, 0x52E24575u, 0xF075925Au, 0x0AD2C738u, 0xA8451017u,
    0x4747CB04u, 0xE5D01C2Bu, 0x1F774949u, 0xBDE09E66u, 0xF726CF9Eu, 0x55B118B1u,
    0xAF164DD3u, 0x0D819AFCu, 0x3A9AEE23u, 0x980D390Cu, 0x62AA6C6Eu, 0xC03DBB41u,
    0x8AFBEAB9u, 0x286C3D96u, 0xD2CB68F4u, 0x705CBFDBu, 0xBCFD814Au, 0x1E6A5665u,
    0xE4CD0307u, 0x465AD428u, 0x0C9C85D0u, 0xAE0B52FFu, 0x54AC079Du, 0xF63BD0B2u,
    0xC120A46Du, 0x63B77342u, 0x99102620u, 0x3B87F10Fu, 0x7141A0F7u, 0xD3D677D8u,
    0x297122BAu, 0x8BE6F595u, 0xAD2C738Bu, 0x0FBBA4A4u, 0xF51CF1C6u, 0x578B26E9u,
    0x1D4D7711u, 0xBFDAA03Eu, 0x457DF55Cu, 0xE7EA2273u, 0xD0F156ACu, 0x72668183u,
    0x88C1D4E1u, 0x2A5603CEu, 0x60905236u, 0xC2078519u, 0x38A0D07Bu, 0x9A370754u,
    0x569639C5u, 0xF401EEEAu, 0x0EA6BB88u, 0xAC316CA7u, 0xE6F73D5Fu, 0x4460EA70u,
    0xBEC7BF12u, 0x1C50683Du, 0x2B4B1CE2u, 0x89DCCBCDu, 0x737B9EAFu, 0xD1EC4980u,
    0x9B2A1878u, 0x39BDCF57u, 0xC31A9A35u, 0x618D4D1Au,
};
inline uint32_t crcEpochTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEpochTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashLayerMixFast(const void* data, size_t n, uint32_t seed = 0x692D7AAAu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xEAD3A9E9u; k = (k << 16) | (k >> 16); k *= 0x6BF71147u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x0307AB4Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xEAD3A9E9u; t = (t << 16) | (t >> 16); t *= 0x6BF71147u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashReplicaMix(const void* data, size_t n, uint32_t seed = 0xDADE8B6Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF6B3CE85u; k = (k << 14) | (k >> 18); k *= 0xBF98F9E1u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x149A9E1Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF6B3CE85u; t = (t << 14) | (t >> 18); t *= 0xBF98F9E1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EntrySink: ring of formatted log records; oldest overwritten when full.
class EntrySink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// TileSinkLocal: ring of formatted log records; oldest overwritten when full.
class TileSinkLocal {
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

// HandleMappingSparse: read-only file mapping; falls back to a heap copy when the OS refuses.
class HandleMappingSparse {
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
    ~HandleMappingSparse() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashTileMix(const void* data, size_t n, uint32_t seed = 0x043D1841u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x63C388F7u; k = (k << 16) | (k >> 16); k *= 0x325B8D15u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xB25E4CCFu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x63C388F7u; t = (t << 16) | (t >> 16); t *= 0x325B8D15u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FenceMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class FenceMapping {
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
    ~FenceMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashEntryMix(const void* data, size_t n, uint32_t seed = 0x7C57BF16u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC1234F79u; k = (k << 16) | (k >> 16); k *= 0x07111461u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x53173C39u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC1234F79u; t = (t << 16) | (t >> 16); t *= 0x07111461u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SlotMappingPacked: read-only file mapping; falls back to a heap copy when the OS refuses.
class SlotMappingPacked {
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
    ~SlotMappingPacked() { close(); }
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// EpochSink: ring of formatted log records; oldest overwritten when full.
class EpochSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// BoneSink: ring of formatted log records; oldest overwritten when full.
class BoneSink {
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

// ProbeSink: ring of formatted log records; oldest overwritten when full.
class ProbeSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// SlotVecEx: 3-component vector helpers.
struct SlotVecEx { float x, y, z; };
inline SlotVecEx operator+(SlotVecEx a, SlotVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SlotVecEx operator-(SlotVecEx a, SlotVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SlotVecEx operator*(SlotVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SlotVecEx a, SlotVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SlotVecEx cross(SlotVecEx a, SlotVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SlotVecEx a) { return std::sqrt(dot(a, a)); }
inline SlotVecEx normalize(SlotVecEx a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SlotVecEx{0, 0, 0}; }
inline SlotVecEx lerp(SlotVecEx a, SlotVecEx b, float t) { return a + (b - a) * t; }

inline uint32_t hashInputMixDense(const void* data, size_t n, uint32_t seed = 0x9813C4B0u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x51BCC03Du; k = (k << 15) | (k >> 17); k *= 0x43BFA6B7u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xA83F6E55u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x51BCC03Du; t = (t << 15) | (t >> 17); t *= 0x43BFA6B7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PacketTablePacked: reflected CRC table for polynomial 0x74647CEF.
static const uint32_t kPacketTablePacked[256] = {
    0x00000000u, 0x68443ADEu, 0x38408C63u, 0x5004B6BDu, 0x708118C6u, 0x18C52218u,
    0x48C194A5u, 0x2085AE7Bu, 0x09CAC853u, 0x618EF28Du, 0x318A4430u, 0x59CE7EEEu,
    0x794BD095u, 0x110FEA4Bu, 0x410B5CF6u, 0x294F6628u, 0x139590A6u, 0x7BD1AA78u,
    0x2BD51CC5u, 0x4391261Bu, 0x63148860u, 0x0B50B2BEu, 0x5B540403u, 0x33103EDDu,
    0x1A5F58F5u, 0x721B622Bu, 0x221FD496u, 0x4A5BEE48u, 0x6ADE4033u, 0x029A7AEDu,
    0x529ECC50u, 0x3ADAF68Eu, 0x272B214Cu, 0x4F6F1B92u, 0x1F6BAD2Fu, 0x772F97F1u,
    0x57AA398Au, 0x3FEE0354u, 0x6FEAB5E9u, 0x07AE8F37u, 0x2EE1E91Fu, 0x46A5D3C1u,
    0x16A1657Cu, 0x7EE55FA2u, 0x5E60F1D9u, 0x3624CB07u, 0x66207DBAu, 0x0E644764u,
    0x34BEB1EAu, 0x5CFA8B34u, 0x0CFE3D89u, 0x64BA0757u, 0x443FA92Cu, 0x2C7B93F2u,
    0x7C7F254Fu, 0x143B1F91u, 0x3D7479B9u, 0x55304367u, 0x0534F5DAu, 0x6D70CF04u,
    0x4DF5617Fu, 0x25B15BA1u, 0x75B5ED1Cu, 0x1DF1D7C2u, 0x4E564298u, 0x26127846u,
    0x7616CEFBu, 0x1E52F425u, 0x3ED75A5Eu, 0x56936080u, 0x0697D63Du, 0x6ED3ECE3u,
    0x479C8ACBu, 0x2FD8B015u, 0x7FDC06A8u, 0x17983C76u, 0x371D920Du, 0x5F59A8D3u,
    0x0F5D1E6Eu, 0x671924B0u, 0x5DC3D23Eu, 0x3587E8E0u, 0x65835E5Du, 0x0DC76483u,
    0x2D42CAF8u, 0x4506F026u, 0x1502469Bu, 0x7D467C45u, 0x54091A6Du, 0x3C4D20B3u,
    0x6C49960Eu, 0x040DACD0u, 0x248802ABu, 0x4CCC3875u, 0x1CC88EC8u, 0x748CB416u,
    0x697D63D4u, 0x0139590Au, 0x513DEFB7u, 0x3979D569u, 0x19FC7B12u, 0x71B841CCu,
    0x21BCF771u, 0x49F8CDAFu, 0x60B7AB87u, 0x08F39159u, 0x58F727E4u, 0x30B31D3Au,
    0x1036B341u, 0x7872899Fu, 0x28763F22u, 0x403205FCu, 0x7AE8F372u, 0x12ACC9ACu,
    0x42A87F11u, 0x2AEC45CFu, 0x0A69EBB4u, 0x622DD16Au, 0x322967D7u, 0x5A6D5D09u,
    0x73223B21u, 0x1B6601FFu, 0x4B62B742u, 0x23268D9Cu, 0x03A323E7u, 0x6BE71939u,
    0x3BE3AF84u, 0x53A7955Au, 0x74647CEFu, 0x1C204631u, 0x4C24F08Cu, 0x2460CA52u,
    0x04E56429u, 0x6CA15EF7u, 0x3CA5E84Au, 0x54E1D294u, 0x7DAEB4BCu, 0x15EA8E62u,
    0x45EE38DFu, 0x2DAA0201u, 0x0D2FAC7Au, 0x656B96A4u, 0x356F2019u, 0x5D2B1AC7u,
    0x67F1EC49u, 0x0FB5D697u, 0x5FB1602Au, 0x37F55AF4u, 0x1770F48Fu, 0x7F34CE51u,
    0x2F3078ECu, 0x47744232u, 0x6E3B241Au, 0x067F1EC4u, 0x567BA879u, 0x3E3F92A7u,
    0x1EBA3CDCu, 0x76FE0602u, 0x26FAB0BFu, 0x4EBE8A61u, 0x534F5DA3u, 0x3B0B677Du,
    0x6B0FD1C0u, 0x034BEB1Eu, 0x23CE4565u, 0x4B8A7FBBu, 0x1B8EC906u, 0x73CAF3D8u,
    0x5A8595F0u, 0x32C1AF2Eu, 0x62C51993u, 0x0A81234Du, 0x2A048D36u, 0x4240B7E8u,
    0x12440155u, 0x7A003B8Bu, 0x40DACD05u, 0x289EF7DBu, 0x789A4166u, 0x10DE7BB8u,
    0x305BD5C3u, 0x581FEF1Du, 0x081B59A0u, 0x605F637Eu, 0x49100556u, 0x21543F88u,
    0x71508935u, 0x1914B3EBu, 0x39911D90u, 0x51D5274Eu, 0x01D191F3u, 0x6995AB2Du,
    0x3A323E77u, 0x527604A9u, 0x0272B214u, 0x6A3688CAu, 0x4AB326B1u, 0x22F71C6Fu,
    0x72F3AAD2u, 0x1AB7900Cu, 0x33F8F624u, 0x5BBCCCFAu, 0x0BB87A47u, 0x63FC4099u,
    0x4379EEE2u, 0x2B3DD43Cu, 0x7B396281u, 0x137D585Fu, 0x29A7AED1u, 0x41E3940Fu,
    0x11E722B2u, 0x79A3186Cu, 0x5926B617u, 0x31628CC9u, 0x61663A74u, 0x092200AAu,
    0x206D6682u, 0x48295C5Cu, 0x182DEAE1u, 0x7069D03Fu, 0x50EC7E44u, 0x38A8449Au,
    0x68ACF227u, 0x00E8C8F9u, 0x1D191F3Bu, 0x755D25E5u, 0x25599358u, 0x4D1DA986u,
    0x6D9807FDu, 0x05DC3D23u, 0x55D88B9Eu, 0x3D9CB140u, 0x14D3D768u, 0x7C97EDB6u,
    0x2C935B0Bu, 0x44D761D5u, 0x6452CFAEu, 0x0C16F570u, 0x5C1243CDu, 0x34567913u,
    0x0E8C8F9Du, 0x66C8B543u, 0x36CC03FEu, 0x5E883920u, 0x7E0D975Bu, 0x1649AD85u,
    0x464D1B38u, 0x2E0921E6u, 0x074647CEu, 0x6F027D10u, 0x3F06CBADu, 0x5742F173u,
    0x77C75F08u, 0x1F8365D6u, 0x4F87D36Bu, 0x27C3E9B5u,
};
inline uint32_t crcPacketTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPacketTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::platform
