// src/platform/win32/channel_writer_00cd.cpp
// ath engine 41.30-beta -- platform/win32
#include <condition_variable>
#include <array>
#include <mutex>
#include <cstddef>
#include <thread>
#include <new>
#include "ath/render/bucket_sampler_00a0.h"

namespace ath::platform {

static constexpr const char* kBuild_00cd = "41.30-beta";

// ReplicaSink: ring of formatted log records; oldest overwritten when full.
class ReplicaSink {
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

inline uint32_t hashTileMixShared(const void* data, size_t n, uint32_t seed = 0xB7972FF2u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x4E8994B5u; k = (k << 13) | (k >> 19); k *= 0xDC751C49u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x122D8568u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x4E8994B5u; t = (t << 13) | (t >> 19); t *= 0xDC751C49u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// RegionSink: ring of formatted log records; oldest overwritten when full.
class RegionSink {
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

// RegionTableFast: reflected CRC table for polynomial 0xD0ABAAE1.
static const uint32_t kRegionTableFast[256] = {
    0x00000000u, 0x275381E3u, 0x4EA703C6u, 0x69F48225u, 0x9D4E078Cu, 0xBA1D866Fu,
    0xD3E9044Au, 0xF4BA85A9u, 0x9BCB5ADBu, 0xBC98DB38u, 0xD56C591Du, 0xF23FD8FEu,
    0x06855D57u, 0x21D6DCB4u, 0x48225E91u, 0x6F71DF72u, 0x96C1E075u, 0xB1926196u,
    0xD866E3B3u, 0xFF356250u, 0x0B8FE7F9u, 0x2CDC661Au, 0x4528E43Fu, 0x627B65DCu,
    0x0D0ABAAEu, 0x2A593B4Du, 0x43ADB968u, 0x64FE388Bu, 0x9044BD22u, 0xB7173CC1u,
    0xDEE3BEE4u, 0xF9B03F07u, 0x8CD49529u, 0xAB8714CAu, 0xC27396EFu, 0xE520170Cu,
    0x119A92A5u, 0x36C91346u, 0x5F3D9163u, 0x786E1080u, 0x171FCFF2u, 0x304C4E11u,
    0x59B8CC34u, 0x7EEB4DD7u, 0x8A51C87Eu, 0xAD02499Du, 0xC4F6CBB8u, 0xE3A54A5Bu,
    0x1A15755Cu, 0x3D46F4BFu, 0x54B2769Au, 0x73E1F779u, 0x875B72D0u, 0xA008F333u,
    0xC9FC7116u, 0xEEAFF0F5u, 0x81DE2F87u, 0xA68DAE64u, 0xCF792C41u, 0xE82AADA2u,
    0x1C90280Bu, 0x3BC3A9E8u, 0x52372BCDu, 0x7564AA2Eu, 0xB8FE7F91u, 0x9FADFE72u,
    0xF6597C57u, 0xD10AFDB4u, 0x25B0781Du, 0x02E3F9FEu, 0x6B177BDBu, 0x4C44FA38u,
    0x2335254Au, 0x0466A4A9u, 0x6D92268Cu, 0x4AC1A76Fu, 0xBE7B22C6u, 0x9928A325u,
    0xF0DC2100u, 0xD78FA0E3u, 0x2E3F9FE4u, 0x096C1E07u, 0x60989C22u, 0x47CB1DC1u,
    0xB3719868u, 0x9422198Bu, 0xFDD69BAEu, 0xDA851A4Du, 0xB5F4C53Fu, 0x92A744DCu,
    0xFB53C6F9u, 0xDC00471Au, 0x28BAC2B3u, 0x0FE94350u, 0x661DC175u, 0x414E4096u,
    0x342AEAB8u, 0x13796B5Bu, 0x7A8DE97Eu, 0x5DDE689Du, 0xA964ED34u, 0x8E376CD7u,
    0xE7C3EEF2u, 0xC0906F11u, 0xAFE1B063u, 0x88B23180u, 0xE146B3A5u, 0xC6153246u,
    0x32AFB7EFu, 0x15FC360Cu, 0x7C08B429u, 0x5B5B35CAu, 0xA2EB0ACDu, 0x85B88B2Eu,
    0xEC4C090Bu, 0xCB1F88E8u, 0x3FA50D41u, 0x18F68CA2u, 0x71020E87u, 0x56518F64u,
    0x39205016u, 0x1E73D1F5u, 0x778753D0u, 0x50D4D233u, 0xA46E579Au, 0x833DD679u,
    0xEAC9545Cu, 0xCD9AD5BFu, 0xD0ABAAE1u, 0xF7F82B02u, 0x9E0CA927u, 0xB95F28C4u,
    0x4DE5AD6Du, 0x6AB62C8Eu, 0x0342AEABu, 0x24112F48u, 0x4B60F03Au, 0x6C3371D9u,
    0x05C7F3FCu, 0x2294721Fu, 0xD62EF7B6u, 0xF17D7655u, 0x9889F470u, 0xBFDA7593u,
    0x466A4A94u, 0x6139CB77u, 0x08CD4952u, 0x2F9EC8B1u, 0xDB244D18u, 0xFC77CCFBu,
    0x95834EDEu, 0xB2D0CF3Du, 0xDDA1104Fu, 0xFAF291ACu, 0x93061389u, 0xB455926Au,
    0x40EF17C3u, 0x67BC9620u, 0x0E481405u, 0x291B95E6u, 0x5C7F3FC8u, 0x7B2CBE2Bu,
    0x12D83C0Eu, 0x358BBDEDu, 0xC1313844u, 0xE662B9A7u, 0x8F963B82u, 0xA8C5BA61u,
    0xC7B46513u, 0xE0E7E4F0u, 0x891366D5u, 0xAE40E736u, 0x5AFA629Fu, 0x7DA9E37Cu,
    0x145D6159u, 0x330EE0BAu, 0xCABEDFBDu, 0xEDED5E5Eu, 0x8419DC7Bu, 0xA34A5D98u,
    0x57F0D831u, 0x70A359D2u, 0x1957DBF7u, 0x3E045A14u, 0x51758566u, 0x76260485u,
    0x1FD286A0u, 0x38810743u, 0xCC3B82EAu, 0xEB680309u, 0x829C812Cu, 0xA5CF00CFu,
    0x6855D570u, 0x4F065493u, 0x26F2D6B6u, 0x01A15755u, 0xF51BD2FCu, 0xD248531Fu,
    0xBBBCD13Au, 0x9CEF50D9u, 0xF39E8FABu, 0xD4CD0E48u, 0xBD398C6Du, 0x9A6A0D8Eu,
    0x6ED08827u, 0x498309C4u, 0x20778BE1u, 0x07240A02u, 0xFE943505u, 0xD9C7B4E6u,
    0xB03336C3u, 0x9760B720u, 0x63DA3289u, 0x4489B36Au, 0x2D7D314Fu, 0x0A2EB0ACu,
    0x655F6FDEu, 0x420CEE3Du, 0x2BF86C18u, 0x0CABEDFBu, 0xF8116852u, 0xDF42E9B1u,
    0xB6B66B94u, 0x91E5EA77u, 0xE4814059u, 0xC3D2C1BAu, 0xAA26439Fu, 0x8D75C27Cu,
    0x79CF47D5u, 0x5E9CC636u, 0x37684413u, 0x103BC5F0u, 0x7F4A1A82u, 0x58199B61u,
    0x31ED1944u, 0x16BE98A7u, 0xE2041D0Eu, 0xC5579CEDu, 0xACA31EC8u, 0x8BF09F2Bu,
    0x7240A02Cu, 0x551321CFu, 0x3CE7A3EAu, 0x1BB42209u, 0xEF0EA7A0u, 0xC85D2643u,
    0xA1A9A466u, 0x86FA2585u, 0xE98BFAF7u, 0xCED87B14u, 0xA72CF931u, 0x807F78D2u,
    0x74C5FD7Bu, 0x53967C98u, 0x3A62FEBDu, 0x1D317F5Eu,
};
inline uint32_t crcRegionTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kRegionTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// GlyphSinkDense: ring of formatted log records; oldest overwritten when full.
class GlyphSinkDense {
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

// TicketMappingSparse: read-only file mapping; falls back to a heap copy when the OS refuses.
class TicketMappingSparse {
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
    ~TicketMappingSparse() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// SpanSinkFast: ring of formatted log records; oldest overwritten when full.
class SpanSinkFast {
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

// ChunkVecEx: 3-component vector helpers.
struct ChunkVecEx { float x, y, z; };
inline ChunkVecEx operator+(ChunkVecEx a, ChunkVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChunkVecEx operator-(ChunkVecEx a, ChunkVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChunkVecEx operator*(ChunkVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChunkVecEx a, ChunkVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChunkVecEx cross(ChunkVecEx a, ChunkVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChunkVecEx a) { return std::sqrt(dot(a, a)); }
inline ChunkVecEx normalize(ChunkVecEx a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ChunkVecEx{0, 0, 0}; }
inline ChunkVecEx lerp(ChunkVecEx a, ChunkVecEx b, float t) { return a + (b - a) * t; }

// TileSinkMt: ring of formatted log records; oldest overwritten when full.
class TileSinkMt {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashIslandMix(const void* data, size_t n, uint32_t seed = 0x20877CDEu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA9F9ADB5u; k = (k << 11) | (k >> 21); k *= 0x02E62329u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x7790DC6Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA9F9ADB5u; t = (t << 11) | (t >> 21); t *= 0x02E62329u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashProbeMixMt(const void* data, size_t n, uint32_t seed = 0xC440AE4Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x1DA08AEDu; k = (k << 12) | (k >> 20); k *= 0x260637D9u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x511C5786u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x1DA08AEDu; t = (t << 12) | (t >> 20); t *= 0x260637D9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChannelVec: 3-component vector helpers.
struct ChannelVec { float x, y, z; };
inline ChannelVec operator+(ChannelVec a, ChannelVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVec operator-(ChannelVec a, ChannelVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVec operator*(ChannelVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVec a, ChannelVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVec cross(ChannelVec a, ChannelVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVec a) { return std::sqrt(dot(a, a)); }
inline ChannelVec normalize(ChannelVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ChannelVec{0, 0, 0}; }
inline ChannelVec lerp(ChannelVec a, ChannelVec b, float t) { return a + (b - a) * t; }

// CursorVecLocal: 3-component vector helpers.
struct CursorVecLocal { float x, y, z; };
inline CursorVecLocal operator+(CursorVecLocal a, CursorVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVecLocal operator-(CursorVecLocal a, CursorVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVecLocal operator*(CursorVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVecLocal a, CursorVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVecLocal cross(CursorVecLocal a, CursorVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVecLocal a) { return std::sqrt(dot(a, a)); }
inline CursorVecLocal normalize(CursorVecLocal a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : CursorVecLocal{0, 0, 0}; }
inline CursorVecLocal lerp(CursorVecLocal a, CursorVecLocal b, float t) { return a + (b - a) * t; }

// PixelSinkLocal: ring of formatted log records; oldest overwritten when full.
class PixelSinkLocal {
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

inline uint32_t hashLayerMix(const void* data, size_t n, uint32_t seed = 0xAF941A89u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xEFBBE8C5u; k = (k << 13) | (k >> 19); k *= 0x7E283A3Bu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xBF377F38u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xEFBBE8C5u; t = (t << 13) | (t >> 19); t *= 0x7E283A3Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PacketTable: reflected CRC table for polynomial 0x38745579.
static const uint32_t kPacketTable[256] = {
    0x00000000u, 0x269BA1C6u, 0x3DDFE97Fu, 0x1B4448B9u, 0x0B57780Du, 0x2DCCD9CBu,
    0x36889172u, 0x101330B4u, 0x16AEF01Au, 0x303551DCu, 0x2B711965u, 0x0DEAB8A3u,
    0x1DF98817u, 0x3B6229D1u, 0x20266168u, 0x06BDC0AEu, 0x2D5DE034u, 0x0BC641F2u,
    0x1082094Bu, 0x3619A88Du, 0x260A9839u, 0x009139FFu, 0x1BD57146u, 0x3D4ED080u,
    0x3BF3102Eu, 0x1D68B1E8u, 0x062CF951u, 0x20B75897u, 0x30A46823u, 0x163FC9E5u,
    0x0D7B815Cu, 0x2BE0209Au, 0x2A536A9Bu, 0x0CC8CB5Du, 0x178C83E4u, 0x31172222u,
    0x21041296u, 0x079FB350u, 0x1CDBFBE9u, 0x3A405A2Fu, 0x3CFD9A81u, 0x1A663B47u,
    0x012273FEu, 0x27B9D238u, 0x37AAE28Cu, 0x1131434Au, 0x0A750BF3u, 0x2CEEAA35u,
    0x070E8AAFu, 0x21952B69u, 0x3AD163D0u, 0x1C4AC216u, 0x0C59F2A2u, 0x2AC25364u,
    0x31861BDDu, 0x171DBA1Bu, 0x11A07AB5u, 0x373BDB73u, 0x2C7F93CAu, 0x0AE4320Cu,
    0x1AF702B8u, 0x3C6CA37Eu, 0x2728EBC7u, 0x01B34A01u, 0x244E7FC5u, 0x02D5DE03u,
    0x199196BAu, 0x3F0A377Cu, 0x2F1907C8u, 0x0982A60Eu, 0x12C6EEB7u, 0x345D4F71u,
    0x32E08FDFu, 0x147B2E19u, 0x0F3F66A0u, 0x29A4C766u, 0x39B7F7D2u, 0x1F2C5614u,
    0x04681EADu, 0x22F3BF6Bu, 0x09139FF1u, 0x2F883E37u, 0x34CC768Eu, 0x1257D748u,
    0x0244E7FCu, 0x24DF463Au, 0x3F9B0E83u, 0x1900AF45u, 0x1FBD6FEBu, 0x3926CE2Du,
    0x22628694u, 0x04F92752u, 0x14EA17E6u, 0x3271B620u, 0x2935FE99u, 0x0FAE5F5Fu,
    0x0E1D155Eu, 0x2886B498u, 0x33C2FC21u, 0x15595DE7u, 0x054A6D53u, 0x23D1CC95u,
    0x3895842Cu, 0x1E0E25EAu, 0x18B3E544u, 0x3E284482u, 0x256C0C3Bu, 0x03F7ADFDu,
    0x13E49D49u, 0x357F3C8Fu, 0x2E3B7436u, 0x08A0D5F0u, 0x2340F56Au, 0x05DB54ACu,
    0x1E9F1C15u, 0x3804BDD3u, 0x28178D67u, 0x0E8C2CA1u, 0x15C86418u, 0x3353C5DEu,
    0x35EE0570u, 0x1375A4B6u, 0x0831EC0Fu, 0x2EAA4DC9u, 0x3EB97D7Du, 0x1822DCBBu,
    0x03669402u, 0x25FD35C4u, 0x38745579u, 0x1EEFF4BFu, 0x05ABBC06u, 0x23301DC0u,
    0x33232D74u, 0x15B88CB2u, 0x0EFCC40Bu, 0x286765CDu, 0x2EDAA563u, 0x084104A5u,
    0x13054C1Cu, 0x359EEDDAu, 0x258DDD6Eu, 0x03167CA8u, 0x18523411u, 0x3EC995D7u,
    0x1529B54Du, 0x33B2148Bu, 0x28F65C32u, 0x0E6DFDF4u, 0x1E7ECD40u, 0x38E56C86u,
    0x23A1243Fu, 0x053A85F9u, 0x03874557u, 0x251CE491u, 0x3E58AC28u, 0x18C30DEEu,
    0x08D03D5Au, 0x2E4B9C9Cu, 0x350FD425u, 0x139475E3u, 0x12273FE2u, 0x34BC9E24u,
    0x2FF8D69Du, 0x0963775Bu, 0x197047EFu, 0x3FEBE629u, 0x24AFAE90u, 0x02340F56u,
    0x0489CFF8u, 0x22126E3Eu, 0x39562687u, 0x1FCD8741u, 0x0FDEB7F5u, 0x29451633u,
    0x32015E8Au, 0x149AFF4Cu, 0x3F7ADFD6u, 0x19E17E10u, 0x02A536A9u, 0x243E976Fu,
    0x342DA7DBu, 0x12B6061Du, 0x09F24EA4u, 0x2F69EF62u, 0x29D42FCCu, 0x0F4F8E0Au,
    0x140BC6B3u, 0x32906775u, 0x228357C1u, 0x0418F607u, 0x1F5CBEBEu, 0x39C71F78u,
    0x1C3A2ABCu, 0x3AA18B7Au, 0x21E5C3C3u, 0x077E6205u, 0x176D52B1u, 0x31F6F377u,
    0x2AB2BBCEu, 0x0C291A08u, 0x0A94DAA6u, 0x2C0F7B60u, 0x374B33D9u, 0x11D0921Fu,
    0x01C3A2ABu, 0x2758036Du, 0x3C1C4BD4u, 0x1A87EA12u, 0x3167CA88u, 0x17FC6B4Eu,
    0x0CB823F7u, 0x2A238231u, 0x3A30B285u, 0x1CAB1343u, 0x07EF5BFAu, 0x2174FA3Cu,
    0x27C93A92u, 0x01529B54u, 0x1A16D3EDu, 0x3C8D722Bu, 0x2C9E429Fu, 0x0A05E359u,
    0x1141ABE0u, 0x37DA0A26u, 0x36694027u, 0x10F2E1E1u, 0x0BB6A958u, 0x2D2D089Eu,
    0x3D3E382Au, 0x1BA599ECu, 0x00E1D155u, 0x267A7093u, 0x20C7B03Du, 0x065C11FBu,
    0x1D185942u, 0x3B83F884u, 0x2B90C830u, 0x0D0B69F6u, 0x164F214Fu, 0x30D48089u,
    0x1B34A013u, 0x3DAF01D5u, 0x26EB496Cu, 0x0070E8AAu, 0x1063D81Eu, 0x36F879D8u,
    0x2DBC3161u, 0x0B2790A7u, 0x0D9A5009u, 0x2B01F1CFu, 0x3045B976u, 0x16DE18B0u,
    0x06CD2804u, 0x205689C2u, 0x3B12C17Bu, 0x1D8960BDu,
};
inline uint32_t crcPacketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPacketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// IslandSink: ring of formatted log records; oldest overwritten when full.
class IslandSink {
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

// SocketSinkLocal: ring of formatted log records; oldest overwritten when full.
class SocketSinkLocal {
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

// EntrySink: ring of formatted log records; oldest overwritten when full.
class EntrySink {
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

// CursorTableShared: reflected CRC table for polynomial 0x5ED0505D.
static const uint32_t kCursorTableShared[256] = {
    0x00000000u, 0x653C0F07u, 0x77D8BEB5u, 0x12E4B1B2u, 0x5211DDD1u, 0x372DD2D6u,
    0x25C96364u, 0x40F56C63u, 0x19831B19u, 0x7CBF141Eu, 0x6E5BA5ACu, 0x0B67AAABu,
    0x4B92C6C8u, 0x2EAEC9CFu, 0x3C4A787Du, 0x5976777Au, 0x33063632u, 0x563A3935u,
    0x44DE8887u, 0x21E28780u, 0x6117EBE3u, 0x042BE4E4u, 0x16CF5556u, 0x73F35A51u,
    0x2A852D2Bu, 0x4FB9222Cu, 0x5D5D939Eu, 0x38619C99u, 0x7894F0FAu, 0x1DA8FFFDu,
    0x0F4C4E4Fu, 0x6A704148u, 0x660C6C64u, 0x03306363u, 0x11D4D2D1u, 0x74E8DDD6u,
    0x341DB1B5u, 0x5121BEB2u, 0x43C50F00u, 0x26F90007u, 0x7F8F777Du, 0x1AB3787Au,
    0x0857C9C8u, 0x6D6BC6CFu, 0x2D9EAAACu, 0x48A2A5ABu, 0x5A461419u, 0x3F7A1B1Eu,
    0x550A5A56u, 0x30365551u, 0x22D2E4E3u, 0x47EEEBE4u, 0x071B8787u, 0x62278880u,
    0x70C33932u, 0x15FF3635u, 0x4C89414Fu, 0x29B54E48u, 0x3B51FFFAu, 0x5E6DF0FDu,
    0x1E989C9Eu, 0x7BA49399u, 0x6940222Bu, 0x0C7C2D2Cu, 0x71B87873u, 0x14847774u,
    0x0660C6C6u, 0x635CC9C1u, 0x23A9A5A2u, 0x4695AAA5u, 0x54711B17u, 0x314D1410u,
    0x683B636Au, 0x0D076C6Du, 0x1FE3DDDFu, 0x7ADFD2D8u, 0x3A2ABEBBu, 0x5F16B1BCu,
    0x4DF2000Eu, 0x28CE0F09u, 0x42BE4E41u, 0x27824146u, 0x3566F0F4u, 0x505AFFF3u,
    0x10AF9390u, 0x75939C97u, 0x67772D25u, 0x024B2222u, 0x5B3D5558u, 0x3E015A5Fu,
    0x2CE5EBEDu, 0x49D9E4EAu, 0x092C8889u, 0x6C10878Eu, 0x7EF4363Cu, 0x1BC8393Bu,
    0x17B41417u, 0x72881B10u, 0x606CAAA2u, 0x0550A5A5u, 0x45A5C9C6u, 0x2099C6C1u,
    0x327D7773u, 0x57417874u, 0x0E370F0Eu, 0x6B0B0009u, 0x79EFB1BBu, 0x1CD3BEBCu,
    0x5C26D2DFu, 0x391ADDD8u, 0x2BFE6C6Au, 0x4EC2636Du, 0x24B22225u, 0x418E2D22u,
    0x536A9C90u, 0x36569397u, 0x76A3FFF4u, 0x139FF0F3u, 0x017B4141u, 0x64474E46u,
    0x3D31393Cu, 0x580D363Bu, 0x4AE98789u, 0x2FD5888Eu, 0x6F20E4EDu, 0x0A1CEBEAu,
    0x18F85A58u, 0x7DC4555Fu, 0x5ED0505Du, 0x3BEC5F5Au, 0x2908EEE8u, 0x4C34E1EFu,
    0x0CC18D8Cu, 0x69FD828Bu, 0x7B193339u, 0x1E253C3Eu, 0x47534B44u, 0x226F4443u,
    0x308BF5F1u, 0x55B7FAF6u, 0x15429695u, 0x707E9992u, 0x629A2820u, 0x07A62727u,
    0x6DD6666Fu, 0x08EA6968u, 0x1A0ED8DAu, 0x7F32D7DDu, 0x3FC7BBBEu, 0x5AFBB4B9u,
    0x481F050Bu, 0x2D230A0Cu, 0x74557D76u, 0x11697271u, 0x038DC3C3u, 0x66B1CCC4u,
    0x2644A0A7u, 0x4378AFA0u, 0x519C1E12u, 0x34A01115u, 0x38DC3C39u, 0x5DE0333Eu,
    0x4F04828Cu, 0x2A388D8Bu, 0x6ACDE1E8u, 0x0FF1EEEFu, 0x1D155F5Du, 0x7829505Au,
    0x215F2720u, 0x44632827u, 0x56879995u, 0x33BB9692u, 0x734EFAF1u, 0x1672F5F6u,
    0x04964444u, 0x61AA4B43u, 0x0BDA0A0Bu, 0x6EE6050Cu, 0x7C02B4BEu, 0x193EBBB9u,
    0x59CBD7DAu, 0x3CF7D8DDu, 0x2E13696Fu, 0x4B2F6668u, 0x12591112u, 0x77651E15u,
    0x6581AFA7u, 0x00BDA0A0u, 0x4048CCC3u, 0x2574C3C4u, 0x37907276u, 0x52AC7D71u,
    0x2F68282Eu, 0x4A542729u, 0x58B0969Bu, 0x3D8C999Cu, 0x7D79F5FFu, 0x1845FAF8u,
    0x0AA14B4Au, 0x6F9D444Du, 0x36EB3337u, 0x53D73C30u, 0x41338D82u, 0x240F8285u,
    0x64FAEEE6u, 0x01C6E1E1u, 0x13225053u, 0x761E5F54u, 0x1C6E1E1Cu, 0x7952111Bu,
    0x6BB6A0A9u, 0x0E8AAFAEu, 0x4E7FC3CDu, 0x2B43CCCAu, 0x39A77D78u, 0x5C9B727Fu,
    0x05ED0505u, 0x60D10A02u, 0x7235BBB0u, 0x1709B4B7u, 0x57FCD8D4u, 0x32C0D7D3u,
    0x20246661u, 0x45186966u, 0x4964444Au, 0x2C584B4Du, 0x3EBCFAFFu, 0x5B80F5F8u,
    0x1B75999Bu, 0x7E49969Cu, 0x6CAD272Eu, 0x09912829u, 0x50E75F53u, 0x35DB5054u,
    0x273FE1E6u, 0x4203EEE1u, 0x02F68282u, 0x67CA8D85u, 0x752E3C37u, 0x10123330u,
    0x7A627278u, 0x1F5E7D7Fu, 0x0DBACCCDu, 0x6886C3CAu, 0x2873AFA9u, 0x4D4FA0AEu,
    0x5FAB111Cu, 0x3A971E1Bu, 0x63E16961u, 0x06DD6666u, 0x1439D7D4u, 0x7105D8D3u,
    0x31F0B4B0u, 0x54CCBBB7u, 0x46280A05u, 0x23140502u,
};
inline uint32_t crcCursorTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCursorTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashContactMix(const void* data, size_t n, uint32_t seed = 0x651986A7u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xED453FB3u; k = (k << 11) | (k >> 21); k *= 0x4A460513u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x48D31964u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xED453FB3u; t = (t << 11) | (t >> 21); t *= 0x4A460513u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class ReplicaMode : uint16_t {
    Closed = 0,
    Sensor = 4,
    Staged = 2,
    Draining = 3,
    Muted = 5,
    Resolved = 6,
    Culled = 7,
    Awake = 14,
    Reliable = 32,
    Late = 9,
    Interpolated = 10,
    Looping = 11,
    Ordered = 12,
    Lost = 52,
    Static = 15,
    Unique = 16,
    Dirty = 17,
    Active = 34,
    Queued = 18,
    Trigger = 19,
    Streaming = 40,
    Unreliable = 21,
    Locked = 88,
    Resident = 23,
    Shared = 24,
    Predicted = 25,
    Visible = 53,
    Evicted = 27,
    Corrected = 56,
    Authoritative = 58,
    Ducked = 30,
    Acked = 124,
    Kinematic = 33,
    Clean = 35,
    Pending = 68,
    OneShot = 36,
    Retired = 37
};
inline const char* toString(ReplicaMode v) {
    switch (v) {
        case ReplicaMode::Closed: return "Closed";
        case ReplicaMode::Sensor: return "Sensor";
        case ReplicaMode::Staged: return "Staged";
        case ReplicaMode::Draining: return "Draining";
        case ReplicaMode::Muted: return "Muted";
        case ReplicaMode::Resolved: return "Resolved";
        case ReplicaMode::Culled: return "Culled";
        case ReplicaMode::Awake: return "Awake";
        case ReplicaMode::Reliable: return "Reliable";
        case ReplicaMode::Late: return "Late";
        case ReplicaMode::Interpolated: return "Interpolated";
        case ReplicaMode::Looping: return "Looping";
        case ReplicaMode::Ordered: return "Ordered";
        case ReplicaMode::Lost: return "Lost";
        case ReplicaMode::Static: return "Static";
        case ReplicaMode::Unique: return "Unique";
        case ReplicaMode::Dirty: return "Dirty";
        case ReplicaMode::Active: return "Active";
        case ReplicaMode::Queued: return "Queued";
        case ReplicaMode::Trigger: return "Trigger";
        case ReplicaMode::Streaming: return "Streaming";
        case ReplicaMode::Unreliable: return "Unreliable";
        case ReplicaMode::Locked: return "Locked";
        case ReplicaMode::Resident: return "Resident";
        case ReplicaMode::Shared: return "Shared";
        case ReplicaMode::Predicted: return "Predicted";
        case ReplicaMode::Visible: return "Visible";
        case ReplicaMode::Evicted: return "Evicted";
        case ReplicaMode::Corrected: return "Corrected";
        case ReplicaMode::Authoritative: return "Authoritative";
        case ReplicaMode::Ducked: return "Ducked";
        case ReplicaMode::Acked: return "Acked";
        case ReplicaMode::Kinematic: return "Kinematic";
        case ReplicaMode::Clean: return "Clean";
        case ReplicaMode::Pending: return "Pending";
        case ReplicaMode::OneShot: return "OneShot";
        case ReplicaMode::Retired: return "Retired";
    }
    return "?";
}

} // namespace ath::platform
