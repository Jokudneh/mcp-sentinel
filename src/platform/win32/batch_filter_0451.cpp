// src/platform/win32/batch_filter_0451.cpp
// ath engine 41.30-beta -- platform/win32
#include <memory>
#include <array>
#include <functional>
#include <string>
#include <cstdint>
#include <cstring>
#include <atomic>
#include <thread>
#include <condition_variable>
#include <new>
#include "ath/audio/entry_mixer_0df1.h"
#include "ath/ui/island_arena_0601.h"
#include "ath/audio/region_grid_03d0.h"

namespace ath::platform {

static constexpr const char* kBuild_0451 = "41.30-beta";

inline uint32_t hashCellMix(const void* data, size_t n, uint32_t seed = 0xAF5EC8C3u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x62B4B2B9u; k = (k << 16) | (k >> 16); k *= 0xC27B59CBu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x43C981A5u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x62B4B2B9u; t = (t << 16) | (t >> 16); t *= 0xC27B59CBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ProbeSinkMt: ring of formatted log records; oldest overwritten when full.
class ProbeSinkMt {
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

// SocketSinkShared: ring of formatted log records; oldest overwritten when full.
class SocketSinkShared {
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

// CellMappingSparse: read-only file mapping; falls back to a heap copy when the OS refuses.
class CellMappingSparse {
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
    ~CellMappingSparse() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// RegionMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class RegionMapping {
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
    ~RegionMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashBoneMixMt(const void* data, size_t n, uint32_t seed = 0x9FBD2C01u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x4F5A011Bu; k = (k << 14) | (k >> 18); k *= 0x401C4F1Du;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x197F8119u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x4F5A011Bu; t = (t << 14) | (t >> 18); t *= 0x401C4F1Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashVoiceMix(const void* data, size_t n, uint32_t seed = 0x4F52097Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC62F7F5Fu; k = (k << 17) | (k >> 15); k *= 0x2F9357ABu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xB8FAB312u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC62F7F5Fu; t = (t << 17) | (t >> 15); t *= 0x2F9357ABu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BoneTableOrdered: reflected CRC table for polynomial 0x2B824A3B.
static const uint32_t kBoneTableOrdered[256] = {
    0x00000000u, 0x1D609E8Cu, 0x3AC13D18u, 0x27A1A394u, 0x2286EE47u, 0x3FE670CBu,
    0x1847D35Fu, 0x05274DD3u, 0x120948F9u, 0x0F69D675u, 0x28C875E1u, 0x35A8EB6Du,
    0x308FA6BEu, 0x2DEF3832u, 0x0A4E9BA6u, 0x172E052Au, 0x241291F2u, 0x39720F7Eu,
    0x1ED3ACEAu, 0x03B33266u, 0x06947FB5u, 0x1BF4E139u, 0x3C5542ADu, 0x2135DC21u,
    0x361BD90Bu, 0x2B7B4787u, 0x0CDAE413u, 0x11BA7A9Fu, 0x149D374Cu, 0x09FDA9C0u,
    0x2E5C0A54u, 0x333C94D8u, 0x1F21B793u, 0x0241291Fu, 0x25E08A8Bu, 0x38801407u,
    0x3DA759D4u, 0x20C7C758u, 0x076664CCu, 0x1A06FA40u, 0x0D28FF6Au, 0x104861E6u,
    0x37E9C272u, 0x2A895CFEu, 0x2FAE112Du, 0x32CE8FA1u, 0x156F2C35u, 0x080FB2B9u,
    0x3B332661u, 0x2653B8EDu, 0x01F21B79u, 0x1C9285F5u, 0x19B5C826u, 0x04D556AAu,
    0x2374F53Eu, 0x3E146BB2u, 0x293A6E98u, 0x345AF014u, 0x13FB5380u, 0x0E9BCD0Cu,
    0x0BBC80DFu, 0x16DC1E53u, 0x317DBDC7u, 0x2C1D234Bu, 0x3E436F26u, 0x2323F1AAu,
    0x0482523Eu, 0x19E2CCB2u, 0x1CC58161u, 0x01A51FEDu, 0x2604BC79u, 0x3B6422F5u,
    0x2C4A27DFu, 0x312AB953u, 0x168B1AC7u, 0x0BEB844Bu, 0x0ECCC998u, 0x13AC5714u,
    0x340DF480u, 0x296D6A0Cu, 0x1A51FED4u, 0x07316058u, 0x2090C3CCu, 0x3DF05D40u,
    0x38D71093u, 0x25B78E1Fu, 0x02162D8Bu, 0x1F76B307u, 0x0858B62Du, 0x153828A1u,
    0x32998B35u, 0x2FF915B9u, 0x2ADE586Au, 0x37BEC6E6u, 0x101F6572u, 0x0D7FFBFEu,
    0x2162D8B5u, 0x3C024639u, 0x1BA3E5ADu, 0x06C37B21u, 0x03E436F2u, 0x1E84A87Eu,
    0x39250BEAu, 0x24459566u, 0x336B904Cu, 0x2E0B0EC0u, 0x09AAAD54u, 0x14CA33D8u,
    0x11ED7E0Bu, 0x0C8DE087u, 0x2B2C4313u, 0x364CDD9Fu, 0x05704947u, 0x1810D7CBu,
    0x3FB1745Fu, 0x22D1EAD3u, 0x27F6A700u, 0x3A96398Cu, 0x1D379A18u, 0x00570494u,
    0x177901BEu, 0x0A199F32u, 0x2DB83CA6u, 0x30D8A22Au, 0x35FFEFF9u, 0x289F7175u,
    0x0F3ED2E1u, 0x125E4C6Du, 0x2B824A3Bu, 0x36E2D4B7u, 0x11437723u, 0x0C23E9AFu,
    0x0904A47Cu, 0x14643AF0u, 0x33C59964u, 0x2EA507E8u, 0x398B02C2u, 0x24EB9C4Eu,
    0x034A3FDAu, 0x1E2AA156u, 0x1B0DEC85u, 0x066D7209u, 0x21CCD19Du, 0x3CAC4F11u,
    0x0F90DBC9u, 0x12F04545u, 0x3551E6D1u, 0x2831785Du, 0x2D16358Eu, 0x3076AB02u,
    0x17D70896u, 0x0AB7961Au, 0x1D999330u, 0x00F90DBCu, 0x2758AE28u, 0x3A3830A4u,
    0x3F1F7D77u, 0x227FE3FBu, 0x05DE406Fu, 0x18BEDEE3u, 0x34A3FDA8u, 0x29C36324u,
    0x0E62C0B0u, 0x13025E3Cu, 0x162513EFu, 0x0B458D63u, 0x2CE42EF7u, 0x3184B07Bu,
    0x26AAB551u, 0x3BCA2BDDu, 0x1C6B8849u, 0x010B16C5u, 0x042C5B16u, 0x194CC59Au,
    0x3EED660Eu, 0x238DF882u, 0x10B16C5Au, 0x0DD1F2D6u, 0x2A705142u, 0x3710CFCEu,
    0x3237821Du, 0x2F571C91u, 0x08F6BF05u, 0x15962189u, 0x02B824A3u, 0x1FD8BA2Fu,
    0x387919BBu, 0x25198737u, 0x203ECAE4u, 0x3D5E5468u, 0x1AFFF7FCu, 0x079F6970u,
    0x15C1251Du, 0x08A1BB91u, 0x2F001805u, 0x32608689u, 0x3747CB5Au, 0x2A2755D6u,
    0x0D86F642u, 0x10E668CEu, 0x07C86DE4u, 0x1AA8F368u, 0x3D0950FCu, 0x2069CE70u,
    0x254E83A3u, 0x382E1D2Fu, 0x1F8FBEBBu, 0x02EF2037u, 0x31D3B4EFu, 0x2CB32A63u,
    0x0B1289F7u, 0x1672177Bu, 0x13555AA8u, 0x0E35C424u, 0x299467B0u, 0x34F4F93Cu,
    0x23DAFC16u, 0x3EBA629Au, 0x191BC10Eu, 0x047B5F82u, 0x015C1251u, 0x1C3C8CDDu,
    0x3B9D2F49u, 0x26FDB1C5u, 0x0AE0928Eu, 0x17800C02u, 0x3021AF96u, 0x2D41311Au,
    0x28667CC9u, 0x3506E245u, 0x12A741D1u, 0x0FC7DF5Du, 0x18E9DA77u, 0x058944FBu,
    0x2228E76Fu, 0x3F4879E3u, 0x3A6F3430u, 0x270FAABCu, 0x00AE0928u, 0x1DCE97A4u,
    0x2EF2037Cu, 0x33929DF0u, 0x14333E64u, 0x0953A0E8u, 0x0C74ED3Bu, 0x111473B7u,
    0x36B5D023u, 0x2BD54EAFu, 0x3CFB4B85u, 0x219BD509u, 0x063A769Du, 0x1B5AE811u,
    0x1E7DA5C2u, 0x031D3B4Eu, 0x24BC98DAu, 0x39DC0656u,
};
inline uint32_t crcBoneTableOrdered(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBoneTableOrdered[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// CursorMappingLite: read-only file mapping; falls back to a heap copy when the OS refuses.
class CursorMappingLite {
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
    ~CursorMappingLite() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashShardMix(const void* data, size_t n, uint32_t seed = 0x3BFD4C4Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xCD140823u; k = (k << 14) | (k >> 18); k *= 0x6E7F2F65u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x5B4514C8u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xCD140823u; t = (t << 14) | (t >> 18); t *= 0x6E7F2F65u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BucketMappingDense: read-only file mapping; falls back to a heap copy when the OS refuses.
class BucketMappingDense {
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
    ~BucketMappingDense() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// AnchorSinkEx: ring of formatted log records; oldest overwritten when full.
class AnchorSinkEx {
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

// FenceSinkStable: ring of formatted log records; oldest overwritten when full.
class FenceSinkStable {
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

// BoneVec: 3-component vector helpers.
struct BoneVec { float x, y, z; };
inline BoneVec operator+(BoneVec a, BoneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVec operator-(BoneVec a, BoneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVec operator*(BoneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVec a, BoneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVec cross(BoneVec a, BoneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVec a) { return std::sqrt(dot(a, a)); }
inline BoneVec normalize(BoneVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : BoneVec{0, 0, 0}; }
inline BoneVec lerp(BoneVec a, BoneVec b, float t) { return a + (b - a) * t; }

enum class BucketKindFast : uint16_t {
    Ducked = 0,
    Ready = 4,
    OneShot = 8,
    Trigger = 3,
    Kinematic = 5,
    Static = 10,
    Clean = 24,
    Visible = 7,
    Late = 9,
    Stalled = 11,
    Interpolated = 12,
    Dirty = 13,
    Faded = 14,
    Retired = 15,
    Sensor = 28,
    Lost = 16,
    Unique = 32,
    Ordered = 17,
    Evicted = 72,
    Pending = 19,
    Occluded = 40,
    Closed = 21,
    Open = 44,
    Shared = 46,
    Predicted = 25,
    Sleeping = 26,
    Duplicate = 52,
    Authoritative = 108
};
inline const char* toString(BucketKindFast v) {
    switch (v) {
        case BucketKindFast::Ducked: return "Ducked";
        case BucketKindFast::Ready: return "Ready";
        case BucketKindFast::OneShot: return "OneShot";
        case BucketKindFast::Trigger: return "Trigger";
        case BucketKindFast::Kinematic: return "Kinematic";
        case BucketKindFast::Static: return "Static";
        case BucketKindFast::Clean: return "Clean";
        case BucketKindFast::Visible: return "Visible";
        case BucketKindFast::Late: return "Late";
        case BucketKindFast::Stalled: return "Stalled";
        case BucketKindFast::Interpolated: return "Interpolated";
        case BucketKindFast::Dirty: return "Dirty";
        case BucketKindFast::Faded: return "Faded";
        case BucketKindFast::Retired: return "Retired";
        case BucketKindFast::Sensor: return "Sensor";
        case BucketKindFast::Lost: return "Lost";
        case BucketKindFast::Unique: return "Unique";
        case BucketKindFast::Ordered: return "Ordered";
        case BucketKindFast::Evicted: return "Evicted";
        case BucketKindFast::Pending: return "Pending";
        case BucketKindFast::Occluded: return "Occluded";
        case BucketKindFast::Closed: return "Closed";
        case BucketKindFast::Open: return "Open";
        case BucketKindFast::Shared: return "Shared";
        case BucketKindFast::Predicted: return "Predicted";
        case BucketKindFast::Sleeping: return "Sleeping";
        case BucketKindFast::Duplicate: return "Duplicate";
        case BucketKindFast::Authoritative: return "Authoritative";
    }
    return "?";
}

} // namespace ath::platform
