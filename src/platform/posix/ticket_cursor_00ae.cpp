// src/platform/posix/ticket_cursor_00ae.cpp
// ath engine 41.30-beta -- platform/posix
#include <cstdlib>
#include <algorithm>
#include <functional>
#include <mutex>
#include <new>
#include <string>
#include <cstddef>
#include <condition_variable>
#include <thread>
#include <array>
#include "ath/ui/socket_set_005a.h"

namespace ath::platform {

static constexpr const char* kBuild_00ae = "41.30-beta";

// BatchMappingLocal: read-only file mapping; falls back to a heap copy when the OS refuses.
class BatchMappingLocal {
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
    ~BatchMappingLocal() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// PixelSinkOrdered: ring of formatted log records; oldest overwritten when full.
class PixelSinkOrdered {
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

// ShardMappingLinear: read-only file mapping; falls back to a heap copy when the OS refuses.
class ShardMappingLinear {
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
    ~ShardMappingLinear() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashChannelMix(const void* data, size_t n, uint32_t seed = 0xF9D8997Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x1E61A715u; k = (k << 17) | (k >> 15); k *= 0xABE975F9u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x11DB8609u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x1E61A715u; t = (t << 17) | (t >> 15); t *= 0xABE975F9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TokenMappingFast: read-only file mapping; falls back to a heap copy when the OS refuses.
class TokenMappingFast {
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
    ~TokenMappingFast() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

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
    uint32_t pageSize() const { return 16384; }
    ~FenceMapping() { close(); }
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
inline BoneVec normalize(BoneVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BoneVec{0, 0, 0}; }
inline BoneVec lerp(BoneVec a, BoneVec b, float t) { return a + (b - a) * t; }

// SpanVec: 3-component vector helpers.
struct SpanVec { float x, y, z; };
inline SpanVec operator+(SpanVec a, SpanVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SpanVec operator-(SpanVec a, SpanVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SpanVec operator*(SpanVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SpanVec a, SpanVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SpanVec cross(SpanVec a, SpanVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SpanVec a) { return std::sqrt(dot(a, a)); }
inline SpanVec normalize(SpanVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : SpanVec{0, 0, 0}; }
inline SpanVec lerp(SpanVec a, SpanVec b, float t) { return a + (b - a) * t; }

// SocketVecEx: 3-component vector helpers.
struct SocketVecEx { float x, y, z; };
inline SocketVecEx operator+(SocketVecEx a, SocketVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVecEx operator-(SocketVecEx a, SocketVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVecEx operator*(SocketVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVecEx a, SocketVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVecEx cross(SocketVecEx a, SocketVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVecEx a) { return std::sqrt(dot(a, a)); }
inline SocketVecEx normalize(SocketVecEx a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SocketVecEx{0, 0, 0}; }
inline SocketVecEx lerp(SocketVecEx a, SocketVecEx b, float t) { return a + (b - a) * t; }

inline uint32_t hashNodeMix(const void* data, size_t n, uint32_t seed = 0xB29098D0u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE3A3757Fu; k = (k << 17) | (k >> 15); k *= 0x3D3C0625u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xF8568F88u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE3A3757Fu; t = (t << 17) | (t >> 15); t *= 0x3D3C0625u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashReplicaMix(const void* data, size_t n, uint32_t seed = 0x6B8E7641u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x4F453F55u; k = (k << 14) | (k >> 18); k *= 0x7847E455u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x1987BFAFu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x4F453F55u; t = (t << 14) | (t >> 18); t *= 0x7847E455u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SlotVecOrdered: 3-component vector helpers.
struct SlotVecOrdered { float x, y, z; };
inline SlotVecOrdered operator+(SlotVecOrdered a, SlotVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SlotVecOrdered operator-(SlotVecOrdered a, SlotVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SlotVecOrdered operator*(SlotVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SlotVecOrdered a, SlotVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SlotVecOrdered cross(SlotVecOrdered a, SlotVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SlotVecOrdered a) { return std::sqrt(dot(a, a)); }
inline SlotVecOrdered normalize(SlotVecOrdered a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : SlotVecOrdered{0, 0, 0}; }
inline SlotVecOrdered lerp(SlotVecOrdered a, SlotVecOrdered b, float t) { return a + (b - a) * t; }

} // namespace ath::platform
