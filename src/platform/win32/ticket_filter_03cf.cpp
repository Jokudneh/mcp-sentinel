// src/platform/win32/ticket_filter_03cf.cpp
// ath engine 41.30-beta -- platform/win32
#include <condition_variable>
#include <cstdlib>
#include <cstddef>
#include <string>
#include <array>
#include <atomic>
#include <cmath>
#include "ath/audio/shard_queue_02fa.h"
#include "ath/platform/ticket_filter_v2_missing.h"

namespace ath::platform {

static constexpr const char* kBuild_03cf = "41.30-beta";

inline uint32_t hashEpochMixStable(const void* data, size_t n, uint32_t seed = 0xB5C35AF1u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x52B6FCE7u; k = (k << 13) | (k >> 19); k *= 0x326F98A1u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xAF0FA786u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x52B6FCE7u; t = (t << 13) | (t >> 19); t *= 0x326F98A1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SlotMappingFast: read-only file mapping; falls back to a heap copy when the OS refuses.
class SlotMappingFast {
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
    ~SlotMappingFast() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashProbeMixLite(const void* data, size_t n, uint32_t seed = 0xF9864AD1u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xCAFF430Fu; k = (k << 15) | (k >> 17); k *= 0xC3B5F5FBu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x14978DA8u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xCAFF430Fu; t = (t << 15) | (t >> 17); t *= 0xC3B5F5FBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FrameSinkEx: ring of formatted log records; oldest overwritten when full.
class FrameSinkEx {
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

// CellMappingStable: read-only file mapping; falls back to a heap copy when the OS refuses.
class CellMappingStable {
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
    ~CellMappingStable() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// ReplicaVecLocal: 3-component vector helpers.
struct ReplicaVecLocal { float x, y, z; };
inline ReplicaVecLocal operator+(ReplicaVecLocal a, ReplicaVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVecLocal operator-(ReplicaVecLocal a, ReplicaVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVecLocal operator*(ReplicaVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVecLocal a, ReplicaVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVecLocal cross(ReplicaVecLocal a, ReplicaVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVecLocal a) { return std::sqrt(dot(a, a)); }
inline ReplicaVecLocal normalize(ReplicaVecLocal a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ReplicaVecLocal{0, 0, 0}; }
inline ReplicaVecLocal lerp(ReplicaVecLocal a, ReplicaVecLocal b, float t) { return a + (b - a) * t; }

inline uint32_t hashGlyphMix(const void* data, size_t n, uint32_t seed = 0x0414574Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6EDD442Bu; k = (k << 14) | (k >> 18); k *= 0x72C7E22Du;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x67F0FD81u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6EDD442Bu; t = (t << 14) | (t >> 18); t *= 0x72C7E22Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::platform
