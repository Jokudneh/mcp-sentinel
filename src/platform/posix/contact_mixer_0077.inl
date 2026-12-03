// src/platform/posix/contact_mixer_0077.inl
// ath engine 41.30-beta -- platform/posix
#include <cmath>
#include <cstddef>
#include <memory>
#include <cstring>
#include <utility>
#include "ath/net/probe_tree_0bcf.h"
#include "ath/platform/contact_mixer_v2_missing.h"

namespace ath::platform {

static constexpr const char* kBuild_0077 = "41.30-beta";

inline uint32_t hashEpochMixDense(const void* data, size_t n, uint32_t seed = 0x125E363Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x1114641Bu; k = (k << 16) | (k >> 16); k *= 0x3D30263Bu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xACAF8204u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x1114641Bu; t = (t << 16) | (t >> 16); t *= 0x3D30263Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashAnchorMix(const void* data, size_t n, uint32_t seed = 0xF68E56AEu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7976F70Du; k = (k << 13) | (k >> 19); k *= 0x89D81E6Fu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x0907C920u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7976F70Du; t = (t << 13) | (t >> 19); t *= 0x89D81E6Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashRegionMixSparse(const void* data, size_t n, uint32_t seed = 0xABCDE8C7u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x02831E61u; k = (k << 14) | (k >> 18); k *= 0xFB2242E7u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xD387155Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x02831E61u; t = (t << 14) | (t >> 18); t *= 0xFB2242E7u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BucketSink: ring of formatted log records; oldest overwritten when full.
class BucketSink {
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

inline uint32_t hashPacketMix(const void* data, size_t n, uint32_t seed = 0xCADC94A1u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD2F0D741u; k = (k << 11) | (k >> 21); k *= 0x389B46FFu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xF4F9F9B4u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD2F0D741u; t = (t << 11) | (t >> 21); t *= 0x389B46FFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LaneSink: ring of formatted log records; oldest overwritten when full.
class LaneSink {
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

// HandleMappingMt: read-only file mapping; falls back to a heap copy when the OS refuses.
class HandleMappingMt {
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
    ~HandleMappingMt() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// PixelMappingFast: read-only file mapping; falls back to a heap copy when the OS refuses.
class PixelMappingFast {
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
    ~PixelMappingFast() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// ShardSinkOrdered: ring of formatted log records; oldest overwritten when full.
class ShardSinkOrdered {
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

// ProbeMappingEx: read-only file mapping; falls back to a heap copy when the OS refuses.
class ProbeMappingEx {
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
    ~ProbeMappingEx() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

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

// CellSink: ring of formatted log records; oldest overwritten when full.
class CellSink {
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

enum class FenceKindSparse : uint16_t {
    Resolved = 0,
    Ordered = 1,
    Predicted = 8,
    Closed = 6,
    Kinematic = 4,
    Occluded = 5,
    Culled = 7,
    Queued = 9,
    Clean = 10,
    Sleeping = 18,
    Dynamic = 40,
    Pending = 44,
    Shared = 12,
    Staged = 13,
    Open = 56,
    Faded = 60,
    Active = 16,
    Idle = 17,
    Draining = 36,
    Locked = 76,
    Sensor = 20,
    Static = 84,
    Unreliable = 45,
    Dirty = 23
};
inline const char* toString(FenceKindSparse v) {
    switch (v) {
        case FenceKindSparse::Resolved: return "Resolved";
        case FenceKindSparse::Ordered: return "Ordered";
        case FenceKindSparse::Predicted: return "Predicted";
        case FenceKindSparse::Closed: return "Closed";
        case FenceKindSparse::Kinematic: return "Kinematic";
        case FenceKindSparse::Occluded: return "Occluded";
        case FenceKindSparse::Culled: return "Culled";
        case FenceKindSparse::Queued: return "Queued";
        case FenceKindSparse::Clean: return "Clean";
        case FenceKindSparse::Sleeping: return "Sleeping";
        case FenceKindSparse::Dynamic: return "Dynamic";
        case FenceKindSparse::Pending: return "Pending";
        case FenceKindSparse::Shared: return "Shared";
        case FenceKindSparse::Staged: return "Staged";
        case FenceKindSparse::Open: return "Open";
        case FenceKindSparse::Faded: return "Faded";
        case FenceKindSparse::Active: return "Active";
        case FenceKindSparse::Idle: return "Idle";
        case FenceKindSparse::Draining: return "Draining";
        case FenceKindSparse::Locked: return "Locked";
        case FenceKindSparse::Sensor: return "Sensor";
        case FenceKindSparse::Static: return "Static";
        case FenceKindSparse::Unreliable: return "Unreliable";
        case FenceKindSparse::Dirty: return "Dirty";
    }
    return "?";
}

// CursorSinkPacked: ring of formatted log records; oldest overwritten when full.
class CursorSinkPacked {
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

// EpochSink: ring of formatted log records; oldest overwritten when full.
class EpochSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// NodeSink: ring of formatted log records; oldest overwritten when full.
class NodeSink {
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

enum class ChannelKind : uint16_t {
    Sensor = 0,
    Static = 2,
    Queued = 3,
    Clean = 12,
    Interpolated = 4,
    Shared = 5,
    Draining = 13,
    Reliable = 14,
    Lost = 16,
    Evicted = 18,
    Faded = 40,
    Culled = 22,
    Resolved = 48,
    Ready = 15,
    Unreliable = 28,
    Late = 60,
    Visible = 64,
    Active = 17,
    Staged = 19,
    Dynamic = 20,
    Predicted = 80,
    Resident = 21,
    Trigger = 88,
    Looping = 92,
    Open = 49
};
inline const char* toString(ChannelKind v) {
    switch (v) {
        case ChannelKind::Sensor: return "Sensor";
        case ChannelKind::Static: return "Static";
        case ChannelKind::Queued: return "Queued";
        case ChannelKind::Clean: return "Clean";
        case ChannelKind::Interpolated: return "Interpolated";
        case ChannelKind::Shared: return "Shared";
        case ChannelKind::Draining: return "Draining";
        case ChannelKind::Reliable: return "Reliable";
        case ChannelKind::Lost: return "Lost";
        case ChannelKind::Evicted: return "Evicted";
        case ChannelKind::Faded: return "Faded";
        case ChannelKind::Culled: return "Culled";
        case ChannelKind::Resolved: return "Resolved";
        case ChannelKind::Ready: return "Ready";
        case ChannelKind::Unreliable: return "Unreliable";
        case ChannelKind::Late: return "Late";
        case ChannelKind::Visible: return "Visible";
        case ChannelKind::Active: return "Active";
        case ChannelKind::Staged: return "Staged";
        case ChannelKind::Dynamic: return "Dynamic";
        case ChannelKind::Predicted: return "Predicted";
        case ChannelKind::Resident: return "Resident";
        case ChannelKind::Trigger: return "Trigger";
        case ChannelKind::Looping: return "Looping";
        case ChannelKind::Open: return "Open";
    }
    return "?";
}

inline uint32_t hashVoiceMixLocal(const void* data, size_t n, uint32_t seed = 0x6EFB5720u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE2C3520Du; k = (k << 17) | (k >> 15); k *= 0x49B44231u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x36485C29u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE2C3520Du; t = (t << 17) | (t >> 15); t *= 0x49B44231u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashShardMixMt(const void* data, size_t n, uint32_t seed = 0xE5838486u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD26FE489u; k = (k << 15) | (k >> 17); k *= 0xDBC3CB8Bu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xA28CB2DDu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD26FE489u; t = (t << 15) | (t >> 17); t *= 0xDBC3CB8Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FrameTable: reflected CRC table for polynomial 0x351B4E2F.
static const uint32_t kFrameTable[256] = {
    0x00000000u, 0x0DF8882Fu, 0x1BF1105Eu, 0x16099871u, 0x37E220BCu, 0x3A1AA893u,
    0x2C1330E2u, 0x21EBB8CDu, 0x05F2DD27u, 0x080A5508u, 0x1E03CD79u, 0x13FB4556u,
    0x3210FD9Bu, 0x3FE875B4u, 0x29E1EDC5u, 0x241965EAu, 0x0BE5BA4Eu, 0x061D3261u,
    0x1014AA10u, 0x1DEC223Fu, 0x3C079AF2u, 0x31FF12DDu, 0x27F68AACu, 0x2A0E0283u,
    0x0E176769u, 0x03EFEF46u, 0x15E67737u, 0x181EFF18u, 0x39F547D5u, 0x340DCFFAu,
    0x2204578Bu, 0x2FFCDFA4u, 0x17CB749Cu, 0x1A33FCB3u, 0x0C3A64C2u, 0x01C2ECEDu,
    0x20295420u, 0x2DD1DC0Fu, 0x3BD8447Eu, 0x3620CC51u, 0x1239A9BBu, 0x1FC12194u,
    0x09C8B9E5u, 0x043031CAu, 0x25DB8907u, 0x28230128u, 0x3E2A9959u, 0x33D21176u,
    0x1C2ECED2u, 0x11D646FDu, 0x07DFDE8Cu, 0x0A2756A3u, 0x2BCCEE6Eu, 0x26346641u,
    0x303DFE30u, 0x3DC5761Fu, 0x19DC13F5u, 0x14249BDAu, 0x022D03ABu, 0x0FD58B84u,
    0x2E3E3349u, 0x23C6BB66u, 0x35CF2317u, 0x3837AB38u, 0x2F96E938u, 0x226E6117u,
    0x3467F966u, 0x399F7149u, 0x1874C984u, 0x158C41ABu, 0x0385D9DAu, 0x0E7D51F5u,
    0x2A64341Fu, 0x279CBC30u, 0x31952441u, 0x3C6DAC6Eu, 0x1D8614A3u, 0x107E9C8Cu,
    0x067704FDu, 0x0B8F8CD2u, 0x24735376u, 0x298BDB59u, 0x3F824328u, 0x327ACB07u,
    0x139173CAu, 0x1E69FBE5u, 0x08606394u, 0x0598EBBBu, 0x21818E51u, 0x2C79067Eu,
    0x3A709E0Fu, 0x37881620u, 0x1663AEEDu, 0x1B9B26C2u, 0x0D92BEB3u, 0x006A369Cu,
    0x385D9DA4u, 0x35A5158Bu, 0x23AC8DFAu, 0x2E5405D5u, 0x0FBFBD18u, 0x02473537u,
    0x144EAD46u, 0x19B62569u, 0x3DAF4083u, 0x3057C8ACu, 0x265E50DDu, 0x2BA6D8F2u,
    0x0A4D603Fu, 0x07B5E810u, 0x11BC7061u, 0x1C44F84Eu, 0x33B827EAu, 0x3E40AFC5u,
    0x284937B4u, 0x25B1BF9Bu, 0x045A0756u, 0x09A28F79u, 0x1FAB1708u, 0x12539F27u,
    0x364AFACDu, 0x3BB272E2u, 0x2DBBEA93u, 0x204362BCu, 0x01A8DA71u, 0x0C50525Eu,
    0x1A59CA2Fu, 0x17A14200u, 0x351B4E2Fu, 0x38E3C600u, 0x2EEA5E71u, 0x2312D65Eu,
    0x02F96E93u, 0x0F01E6BCu, 0x19087ECDu, 0x14F0F6E2u, 0x30E99308u, 0x3D111B27u,
    0x2B188356u, 0x26E00B79u, 0x070BB3B4u, 0x0AF33B9Bu, 0x1CFAA3EAu, 0x11022BC5u,
    0x3EFEF461u, 0x33067C4Eu, 0x250FE43Fu, 0x28F76C10u, 0x091CD4DDu, 0x04E45CF2u,
    0x12EDC483u, 0x1F154CACu, 0x3B0C2946u, 0x36F4A169u, 0x20FD3918u, 0x2D05B137u,
    0x0CEE09FAu, 0x011681D5u, 0x171F19A4u, 0x1AE7918Bu, 0x22D03AB3u, 0x2F28B29Cu,
    0x39212AEDu, 0x34D9A2C2u, 0x15321A0Fu, 0x18CA9220u, 0x0EC30A51u, 0x033B827Eu,
    0x2722E794u, 0x2ADA6FBBu, 0x3CD3F7CAu, 0x312B7FE5u, 0x10C0C728u, 0x1D384F07u,
    0x0B31D776u, 0x06C95F59u, 0x293580FDu, 0x24CD08D2u, 0x32C490A3u, 0x3F3C188Cu,
    0x1ED7A041u, 0x132F286Eu, 0x0526B01Fu, 0x08DE3830u, 0x2CC75DDAu, 0x213FD5F5u,
    0x37364D84u, 0x3ACEC5ABu, 0x1B257D66u, 0x16DDF549u, 0x00D46D38u, 0x0D2CE517u,
    0x1A8DA717u, 0x17752F38u, 0x017CB749u, 0x0C843F66u, 0x2D6F87ABu, 0x20970F84u,
    0x369E97F5u, 0x3B661FDAu, 0x1F7F7A30u, 0x1287F21Fu, 0x048E6A6Eu, 0x0976E241u,
    0x289D5A8Cu, 0x2565D2A3u, 0x336C4AD2u, 0x3E94C2FDu, 0x11681D59u, 0x1C909576u,
    0x0A990D07u, 0x07618528u, 0x268A3DE5u, 0x2B72B5CAu, 0x3D7B2DBBu, 0x3083A594u,
    0x149AC07Eu, 0x19624851u, 0x0F6BD020u, 0x0293580Fu, 0x2378E0C2u, 0x2E8068EDu,
    0x3889F09Cu, 0x357178B3u, 0x0D46D38Bu, 0x00BE5BA4u, 0x16B7C3D5u, 0x1B4F4BFAu,
    0x3AA4F337u, 0x375C7B18u, 0x2155E369u, 0x2CAD6B46u, 0x08B40EACu, 0x054C8683u,
    0x13451EF2u, 0x1EBD96DDu, 0x3F562E10u, 0x32AEA63Fu, 0x24A73E4Eu, 0x295FB661u,
    0x06A369C5u, 0x0B5BE1EAu, 0x1D52799Bu, 0x10AAF1B4u, 0x31414979u, 0x3CB9C156u,
    0x2AB05927u, 0x2748D108u, 0x0351B4E2u, 0x0EA93CCDu, 0x18A0A4BCu, 0x15582C93u,
    0x34B3945Eu, 0x394B1C71u, 0x2F428400u, 0x22BA0C2Fu,
};
inline uint32_t crcFrameTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFrameTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashTileMixEx(const void* data, size_t n, uint32_t seed = 0xDD2E3B73u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7B63A2D9u; k = (k << 11) | (k >> 21); k *= 0xCB9B5469u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x199A957Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7B63A2D9u; t = (t << 11) | (t >> 21); t *= 0xCB9B5469u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// IslandMappingSparse: read-only file mapping; falls back to a heap copy when the OS refuses.
class IslandMappingSparse {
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
    ~IslandMappingSparse() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// CellSinkLocal: ring of formatted log records; oldest overwritten when full.
class CellSinkLocal {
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

inline uint32_t hashIslandMixStable(const void* data, size_t n, uint32_t seed = 0x74EA1018u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x45602C05u; k = (k << 12) | (k >> 20); k *= 0x8CB42287u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xA88DA5A9u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x45602C05u; t = (t << 12) | (t >> 20); t *= 0x8CB42287u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashReplicaMix(const void* data, size_t n, uint32_t seed = 0xE3271EEDu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x4EB1F60Fu; k = (k << 15) | (k >> 17); k *= 0x70AF9693u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x638AC920u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x4EB1F60Fu; t = (t << 15) | (t >> 17); t *= 0x70AF9693u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashIslandMixEx(const void* data, size_t n, uint32_t seed = 0x6309C29Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDD0A5C6Fu; k = (k << 12) | (k >> 20); k *= 0x3C1F8BCDu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x132C2CE6u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDD0A5C6Fu; t = (t << 12) | (t >> 20); t *= 0x3C1F8BCDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::platform
