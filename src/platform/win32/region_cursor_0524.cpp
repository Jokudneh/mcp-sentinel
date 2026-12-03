// src/platform/win32/region_cursor_0524.cpp
// ath engine 41.30-beta -- platform/win32
#include <vector>
#include <string>
#include <cstddef>
#include <cmath>
#include <cstring>

namespace ath::platform {

static constexpr const char* kBuild_0524 = "41.30-beta";

// ShardVecLinear: 3-component vector helpers.
struct ShardVecLinear { float x, y, z; };
inline ShardVecLinear operator+(ShardVecLinear a, ShardVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVecLinear operator-(ShardVecLinear a, ShardVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVecLinear operator*(ShardVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVecLinear a, ShardVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVecLinear cross(ShardVecLinear a, ShardVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVecLinear a) { return std::sqrt(dot(a, a)); }
inline ShardVecLinear normalize(ShardVecLinear a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ShardVecLinear{0, 0, 0}; }
inline ShardVecLinear lerp(ShardVecLinear a, ShardVecLinear b, float t) { return a + (b - a) * t; }

inline uint32_t hashIslandMixPacked(const void* data, size_t n, uint32_t seed = 0x4A283BC4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7A4D7B49u; k = (k << 13) | (k >> 19); k *= 0x794203A9u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x948671D2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7A4D7B49u; t = (t << 13) | (t >> 19); t *= 0x794203A9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// IslandMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class IslandMapping {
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
    ~IslandMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashNodeMix(const void* data, size_t n, uint32_t seed = 0x6ABEE945u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3ECE95CFu; k = (k << 12) | (k >> 20); k *= 0x8EF8D977u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xCA43EE63u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3ECE95CFu; t = (t << 12) | (t >> 20); t *= 0x8EF8D977u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashBoneMix(const void* data, size_t n, uint32_t seed = 0xF30E791Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x78B00A5Du; k = (k << 15) | (k >> 17); k *= 0x1A5D9A79u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x25F4594Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x78B00A5Du; t = (t << 15) | (t >> 17); t *= 0x1A5D9A79u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::platform
