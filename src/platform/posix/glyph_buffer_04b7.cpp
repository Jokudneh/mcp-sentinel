// src/platform/posix/glyph_buffer_04b7.cpp
// ath engine 41.30-beta -- platform/posix
#include <algorithm>
#include <array>
#include <cstddef>
#include <cmath>
#include <atomic>
#include <cstdint>
#include <thread>
#include <memory>
#include <vector>
#include <new>

namespace ath::platform {

static constexpr const char* kBuild_04b7 = "41.30-beta";

// TicketMappingLinear: read-only file mapping; falls back to a heap copy when the OS refuses.
class TicketMappingLinear {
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
    ~TicketMappingLinear() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// ShardSink: ring of formatted log records; oldest overwritten when full.
class ShardSink {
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

inline uint32_t hashHandleMix(const void* data, size_t n, uint32_t seed = 0x148993A0u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xBB61E6BDu; k = (k << 17) | (k >> 15); k *= 0x2D4F805Du;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xF60F5092u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xBB61E6BDu; t = (t << 17) | (t >> 15); t *= 0x2D4F805Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashPacketMixSparse(const void* data, size_t n, uint32_t seed = 0xC40B8C44u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x766FA8A9u; k = (k << 15) | (k >> 17); k *= 0x0889163Du;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x67A658FAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x766FA8A9u; t = (t << 15) | (t >> 17); t *= 0x0889163Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// GlyphSinkShared: ring of formatted log records; oldest overwritten when full.
class GlyphSinkShared {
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

inline uint32_t hashReplicaMix(const void* data, size_t n, uint32_t seed = 0x46C90B22u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x5B523511u; k = (k << 13) | (k >> 19); k *= 0xB1DB771Bu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x3C3D5866u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x5B523511u; t = (t << 13) | (t >> 19); t *= 0xB1DB771Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashSlotMixSparse(const void* data, size_t n, uint32_t seed = 0xA8D1D8A4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF71284E5u; k = (k << 13) | (k >> 19); k *= 0x2EC2F189u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x50D9D0DEu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF71284E5u; t = (t << 13) | (t >> 19); t *= 0x2EC2F189u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class RegionModeFast : uint16_t {
    Trigger = 0,
    Faded = 1,
    Draining = 4,
    Visible = 6,
    Ordered = 16,
    Retired = 5,
    Corrected = 24,
    Unique = 28,
    Locked = 8,
    Awake = 36,
    Interpolated = 10,
    Late = 11,
    Active = 48,
    Sequenced = 52,
    Dirty = 56,
    Resolved = 15,
    Dynamic = 17,
    Reliable = 18,
    Occluded = 72,
    Clean = 19,
    Streaming = 40,
    Kinematic = 21,
    Authoritative = 22,
    Stalled = 23,
    Ready = 49,
    Queued = 100,
    Sleeping = 53,
    Muted = 27,
    Open = 29,
    Shared = 58
};
inline const char* toString(RegionModeFast v) {
    switch (v) {
        case RegionModeFast::Trigger: return "Trigger";
        case RegionModeFast::Faded: return "Faded";
        case RegionModeFast::Draining: return "Draining";
        case RegionModeFast::Visible: return "Visible";
        case RegionModeFast::Ordered: return "Ordered";
        case RegionModeFast::Retired: return "Retired";
        case RegionModeFast::Corrected: return "Corrected";
        case RegionModeFast::Unique: return "Unique";
        case RegionModeFast::Locked: return "Locked";
        case RegionModeFast::Awake: return "Awake";
        case RegionModeFast::Interpolated: return "Interpolated";
        case RegionModeFast::Late: return "Late";
        case RegionModeFast::Active: return "Active";
        case RegionModeFast::Sequenced: return "Sequenced";
        case RegionModeFast::Dirty: return "Dirty";
        case RegionModeFast::Resolved: return "Resolved";
        case RegionModeFast::Dynamic: return "Dynamic";
        case RegionModeFast::Reliable: return "Reliable";
        case RegionModeFast::Occluded: return "Occluded";
        case RegionModeFast::Clean: return "Clean";
        case RegionModeFast::Streaming: return "Streaming";
        case RegionModeFast::Kinematic: return "Kinematic";
        case RegionModeFast::Authoritative: return "Authoritative";
        case RegionModeFast::Stalled: return "Stalled";
        case RegionModeFast::Ready: return "Ready";
        case RegionModeFast::Queued: return "Queued";
        case RegionModeFast::Sleeping: return "Sleeping";
        case RegionModeFast::Muted: return "Muted";
        case RegionModeFast::Open: return "Open";
        case RegionModeFast::Shared: return "Shared";
    }
    return "?";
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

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
    uint32_t pageSize() const { return 4096; }
    ~ProbeMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashAnchorMixFast(const void* data, size_t n, uint32_t seed = 0x744FC461u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x87115F9Bu; k = (k << 16) | (k >> 16); k *= 0xAE376F2Bu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xCBE3D7CAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x87115F9Bu; t = (t << 16) | (t >> 16); t *= 0xAE376F2Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PixelSink: ring of formatted log records; oldest overwritten when full.
class PixelSink {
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

inline uint32_t hashBatchMix(const void* data, size_t n, uint32_t seed = 0xE50D1C32u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF25617E9u; k = (k << 14) | (k >> 18); k *= 0x29479507u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x28E661C5u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF25617E9u; t = (t << 14) | (t >> 18); t *= 0x29479507u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ReplicaTable: reflected CRC table for polynomial 0x2EEA048D.
static const uint32_t kReplicaTable[256] = {
    0x00000000u, 0x380E2AF4u, 0x2DC85CF3u, 0x15C67607u, 0x0644B0FDu, 0x3E4A9A09u,
    0x2B8CEC0Eu, 0x1382C6FAu, 0x0C8961FAu, 0x34874B0Eu, 0x21413D09u, 0x194F17FDu,
    0x0ACDD107u, 0x32C3FBF3u, 0x27058DF4u, 0x1F0BA700u, 0x1912C3F4u, 0x211CE900u,
    0x34DA9F07u, 0x0CD4B5F3u, 0x1F567309u, 0x275859FDu, 0x329E2FFAu, 0x0A90050Eu,
    0x159BA20Eu, 0x2D9588FAu, 0x3853FEFDu, 0x005DD409u, 0x13DF12F3u, 0x2BD13807u,
    0x3E174E00u, 0x061964F4u, 0x322587E8u, 0x0A2BAD1Cu, 0x1FEDDB1Bu, 0x27E3F1EFu,
    0x34613715u, 0x0C6F1DE1u, 0x19A96BE6u, 0x21A74112u, 0x3EACE612u, 0x06A2CCE6u,
    0x1364BAE1u, 0x2B6A9015u, 0x38E856EFu, 0x00E67C1Bu, 0x15200A1Cu, 0x2D2E20E8u,
    0x2B37441Cu, 0x13396EE8u, 0x06FF18EFu, 0x3EF1321Bu, 0x2D73F4E1u, 0x157DDE15u,
    0x00BBA812u, 0x38B582E6u, 0x27BE25E6u, 0x1FB00F12u, 0x0A767915u, 0x327853E1u,
    0x21FA951Bu, 0x19F4BFEFu, 0x0C32C9E8u, 0x343CE31Cu, 0x399F06CBu, 0x01912C3Fu,
    0x14575A38u, 0x2C5970CCu, 0x3FDBB636u, 0x07D59CC2u, 0x1213EAC5u, 0x2A1DC031u,
    0x35166731u, 0x0D184DC5u, 0x18DE3BC2u, 0x20D01136u, 0x3352D7CCu, 0x0B5CFD38u,
    0x1E9A8B3Fu, 0x2694A1CBu, 0x208DC53Fu, 0x1883EFCBu, 0x0D4599CCu, 0x354BB338u,
    0x26C975C2u, 0x1EC75F36u, 0x0B012931u, 0x330F03C5u, 0x2C04A4C5u, 0x140A8E31u,
    0x01CCF836u, 0x39C2D2C2u, 0x2A401438u, 0x124E3ECCu, 0x078848CBu, 0x3F86623Fu,
    0x0BBA8123u, 0x33B4ABD7u, 0x2672DDD0u, 0x1E7CF724u, 0x0DFE31DEu, 0x35F01B2Au,
    0x20366D2Du, 0x183847D9u, 0x0733E0D9u, 0x3F3DCA2Du, 0x2AFBBC2Au, 0x12F596DEu,
    0x01775024u, 0x39797AD0u, 0x2CBF0CD7u, 0x14B12623u, 0x12A842D7u, 0x2AA66823u,
    0x3F601E24u, 0x076E34D0u, 0x14ECF22Au, 0x2CE2D8DEu, 0x3924AED9u, 0x012A842Du,
    0x1E21232Du, 0x262F09D9u, 0x33E97FDEu, 0x0BE7552Au, 0x186593D0u, 0x206BB924u,
    0x35ADCF23u, 0x0DA3E5D7u, 0x2EEA048Du, 0x16E42E79u, 0x0322587Eu, 0x3B2C728Au,
    0x28AEB470u, 0x10A09E84u, 0x0566E883u, 0x3D68C277u, 0x22636577u, 0x1A6D4F83u,
    0x0FAB3984u, 0x37A51370u, 0x2427D58Au, 0x1C29FF7Eu, 0x09EF8979u, 0x31E1A38Du,
    0x37F8C779u, 0x0FF6ED8Du, 0x1A309B8Au, 0x223EB17Eu, 0x31BC7784u, 0x09B25D70u,
    0x1C742B77u, 0x247A0183u, 0x3B71A683u, 0x037F8C77u, 0x16B9FA70u, 0x2EB7D084u,
    0x3D35167Eu, 0x053B3C8Au, 0x10FD4A8Du, 0x28F36079u, 0x1CCF8365u, 0x24C1A991u,
    0x3107DF96u, 0x0909F562u, 0x1A8B3398u, 0x2285196Cu, 0x37436F6Bu, 0x0F4D459Fu,
    0x1046E29Fu, 0x2848C86Bu, 0x3D8EBE6Cu, 0x05809498u, 0x16025262u, 0x2E0C7896u,
    0x3BCA0E91u, 0x03C42465u, 0x05DD4091u, 0x3DD36A65u, 0x28151C62u, 0x101B3696u,
    0x0399F06Cu, 0x3B97DA98u, 0x2E51AC9Fu, 0x165F866Bu, 0x0954216Bu, 0x315A0B9Fu,
    0x249C7D98u, 0x1C92576Cu, 0x0F109196u, 0x371EBB62u, 0x22D8CD65u, 0x1AD6E791u,
    0x17750246u, 0x2F7B28B2u, 0x3ABD5EB5u, 0x02B37441u, 0x1131B2BBu, 0x293F984Fu,
    0x3CF9EE48u, 0x04F7C4BCu, 0x1BFC63BCu, 0x23F24948u, 0x36343F4Fu, 0x0E3A15BBu,
    0x1DB8D341u, 0x25B6F9B5u, 0x30708FB2u, 0x087EA546u, 0x0E67C1B2u, 0x3669EB46u,
    0x23AF9D41u, 0x1BA1B7B5u, 0x0823714Fu, 0x302D5BBBu, 0x25EB2DBCu, 0x1DE50748u,
    0x02EEA048u, 0x3AE08ABCu, 0x2F26FCBBu, 0x1728D64Fu, 0x04AA10B5u, 0x3CA43A41u,
    0x29624C46u, 0x116C66B2u, 0x255085AEu, 0x1D5EAF5Au, 0x0898D95Du, 0x3096F3A9u,
    0x23143553u, 0x1B1A1FA7u, 0x0EDC69A0u, 0x36D24354u, 0x29D9E454u, 0x11D7CEA0u,
    0x0411B8A7u, 0x3C1F9253u, 0x2F9D54A9u, 0x17937E5Du, 0x0255085Au, 0x3A5B22AEu,
    0x3C42465Au, 0x044C6CAEu, 0x118A1AA9u, 0x2984305Du, 0x3A06F6A7u, 0x0208DC53u,
    0x17CEAA54u, 0x2FC080A0u, 0x30CB27A0u, 0x08C50D54u, 0x1D037B53u, 0x250D51A7u,
    0x368F975Du, 0x0E81BDA9u, 0x1B47CBAEu, 0x2349E15Au,
};
inline uint32_t crcReplicaTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kReplicaTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::platform
