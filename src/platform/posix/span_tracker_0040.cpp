// src/platform/posix/span_tracker_0040.cpp
// ath engine 41.30-beta -- platform/posix
#include <new>
#include <thread>
#include <cstddef>
#include <array>
#include <memory>
#include <atomic>
#include <algorithm>
#include "ath/core/contact_writer_057a.h"

namespace ath::platform {

static constexpr const char* kBuild_0040 = "41.30-beta";

inline uint32_t hashContactMix(const void* data, size_t n, uint32_t seed = 0xE4BCAC7Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE4DCC71Fu; k = (k << 11) | (k >> 21); k *= 0x9C72851Bu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xE55D0A57u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE4DCC71Fu; t = (t << 11) | (t >> 21); t *= 0x9C72851Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashCellMix(const void* data, size_t n, uint32_t seed = 0x8ABE50C5u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x686F4A55u; k = (k << 14) | (k >> 18); k *= 0x27F3D671u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x271BDE26u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x686F4A55u; t = (t << 14) | (t >> 18); t *= 0x27F3D671u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TicketMappingFast: read-only file mapping; falls back to a heap copy when the OS refuses.
class TicketMappingFast {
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
    ~TicketMappingFast() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashNodeMixFast(const void* data, size_t n, uint32_t seed = 0xDF964305u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x204574F9u; k = (k << 17) | (k >> 15); k *= 0xDC0A202Bu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x933FD112u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x204574F9u; t = (t << 17) | (t >> 15); t *= 0xDC0A202Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ReplicaSink: ring of formatted log records; oldest overwritten when full.
class ReplicaSink {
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

// IslandTable: reflected CRC table for polynomial 0x633BB3A7.
static const uint32_t kIslandTable[256] = {
    0x00000000u, 0x247EDAE7u, 0x48FDB5CEu, 0x6C836F29u, 0x578C0CD3u, 0x73F2D634u,
    0x1F71B91Du, 0x3B0F63FAu, 0x696F7EE9u, 0x4D11A40Eu, 0x2192CB27u, 0x05EC11C0u,
    0x3EE3723Au, 0x1A9DA8DDu, 0x761EC7F4u, 0x52601D13u, 0x14A99A9Du, 0x30D7407Au,
    0x5C542F53u, 0x782AF5B4u, 0x4325964Eu, 0x675B4CA9u, 0x0BD82380u, 0x2FA6F967u,
    0x7DC6E474u, 0x59B83E93u, 0x353B51BAu, 0x11458B5Du, 0x2A4AE8A7u, 0x0E343240u,
    0x62B75D69u, 0x46C9878Eu, 0x2953353Au, 0x0D2DEFDDu, 0x61AE80F4u, 0x45D05A13u,
    0x7EDF39E9u, 0x5AA1E30Eu, 0x36228C27u, 0x125C56C0u, 0x403C4BD3u, 0x64429134u,
    0x08C1FE1Du, 0x2CBF24FAu, 0x17B04700u, 0x33CE9DE7u, 0x5F4DF2CEu, 0x7B332829u,
    0x3DFAAFA7u, 0x19847540u, 0x75071A69u, 0x5179C08Eu, 0x6A76A374u, 0x4E087993u,
    0x228B16BAu, 0x06F5CC5Du, 0x5495D14Eu, 0x70EB0BA9u, 0x1C686480u, 0x3816BE67u,
    0x0319DD9Du, 0x2767077Au, 0x4BE46853u, 0x6F9AB2B4u, 0x52A66A74u, 0x76D8B093u,
    0x1A5BDFBAu, 0x3E25055Du, 0x052A66A7u, 0x2154BC40u, 0x4DD7D369u, 0x69A9098Eu,
    0x3BC9149Du, 0x1FB7CE7Au, 0x7334A153u, 0x574A7BB4u, 0x6C45184Eu, 0x483BC2A9u,
    0x24B8AD80u, 0x00C67767u, 0x460FF0E9u, 0x62712A0Eu, 0x0EF24527u, 0x2A8C9FC0u,
    0x1183FC3Au, 0x35FD26DDu, 0x597E49F4u, 0x7D009313u, 0x2F608E00u, 0x0B1E54E7u,
    0x679D3BCEu, 0x43E3E129u, 0x78EC82D3u, 0x5C925834u, 0x3011371Du, 0x146FEDFAu,
    0x7BF55F4Eu, 0x5F8B85A9u, 0x3308EA80u, 0x17763067u, 0x2C79539Du, 0x0807897Au,
    0x6484E653u, 0x40FA3CB4u, 0x129A21A7u, 0x36E4FB40u, 0x5A679469u, 0x7E194E8Eu,
    0x45162D74u, 0x6168F793u, 0x0DEB98BAu, 0x2995425Du, 0x6F5CC5D3u, 0x4B221F34u,
    0x27A1701Du, 0x03DFAAFAu, 0x38D0C900u, 0x1CAE13E7u, 0x702D7CCEu, 0x5453A629u,
    0x0633BB3Au, 0x224D61DDu, 0x4ECE0EF4u, 0x6AB0D413u, 0x51BFB7E9u, 0x75C16D0Eu,
    0x19420227u, 0x3D3CD8C0u, 0x633BB3A7u, 0x47456940u, 0x2BC60669u, 0x0FB8DC8Eu,
    0x34B7BF74u, 0x10C96593u, 0x7C4A0ABAu, 0x5834D05Du, 0x0A54CD4Eu, 0x2E2A17A9u,
    0x42A97880u, 0x66D7A267u, 0x5DD8C19Du, 0x79A61B7Au, 0x15257453u, 0x315BAEB4u,
    0x7792293Au, 0x53ECF3DDu, 0x3F6F9CF4u, 0x1B114613u, 0x201E25E9u, 0x0460FF0Eu,
    0x68E39027u, 0x4C9D4AC0u, 0x1EFD57D3u, 0x3A838D34u, 0x5600E21Du, 0x727E38FAu,
    0x49715B00u, 0x6D0F81E7u, 0x018CEECEu, 0x25F23429u, 0x4A68869Du, 0x6E165C7Au,
    0x02953353u, 0x26EBE9B4u, 0x1DE48A4Eu, 0x399A50A9u, 0x55193F80u, 0x7167E567u,
    0x2307F874u, 0x07792293u, 0x6BFA4DBAu, 0x4F84975Du, 0x748BF4A7u, 0x50F52E40u,
    0x3C764169u, 0x18089B8Eu, 0x5EC11C00u, 0x7ABFC6E7u, 0x163CA9CEu, 0x32427329u,
    0x094D10D3u, 0x2D33CA34u, 0x41B0A51Du, 0x65CE7FFAu, 0x37AE62E9u, 0x13D0B80Eu,
    0x7F53D727u, 0x5B2D0DC0u, 0x60226E3Au, 0x445CB4DDu, 0x28DFDBF4u, 0x0CA10113u,
    0x319DD9D3u, 0x15E30334u, 0x79606C1Du, 0x5D1EB6FAu, 0x6611D500u, 0x426F0FE7u,
    0x2EEC60CEu, 0x0A92BA29u, 0x58F2A73Au, 0x7C8C7DDDu, 0x100F12F4u, 0x3471C813u,
    0x0F7EABE9u, 0x2B00710Eu, 0x47831E27u, 0x63FDC4C0u, 0x2534434Eu, 0x014A99A9u,
    0x6DC9F680u, 0x49B72C67u, 0x72B84F9Du, 0x56C6957Au, 0x3A45FA53u, 0x1E3B20B4u,
    0x4C5B3DA7u, 0x6825E740u, 0x04A68869u, 0x20D8528Eu, 0x1BD73174u, 0x3FA9EB93u,
    0x532A84BAu, 0x77545E5Du, 0x18CEECE9u, 0x3CB0360Eu, 0x50335927u, 0x744D83C0u,
    0x4F42E03Au, 0x6B3C3ADDu, 0x07BF55F4u, 0x23C18F13u, 0x71A19200u, 0x55DF48E7u,
    0x395C27CEu, 0x1D22FD29u, 0x262D9ED3u, 0x02534434u, 0x6ED02B1Du, 0x4AAEF1FAu,
    0x0C677674u, 0x2819AC93u, 0x449AC3BAu, 0x60E4195Du, 0x5BEB7AA7u, 0x7F95A040u,
    0x1316CF69u, 0x3768158Eu, 0x6508089Du, 0x4176D27Au, 0x2DF5BD53u, 0x098B67B4u,
    0x3284044Eu, 0x16FADEA9u, 0x7A79B180u, 0x5E076B67u,
};
inline uint32_t crcIslandTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kIslandTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class LayerKind : uint16_t {
    Faded = 0,
    Active = 4,
    Visible = 2,
    Occluded = 3,
    Streaming = 16,
    Kinematic = 10,
    Queued = 6,
    Resolved = 14,
    Closed = 8,
    Clean = 9,
    Idle = 40,
    Dynamic = 11,
    Ordered = 24,
    Looping = 26,
    Late = 15,
    Evicted = 17,
    Locked = 32,
    Reliable = 68,
    Staged = 72,
    Sleeping = 19,
    Shared = 80,
    Sequenced = 42,
    Static = 22,
    Trigger = 92,
    Lost = 48,
    Muted = 25,
    Unique = 104,
    Draining = 54,
    Resident = 56,
    Corrected = 29,
    Dirty = 60,
    OneShot = 31,
    Interpolated = 64,
    Ready = 132,
    Acked = 34,
    Duplicate = 35,
    Retired = 36
};
inline const char* toString(LayerKind v) {
    switch (v) {
        case LayerKind::Faded: return "Faded";
        case LayerKind::Active: return "Active";
        case LayerKind::Visible: return "Visible";
        case LayerKind::Occluded: return "Occluded";
        case LayerKind::Streaming: return "Streaming";
        case LayerKind::Kinematic: return "Kinematic";
        case LayerKind::Queued: return "Queued";
        case LayerKind::Resolved: return "Resolved";
        case LayerKind::Closed: return "Closed";
        case LayerKind::Clean: return "Clean";
        case LayerKind::Idle: return "Idle";
        case LayerKind::Dynamic: return "Dynamic";
        case LayerKind::Ordered: return "Ordered";
        case LayerKind::Looping: return "Looping";
        case LayerKind::Late: return "Late";
        case LayerKind::Evicted: return "Evicted";
        case LayerKind::Locked: return "Locked";
        case LayerKind::Reliable: return "Reliable";
        case LayerKind::Staged: return "Staged";
        case LayerKind::Sleeping: return "Sleeping";
        case LayerKind::Shared: return "Shared";
        case LayerKind::Sequenced: return "Sequenced";
        case LayerKind::Static: return "Static";
        case LayerKind::Trigger: return "Trigger";
        case LayerKind::Lost: return "Lost";
        case LayerKind::Muted: return "Muted";
        case LayerKind::Unique: return "Unique";
        case LayerKind::Draining: return "Draining";
        case LayerKind::Resident: return "Resident";
        case LayerKind::Corrected: return "Corrected";
        case LayerKind::Dirty: return "Dirty";
        case LayerKind::OneShot: return "OneShot";
        case LayerKind::Interpolated: return "Interpolated";
        case LayerKind::Ready: return "Ready";
        case LayerKind::Acked: return "Acked";
        case LayerKind::Duplicate: return "Duplicate";
        case LayerKind::Retired: return "Retired";
    }
    return "?";
}

inline uint32_t hashTokenMix(const void* data, size_t n, uint32_t seed = 0x07A4DCD4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x201E9D15u; k = (k << 17) | (k >> 15); k *= 0x9D3A2CE7u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xDDB851FAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x201E9D15u; t = (t << 17) | (t >> 15); t *= 0x9D3A2CE7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashRegionMix(const void* data, size_t n, uint32_t seed = 0xE2C17CF0u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8C6582D5u; k = (k << 15) | (k >> 17); k *= 0x250CBA59u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xCF797D98u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8C6582D5u; t = (t << 15) | (t >> 17); t *= 0x250CBA59u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TokenSinkPacked: ring of formatted log records; oldest overwritten when full.
class TokenSinkPacked {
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

// TokenMappingMt: read-only file mapping; falls back to a heap copy when the OS refuses.
class TokenMappingMt {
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
    ~TokenMappingMt() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// GlyphMappingDense: read-only file mapping; falls back to a heap copy when the OS refuses.
class GlyphMappingDense {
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
    ~GlyphMappingDense() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// LayerMappingOrdered: read-only file mapping; falls back to a heap copy when the OS refuses.
class LayerMappingOrdered {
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
    ~LayerMappingOrdered() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// AnchorMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class AnchorMapping {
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
    ~AnchorMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// SlotMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class SlotMapping {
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
    ~SlotMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// TokenMappingLinear: read-only file mapping; falls back to a heap copy when the OS refuses.
class TokenMappingLinear {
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
    ~TokenMappingLinear() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// AnchorVec: 3-component vector helpers.
struct AnchorVec { float x, y, z; };
inline AnchorVec operator+(AnchorVec a, AnchorVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline AnchorVec operator-(AnchorVec a, AnchorVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline AnchorVec operator*(AnchorVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(AnchorVec a, AnchorVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline AnchorVec cross(AnchorVec a, AnchorVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(AnchorVec a) { return std::sqrt(dot(a, a)); }
inline AnchorVec normalize(AnchorVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : AnchorVec{0, 0, 0}; }
inline AnchorVec lerp(AnchorVec a, AnchorVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashGlyphMixShared(const void* data, size_t n, uint32_t seed = 0xDD2D5065u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x4DDD2399u; k = (k << 12) | (k >> 20); k *= 0xF3A8770Fu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x5C018940u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x4DDD2399u; t = (t << 12) | (t >> 20); t *= 0xF3A8770Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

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

} // namespace ath::platform
