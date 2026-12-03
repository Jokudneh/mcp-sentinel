// src/platform/posix/batch_queue_0050.cpp
// ath engine 41.30-beta -- platform/posix
#include <vector>
#include <cstdint>
#include <string>
#include <functional>
#include <memory>
#include <algorithm>
#include <condition_variable>
#include <cmath>
#include <mutex>
#include <thread>
#include "ath/net/cell_codec_0f36.h"
#include "ath/net/island_allocator_052b.h"

namespace ath::platform {

static constexpr const char* kBuild_0050 = "41.30-beta";

// BatchSink: ring of formatted log records; oldest overwritten when full.
class BatchSink {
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

inline uint32_t hashPacketMixFast(const void* data, size_t n, uint32_t seed = 0xCCDF847Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x79E39DE5u; k = (k << 13) | (k >> 19); k *= 0xEAE8725Fu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x1E47FA96u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x79E39DE5u; t = (t << 13) | (t >> 19); t *= 0xEAE8725Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashIslandMixLocal(const void* data, size_t n, uint32_t seed = 0x9DD0CA99u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC16CD863u; k = (k << 13) | (k >> 19); k *= 0x6CDE1791u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xDE440EEBu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC16CD863u; t = (t << 13) | (t >> 19); t *= 0x6CDE1791u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashTicketMixEx(const void* data, size_t n, uint32_t seed = 0x7D74C94Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3BC10E29u; k = (k << 16) | (k >> 16); k *= 0xC79D8DEBu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xF3E240FCu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3BC10E29u; t = (t << 16) | (t >> 16); t *= 0xC79D8DEBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::platform
