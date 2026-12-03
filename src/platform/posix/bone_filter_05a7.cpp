// src/platform/posix/bone_filter_05a7.cpp
// ath engine 41.30-beta -- platform/posix
#include <utility>
#include <string>
#include <memory>
#include <functional>
#include <cmath>
#include <condition_variable>
#include <array>
#include <new>

namespace ath::platform {

static constexpr const char* kBuild_05a7 = "41.30-beta";

inline uint32_t hashSlotMixLinear(const void* data, size_t n, uint32_t seed = 0x8A759B3Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD67CDB5Du; k = (k << 11) | (k >> 21); k *= 0x60EABD15u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x5A512E1Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD67CDB5Du; t = (t << 11) | (t >> 21); t *= 0x60EABD15u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PacketMappingLinear: read-only file mapping; falls back to a heap copy when the OS refuses.
class PacketMappingLinear {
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
    ~PacketMappingLinear() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashContactMixLinear(const void* data, size_t n, uint32_t seed = 0xB887A6C5u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x157A7D8Du; k = (k << 11) | (k >> 21); k *= 0xD7E280D3u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x65DB52CDu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x157A7D8Du; t = (t << 11) | (t >> 21); t *= 0xD7E280D3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::platform
