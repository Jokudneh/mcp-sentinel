// src/platform/posix/voice_registry_0020.h
// ath engine 41.30-beta -- platform/posix
#pragma once
#include <cstdlib>
#include <utility>
#include <thread>
#include <condition_variable>
#include <cstring>
#include <functional>
#include <new>

namespace ath::platform {

static constexpr const char* kBuild_0020 = "41.30-beta";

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
    uint32_t pageSize() const { return 4096; }
    ~InputMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// TokenSink: ring of formatted log records; oldest overwritten when full.
class TokenSink {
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

// BatchMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class BatchMapping {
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
    ~BatchMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// ReplicaSinkLite: ring of formatted log records; oldest overwritten when full.
class ReplicaSinkLite {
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

// EntryMappingLocal: read-only file mapping; falls back to a heap copy when the OS refuses.
class EntryMappingLocal {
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
    ~EntryMappingLocal() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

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

inline uint32_t hashBucketMixStable(const void* data, size_t n, uint32_t seed = 0xCE244496u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x90B5D061u; k = (k << 13) | (k >> 19); k *= 0x0EF4BD9Fu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x139FE8BAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x90B5D061u; t = (t << 13) | (t >> 19); t *= 0x0EF4BD9Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashAnchorMixMt(const void* data, size_t n, uint32_t seed = 0xC634D7CCu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA333DEADu; k = (k << 12) | (k >> 20); k *= 0x3B12F675u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x69335204u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA333DEADu; t = (t << 12) | (t >> 20); t *= 0x3B12F675u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TicketVecLocal: 3-component vector helpers.
struct TicketVecLocal { float x, y, z; };
inline TicketVecLocal operator+(TicketVecLocal a, TicketVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TicketVecLocal operator-(TicketVecLocal a, TicketVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TicketVecLocal operator*(TicketVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TicketVecLocal a, TicketVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TicketVecLocal cross(TicketVecLocal a, TicketVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TicketVecLocal a) { return std::sqrt(dot(a, a)); }
inline TicketVecLocal normalize(TicketVecLocal a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : TicketVecLocal{0, 0, 0}; }
inline TicketVecLocal lerp(TicketVecLocal a, TicketVecLocal b, float t) { return a + (b - a) * t; }

inline uint32_t hashVoiceMixFast(const void* data, size_t n, uint32_t seed = 0x79E3C6E6u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x06543D03u; k = (k << 16) | (k >> 16); k *= 0x2C5AEEF7u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x84825DCEu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x06543D03u; t = (t << 16) | (t >> 16); t *= 0x2C5AEEF7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ShardSinkStable: ring of formatted log records; oldest overwritten when full.
class ShardSinkStable {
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

// HandleSinkShared: ring of formatted log records; oldest overwritten when full.
class HandleSinkShared {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// BucketSink: ring of formatted log records; oldest overwritten when full.
class BucketSink {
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

// TileTable: reflected CRC table for polynomial 0x8A57D35D.
static const uint32_t kTileTable[256] = {
    0x00000000u, 0xEA868055u, 0xC1A2A611u, 0x2B242644u, 0x97EAEA99u, 0x7D6C6ACCu,
    0x56484C88u, 0xBCCECCDDu, 0x3B7A7389u, 0xD1FCF3DCu, 0xFAD8D598u, 0x105E55CDu,
    0xAC909910u, 0x46161945u, 0x6D323F01u, 0x87B4BF54u, 0x76F4E712u, 0x9C726747u,
    0xB7564103u, 0x5DD0C156u, 0xE11E0D8Bu, 0x0B988DDEu, 0x20BCAB9Au, 0xCA3A2BCFu,
    0x4D8E949Bu, 0xA70814CEu, 0x8C2C328Au, 0x66AAB2DFu, 0xDA647E02u, 0x30E2FE57u,
    0x1BC6D813u, 0xF1405846u, 0xEDE9CE24u, 0x076F4E71u, 0x2C4B6835u, 0xC6CDE860u,
    0x7A0324BDu, 0x9085A4E8u, 0xBBA182ACu, 0x512702F9u, 0xD693BDADu, 0x3C153DF8u,
    0x17311BBCu, 0xFDB79BE9u, 0x41795734u, 0xABFFD761u, 0x80DBF125u, 0x6A5D7170u,
    0x9B1D2936u, 0x719BA963u, 0x5ABF8F27u, 0xB0390F72u, 0x0CF7C3AFu, 0xE67143FAu,
    0xCD5565BEu, 0x27D3E5EBu, 0xA0675ABFu, 0x4AE1DAEAu, 0x61C5FCAEu, 0x8B437CFBu,
    0x378DB026u, 0xDD0B3073u, 0xF62F1637u, 0x1CA99662u, 0xCF7C3AF3u, 0x25FABAA6u,
    0x0EDE9CE2u, 0xE4581CB7u, 0x5896D06Au, 0xB210503Fu, 0x9934767Bu, 0x73B2F62Eu,
    0xF406497Au, 0x1E80C92Fu, 0x35A4EF6Bu, 0xDF226F3Eu, 0x63ECA3E3u, 0x896A23B6u,
    0xA24E05F2u, 0x48C885A7u, 0xB988DDE1u, 0x530E5DB4u, 0x782A7BF0u, 0x92ACFBA5u,
    0x2E623778u, 0xC4E4B72Du, 0xEFC09169u, 0x0546113Cu, 0x82F2AE68u, 0x68742E3Du,
    0x43500879u, 0xA9D6882Cu, 0x151844F1u, 0xFF9EC4A4u, 0xD4BAE2E0u, 0x3E3C62B5u,
    0x2295F4D7u, 0xC8137482u, 0xE33752C6u, 0x09B1D293u, 0xB57F1E4Eu, 0x5FF99E1Bu,
    0x74DDB85Fu, 0x9E5B380Au, 0x19EF875Eu, 0xF369070Bu, 0xD84D214Fu, 0x32CBA11Au,
    0x8E056DC7u, 0x6483ED92u, 0x4FA7CBD6u, 0xA5214B83u, 0x546113C5u, 0xBEE79390u,
    0x95C3B5D4u, 0x7F453581u, 0xC38BF95Cu, 0x290D7909u, 0x02295F4Du, 0xE8AFDF18u,
    0x6F1B604Cu, 0x859DE019u, 0xAEB9C65Du, 0x443F4608u, 0xF8F18AD5u, 0x12770A80u,
    0x39532CC4u, 0xD3D5AC91u, 0x8A57D35Du, 0x60D15308u, 0x4BF5754Cu, 0xA173F519u,
    0x1DBD39C4u, 0xF73BB991u, 0xDC1F9FD5u, 0x36991F80u, 0xB12DA0D4u, 0x5BAB2081u,
    0x708F06C5u, 0x9A098690u, 0x26C74A4Du, 0xCC41CA18u, 0xE765EC5Cu, 0x0DE36C09u,
    0xFCA3344Fu, 0x1625B41Au, 0x3D01925Eu, 0xD787120Bu, 0x6B49DED6u, 0x81CF5E83u,
    0xAAEB78C7u, 0x406DF892u, 0xC7D947C6u, 0x2D5FC793u, 0x067BE1D7u, 0xECFD6182u,
    0x5033AD5Fu, 0xBAB52D0Au, 0x91910B4Eu, 0x7B178B1Bu, 0x67BE1D79u, 0x8D389D2Cu,
    0xA61CBB68u, 0x4C9A3B3Du, 0xF054F7E0u, 0x1AD277B5u, 0x31F651F1u, 0xDB70D1A4u,
    0x5CC46EF0u, 0xB642EEA5u, 0x9D66C8E1u, 0x77E048B4u, 0xCB2E8469u, 0x21A8043Cu,
    0x0A8C2278u, 0xE00AA22Du, 0x114AFA6Bu, 0xFBCC7A3Eu, 0xD0E85C7Au, 0x3A6EDC2Fu,
    0x86A010F2u, 0x6C2690A7u, 0x4702B6E3u, 0xAD8436B6u, 0x2A3089E2u, 0xC0B609B7u,
    0xEB922FF3u, 0x0114AFA6u, 0xBDDA637Bu, 0x575CE32Eu, 0x7C78C56Au, 0x96FE453Fu,
    0x452BE9AEu, 0xAFAD69FBu, 0x84894FBFu, 0x6E0FCFEAu, 0xD2C10337u, 0x38478362u,
    0x1363A526u, 0xF9E52573u, 0x7E519A27u, 0x94D71A72u, 0xBFF33C36u, 0x5575BC63u,
    0xE9BB70BEu, 0x033DF0EBu, 0x2819D6AFu, 0xC29F56FAu, 0x33DF0EBCu, 0xD9598EE9u,
    0xF27DA8ADu, 0x18FB28F8u, 0xA435E425u, 0x4EB36470u, 0x65974234u, 0x8F11C261u,
    0x08A57D35u, 0xE223FD60u, 0xC907DB24u, 0x23815B71u, 0x9F4F97ACu, 0x75C917F9u,
    0x5EED31BDu, 0xB46BB1E8u, 0xA8C2278Au, 0x4244A7DFu, 0x6960819Bu, 0x83E601CEu,
    0x3F28CD13u, 0xD5AE4D46u, 0xFE8A6B02u, 0x140CEB57u, 0x93B85403u, 0x793ED456u,
    0x521AF212u, 0xB89C7247u, 0x0452BE9Au, 0xEED43ECFu, 0xC5F0188Bu, 0x2F7698DEu,
    0xDE36C098u, 0x34B040CDu, 0x1F946689u, 0xF512E6DCu, 0x49DC2A01u, 0xA35AAA54u,
    0x887E8C10u, 0x62F80C45u, 0xE54CB311u, 0x0FCA3344u, 0x24EE1500u, 0xCE689555u,
    0x72A65988u, 0x9820D9DDu, 0xB304FF99u, 0x59827FCCu,
};
inline uint32_t crcTileTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTileTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class RegionMode : uint16_t {
    Pending = 0,
    Awake = 1,
    Ready = 2,
    Lost = 3,
    Faded = 8,
    Retired = 5,
    Kinematic = 6,
    Idle = 14,
    Muted = 32,
    Ducked = 9,
    Locked = 40,
    Shared = 11,
    Clean = 12,
    Unique = 13,
    Late = 15,
    Sensor = 60,
    Stalled = 16,
    Predicted = 17,
    Corrected = 72,
    Streaming = 19,
    Unreliable = 80,
    Resolved = 21,
    Open = 88,
    Active = 23,
    Staged = 48,
    None = 50,
    Sleeping = 52,
    Acked = 27,
    Trigger = 112,
    Culled = 116,
    Occluded = 30,
    Looping = 62,
    Authoritative = 64,
    Duplicate = 33
};
inline const char* toString(RegionMode v) {
    switch (v) {
        case RegionMode::Pending: return "Pending";
        case RegionMode::Awake: return "Awake";
        case RegionMode::Ready: return "Ready";
        case RegionMode::Lost: return "Lost";
        case RegionMode::Faded: return "Faded";
        case RegionMode::Retired: return "Retired";
        case RegionMode::Kinematic: return "Kinematic";
        case RegionMode::Idle: return "Idle";
        case RegionMode::Muted: return "Muted";
        case RegionMode::Ducked: return "Ducked";
        case RegionMode::Locked: return "Locked";
        case RegionMode::Shared: return "Shared";
        case RegionMode::Clean: return "Clean";
        case RegionMode::Unique: return "Unique";
        case RegionMode::Late: return "Late";
        case RegionMode::Sensor: return "Sensor";
        case RegionMode::Stalled: return "Stalled";
        case RegionMode::Predicted: return "Predicted";
        case RegionMode::Corrected: return "Corrected";
        case RegionMode::Streaming: return "Streaming";
        case RegionMode::Unreliable: return "Unreliable";
        case RegionMode::Resolved: return "Resolved";
        case RegionMode::Open: return "Open";
        case RegionMode::Active: return "Active";
        case RegionMode::Staged: return "Staged";
        case RegionMode::None: return "None";
        case RegionMode::Sleeping: return "Sleeping";
        case RegionMode::Acked: return "Acked";
        case RegionMode::Trigger: return "Trigger";
        case RegionMode::Culled: return "Culled";
        case RegionMode::Occluded: return "Occluded";
        case RegionMode::Looping: return "Looping";
        case RegionMode::Authoritative: return "Authoritative";
        case RegionMode::Duplicate: return "Duplicate";
    }
    return "?";
}

inline uint32_t hashChunkMix(const void* data, size_t n, uint32_t seed = 0x06EE2721u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x128B18E5u; k = (k << 12) | (k >> 20); k *= 0x7D0475A3u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x7319B61Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x128B18E5u; t = (t << 12) | (t >> 20); t *= 0x7D0475A3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ProbeMappingPacked: read-only file mapping; falls back to a heap copy when the OS refuses.
class ProbeMappingPacked {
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
    ~ProbeMappingPacked() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashContactMixLocal(const void* data, size_t n, uint32_t seed = 0xD59422F8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x80B1AD3Fu; k = (k << 14) | (k >> 18); k *= 0xF6734B4Fu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x15D215CAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x80B1AD3Fu; t = (t << 14) | (t >> 18); t *= 0xF6734B4Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashContactMixOrdered(const void* data, size_t n, uint32_t seed = 0x7E068A3Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB765462Bu; k = (k << 14) | (k >> 18); k *= 0xBDCDCA81u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xDCBEBAF9u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB765462Bu; t = (t << 14) | (t >> 18); t *= 0xBDCDCA81u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashLaneMix(const void* data, size_t n, uint32_t seed = 0x96CFB655u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDF4C371Bu; k = (k << 11) | (k >> 21); k *= 0x700B4213u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xB1BD11CFu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDF4C371Bu; t = (t << 11) | (t >> 21); t *= 0x700B4213u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashEpochMixLite(const void* data, size_t n, uint32_t seed = 0x5269BD57u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB050C5FDu; k = (k << 17) | (k >> 15); k *= 0xA7B8D67Fu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xFAE22934u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB050C5FDu; t = (t << 17) | (t >> 15); t *= 0xA7B8D67Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SlotTable: reflected CRC table for polynomial 0x2367C6BD.
static const uint32_t kSlotTable[256] = {
    0x00000000u, 0x09099F0Du, 0x12133E1Au, 0x1B1AA117u, 0x24267C34u, 0x2D2FE339u,
    0x3635422Eu, 0x3F3CDD23u, 0x0E837513u, 0x078AEA1Eu, 0x1C904B09u, 0x1599D404u,
    0x2AA50927u, 0x23AC962Au, 0x38B6373Du, 0x31BFA830u, 0x1D06EA26u, 0x140F752Bu,
    0x0F15D43Cu, 0x061C4B31u, 0x39209612u, 0x3029091Fu, 0x2B33A808u, 0x223A3705u,
    0x13859F35u, 0x1A8C0038u, 0x0196A12Fu, 0x089F3E22u, 0x37A3E301u, 0x3EAA7C0Cu,
    0x25B0DD1Bu, 0x2CB94216u, 0x3A0DD44Cu, 0x33044B41u, 0x281EEA56u, 0x2117755Bu,
    0x1E2BA878u, 0x17223775u, 0x0C389662u, 0x0531096Fu, 0x348EA15Fu, 0x3D873E52u,
    0x269D9F45u, 0x2F940048u, 0x10A8DD6Bu, 0x19A14266u, 0x02BBE371u, 0x0BB27C7Cu,
    0x270B3E6Au, 0x2E02A167u, 0x35180070u, 0x3C119F7Du, 0x032D425Eu, 0x0A24DD53u,
    0x113E7C44u, 0x1837E349u, 0x29884B79u, 0x2081D474u, 0x3B9B7563u, 0x3292EA6Eu,
    0x0DAE374Du, 0x04A7A840u, 0x1FBD0957u, 0x16B4965Au, 0x32D425E3u, 0x3BDDBAEEu,
    0x20C71BF9u, 0x29CE84F4u, 0x16F259D7u, 0x1FFBC6DAu, 0x04E167CDu, 0x0DE8F8C0u,
    0x3C5750F0u, 0x355ECFFDu, 0x2E446EEAu, 0x274DF1E7u, 0x18712CC4u, 0x1178B3C9u,
    0x0A6212DEu, 0x036B8DD3u, 0x2FD2CFC5u, 0x26DB50C8u, 0x3DC1F1DFu, 0x34C86ED2u,
    0x0BF4B3F1u, 0x02FD2CFCu, 0x19E78DEBu, 0x10EE12E6u, 0x2151BAD6u, 0x285825DBu,
    0x334284CCu, 0x3A4B1BC1u, 0x0577C6E2u, 0x0C7E59EFu, 0x1764F8F8u, 0x1E6D67F5u,
    0x08D9F1AFu, 0x01D06EA2u, 0x1ACACFB5u, 0x13C350B8u, 0x2CFF8D9Bu, 0x25F61296u,
    0x3EECB381u, 0x37E52C8Cu, 0x065A84BCu, 0x0F531BB1u, 0x1449BAA6u, 0x1D4025ABu,
    0x227CF888u, 0x2B756785u, 0x306FC692u, 0x3966599Fu, 0x15DF1B89u, 0x1CD68484u,
    0x07CC2593u, 0x0EC5BA9Eu, 0x31F967BDu, 0x38F0F8B0u, 0x23EA59A7u, 0x2AE3C6AAu,
    0x1B5C6E9Au, 0x1255F197u, 0x094F5080u, 0x0046CF8Du, 0x3F7A12AEu, 0x36738DA3u,
    0x2D692CB4u, 0x2460B3B9u, 0x2367C6BDu, 0x2A6E59B0u, 0x3174F8A7u, 0x387D67AAu,
    0x0741BA89u, 0x0E482584u, 0x15528493u, 0x1C5B1B9Eu, 0x2DE4B3AEu, 0x24ED2CA3u,
    0x3FF78DB4u, 0x36FE12B9u, 0x09C2CF9Au, 0x00CB5097u, 0x1BD1F180u, 0x12D86E8Du,
    0x3E612C9Bu, 0x3768B396u, 0x2C721281u, 0x257B8D8Cu, 0x1A4750AFu, 0x134ECFA2u,
    0x08546EB5u, 0x015DF1B8u, 0x30E25988u, 0x39EBC685u, 0x22F16792u, 0x2BF8F89Fu,
    0x14C425BCu, 0x1DCDBAB1u, 0x06D71BA6u, 0x0FDE84ABu, 0x196A12F1u, 0x10638DFCu,
    0x0B792CEBu, 0x0270B3E6u, 0x3D4C6EC5u, 0x3445F1C8u, 0x2F5F50DFu, 0x2656CFD2u,
    0x17E967E2u, 0x1EE0F8EFu, 0x05FA59F8u, 0x0CF3C6F5u, 0x33CF1BD6u, 0x3AC684DBu,
    0x21DC25CCu, 0x28D5BAC1u, 0x046CF8D7u, 0x0D6567DAu, 0x167FC6CDu, 0x1F7659C0u,
    0x204A84E3u, 0x29431BEEu, 0x3259BAF9u, 0x3B5025F4u, 0x0AEF8DC4u, 0x03E612C9u,
    0x18FCB3DEu, 0x11F52CD3u, 0x2EC9F1F0u, 0x27C06EFDu, 0x3CDACFEAu, 0x35D350E7u,
    0x11B3E35Eu, 0x18BA7C53u, 0x03A0DD44u, 0x0AA94249u, 0x35959F6Au, 0x3C9C0067u,
    0x2786A170u, 0x2E8F3E7Du, 0x1F30964Du, 0x16390940u, 0x0D23A857u, 0x042A375Au,
    0x3B16EA79u, 0x321F7574u, 0x2905D463u, 0x200C4B6Eu, 0x0CB50978u, 0x05BC9675u,
    0x1EA63762u, 0x17AFA86Fu, 0x2893754Cu, 0x219AEA41u, 0x3A804B56u, 0x3389D45Bu,
    0x02367C6Bu, 0x0B3FE366u, 0x10254271u, 0x192CDD7Cu, 0x2610005Fu, 0x2F199F52u,
    0x34033E45u, 0x3D0AA148u, 0x2BBE3712u, 0x22B7A81Fu, 0x39AD0908u, 0x30A49605u,
    0x0F984B26u, 0x0691D42Bu, 0x1D8B753Cu, 0x1482EA31u, 0x253D4201u, 0x2C34DD0Cu,
    0x372E7C1Bu, 0x3E27E316u, 0x011B3E35u, 0x0812A138u, 0x1308002Fu, 0x1A019F22u,
    0x36B8DD34u, 0x3FB14239u, 0x24ABE32Eu, 0x2DA27C23u, 0x129EA100u, 0x1B973E0Du,
    0x008D9F1Au, 0x09840017u, 0x383BA827u, 0x3132372Au, 0x2A28963Du, 0x23210930u,
    0x1C1DD413u, 0x15144B1Eu, 0x0E0EEA09u, 0x07077504u,
};
inline uint32_t crcSlotTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSlotTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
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

// TicketMappingStable: read-only file mapping; falls back to a heap copy when the OS refuses.
class TicketMappingStable {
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
    ~TicketMappingStable() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// RegionVec: 3-component vector helpers.
struct RegionVec { float x, y, z; };
inline RegionVec operator+(RegionVec a, RegionVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVec operator-(RegionVec a, RegionVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVec operator*(RegionVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVec a, RegionVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVec cross(RegionVec a, RegionVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVec a) { return std::sqrt(dot(a, a)); }
inline RegionVec normalize(RegionVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : RegionVec{0, 0, 0}; }
inline RegionVec lerp(RegionVec a, RegionVec b, float t) { return a + (b - a) * t; }

// IslandMappingStable: read-only file mapping; falls back to a heap copy when the OS refuses.
class IslandMappingStable {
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
    ~IslandMappingStable() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// LayerMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class LayerMapping {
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
    ~LayerMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashChannelMixLite(const void* data, size_t n, uint32_t seed = 0xF0E2E01Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9A4704C7u; k = (k << 17) | (k >> 15); k *= 0xFF45C4DBu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xD4BC01FCu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9A4704C7u; t = (t << 17) | (t >> 15); t *= 0xFF45C4DBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class CellModeDense : uint16_t {
    Sleeping = 0,
    Visible = 4,
    OneShot = 5,
    Pending = 3,
    Queued = 8,
    Ducked = 20,
    Corrected = 12,
    Stalled = 28,
    Ready = 9,
    Faded = 10,
    Evicted = 21,
    Duplicate = 44,
    Late = 48,
    Active = 52,
    Trigger = 56,
    Unique = 60,
    None = 32,
    Unreliable = 34,
    Resolved = 18,
    Occluded = 19,
    Resident = 80,
    Sensor = 42,
    Ordered = 88,
    Awake = 23,
    Interpolated = 96,
    Staged = 25
};
inline const char* toString(CellModeDense v) {
    switch (v) {
        case CellModeDense::Sleeping: return "Sleeping";
        case CellModeDense::Visible: return "Visible";
        case CellModeDense::OneShot: return "OneShot";
        case CellModeDense::Pending: return "Pending";
        case CellModeDense::Queued: return "Queued";
        case CellModeDense::Ducked: return "Ducked";
        case CellModeDense::Corrected: return "Corrected";
        case CellModeDense::Stalled: return "Stalled";
        case CellModeDense::Ready: return "Ready";
        case CellModeDense::Faded: return "Faded";
        case CellModeDense::Evicted: return "Evicted";
        case CellModeDense::Duplicate: return "Duplicate";
        case CellModeDense::Late: return "Late";
        case CellModeDense::Active: return "Active";
        case CellModeDense::Trigger: return "Trigger";
        case CellModeDense::Unique: return "Unique";
        case CellModeDense::None: return "None";
        case CellModeDense::Unreliable: return "Unreliable";
        case CellModeDense::Resolved: return "Resolved";
        case CellModeDense::Occluded: return "Occluded";
        case CellModeDense::Resident: return "Resident";
        case CellModeDense::Sensor: return "Sensor";
        case CellModeDense::Ordered: return "Ordered";
        case CellModeDense::Awake: return "Awake";
        case CellModeDense::Interpolated: return "Interpolated";
        case CellModeDense::Staged: return "Staged";
    }
    return "?";
}

// RegionSink: ring of formatted log records; oldest overwritten when full.
class RegionSink {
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

inline uint32_t hashHandleMix(const void* data, size_t n, uint32_t seed = 0x6E2CEA11u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9CB52D8Du; k = (k << 12) | (k >> 20); k *= 0xC578660Fu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x6D24F85Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9CB52D8Du; t = (t << 12) | (t >> 20); t *= 0xC578660Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashReplicaMixPacked(const void* data, size_t n, uint32_t seed = 0x28CBFA2Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x0E66A649u; k = (k << 12) | (k >> 20); k *= 0xB2D086CDu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x58617CF1u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x0E66A649u; t = (t << 12) | (t >> 20); t *= 0xB2D086CDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashRegionMix(const void* data, size_t n, uint32_t seed = 0x5AC4BC7Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9EC2A8DBu; k = (k << 12) | (k >> 20); k *= 0x9707F523u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x3E176D86u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9EC2A8DBu; t = (t << 12) | (t >> 20); t *= 0x9707F523u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EpochSinkOrdered: ring of formatted log records; oldest overwritten when full.
class EpochSinkOrdered {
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

// CursorSinkPacked: ring of formatted log records; oldest overwritten when full.
class CursorSinkPacked {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

} // namespace ath::platform
