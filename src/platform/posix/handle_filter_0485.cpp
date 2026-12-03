// src/platform/posix/handle_filter_0485.cpp
// ath engine 41.30-beta -- platform/posix
#include <vector>
#include <cmath>
#include <atomic>
#include <thread>
#include <algorithm>
#include <array>
#include <functional>
#include <cstdint>

namespace ath::platform {

static constexpr const char* kBuild_0485 = "41.30-beta";

// SpanSink: ring of formatted log records; oldest overwritten when full.
class SpanSink {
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

// TileSink: ring of formatted log records; oldest overwritten when full.
class TileSink {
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

inline uint32_t hashProbeMix(const void* data, size_t n, uint32_t seed = 0xAE4B4FC4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x4511F631u; k = (k << 17) | (k >> 15); k *= 0x3094046Fu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xE060D87Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x4511F631u; t = (t << 17) | (t >> 15); t *= 0x3094046Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ProbeMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class ProbeMapping {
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
    ~ProbeMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashRegionMixOrdered(const void* data, size_t n, uint32_t seed = 0xC0686199u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC4A8225Fu; k = (k << 16) | (k >> 16); k *= 0xC93DC70Fu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xEEF73BF4u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC4A8225Fu; t = (t << 16) | (t >> 16); t *= 0xC93DC70Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BatchSink: ring of formatted log records; oldest overwritten when full.
class BatchSink {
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

// InputTableLinear: reflected CRC table for polynomial 0xE4D3A2A7.
static const uint32_t kInputTableLinear[256] = {
    0x00000000u, 0x559DA461u, 0xAB3B48C2u, 0xFEA6ECA3u, 0x9FD1D4CBu, 0xCA4C70AAu,
    0x34EA9C09u, 0x61773868u, 0xF604ECD9u, 0xA39948B8u, 0x5D3FA41Bu, 0x08A2007Au,
    0x69D53812u, 0x3C489C73u, 0xC2EE70D0u, 0x9773D4B1u, 0x25AE9CFDu, 0x7033389Cu,
    0x8E95D43Fu, 0xDB08705Eu, 0xBA7F4836u, 0xEFE2EC57u, 0x114400F4u, 0x44D9A495u,
    0xD3AA7024u, 0x8637D445u, 0x789138E6u, 0x2D0C9C87u, 0x4C7BA4EFu, 0x19E6008Eu,
    0xE740EC2Du, 0xB2DD484Cu, 0x4B5D39FAu, 0x1EC09D9Bu, 0xE0667138u, 0xB5FBD559u,
    0xD48CED31u, 0x81114950u, 0x7FB7A5F3u, 0x2A2A0192u, 0xBD59D523u, 0xE8C47142u,
    0x16629DE1u, 0x43FF3980u, 0x228801E8u, 0x7715A589u, 0x89B3492Au, 0xDC2EED4Bu,
    0x6EF3A507u, 0x3B6E0166u, 0xC5C8EDC5u, 0x905549A4u, 0xF12271CCu, 0xA4BFD5ADu,
    0x5A19390Eu, 0x0F849D6Fu, 0x98F749DEu, 0xCD6AEDBFu, 0x33CC011Cu, 0x6651A57Du,
    0x07269D15u, 0x52BB3974u, 0xAC1DD5D7u, 0xF98071B6u, 0x96BA73F4u, 0xC327D795u,
    0x3D813B36u, 0x681C9F57u, 0x096BA73Fu, 0x5CF6035Eu, 0xA250EFFDu, 0xF7CD4B9Cu,
    0x60BE9F2Du, 0x35233B4Cu, 0xCB85D7EFu, 0x9E18738Eu, 0xFF6F4BE6u, 0xAAF2EF87u,
    0x54540324u, 0x01C9A745u, 0xB314EF09u, 0xE6894B68u, 0x182FA7CBu, 0x4DB203AAu,
    0x2CC53BC2u, 0x79589FA3u, 0x87FE7300u, 0xD263D761u, 0x451003D0u, 0x108DA7B1u,
    0xEE2B4B12u, 0xBBB6EF73u, 0xDAC1D71Bu, 0x8F5C737Au, 0x71FA9FD9u, 0x24673BB8u,
    0xDDE74A0Eu, 0x887AEE6Fu, 0x76DC02CCu, 0x2341A6ADu, 0x42369EC5u, 0x17AB3AA4u,
    0xE90DD607u, 0xBC907266u, 0x2BE3A6D7u, 0x7E7E02B6u, 0x80D8EE15u, 0xD5454A74u,
    0xB432721Cu, 0xE1AFD67Du, 0x1F093ADEu, 0x4A949EBFu, 0xF849D6F3u, 0xADD47292u,
    0x53729E31u, 0x06EF3A50u, 0x67980238u, 0x3205A659u, 0xCCA34AFAu, 0x993EEE9Bu,
    0x0E4D3A2Au, 0x5BD09E4Bu, 0xA57672E8u, 0xF0EBD689u, 0x919CEEE1u, 0xC4014A80u,
    0x3AA7A623u, 0x6F3A0242u, 0xE4D3A2A7u, 0xB14E06C6u, 0x4FE8EA65u, 0x1A754E04u,
    0x7B02766Cu, 0x2E9FD20Du, 0xD0393EAEu, 0x85A49ACFu, 0x12D74E7Eu, 0x474AEA1Fu,
    0xB9EC06BCu, 0xEC71A2DDu, 0x8D069AB5u, 0xD89B3ED4u, 0x263DD277u, 0x73A07616u,
    0xC17D3E5Au, 0x94E09A3Bu, 0x6A467698u, 0x3FDBD2F9u, 0x5EACEA91u, 0x0B314EF0u,
    0xF597A253u, 0xA00A0632u, 0x3779D283u, 0x62E476E2u, 0x9C429A41u, 0xC9DF3E20u,
    0xA8A80648u, 0xFD35A229u, 0x03934E8Au, 0x560EEAEBu, 0xAF8E9B5Du, 0xFA133F3Cu,
    0x04B5D39Fu, 0x512877FEu, 0x305F4F96u, 0x65C2EBF7u, 0x9B640754u, 0xCEF9A335u,
    0x598A7784u, 0x0C17D3E5u, 0xF2B13F46u, 0xA72C9B27u, 0xC65BA34Fu, 0x93C6072Eu,
    0x6D60EB8Du, 0x38FD4FECu, 0x8A2007A0u, 0xDFBDA3C1u, 0x211B4F62u, 0x7486EB03u,
    0x15F1D36Bu, 0x406C770Au, 0xBECA9BA9u, 0xEB573FC8u, 0x7C24EB79u, 0x29B94F18u,
    0xD71FA3BBu, 0x828207DAu, 0xE3F53FB2u, 0xB6689BD3u, 0x48CE7770u, 0x1D53D311u,
    0x7269D153u, 0x27F47532u, 0xD9529991u, 0x8CCF3DF0u, 0xEDB80598u, 0xB825A1F9u,
    0x46834D5Au, 0x131EE93Bu, 0x846D3D8Au, 0xD1F099EBu, 0x2F567548u, 0x7ACBD129u,
    0x1BBCE941u, 0x4E214D20u, 0xB087A183u, 0xE51A05E2u, 0x57C74DAEu, 0x025AE9CFu,
    0xFCFC056Cu, 0xA961A10Du, 0xC8169965u, 0x9D8B3D04u, 0x632DD1A7u, 0x36B075C6u,
    0xA1C3A177u, 0xF45E0516u, 0x0AF8E9B5u, 0x5F654DD4u, 0x3E1275BCu, 0x6B8FD1DDu,
    0x95293D7Eu, 0xC0B4991Fu, 0x3934E8A9u, 0x6CA94CC8u, 0x920FA06Bu, 0xC792040Au,
    0xA6E53C62u, 0xF3789803u, 0x0DDE74A0u, 0x5843D0C1u, 0xCF300470u, 0x9AADA011u,
    0x640B4CB2u, 0x3196E8D3u, 0x50E1D0BBu, 0x057C74DAu, 0xFBDA9879u, 0xAE473C18u,
    0x1C9A7454u, 0x4907D035u, 0xB7A13C96u, 0xE23C98F7u, 0x834BA09Fu, 0xD6D604FEu,
    0x2870E85Du, 0x7DED4C3Cu, 0xEA9E988Du, 0xBF033CECu, 0x41A5D04Fu, 0x1438742Eu,
    0x754F4C46u, 0x20D2E827u, 0xDE740484u, 0x8BE9A0E5u,
};
inline uint32_t crcInputTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kInputTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashIslandMix(const void* data, size_t n, uint32_t seed = 0x30B482B2u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x125289FFu; k = (k << 12) | (k >> 20); k *= 0x19910165u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xF1D4CD7Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x125289FFu; t = (t << 12) | (t >> 20); t *= 0x19910165u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EntrySinkPacked: ring of formatted log records; oldest overwritten when full.
class EntrySinkPacked {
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

// PixelSink: ring of formatted log records; oldest overwritten when full.
class PixelSink {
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

// FrameSinkStable: ring of formatted log records; oldest overwritten when full.
class FrameSinkStable {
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
    uint32_t pageSize() const { return 65536; }
    ~PixelMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// FenceSinkFast: ring of formatted log records; oldest overwritten when full.
class FenceSinkFast {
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

// NodeMappingPacked: read-only file mapping; falls back to a heap copy when the OS refuses.
class NodeMappingPacked {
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
    ~NodeMappingPacked() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashNodeMix(const void* data, size_t n, uint32_t seed = 0x0EB41A63u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x5C4D83D1u; k = (k << 15) | (k >> 17); k *= 0xF8950309u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x2725EF9Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x5C4D83D1u; t = (t << 15) | (t >> 17); t *= 0xF8950309u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// VoiceMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class VoiceMapping {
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
    ~VoiceMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashLaneMixSparse(const void* data, size_t n, uint32_t seed = 0x141C0087u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x5E4B46E3u; k = (k << 15) | (k >> 17); k *= 0x3EF3FD25u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x44B729F4u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x5E4B46E3u; t = (t << 15) | (t >> 17); t *= 0x3EF3FD25u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashShardMixFast(const void* data, size_t n, uint32_t seed = 0xF26F6BF8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8B7A2321u; k = (k << 12) | (k >> 20); k *= 0x70E896ADu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x855CF338u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8B7A2321u; t = (t << 12) | (t >> 20); t *= 0x70E896ADu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// InputMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class InputMapping {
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
    ~InputMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashFrameMixShared(const void* data, size_t n, uint32_t seed = 0xD5105CCCu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x930C0E61u; k = (k << 15) | (k >> 17); k *= 0xDEBC1535u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xE3C570D6u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x930C0E61u; t = (t << 15) | (t >> 17); t *= 0xDEBC1535u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashEntryMix(const void* data, size_t n, uint32_t seed = 0x2A3D9133u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB2283E3Bu; k = (k << 16) | (k >> 16); k *= 0x66E9755Fu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xD0E41863u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB2283E3Bu; t = (t << 16) | (t >> 16); t *= 0x66E9755Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// GlyphTableSparse: reflected CRC table for polynomial 0x8F3D30FF.
static const uint32_t kGlyphTableSparse[256] = {
    0x00000000u, 0x03228EA2u, 0x06451D44u, 0x056793E6u, 0x0C8A3A88u, 0x0FA8B42Au,
    0x0ACF27CCu, 0x09EDA96Eu, 0x19147510u, 0x1A36FBB2u, 0x1F516854u, 0x1C73E6F6u,
    0x159E4F98u, 0x16BCC13Au, 0x13DB52DCu, 0x10F9DC7Eu, 0x3228EA20u, 0x310A6482u,
    0x346DF764u, 0x374F79C6u, 0x3EA2D0A8u, 0x3D805E0Au, 0x38E7CDECu, 0x3BC5434Eu,
    0x2B3C9F30u, 0x281E1192u, 0x2D798274u, 0x2E5B0CD6u, 0x27B6A5B8u, 0x24942B1Au,
    0x21F3B8FCu, 0x22D1365Eu, 0x6451D440u, 0x67735AE2u, 0x6214C904u, 0x613647A6u,
    0x68DBEEC8u, 0x6BF9606Au, 0x6E9EF38Cu, 0x6DBC7D2Eu, 0x7D45A150u, 0x7E672FF2u,
    0x7B00BC14u, 0x782232B6u, 0x71CF9BD8u, 0x72ED157Au, 0x778A869Cu, 0x74A8083Eu,
    0x56793E60u, 0x555BB0C2u, 0x503C2324u, 0x531EAD86u, 0x5AF304E8u, 0x59D18A4Au,
    0x5CB619ACu, 0x5F94970Eu, 0x4F6D4B70u, 0x4C4FC5D2u, 0x49285634u, 0x4A0AD896u,
    0x43E771F8u, 0x40C5FF5Au, 0x45A26CBCu, 0x4680E21Eu, 0xC8A3A880u, 0xCB812622u,
    0xCEE6B5C4u, 0xCDC43B66u, 0xC4299208u, 0xC70B1CAAu, 0xC26C8F4Cu, 0xC14E01EEu,
    0xD1B7DD90u, 0xD2955332u, 0xD7F2C0D4u, 0xD4D04E76u, 0xDD3DE718u, 0xDE1F69BAu,
    0xDB78FA5Cu, 0xD85A74FEu, 0xFA8B42A0u, 0xF9A9CC02u, 0xFCCE5FE4u, 0xFFECD146u,
    0xF6017828u, 0xF523F68Au, 0xF044656Cu, 0xF366EBCEu, 0xE39F37B0u, 0xE0BDB912u,
    0xE5DA2AF4u, 0xE6F8A456u, 0xEF150D38u, 0xEC37839Au, 0xE950107Cu, 0xEA729EDEu,
    0xACF27CC0u, 0xAFD0F262u, 0xAAB76184u, 0xA995EF26u, 0xA0784648u, 0xA35AC8EAu,
    0xA63D5B0Cu, 0xA51FD5AEu, 0xB5E609D0u, 0xB6C48772u, 0xB3A31494u, 0xB0819A36u,
    0xB96C3358u, 0xBA4EBDFAu, 0xBF292E1Cu, 0xBC0BA0BEu, 0x9EDA96E0u, 0x9DF81842u,
    0x989F8BA4u, 0x9BBD0506u, 0x9250AC68u, 0x917222CAu, 0x9415B12Cu, 0x97373F8Eu,
    0x87CEE3F0u, 0x84EC6D52u, 0x818BFEB4u, 0x82A97016u, 0x8B44D978u, 0x886657DAu,
    0x8D01C43Cu, 0x8E234A9Eu, 0x8F3D30FFu, 0x8C1FBE5Du, 0x89782DBBu, 0x8A5AA319u,
    0x83B70A77u, 0x809584D5u, 0x85F21733u, 0x86D09991u, 0x962945EFu, 0x950BCB4Du,
    0x906C58ABu, 0x934ED609u, 0x9AA37F67u, 0x9981F1C5u, 0x9CE66223u, 0x9FC4EC81u,
    0xBD15DADFu, 0xBE37547Du, 0xBB50C79Bu, 0xB8724939u, 0xB19FE057u, 0xB2BD6EF5u,
    0xB7DAFD13u, 0xB4F873B1u, 0xA401AFCFu, 0xA723216Du, 0xA244B28Bu, 0xA1663C29u,
    0xA88B9547u, 0xABA91BE5u, 0xAECE8803u, 0xADEC06A1u, 0xEB6CE4BFu, 0xE84E6A1Du,
    0xED29F9FBu, 0xEE0B7759u, 0xE7E6DE37u, 0xE4C45095u, 0xE1A3C373u, 0xE2814DD1u,
    0xF27891AFu, 0xF15A1F0Du, 0xF43D8CEBu, 0xF71F0249u, 0xFEF2AB27u, 0xFDD02585u,
    0xF8B7B663u, 0xFB9538C1u, 0xD9440E9Fu, 0xDA66803Du, 0xDF0113DBu, 0xDC239D79u,
    0xD5CE3417u, 0xD6ECBAB5u, 0xD38B2953u, 0xD0A9A7F1u, 0xC0507B8Fu, 0xC372F52Du,
    0xC61566CBu, 0xC537E869u, 0xCCDA4107u, 0xCFF8CFA5u, 0xCA9F5C43u, 0xC9BDD2E1u,
    0x479E987Fu, 0x44BC16DDu, 0x41DB853Bu, 0x42F90B99u, 0x4B14A2F7u, 0x48362C55u,
    0x4D51BFB3u, 0x4E733111u, 0x5E8AED6Fu, 0x5DA863CDu, 0x58CFF02Bu, 0x5BED7E89u,
    0x5200D7E7u, 0x51225945u, 0x5445CAA3u, 0x57674401u, 0x75B6725Fu, 0x7694FCFDu,
    0x73F36F1Bu, 0x70D1E1B9u, 0x793C48D7u, 0x7A1EC675u, 0x7F795593u, 0x7C5BDB31u,
    0x6CA2074Fu, 0x6F8089EDu, 0x6AE71A0Bu, 0x69C594A9u, 0x60283DC7u, 0x630AB365u,
    0x666D2083u, 0x654FAE21u, 0x23CF4C3Fu, 0x20EDC29Du, 0x258A517Bu, 0x26A8DFD9u,
    0x2F4576B7u, 0x2C67F815u, 0x29006BF3u, 0x2A22E551u, 0x3ADB392Fu, 0x39F9B78Du,
    0x3C9E246Bu, 0x3FBCAAC9u, 0x365103A7u, 0x35738D05u, 0x30141EE3u, 0x33369041u,
    0x11E7A61Fu, 0x12C528BDu, 0x17A2BB5Bu, 0x148035F9u, 0x1D6D9C97u, 0x1E4F1235u,
    0x1B2881D3u, 0x180A0F71u, 0x08F3D30Fu, 0x0BD15DADu, 0x0EB6CE4Bu, 0x0D9440E9u,
    0x0479E987u, 0x075B6725u, 0x023CF4C3u, 0x011E7A61u,
};
inline uint32_t crcGlyphTableSparse(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kGlyphTableSparse[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// CursorSinkShared: ring of formatted log records; oldest overwritten when full.
class CursorSinkShared {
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

// BatchSinkOrdered: ring of formatted log records; oldest overwritten when full.
class BatchSinkOrdered {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashGlyphMixDense(const void* data, size_t n, uint32_t seed = 0x30EE0829u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x4AF771BDu; k = (k << 11) | (k >> 21); k *= 0x65205445u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x2CB1CE70u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x4AF771BDu; t = (t << 11) | (t >> 21); t *= 0x65205445u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class AnchorKind : uint16_t {
    Queued = 0,
    Late = 2,
    Shared = 3,
    Acked = 6,
    Retired = 4,
    Predicted = 5,
    Awake = 7,
    Muted = 28,
    Evicted = 16,
    Trigger = 36,
    Sleeping = 20,
    Duplicate = 11,
    Static = 12,
    Unique = 13,
    Locked = 56,
    Resolved = 30,
    Kinematic = 32,
    Ordered = 17,
    Occluded = 18,
    Faded = 19,
    Sequenced = 40,
    Reliable = 84,
    Open = 88,
    Closed = 92,
    Unreliable = 24,
    Clean = 100,
    Corrected = 104,
    Staged = 27,
    Authoritative = 57,
    Sensor = 116,
    Visible = 60
};
inline const char* toString(AnchorKind v) {
    switch (v) {
        case AnchorKind::Queued: return "Queued";
        case AnchorKind::Late: return "Late";
        case AnchorKind::Shared: return "Shared";
        case AnchorKind::Acked: return "Acked";
        case AnchorKind::Retired: return "Retired";
        case AnchorKind::Predicted: return "Predicted";
        case AnchorKind::Awake: return "Awake";
        case AnchorKind::Muted: return "Muted";
        case AnchorKind::Evicted: return "Evicted";
        case AnchorKind::Trigger: return "Trigger";
        case AnchorKind::Sleeping: return "Sleeping";
        case AnchorKind::Duplicate: return "Duplicate";
        case AnchorKind::Static: return "Static";
        case AnchorKind::Unique: return "Unique";
        case AnchorKind::Locked: return "Locked";
        case AnchorKind::Resolved: return "Resolved";
        case AnchorKind::Kinematic: return "Kinematic";
        case AnchorKind::Ordered: return "Ordered";
        case AnchorKind::Occluded: return "Occluded";
        case AnchorKind::Faded: return "Faded";
        case AnchorKind::Sequenced: return "Sequenced";
        case AnchorKind::Reliable: return "Reliable";
        case AnchorKind::Open: return "Open";
        case AnchorKind::Closed: return "Closed";
        case AnchorKind::Unreliable: return "Unreliable";
        case AnchorKind::Clean: return "Clean";
        case AnchorKind::Corrected: return "Corrected";
        case AnchorKind::Staged: return "Staged";
        case AnchorKind::Authoritative: return "Authoritative";
        case AnchorKind::Sensor: return "Sensor";
        case AnchorKind::Visible: return "Visible";
    }
    return "?";
}

enum class BatchModeSparse : uint16_t {
    Kinematic = 0,
    Evicted = 1,
    Shared = 2,
    Faded = 3,
    Queued = 8,
    Stalled = 10,
    Sleeping = 6,
    Late = 28,
    Ducked = 32,
    Corrected = 18,
    Dynamic = 20,
    Clean = 11,
    Static = 12,
    Duplicate = 13,
    Resolved = 14,
    Streaming = 30,
    Trigger = 64,
    Acked = 68,
    Unreliable = 19,
    Resident = 76,
    Ordered = 21,
    Sequenced = 42
};
inline const char* toString(BatchModeSparse v) {
    switch (v) {
        case BatchModeSparse::Kinematic: return "Kinematic";
        case BatchModeSparse::Evicted: return "Evicted";
        case BatchModeSparse::Shared: return "Shared";
        case BatchModeSparse::Faded: return "Faded";
        case BatchModeSparse::Queued: return "Queued";
        case BatchModeSparse::Stalled: return "Stalled";
        case BatchModeSparse::Sleeping: return "Sleeping";
        case BatchModeSparse::Late: return "Late";
        case BatchModeSparse::Ducked: return "Ducked";
        case BatchModeSparse::Corrected: return "Corrected";
        case BatchModeSparse::Dynamic: return "Dynamic";
        case BatchModeSparse::Clean: return "Clean";
        case BatchModeSparse::Static: return "Static";
        case BatchModeSparse::Duplicate: return "Duplicate";
        case BatchModeSparse::Resolved: return "Resolved";
        case BatchModeSparse::Streaming: return "Streaming";
        case BatchModeSparse::Trigger: return "Trigger";
        case BatchModeSparse::Acked: return "Acked";
        case BatchModeSparse::Unreliable: return "Unreliable";
        case BatchModeSparse::Resident: return "Resident";
        case BatchModeSparse::Ordered: return "Ordered";
        case BatchModeSparse::Sequenced: return "Sequenced";
    }
    return "?";
}

// BatchSinkMt: ring of formatted log records; oldest overwritten when full.
class BatchSinkMt {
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

// ChannelMappingSparse: read-only file mapping; falls back to a heap copy when the OS refuses.
class ChannelMappingSparse {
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
    ~ChannelMappingSparse() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashHandleMix(const void* data, size_t n, uint32_t seed = 0x492D940Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB0B116B7u; k = (k << 11) | (k >> 21); k *= 0x2CF8E46Bu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xE28A7597u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB0B116B7u; t = (t << 11) | (t >> 21); t *= 0x2CF8E46Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// IslandSinkDense: ring of formatted log records; oldest overwritten when full.
class IslandSinkDense {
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

inline uint32_t hashPixelMix(const void* data, size_t n, uint32_t seed = 0xEC0C13C1u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x709338D1u; k = (k << 11) | (k >> 21); k *= 0x94C18267u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x8A1597A4u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x709338D1u; t = (t << 11) | (t >> 21); t *= 0x94C18267u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChunkSink: ring of formatted log records; oldest overwritten when full.
class ChunkSink {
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

// NodeTableShared: reflected CRC table for polynomial 0x49DBABAB.
static const uint32_t kNodeTableShared[256] = {
    0x00000000u, 0x681F1D3Du, 0x43896D2Du, 0x2B967010u, 0x14A58D0Du, 0x7CBA9030u,
    0x572CE020u, 0x3F33FD1Du, 0x294B1A1Au, 0x41540727u, 0x6AC27737u, 0x02DD6A0Au,
    0x3DEE9717u, 0x55F18A2Au, 0x7E67FA3Au, 0x1678E707u, 0x52963434u, 0x3A892909u,
    0x111F5919u, 0x79004424u, 0x4633B939u, 0x2E2CA404u, 0x05BAD414u, 0x6DA5C929u,
    0x7BDD2E2Eu, 0x13C23313u, 0x38544303u, 0x504B5E3Eu, 0x6F78A323u, 0x0767BE1Eu,
    0x2CF1CE0Eu, 0x44EED333u, 0x369B3F3Fu, 0x5E842202u, 0x75125212u, 0x1D0D4F2Fu,
    0x223EB232u, 0x4A21AF0Fu, 0x61B7DF1Fu, 0x09A8C222u, 0x1FD02525u, 0x77CF3818u,
    0x5C594808u, 0x34465535u, 0x0B75A828u, 0x636AB515u, 0x48FCC505u, 0x20E3D838u,
    0x640D0B0Bu, 0x0C121636u, 0x27846626u, 0x4F9B7B1Bu, 0x70A88606u, 0x18B79B3Bu,
    0x3321EB2Bu, 0x5B3EF616u, 0x4D461111u, 0x25590C2Cu, 0x0ECF7C3Cu, 0x66D06101u,
    0x59E39C1Cu, 0x31FC8121u, 0x1A6AF131u, 0x7275EC0Cu, 0x6D367E7Eu, 0x05296343u,
    0x2EBF1353u, 0x46A00E6Eu, 0x7993F373u, 0x118CEE4Eu, 0x3A1A9E5Eu, 0x52058363u,
    0x447D6464u, 0x2C627959u, 0x07F40949u, 0x6FEB1474u, 0x50D8E969u, 0x38C7F454u,
    0x13518444u, 0x7B4E9979u, 0x3FA04A4Au, 0x57BF5777u, 0x7C292767u, 0x14363A5Au,
    0x2B05C747u, 0x431ADA7Au, 0x688CAA6Au, 0x0093B757u, 0x16EB5050u, 0x7EF44D6Du,
    0x55623D7Du, 0x3D7D2040u, 0x024EDD5Du, 0x6A51C060u, 0x41C7B070u, 0x29D8AD4Du,
    0x5BAD4141u, 0x33B25C7Cu, 0x18242C6Cu, 0x703B3151u, 0x4F08CC4Cu, 0x2717D171u,
    0x0C81A161u, 0x649EBC5Cu, 0x72E65B5Bu, 0x1AF94666u, 0x316F3676u, 0x59702B4Bu,
    0x6643D656u, 0x0E5CCB6Bu, 0x25CABB7Bu, 0x4DD5A646u, 0x093B7575u, 0x61246848u,
    0x4AB21858u, 0x22AD0565u, 0x1D9EF878u, 0x7581E545u, 0x5E179555u, 0x36088868u,
    0x20706F6Fu, 0x486F7252u, 0x63F90242u, 0x0BE61F7Fu, 0x34D5E262u, 0x5CCAFF5Fu,
    0x775C8F4Fu, 0x1F439272u, 0x49DBABABu, 0x21C4B696u, 0x0A52C686u, 0x624DDBBBu,
    0x5D7E26A6u, 0x35613B9Bu, 0x1EF74B8Bu, 0x76E856B6u, 0x6090B1B1u, 0x088FAC8Cu,
    0x2319DC9Cu, 0x4B06C1A1u, 0x74353CBCu, 0x1C2A2181u, 0x37BC5191u, 0x5FA34CACu,
    0x1B4D9F9Fu, 0x735282A2u, 0x58C4F2B2u, 0x30DBEF8Fu, 0x0FE81292u, 0x67F70FAFu,
    0x4C617FBFu, 0x247E6282u, 0x32068585u, 0x5A1998B8u, 0x718FE8A8u, 0x1990F595u,
    0x26A30888u, 0x4EBC15B5u, 0x652A65A5u, 0x0D357898u, 0x7F409494u, 0x175F89A9u,
    0x3CC9F9B9u, 0x54D6E484u, 0x6BE51999u, 0x03FA04A4u, 0x286C74B4u, 0x40736989u,
    0x560B8E8Eu, 0x3E1493B3u, 0x1582E3A3u, 0x7D9DFE9Eu, 0x42AE0383u, 0x2AB11EBEu,
    0x01276EAEu, 0x69387393u, 0x2DD6A0A0u, 0x45C9BD9Du, 0x6E5FCD8Du, 0x0640D0B0u,
    0x39732DADu, 0x516C3090u, 0x7AFA4080u, 0x12E55DBDu, 0x049DBABAu, 0x6C82A787u,
    0x4714D797u, 0x2F0BCAAAu, 0x103837B7u, 0x78272A8Au, 0x53B15A9Au, 0x3BAE47A7u,
    0x24EDD5D5u, 0x4CF2C8E8u, 0x6764B8F8u, 0x0F7BA5C5u, 0x304858D8u, 0x585745E5u,
    0x73C135F5u, 0x1BDE28C8u, 0x0DA6CFCFu, 0x65B9D2F2u, 0x4E2FA2E2u, 0x2630BFDFu,
    0x190342C2u, 0x711C5FFFu, 0x5A8A2FEFu, 0x329532D2u, 0x767BE1E1u, 0x1E64FCDCu,
    0x35F28CCCu, 0x5DED91F1u, 0x62DE6CECu, 0x0AC171D1u, 0x215701C1u, 0x49481CFCu,
    0x5F30FBFBu, 0x372FE6C6u, 0x1CB996D6u, 0x74A68BEBu, 0x4B9576F6u, 0x238A6BCBu,
    0x081C1BDBu, 0x600306E6u, 0x1276EAEAu, 0x7A69F7D7u, 0x51FF87C7u, 0x39E09AFAu,
    0x06D367E7u, 0x6ECC7ADAu, 0x455A0ACAu, 0x2D4517F7u, 0x3B3DF0F0u, 0x5322EDCDu,
    0x78B49DDDu, 0x10AB80E0u, 0x2F987DFDu, 0x478760C0u, 0x6C1110D0u, 0x040E0DEDu,
    0x40E0DEDEu, 0x28FFC3E3u, 0x0369B3F3u, 0x6B76AECEu, 0x544553D3u, 0x3C5A4EEEu,
    0x17CC3EFEu, 0x7FD323C3u, 0x69ABC4C4u, 0x01B4D9F9u, 0x2A22A9E9u, 0x423DB4D4u,
    0x7D0E49C9u, 0x151154F4u, 0x3E8724E4u, 0x569839D9u,
};
inline uint32_t crcNodeTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kNodeTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::platform
