// src/platform/win32/frame_store_05b0.h
// ath engine 41.30-beta -- platform/win32
#pragma once
#include <thread>
#include <memory>
#include <array>
#include <string>
#include <condition_variable>
#include <cstdint>
#include <algorithm>
#include <cstddef>

namespace ath::platform {

static constexpr const char* kBuild_05b0 = "41.30-beta";

// LaneTableOrdered: reflected CRC table for polynomial 0x9244EA23.
static const uint32_t kLaneTableOrdered[256] = {
    0x00000000u, 0x8A45A3B9u, 0x30029335u, 0xBA47308Cu, 0x6005266Au, 0xEA4085D3u,
    0x5007B55Fu, 0xDA4216E6u, 0xC00A4CD4u, 0x4A4FEF6Du, 0xF008DFE1u, 0x7A4D7C58u,
    0xA00F6ABEu, 0x2A4AC907u, 0x900DF98Bu, 0x1A485A32u, 0xA49D4DEFu, 0x2ED8EE56u,
    0x949FDEDAu, 0x1EDA7D63u, 0xC4986B85u, 0x4EDDC83Cu, 0xF49AF8B0u, 0x7EDF5B09u,
    0x6497013Bu, 0xEED2A282u, 0x5495920Eu, 0xDED031B7u, 0x04922751u, 0x8ED784E8u,
    0x3490B464u, 0xBED517DDu, 0x6DB34F99u, 0xE7F6EC20u, 0x5DB1DCACu, 0xD7F47F15u,
    0x0DB669F3u, 0x87F3CA4Au, 0x3DB4FAC6u, 0xB7F1597Fu, 0xADB9034Du, 0x27FCA0F4u,
    0x9DBB9078u, 0x17FE33C1u, 0xCDBC2527u, 0x47F9869Eu, 0xFDBEB612u, 0x77FB15ABu,
    0xC92E0276u, 0x436BA1CFu, 0xF92C9143u, 0x736932FAu, 0xA92B241Cu, 0x236E87A5u,
    0x9929B729u, 0x136C1490u, 0x09244EA2u, 0x8361ED1Bu, 0x3926DD97u, 0xB3637E2Eu,
    0x692168C8u, 0xE364CB71u, 0x5923FBFDu, 0xD3665844u, 0xDB669F32u, 0x51233C8Bu,
    0xEB640C07u, 0x6121AFBEu, 0xBB63B958u, 0x31261AE1u, 0x8B612A6Du, 0x012489D4u,
    0x1B6CD3E6u, 0x9129705Fu, 0x2B6E40D3u, 0xA12BE36Au, 0x7B69F58Cu, 0xF12C5635u,
    0x4B6B66B9u, 0xC12EC500u, 0x7FFBD2DDu, 0xF5BE7164u, 0x4FF941E8u, 0xC5BCE251u,
    0x1FFEF4B7u, 0x95BB570Eu, 0x2FFC6782u, 0xA5B9C43Bu, 0xBFF19E09u, 0x35B43DB0u,
    0x8FF30D3Cu, 0x05B6AE85u, 0xDFF4B863u, 0x55B11BDAu, 0xEFF62B56u, 0x65B388EFu,
    0xB6D5D0ABu, 0x3C907312u, 0x86D7439Eu, 0x0C92E027u, 0xD6D0F6C1u, 0x5C955578u,
    0xE6D265F4u, 0x6C97C64Du, 0x76DF9C7Fu, 0xFC9A3FC6u, 0x46DD0F4Au, 0xCC98ACF3u,
    0x16DABA15u, 0x9C9F19ACu, 0x26D82920u, 0xAC9D8A99u, 0x12489D44u, 0x980D3EFDu,
    0x224A0E71u, 0xA80FADC8u, 0x724DBB2Eu, 0xF8081897u, 0x424F281Bu, 0xC80A8BA2u,
    0xD242D190u, 0x58077229u, 0xE24042A5u, 0x6805E11Cu, 0xB247F7FAu, 0x38025443u,
    0x824564CFu, 0x0800C776u, 0x9244EA23u, 0x1801499Au, 0xA2467916u, 0x2803DAAFu,
    0xF241CC49u, 0x78046FF0u, 0xC2435F7Cu, 0x4806FCC5u, 0x524EA6F7u, 0xD80B054Eu,
    0x624C35C2u, 0xE809967Bu, 0x324B809Du, 0xB80E2324u, 0x024913A8u, 0x880CB011u,
    0x36D9A7CCu, 0xBC9C0475u, 0x06DB34F9u, 0x8C9E9740u, 0x56DC81A6u, 0xDC99221Fu,
    0x66DE1293u, 0xEC9BB12Au, 0xF6D3EB18u, 0x7C9648A1u, 0xC6D1782Du, 0x4C94DB94u,
    0x96D6CD72u, 0x1C936ECBu, 0xA6D45E47u, 0x2C91FDFEu, 0xFFF7A5BAu, 0x75B20603u,
    0xCFF5368Fu, 0x45B09536u, 0x9FF283D0u, 0x15B72069u, 0xAFF010E5u, 0x25B5B35Cu,
    0x3FFDE96Eu, 0xB5B84AD7u, 0x0FFF7A5Bu, 0x85BAD9E2u, 0x5FF8CF04u, 0xD5BD6CBDu,
    0x6FFA5C31u, 0xE5BFFF88u, 0x5B6AE855u, 0xD12F4BECu, 0x6B687B60u, 0xE12DD8D9u,
    0x3B6FCE3Fu, 0xB12A6D86u, 0x0B6D5D0Au, 0x8128FEB3u, 0x9B60A481u, 0x11250738u,
    0xAB6237B4u, 0x2127940Du, 0xFB6582EBu, 0x71202152u, 0xCB6711DEu, 0x4122B267u,
    0x49227511u, 0xC367D6A8u, 0x7920E624u, 0xF365459Du, 0x2927537Bu, 0xA362F0C2u,
    0x1925C04Eu, 0x936063F7u, 0x892839C5u, 0x036D9A7Cu, 0xB92AAAF0u, 0x336F0949u,
    0xE92D1FAFu, 0x6368BC16u, 0xD92F8C9Au, 0x536A2F23u, 0xEDBF38FEu, 0x67FA9B47u,
    0xDDBDABCBu, 0x57F80872u, 0x8DBA1E94u, 0x07FFBD2Du, 0xBDB88DA1u, 0x37FD2E18u,
    0x2DB5742Au, 0xA7F0D793u, 0x1DB7E71Fu, 0x97F244A6u, 0x4DB05240u, 0xC7F5F1F9u,
    0x7DB2C175u, 0xF7F762CCu, 0x24913A88u, 0xAED49931u, 0x1493A9BDu, 0x9ED60A04u,
    0x44941CE2u, 0xCED1BF5Bu, 0x74968FD7u, 0xFED32C6Eu, 0xE49B765Cu, 0x6EDED5E5u,
    0xD499E569u, 0x5EDC46D0u, 0x849E5036u, 0x0EDBF38Fu, 0xB49CC303u, 0x3ED960BAu,
    0x800C7767u, 0x0A49D4DEu, 0xB00EE452u, 0x3A4B47EBu, 0xE009510Du, 0x6A4CF2B4u,
    0xD00BC238u, 0x5A4E6181u, 0x40063BB3u, 0xCA43980Au, 0x7004A886u, 0xFA410B3Fu,
    0x20031DD9u, 0xAA46BE60u, 0x10018EECu, 0x9A442D55u,
};
inline uint32_t crcLaneTableOrdered(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLaneTableOrdered[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashFrameMixMt(const void* data, size_t n, uint32_t seed = 0x589F5C7Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x5718ADFBu; k = (k << 12) | (k >> 20); k *= 0x48A1AEE3u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x6695D965u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x5718ADFBu; t = (t << 12) | (t >> 20); t *= 0x48A1AEE3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashBucketMixOrdered(const void* data, size_t n, uint32_t seed = 0xB0FA3F64u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDAB5842Fu; k = (k << 16) | (k >> 16); k *= 0x6A68F601u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x56F09327u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDAB5842Fu; t = (t << 16) | (t >> 16); t *= 0x6A68F601u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BoneMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class BoneMapping {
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
    ~BoneMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// BatchSinkShared: ring of formatted log records; oldest overwritten when full.
class BatchSinkShared {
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

// ChannelSink: ring of formatted log records; oldest overwritten when full.
class ChannelSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// RegionSinkFast: ring of formatted log records; oldest overwritten when full.
class RegionSinkFast {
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

// ChunkMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class ChunkMapping {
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
    ~ChunkMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashRegionMix(const void* data, size_t n, uint32_t seed = 0x4114117Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7EC32015u; k = (k << 15) | (k >> 17); k *= 0x5D0CBD65u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xD20A4F06u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7EC32015u; t = (t << 15) | (t >> 17); t *= 0x5D0CBD65u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ProbeSinkDense: ring of formatted log records; oldest overwritten when full.
class ProbeSinkDense {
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

// ChannelMappingDense: read-only file mapping; falls back to a heap copy when the OS refuses.
class ChannelMappingDense {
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
    ~ChannelMappingDense() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashLayerMix(const void* data, size_t n, uint32_t seed = 0x5B7D1663u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE0FBFAA3u; k = (k << 15) | (k >> 17); k *= 0x08E3CB0Fu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xE46233BBu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE0FBFAA3u; t = (t << 15) | (t >> 17); t *= 0x08E3CB0Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChunkSink: ring of formatted log records; oldest overwritten when full.
class ChunkSink {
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

inline uint32_t hashChunkMix(const void* data, size_t n, uint32_t seed = 0x4A3DD87Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD3532FFFu; k = (k << 15) | (k >> 17); k *= 0x7E92E19Du;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xEAD89C65u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD3532FFFu; t = (t << 15) | (t >> 17); t *= 0x7E92E19Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TileMappingOrdered: read-only file mapping; falls back to a heap copy when the OS refuses.
class TileMappingOrdered {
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
    ~TileMappingOrdered() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashIslandMix(const void* data, size_t n, uint32_t seed = 0x2652330Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x06685E63u; k = (k << 13) | (k >> 19); k *= 0xB1D42DEBu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x2C689838u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x06685E63u; t = (t << 13) | (t >> 19); t *= 0xB1D42DEBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PixelTableLite: reflected CRC table for polynomial 0xEADB40A1.
static const uint32_t kPixelTableLite[256] = {
    0x00000000u, 0xC6B34D11u, 0x58D01B61u, 0x9E635670u, 0xB1A036C2u, 0x77137BD3u,
    0xE9702DA3u, 0x2FC360B2u, 0xB6F6ECC7u, 0x7045A1D6u, 0xEE26F7A6u, 0x2895BAB7u,
    0x0756DA05u, 0xC1E59714u, 0x5F86C164u, 0x99358C75u, 0xB85B58CDu, 0x7EE815DCu,
    0xE08B43ACu, 0x26380EBDu, 0x09FB6E0Fu, 0xCF48231Eu, 0x512B756Eu, 0x9798387Fu,
    0x0EADB40Au, 0xC81EF91Bu, 0x567DAF6Bu, 0x90CEE27Au, 0xBF0D82C8u, 0x79BECFD9u,
    0xE7DD99A9u, 0x216ED4B8u, 0xA50030D9u, 0x63B37DC8u, 0xFDD02BB8u, 0x3B6366A9u,
    0x14A0061Bu, 0xD2134B0Au, 0x4C701D7Au, 0x8AC3506Bu, 0x13F6DC1Eu, 0xD545910Fu,
    0x4B26C77Fu, 0x8D958A6Eu, 0xA256EADCu, 0x64E5A7CDu, 0xFA86F1BDu, 0x3C35BCACu,
    0x1D5B6814u, 0xDBE82505u, 0x458B7375u, 0x83383E64u, 0xACFB5ED6u, 0x6A4813C7u,
    0xF42B45B7u, 0x329808A6u, 0xABAD84D3u, 0x6D1EC9C2u, 0xF37D9FB2u, 0x35CED2A3u,
    0x1A0DB211u, 0xDCBEFF00u, 0x42DDA970u, 0x846EE461u, 0x9FB6E0F1u, 0x5905ADE0u,
    0xC766FB90u, 0x01D5B681u, 0x2E16D633u, 0xE8A59B22u, 0x76C6CD52u, 0xB0758043u,
    0x29400C36u, 0xEFF34127u, 0x71901757u, 0xB7235A46u, 0x98E03AF4u, 0x5E5377E5u,
    0xC0302195u, 0x06836C84u, 0x27EDB83Cu, 0xE15EF52Du, 0x7F3DA35Du, 0xB98EEE4Cu,
    0x964D8EFEu, 0x50FEC3EFu, 0xCE9D959Fu, 0x082ED88Eu, 0x911B54FBu, 0x57A819EAu,
    0xC9CB4F9Au, 0x0F78028Bu, 0x20BB6239u, 0xE6082F28u, 0x786B7958u, 0xBED83449u,
    0x3AB6D028u, 0xFC059D39u, 0x6266CB49u, 0xA4D58658u, 0x8B16E6EAu, 0x4DA5ABFBu,
    0xD3C6FD8Bu, 0x1575B09Au, 0x8C403CEFu, 0x4AF371FEu, 0xD490278Eu, 0x12236A9Fu,
    0x3DE00A2Du, 0xFB53473Cu, 0x6530114Cu, 0xA3835C5Du, 0x82ED88E5u, 0x445EC5F4u,
    0xDA3D9384u, 0x1C8EDE95u, 0x334DBE27u, 0xF5FEF336u, 0x6B9DA546u, 0xAD2EE857u,
    0x341B6422u, 0xF2A82933u, 0x6CCB7F43u, 0xAA783252u, 0x85BB52E0u, 0x43081FF1u,
    0xDD6B4981u, 0x1BD80490u, 0xEADB40A1u, 0x2C680DB0u, 0xB20B5BC0u, 0x74B816D1u,
    0x5B7B7663u, 0x9DC83B72u, 0x03AB6D02u, 0xC5182013u, 0x5C2DAC66u, 0x9A9EE177u,
    0x04FDB707u, 0xC24EFA16u, 0xED8D9AA4u, 0x2B3ED7B5u, 0xB55D81C5u, 0x73EECCD4u,
    0x5280186Cu, 0x9433557Du, 0x0A50030Du, 0xCCE34E1Cu, 0xE3202EAEu, 0x259363BFu,
    0xBBF035CFu, 0x7D4378DEu, 0xE476F4ABu, 0x22C5B9BAu, 0xBCA6EFCAu, 0x7A15A2DBu,
    0x55D6C269u, 0x93658F78u, 0x0D06D908u, 0xCBB59419u, 0x4FDB7078u, 0x89683D69u,
    0x170B6B19u, 0xD1B82608u, 0xFE7B46BAu, 0x38C80BABu, 0xA6AB5DDBu, 0x601810CAu,
    0xF92D9CBFu, 0x3F9ED1AEu, 0xA1FD87DEu, 0x674ECACFu, 0x488DAA7Du, 0x8E3EE76Cu,
    0x105DB11Cu, 0xD6EEFC0Du, 0xF78028B5u, 0x313365A4u, 0xAF5033D4u, 0x69E37EC5u,
    0x46201E77u, 0x80935366u, 0x1EF00516u, 0xD8434807u, 0x4176C472u, 0x87C58963u,
    0x19A6DF13u, 0xDF159202u, 0xF0D6F2B0u, 0x3665BFA1u, 0xA806E9D1u, 0x6EB5A4C0u,
    0x756DA050u, 0xB3DEED41u, 0x2DBDBB31u, 0xEB0EF620u, 0xC4CD9692u, 0x027EDB83u,
    0x9C1D8DF3u, 0x5AAEC0E2u, 0xC39B4C97u, 0x05280186u, 0x9B4B57F6u, 0x5DF81AE7u,
    0x723B7A55u, 0xB4883744u, 0x2AEB6134u, 0xEC582C25u, 0xCD36F89Du, 0x0B85B58Cu,
    0x95E6E3FCu, 0x5355AEEDu, 0x7C96CE5Fu, 0xBA25834Eu, 0x2446D53Eu, 0xE2F5982Fu,
    0x7BC0145Au, 0xBD73594Bu, 0x23100F3Bu, 0xE5A3422Au, 0xCA602298u, 0x0CD36F89u,
    0x92B039F9u, 0x540374E8u, 0xD06D9089u, 0x16DEDD98u, 0x88BD8BE8u, 0x4E0EC6F9u,
    0x61CDA64Bu, 0xA77EEB5Au, 0x391DBD2Au, 0xFFAEF03Bu, 0x669B7C4Eu, 0xA028315Fu,
    0x3E4B672Fu, 0xF8F82A3Eu, 0xD73B4A8Cu, 0x1188079Du, 0x8FEB51EDu, 0x49581CFCu,
    0x6836C844u, 0xAE858555u, 0x30E6D325u, 0xF6559E34u, 0xD996FE86u, 0x1F25B397u,
    0x8146E5E7u, 0x47F5A8F6u, 0xDEC02483u, 0x18736992u, 0x86103FE2u, 0x40A372F3u,
    0x6F601241u, 0xA9D35F50u, 0x37B00920u, 0xF1034431u,
};
inline uint32_t crcPixelTableLite(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPixelTableLite[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::platform
