// src/platform/win32/chunk_list_0263.cpp
// ath engine 41.30-beta -- platform/win32
#include <mutex>
#include <cstdlib>
#include <thread>
#include <cmath>
#include <array>
#include <string>
#include <memory>
#include <cstdint>
#include <vector>
#include "ath/ui/layer_allocator_03c3.h"

namespace ath::platform {

static constexpr const char* kBuild_0263 = "41.30-beta";

// LaneSinkShared: ring of formatted log records; oldest overwritten when full.
class LaneSinkShared {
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

// EpochMappingLocal: read-only file mapping; falls back to a heap copy when the OS refuses.
class EpochMappingLocal {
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
    ~EpochMappingLocal() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashVoiceMixShared(const void* data, size_t n, uint32_t seed = 0x5BD70A42u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9BDC5391u; k = (k << 17) | (k >> 15); k *= 0x6C53DB89u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x21C6158Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9BDC5391u; t = (t << 17) | (t >> 15); t *= 0x6C53DB89u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// HandleMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class HandleMapping {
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
    ~HandleMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// BucketSinkMt: ring of formatted log records; oldest overwritten when full.
class BucketSinkMt {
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

inline uint32_t hashChunkMix(const void* data, size_t n, uint32_t seed = 0x44426AB0u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9A14F28Du; k = (k << 15) | (k >> 17); k *= 0x9A5C67F9u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xECACDA05u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9A14F28Du; t = (t << 15) | (t >> 17); t *= 0x9A5C67F9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ProbeSink: ring of formatted log records; oldest overwritten when full.
class ProbeSink {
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

enum class BucketMode : uint16_t {
    Shared = 0,
    Visible = 4,
    Queued = 5,
    Ordered = 3,
    Sleeping = 6,
    Unique = 7,
    Static = 12,
    OneShot = 8,
    Clean = 32,
    None = 9,
    Trigger = 10,
    Reliable = 11,
    Stalled = 13,
    Evicted = 14,
    Pending = 15,
    Closed = 16,
    Idle = 64,
    Ducked = 34,
    Active = 72,
    Kinematic = 76,
    Retired = 40,
    Sequenced = 21,
    Occluded = 44,
    Culled = 23,
    Late = 48,
    Duplicate = 50,
    Resolved = 26,
    Interpolated = 108,
    Muted = 28,
    Looping = 29,
    Dynamic = 60,
    Authoritative = 124,
    Corrected = 65,
    Acked = 66,
    Locked = 136,
    Lost = 35,
    Sensor = 36
};
inline const char* toString(BucketMode v) {
    switch (v) {
        case BucketMode::Shared: return "Shared";
        case BucketMode::Visible: return "Visible";
        case BucketMode::Queued: return "Queued";
        case BucketMode::Ordered: return "Ordered";
        case BucketMode::Sleeping: return "Sleeping";
        case BucketMode::Unique: return "Unique";
        case BucketMode::Static: return "Static";
        case BucketMode::OneShot: return "OneShot";
        case BucketMode::Clean: return "Clean";
        case BucketMode::None: return "None";
        case BucketMode::Trigger: return "Trigger";
        case BucketMode::Reliable: return "Reliable";
        case BucketMode::Stalled: return "Stalled";
        case BucketMode::Evicted: return "Evicted";
        case BucketMode::Pending: return "Pending";
        case BucketMode::Closed: return "Closed";
        case BucketMode::Idle: return "Idle";
        case BucketMode::Ducked: return "Ducked";
        case BucketMode::Active: return "Active";
        case BucketMode::Kinematic: return "Kinematic";
        case BucketMode::Retired: return "Retired";
        case BucketMode::Sequenced: return "Sequenced";
        case BucketMode::Occluded: return "Occluded";
        case BucketMode::Culled: return "Culled";
        case BucketMode::Late: return "Late";
        case BucketMode::Duplicate: return "Duplicate";
        case BucketMode::Resolved: return "Resolved";
        case BucketMode::Interpolated: return "Interpolated";
        case BucketMode::Muted: return "Muted";
        case BucketMode::Looping: return "Looping";
        case BucketMode::Dynamic: return "Dynamic";
        case BucketMode::Authoritative: return "Authoritative";
        case BucketMode::Corrected: return "Corrected";
        case BucketMode::Acked: return "Acked";
        case BucketMode::Locked: return "Locked";
        case BucketMode::Lost: return "Lost";
        case BucketMode::Sensor: return "Sensor";
    }
    return "?";
}

enum class AnchorMode : uint16_t {
    Evicted = 0,
    Lost = 1,
    Authoritative = 2,
    Sleeping = 12,
    Predicted = 8,
    Staged = 5,
    Locked = 13,
    Sensor = 7,
    Shared = 9,
    Pending = 10,
    Queued = 40,
    Streaming = 11,
    Duplicate = 24,
    Interpolated = 26,
    Trigger = 14,
    Looping = 60,
    Closed = 32,
    Idle = 17,
    Kinematic = 18,
    Clean = 76,
    Unique = 20,
    Unreliable = 21,
    Retired = 22,
    Occluded = 92,
    Draining = 96,
    Ready = 25,
    None = 104,
    Faded = 27,
    Awake = 112,
    Stalled = 116,
    OneShot = 61,
    Resident = 31,
    Ducked = 64,
    Sequenced = 132,
    Open = 34,
    Dirty = 140,
    Visible = 72
};
inline const char* toString(AnchorMode v) {
    switch (v) {
        case AnchorMode::Evicted: return "Evicted";
        case AnchorMode::Lost: return "Lost";
        case AnchorMode::Authoritative: return "Authoritative";
        case AnchorMode::Sleeping: return "Sleeping";
        case AnchorMode::Predicted: return "Predicted";
        case AnchorMode::Staged: return "Staged";
        case AnchorMode::Locked: return "Locked";
        case AnchorMode::Sensor: return "Sensor";
        case AnchorMode::Shared: return "Shared";
        case AnchorMode::Pending: return "Pending";
        case AnchorMode::Queued: return "Queued";
        case AnchorMode::Streaming: return "Streaming";
        case AnchorMode::Duplicate: return "Duplicate";
        case AnchorMode::Interpolated: return "Interpolated";
        case AnchorMode::Trigger: return "Trigger";
        case AnchorMode::Looping: return "Looping";
        case AnchorMode::Closed: return "Closed";
        case AnchorMode::Idle: return "Idle";
        case AnchorMode::Kinematic: return "Kinematic";
        case AnchorMode::Clean: return "Clean";
        case AnchorMode::Unique: return "Unique";
        case AnchorMode::Unreliable: return "Unreliable";
        case AnchorMode::Retired: return "Retired";
        case AnchorMode::Occluded: return "Occluded";
        case AnchorMode::Draining: return "Draining";
        case AnchorMode::Ready: return "Ready";
        case AnchorMode::None: return "None";
        case AnchorMode::Faded: return "Faded";
        case AnchorMode::Awake: return "Awake";
        case AnchorMode::Stalled: return "Stalled";
        case AnchorMode::OneShot: return "OneShot";
        case AnchorMode::Resident: return "Resident";
        case AnchorMode::Ducked: return "Ducked";
        case AnchorMode::Sequenced: return "Sequenced";
        case AnchorMode::Open: return "Open";
        case AnchorMode::Dirty: return "Dirty";
        case AnchorMode::Visible: return "Visible";
    }
    return "?";
}

inline uint32_t hashFrameMixMt(const void* data, size_t n, uint32_t seed = 0x76B6C2A3u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF606C99Du; k = (k << 17) | (k >> 15); k *= 0x24E1CE3Fu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xE3859BB0u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF606C99Du; t = (t << 17) | (t >> 15); t *= 0x24E1CE3Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CursorSink: ring of formatted log records; oldest overwritten when full.
class CursorSink {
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

// CursorSinkSparse: ring of formatted log records; oldest overwritten when full.
class CursorSinkSparse {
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

// FrameMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class FrameMapping {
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
    ~FrameMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashNodeMix(const void* data, size_t n, uint32_t seed = 0x31974CAFu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x03FC41D3u; k = (k << 17) | (k >> 15); k *= 0xBC92289Fu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xC852B49Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x03FC41D3u; t = (t << 17) | (t >> 15); t *= 0xBC92289Fu;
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

inline uint32_t hashPixelMix(const void* data, size_t n, uint32_t seed = 0xF700155Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x33B7B771u; k = (k << 13) | (k >> 19); k *= 0x98ACBA87u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x439A9C62u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x33B7B771u; t = (t << 13) | (t >> 19); t *= 0x98ACBA87u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FrameSinkLinear: ring of formatted log records; oldest overwritten when full.
class FrameSinkLinear {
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

} // namespace ath::platform
