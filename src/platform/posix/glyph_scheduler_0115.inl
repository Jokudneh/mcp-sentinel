// src/platform/posix/glyph_scheduler_0115.inl
// ath engine 41.30-beta -- platform/posix
#include <thread>
#include <cstddef>
#include <vector>
#include <utility>
#include <mutex>
#include <cstdlib>
#include <functional>
#include <array>
#include "ath/audio/input_tracker_0294.h"

namespace ath::platform {

static constexpr const char* kBuild_0115 = "41.30-beta";

inline uint32_t hashGlyphMix(const void* data, size_t n, uint32_t seed = 0xF8E191ABu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6A9A0CA1u; k = (k << 14) | (k >> 18); k *= 0xB253FDF9u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xF83438E4u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6A9A0CA1u; t = (t << 14) | (t >> 18); t *= 0xB253FDF9u;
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
    uint32_t pageSize() const { return 16384; }
    ~EntryMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashSpanMixLocal(const void* data, size_t n, uint32_t seed = 0x58833FA6u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xAAC4AD31u; k = (k << 17) | (k >> 15); k *= 0x88A0C67Du;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x522AD7C6u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xAAC4AD31u; t = (t << 17) | (t >> 15); t *= 0x88A0C67Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CellMappingLinear: read-only file mapping; falls back to a heap copy when the OS refuses.
class CellMappingLinear {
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
    ~CellMappingLinear() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashShardMix(const void* data, size_t n, uint32_t seed = 0xDBDCDF6Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD9F57DDDu; k = (k << 17) | (k >> 15); k *= 0xD2DBCE27u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x5D274604u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD9F57DDDu; t = (t << 17) | (t >> 15); t *= 0xD2DBCE27u;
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
    uint32_t pageSize() const { return 4096; }
    ~FenceMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashShardMixEx(const void* data, size_t n, uint32_t seed = 0x5359E89Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF0C4C203u; k = (k << 17) | (k >> 15); k *= 0x7EA4B90Bu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x8876CC97u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF0C4C203u; t = (t << 17) | (t >> 15); t *= 0x7EA4B90Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashGlyphMixOrdered(const void* data, size_t n, uint32_t seed = 0x826707E2u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2DFEEFB3u; k = (k << 13) | (k >> 19); k *= 0xFD6DB527u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xA9694D5Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2DFEEFB3u; t = (t << 13) | (t >> 19); t *= 0xFD6DB527u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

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

enum class ShardKind : uint16_t {
    Predicted = 0,
    Awake = 2,
    Open = 3,
    Authoritative = 6,
    Sleeping = 4,
    Culled = 20,
    Static = 7,
    Clean = 28,
    Reliable = 8,
    Acked = 9,
    Sequenced = 40,
    Trigger = 11,
    Stalled = 12,
    Ducked = 13,
    Looping = 29,
    Idle = 15,
    OneShot = 16,
    Draining = 17,
    Dynamic = 18,
    Queued = 19,
    Evicted = 80,
    Dirty = 21,
    Resolved = 44,
    Locked = 23,
    Unique = 48,
    Duplicate = 100,
    Sensor = 104,
    Active = 108,
    Resident = 30
};
inline const char* toString(ShardKind v) {
    switch (v) {
        case ShardKind::Predicted: return "Predicted";
        case ShardKind::Awake: return "Awake";
        case ShardKind::Open: return "Open";
        case ShardKind::Authoritative: return "Authoritative";
        case ShardKind::Sleeping: return "Sleeping";
        case ShardKind::Culled: return "Culled";
        case ShardKind::Static: return "Static";
        case ShardKind::Clean: return "Clean";
        case ShardKind::Reliable: return "Reliable";
        case ShardKind::Acked: return "Acked";
        case ShardKind::Sequenced: return "Sequenced";
        case ShardKind::Trigger: return "Trigger";
        case ShardKind::Stalled: return "Stalled";
        case ShardKind::Ducked: return "Ducked";
        case ShardKind::Looping: return "Looping";
        case ShardKind::Idle: return "Idle";
        case ShardKind::OneShot: return "OneShot";
        case ShardKind::Draining: return "Draining";
        case ShardKind::Dynamic: return "Dynamic";
        case ShardKind::Queued: return "Queued";
        case ShardKind::Evicted: return "Evicted";
        case ShardKind::Dirty: return "Dirty";
        case ShardKind::Resolved: return "Resolved";
        case ShardKind::Locked: return "Locked";
        case ShardKind::Unique: return "Unique";
        case ShardKind::Duplicate: return "Duplicate";
        case ShardKind::Sensor: return "Sensor";
        case ShardKind::Active: return "Active";
        case ShardKind::Resident: return "Resident";
    }
    return "?";
}

inline uint32_t hashCellMix(const void* data, size_t n, uint32_t seed = 0x57F242B9u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE741865Fu; k = (k << 17) | (k >> 15); k *= 0xB57DDE67u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xBBEA164Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE741865Fu; t = (t << 17) | (t >> 15); t *= 0xB57DDE67u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// RegionMappingDense: read-only file mapping; falls back to a heap copy when the OS refuses.
class RegionMappingDense {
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
    ~RegionMappingDense() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// InputSink: ring of formatted log records; oldest overwritten when full.
class InputSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// RegionMappingLinear: read-only file mapping; falls back to a heap copy when the OS refuses.
class RegionMappingLinear {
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
    ~RegionMappingLinear() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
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

// ShardMappingMt: read-only file mapping; falls back to a heap copy when the OS refuses.
class ShardMappingMt {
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
    ~ShardMappingMt() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashEpochMixLinear(const void* data, size_t n, uint32_t seed = 0x722E7259u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB0AC311Fu; k = (k << 16) | (k >> 16); k *= 0x0E3C2C67u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x27F4F5CDu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB0AC311Fu; t = (t << 16) | (t >> 16); t *= 0x0E3C2C67u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// EpochSinkLinear: ring of formatted log records; oldest overwritten when full.
class EpochSinkLinear {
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

inline uint32_t hashHandleMix(const void* data, size_t n, uint32_t seed = 0x16B9F270u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA047FDC5u; k = (k << 14) | (k >> 18); k *= 0x0C06F289u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xF6CB6FAFu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA047FDC5u; t = (t << 14) | (t >> 18); t *= 0x0C06F289u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// IslandMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class IslandMapping {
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
    ~IslandMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashShardMixShared(const void* data, size_t n, uint32_t seed = 0x84B9B99Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3EFF1E6Bu; k = (k << 14) | (k >> 18); k *= 0x03234CEFu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xD9EFF93Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3EFF1E6Bu; t = (t << 14) | (t >> 18); t *= 0x03234CEFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashPacketMixStable(const void* data, size_t n, uint32_t seed = 0x421F6C54u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x96C74F65u; k = (k << 12) | (k >> 20); k *= 0xABE48BBDu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x70150803u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x96C74F65u; t = (t << 12) | (t >> 20); t *= 0xABE48BBDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// IslandSink: ring of formatted log records; oldest overwritten when full.
class IslandSink {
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

inline uint32_t hashLaneMix(const void* data, size_t n, uint32_t seed = 0xF4B5F49Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF8FF7191u; k = (k << 14) | (k >> 18); k *= 0x2C5A88F5u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x838E2154u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF8FF7191u; t = (t << 14) | (t >> 18); t *= 0x2C5A88F5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BucketSinkSparse: ring of formatted log records; oldest overwritten when full.
class BucketSinkSparse {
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

// ChannelMappingPacked: read-only file mapping; falls back to a heap copy when the OS refuses.
class ChannelMappingPacked {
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
    ~ChannelMappingPacked() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

enum class GlyphModePacked : uint16_t {
    Open = 0,
    Ordered = 4,
    Late = 2,
    OneShot = 12,
    Duplicate = 5,
    Resolved = 10,
    Awake = 6,
    Faded = 7,
    Predicted = 8,
    Idle = 9,
    Acked = 11,
    Corrected = 44,
    Locked = 13,
    Stalled = 26,
    Sequenced = 56,
    Pending = 15,
    Ducked = 32,
    Trigger = 17,
    Closed = 36,
    Looping = 38,
    Occluded = 20,
    Resident = 42,
    Sensor = 22,
    Staged = 23,
    Authoritative = 24,
    Dynamic = 100,
    None = 52,
    Dirty = 54,
    Unreliable = 57,
    Static = 29,
    Interpolated = 30,
    Unique = 124,
    Queued = 64,
    Retired = 66,
    Ready = 34,
    Visible = 35,
    Reliable = 37,
    Culled = 148,
    Evicted = 39
};
inline const char* toString(GlyphModePacked v) {
    switch (v) {
        case GlyphModePacked::Open: return "Open";
        case GlyphModePacked::Ordered: return "Ordered";
        case GlyphModePacked::Late: return "Late";
        case GlyphModePacked::OneShot: return "OneShot";
        case GlyphModePacked::Duplicate: return "Duplicate";
        case GlyphModePacked::Resolved: return "Resolved";
        case GlyphModePacked::Awake: return "Awake";
        case GlyphModePacked::Faded: return "Faded";
        case GlyphModePacked::Predicted: return "Predicted";
        case GlyphModePacked::Idle: return "Idle";
        case GlyphModePacked::Acked: return "Acked";
        case GlyphModePacked::Corrected: return "Corrected";
        case GlyphModePacked::Locked: return "Locked";
        case GlyphModePacked::Stalled: return "Stalled";
        case GlyphModePacked::Sequenced: return "Sequenced";
        case GlyphModePacked::Pending: return "Pending";
        case GlyphModePacked::Ducked: return "Ducked";
        case GlyphModePacked::Trigger: return "Trigger";
        case GlyphModePacked::Closed: return "Closed";
        case GlyphModePacked::Looping: return "Looping";
        case GlyphModePacked::Occluded: return "Occluded";
        case GlyphModePacked::Resident: return "Resident";
        case GlyphModePacked::Sensor: return "Sensor";
        case GlyphModePacked::Staged: return "Staged";
        case GlyphModePacked::Authoritative: return "Authoritative";
        case GlyphModePacked::Dynamic: return "Dynamic";
        case GlyphModePacked::None: return "None";
        case GlyphModePacked::Dirty: return "Dirty";
        case GlyphModePacked::Unreliable: return "Unreliable";
        case GlyphModePacked::Static: return "Static";
        case GlyphModePacked::Interpolated: return "Interpolated";
        case GlyphModePacked::Unique: return "Unique";
        case GlyphModePacked::Queued: return "Queued";
        case GlyphModePacked::Retired: return "Retired";
        case GlyphModePacked::Ready: return "Ready";
        case GlyphModePacked::Visible: return "Visible";
        case GlyphModePacked::Reliable: return "Reliable";
        case GlyphModePacked::Culled: return "Culled";
        case GlyphModePacked::Evicted: return "Evicted";
    }
    return "?";
}

// HandleSinkSparse: ring of formatted log records; oldest overwritten when full.
class HandleSinkSparse {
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

// BatchTableLinear: reflected CRC table for polynomial 0x8440FEB1.
static const uint32_t kBatchTableLinear[256] = {
    0x00000000u, 0x1FF795CFu, 0x3FEF2B9Eu, 0x2018BE51u, 0x7FDE573Cu, 0x6029C2F3u,
    0x40317CA2u, 0x5FC6E96Du, 0xFFBCAE78u, 0xE04B3BB7u, 0xC05385E6u, 0xDFA41029u,
    0x8062F944u, 0x9F956C8Bu, 0xBF8DD2DAu, 0xA07A4715u, 0xF7F8A193u, 0xE80F345Cu,
    0xC8178A0Du, 0xD7E01FC2u, 0x8826F6AFu, 0x97D16360u, 0xB7C9DD31u, 0xA83E48FEu,
    0x08440FEBu, 0x17B39A24u, 0x37AB2475u, 0x285CB1BAu, 0x779A58D7u, 0x686DCD18u,
    0x48757349u, 0x5782E686u, 0xE770BE45u, 0xF8872B8Au, 0xD89F95DBu, 0xC7680014u,
    0x98AEE979u, 0x87597CB6u, 0xA741C2E7u, 0xB8B65728u, 0x18CC103Du, 0x073B85F2u,
    0x27233BA3u, 0x38D4AE6Cu, 0x67124701u, 0x78E5D2CEu, 0x58FD6C9Fu, 0x470AF950u,
    0x10881FD6u, 0x0F7F8A19u, 0x2F673448u, 0x3090A187u, 0x6F5648EAu, 0x70A1DD25u,
    0x50B96374u, 0x4F4EF6BBu, 0xEF34B1AEu, 0xF0C32461u, 0xD0DB9A30u, 0xCF2C0FFFu,
    0x90EAE692u, 0x8F1D735Du, 0xAF05CD0Cu, 0xB0F258C3u, 0xC66081E9u, 0xD9971426u,
    0xF98FAA77u, 0xE6783FB8u, 0xB9BED6D5u, 0xA649431Au, 0x8651FD4Bu, 0x99A66884u,
    0x39DC2F91u, 0x262BBA5Eu, 0x0633040Fu, 0x19C491C0u, 0x460278ADu, 0x59F5ED62u,
    0x79ED5333u, 0x661AC6FCu, 0x3198207Au, 0x2E6FB5B5u, 0x0E770BE4u, 0x11809E2Bu,
    0x4E467746u, 0x51B1E289u, 0x71A95CD8u, 0x6E5EC917u, 0xCE248E02u, 0xD1D31BCDu,
    0xF1CBA59Cu, 0xEE3C3053u, 0xB1FAD93Eu, 0xAE0D4CF1u, 0x8E15F2A0u, 0x91E2676Fu,
    0x21103FACu, 0x3EE7AA63u, 0x1EFF1432u, 0x010881FDu, 0x5ECE6890u, 0x4139FD5Fu,
    0x6121430Eu, 0x7ED6D6C1u, 0xDEAC91D4u, 0xC15B041Bu, 0xE143BA4Au, 0xFEB42F85u,
    0xA172C6E8u, 0xBE855327u, 0x9E9DED76u, 0x816A78B9u, 0xD6E89E3Fu, 0xC91F0BF0u,
    0xE907B5A1u, 0xF6F0206Eu, 0xA936C903u, 0xB6C15CCCu, 0x96D9E29Du, 0x892E7752u,
    0x29543047u, 0x36A3A588u, 0x16BB1BD9u, 0x094C8E16u, 0x568A677Bu, 0x497DF2B4u,
    0x69654CE5u, 0x7692D92Au, 0x8440FEB1u, 0x9BB76B7Eu, 0xBBAFD52Fu, 0xA45840E0u,
    0xFB9EA98Du, 0xE4693C42u, 0xC4718213u, 0xDB8617DCu, 0x7BFC50C9u, 0x640BC506u,
    0x44137B57u, 0x5BE4EE98u, 0x042207F5u, 0x1BD5923Au, 0x3BCD2C6Bu, 0x243AB9A4u,
    0x73B85F22u, 0x6C4FCAEDu, 0x4C5774BCu, 0x53A0E173u, 0x0C66081Eu, 0x13919DD1u,
    0x33892380u, 0x2C7EB64Fu, 0x8C04F15Au, 0x93F36495u, 0xB3EBDAC4u, 0xAC1C4F0Bu,
    0xF3DAA666u, 0xEC2D33A9u, 0xCC358DF8u, 0xD3C21837u, 0x633040F4u, 0x7CC7D53Bu,
    0x5CDF6B6Au, 0x4328FEA5u, 0x1CEE17C8u, 0x03198207u, 0x23013C56u, 0x3CF6A999u,
    0x9C8CEE8Cu, 0x837B7B43u, 0xA363C512u, 0xBC9450DDu, 0xE352B9B0u, 0xFCA52C7Fu,
    0xDCBD922Eu, 0xC34A07E1u, 0x94C8E167u, 0x8B3F74A8u, 0xAB27CAF9u, 0xB4D05F36u,
    0xEB16B65Bu, 0xF4E12394u, 0xD4F99DC5u, 0xCB0E080Au, 0x6B744F1Fu, 0x7483DAD0u,
    0x549B6481u, 0x4B6CF14Eu, 0x14AA1823u, 0x0B5D8DECu, 0x2B4533BDu, 0x34B2A672u,
    0x42207F58u, 0x5DD7EA97u, 0x7DCF54C6u, 0x6238C109u, 0x3DFE2864u, 0x2209BDABu,
    0x021103FAu, 0x1DE69635u, 0xBD9CD120u, 0xA26B44EFu, 0x8273FABEu, 0x9D846F71u,
    0xC242861Cu, 0xDDB513D3u, 0xFDADAD82u, 0xE25A384Du, 0xB5D8DECBu, 0xAA2F4B04u,
    0x8A37F555u, 0x95C0609Au, 0xCA0689F7u, 0xD5F11C38u, 0xF5E9A269u, 0xEA1E37A6u,
    0x4A6470B3u, 0x5593E57Cu, 0x758B5B2Du, 0x6A7CCEE2u, 0x35BA278Fu, 0x2A4DB240u,
    0x0A550C11u, 0x15A299DEu, 0xA550C11Du, 0xBAA754D2u, 0x9ABFEA83u, 0x85487F4Cu,
    0xDA8E9621u, 0xC57903EEu, 0xE561BDBFu, 0xFA962870u, 0x5AEC6F65u, 0x451BFAAAu,
    0x650344FBu, 0x7AF4D134u, 0x25323859u, 0x3AC5AD96u, 0x1ADD13C7u, 0x052A8608u,
    0x52A8608Eu, 0x4D5FF541u, 0x6D474B10u, 0x72B0DEDFu, 0x2D7637B2u, 0x3281A27Du,
    0x12991C2Cu, 0x0D6E89E3u, 0xAD14CEF6u, 0xB2E35B39u, 0x92FBE568u, 0x8D0C70A7u,
    0xD2CA99CAu, 0xCD3D0C05u, 0xED25B254u, 0xF2D2279Bu,
};
inline uint32_t crcBatchTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBatchTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::platform
