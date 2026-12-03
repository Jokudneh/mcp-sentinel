// src/platform/posix/shard_writer_017b.cpp
// ath engine 41.30-beta -- platform/posix
#include <memory>
#include <thread>
#include <new>
#include <array>
#include <cstdlib>
#include <algorithm>
#include <mutex>
#include <atomic>
#include <utility>
#include <cstdint>

namespace ath::platform {

static constexpr const char* kBuild_017b = "41.30-beta";

// GlyphTable: reflected CRC table for polynomial 0xED3E2511.
static const uint32_t kGlyphTable[256] = {
    0x00000000u, 0x60EC418Du, 0xC1D8831Au, 0xA134C297u, 0x59CD4C17u, 0x39210D9Au,
    0x9815CF0Du, 0xF8F98E80u, 0xB39A982Eu, 0xD376D9A3u, 0x72421B34u, 0x12AE5AB9u,
    0xEA57D439u, 0x8ABB95B4u, 0x2B8F5723u, 0x4B6316AEu, 0xBD497A7Fu, 0xDDA53BF2u,
    0x7C91F965u, 0x1C7DB8E8u, 0xE4843668u, 0x846877E5u, 0x255CB572u, 0x45B0F4FFu,
    0x0ED3E251u, 0x6E3FA3DCu, 0xCF0B614Bu, 0xAFE720C6u, 0x571EAE46u, 0x37F2EFCBu,
    0x96C62D5Cu, 0xF62A6CD1u, 0xA0EEBEDDu, 0xC002FF50u, 0x61363DC7u, 0x01DA7C4Au,
    0xF923F2CAu, 0x99CFB347u, 0x38FB71D0u, 0x5817305Du, 0x137426F3u, 0x7398677Eu,
    0xD2ACA5E9u, 0xB240E464u, 0x4AB96AE4u, 0x2A552B69u, 0x8B61E9FEu, 0xEB8DA873u,
    0x1DA7C4A2u, 0x7D4B852Fu, 0xDC7F47B8u, 0xBC930635u, 0x446A88B5u, 0x2486C938u,
    0x85B20BAFu, 0xE55E4A22u, 0xAE3D5C8Cu, 0xCED11D01u, 0x6FE5DF96u, 0x0F099E1Bu,
    0xF7F0109Bu, 0x971C5116u, 0x36289381u, 0x56C4D20Cu, 0x9BA13799u, 0xFB4D7614u,
    0x5A79B483u, 0x3A95F50Eu, 0xC26C7B8Eu, 0xA2803A03u, 0x03B4F894u, 0x6358B919u,
    0x283BAFB7u, 0x48D7EE3Au, 0xE9E32CADu, 0x890F6D20u, 0x71F6E3A0u, 0x111AA22Du,
    0xB02E60BAu, 0xD0C22137u, 0x26E84DE6u, 0x46040C6Bu, 0xE730CEFCu, 0x87DC8F71u,
    0x7F2501F1u, 0x1FC9407Cu, 0xBEFD82EBu, 0xDE11C366u, 0x9572D5C8u, 0xF59E9445u,
    0x54AA56D2u, 0x3446175Fu, 0xCCBF99DFu, 0xAC53D852u, 0x0D671AC5u, 0x6D8B5B48u,
    0x3B4F8944u, 0x5BA3C8C9u, 0xFA970A5Eu, 0x9A7B4BD3u, 0x6282C553u, 0x026E84DEu,
    0xA35A4649u, 0xC3B607C4u, 0x88D5116Au, 0xE83950E7u, 0x490D9270u, 0x29E1D3FDu,
    0xD1185D7Du, 0xB1F41CF0u, 0x10C0DE67u, 0x702C9FEAu, 0x8606F33Bu, 0xE6EAB2B6u,
    0x47DE7021u, 0x273231ACu, 0xDFCBBF2Cu, 0xBF27FEA1u, 0x1E133C36u, 0x7EFF7DBBu,
    0x359C6B15u, 0x55702A98u, 0xF444E80Fu, 0x94A8A982u, 0x6C512702u, 0x0CBD668Fu,
    0xAD89A418u, 0xCD65E595u, 0xED3E2511u, 0x8DD2649Cu, 0x2CE6A60Bu, 0x4C0AE786u,
    0xB4F36906u, 0xD41F288Bu, 0x752BEA1Cu, 0x15C7AB91u, 0x5EA4BD3Fu, 0x3E48FCB2u,
    0x9F7C3E25u, 0xFF907FA8u, 0x0769F128u, 0x6785B0A5u, 0xC6B17232u, 0xA65D33BFu,
    0x50775F6Eu, 0x309B1EE3u, 0x91AFDC74u, 0xF1439DF9u, 0x09BA1379u, 0x695652F4u,
    0xC8629063u, 0xA88ED1EEu, 0xE3EDC740u, 0x830186CDu, 0x2235445Au, 0x42D905D7u,
    0xBA208B57u, 0xDACCCADAu, 0x7BF8084Du, 0x1B1449C0u, 0x4DD09BCCu, 0x2D3CDA41u,
    0x8C0818D6u, 0xECE4595Bu, 0x141DD7DBu, 0x74F19656u, 0xD5C554C1u, 0xB529154Cu,
    0xFE4A03E2u, 0x9EA6426Fu, 0x3F9280F8u, 0x5F7EC175u, 0xA7874FF5u, 0xC76B0E78u,
    0x665FCCEFu, 0x06B38D62u, 0xF099E1B3u, 0x9075A03Eu, 0x314162A9u, 0x51AD2324u,
    0xA954ADA4u, 0xC9B8EC29u, 0x688C2EBEu, 0x08606F33u, 0x4303799Du, 0x23EF3810u,
    0x82DBFA87u, 0xE237BB0Au, 0x1ACE358Au, 0x7A227407u, 0xDB16B690u, 0xBBFAF71Du,
    0x769F1288u, 0x16735305u, 0xB7479192u, 0xD7ABD01Fu, 0x2F525E9Fu, 0x4FBE1F12u,
    0xEE8ADD85u, 0x8E669C08u, 0xC5058AA6u, 0xA5E9CB2Bu, 0x04DD09BCu, 0x64314831u,
    0x9CC8C6B1u, 0xFC24873Cu, 0x5D1045ABu, 0x3DFC0426u, 0xCBD668F7u, 0xAB3A297Au,
    0x0A0EEBEDu, 0x6AE2AA60u, 0x921B24E0u, 0xF2F7656Du, 0x53C3A7FAu, 0x332FE677u,
    0x784CF0D9u, 0x18A0B154u, 0xB99473C3u, 0xD978324Eu, 0x2181BCCEu, 0x416DFD43u,
    0xE0593FD4u, 0x80B57E59u, 0xD671AC55u, 0xB69DEDD8u, 0x17A92F4Fu, 0x77456EC2u,
    0x8FBCE042u, 0xEF50A1CFu, 0x4E646358u, 0x2E8822D5u, 0x65EB347Bu, 0x050775F6u,
    0xA433B761u, 0xC4DFF6ECu, 0x3C26786Cu, 0x5CCA39E1u, 0xFDFEFB76u, 0x9D12BAFBu,
    0x6B38D62Au, 0x0BD497A7u, 0xAAE05530u, 0xCA0C14BDu, 0x32F59A3Du, 0x5219DBB0u,
    0xF32D1927u, 0x93C158AAu, 0xD8A24E04u, 0xB84E0F89u, 0x197ACD1Eu, 0x79968C93u,
    0x816F0213u, 0xE183439Eu, 0x40B78109u, 0x205BC084u,
};
inline uint32_t crcGlyphTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kGlyphTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashEntryMix(const void* data, size_t n, uint32_t seed = 0xD956DFBDu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x5C81EE25u; k = (k << 11) | (k >> 21); k *= 0xDBEF675Bu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x61E92C0Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x5C81EE25u; t = (t << 11) | (t >> 21); t *= 0xDBEF675Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashPacketMix(const void* data, size_t n, uint32_t seed = 0xF266F86Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x4556FECBu; k = (k << 13) | (k >> 19); k *= 0xB50705D7u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x129FA0D2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x4556FECBu; t = (t << 13) | (t >> 19); t *= 0xB50705D7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EntryMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class EntryMapping {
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
    ~EntryMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashTokenMixOrdered(const void* data, size_t n, uint32_t seed = 0x728494EAu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF92918F3u; k = (k << 12) | (k >> 20); k *= 0x72AEA2E9u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x3E1891B8u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF92918F3u; t = (t << 12) | (t >> 20); t *= 0x72AEA2E9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BucketSinkSparse: ring of formatted log records; oldest overwritten when full.
class BucketSinkSparse {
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

// CursorSinkStable: ring of formatted log records; oldest overwritten when full.
class CursorSinkStable {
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

// TicketSinkLite: ring of formatted log records; oldest overwritten when full.
class TicketSinkLite {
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

enum class ReplicaStateMt : uint16_t {
    Pending = 0,
    Queued = 1,
    None = 2,
    Resident = 12,
    Muted = 4,
    Late = 20,
    Idle = 6,
    Closed = 14,
    Awake = 8,
    Dynamic = 18,
    Resolved = 10,
    Interpolated = 11,
    Shared = 48,
    Unique = 13,
    Sleeping = 15,
    Draining = 30,
    Reliable = 16,
    Retired = 68,
    Staged = 19,
    Static = 76,
    Authoritative = 21,
    Ready = 22,
    Visible = 23,
    Active = 92,
    Faded = 24,
    Evicted = 25,
    Acked = 52,
    Unreliable = 54,
    Sequenced = 28
};
inline const char* toString(ReplicaStateMt v) {
    switch (v) {
        case ReplicaStateMt::Pending: return "Pending";
        case ReplicaStateMt::Queued: return "Queued";
        case ReplicaStateMt::None: return "None";
        case ReplicaStateMt::Resident: return "Resident";
        case ReplicaStateMt::Muted: return "Muted";
        case ReplicaStateMt::Late: return "Late";
        case ReplicaStateMt::Idle: return "Idle";
        case ReplicaStateMt::Closed: return "Closed";
        case ReplicaStateMt::Awake: return "Awake";
        case ReplicaStateMt::Dynamic: return "Dynamic";
        case ReplicaStateMt::Resolved: return "Resolved";
        case ReplicaStateMt::Interpolated: return "Interpolated";
        case ReplicaStateMt::Shared: return "Shared";
        case ReplicaStateMt::Unique: return "Unique";
        case ReplicaStateMt::Sleeping: return "Sleeping";
        case ReplicaStateMt::Draining: return "Draining";
        case ReplicaStateMt::Reliable: return "Reliable";
        case ReplicaStateMt::Retired: return "Retired";
        case ReplicaStateMt::Staged: return "Staged";
        case ReplicaStateMt::Static: return "Static";
        case ReplicaStateMt::Authoritative: return "Authoritative";
        case ReplicaStateMt::Ready: return "Ready";
        case ReplicaStateMt::Visible: return "Visible";
        case ReplicaStateMt::Active: return "Active";
        case ReplicaStateMt::Faded: return "Faded";
        case ReplicaStateMt::Evicted: return "Evicted";
        case ReplicaStateMt::Acked: return "Acked";
        case ReplicaStateMt::Unreliable: return "Unreliable";
        case ReplicaStateMt::Sequenced: return "Sequenced";
    }
    return "?";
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// TileMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class TileMapping {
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
    ~TileMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// NodeSinkPacked: ring of formatted log records; oldest overwritten when full.
class NodeSinkPacked {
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

inline uint32_t hashGlyphMixMt(const void* data, size_t n, uint32_t seed = 0x4F1BF1E3u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x844D9F3Fu; k = (k << 11) | (k >> 21); k *= 0xB4A20B03u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x2D442027u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x844D9F3Fu; t = (t << 11) | (t >> 21); t *= 0xB4A20B03u;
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
    uint32_t pageSize() const { return 16384; }
    ~FenceMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashProbeMix(const void* data, size_t n, uint32_t seed = 0x26012EE1u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3F3806C7u; k = (k << 14) | (k >> 18); k *= 0x1A9DBFDFu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x5D4F56DBu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3F3806C7u; t = (t << 14) | (t >> 18); t *= 0x1A9DBFDFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class LayerMode : uint16_t {
    Sleeping = 0,
    Ducked = 4,
    Dirty = 5,
    Unique = 6,
    Queued = 7,
    Ordered = 8,
    Predicted = 9,
    Interpolated = 28,
    Visible = 10,
    Locked = 36,
    Resolved = 40,
    Active = 11,
    Ready = 24,
    Streaming = 52,
    Acked = 14,
    None = 15,
    Staged = 32,
    Evicted = 68,
    Occluded = 37,
    Static = 19,
    OneShot = 20,
    Pending = 42,
    Lost = 22,
    Clean = 23,
    Sensor = 25,
    Trigger = 26,
    Open = 53
};
inline const char* toString(LayerMode v) {
    switch (v) {
        case LayerMode::Sleeping: return "Sleeping";
        case LayerMode::Ducked: return "Ducked";
        case LayerMode::Dirty: return "Dirty";
        case LayerMode::Unique: return "Unique";
        case LayerMode::Queued: return "Queued";
        case LayerMode::Ordered: return "Ordered";
        case LayerMode::Predicted: return "Predicted";
        case LayerMode::Interpolated: return "Interpolated";
        case LayerMode::Visible: return "Visible";
        case LayerMode::Locked: return "Locked";
        case LayerMode::Resolved: return "Resolved";
        case LayerMode::Active: return "Active";
        case LayerMode::Ready: return "Ready";
        case LayerMode::Streaming: return "Streaming";
        case LayerMode::Acked: return "Acked";
        case LayerMode::None: return "None";
        case LayerMode::Staged: return "Staged";
        case LayerMode::Evicted: return "Evicted";
        case LayerMode::Occluded: return "Occluded";
        case LayerMode::Static: return "Static";
        case LayerMode::OneShot: return "OneShot";
        case LayerMode::Pending: return "Pending";
        case LayerMode::Lost: return "Lost";
        case LayerMode::Clean: return "Clean";
        case LayerMode::Sensor: return "Sensor";
        case LayerMode::Trigger: return "Trigger";
        case LayerMode::Open: return "Open";
    }
    return "?";
}

inline uint32_t hashFrameMix(const void* data, size_t n, uint32_t seed = 0x5ECD2950u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD617F311u; k = (k << 13) | (k >> 19); k *= 0x4BF2987Fu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x543A18C7u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD617F311u; t = (t << 13) | (t >> 19); t *= 0x4BF2987Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LayerVecDense: 3-component vector helpers.
struct LayerVecDense { float x, y, z; };
inline LayerVecDense operator+(LayerVecDense a, LayerVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVecDense operator-(LayerVecDense a, LayerVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVecDense operator*(LayerVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVecDense a, LayerVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVecDense cross(LayerVecDense a, LayerVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVecDense a) { return std::sqrt(dot(a, a)); }
inline LayerVecDense normalize(LayerVecDense a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : LayerVecDense{0, 0, 0}; }
inline LayerVecDense lerp(LayerVecDense a, LayerVecDense b, float t) { return a + (b - a) * t; }

// SlotSinkLocal: ring of formatted log records; oldest overwritten when full.
class SlotSinkLocal {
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

// GlyphMappingSparse: read-only file mapping; falls back to a heap copy when the OS refuses.
class GlyphMappingSparse {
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
    ~GlyphMappingSparse() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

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

// PixelTable: reflected CRC table for polynomial 0xE9E769B1.
static const uint32_t kPixelTable[256] = {
    0x00000000u, 0x1699F395u, 0x2D33E72Au, 0x3BAA14BFu, 0x5A67CE54u, 0x4CFE3DC1u,
    0x7754297Eu, 0x61CDDAEBu, 0xB4CF9CA8u, 0xA2566F3Du, 0x99FC7B82u, 0x8F658817u,
    0xEEA852FCu, 0xF831A169u, 0xC39BB5D6u, 0xD5024643u, 0xBA51EA33u, 0xACC819A6u,
    0x97620D19u, 0x81FBFE8Cu, 0xE0362467u, 0xF6AFD7F2u, 0xCD05C34Du, 0xDB9C30D8u,
    0x0E9E769Bu, 0x1807850Eu, 0x23AD91B1u, 0x35346224u, 0x54F9B8CFu, 0x42604B5Au,
    0x79CA5FE5u, 0x6F53AC70u, 0xA76D0705u, 0xB1F4F490u, 0x8A5EE02Fu, 0x9CC713BAu,
    0xFD0AC951u, 0xEB933AC4u, 0xD0392E7Bu, 0xC6A0DDEEu, 0x13A29BADu, 0x053B6838u,
    0x3E917C87u, 0x28088F12u, 0x49C555F9u, 0x5F5CA66Cu, 0x64F6B2D3u, 0x726F4146u,
    0x1D3CED36u, 0x0BA51EA3u, 0x300F0A1Cu, 0x2696F989u, 0x475B2362u, 0x51C2D0F7u,
    0x6A68C448u, 0x7CF137DDu, 0xA9F3719Eu, 0xBF6A820Bu, 0x84C096B4u, 0x92596521u,
    0xF394BFCAu, 0xE50D4C5Fu, 0xDEA758E0u, 0xC83EAB75u, 0x9D14DD69u, 0x8B8D2EFCu,
    0xB0273A43u, 0xA6BEC9D6u, 0xC773133Du, 0xD1EAE0A8u, 0xEA40F417u, 0xFCD90782u,
    0x29DB41C1u, 0x3F42B254u, 0x04E8A6EBu, 0x1271557Eu, 0x73BC8F95u, 0x65257C00u,
    0x5E8F68BFu, 0x48169B2Au, 0x2745375Au, 0x31DCC4CFu, 0x0A76D070u, 0x1CEF23E5u,
    0x7D22F90Eu, 0x6BBB0A9Bu, 0x50111E24u, 0x4688EDB1u, 0x938AABF2u, 0x85135867u,
    0xBEB94CD8u, 0xA820BF4Du, 0xC9ED65A6u, 0xDF749633u, 0xE4DE828Cu, 0xF2477119u,
    0x3A79DA6Cu, 0x2CE029F9u, 0x174A3D46u, 0x01D3CED3u, 0x601E1438u, 0x7687E7ADu,
    0x4D2DF312u, 0x5BB40087u, 0x8EB646C4u, 0x982FB551u, 0xA385A1EEu, 0xB51C527Bu,
    0xD4D18890u, 0xC2487B05u, 0xF9E26FBAu, 0xEF7B9C2Fu, 0x8028305Fu, 0x96B1C3CAu,
    0xAD1BD775u, 0xBB8224E0u, 0xDA4FFE0Bu, 0xCCD60D9Eu, 0xF77C1921u, 0xE1E5EAB4u,
    0x34E7ACF7u, 0x227E5F62u, 0x19D44BDDu, 0x0F4DB848u, 0x6E8062A3u, 0x78199136u,
    0x43B38589u, 0x552A761Cu, 0xE9E769B1u, 0xFF7E9A24u, 0xC4D48E9Bu, 0xD24D7D0Eu,
    0xB380A7E5u, 0xA5195470u, 0x9EB340CFu, 0x882AB35Au, 0x5D28F519u, 0x4BB1068Cu,
    0x701B1233u, 0x6682E1A6u, 0x074F3B4Du, 0x11D6C8D8u, 0x2A7CDC67u, 0x3CE52FF2u,
    0x53B68382u, 0x452F7017u, 0x7E8564A8u, 0x681C973Du, 0x09D14DD6u, 0x1F48BE43u,
    0x24E2AAFCu, 0x327B5969u, 0xE7791F2Au, 0xF1E0ECBFu, 0xCA4AF800u, 0xDCD30B95u,
    0xBD1ED17Eu, 0xAB8722EBu, 0x902D3654u, 0x86B4C5C1u, 0x4E8A6EB4u, 0x58139D21u,
    0x63B9899Eu, 0x75207A0Bu, 0x14EDA0E0u, 0x02745375u, 0x39DE47CAu, 0x2F47B45Fu,
    0xFA45F21Cu, 0xECDC0189u, 0xD7761536u, 0xC1EFE6A3u, 0xA0223C48u, 0xB6BBCFDDu,
    0x8D11DB62u, 0x9B8828F7u, 0xF4DB8487u, 0xE2427712u, 0xD9E863ADu, 0xCF719038u,
    0xAEBC4AD3u, 0xB825B946u, 0x838FADF9u, 0x95165E6Cu, 0x4014182Fu, 0x568DEBBAu,
    0x6D27FF05u, 0x7BBE0C90u, 0x1A73D67Bu, 0x0CEA25EEu, 0x37403151u, 0x21D9C2C4u,
    0x74F3B4D8u, 0x626A474Du, 0x59C053F2u, 0x4F59A067u, 0x2E947A8Cu, 0x380D8919u,
    0x03A79DA6u, 0x153E6E33u, 0xC03C2870u, 0xD6A5DBE5u, 0xED0FCF5Au, 0xFB963CCFu,
    0x9A5BE624u, 0x8CC215B1u, 0xB768010Eu, 0xA1F1F29Bu, 0xCEA25EEBu, 0xD83BAD7Eu,
    0xE391B9C1u, 0xF5084A54u, 0x94C590BFu, 0x825C632Au, 0xB9F67795u, 0xAF6F8400u,
    0x7A6DC243u, 0x6CF431D6u, 0x575E2569u, 0x41C7D6FCu, 0x200A0C17u, 0x3693FF82u,
    0x0D39EB3Du, 0x1BA018A8u, 0xD39EB3DDu, 0xC5074048u, 0xFEAD54F7u, 0xE834A762u,
    0x89F97D89u, 0x9F608E1Cu, 0xA4CA9AA3u, 0xB2536936u, 0x67512F75u, 0x71C8DCE0u,
    0x4A62C85Fu, 0x5CFB3BCAu, 0x3D36E121u, 0x2BAF12B4u, 0x1005060Bu, 0x069CF59Eu,
    0x69CF59EEu, 0x7F56AA7Bu, 0x44FCBEC4u, 0x52654D51u, 0x33A897BAu, 0x2531642Fu,
    0x1E9B7090u, 0x08028305u, 0xDD00C546u, 0xCB9936D3u, 0xF033226Cu, 0xE6AAD1F9u,
    0x87670B12u, 0x91FEF887u, 0xAA54EC38u, 0xBCCD1FADu,
};
inline uint32_t crcPixelTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPixelTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// EntryMappingStable: read-only file mapping; falls back to a heap copy when the OS refuses.
class EntryMappingStable {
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
    ~EntryMappingStable() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// InputMappingLinear: read-only file mapping; falls back to a heap copy when the OS refuses.
class InputMappingLinear {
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
    ~InputMappingLinear() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

} // namespace ath::platform
