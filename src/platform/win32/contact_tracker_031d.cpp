// src/platform/win32/contact_tracker_031d.cpp
// ath engine 41.30-beta -- platform/win32
#include <cstdint>
#include <utility>
#include <new>
#include <cmath>
#include <string>

namespace ath::platform {

static constexpr const char* kBuild_031d = "41.30-beta";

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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashTokenMixFast(const void* data, size_t n, uint32_t seed = 0x668250B3u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x02B6F165u; k = (k << 15) | (k >> 17); k *= 0x601EE8B1u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x48404E1Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x02B6F165u; t = (t << 15) | (t >> 17); t *= 0x601EE8B1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EntrySinkMt: ring of formatted log records; oldest overwritten when full.
class EntrySinkMt {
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

// IslandSinkEx: ring of formatted log records; oldest overwritten when full.
class IslandSinkEx {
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

// NodeSink: ring of formatted log records; oldest overwritten when full.
class NodeSink {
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

// TicketSink: ring of formatted log records; oldest overwritten when full.
class TicketSink {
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

inline uint32_t hashGlyphMixShared(const void* data, size_t n, uint32_t seed = 0x9D3527BDu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x56CAE457u; k = (k << 11) | (k >> 21); k *= 0x7D28FFA5u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xCBC82042u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x56CAE457u; t = (t << 11) | (t >> 21); t *= 0x7D28FFA5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashLaneMixFast(const void* data, size_t n, uint32_t seed = 0x8326970Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC09A2A47u; k = (k << 16) | (k >> 16); k *= 0x9AA91457u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xB5A7FAFFu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC09A2A47u; t = (t << 16) | (t >> 16); t *= 0x9AA91457u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TicketSinkStable: ring of formatted log records; oldest overwritten when full.
class TicketSinkStable {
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

// IslandVec: 3-component vector helpers.
struct IslandVec { float x, y, z; };
inline IslandVec operator+(IslandVec a, IslandVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVec operator-(IslandVec a, IslandVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVec operator*(IslandVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVec a, IslandVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVec cross(IslandVec a, IslandVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVec a) { return std::sqrt(dot(a, a)); }
inline IslandVec normalize(IslandVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : IslandVec{0, 0, 0}; }
inline IslandVec lerp(IslandVec a, IslandVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashSlotMix(const void* data, size_t n, uint32_t seed = 0xA9D7A14Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x16927DA9u; k = (k << 12) | (k >> 20); k *= 0xC741C10Du;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x73C15ADAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x16927DA9u; t = (t << 12) | (t >> 20); t *= 0xC741C10Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SocketSink: ring of formatted log records; oldest overwritten when full.
class SocketSink {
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

// ChannelTableShared: reflected CRC table for polynomial 0xFFB4578D.
static const uint32_t kChannelTableShared[256] = {
    0x00000000u, 0x85926706u, 0xF44C6117u, 0x71DE0611u, 0x17F06D35u, 0x92620A33u,
    0xE3BC0C22u, 0x662E6B24u, 0x2FE0DA6Au, 0xAA72BD6Cu, 0xDBACBB7Du, 0x5E3EDC7Bu,
    0x3810B75Fu, 0xBD82D059u, 0xCC5CD648u, 0x49CEB14Eu, 0x5FC1B4D4u, 0xDA53D3D2u,
    0xAB8DD5C3u, 0x2E1FB2C5u, 0x4831D9E1u, 0xCDA3BEE7u, 0xBC7DB8F6u, 0x39EFDFF0u,
    0x70216EBEu, 0xF5B309B8u, 0x846D0FA9u, 0x01FF68AFu, 0x67D1038Bu, 0xE243648Du,
    0x939D629Cu, 0x160F059Au, 0xBF8369A8u, 0x3A110EAEu, 0x4BCF08BFu, 0xCE5D6FB9u,
    0xA873049Du, 0x2DE1639Bu, 0x5C3F658Au, 0xD9AD028Cu, 0x9063B3C2u, 0x15F1D4C4u,
    0x642FD2D5u, 0xE1BDB5D3u, 0x8793DEF7u, 0x0201B9F1u, 0x73DFBFE0u, 0xF64DD8E6u,
    0xE042DD7Cu, 0x65D0BA7Au, 0x140EBC6Bu, 0x919CDB6Du, 0xF7B2B049u, 0x7220D74Fu,
    0x03FED15Eu, 0x866CB658u, 0xCFA20716u, 0x4A306010u, 0x3BEE6601u, 0xBE7C0107u,
    0xD8526A23u, 0x5DC00D25u, 0x2C1E0B34u, 0xA98C6C32u, 0x806E7C4Bu, 0x05FC1B4Du,
    0x74221D5Cu, 0xF1B07A5Au, 0x979E117Eu, 0x120C7678u, 0x63D27069u, 0xE640176Fu,
    0xAF8EA621u, 0x2A1CC127u, 0x5BC2C736u, 0xDE50A030u, 0xB87ECB14u, 0x3DECAC12u,
    0x4C32AA03u, 0xC9A0CD05u, 0xDFAFC89Fu, 0x5A3DAF99u, 0x2BE3A988u, 0xAE71CE8Eu,
    0xC85FA5AAu, 0x4DCDC2ACu, 0x3C13C4BDu, 0xB981A3BBu, 0xF04F12F5u, 0x75DD75F3u,
    0x040373E2u, 0x819114E4u, 0xE7BF7FC0u, 0x622D18C6u, 0x13F31ED7u, 0x966179D1u,
    0x3FED15E3u, 0xBA7F72E5u, 0xCBA174F4u, 0x4E3313F2u, 0x281D78D6u, 0xAD8F1FD0u,
    0xDC5119C1u, 0x59C37EC7u, 0x100DCF89u, 0x959FA88Fu, 0xE441AE9Eu, 0x61D3C998u,
    0x07FDA2BCu, 0x826FC5BAu, 0xF3B1C3ABu, 0x7623A4ADu, 0x602CA137u, 0xE5BEC631u,
    0x9460C020u, 0x11F2A726u, 0x77DCCC02u, 0xF24EAB04u, 0x8390AD15u, 0x0602CA13u,
    0x4FCC7B5Du, 0xCA5E1C5Bu, 0xBB801A4Au, 0x3E127D4Cu, 0x583C1668u, 0xDDAE716Eu,
    0xAC70777Fu, 0x29E21079u, 0xFFB4578Du, 0x7A26308Bu, 0x0BF8369Au, 0x8E6A519Cu,
    0xE8443AB8u, 0x6DD65DBEu, 0x1C085BAFu, 0x999A3CA9u, 0xD0548DE7u, 0x55C6EAE1u,
    0x2418ECF0u, 0xA18A8BF6u, 0xC7A4E0D2u, 0x423687D4u, 0x33E881C5u, 0xB67AE6C3u,
    0xA075E359u, 0x25E7845Fu, 0x5439824Eu, 0xD1ABE548u, 0xB7858E6Cu, 0x3217E96Au,
    0x43C9EF7Bu, 0xC65B887Du, 0x8F953933u, 0x0A075E35u, 0x7BD95824u, 0xFE4B3F22u,
    0x98655406u, 0x1DF73300u, 0x6C293511u, 0xE9BB5217u, 0x40373E25u, 0xC5A55923u,
    0xB47B5F32u, 0x31E93834u, 0x57C75310u, 0xD2553416u, 0xA38B3207u, 0x26195501u,
    0x6FD7E44Fu, 0xEA458349u, 0x9B9B8558u, 0x1E09E25Eu, 0x7827897Au, 0xFDB5EE7Cu,
    0x8C6BE86Du, 0x09F98F6Bu, 0x1FF68AF1u, 0x9A64EDF7u, 0xEBBAEBE6u, 0x6E288CE0u,
    0x0806E7C4u, 0x8D9480C2u, 0xFC4A86D3u, 0x79D8E1D5u, 0x3016509Bu, 0xB584379Du,
    0xC45A318Cu, 0x41C8568Au, 0x27E63DAEu, 0xA2745AA8u, 0xD3AA5CB9u, 0x56383BBFu,
    0x7FDA2BC6u, 0xFA484CC0u, 0x8B964AD1u, 0x0E042DD7u, 0x682A46F3u, 0xEDB821F5u,
    0x9C6627E4u, 0x19F440E2u, 0x503AF1ACu, 0xD5A896AAu, 0xA47690BBu, 0x21E4F7BDu,
    0x47CA9C99u, 0xC258FB9Fu, 0xB386FD8Eu, 0x36149A88u, 0x201B9F12u, 0xA589F814u,
    0xD457FE05u, 0x51C59903u, 0x37EBF227u, 0xB2799521u, 0xC3A79330u, 0x4635F436u,
    0x0FFB4578u, 0x8A69227Eu, 0xFBB7246Fu, 0x7E254369u, 0x180B284Du, 0x9D994F4Bu,
    0xEC47495Au, 0x69D52E5Cu, 0xC059426Eu, 0x45CB2568u, 0x34152379u, 0xB187447Fu,
    0xD7A92F5Bu, 0x523B485Du, 0x23E54E4Cu, 0xA677294Au, 0xEFB99804u, 0x6A2BFF02u,
    0x1BF5F913u, 0x9E679E15u, 0xF849F531u, 0x7DDB9237u, 0x0C059426u, 0x8997F320u,
    0x9F98F6BAu, 0x1A0A91BCu, 0x6BD497ADu, 0xEE46F0ABu, 0x88689B8Fu, 0x0DFAFC89u,
    0x7C24FA98u, 0xF9B69D9Eu, 0xB0782CD0u, 0x35EA4BD6u, 0x44344DC7u, 0xC1A62AC1u,
    0xA78841E5u, 0x221A26E3u, 0x53C420F2u, 0xD65647F4u,
};
inline uint32_t crcChannelTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChannelTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TileSink: ring of formatted log records; oldest overwritten when full.
class TileSink {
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

// HandleMappingLinear: read-only file mapping; falls back to a heap copy when the OS refuses.
class HandleMappingLinear {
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
    ~HandleMappingLinear() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// SocketMappingLite: read-only file mapping; falls back to a heap copy when the OS refuses.
class SocketMappingLite {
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
    ~SocketMappingLite() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

enum class CursorKindPacked : uint16_t {
    Streaming = 0,
    Reliable = 1,
    Trigger = 8,
    Unreliable = 12,
    Shared = 16,
    Locked = 10,
    OneShot = 13,
    Visible = 14,
    Lost = 32,
    Authoritative = 36,
    Stalled = 20,
    Muted = 11,
    Sequenced = 48,
    Sensor = 15,
    Looping = 56,
    Closed = 17,
    Late = 18,
    Acked = 34,
    Duplicate = 19,
    Resident = 76,
    Draining = 21,
    Evicted = 22,
    Sleeping = 23,
    Open = 24,
    Static = 25,
    None = 50,
    Dynamic = 104,
    Dirty = 27,
    Queued = 28,
    Occluded = 29,
    Interpolated = 60,
    Kinematic = 124,
    Staged = 128,
    Ducked = 33,
    Faded = 35,
    Corrected = 37,
    Culled = 38,
    Pending = 39,
    Active = 40
};
inline const char* toString(CursorKindPacked v) {
    switch (v) {
        case CursorKindPacked::Streaming: return "Streaming";
        case CursorKindPacked::Reliable: return "Reliable";
        case CursorKindPacked::Trigger: return "Trigger";
        case CursorKindPacked::Unreliable: return "Unreliable";
        case CursorKindPacked::Shared: return "Shared";
        case CursorKindPacked::Locked: return "Locked";
        case CursorKindPacked::OneShot: return "OneShot";
        case CursorKindPacked::Visible: return "Visible";
        case CursorKindPacked::Lost: return "Lost";
        case CursorKindPacked::Authoritative: return "Authoritative";
        case CursorKindPacked::Stalled: return "Stalled";
        case CursorKindPacked::Muted: return "Muted";
        case CursorKindPacked::Sequenced: return "Sequenced";
        case CursorKindPacked::Sensor: return "Sensor";
        case CursorKindPacked::Looping: return "Looping";
        case CursorKindPacked::Closed: return "Closed";
        case CursorKindPacked::Late: return "Late";
        case CursorKindPacked::Acked: return "Acked";
        case CursorKindPacked::Duplicate: return "Duplicate";
        case CursorKindPacked::Resident: return "Resident";
        case CursorKindPacked::Draining: return "Draining";
        case CursorKindPacked::Evicted: return "Evicted";
        case CursorKindPacked::Sleeping: return "Sleeping";
        case CursorKindPacked::Open: return "Open";
        case CursorKindPacked::Static: return "Static";
        case CursorKindPacked::None: return "None";
        case CursorKindPacked::Dynamic: return "Dynamic";
        case CursorKindPacked::Dirty: return "Dirty";
        case CursorKindPacked::Queued: return "Queued";
        case CursorKindPacked::Occluded: return "Occluded";
        case CursorKindPacked::Interpolated: return "Interpolated";
        case CursorKindPacked::Kinematic: return "Kinematic";
        case CursorKindPacked::Staged: return "Staged";
        case CursorKindPacked::Ducked: return "Ducked";
        case CursorKindPacked::Faded: return "Faded";
        case CursorKindPacked::Corrected: return "Corrected";
        case CursorKindPacked::Culled: return "Culled";
        case CursorKindPacked::Pending: return "Pending";
        case CursorKindPacked::Active: return "Active";
    }
    return "?";
}

enum class EpochKind : uint16_t {
    Ready = 0,
    Culled = 2,
    Acked = 4,
    Staged = 6,
    Authoritative = 5,
    Stalled = 7,
    Ducked = 12,
    Streaming = 8,
    Faded = 9,
    Evicted = 36,
    Looping = 40,
    Muted = 11,
    Corrected = 48,
    Clean = 13,
    Duplicate = 14,
    Interpolated = 30,
    Unreliable = 32,
    Ordered = 17,
    Visible = 37,
    Sequenced = 19,
    Dirty = 20
};
inline const char* toString(EpochKind v) {
    switch (v) {
        case EpochKind::Ready: return "Ready";
        case EpochKind::Culled: return "Culled";
        case EpochKind::Acked: return "Acked";
        case EpochKind::Staged: return "Staged";
        case EpochKind::Authoritative: return "Authoritative";
        case EpochKind::Stalled: return "Stalled";
        case EpochKind::Ducked: return "Ducked";
        case EpochKind::Streaming: return "Streaming";
        case EpochKind::Faded: return "Faded";
        case EpochKind::Evicted: return "Evicted";
        case EpochKind::Looping: return "Looping";
        case EpochKind::Muted: return "Muted";
        case EpochKind::Corrected: return "Corrected";
        case EpochKind::Clean: return "Clean";
        case EpochKind::Duplicate: return "Duplicate";
        case EpochKind::Interpolated: return "Interpolated";
        case EpochKind::Unreliable: return "Unreliable";
        case EpochKind::Ordered: return "Ordered";
        case EpochKind::Visible: return "Visible";
        case EpochKind::Sequenced: return "Sequenced";
        case EpochKind::Dirty: return "Dirty";
    }
    return "?";
}

} // namespace ath::platform
