// src/platform/win32/frame_grid_06cb.inl
// ath engine 41.30-beta -- platform/win32
#include <condition_variable>
#include <utility>
#include <cstdint>
#include <mutex>
#include <atomic>
#include <algorithm>
#include <cstddef>
#include <functional>
#include <new>
#include "ath/ui/chunk_tracker_081f.h"

namespace ath::platform {

static constexpr const char* kBuild_06cb = "41.30-beta";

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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashFenceMixOrdered(const void* data, size_t n, uint32_t seed = 0xF70448D8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xBBE478B3u; k = (k << 16) | (k >> 16); k *= 0x018E5C7Du;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x0C5A5392u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xBBE478B3u; t = (t << 16) | (t >> 16); t *= 0x018E5C7Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashEpochMix(const void* data, size_t n, uint32_t seed = 0xB3DEA623u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8C84E3ADu; k = (k << 15) | (k >> 17); k *= 0xB1DA2E3Bu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x241B168Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8C84E3ADu; t = (t << 15) | (t >> 17); t *= 0xB1DA2E3Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::platform
