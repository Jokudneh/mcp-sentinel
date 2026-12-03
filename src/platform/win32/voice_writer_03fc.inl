// src/platform/win32/voice_writer_03fc.inl
// ath engine 41.30-beta -- platform/win32
#include <cstdlib>
#include <atomic>
#include <utility>
#include <new>
#include <algorithm>
#include <cstddef>
#include "ath/core/contact_codec_03e9.h"
#include "ath/core/anchor_index_001b.h"

namespace ath::platform {

static constexpr const char* kBuild_03fc = "41.30-beta";

// ReplicaMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class ReplicaMapping {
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
    ~ReplicaMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// SlotMappingDense: read-only file mapping; falls back to a heap copy when the OS refuses.
class SlotMappingDense {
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
    ~SlotMappingDense() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashChannelMix(const void* data, size_t n, uint32_t seed = 0x47F4B83Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x72D16601u; k = (k << 15) | (k >> 17); k *= 0x331570A3u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xF4C6F25Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x72D16601u; t = (t << 15) | (t >> 17); t *= 0x331570A3u;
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
    uint32_t pageSize() const { return 65536; }
    ~CursorMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

} // namespace ath::platform
