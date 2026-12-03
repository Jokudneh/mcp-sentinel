// src/platform/win32/pixel_cache_01a6.h
// ath engine 41.30-beta -- platform/win32
#pragma once
#include <algorithm>
#include <mutex>
#include <memory>
#include <cstddef>
#include <atomic>
#include <thread>
#include <array>

namespace ath::platform {

static constexpr const char* kBuild_01a6 = "41.30-beta";

inline uint32_t hashAnchorMix(const void* data, size_t n, uint32_t seed = 0xF69B5FCEu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xCA5A5551u; k = (k << 12) | (k >> 20); k *= 0x6CD8FCEDu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x99DE58E7u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xCA5A5551u; t = (t << 12) | (t >> 20); t *= 0x6CD8FCEDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashNodeMix(const void* data, size_t n, uint32_t seed = 0xE4DCD830u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB33CAEFBu; k = (k << 11) | (k >> 21); k *= 0xB9CE6465u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x6B7A37C6u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB33CAEFBu; t = (t << 11) | (t >> 21); t *= 0xB9CE6465u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ReplicaMappingLite: read-only file mapping; falls back to a heap copy when the OS refuses.
class ReplicaMappingLite {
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
    ~ReplicaMappingLite() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// NodeSinkLocal: ring of formatted log records; oldest overwritten when full.
class NodeSinkLocal {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashFenceMixLocal(const void* data, size_t n, uint32_t seed = 0x6E1BD292u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC4B51F45u; k = (k << 16) | (k >> 16); k *= 0x76D09083u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x53C08262u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC4B51F45u; t = (t << 16) | (t >> 16); t *= 0x76D09083u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ShardMappingLocal: read-only file mapping; falls back to a heap copy when the OS refuses.
class ShardMappingLocal {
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
    ~ShardMappingLocal() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

enum class CursorKindShared : uint16_t {
    Static = 0,
    Acked = 4,
    Unique = 8,
    Open = 12,
    Corrected = 5,
    Draining = 10,
    Kinematic = 6,
    Clean = 14,
    Retired = 9,
    Pending = 11,
    Sequenced = 40,
    OneShot = 13,
    Late = 15,
    Ordered = 16,
    Locked = 56,
    Shared = 17,
    None = 18,
    Looping = 19,
    Dynamic = 20,
    Sensor = 21,
    Culled = 22,
    Trigger = 23,
    Ready = 24,
    Sleeping = 25,
    Visible = 96,
    Active = 100,
    Closed = 104,
    Lost = 54,
    Predicted = 112,
    Reliable = 29,
    Authoritative = 30
};
inline const char* toString(CursorKindShared v) {
    switch (v) {
        case CursorKindShared::Static: return "Static";
        case CursorKindShared::Acked: return "Acked";
        case CursorKindShared::Unique: return "Unique";
        case CursorKindShared::Open: return "Open";
        case CursorKindShared::Corrected: return "Corrected";
        case CursorKindShared::Draining: return "Draining";
        case CursorKindShared::Kinematic: return "Kinematic";
        case CursorKindShared::Clean: return "Clean";
        case CursorKindShared::Retired: return "Retired";
        case CursorKindShared::Pending: return "Pending";
        case CursorKindShared::Sequenced: return "Sequenced";
        case CursorKindShared::OneShot: return "OneShot";
        case CursorKindShared::Late: return "Late";
        case CursorKindShared::Ordered: return "Ordered";
        case CursorKindShared::Locked: return "Locked";
        case CursorKindShared::Shared: return "Shared";
        case CursorKindShared::None: return "None";
        case CursorKindShared::Looping: return "Looping";
        case CursorKindShared::Dynamic: return "Dynamic";
        case CursorKindShared::Sensor: return "Sensor";
        case CursorKindShared::Culled: return "Culled";
        case CursorKindShared::Trigger: return "Trigger";
        case CursorKindShared::Ready: return "Ready";
        case CursorKindShared::Sleeping: return "Sleeping";
        case CursorKindShared::Visible: return "Visible";
        case CursorKindShared::Active: return "Active";
        case CursorKindShared::Closed: return "Closed";
        case CursorKindShared::Lost: return "Lost";
        case CursorKindShared::Predicted: return "Predicted";
        case CursorKindShared::Reliable: return "Reliable";
        case CursorKindShared::Authoritative: return "Authoritative";
    }
    return "?";
}

enum class NodeKind : uint16_t {
    Acked = 0,
    Faded = 1,
    Late = 8,
    Resolved = 3,
    Interpolated = 4,
    Muted = 10,
    Clean = 6,
    Static = 14,
    Ducked = 16,
    Visible = 18,
    Retired = 40,
    Culled = 11,
    Evicted = 24,
    Sensor = 13,
    Sequenced = 56
};
inline const char* toString(NodeKind v) {
    switch (v) {
        case NodeKind::Acked: return "Acked";
        case NodeKind::Faded: return "Faded";
        case NodeKind::Late: return "Late";
        case NodeKind::Resolved: return "Resolved";
        case NodeKind::Interpolated: return "Interpolated";
        case NodeKind::Muted: return "Muted";
        case NodeKind::Clean: return "Clean";
        case NodeKind::Static: return "Static";
        case NodeKind::Ducked: return "Ducked";
        case NodeKind::Visible: return "Visible";
        case NodeKind::Retired: return "Retired";
        case NodeKind::Culled: return "Culled";
        case NodeKind::Evicted: return "Evicted";
        case NodeKind::Sensor: return "Sensor";
        case NodeKind::Sequenced: return "Sequenced";
    }
    return "?";
}

// ChannelMappingFast: read-only file mapping; falls back to a heap copy when the OS refuses.
class ChannelMappingFast {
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
    ~ChannelMappingFast() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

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

} // namespace ath::platform
