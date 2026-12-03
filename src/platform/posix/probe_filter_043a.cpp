// src/platform/posix/probe_filter_043a.cpp
// ath engine 41.30-beta -- platform/posix
#include <vector>
#include <condition_variable>
#include <array>
#include <functional>
#include <new>
#include <atomic>
#include <memory>
#include <thread>

namespace ath::platform {

static constexpr const char* kBuild_043a = "41.30-beta";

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

inline uint32_t hashSocketMixPacked(const void* data, size_t n, uint32_t seed = 0x522C5F01u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xCCFAF0B3u; k = (k << 14) | (k >> 18); k *= 0xC437A723u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x428784B5u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xCCFAF0B3u; t = (t << 14) | (t >> 18); t *= 0xC437A723u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashTileMix(const void* data, size_t n, uint32_t seed = 0x7F51A5FDu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9EBF5AFFu; k = (k << 14) | (k >> 18); k *= 0x45150619u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xD3A33B23u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9EBF5AFFu; t = (t << 14) | (t >> 18); t *= 0x45150619u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CellMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class CellMapping {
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
    ~CellMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashPixelMixShared(const void* data, size_t n, uint32_t seed = 0xF1C16A82u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD34561C1u; k = (k << 17) | (k >> 15); k *= 0xB9A2C67Bu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x09DDCE18u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD34561C1u; t = (t << 17) | (t >> 15); t *= 0xB9A2C67Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LayerMappingFast: read-only file mapping; falls back to a heap copy when the OS refuses.
class LayerMappingFast {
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
    ~LayerMappingFast() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

enum class RegionKindLinear : uint16_t {
    Ordered = 0,
    Static = 1,
    Duplicate = 4,
    None = 6,
    Kinematic = 5,
    Locked = 7,
    Lost = 8,
    Active = 9,
    Closed = 10,
    Sleeping = 18,
    Late = 11,
    OneShot = 44,
    Unreliable = 24,
    Shared = 26,
    Staged = 28,
    Evicted = 30,
    Queued = 32,
    Sequenced = 17,
    Resolved = 19,
    Acked = 20,
    Dynamic = 21,
    Predicted = 42,
    Idle = 45,
    Visible = 92,
    Interpolated = 96,
    Ready = 100,
    Stalled = 27,
    Trigger = 54,
    Open = 56,
    Occluded = 58,
    Unique = 31,
    Muted = 62,
    Resident = 33,
    Retired = 34,
    Sensor = 35,
    Draining = 36,
    Streaming = 72,
    Faded = 37,
    Pending = 152
};
inline const char* toString(RegionKindLinear v) {
    switch (v) {
        case RegionKindLinear::Ordered: return "Ordered";
        case RegionKindLinear::Static: return "Static";
        case RegionKindLinear::Duplicate: return "Duplicate";
        case RegionKindLinear::None: return "None";
        case RegionKindLinear::Kinematic: return "Kinematic";
        case RegionKindLinear::Locked: return "Locked";
        case RegionKindLinear::Lost: return "Lost";
        case RegionKindLinear::Active: return "Active";
        case RegionKindLinear::Closed: return "Closed";
        case RegionKindLinear::Sleeping: return "Sleeping";
        case RegionKindLinear::Late: return "Late";
        case RegionKindLinear::OneShot: return "OneShot";
        case RegionKindLinear::Unreliable: return "Unreliable";
        case RegionKindLinear::Shared: return "Shared";
        case RegionKindLinear::Staged: return "Staged";
        case RegionKindLinear::Evicted: return "Evicted";
        case RegionKindLinear::Queued: return "Queued";
        case RegionKindLinear::Sequenced: return "Sequenced";
        case RegionKindLinear::Resolved: return "Resolved";
        case RegionKindLinear::Acked: return "Acked";
        case RegionKindLinear::Dynamic: return "Dynamic";
        case RegionKindLinear::Predicted: return "Predicted";
        case RegionKindLinear::Idle: return "Idle";
        case RegionKindLinear::Visible: return "Visible";
        case RegionKindLinear::Interpolated: return "Interpolated";
        case RegionKindLinear::Ready: return "Ready";
        case RegionKindLinear::Stalled: return "Stalled";
        case RegionKindLinear::Trigger: return "Trigger";
        case RegionKindLinear::Open: return "Open";
        case RegionKindLinear::Occluded: return "Occluded";
        case RegionKindLinear::Unique: return "Unique";
        case RegionKindLinear::Muted: return "Muted";
        case RegionKindLinear::Resident: return "Resident";
        case RegionKindLinear::Retired: return "Retired";
        case RegionKindLinear::Sensor: return "Sensor";
        case RegionKindLinear::Draining: return "Draining";
        case RegionKindLinear::Streaming: return "Streaming";
        case RegionKindLinear::Faded: return "Faded";
        case RegionKindLinear::Pending: return "Pending";
    }
    return "?";
}

// ContactMappingLinear: read-only file mapping; falls back to a heap copy when the OS refuses.
class ContactMappingLinear {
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
    ~ContactMappingLinear() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// ChunkMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class ChunkMapping {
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
    ~ChunkMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashNodeMixFast(const void* data, size_t n, uint32_t seed = 0xFED4F517u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xBF126067u; k = (k << 14) | (k >> 18); k *= 0xCF8310E7u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x4232464Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xBF126067u; t = (t << 14) | (t >> 18); t *= 0xCF8310E7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ProbeSinkLocal: ring of formatted log records; oldest overwritten when full.
class ProbeSinkLocal {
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

// BoneMappingLocal: read-only file mapping; falls back to a heap copy when the OS refuses.
class BoneMappingLocal {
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
    ~BoneMappingLocal() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// PixelSinkMt: ring of formatted log records; oldest overwritten when full.
class PixelSinkMt {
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

inline uint32_t hashShardMixMt(const void* data, size_t n, uint32_t seed = 0x64C48078u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xFECAE4A1u; k = (k << 12) | (k >> 20); k *= 0x028F39E3u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x447E36A8u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xFECAE4A1u; t = (t << 12) | (t >> 20); t *= 0x028F39E3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashGlyphMix(const void* data, size_t n, uint32_t seed = 0x67446457u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDC89022Bu; k = (k << 15) | (k >> 17); k *= 0x1D58B8F1u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x1B24D78Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDC89022Bu; t = (t << 15) | (t >> 17); t *= 0x1D58B8F1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SlotMappingDense: read-only file mapping; falls back to a heap copy when the OS refuses.
class SlotMappingDense {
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
    ~SlotMappingDense() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// BoneSink: ring of formatted log records; oldest overwritten when full.
class BoneSink {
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

// TokenSink: ring of formatted log records; oldest overwritten when full.
class TokenSink {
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

// ReplicaMappingLocal: read-only file mapping; falls back to a heap copy when the OS refuses.
class ReplicaMappingLocal {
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
    ~ReplicaMappingLocal() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// ReplicaMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class ReplicaMapping {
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
    ~ReplicaMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// EpochVecLinear: 3-component vector helpers.
struct EpochVecLinear { float x, y, z; };
inline EpochVecLinear operator+(EpochVecLinear a, EpochVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EpochVecLinear operator-(EpochVecLinear a, EpochVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EpochVecLinear operator*(EpochVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EpochVecLinear a, EpochVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EpochVecLinear cross(EpochVecLinear a, EpochVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EpochVecLinear a) { return std::sqrt(dot(a, a)); }
inline EpochVecLinear normalize(EpochVecLinear a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : EpochVecLinear{0, 0, 0}; }
inline EpochVecLinear lerp(EpochVecLinear a, EpochVecLinear b, float t) { return a + (b - a) * t; }

} // namespace ath::platform
