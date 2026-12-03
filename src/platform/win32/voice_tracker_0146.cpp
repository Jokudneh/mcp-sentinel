// src/platform/win32/voice_tracker_0146.cpp
// ath engine 41.30-beta -- platform/win32
#include <cstdlib>
#include <new>
#include <cstddef>
#include <thread>
#include <functional>
#include <cstring>
#include <vector>
#include <algorithm>
#include <array>
#include <utility>
#include "ath/render/socket_cache_0532.h"

namespace ath::platform {

static constexpr const char* kBuild_0146 = "41.30-beta";

// PixelSinkStable: ring of formatted log records; oldest overwritten when full.
class PixelSinkStable {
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

// AnchorMappingShared: read-only file mapping; falls back to a heap copy when the OS refuses.
class AnchorMappingShared {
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
    ~AnchorMappingShared() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

enum class ChunkModeFast : uint16_t {
    Active = 0,
    Shared = 1,
    Reliable = 2,
    Open = 6,
    Draining = 4,
    Lost = 10,
    Streaming = 12,
    Pending = 7,
    Ready = 16,
    Visible = 18,
    Sequenced = 11,
    Trigger = 13,
    Interpolated = 24,
    Late = 14,
    OneShot = 56,
    Culled = 15,
    Muted = 17,
    Dynamic = 19,
    Kinematic = 20,
    Occluded = 76,
    Evicted = 80,
    Dirty = 21
};
inline const char* toString(ChunkModeFast v) {
    switch (v) {
        case ChunkModeFast::Active: return "Active";
        case ChunkModeFast::Shared: return "Shared";
        case ChunkModeFast::Reliable: return "Reliable";
        case ChunkModeFast::Open: return "Open";
        case ChunkModeFast::Draining: return "Draining";
        case ChunkModeFast::Lost: return "Lost";
        case ChunkModeFast::Streaming: return "Streaming";
        case ChunkModeFast::Pending: return "Pending";
        case ChunkModeFast::Ready: return "Ready";
        case ChunkModeFast::Visible: return "Visible";
        case ChunkModeFast::Sequenced: return "Sequenced";
        case ChunkModeFast::Trigger: return "Trigger";
        case ChunkModeFast::Interpolated: return "Interpolated";
        case ChunkModeFast::Late: return "Late";
        case ChunkModeFast::OneShot: return "OneShot";
        case ChunkModeFast::Culled: return "Culled";
        case ChunkModeFast::Muted: return "Muted";
        case ChunkModeFast::Dynamic: return "Dynamic";
        case ChunkModeFast::Kinematic: return "Kinematic";
        case ChunkModeFast::Occluded: return "Occluded";
        case ChunkModeFast::Evicted: return "Evicted";
        case ChunkModeFast::Dirty: return "Dirty";
    }
    return "?";
}

inline uint32_t hashChannelMix(const void* data, size_t n, uint32_t seed = 0xD5C5B43Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2A826E2Bu; k = (k << 13) | (k >> 19); k *= 0xF5D33EDDu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xFA96EAE2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2A826E2Bu; t = (t << 13) | (t >> 19); t *= 0xF5D33EDDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashSlotMix(const void* data, size_t n, uint32_t seed = 0x3BE9DD15u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x256976A1u; k = (k << 12) | (k >> 20); k *= 0xF275AD93u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xECC7CBF3u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x256976A1u; t = (t << 12) | (t >> 20); t *= 0xF275AD93u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashRegionMixLinear(const void* data, size_t n, uint32_t seed = 0x1EF56282u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xBEFDD91Du; k = (k << 14) | (k >> 18); k *= 0x135B41B9u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x9CF9BE22u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xBEFDD91Du; t = (t << 14) | (t >> 18); t *= 0x135B41B9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SpanTable: reflected CRC table for polynomial 0xD02F4B9F.
static const uint32_t kSpanTable[256] = {
    0x00000000u, 0xBAD80DE9u, 0xD5EE8CEDu, 0x6F368104u, 0x0B838EE5u, 0xB15B830Cu,
    0xDE6D0208u, 0x64B50FE1u, 0x17071DCAu, 0xADDF1023u, 0xC2E99127u, 0x78319CCEu,
    0x1C84932Fu, 0xA65C9EC6u, 0xC96A1FC2u, 0x73B2122Bu, 0x2E0E3B94u, 0x94D6367Du,
    0xFBE0B779u, 0x4138BA90u, 0x258DB571u, 0x9F55B898u, 0xF063399Cu, 0x4ABB3475u,
    0x3909265Eu, 0x83D12BB7u, 0xECE7AAB3u, 0x563FA75Au, 0x328AA8BBu, 0x8852A552u,
    0xE7642456u, 0x5DBC29BFu, 0x5C1C7728u, 0xE6C47AC1u, 0x89F2FBC5u, 0x332AF62Cu,
    0x579FF9CDu, 0xED47F424u, 0x82717520u, 0x38A978C9u, 0x4B1B6AE2u, 0xF1C3670Bu,
    0x9EF5E60Fu, 0x242DEBE6u, 0x4098E407u, 0xFA40E9EEu, 0x957668EAu, 0x2FAE6503u,
    0x72124CBCu, 0xC8CA4155u, 0xA7FCC051u, 0x1D24CDB8u, 0x7991C259u, 0xC349CFB0u,
    0xAC7F4EB4u, 0x16A7435Du, 0x65155176u, 0xDFCD5C9Fu, 0xB0FBDD9Bu, 0x0A23D072u,
    0x6E96DF93u, 0xD44ED27Au, 0xBB78537Eu, 0x01A05E97u, 0xB838EE50u, 0x02E0E3B9u,
    0x6DD662BDu, 0xD70E6F54u, 0xB3BB60B5u, 0x09636D5Cu, 0x6655EC58u, 0xDC8DE1B1u,
    0xAF3FF39Au, 0x15E7FE73u, 0x7AD17F77u, 0xC009729Eu, 0xA4BC7D7Fu, 0x1E647096u,
    0x7152F192u, 0xCB8AFC7Bu, 0x9636D5C4u, 0x2CEED82Du, 0x43D85929u, 0xF90054C0u,
    0x9DB55B21u, 0x276D56C8u, 0x485BD7CCu, 0xF283DA25u, 0x8131C80Eu, 0x3BE9C5E7u,
    0x54DF44E3u, 0xEE07490Au, 0x8AB246EBu, 0x306A4B02u, 0x5F5CCA06u, 0xE584C7EFu,
    0xE4249978u, 0x5EFC9491u, 0x31CA1595u, 0x8B12187Cu, 0xEFA7179Du, 0x557F1A74u,
    0x3A499B70u, 0x80919699u, 0xF32384B2u, 0x49FB895Bu, 0x26CD085Fu, 0x9C1505B6u,
    0xF8A00A57u, 0x427807BEu, 0x2D4E86BAu, 0x97968B53u, 0xCA2AA2ECu, 0x70F2AF05u,
    0x1FC42E01u, 0xA51C23E8u, 0xC1A92C09u, 0x7B7121E0u, 0x1447A0E4u, 0xAE9FAD0Du,
    0xDD2DBF26u, 0x67F5B2CFu, 0x08C333CBu, 0xB21B3E22u, 0xD6AE31C3u, 0x6C763C2Au,
    0x0340BD2Eu, 0xB998B0C7u, 0xD02F4B9Fu, 0x6AF74676u, 0x05C1C772u, 0xBF19CA9Bu,
    0xDBACC57Au, 0x6174C893u, 0x0E424997u, 0xB49A447Eu, 0xC7285655u, 0x7DF05BBCu,
    0x12C6DAB8u, 0xA81ED751u, 0xCCABD8B0u, 0x7673D559u, 0x1945545Du, 0xA39D59B4u,
    0xFE21700Bu, 0x44F97DE2u, 0x2BCFFCE6u, 0x9117F10Fu, 0xF5A2FEEEu, 0x4F7AF307u,
    0x204C7203u, 0x9A947FEAu, 0xE9266DC1u, 0x53FE6028u, 0x3CC8E12Cu, 0x8610ECC5u,
    0xE2A5E324u, 0x587DEECDu, 0x374B6FC9u, 0x8D936220u, 0x8C333CB7u, 0x36EB315Eu,
    0x59DDB05Au, 0xE305BDB3u, 0x87B0B252u, 0x3D68BFBBu, 0x525E3EBFu, 0xE8863356u,
    0x9B34217Du, 0x21EC2C94u, 0x4EDAAD90u, 0xF402A079u, 0x90B7AF98u, 0x2A6FA271u,
    0x45592375u, 0xFF812E9Cu, 0xA23D0723u, 0x18E50ACAu, 0x77D38BCEu, 0xCD0B8627u,
    0xA9BE89C6u, 0x1366842Fu, 0x7C50052Bu, 0xC68808C2u, 0xB53A1AE9u, 0x0FE21700u,
    0x60D49604u, 0xDA0C9BEDu, 0xBEB9940Cu, 0x046199E5u, 0x6B5718E1u, 0xD18F1508u,
    0x6817A5CFu, 0xD2CFA826u, 0xBDF92922u, 0x072124CBu, 0x63942B2Au, 0xD94C26C3u,
    0xB67AA7C7u, 0x0CA2AA2Eu, 0x7F10B805u, 0xC5C8B5ECu, 0xAAFE34E8u, 0x10263901u,
    0x749336E0u, 0xCE4B3B09u, 0xA17DBA0Du, 0x1BA5B7E4u, 0x46199E5Bu, 0xFCC193B2u,
    0x93F712B6u, 0x292F1F5Fu, 0x4D9A10BEu, 0xF7421D57u, 0x98749C53u, 0x22AC91BAu,
    0x511E8391u, 0xEBC68E78u, 0x84F00F7Cu, 0x3E280295u, 0x5A9D0D74u, 0xE045009Du,
    0x8F738199u, 0x35AB8C70u, 0x340BD2E7u, 0x8ED3DF0Eu, 0xE1E55E0Au, 0x5B3D53E3u,
    0x3F885C02u, 0x855051EBu, 0xEA66D0EFu, 0x50BEDD06u, 0x230CCF2Du, 0x99D4C2C4u,
    0xF6E243C0u, 0x4C3A4E29u, 0x288F41C8u, 0x92574C21u, 0xFD61CD25u, 0x47B9C0CCu,
    0x1A05E973u, 0xA0DDE49Au, 0xCFEB659Eu, 0x75336877u, 0x11866796u, 0xAB5E6A7Fu,
    0xC468EB7Bu, 0x7EB0E692u, 0x0D02F4B9u, 0xB7DAF950u, 0xD8EC7854u, 0x623475BDu,
    0x06817A5Cu, 0xBC5977B5u, 0xD36FF6B1u, 0x69B7FB58u,
};
inline uint32_t crcSpanTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// IslandMappingFast: read-only file mapping; falls back to a heap copy when the OS refuses.
class IslandMappingFast {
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
    ~IslandMappingFast() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashRegionMixMt(const void* data, size_t n, uint32_t seed = 0x6BD2ED2Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x17429E8Fu; k = (k << 15) | (k >> 17); k *= 0x219644CDu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x37326536u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x17429E8Fu; t = (t << 15) | (t >> 17); t *= 0x219644CDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CursorTableOrdered: reflected CRC table for polynomial 0xE33C7807.
static const uint32_t kCursorTableOrdered[256] = {
    0x00000000u, 0x26E21811u, 0x4DC43022u, 0x6B262833u, 0x9B886044u, 0xBD6A7855u,
    0xD64C5066u, 0xF0AE4877u, 0xF1683087u, 0xD78A2896u, 0xBCAC00A5u, 0x9A4E18B4u,
    0x6AE050C3u, 0x4C0248D2u, 0x272460E1u, 0x01C678F0u, 0x24A89101u, 0x024A8910u,
    0x696CA123u, 0x4F8EB932u, 0xBF20F145u, 0x99C2E954u, 0xF2E4C167u, 0xD406D976u,
    0xD5C0A186u, 0xF322B997u, 0x980491A4u, 0xBEE689B5u, 0x4E48C1C2u, 0x68AAD9D3u,
    0x038CF1E0u, 0x256EE9F1u, 0x49512202u, 0x6FB33A13u, 0x04951220u, 0x22770A31u,
    0xD2D94246u, 0xF43B5A57u, 0x9F1D7264u, 0xB9FF6A75u, 0xB8391285u, 0x9EDB0A94u,
    0xF5FD22A7u, 0xD31F3AB6u, 0x23B172C1u, 0x05536AD0u, 0x6E7542E3u, 0x48975AF2u,
    0x6DF9B303u, 0x4B1BAB12u, 0x203D8321u, 0x06DF9B30u, 0xF671D347u, 0xD093CB56u,
    0xBBB5E365u, 0x9D57FB74u, 0x9C918384u, 0xBA739B95u, 0xD155B3A6u, 0xF7B7ABB7u,
    0x0719E3C0u, 0x21FBFBD1u, 0x4ADDD3E2u, 0x6C3FCBF3u, 0x92A24404u, 0xB4405C15u,
    0xDF667426u, 0xF9846C37u, 0x092A2440u, 0x2FC83C51u, 0x44EE1462u, 0x620C0C73u,
    0x63CA7483u, 0x45286C92u, 0x2E0E44A1u, 0x08EC5CB0u, 0xF84214C7u, 0xDEA00CD6u,
    0xB58624E5u, 0x93643CF4u, 0xB60AD505u, 0x90E8CD14u, 0xFBCEE527u, 0xDD2CFD36u,
    0x2D82B541u, 0x0B60AD50u, 0x60468563u, 0x46A49D72u, 0x4762E582u, 0x6180FD93u,
    0x0AA6D5A0u, 0x2C44CDB1u, 0xDCEA85C6u, 0xFA089DD7u, 0x912EB5E4u, 0xB7CCADF5u,
    0xDBF36606u, 0xFD117E17u, 0x96375624u, 0xB0D54E35u, 0x407B0642u, 0x66991E53u,
    0x0DBF3660u, 0x2B5D2E71u, 0x2A9B5681u, 0x0C794E90u, 0x675F66A3u, 0x41BD7EB2u,
    0xB11336C5u, 0x97F12ED4u, 0xFCD706E7u, 0xDA351EF6u, 0xFF5BF707u, 0xD9B9EF16u,
    0xB29FC725u, 0x947DDF34u, 0x64D39743u, 0x42318F52u, 0x2917A761u, 0x0FF5BF70u,
    0x0E33C780u, 0x28D1DF91u, 0x43F7F7A2u, 0x6515EFB3u, 0x95BBA7C4u, 0xB359BFD5u,
    0xD87F97E6u, 0xFE9D8FF7u, 0xE33C7807u, 0xC5DE6016u, 0xAEF84825u, 0x881A5034u,
    0x78B41843u, 0x5E560052u, 0x35702861u, 0x13923070u, 0x12544880u, 0x34B65091u,
    0x5F9078A2u, 0x797260B3u, 0x89DC28C4u, 0xAF3E30D5u, 0xC41818E6u, 0xE2FA00F7u,
    0xC794E906u, 0xE176F117u, 0x8A50D924u, 0xACB2C135u, 0x5C1C8942u, 0x7AFE9153u,
    0x11D8B960u, 0x373AA171u, 0x36FCD981u, 0x101EC190u, 0x7B38E9A3u, 0x5DDAF1B2u,
    0xAD74B9C5u, 0x8B96A1D4u, 0xE0B089E7u, 0xC65291F6u, 0xAA6D5A05u, 0x8C8F4214u,
    0xE7A96A27u, 0xC14B7236u, 0x31E53A41u, 0x17072250u, 0x7C210A63u, 0x5AC31272u,
    0x5B056A82u, 0x7DE77293u, 0x16C15AA0u, 0x302342B1u, 0xC08D0AC6u, 0xE66F12D7u,
    0x8D493AE4u, 0xABAB22F5u, 0x8EC5CB04u, 0xA827D315u, 0xC301FB26u, 0xE5E3E337u,
    0x154DAB40u, 0x33AFB351u, 0x58899B62u, 0x7E6B8373u, 0x7FADFB83u, 0x594FE392u,
    0x3269CBA1u, 0x148BD3B0u, 0xE4259BC7u, 0xC2C783D6u, 0xA9E1ABE5u, 0x8F03B3F4u,
    0x719E3C03u, 0x577C2412u, 0x3C5A0C21u, 0x1AB81430u, 0xEA165C47u, 0xCCF44456u,
    0xA7D26C65u, 0x81307474u, 0x80F60C84u, 0xA6141495u, 0xCD323CA6u, 0xEBD024B7u,
    0x1B7E6CC0u, 0x3D9C74D1u, 0x56BA5CE2u, 0x705844F3u, 0x5536AD02u, 0x73D4B513u,
    0x18F29D20u, 0x3E108531u, 0xCEBECD46u, 0xE85CD557u, 0x837AFD64u, 0xA598E575u,
    0xA45E9D85u, 0x82BC8594u, 0xE99AADA7u, 0xCF78B5B6u, 0x3FD6FDC1u, 0x1934E5D0u,
    0x7212CDE3u, 0x54F0D5F2u, 0x38CF1E01u, 0x1E2D0610u, 0x750B2E23u, 0x53E93632u,
    0xA3477E45u, 0x85A56654u, 0xEE834E67u, 0xC8615676u, 0xC9A72E86u, 0xEF453697u,
    0x84631EA4u, 0xA28106B5u, 0x522F4EC2u, 0x74CD56D3u, 0x1FEB7EE0u, 0x390966F1u,
    0x1C678F00u, 0x3A859711u, 0x51A3BF22u, 0x7741A733u, 0x87EFEF44u, 0xA10DF755u,
    0xCA2BDF66u, 0xECC9C777u, 0xED0FBF87u, 0xCBEDA796u, 0xA0CB8FA5u, 0x862997B4u,
    0x7687DFC3u, 0x5065C7D2u, 0x3B43EFE1u, 0x1DA1F7F0u,
};
inline uint32_t crcCursorTableOrdered(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCursorTableOrdered[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// BatchSink: ring of formatted log records; oldest overwritten when full.
class BatchSink {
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

// LayerMappingShared: read-only file mapping; falls back to a heap copy when the OS refuses.
class LayerMappingShared {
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
    ~LayerMappingShared() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// ChannelSink: ring of formatted log records; oldest overwritten when full.
class ChannelSink {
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

// ChannelTable: reflected CRC table for polynomial 0x630A75BF.
static const uint32_t kChannelTable[256] = {
    0x00000000u, 0x62404882u, 0x02947A7Bu, 0x60D432F9u, 0x0528F4F6u, 0x6768BC74u,
    0x07BC8E8Du, 0x65FCC60Fu, 0x0A51E9ECu, 0x6811A16Eu, 0x08C59397u, 0x6A85DB15u,
    0x0F791D1Au, 0x6D395598u, 0x0DED6761u, 0x6FAD2FE3u, 0x14A3D3D8u, 0x76E39B5Au,
    0x1637A9A3u, 0x7477E121u, 0x118B272Eu, 0x73CB6FACu, 0x131F5D55u, 0x715F15D7u,
    0x1EF23A34u, 0x7CB272B6u, 0x1C66404Fu, 0x7E2608CDu, 0x1BDACEC2u, 0x799A8640u,
    0x194EB4B9u, 0x7B0EFC3Bu, 0x2947A7B0u, 0x4B07EF32u, 0x2BD3DDCBu, 0x49939549u,
    0x2C6F5346u, 0x4E2F1BC4u, 0x2EFB293Du, 0x4CBB61BFu, 0x23164E5Cu, 0x415606DEu,
    0x21823427u, 0x43C27CA5u, 0x263EBAAAu, 0x447EF228u, 0x24AAC0D1u, 0x46EA8853u,
    0x3DE47468u, 0x5FA43CEAu, 0x3F700E13u, 0x5D304691u, 0x38CC809Eu, 0x5A8CC81Cu,
    0x3A58FAE5u, 0x5818B267u, 0x37B59D84u, 0x55F5D506u, 0x3521E7FFu, 0x5761AF7Du,
    0x329D6972u, 0x50DD21F0u, 0x30091309u, 0x52495B8Bu, 0x528F4F60u, 0x30CF07E2u,
    0x501B351Bu, 0x325B7D99u, 0x57A7BB96u, 0x35E7F314u, 0x5533C1EDu, 0x3773896Fu,
    0x58DEA68Cu, 0x3A9EEE0Eu, 0x5A4ADCF7u, 0x380A9475u, 0x5DF6527Au, 0x3FB61AF8u,
    0x5F622801u, 0x3D226083u, 0x462C9CB8u, 0x246CD43Au, 0x44B8E6C3u, 0x26F8AE41u,
    0x4304684Eu, 0x214420CCu, 0x41901235u, 0x23D05AB7u, 0x4C7D7554u, 0x2E3D3DD6u,
    0x4EE90F2Fu, 0x2CA947ADu, 0x495581A2u, 0x2B15C920u, 0x4BC1FBD9u, 0x2981B35Bu,
    0x7BC8E8D0u, 0x1988A052u, 0x795C92ABu, 0x1B1CDA29u, 0x7EE01C26u, 0x1CA054A4u,
    0x7C74665Du, 0x1E342EDFu, 0x7199013Cu, 0x13D949BEu, 0x730D7B47u, 0x114D33C5u,
    0x74B1F5CAu, 0x16F1BD48u, 0x76258FB1u, 0x1465C733u, 0x6F6B3B08u, 0x0D2B738Au,
    0x6DFF4173u, 0x0FBF09F1u, 0x6A43CFFEu, 0x0803877Cu, 0x68D7B585u, 0x0A97FD07u,
    0x653AD2E4u, 0x077A9A66u, 0x67AEA89Fu, 0x05EEE01Du, 0x60122612u, 0x02526E90u,
    0x62865C69u, 0x00C614EBu, 0x630A75BFu, 0x014A3D3Du, 0x619E0FC4u, 0x03DE4746u,
    0x66228149u, 0x0462C9CBu, 0x64B6FB32u, 0x06F6B3B0u, 0x695B9C53u, 0x0B1BD4D1u,
    0x6BCFE628u, 0x098FAEAAu, 0x6C7368A5u, 0x0E332027u, 0x6EE712DEu, 0x0CA75A5Cu,
    0x77A9A667u, 0x15E9EEE5u, 0x753DDC1Cu, 0x177D949Eu, 0x72815291u, 0x10C11A13u,
    0x701528EAu, 0x12556068u, 0x7DF84F8Bu, 0x1FB80709u, 0x7F6C35F0u, 0x1D2C7D72u,
    0x78D0BB7Du, 0x1A90F3FFu, 0x7A44C106u, 0x18048984u, 0x4A4DD20Fu, 0x280D9A8Du,
    0x48D9A874u, 0x2A99E0F6u, 0x4F6526F9u, 0x2D256E7Bu, 0x4DF15C82u, 0x2FB11400u,
    0x401C3BE3u, 0x225C7361u, 0x42884198u, 0x20C8091Au, 0x4534CF15u, 0x27748797u,
    0x47A0B56Eu, 0x25E0FDECu, 0x5EEE01D7u, 0x3CAE4955u, 0x5C7A7BACu, 0x3E3A332Eu,
    0x5BC6F521u, 0x3986BDA3u, 0x59528F5Au, 0x3B12C7D8u, 0x54BFE83Bu, 0x36FFA0B9u,
    0x562B9240u, 0x346BDAC2u, 0x51971CCDu, 0x33D7544Fu, 0x530366B6u, 0x31432E34u,
    0x31853ADFu, 0x53C5725Du, 0x331140A4u, 0x51510826u, 0x34ADCE29u, 0x56ED86ABu,
    0x3639B452u, 0x5479FCD0u, 0x3BD4D333u, 0x59949BB1u, 0x3940A948u, 0x5B00E1CAu,
    0x3EFC27C5u, 0x5CBC6F47u, 0x3C685DBEu, 0x5E28153Cu, 0x2526E907u, 0x4766A185u,
    0x27B2937Cu, 0x45F2DBFEu, 0x200E1DF1u, 0x424E5573u, 0x229A678Au, 0x40DA2F08u,
    0x2F7700EBu, 0x4D374869u, 0x2DE37A90u, 0x4FA33212u, 0x2A5FF41Du, 0x481FBC9Fu,
    0x28CB8E66u, 0x4A8BC6E4u, 0x18C29D6Fu, 0x7A82D5EDu, 0x1A56E714u, 0x7816AF96u,
    0x1DEA6999u, 0x7FAA211Bu, 0x1F7E13E2u, 0x7D3E5B60u, 0x12937483u, 0x70D33C01u,
    0x10070EF8u, 0x7247467Au, 0x17BB8075u, 0x75FBC8F7u, 0x152FFA0Eu, 0x776FB28Cu,
    0x0C614EB7u, 0x6E210635u, 0x0EF534CCu, 0x6CB57C4Eu, 0x0949BA41u, 0x6B09F2C3u,
    0x0BDDC03Au, 0x699D88B8u, 0x0630A75Bu, 0x6470EFD9u, 0x04A4DD20u, 0x66E495A2u,
    0x031853ADu, 0x61581B2Fu, 0x018C29D6u, 0x63CC6154u,
};
inline uint32_t crcChannelTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChannelTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::platform
