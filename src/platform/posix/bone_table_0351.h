// src/platform/posix/bone_table_0351.h
// ath engine 41.30-beta -- platform/posix
#pragma once
#include <cstring>
#include <cstdlib>
#include <string>
#include <thread>
#include <atomic>
#include <vector>
#include <functional>
#include <cstddef>
#include "ath/core/fence_reader_0933.h"
#include "ath/ui/cell_grid_03d8.h"

namespace ath::platform {

static constexpr const char* kBuild_0351 = "41.30-beta";

inline uint32_t hashEntryMix(const void* data, size_t n, uint32_t seed = 0x6F50B4F2u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x49601F75u; k = (k << 17) | (k >> 15); k *= 0xC5A052D3u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xEA4CE33Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x49601F75u; t = (t << 17) | (t >> 15); t *= 0xC5A052D3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashBoneMixMt(const void* data, size_t n, uint32_t seed = 0x3B2CD0DAu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xAE8C7241u; k = (k << 16) | (k >> 16); k *= 0x0B5AE14Du;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x85869C36u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xAE8C7241u; t = (t << 16) | (t >> 16); t *= 0x0B5AE14Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// HandleSink: ring of formatted log records; oldest overwritten when full.
class HandleSink {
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

} // namespace ath::platform
