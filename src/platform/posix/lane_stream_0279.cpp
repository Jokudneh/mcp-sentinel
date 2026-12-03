// src/platform/posix/lane_stream_0279.cpp
// ath engine 41.30-beta -- platform/posix
#include <cmath>
#include <new>
#include <array>
#include <cstddef>
#include <cstdlib>
#include <memory>
#include "ath/core/region_queue_0220.h"
#include "ath/core/glyph_store_0ff7.h"

namespace ath::platform {

static constexpr const char* kBuild_0279 = "41.30-beta";

// PacketSinkMt: ring of formatted log records; oldest overwritten when full.
class PacketSinkMt {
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

enum class BucketState : uint16_t {
    Lost = 0,
    Resident = 4,
    Occluded = 2,
    Ordered = 3,
    Clean = 8,
    Draining = 5,
    OneShot = 6,
    Ready = 7,
    Visible = 32,
    Idle = 18,
    Muted = 10,
    Culled = 11,
    Static = 12,
    Looping = 13,
    Unreliable = 14,
    Dirty = 15,
    Authoritative = 64
};
inline const char* toString(BucketState v) {
    switch (v) {
        case BucketState::Lost: return "Lost";
        case BucketState::Resident: return "Resident";
        case BucketState::Occluded: return "Occluded";
        case BucketState::Ordered: return "Ordered";
        case BucketState::Clean: return "Clean";
        case BucketState::Draining: return "Draining";
        case BucketState::OneShot: return "OneShot";
        case BucketState::Ready: return "Ready";
        case BucketState::Visible: return "Visible";
        case BucketState::Idle: return "Idle";
        case BucketState::Muted: return "Muted";
        case BucketState::Culled: return "Culled";
        case BucketState::Static: return "Static";
        case BucketState::Looping: return "Looping";
        case BucketState::Unreliable: return "Unreliable";
        case BucketState::Dirty: return "Dirty";
        case BucketState::Authoritative: return "Authoritative";
    }
    return "?";
}

// TicketSinkPacked: ring of formatted log records; oldest overwritten when full.
class TicketSinkPacked {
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

inline uint32_t hashChunkMixPacked(const void* data, size_t n, uint32_t seed = 0x4998A5AEu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x312D933Fu; k = (k << 15) | (k >> 17); k *= 0x3AF57843u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x0E7DD230u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x312D933Fu; t = (t << 15) | (t >> 17); t *= 0x3AF57843u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashTicketMixLinear(const void* data, size_t n, uint32_t seed = 0xFDD9A4DBu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x216B2C2Bu; k = (k << 17) | (k >> 15); k *= 0x96D6B777u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x78284095u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x216B2C2Bu; t = (t << 17) | (t >> 15); t *= 0x96D6B777u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TokenTableMt: reflected CRC table for polynomial 0x12A7DCC3.
static const uint32_t kTokenTableMt[256] = {
    0x00000000u, 0x0A42B8FFu, 0x148571FEu, 0x1EC7C901u, 0x0C455A7Bu, 0x0607E284u,
    0x18C02B85u, 0x1282937Au, 0x188AB4F6u, 0x12C80C09u, 0x0C0FC508u, 0x064D7DF7u,
    0x14CFEE8Du, 0x1E8D5672u, 0x004A9F73u, 0x0A08278Cu, 0x145AD06Bu, 0x1E186894u,
    0x00DFA195u, 0x0A9D196Au, 0x181F8A10u, 0x125D32EFu, 0x0C9AFBEEu, 0x06D84311u,
    0x0CD0649Du, 0x0692DC62u, 0x18551563u, 0x1217AD9Cu, 0x00953EE6u, 0x0AD78619u,
    0x14104F18u, 0x1E52F7E7u, 0x0DFA1951u, 0x07B8A1AEu, 0x197F68AFu, 0x133DD050u,
    0x01BF432Au, 0x0BFDFBD5u, 0x153A32D4u, 0x1F788A2Bu, 0x1570ADA7u, 0x1F321558u,
    0x01F5DC59u, 0x0BB764A6u, 0x1935F7DCu, 0x13774F23u, 0x0DB08622u, 0x07F23EDDu,
    0x19A0C93Au, 0x13E271C5u, 0x0D25B8C4u, 0x0767003Bu, 0x15E59341u, 0x1FA72BBEu,
    0x0160E2BFu, 0x0B225A40u, 0x012A7DCCu, 0x0B68C533u, 0x15AF0C32u, 0x1FEDB4CDu,
    0x0D6F27B7u, 0x072D9F48u, 0x19EA5649u, 0x13A8EEB6u, 0x1BF432A2u, 0x11B68A5Du,
    0x0F71435Cu, 0x0533FBA3u, 0x17B168D9u, 0x1DF3D026u, 0x03341927u, 0x0976A1D8u,
    0x037E8654u, 0x093C3EABu, 0x17FBF7AAu, 0x1DB94F55u, 0x0F3BDC2Fu, 0x057964D0u,
    0x1BBEADD1u, 0x11FC152Eu, 0x0FAEE2C9u, 0x05EC5A36u, 0x1B2B9337u, 0x11692BC8u,
    0x03EBB8B2u, 0x09A9004Du, 0x176EC94Cu, 0x1D2C71B3u, 0x1724563Fu, 0x1D66EEC0u,
    0x03A127C1u, 0x09E39F3Eu, 0x1B610C44u, 0x1123B4BBu, 0x0FE47DBAu, 0x05A6C545u,
    0x160E2BF3u, 0x1C4C930Cu, 0x028B5A0Du, 0x08C9E2F2u, 0x1A4B7188u, 0x1009C977u,
    0x0ECE0076u, 0x048CB889u, 0x0E849F05u, 0x04C627FAu, 0x1A01EEFBu, 0x10435604u,
    0x02C1C57Eu, 0x08837D81u, 0x1644B480u, 0x1C060C7Fu, 0x0254FB98u, 0x08164367u,
    0x16D18A66u, 0x1C933299u, 0x0E11A1E3u, 0x0453191Cu, 0x1A94D01Du, 0x10D668E2u,
    0x1ADE4F6Eu, 0x109CF791u, 0x0E5B3E90u, 0x0419866Fu, 0x169B1515u, 0x1CD9ADEAu,
    0x021E64EBu, 0x085CDC14u, 0x12A7DCC3u, 0x18E5643Cu, 0x0622AD3Du, 0x0C6015C2u,
    0x1EE286B8u, 0x14A03E47u, 0x0A67F746u, 0x00254FB9u, 0x0A2D6835u, 0x006FD0CAu,
    0x1EA819CBu, 0x14EAA134u, 0x0668324Eu, 0x0C2A8AB1u, 0x12ED43B0u, 0x18AFFB4Fu,
    0x06FD0CA8u, 0x0CBFB457u, 0x12787D56u, 0x183AC5A9u, 0x0AB856D3u, 0x00FAEE2Cu,
    0x1E3D272Du, 0x147F9FD2u, 0x1E77B85Eu, 0x143500A1u, 0x0AF2C9A0u, 0x00B0715Fu,
    0x1232E225u, 0x18705ADAu, 0x06B793DBu, 0x0CF52B24u, 0x1F5DC592u, 0x151F7D6Du,
    0x0BD8B46Cu, 0x019A0C93u, 0x13189FE9u, 0x195A2716u, 0x079DEE17u, 0x0DDF56E8u,
    0x07D77164u, 0x0D95C99Bu, 0x1352009Au, 0x1910B865u, 0x0B922B1Fu, 0x01D093E0u,
    0x1F175AE1u, 0x1555E21Eu, 0x0B0715F9u, 0x0145AD06u, 0x1F826407u, 0x15C0DCF8u,
    0x07424F82u, 0x0D00F77Du, 0x13C73E7Cu, 0x19858683u, 0x138DA10Fu, 0x19CF19F0u,
    0x0708D0F1u, 0x0D4A680Eu, 0x1FC8FB74u, 0x158A438Bu, 0x0B4D8A8Au, 0x010F3275u,
    0x0953EE61u, 0x0311569Eu, 0x1DD69F9Fu, 0x17942760u, 0x0516B41Au, 0x0F540CE5u,
    0x1193C5E4u, 0x1BD17D1Bu, 0x11D95A97u, 0x1B9BE268u, 0x055C2B69u, 0x0F1E9396u,
    0x1D9C00ECu, 0x17DEB813u, 0x09197112u, 0x035BC9EDu, 0x1D093E0Au, 0x174B86F5u,
    0x098C4FF4u, 0x03CEF70Bu, 0x114C6471u, 0x1B0EDC8Eu, 0x05C9158Fu, 0x0F8BAD70u,
    0x05838AFCu, 0x0FC13203u, 0x1106FB02u, 0x1B4443FDu, 0x09C6D087u, 0x03846878u,
    0x1D43A179u, 0x17011986u, 0x04A9F730u, 0x0EEB4FCFu, 0x102C86CEu, 0x1A6E3E31u,
    0x08ECAD4Bu, 0x02AE15B4u, 0x1C69DCB5u, 0x162B644Au, 0x1C2343C6u, 0x1661FB39u,
    0x08A63238u, 0x02E48AC7u, 0x106619BDu, 0x1A24A142u, 0x04E36843u, 0x0EA1D0BCu,
    0x10F3275Bu, 0x1AB19FA4u, 0x047656A5u, 0x0E34EE5Au, 0x1CB67D20u, 0x16F4C5DFu,
    0x08330CDEu, 0x0271B421u, 0x087993ADu, 0x023B2B52u, 0x1CFCE253u, 0x16BE5AACu,
    0x043CC9D6u, 0x0E7E7129u, 0x10B9B828u, 0x1AFB00D7u,
};
inline uint32_t crcTokenTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTokenTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashFrameMixShared(const void* data, size_t n, uint32_t seed = 0x0F245754u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x0A984C53u; k = (k << 15) | (k >> 17); k *= 0x73611AA7u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xF324B203u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x0A984C53u; t = (t << 15) | (t >> 17); t *= 0x73611AA7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SocketSinkFast: ring of formatted log records; oldest overwritten when full.
class SocketSinkFast {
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

inline uint32_t hashAnchorMix(const void* data, size_t n, uint32_t seed = 0x41B80020u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7ACF08CBu; k = (k << 15) | (k >> 17); k *= 0x0DEDE54Bu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xE2E8534Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7ACF08CBu; t = (t << 15) | (t >> 17); t *= 0x0DEDE54Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashSpanMix(const void* data, size_t n, uint32_t seed = 0x3C9A66B5u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x639F6797u; k = (k << 16) | (k >> 16); k *= 0x0E143985u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x71E574EFu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x639F6797u; t = (t << 16) | (t >> 16); t *= 0x0E143985u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashGlyphMix(const void* data, size_t n, uint32_t seed = 0x6E846F1Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7E2B82DDu; k = (k << 13) | (k >> 19); k *= 0x54D7B069u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xF7CBD127u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7E2B82DDu; t = (t << 13) | (t >> 19); t *= 0x54D7B069u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// RegionSinkFast: ring of formatted log records; oldest overwritten when full.
class RegionSinkFast {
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

inline uint32_t hashCursorMixLocal(const void* data, size_t n, uint32_t seed = 0xF6BFDAB9u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x33452E61u; k = (k << 16) | (k >> 16); k *= 0xA193FD51u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x8EA8D65Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x33452E61u; t = (t << 16) | (t >> 16); t *= 0xA193FD51u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// TokenMappingEx: read-only file mapping; falls back to a heap copy when the OS refuses.
class TokenMappingEx {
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
    ~TokenMappingEx() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// BatchSinkLocal: ring of formatted log records; oldest overwritten when full.
class BatchSinkLocal {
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

// NodeSink: ring of formatted log records; oldest overwritten when full.
class NodeSink {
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

// GlyphSinkDense: ring of formatted log records; oldest overwritten when full.
class GlyphSinkDense {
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

// FrameSinkOrdered: ring of formatted log records; oldest overwritten when full.
class FrameSinkOrdered {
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

} // namespace ath::platform
