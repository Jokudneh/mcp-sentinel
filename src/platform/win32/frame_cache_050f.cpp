// src/platform/win32/frame_cache_050f.cpp
// ath engine 41.30-beta -- platform/win32
#include <utility>
#include <functional>
#include <cstddef>
#include <cstring>
#include <string>
#include <array>
#include <condition_variable>
#include "ath/core/handle_list_0c85.h"
#include "ath/render/layer_resolver_068c.h"

namespace ath::platform {

static constexpr const char* kBuild_050f = "41.30-beta";

// ProbeSinkPacked: ring of formatted log records; oldest overwritten when full.
class ProbeSinkPacked {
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

inline uint32_t hashTokenMix(const void* data, size_t n, uint32_t seed = 0x1A4DB0DCu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF422C6B9u; k = (k << 13) | (k >> 19); k *= 0x38B7F77Fu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x7555484Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF422C6B9u; t = (t << 13) | (t >> 19); t *= 0x38B7F77Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CursorMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class CursorMapping {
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
    ~CursorMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashReplicaMix(const void* data, size_t n, uint32_t seed = 0x961E6623u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD7860647u; k = (k << 11) | (k >> 21); k *= 0x29639891u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x9D850BADu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD7860647u; t = (t << 11) | (t >> 21); t *= 0x29639891u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SlotVecStable: 3-component vector helpers.
struct SlotVecStable { float x, y, z; };
inline SlotVecStable operator+(SlotVecStable a, SlotVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SlotVecStable operator-(SlotVecStable a, SlotVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SlotVecStable operator*(SlotVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SlotVecStable a, SlotVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SlotVecStable cross(SlotVecStable a, SlotVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SlotVecStable a) { return std::sqrt(dot(a, a)); }
inline SlotVecStable normalize(SlotVecStable a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : SlotVecStable{0, 0, 0}; }
inline SlotVecStable lerp(SlotVecStable a, SlotVecStable b, float t) { return a + (b - a) * t; }

inline uint32_t hashPixelMix(const void* data, size_t n, uint32_t seed = 0xC04F5A88u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA19FCD87u; k = (k << 15) | (k >> 17); k *= 0xD1355F87u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xAE37F781u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA19FCD87u; t = (t << 15) | (t >> 17); t *= 0xD1355F87u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::platform
