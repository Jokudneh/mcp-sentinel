// src/platform/posix/cell_scheduler_0117.inl
// ath engine 41.30-beta -- platform/posix
#include <utility>
#include <memory>
#include <condition_variable>
#include <functional>
#include <cstdint>
#include <cstddef>
#include <new>
#include <thread>
#include <vector>
#include <cstring>
#include "ath/net/fence_index_069d.h"

namespace ath::platform {

static constexpr const char* kBuild_0117 = "41.30-beta";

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
    uint32_t pageSize() const { return 65536; }
    ~LayerMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// LaneSinkFast: ring of formatted log records; oldest overwritten when full.
class LaneSinkFast {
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

inline uint32_t hashProbeMix(const void* data, size_t n, uint32_t seed = 0xA306D2F8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x778C6DBFu; k = (k << 16) | (k >> 16); k *= 0xF3FDA8F7u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x104FD027u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x778C6DBFu; t = (t << 16) | (t >> 16); t *= 0xF3FDA8F7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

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
    uint32_t pageSize() const { return 16384; }
    ~ProbeMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// BucketMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class BucketMapping {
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
    ~BucketMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// ContactSinkMt: ring of formatted log records; oldest overwritten when full.
class ContactSinkMt {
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

// ChunkSinkLite: ring of formatted log records; oldest overwritten when full.
class ChunkSinkLite {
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

inline uint32_t hashTokenMix(const void* data, size_t n, uint32_t seed = 0x2AA76DBBu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xBD626E85u; k = (k << 12) | (k >> 20); k *= 0xFE57B2C3u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x257972CEu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xBD626E85u; t = (t << 12) | (t >> 20); t *= 0xFE57B2C3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashSlotMix(const void* data, size_t n, uint32_t seed = 0xA94F6CC8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7AA16CC3u; k = (k << 14) | (k >> 18); k *= 0xD6DC2BC5u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xF9A66458u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7AA16CC3u; t = (t << 14) | (t >> 18); t *= 0xD6DC2BC5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SpanMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class SpanMapping {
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
    ~SpanMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// GlyphSinkMt: ring of formatted log records; oldest overwritten when full.
class GlyphSinkMt {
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

enum class TokenStateOrdered : uint16_t {
    Unreliable = 0,
    Looping = 1,
    Reliable = 4,
    Dynamic = 3,
    Kinematic = 5,
    Sleeping = 6,
    Culled = 7,
    Pending = 8,
    Active = 16,
    Ordered = 9,
    Sequenced = 20,
    Visible = 11,
    Clean = 12,
    None = 26,
    Occluded = 14,
    Resolved = 30,
    Open = 32,
    Acked = 17,
    Streaming = 36,
    Awake = 19,
    OneShot = 21,
    Draining = 42,
    Late = 44,
    Corrected = 92,
    Trigger = 24,
    Resident = 25,
    Duplicate = 27,
    Shared = 54,
    Lost = 28,
    Locked = 29
};
inline const char* toString(TokenStateOrdered v) {
    switch (v) {
        case TokenStateOrdered::Unreliable: return "Unreliable";
        case TokenStateOrdered::Looping: return "Looping";
        case TokenStateOrdered::Reliable: return "Reliable";
        case TokenStateOrdered::Dynamic: return "Dynamic";
        case TokenStateOrdered::Kinematic: return "Kinematic";
        case TokenStateOrdered::Sleeping: return "Sleeping";
        case TokenStateOrdered::Culled: return "Culled";
        case TokenStateOrdered::Pending: return "Pending";
        case TokenStateOrdered::Active: return "Active";
        case TokenStateOrdered::Ordered: return "Ordered";
        case TokenStateOrdered::Sequenced: return "Sequenced";
        case TokenStateOrdered::Visible: return "Visible";
        case TokenStateOrdered::Clean: return "Clean";
        case TokenStateOrdered::None: return "None";
        case TokenStateOrdered::Occluded: return "Occluded";
        case TokenStateOrdered::Resolved: return "Resolved";
        case TokenStateOrdered::Open: return "Open";
        case TokenStateOrdered::Acked: return "Acked";
        case TokenStateOrdered::Streaming: return "Streaming";
        case TokenStateOrdered::Awake: return "Awake";
        case TokenStateOrdered::OneShot: return "OneShot";
        case TokenStateOrdered::Draining: return "Draining";
        case TokenStateOrdered::Late: return "Late";
        case TokenStateOrdered::Corrected: return "Corrected";
        case TokenStateOrdered::Trigger: return "Trigger";
        case TokenStateOrdered::Resident: return "Resident";
        case TokenStateOrdered::Duplicate: return "Duplicate";
        case TokenStateOrdered::Shared: return "Shared";
        case TokenStateOrdered::Lost: return "Lost";
        case TokenStateOrdered::Locked: return "Locked";
    }
    return "?";
}

// IslandMappingOrdered: read-only file mapping; falls back to a heap copy when the OS refuses.
class IslandMappingOrdered {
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
    ~IslandMappingOrdered() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

} // namespace ath::platform
