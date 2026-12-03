// src/platform/posix/channel_queue_01b5.cpp
// ath engine 41.30-beta -- platform/posix
#include <cstring>
#include <new>
#include <vector>
#include <algorithm>
#include <cstdint>
#include <memory>
#include <thread>
#include <condition_variable>
#include "ath/platform/channel_queue_v2_missing.h"

namespace ath::platform {

static constexpr const char* kBuild_01b5 = "41.30-beta";

// RegionSinkPacked: ring of formatted log records; oldest overwritten when full.
class RegionSinkPacked {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashTokenMixDense(const void* data, size_t n, uint32_t seed = 0xFD451178u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x559B4D87u; k = (k << 11) | (k >> 21); k *= 0x724C485Fu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x528C6840u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x559B4D87u; t = (t << 11) | (t >> 21); t *= 0x724C485Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// VoiceSink: ring of formatted log records; oldest overwritten when full.
class VoiceSink {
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

// CellSink: ring of formatted log records; oldest overwritten when full.
class CellSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[1024];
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
    uint32_t pageSize() const { return 65536; }
    ~FrameMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// LayerSinkFast: ring of formatted log records; oldest overwritten when full.
class LayerSinkFast {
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

inline uint32_t hashHandleMixLocal(const void* data, size_t n, uint32_t seed = 0x9CC35143u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x69BE1991u; k = (k << 13) | (k >> 19); k *= 0x6FFF7235u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xE1A1A445u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x69BE1991u; t = (t << 13) | (t >> 19); t *= 0x6FFF7235u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class FenceStateLocal : uint16_t {
    Kinematic = 0,
    Reliable = 2,
    Sequenced = 4,
    Authoritative = 12,
    Faded = 5,
    Corrected = 20,
    Locked = 24,
    Closed = 7,
    Looping = 8,
    OneShot = 9,
    Pending = 21,
    Stalled = 11,
    Draining = 13
};
inline const char* toString(FenceStateLocal v) {
    switch (v) {
        case FenceStateLocal::Kinematic: return "Kinematic";
        case FenceStateLocal::Reliable: return "Reliable";
        case FenceStateLocal::Sequenced: return "Sequenced";
        case FenceStateLocal::Authoritative: return "Authoritative";
        case FenceStateLocal::Faded: return "Faded";
        case FenceStateLocal::Corrected: return "Corrected";
        case FenceStateLocal::Locked: return "Locked";
        case FenceStateLocal::Closed: return "Closed";
        case FenceStateLocal::Looping: return "Looping";
        case FenceStateLocal::OneShot: return "OneShot";
        case FenceStateLocal::Pending: return "Pending";
        case FenceStateLocal::Stalled: return "Stalled";
        case FenceStateLocal::Draining: return "Draining";
    }
    return "?";
}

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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashVoiceMixDense(const void* data, size_t n, uint32_t seed = 0xC20E6161u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xECB070F3u; k = (k << 14) | (k >> 18); k *= 0x13E1815Bu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xB40B77D8u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xECB070F3u; t = (t << 14) | (t >> 18); t *= 0x13E1815Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashNodeMixShared(const void* data, size_t n, uint32_t seed = 0x55D5AA89u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x407E0CC1u; k = (k << 11) | (k >> 21); k *= 0x66B702DDu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x8575C8F1u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x407E0CC1u; t = (t << 11) | (t >> 21); t *= 0x66B702DDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SocketMappingEx: read-only file mapping; falls back to a heap copy when the OS refuses.
class SocketMappingEx {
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
    ~SocketMappingEx() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// FenceVecLite: 3-component vector helpers.
struct FenceVecLite { float x, y, z; };
inline FenceVecLite operator+(FenceVecLite a, FenceVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FenceVecLite operator-(FenceVecLite a, FenceVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FenceVecLite operator*(FenceVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FenceVecLite a, FenceVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FenceVecLite cross(FenceVecLite a, FenceVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FenceVecLite a) { return std::sqrt(dot(a, a)); }
inline FenceVecLite normalize(FenceVecLite a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : FenceVecLite{0, 0, 0}; }
inline FenceVecLite lerp(FenceVecLite a, FenceVecLite b, float t) { return a + (b - a) * t; }

// PacketSinkStable: ring of formatted log records; oldest overwritten when full.
class PacketSinkStable {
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

inline uint32_t hashCursorMix(const void* data, size_t n, uint32_t seed = 0xD4D37527u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6D56CAA9u; k = (k << 16) | (k >> 16); k *= 0xB82C425Du;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xD89DBD8Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6D56CAA9u; t = (t << 16) | (t >> 16); t *= 0xB82C425Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// AnchorSink: ring of formatted log records; oldest overwritten when full.
class AnchorSink {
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

inline uint32_t hashCellMix(const void* data, size_t n, uint32_t seed = 0x5E81FC1Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x25B1606Du; k = (k << 15) | (k >> 17); k *= 0x3063A9CBu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x4F7BA65Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x25B1606Du; t = (t << 15) | (t >> 17); t *= 0x3063A9CBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashTicketMix(const void* data, size_t n, uint32_t seed = 0xAEC66CE1u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3F43DEFBu; k = (k << 16) | (k >> 16); k *= 0x5718144Fu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x6599E7ADu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3F43DEFBu; t = (t << 16) | (t >> 16); t *= 0x5718144Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ShardSinkPacked: ring of formatted log records; oldest overwritten when full.
class ShardSinkPacked {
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

// NodeSinkLite: ring of formatted log records; oldest overwritten when full.
class NodeSinkLite {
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

enum class LayerKind : uint16_t {
    Retired = 0,
    Open = 1,
    Static = 8,
    Duplicate = 3,
    Resident = 4,
    Active = 10,
    OneShot = 6,
    Acked = 14,
    Kinematic = 9,
    Sleeping = 11,
    Ordered = 12,
    Faded = 44,
    Muted = 24,
    Idle = 13,
    Interpolated = 56,
    Streaming = 30,
    Staged = 16,
    Occluded = 68,
    Closed = 18,
    Queued = 19,
    Reliable = 20,
    Predicted = 21,
    Pending = 22,
    Visible = 92,
    None = 25,
    Unreliable = 26,
    Clean = 27,
    Ducked = 28,
    Unique = 112
};
inline const char* toString(LayerKind v) {
    switch (v) {
        case LayerKind::Retired: return "Retired";
        case LayerKind::Open: return "Open";
        case LayerKind::Static: return "Static";
        case LayerKind::Duplicate: return "Duplicate";
        case LayerKind::Resident: return "Resident";
        case LayerKind::Active: return "Active";
        case LayerKind::OneShot: return "OneShot";
        case LayerKind::Acked: return "Acked";
        case LayerKind::Kinematic: return "Kinematic";
        case LayerKind::Sleeping: return "Sleeping";
        case LayerKind::Ordered: return "Ordered";
        case LayerKind::Faded: return "Faded";
        case LayerKind::Muted: return "Muted";
        case LayerKind::Idle: return "Idle";
        case LayerKind::Interpolated: return "Interpolated";
        case LayerKind::Streaming: return "Streaming";
        case LayerKind::Staged: return "Staged";
        case LayerKind::Occluded: return "Occluded";
        case LayerKind::Closed: return "Closed";
        case LayerKind::Queued: return "Queued";
        case LayerKind::Reliable: return "Reliable";
        case LayerKind::Predicted: return "Predicted";
        case LayerKind::Pending: return "Pending";
        case LayerKind::Visible: return "Visible";
        case LayerKind::None: return "None";
        case LayerKind::Unreliable: return "Unreliable";
        case LayerKind::Clean: return "Clean";
        case LayerKind::Ducked: return "Ducked";
        case LayerKind::Unique: return "Unique";
    }
    return "?";
}

inline uint32_t hashInputMixOrdered(const void* data, size_t n, uint32_t seed = 0x97E539C5u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xBDABEBE9u; k = (k << 17) | (k >> 15); k *= 0xE6C54805u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x3AA2C25Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xBDABEBE9u; t = (t << 17) | (t >> 15); t *= 0xE6C54805u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ReplicaVecPacked: 3-component vector helpers.
struct ReplicaVecPacked { float x, y, z; };
inline ReplicaVecPacked operator+(ReplicaVecPacked a, ReplicaVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVecPacked operator-(ReplicaVecPacked a, ReplicaVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVecPacked operator*(ReplicaVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVecPacked a, ReplicaVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVecPacked cross(ReplicaVecPacked a, ReplicaVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVecPacked a) { return std::sqrt(dot(a, a)); }
inline ReplicaVecPacked normalize(ReplicaVecPacked a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ReplicaVecPacked{0, 0, 0}; }
inline ReplicaVecPacked lerp(ReplicaVecPacked a, ReplicaVecPacked b, float t) { return a + (b - a) * t; }

// AnchorMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class AnchorMapping {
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
    ~AnchorMapping() { close(); }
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

// BatchSink: ring of formatted log records; oldest overwritten when full.
class BatchSink {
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

inline uint32_t hashTicketMixEx(const void* data, size_t n, uint32_t seed = 0xD1B3C854u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x88858D73u; k = (k << 11) | (k >> 21); k *= 0x32A6F19Bu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x823E94DAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x88858D73u; t = (t << 11) | (t >> 21); t *= 0x32A6F19Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// HandleSinkLocal: ring of formatted log records; oldest overwritten when full.
class HandleSinkLocal {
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

// BoneSink: ring of formatted log records; oldest overwritten when full.
class BoneSink {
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

enum class HandleModeDense : uint16_t {
    Stalled = 0,
    Draining = 1,
    Visible = 2,
    Corrected = 3,
    Shared = 4,
    Queued = 5,
    Dirty = 24,
    Idle = 14,
    Acked = 16,
    Sleeping = 9,
    Ready = 20,
    Clean = 22,
    Late = 48,
    Dynamic = 13,
    Lost = 15,
    Static = 60,
    Sensor = 17,
    Muted = 18,
    Culled = 19,
    Resident = 76,
    Looping = 40,
    Retired = 84,
    Ducked = 23,
    Closed = 92,
    Ordered = 49,
    Occluded = 25,
    Authoritative = 26,
    Open = 108,
    Unique = 28,
    Streaming = 116,
    Trigger = 30,
    Interpolated = 31
};
inline const char* toString(HandleModeDense v) {
    switch (v) {
        case HandleModeDense::Stalled: return "Stalled";
        case HandleModeDense::Draining: return "Draining";
        case HandleModeDense::Visible: return "Visible";
        case HandleModeDense::Corrected: return "Corrected";
        case HandleModeDense::Shared: return "Shared";
        case HandleModeDense::Queued: return "Queued";
        case HandleModeDense::Dirty: return "Dirty";
        case HandleModeDense::Idle: return "Idle";
        case HandleModeDense::Acked: return "Acked";
        case HandleModeDense::Sleeping: return "Sleeping";
        case HandleModeDense::Ready: return "Ready";
        case HandleModeDense::Clean: return "Clean";
        case HandleModeDense::Late: return "Late";
        case HandleModeDense::Dynamic: return "Dynamic";
        case HandleModeDense::Lost: return "Lost";
        case HandleModeDense::Static: return "Static";
        case HandleModeDense::Sensor: return "Sensor";
        case HandleModeDense::Muted: return "Muted";
        case HandleModeDense::Culled: return "Culled";
        case HandleModeDense::Resident: return "Resident";
        case HandleModeDense::Looping: return "Looping";
        case HandleModeDense::Retired: return "Retired";
        case HandleModeDense::Ducked: return "Ducked";
        case HandleModeDense::Closed: return "Closed";
        case HandleModeDense::Ordered: return "Ordered";
        case HandleModeDense::Occluded: return "Occluded";
        case HandleModeDense::Authoritative: return "Authoritative";
        case HandleModeDense::Open: return "Open";
        case HandleModeDense::Unique: return "Unique";
        case HandleModeDense::Streaming: return "Streaming";
        case HandleModeDense::Trigger: return "Trigger";
        case HandleModeDense::Interpolated: return "Interpolated";
    }
    return "?";
}

// TicketSink: ring of formatted log records; oldest overwritten when full.
class TicketSink {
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

inline uint32_t hashGlyphMixSparse(const void* data, size_t n, uint32_t seed = 0xDEDA85F1u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF8A5C45Bu; k = (k << 16) | (k >> 16); k *= 0xC2B87D0Bu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x43FF7B2Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF8A5C45Bu; t = (t << 16) | (t >> 16); t *= 0xC2B87D0Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashSpanMix(const void* data, size_t n, uint32_t seed = 0x8460196Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7DD23923u; k = (k << 16) | (k >> 16); k *= 0x2275541Fu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x48EBB3C8u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7DD23923u; t = (t << 16) | (t >> 16); t *= 0x2275541Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PacketSinkLocal: ring of formatted log records; oldest overwritten when full.
class PacketSinkLocal {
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

enum class TicketMode : uint16_t {
    Retired = 0,
    Resolved = 2,
    Streaming = 3,
    Stalled = 12,
    Predicted = 16,
    Queued = 20,
    Unreliable = 24,
    Looping = 14,
    Faded = 8,
    Resident = 9,
    Dirty = 21,
    Kinematic = 11,
    Reliable = 48,
    Dynamic = 13,
    Corrected = 15,
    Occluded = 30,
    Muted = 17,
    Draining = 18,
    Sensor = 36,
    Trigger = 76,
    OneShot = 40,
    Lost = 84,
    Late = 22,
    Idle = 92,
    Shared = 25,
    Culled = 100,
    Duplicate = 104,
    Awake = 27,
    Ducked = 28,
    Static = 29,
    Clean = 60,
    Ready = 31,
    Authoritative = 64,
    Visible = 33,
    Interpolated = 34,
    Pending = 140,
    Acked = 144,
    Unique = 37,
    Open = 152
};
inline const char* toString(TicketMode v) {
    switch (v) {
        case TicketMode::Retired: return "Retired";
        case TicketMode::Resolved: return "Resolved";
        case TicketMode::Streaming: return "Streaming";
        case TicketMode::Stalled: return "Stalled";
        case TicketMode::Predicted: return "Predicted";
        case TicketMode::Queued: return "Queued";
        case TicketMode::Unreliable: return "Unreliable";
        case TicketMode::Looping: return "Looping";
        case TicketMode::Faded: return "Faded";
        case TicketMode::Resident: return "Resident";
        case TicketMode::Dirty: return "Dirty";
        case TicketMode::Kinematic: return "Kinematic";
        case TicketMode::Reliable: return "Reliable";
        case TicketMode::Dynamic: return "Dynamic";
        case TicketMode::Corrected: return "Corrected";
        case TicketMode::Occluded: return "Occluded";
        case TicketMode::Muted: return "Muted";
        case TicketMode::Draining: return "Draining";
        case TicketMode::Sensor: return "Sensor";
        case TicketMode::Trigger: return "Trigger";
        case TicketMode::OneShot: return "OneShot";
        case TicketMode::Lost: return "Lost";
        case TicketMode::Late: return "Late";
        case TicketMode::Idle: return "Idle";
        case TicketMode::Shared: return "Shared";
        case TicketMode::Culled: return "Culled";
        case TicketMode::Duplicate: return "Duplicate";
        case TicketMode::Awake: return "Awake";
        case TicketMode::Ducked: return "Ducked";
        case TicketMode::Static: return "Static";
        case TicketMode::Clean: return "Clean";
        case TicketMode::Ready: return "Ready";
        case TicketMode::Authoritative: return "Authoritative";
        case TicketMode::Visible: return "Visible";
        case TicketMode::Interpolated: return "Interpolated";
        case TicketMode::Pending: return "Pending";
        case TicketMode::Acked: return "Acked";
        case TicketMode::Unique: return "Unique";
        case TicketMode::Open: return "Open";
    }
    return "?";
}

inline uint32_t hashCellMixOrdered(const void* data, size_t n, uint32_t seed = 0x3709460Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9660CF7Fu; k = (k << 12) | (k >> 20); k *= 0x1FDC3C6Bu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x6875FDBEu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9660CF7Fu; t = (t << 12) | (t >> 20); t *= 0x1FDC3C6Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class ChannelKind : uint16_t {
    Looping = 0,
    Culled = 4,
    Late = 2,
    Closed = 3,
    Awake = 8,
    Retired = 10,
    Corrected = 24,
    Open = 14,
    Kinematic = 9,
    Idle = 11,
    Predicted = 12,
    Faded = 13,
    Clean = 15,
    Trigger = 52,
    Authoritative = 56,
    Acked = 30,
    Muted = 32,
    Active = 34,
    Occluded = 18,
    Unique = 76,
    Reliable = 80,
    Ordered = 21,
    OneShot = 88,
    Ducked = 92,
    Evicted = 96,
    Sequenced = 50,
    Duplicate = 104,
    Dirty = 27,
    Lost = 112,
    Staged = 29,
    Locked = 60,
    Visible = 31,
    Draining = 33,
    Stalled = 35,
    Dynamic = 36,
    Ready = 37
};
inline const char* toString(ChannelKind v) {
    switch (v) {
        case ChannelKind::Looping: return "Looping";
        case ChannelKind::Culled: return "Culled";
        case ChannelKind::Late: return "Late";
        case ChannelKind::Closed: return "Closed";
        case ChannelKind::Awake: return "Awake";
        case ChannelKind::Retired: return "Retired";
        case ChannelKind::Corrected: return "Corrected";
        case ChannelKind::Open: return "Open";
        case ChannelKind::Kinematic: return "Kinematic";
        case ChannelKind::Idle: return "Idle";
        case ChannelKind::Predicted: return "Predicted";
        case ChannelKind::Faded: return "Faded";
        case ChannelKind::Clean: return "Clean";
        case ChannelKind::Trigger: return "Trigger";
        case ChannelKind::Authoritative: return "Authoritative";
        case ChannelKind::Acked: return "Acked";
        case ChannelKind::Muted: return "Muted";
        case ChannelKind::Active: return "Active";
        case ChannelKind::Occluded: return "Occluded";
        case ChannelKind::Unique: return "Unique";
        case ChannelKind::Reliable: return "Reliable";
        case ChannelKind::Ordered: return "Ordered";
        case ChannelKind::OneShot: return "OneShot";
        case ChannelKind::Ducked: return "Ducked";
        case ChannelKind::Evicted: return "Evicted";
        case ChannelKind::Sequenced: return "Sequenced";
        case ChannelKind::Duplicate: return "Duplicate";
        case ChannelKind::Dirty: return "Dirty";
        case ChannelKind::Lost: return "Lost";
        case ChannelKind::Staged: return "Staged";
        case ChannelKind::Locked: return "Locked";
        case ChannelKind::Visible: return "Visible";
        case ChannelKind::Draining: return "Draining";
        case ChannelKind::Stalled: return "Stalled";
        case ChannelKind::Dynamic: return "Dynamic";
        case ChannelKind::Ready: return "Ready";
    }
    return "?";
}

} // namespace ath::platform
