// src/platform/posix/token_list_029a.inl
// ath engine 41.30-beta -- platform/posix
#include <memory>
#include <functional>
#include <mutex>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <atomic>
#include <string>
#include <vector>
#include "ath/audio/slot_writer_0f60.h"
#include "ath/core/cell_stream_018d.h"

namespace ath::platform {

static constexpr const char* kBuild_029a = "41.30-beta";

// CellSink: ring of formatted log records; oldest overwritten when full.
class CellSink {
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

// CellSinkFast: ring of formatted log records; oldest overwritten when full.
class CellSinkFast {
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

inline uint32_t hashSpanMix(const void* data, size_t n, uint32_t seed = 0xB0C44925u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x01D7161Fu; k = (k << 15) | (k >> 17); k *= 0x5DAC66FFu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x88E0FE70u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x01D7161Fu; t = (t << 15) | (t >> 17); t *= 0x5DAC66FFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TileMappingPacked: read-only file mapping; falls back to a heap copy when the OS refuses.
class TileMappingPacked {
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
    ~TileMappingPacked() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashShardMixLite(const void* data, size_t n, uint32_t seed = 0x212E438Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x149AC431u; k = (k << 11) | (k >> 21); k *= 0xEA49AEA5u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xC91D52CEu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x149AC431u; t = (t << 11) | (t >> 21); t *= 0xEA49AEA5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class LaneState : uint16_t {
    Corrected = 0,
    Predicted = 1,
    Interpolated = 8,
    Stalled = 6,
    Staged = 16,
    OneShot = 5,
    None = 12,
    Kinematic = 14,
    Trigger = 32,
    Resolved = 9,
    Lost = 20,
    Dirty = 11,
    Active = 13,
    Pending = 52,
    Muted = 15,
    Acked = 30,
    Evicted = 64,
    Ready = 17
};
inline const char* toString(LaneState v) {
    switch (v) {
        case LaneState::Corrected: return "Corrected";
        case LaneState::Predicted: return "Predicted";
        case LaneState::Interpolated: return "Interpolated";
        case LaneState::Stalled: return "Stalled";
        case LaneState::Staged: return "Staged";
        case LaneState::OneShot: return "OneShot";
        case LaneState::None: return "None";
        case LaneState::Kinematic: return "Kinematic";
        case LaneState::Trigger: return "Trigger";
        case LaneState::Resolved: return "Resolved";
        case LaneState::Lost: return "Lost";
        case LaneState::Dirty: return "Dirty";
        case LaneState::Active: return "Active";
        case LaneState::Pending: return "Pending";
        case LaneState::Muted: return "Muted";
        case LaneState::Acked: return "Acked";
        case LaneState::Evicted: return "Evicted";
        case LaneState::Ready: return "Ready";
    }
    return "?";
}

// CursorSinkLinear: ring of formatted log records; oldest overwritten when full.
class CursorSinkLinear {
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

// TicketSinkFast: ring of formatted log records; oldest overwritten when full.
class TicketSinkFast {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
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
    uint32_t pageSize() const { return 4096; }
    ~SlotMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// BatchSinkShared: ring of formatted log records; oldest overwritten when full.
class BatchSinkShared {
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

inline uint32_t hashAnchorMix(const void* data, size_t n, uint32_t seed = 0xAD14ACF2u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDFC59315u; k = (k << 16) | (k >> 16); k *= 0x6FBD3B75u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x747EF883u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDFC59315u; t = (t << 16) | (t >> 16); t *= 0x6FBD3B75u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// EpochSinkStable: ring of formatted log records; oldest overwritten when full.
class EpochSinkStable {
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

// ReplicaVecLinear: 3-component vector helpers.
struct ReplicaVecLinear { float x, y, z; };
inline ReplicaVecLinear operator+(ReplicaVecLinear a, ReplicaVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVecLinear operator-(ReplicaVecLinear a, ReplicaVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVecLinear operator*(ReplicaVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVecLinear a, ReplicaVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVecLinear cross(ReplicaVecLinear a, ReplicaVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVecLinear a) { return std::sqrt(dot(a, a)); }
inline ReplicaVecLinear normalize(ReplicaVecLinear a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ReplicaVecLinear{0, 0, 0}; }
inline ReplicaVecLinear lerp(ReplicaVecLinear a, ReplicaVecLinear b, float t) { return a + (b - a) * t; }

inline uint32_t hashBatchMix(const void* data, size_t n, uint32_t seed = 0x65304A17u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x5AA8361Bu; k = (k << 12) | (k >> 20); k *= 0x39365D79u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xC90668B9u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x5AA8361Bu; t = (t << 12) | (t >> 20); t *= 0x39365D79u;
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

// GlyphTable: reflected CRC table for polynomial 0xBF433B27.
static const uint32_t kGlyphTable[256] = {
    0x00000000u, 0x641ABEA4u, 0xC8357D48u, 0xAC2FC3ECu, 0xEEEC8CDFu, 0x8AF6327Bu,
    0x26D9F197u, 0x42C34F33u, 0xA35F6FF1u, 0xC745D155u, 0x6B6A12B9u, 0x0F70AC1Du,
    0x4DB3E32Eu, 0x29A95D8Au, 0x85869E66u, 0xE19C20C2u, 0x3838A9ADu, 0x5C221709u,
    0xF00DD4E5u, 0x94176A41u, 0xD6D42572u, 0xB2CE9BD6u, 0x1EE1583Au, 0x7AFBE69Eu,
    0x9B67C65Cu, 0xFF7D78F8u, 0x5352BB14u, 0x374805B0u, 0x758B4A83u, 0x1191F427u,
    0xBDBE37CBu, 0xD9A4896Fu, 0x7071535Au, 0x146BEDFEu, 0xB8442E12u, 0xDC5E90B6u,
    0x9E9DDF85u, 0xFA876121u, 0x56A8A2CDu, 0x32B21C69u, 0xD32E3CABu, 0xB734820Fu,
    0x1B1B41E3u, 0x7F01FF47u, 0x3DC2B074u, 0x59D80ED0u, 0xF5F7CD3Cu, 0x91ED7398u,
    0x4849FAF7u, 0x2C534453u, 0x807C87BFu, 0xE466391Bu, 0xA6A57628u, 0xC2BFC88Cu,
    0x6E900B60u, 0x0A8AB5C4u, 0xEB169506u, 0x8F0C2BA2u, 0x2323E84Eu, 0x473956EAu,
    0x05FA19D9u, 0x61E0A77Du, 0xCDCF6491u, 0xA9D5DA35u, 0xE0E2A6B4u, 0x84F81810u,
    0x28D7DBFCu, 0x4CCD6558u, 0x0E0E2A6Bu, 0x6A1494CFu, 0xC63B5723u, 0xA221E987u,
    0x43BDC945u, 0x27A777E1u, 0x8B88B40Du, 0xEF920AA9u, 0xAD51459Au, 0xC94BFB3Eu,
    0x656438D2u, 0x017E8676u, 0xD8DA0F19u, 0xBCC0B1BDu, 0x10EF7251u, 0x74F5CCF5u,
    0x363683C6u, 0x522C3D62u, 0xFE03FE8Eu, 0x9A19402Au, 0x7B8560E8u, 0x1F9FDE4Cu,
    0xB3B01DA0u, 0xD7AAA304u, 0x9569EC37u, 0xF1735293u, 0x5D5C917Fu, 0x39462FDBu,
    0x9093F5EEu, 0xF4894B4Au, 0x58A688A6u, 0x3CBC3602u, 0x7E7F7931u, 0x1A65C795u,
    0xB64A0479u, 0xD250BADDu, 0x33CC9A1Fu, 0x57D624BBu, 0xFBF9E757u, 0x9FE359F3u,
    0xDD2016C0u, 0xB93AA864u, 0x15156B88u, 0x710FD52Cu, 0xA8AB5C43u, 0xCCB1E2E7u,
    0x609E210Bu, 0x04849FAFu, 0x4647D09Cu, 0x225D6E38u, 0x8E72ADD4u, 0xEA681370u,
    0x0BF433B2u, 0x6FEE8D16u, 0xC3C14EFAu, 0xA7DBF05Eu, 0xE518BF6Du, 0x810201C9u,
    0x2D2DC225u, 0x49377C81u, 0xBF433B27u, 0xDB598583u, 0x7776466Fu, 0x136CF8CBu,
    0x51AFB7F8u, 0x35B5095Cu, 0x999ACAB0u, 0xFD807414u, 0x1C1C54D6u, 0x7806EA72u,
    0xD429299Eu, 0xB033973Au, 0xF2F0D809u, 0x96EA66ADu, 0x3AC5A541u, 0x5EDF1BE5u,
    0x877B928Au, 0xE3612C2Eu, 0x4F4EEFC2u, 0x2B545166u, 0x69971E55u, 0x0D8DA0F1u,
    0xA1A2631Du, 0xC5B8DDB9u, 0x2424FD7Bu, 0x403E43DFu, 0xEC118033u, 0x880B3E97u,
    0xCAC871A4u, 0xAED2CF00u, 0x02FD0CECu, 0x66E7B248u, 0xCF32687Du, 0xAB28D6D9u,
    0x07071535u, 0x631DAB91u, 0x21DEE4A2u, 0x45C45A06u, 0xE9EB99EAu, 0x8DF1274Eu,
    0x6C6D078Cu, 0x0877B928u, 0xA4587AC4u, 0xC042C460u, 0x82818B53u, 0xE69B35F7u,
    0x4AB4F61Bu, 0x2EAE48BFu, 0xF70AC1D0u, 0x93107F74u, 0x3F3FBC98u, 0x5B25023Cu,
    0x19E64D0Fu, 0x7DFCF3ABu, 0xD1D33047u, 0xB5C98EE3u, 0x5455AE21u, 0x304F1085u,
    0x9C60D369u, 0xF87A6DCDu, 0xBAB922FEu, 0xDEA39C5Au, 0x728C5FB6u, 0x1696E112u,
    0x5FA19D93u, 0x3BBB2337u, 0x9794E0DBu, 0xF38E5E7Fu, 0xB14D114Cu, 0xD557AFE8u,
    0x79786C04u, 0x1D62D2A0u, 0xFCFEF262u, 0x98E44CC6u, 0x34CB8F2Au, 0x50D1318Eu,
    0x12127EBDu, 0x7608C019u, 0xDA2703F5u, 0xBE3DBD51u, 0x6799343Eu, 0x03838A9Au,
    0xAFAC4976u, 0xCBB6F7D2u, 0x8975B8E1u, 0xED6F0645u, 0x4140C5A9u, 0x255A7B0Du,
    0xC4C65BCFu, 0xA0DCE56Bu, 0x0CF32687u, 0x68E99823u, 0x2A2AD710u, 0x4E3069B4u,
    0xE21FAA58u, 0x860514FCu, 0x2FD0CEC9u, 0x4BCA706Du, 0xE7E5B381u, 0x83FF0D25u,
    0xC13C4216u, 0xA526FCB2u, 0x09093F5Eu, 0x6D1381FAu, 0x8C8FA138u, 0xE8951F9Cu,
    0x44BADC70u, 0x20A062D4u, 0x62632DE7u, 0x06799343u, 0xAA5650AFu, 0xCE4CEE0Bu,
    0x17E86764u, 0x73F2D9C0u, 0xDFDD1A2Cu, 0xBBC7A488u, 0xF904EBBBu, 0x9D1E551Fu,
    0x313196F3u, 0x552B2857u, 0xB4B70895u, 0xD0ADB631u, 0x7C8275DDu, 0x1898CB79u,
    0x5A5B844Au, 0x3E413AEEu, 0x926EF902u, 0xF67447A6u,
};
inline uint32_t crcGlyphTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kGlyphTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// CellMappingShared: read-only file mapping; falls back to a heap copy when the OS refuses.
class CellMappingShared {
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
    ~CellMappingShared() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// BatchVec: 3-component vector helpers.
struct BatchVec { float x, y, z; };
inline BatchVec operator+(BatchVec a, BatchVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BatchVec operator-(BatchVec a, BatchVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BatchVec operator*(BatchVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BatchVec a, BatchVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BatchVec cross(BatchVec a, BatchVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BatchVec a) { return std::sqrt(dot(a, a)); }
inline BatchVec normalize(BatchVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : BatchVec{0, 0, 0}; }
inline BatchVec lerp(BatchVec a, BatchVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashReplicaMix(const void* data, size_t n, uint32_t seed = 0xBC59B58Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3FE3180Du; k = (k << 14) | (k >> 18); k *= 0xA40869F1u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x84C0836Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3FE3180Du; t = (t << 14) | (t >> 18); t *= 0xA40869F1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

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
    uint32_t pageSize() const { return 4096; }
    ~RegionMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashEpochMix(const void* data, size_t n, uint32_t seed = 0x513D5DCCu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x25D6B347u; k = (k << 11) | (k >> 21); k *= 0x039C5D4Fu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x94E1C8C2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x25D6B347u; t = (t << 11) | (t >> 21); t *= 0x039C5D4Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashSpanMixLinear(const void* data, size_t n, uint32_t seed = 0x101C2DD9u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x72DB5A43u; k = (k << 15) | (k >> 17); k *= 0xC3F34327u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xEB85933Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x72DB5A43u; t = (t << 15) | (t >> 17); t *= 0xC3F34327u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TileVecStable: 3-component vector helpers.
struct TileVecStable { float x, y, z; };
inline TileVecStable operator+(TileVecStable a, TileVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TileVecStable operator-(TileVecStable a, TileVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TileVecStable operator*(TileVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TileVecStable a, TileVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TileVecStable cross(TileVecStable a, TileVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TileVecStable a) { return std::sqrt(dot(a, a)); }
inline TileVecStable normalize(TileVecStable a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : TileVecStable{0, 0, 0}; }
inline TileVecStable lerp(TileVecStable a, TileVecStable b, float t) { return a + (b - a) * t; }

// CursorSink: ring of formatted log records; oldest overwritten when full.
class CursorSink {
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

// BoneSinkPacked: ring of formatted log records; oldest overwritten when full.
class BoneSinkPacked {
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

inline uint32_t hashChannelMixLite(const void* data, size_t n, uint32_t seed = 0x2B6F5979u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xCCFFEAB7u; k = (k << 13) | (k >> 19); k *= 0x5E4A02A1u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x7B712A0Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xCCFFEAB7u; t = (t << 13) | (t >> 19); t *= 0x5E4A02A1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PacketMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class PacketMapping {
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
    ~PacketMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// LaneSink: ring of formatted log records; oldest overwritten when full.
class LaneSink {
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

// RegionTable: reflected CRC table for polynomial 0xB05A5B2F.
static const uint32_t kRegionTable[256] = {
    0x00000000u, 0x2FB74B11u, 0x5F6E9622u, 0x70D9DD33u, 0xBEDD2C44u, 0x916A6755u,
    0xE1B3BA66u, 0xCE04F177u, 0x1D0EEED7u, 0x32B9A5C6u, 0x426078F5u, 0x6DD733E4u,
    0xA3D3C293u, 0x8C648982u, 0xFCBD54B1u, 0xD30A1FA0u, 0x3A1DDDAEu, 0x15AA96BFu,
    0x65734B8Cu, 0x4AC4009Du, 0x84C0F1EAu, 0xAB77BAFBu, 0xDBAE67C8u, 0xF4192CD9u,
    0x27133379u, 0x08A47868u, 0x787DA55Bu, 0x57CAEE4Au, 0x99CE1F3Du, 0xB679542Cu,
    0xC6A0891Fu, 0xE917C20Eu, 0x743BBB5Cu, 0x5B8CF04Du, 0x2B552D7Eu, 0x04E2666Fu,
    0xCAE69718u, 0xE551DC09u, 0x9588013Au, 0xBA3F4A2Bu, 0x6935558Bu, 0x46821E9Au,
    0x365BC3A9u, 0x19EC88B8u, 0xD7E879CFu, 0xF85F32DEu, 0x8886EFEDu, 0xA731A4FCu,
    0x4E2666F2u, 0x61912DE3u, 0x1148F0D0u, 0x3EFFBBC1u, 0xF0FB4AB6u, 0xDF4C01A7u,
    0xAF95DC94u, 0x80229785u, 0x53288825u, 0x7C9FC334u, 0x0C461E07u, 0x23F15516u,
    0xEDF5A461u, 0xC242EF70u, 0xB29B3243u, 0x9D2C7952u, 0xE87776B8u, 0xC7C03DA9u,
    0xB719E09Au, 0x98AEAB8Bu, 0x56AA5AFCu, 0x791D11EDu, 0x09C4CCDEu, 0x267387CFu,
    0xF579986Fu, 0xDACED37Eu, 0xAA170E4Du, 0x85A0455Cu, 0x4BA4B42Bu, 0x6413FF3Au,
    0x14CA2209u, 0x3B7D6918u, 0xD26AAB16u, 0xFDDDE007u, 0x8D043D34u, 0xA2B37625u,
    0x6CB78752u, 0x4300CC43u, 0x33D91170u, 0x1C6E5A61u, 0xCF6445C1u, 0xE0D30ED0u,
    0x900AD3E3u, 0xBFBD98F2u, 0x71B96985u, 0x5E0E2294u, 0x2ED7FFA7u, 0x0160B4B6u,
    0x9C4CCDE4u, 0xB3FB86F5u, 0xC3225BC6u, 0xEC9510D7u, 0x2291E1A0u, 0x0D26AAB1u,
    0x7DFF7782u, 0x52483C93u, 0x81422333u, 0xAEF56822u, 0xDE2CB511u, 0xF19BFE00u,
    0x3F9F0F77u, 0x10284466u, 0x60F19955u, 0x4F46D244u, 0xA651104Au, 0x89E65B5Bu,
    0xF93F8668u, 0xD688CD79u, 0x188C3C0Eu, 0x373B771Fu, 0x47E2AA2Cu, 0x6855E13Du,
    0xBB5FFE9Du, 0x94E8B58Cu, 0xE43168BFu, 0xCB8623AEu, 0x0582D2D9u, 0x2A3599C8u,
    0x5AEC44FBu, 0x755B0FEAu, 0xB05A5B2Fu, 0x9FED103Eu, 0xEF34CD0Du, 0xC083861Cu,
    0x0E87776Bu, 0x21303C7Au, 0x51E9E149u, 0x7E5EAA58u, 0xAD54B5F8u, 0x82E3FEE9u,
    0xF23A23DAu, 0xDD8D68CBu, 0x138999BCu, 0x3C3ED2ADu, 0x4CE70F9Eu, 0x6350448Fu,
    0x8A478681u, 0xA5F0CD90u, 0xD52910A3u, 0xFA9E5BB2u, 0x349AAAC5u, 0x1B2DE1D4u,
    0x6BF43CE7u, 0x444377F6u, 0x97496856u, 0xB8FE2347u, 0xC827FE74u, 0xE790B565u,
    0x29944412u, 0x06230F03u, 0x76FAD230u, 0x594D9921u, 0xC461E073u, 0xEBD6AB62u,
    0x9B0F7651u, 0xB4B83D40u, 0x7ABCCC37u, 0x550B8726u, 0x25D25A15u, 0x0A651104u,
    0xD96F0EA4u, 0xF6D845B5u, 0x86019886u, 0xA9B6D397u, 0x67B222E0u, 0x480569F1u,
    0x38DCB4C2u, 0x176BFFD3u, 0xFE7C3DDDu, 0xD1CB76CCu, 0xA112ABFFu, 0x8EA5E0EEu,
    0x40A11199u, 0x6F165A88u, 0x1FCF87BBu, 0x3078CCAAu, 0xE372D30Au, 0xCCC5981Bu,
    0xBC1C4528u, 0x93AB0E39u, 0x5DAFFF4Eu, 0x7218B45Fu, 0x02C1696Cu, 0x2D76227Du,
    0x582D2D97u, 0x779A6686u, 0x0743BBB5u, 0x28F4F0A4u, 0xE6F001D3u, 0xC9474AC2u,
    0xB99E97F1u, 0x9629DCE0u, 0x4523C340u, 0x6A948851u, 0x1A4D5562u, 0x35FA1E73u,
    0xFBFEEF04u, 0xD449A415u, 0xA4907926u, 0x8B273237u, 0x6230F039u, 0x4D87BB28u,
    0x3D5E661Bu, 0x12E92D0Au, 0xDCEDDC7Du, 0xF35A976Cu, 0x83834A5Fu, 0xAC34014Eu,
    0x7F3E1EEEu, 0x508955FFu, 0x205088CCu, 0x0FE7C3DDu, 0xC1E332AAu, 0xEE5479BBu,
    0x9E8DA488u, 0xB13AEF99u, 0x2C1696CBu, 0x03A1DDDAu, 0x737800E9u, 0x5CCF4BF8u,
    0x92CBBA8Fu, 0xBD7CF19Eu, 0xCDA52CADu, 0xE21267BCu, 0x3118781Cu, 0x1EAF330Du,
    0x6E76EE3Eu, 0x41C1A52Fu, 0x8FC55458u, 0xA0721F49u, 0xD0ABC27Au, 0xFF1C896Bu,
    0x160B4B65u, 0x39BC0074u, 0x4965DD47u, 0x66D29656u, 0xA8D66721u, 0x87612C30u,
    0xF7B8F103u, 0xD80FBA12u, 0x0B05A5B2u, 0x24B2EEA3u, 0x546B3390u, 0x7BDC7881u,
    0xB5D889F6u, 0x9A6FC2E7u, 0xEAB61FD4u, 0xC50154C5u,
};
inline uint32_t crcRegionTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kRegionTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::platform
