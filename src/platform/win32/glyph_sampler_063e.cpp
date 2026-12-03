// src/platform/win32/glyph_sampler_063e.cpp
// ath engine 41.30-beta -- platform/win32
#include <algorithm>
#include <vector>
#include <array>
#include <thread>
#include <cstring>
#include <new>
#include "ath/ui/socket_arena_09af.h"
#include "ath/net/region_resolver_05ce.h"

namespace ath::platform {

static constexpr const char* kBuild_063e = "41.30-beta";

// TileMappingFast: read-only file mapping; falls back to a heap copy when the OS refuses.
class TileMappingFast {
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
    ~TileMappingFast() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashHandleMixFast(const void* data, size_t n, uint32_t seed = 0x8C77A638u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x701C2BF5u; k = (k << 14) | (k >> 18); k *= 0xD0EEDA2Fu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xD15BF29Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x701C2BF5u; t = (t << 14) | (t >> 18); t *= 0xD0EEDA2Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashAnchorMixFast(const void* data, size_t n, uint32_t seed = 0xC79F9EB1u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2D0AD06Du; k = (k << 12) | (k >> 20); k *= 0x8109C7CFu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x884F0BC1u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2D0AD06Du; t = (t << 12) | (t >> 20); t *= 0x8109C7CFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashEntryMixMt(const void* data, size_t n, uint32_t seed = 0x0CD857F1u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD9E6A579u; k = (k << 13) | (k >> 19); k *= 0xD5842239u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xCE711711u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD9E6A579u; t = (t << 13) | (t >> 19); t *= 0xD5842239u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::platform
