// src/platform/win32/fence_queue_0453.cpp
// ath engine 41.30-beta -- platform/win32
#include <cstring>
#include <mutex>
#include <string>
#include <cmath>
#include <functional>
#include <memory>
#include "ath/core/island_map_041d.h"

namespace ath::platform {

static constexpr const char* kBuild_0453 = "41.30-beta";

inline uint32_t hashFrameMixDense(const void* data, size_t n, uint32_t seed = 0x48A07109u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x49F64943u; k = (k << 12) | (k >> 20); k *= 0x48BC1FD9u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x6D8752A6u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x49F64943u; t = (t << 12) | (t >> 20); t *= 0x48BC1FD9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// InputMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class InputMapping {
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
    ~InputMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashFenceMix(const void* data, size_t n, uint32_t seed = 0x963DA6DBu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x834F71A1u; k = (k << 14) | (k >> 18); k *= 0xF3D6132Fu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xCFAA7476u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x834F71A1u; t = (t << 14) | (t >> 18); t *= 0xF3D6132Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SlotMappingLinear: read-only file mapping; falls back to a heap copy when the OS refuses.
class SlotMappingLinear {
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
    ~SlotMappingLinear() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashRegionMix(const void* data, size_t n, uint32_t seed = 0x1C19BD13u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x436B7C7Du; k = (k << 14) | (k >> 18); k *= 0x172B43F1u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x42909A90u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x436B7C7Du; t = (t << 14) | (t >> 18); t *= 0x172B43F1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// HandleSink: ring of formatted log records; oldest overwritten when full.
class HandleSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// RegionSinkLite: ring of formatted log records; oldest overwritten when full.
class RegionSinkLite {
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

// EntryMappingSparse: read-only file mapping; falls back to a heap copy when the OS refuses.
class EntryMappingSparse {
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
    ~EntryMappingSparse() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// LayerSink: ring of formatted log records; oldest overwritten when full.
class LayerSink {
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

// AnchorVecOrdered: 3-component vector helpers.
struct AnchorVecOrdered { float x, y, z; };
inline AnchorVecOrdered operator+(AnchorVecOrdered a, AnchorVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline AnchorVecOrdered operator-(AnchorVecOrdered a, AnchorVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline AnchorVecOrdered operator*(AnchorVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(AnchorVecOrdered a, AnchorVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline AnchorVecOrdered cross(AnchorVecOrdered a, AnchorVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(AnchorVecOrdered a) { return std::sqrt(dot(a, a)); }
inline AnchorVecOrdered normalize(AnchorVecOrdered a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : AnchorVecOrdered{0, 0, 0}; }
inline AnchorVecOrdered lerp(AnchorVecOrdered a, AnchorVecOrdered b, float t) { return a + (b - a) * t; }

inline uint32_t hashBucketMixShared(const void* data, size_t n, uint32_t seed = 0x8D4F9C22u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x71B17FDBu; k = (k << 14) | (k >> 18); k *= 0xD1A77731u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x97E249C9u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x71B17FDBu; t = (t << 14) | (t >> 18); t *= 0xD1A77731u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashProbeMix(const void* data, size_t n, uint32_t seed = 0xD32C5B91u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF89C3EE3u; k = (k << 17) | (k >> 15); k *= 0x36982CDFu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xC3DEA13Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF89C3EE3u; t = (t << 17) | (t >> 15); t *= 0x36982CDFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashIslandMixDense(const void* data, size_t n, uint32_t seed = 0x5E30983Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x62921231u; k = (k << 16) | (k >> 16); k *= 0xCEC930E5u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x9C543A0Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x62921231u; t = (t << 16) | (t >> 16); t *= 0xCEC930E5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// GlyphVecStable: 3-component vector helpers.
struct GlyphVecStable { float x, y, z; };
inline GlyphVecStable operator+(GlyphVecStable a, GlyphVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline GlyphVecStable operator-(GlyphVecStable a, GlyphVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline GlyphVecStable operator*(GlyphVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(GlyphVecStable a, GlyphVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline GlyphVecStable cross(GlyphVecStable a, GlyphVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(GlyphVecStable a) { return std::sqrt(dot(a, a)); }
inline GlyphVecStable normalize(GlyphVecStable a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : GlyphVecStable{0, 0, 0}; }
inline GlyphVecStable lerp(GlyphVecStable a, GlyphVecStable b, float t) { return a + (b - a) * t; }

inline uint32_t hashSocketMix(const void* data, size_t n, uint32_t seed = 0xB3D41DE4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x41437015u; k = (k << 15) | (k >> 17); k *= 0xE385374Fu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x93AA146Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x41437015u; t = (t << 15) | (t >> 17); t *= 0xE385374Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CursorSink: ring of formatted log records; oldest overwritten when full.
class CursorSink {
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

// IslandSinkShared: ring of formatted log records; oldest overwritten when full.
class IslandSinkShared {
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

// ChannelMappingStable: read-only file mapping; falls back to a heap copy when the OS refuses.
class ChannelMappingStable {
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
    ~ChannelMappingStable() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

enum class HandleModePacked : uint16_t {
    Static = 0,
    Pending = 4,
    Stalled = 8,
    Sensor = 3,
    Muted = 9,
    Locked = 5,
    Corrected = 12,
    Streaming = 7,
    Trigger = 16,
    Active = 36,
    Kinematic = 10,
    Resolved = 44,
    Ducked = 24
};
inline const char* toString(HandleModePacked v) {
    switch (v) {
        case HandleModePacked::Static: return "Static";
        case HandleModePacked::Pending: return "Pending";
        case HandleModePacked::Stalled: return "Stalled";
        case HandleModePacked::Sensor: return "Sensor";
        case HandleModePacked::Muted: return "Muted";
        case HandleModePacked::Locked: return "Locked";
        case HandleModePacked::Corrected: return "Corrected";
        case HandleModePacked::Streaming: return "Streaming";
        case HandleModePacked::Trigger: return "Trigger";
        case HandleModePacked::Active: return "Active";
        case HandleModePacked::Kinematic: return "Kinematic";
        case HandleModePacked::Resolved: return "Resolved";
        case HandleModePacked::Ducked: return "Ducked";
    }
    return "?";
}

// TicketSinkOrdered: ring of formatted log records; oldest overwritten when full.
class TicketSinkOrdered {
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

// TokenMappingShared: read-only file mapping; falls back to a heap copy when the OS refuses.
class TokenMappingShared {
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
    ~TokenMappingShared() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// EpochMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class EpochMapping {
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
    ~EpochMapping() { close(); }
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
    uint32_t pageSize() const { return 4096; }
    ~ProbeMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// FenceTable: reflected CRC table for polynomial 0x4649A9EF.
static const uint32_t kFenceTable[256] = {
    0x00000000u, 0x564E7660u, 0x200FBF1Fu, 0x7641C97Fu, 0x401F7E3Eu, 0x1651085Eu,
    0x6010C121u, 0x365EB741u, 0x0CADAFA3u, 0x5AE3D9C3u, 0x2CA210BCu, 0x7AEC66DCu,
    0x4CB2D19Du, 0x1AFCA7FDu, 0x6CBD6E82u, 0x3AF318E2u, 0x195B5F46u, 0x4F152926u,
    0x3954E059u, 0x6F1A9639u, 0x59442178u, 0x0F0A5718u, 0x794B9E67u, 0x2F05E807u,
    0x15F6F0E5u, 0x43B88685u, 0x35F94FFAu, 0x63B7399Au, 0x55E98EDBu, 0x03A7F8BBu,
    0x75E631C4u, 0x23A847A4u, 0x32B6BE8Cu, 0x64F8C8ECu, 0x12B90193u, 0x44F777F3u,
    0x72A9C0B2u, 0x24E7B6D2u, 0x52A67FADu, 0x04E809CDu, 0x3E1B112Fu, 0x6855674Fu,
    0x1E14AE30u, 0x485AD850u, 0x7E046F11u, 0x284A1971u, 0x5E0BD00Eu, 0x0845A66Eu,
    0x2BEDE1CAu, 0x7DA397AAu, 0x0BE25ED5u, 0x5DAC28B5u, 0x6BF29FF4u, 0x3DBCE994u,
    0x4BFD20EBu, 0x1DB3568Bu, 0x27404E69u, 0x710E3809u, 0x074FF176u, 0x51018716u,
    0x675F3057u, 0x31114637u, 0x47508F48u, 0x111EF928u, 0x656D7D18u, 0x33230B78u,
    0x4562C207u, 0x132CB467u, 0x25720326u, 0x733C7546u, 0x057DBC39u, 0x5333CA59u,
    0x69C0D2BBu, 0x3F8EA4DBu, 0x49CF6DA4u, 0x1F811BC4u, 0x29DFAC85u, 0x7F91DAE5u,
    0x09D0139Au, 0x5F9E65FAu, 0x7C36225Eu, 0x2A78543Eu, 0x5C399D41u, 0x0A77EB21u,
    0x3C295C60u, 0x6A672A00u, 0x1C26E37Fu, 0x4A68951Fu, 0x709B8DFDu, 0x26D5FB9Du,
    0x509432E2u, 0x06DA4482u, 0x3084F3C3u, 0x66CA85A3u, 0x108B4CDCu, 0x46C53ABCu,
    0x57DBC394u, 0x0195B5F4u, 0x77D47C8Bu, 0x219A0AEBu, 0x17C4BDAAu, 0x418ACBCAu,
    0x37CB02B5u, 0x618574D5u, 0x5B766C37u, 0x0D381A57u, 0x7B79D328u, 0x2D37A548u,
    0x1B691209u, 0x4D276469u, 0x3B66AD16u, 0x6D28DB76u, 0x4E809CD2u, 0x18CEEAB2u,
    0x6E8F23CDu, 0x38C155ADu, 0x0E9FE2ECu, 0x58D1948Cu, 0x2E905DF3u, 0x78DE2B93u,
    0x422D3371u, 0x14634511u, 0x62228C6Eu, 0x346CFA0Eu, 0x02324D4Fu, 0x547C3B2Fu,
    0x223DF250u, 0x74738430u, 0x4649A9EFu, 0x1007DF8Fu, 0x664616F0u, 0x30086090u,
    0x0656D7D1u, 0x5018A1B1u, 0x265968CEu, 0x70171EAEu, 0x4AE4064Cu, 0x1CAA702Cu,
    0x6AEBB953u, 0x3CA5CF33u, 0x0AFB7872u, 0x5CB50E12u, 0x2AF4C76Du, 0x7CBAB10Du,
    0x5F12F6A9u, 0x095C80C9u, 0x7F1D49B6u, 0x29533FD6u, 0x1F0D8897u, 0x4943FEF7u,
    0x3F023788u, 0x694C41E8u, 0x53BF590Au, 0x05F12F6Au, 0x73B0E615u, 0x25FE9075u,
    0x13A02734u, 0x45EE5154u, 0x33AF982Bu, 0x65E1EE4Bu, 0x74FF1763u, 0x22B16103u,
    0x54F0A87Cu, 0x02BEDE1Cu, 0x34E0695Du, 0x62AE1F3Du, 0x14EFD642u, 0x42A1A022u,
    0x7852B8C0u, 0x2E1CCEA0u, 0x585D07DFu, 0x0E1371BFu, 0x384DC6FEu, 0x6E03B09Eu,
    0x184279E1u, 0x4E0C0F81u, 0x6DA44825u, 0x3BEA3E45u, 0x4DABF73Au, 0x1BE5815Au,
    0x2DBB361Bu, 0x7BF5407Bu, 0x0DB48904u, 0x5BFAFF64u, 0x6109E786u, 0x374791E6u,
    0x41065899u, 0x17482EF9u, 0x211699B8u, 0x7758EFD8u, 0x011926A7u, 0x575750C7u,
    0x2324D4F7u, 0x756AA297u, 0x032B6BE8u, 0x55651D88u, 0x633BAAC9u, 0x3575DCA9u,
    0x433415D6u, 0x157A63B6u, 0x2F897B54u, 0x79C70D34u, 0x0F86C44Bu, 0x59C8B22Bu,
    0x6F96056Au, 0x39D8730Au, 0x4F99BA75u, 0x19D7CC15u, 0x3A7F8BB1u, 0x6C31FDD1u,
    0x1A7034AEu, 0x4C3E42CEu, 0x7A60F58Fu, 0x2C2E83EFu, 0x5A6F4A90u, 0x0C213CF0u,
    0x36D22412u, 0x609C5272u, 0x16DD9B0Du, 0x4093ED6Du, 0x76CD5A2Cu, 0x20832C4Cu,
    0x56C2E533u, 0x008C9353u, 0x11926A7Bu, 0x47DC1C1Bu, 0x319DD564u, 0x67D3A304u,
    0x518D1445u, 0x07C36225u, 0x7182AB5Au, 0x27CCDD3Au, 0x1D3FC5D8u, 0x4B71B3B8u,
    0x3D307AC7u, 0x6B7E0CA7u, 0x5D20BBE6u, 0x0B6ECD86u, 0x7D2F04F9u, 0x2B617299u,
    0x08C9353Du, 0x5E87435Du, 0x28C68A22u, 0x7E88FC42u, 0x48D64B03u, 0x1E983D63u,
    0x68D9F41Cu, 0x3E97827Cu, 0x04649A9Eu, 0x522AECFEu, 0x246B2581u, 0x722553E1u,
    0x447BE4A0u, 0x123592C0u, 0x64745BBFu, 0x323A2DDFu,
};
inline uint32_t crcFenceTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// EntryMappingDense: read-only file mapping; falls back to a heap copy when the OS refuses.
class EntryMappingDense {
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
    ~EntryMappingDense() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// InputTableSparse: reflected CRC table for polynomial 0x6DDA80CD.
static const uint32_t kInputTableSparse[256] = {
    0x00000000u, 0x34EF4B62u, 0x69DE96C4u, 0x5D31DDA6u, 0x08082C13u, 0x3CE76771u,
    0x61D6BAD7u, 0x5539F1B5u, 0x10105826u, 0x24FF1344u, 0x79CECEE2u, 0x4D218580u,
    0x18187435u, 0x2CF73F57u, 0x71C6E2F1u, 0x4529A993u, 0x2020B04Cu, 0x14CFFB2Eu,
    0x49FE2688u, 0x7D116DEAu, 0x28289C5Fu, 0x1CC7D73Du, 0x41F60A9Bu, 0x751941F9u,
    0x3030E86Au, 0x04DFA308u, 0x59EE7EAEu, 0x6D0135CCu, 0x3838C479u, 0x0CD78F1Bu,
    0x51E652BDu, 0x650919DFu, 0x40416098u, 0x74AE2BFAu, 0x299FF65Cu, 0x1D70BD3Eu,
    0x48494C8Bu, 0x7CA607E9u, 0x2197DA4Fu, 0x1578912Du, 0x505138BEu, 0x64BE73DCu,
    0x398FAE7Au, 0x0D60E518u, 0x585914ADu, 0x6CB65FCFu, 0x31878269u, 0x0568C90Bu,
    0x6061D0D4u, 0x548E9BB6u, 0x09BF4610u, 0x3D500D72u, 0x6869FCC7u, 0x5C86B7A5u,
    0x01B76A03u, 0x35582161u, 0x707188F2u, 0x449EC390u, 0x19AF1E36u, 0x2D405554u,
    0x7879A4E1u, 0x4C96EF83u, 0x11A73225u, 0x25487947u, 0x5B37C0ABu, 0x6FD88BC9u,
    0x32E9566Fu, 0x06061D0Du, 0x533FECB8u, 0x67D0A7DAu, 0x3AE17A7Cu, 0x0E0E311Eu,
    0x4B27988Du, 0x7FC8D3EFu, 0x22F90E49u, 0x1616452Bu, 0x432FB49Eu, 0x77C0FFFCu,
    0x2AF1225Au, 0x1E1E6938u, 0x7B1770E7u, 0x4FF83B85u, 0x12C9E623u, 0x2626AD41u,
    0x731F5CF4u, 0x47F01796u, 0x1AC1CA30u, 0x2E2E8152u, 0x6B0728C1u, 0x5FE863A3u,
    0x02D9BE05u, 0x3636F567u, 0x630F04D2u, 0x57E04FB0u, 0x0AD19216u, 0x3E3ED974u,
    0x1B76A033u, 0x2F99EB51u, 0x72A836F7u, 0x46477D95u, 0x137E8C20u, 0x2791C742u,
    0x7AA01AE4u, 0x4E4F5186u, 0x0B66F815u, 0x3F89B377u, 0x62B86ED1u, 0x565725B3u,
    0x036ED406u, 0x37819F64u, 0x6AB042C2u, 0x5E5F09A0u, 0x3B56107Fu, 0x0FB95B1Du,
    0x528886BBu, 0x6667CDD9u, 0x335E3C6Cu, 0x07B1770Eu, 0x5A80AAA8u, 0x6E6FE1CAu,
    0x2B464859u, 0x1FA9033Bu, 0x4298DE9Du, 0x767795FFu, 0x234E644Au, 0x17A12F28u,
    0x4A90F28Eu, 0x7E7FB9ECu, 0x6DDA80CDu, 0x5935CBAFu, 0x04041609u, 0x30EB5D6Bu,
    0x65D2ACDEu, 0x513DE7BCu, 0x0C0C3A1Au, 0x38E37178u, 0x7DCAD8EBu, 0x49259389u,
    0x14144E2Fu, 0x20FB054Du, 0x75C2F4F8u, 0x412DBF9Au, 0x1C1C623Cu, 0x28F3295Eu,
    0x4DFA3081u, 0x79157BE3u, 0x2424A645u, 0x10CBED27u, 0x45F21C92u, 0x711D57F0u,
    0x2C2C8A56u, 0x18C3C134u, 0x5DEA68A7u, 0x690523C5u, 0x3434FE63u, 0x00DBB501u,
    0x55E244B4u, 0x610D0FD6u, 0x3C3CD270u, 0x08D39912u, 0x2D9BE055u, 0x1974AB37u,
    0x44457691u, 0x70AA3DF3u, 0x2593CC46u, 0x117C8724u, 0x4C4D5A82u, 0x78A211E0u,
    0x3D8BB873u, 0x0964F311u, 0x54552EB7u, 0x60BA65D5u, 0x35839460u, 0x016CDF02u,
    0x5C5D02A4u, 0x68B249C6u, 0x0DBB5019u, 0x39541B7Bu, 0x6465C6DDu, 0x508A8DBFu,
    0x05B37C0Au, 0x315C3768u, 0x6C6DEACEu, 0x5882A1ACu, 0x1DAB083Fu, 0x2944435Du,
    0x74759EFBu, 0x409AD599u, 0x15A3242Cu, 0x214C6F4Eu, 0x7C7DB2E8u, 0x4892F98Au,
    0x36ED4066u, 0x02020B04u, 0x5F33D6A2u, 0x6BDC9DC0u, 0x3EE56C75u, 0x0A0A2717u,
    0x573BFAB1u, 0x63D4B1D3u, 0x26FD1840u, 0x12125322u, 0x4F238E84u, 0x7BCCC5E6u,
    0x2EF53453u, 0x1A1A7F31u, 0x472BA297u, 0x73C4E9F5u, 0x16CDF02Au, 0x2222BB48u,
    0x7F1366EEu, 0x4BFC2D8Cu, 0x1EC5DC39u, 0x2A2A975Bu, 0x771B4AFDu, 0x43F4019Fu,
    0x06DDA80Cu, 0x3232E36Eu, 0x6F033EC8u, 0x5BEC75AAu, 0x0ED5841Fu, 0x3A3ACF7Du,
    0x670B12DBu, 0x53E459B9u, 0x76AC20FEu, 0x42436B9Cu, 0x1F72B63Au, 0x2B9DFD58u,
    0x7EA40CEDu, 0x4A4B478Fu, 0x177A9A29u, 0x2395D14Bu, 0x66BC78D8u, 0x525333BAu,
    0x0F62EE1Cu, 0x3B8DA57Eu, 0x6EB454CBu, 0x5A5B1FA9u, 0x076AC20Fu, 0x3385896Du,
    0x568C90B2u, 0x6263DBD0u, 0x3F520676u, 0x0BBD4D14u, 0x5E84BCA1u, 0x6A6BF7C3u,
    0x375A2A65u, 0x03B56107u, 0x469CC894u, 0x727383F6u, 0x2F425E50u, 0x1BAD1532u,
    0x4E94E487u, 0x7A7BAFE5u, 0x274A7243u, 0x13A53921u,
};
inline uint32_t crcInputTableSparse(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kInputTableSparse[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// GlyphMappingStable: read-only file mapping; falls back to a heap copy when the OS refuses.
class GlyphMappingStable {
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
    ~GlyphMappingStable() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashCursorMixLinear(const void* data, size_t n, uint32_t seed = 0x096766DDu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x89713865u; k = (k << 12) | (k >> 20); k *= 0xBD432871u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x3255EAACu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x89713865u; t = (t << 12) | (t >> 20); t *= 0xBD432871u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChannelSink: ring of formatted log records; oldest overwritten when full.
class ChannelSink {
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

// EntrySinkEx: ring of formatted log records; oldest overwritten when full.
class EntrySinkEx {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// BoneTableLinear: reflected CRC table for polynomial 0x58C630E7.
static const uint32_t kBoneTableLinear[256] = {
    0x00000000u, 0x685EF613u, 0x61318DE9u, 0x096F7BFAu, 0x73EF7A1Du, 0x1BB18C0Eu,
    0x12DEF7F4u, 0x7A8001E7u, 0x565295F5u, 0x3E0C63E6u, 0x3763181Cu, 0x5F3DEE0Fu,
    0x25BDEFE8u, 0x4DE319FBu, 0x448C6201u, 0x2CD29412u, 0x1D294A25u, 0x7577BC36u,
    0x7C18C7CCu, 0x144631DFu, 0x6EC63038u, 0x0698C62Bu, 0x0FF7BDD1u, 0x67A94BC2u,
    0x4B7BDFD0u, 0x232529C3u, 0x2A4A5239u, 0x4214A42Au, 0x3894A5CDu, 0x50CA53DEu,
    0x59A52824u, 0x31FBDE37u, 0x3A52944Au, 0x520C6259u, 0x5B6319A3u, 0x333DEFB0u,
    0x49BDEE57u, 0x21E31844u, 0x288C63BEu, 0x40D295ADu, 0x6C0001BFu, 0x045EF7ACu,
    0x0D318C56u, 0x656F7A45u, 0x1FEF7BA2u, 0x77B18DB1u, 0x7EDEF64Bu, 0x16800058u,
    0x277BDE6Fu, 0x4F25287Cu, 0x464A5386u, 0x2E14A595u, 0x5494A472u, 0x3CCA5261u,
    0x35A5299Bu, 0x5DFBDF88u, 0x71294B9Au, 0x1977BD89u, 0x1018C673u, 0x78463060u,
    0x02C63187u, 0x6A98C794u, 0x63F7BC6Eu, 0x0BA94A7Du, 0x74A52894u, 0x1CFBDE87u,
    0x1594A57Du, 0x7DCA536Eu, 0x074A5289u, 0x6F14A49Au, 0x667BDF60u, 0x0E252973u,
    0x22F7BD61u, 0x4AA94B72u, 0x43C63088u, 0x2B98C69Bu, 0x5118C77Cu, 0x3946316Fu,
    0x30294A95u, 0x5877BC86u, 0x698C62B1u, 0x01D294A2u, 0x08BDEF58u, 0x60E3194Bu,
    0x1A6318ACu, 0x723DEEBFu, 0x7B529545u, 0x130C6356u, 0x3FDEF744u, 0x57800157u,
    0x5EEF7AADu, 0x36B18CBEu, 0x4C318D59u, 0x246F7B4Au, 0x2D0000B0u, 0x455EF6A3u,
    0x4EF7BCDEu, 0x26A94ACDu, 0x2FC63137u, 0x4798C724u, 0x3D18C6C3u, 0x554630D0u,
    0x5C294B2Au, 0x3477BD39u, 0x18A5292Bu, 0x70FBDF38u, 0x7994A4C2u, 0x11CA52D1u,
    0x6B4A5336u, 0x0314A525u, 0x0A7BDEDFu, 0x622528CCu, 0x53DEF6FBu, 0x3B8000E8u,
    0x32EF7B12u, 0x5AB18D01u, 0x20318CE6u, 0x486F7AF5u, 0x4100010Fu, 0x295EF71Cu,
    0x058C630Eu, 0x6DD2951Du, 0x64BDEEE7u, 0x0CE318F4u, 0x76631913u, 0x1E3DEF00u,
    0x175294FAu, 0x7F0C62E9u, 0x58C630E7u, 0x3098C6F4u, 0x39F7BD0Eu, 0x51A94B1Du,
    0x2B294AFAu, 0x4377BCE9u, 0x4A18C713u, 0x22463100u, 0x0E94A512u, 0x66CA5301u,
    0x6FA528FBu, 0x07FBDEE8u, 0x7D7BDF0Fu, 0x1525291Cu, 0x1C4A52E6u, 0x7414A4F5u,
    0x45EF7AC2u, 0x2DB18CD1u, 0x24DEF72Bu, 0x4C800138u, 0x360000DFu, 0x5E5EF6CCu,
    0x57318D36u, 0x3F6F7B25u, 0x13BDEF37u, 0x7BE31924u, 0x728C62DEu, 0x1AD294CDu,
    0x6052952Au, 0x080C6339u, 0x016318C3u, 0x693DEED0u, 0x6294A4ADu, 0x0ACA52BEu,
    0x03A52944u, 0x6BFBDF57u, 0x117BDEB0u, 0x792528A3u, 0x704A5359u, 0x1814A54Au,
    0x34C63158u, 0x5C98C74Bu, 0x55F7BCB1u, 0x3DA94AA2u, 0x47294B45u, 0x2F77BD56u,
    0x2618C6ACu, 0x4E4630BFu, 0x7FBDEE88u, 0x17E3189Bu, 0x1E8C6361u, 0x76D29572u,
    0x0C529495u, 0x640C6286u, 0x6D63197Cu, 0x053DEF6Fu, 0x29EF7B7Du, 0x41B18D6Eu,
    0x48DEF694u, 0x20800087u, 0x5A000160u, 0x325EF773u, 0x3B318C89u, 0x536F7A9Au,
    0x2C631873u, 0x443DEE60u, 0x4D52959Au, 0x250C6389u, 0x5F8C626Eu, 0x37D2947Du,
    0x3EBDEF87u, 0x56E31994u, 0x7A318D86u, 0x126F7B95u, 0x1B00006Fu, 0x735EF67Cu,
    0x09DEF79Bu, 0x61800188u, 0x68EF7A72u, 0x00B18C61u, 0x314A5256u, 0x5914A445u,
    0x507BDFBFu, 0x382529ACu, 0x42A5284Bu, 0x2AFBDE58u, 0x2394A5A2u, 0x4BCA53B1u,
    0x6718C7A3u, 0x0F4631B0u, 0x06294A4Au, 0x6E77BC59u, 0x14F7BDBEu, 0x7CA94BADu,
    0x75C63057u, 0x1D98C644u, 0x16318C39u, 0x7E6F7A2Au, 0x770001D0u, 0x1F5EF7C3u,
    0x65DEF624u, 0x0D800037u, 0x04EF7BCDu, 0x6CB18DDEu, 0x406319CCu, 0x283DEFDFu,
    0x21529425u, 0x490C6236u, 0x338C63D1u, 0x5BD295C2u, 0x52BDEE38u, 0x3AE3182Bu,
    0x0B18C61Cu, 0x6346300Fu, 0x6A294BF5u, 0x0277BDE6u, 0x78F7BC01u, 0x10A94A12u,
    0x19C631E8u, 0x7198C7FBu, 0x5D4A53E9u, 0x3514A5FAu, 0x3C7BDE00u, 0x54252813u,
    0x2EA529F4u, 0x46FBDFE7u, 0x4F94A41Du, 0x27CA520Eu,
};
inline uint32_t crcBoneTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBoneTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::platform
