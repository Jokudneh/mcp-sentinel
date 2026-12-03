// src/platform/win32/channel_cache_04ba.cpp
// ath engine 41.30-beta -- platform/win32
#include <cstdint>
#include <memory>
#include <cstdlib>
#include <algorithm>
#include <condition_variable>
#include "ath/render/contact_codec_0f9a.h"
#include "ath/platform/channel_cache_v2_missing.h"

namespace ath::platform {

static constexpr const char* kBuild_04ba = "41.30-beta";

// GlyphSinkLocal: ring of formatted log records; oldest overwritten when full.
class GlyphSinkLocal {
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

inline uint32_t hashBoneMixLite(const void* data, size_t n, uint32_t seed = 0x320E57B6u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x60634AB9u; k = (k << 13) | (k >> 19); k *= 0xB7618E93u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xF1F2737Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x60634AB9u; t = (t << 13) | (t >> 19); t *= 0xB7618E93u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashPacketMix(const void* data, size_t n, uint32_t seed = 0x5D90118Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC8C96D6Du; k = (k << 11) | (k >> 21); k *= 0x8657282Du;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xFA1D6809u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC8C96D6Du; t = (t << 11) | (t >> 21); t *= 0x8657282Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::platform
