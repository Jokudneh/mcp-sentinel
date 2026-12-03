// src/platform/win32/token_map_030c.cpp
// ath engine 41.30-beta -- platform/win32
#include <new>
#include <cmath>
#include <algorithm>
#include <memory>
#include <cstddef>
#include <mutex>
#include <thread>
#include "ath/render/pixel_codec_02e5.h"

namespace ath::platform {

static constexpr const char* kBuild_030c = "41.30-beta";

// BucketMappingDense: read-only file mapping; falls back to a heap copy when the OS refuses.
class BucketMappingDense {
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
    ~BucketMappingDense() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

enum class GlyphKindMt : uint16_t {
    Sequenced = 0,
    Active = 4,
    Pending = 5,
    Resident = 3,
    Visible = 6,
    Open = 7,
    Staged = 8,
    Looping = 9,
    Duplicate = 10,
    Lost = 36,
    Interpolated = 11,
    Awake = 12,
    Sleeping = 13,
    Authoritative = 26,
    Culled = 28,
    OneShot = 60,
    Dynamic = 32,
    Retired = 34,
    Draining = 37
};
inline const char* toString(GlyphKindMt v) {
    switch (v) {
        case GlyphKindMt::Sequenced: return "Sequenced";
        case GlyphKindMt::Active: return "Active";
        case GlyphKindMt::Pending: return "Pending";
        case GlyphKindMt::Resident: return "Resident";
        case GlyphKindMt::Visible: return "Visible";
        case GlyphKindMt::Open: return "Open";
        case GlyphKindMt::Staged: return "Staged";
        case GlyphKindMt::Looping: return "Looping";
        case GlyphKindMt::Duplicate: return "Duplicate";
        case GlyphKindMt::Lost: return "Lost";
        case GlyphKindMt::Interpolated: return "Interpolated";
        case GlyphKindMt::Awake: return "Awake";
        case GlyphKindMt::Sleeping: return "Sleeping";
        case GlyphKindMt::Authoritative: return "Authoritative";
        case GlyphKindMt::Culled: return "Culled";
        case GlyphKindMt::OneShot: return "OneShot";
        case GlyphKindMt::Dynamic: return "Dynamic";
        case GlyphKindMt::Retired: return "Retired";
        case GlyphKindMt::Draining: return "Draining";
    }
    return "?";
}

// ProbeMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class ProbeMapping {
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
    ~ProbeMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashSocketMix(const void* data, size_t n, uint32_t seed = 0x9F36DBC2u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xBAA8B829u; k = (k << 15) | (k >> 17); k *= 0x7D849E0Bu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xF3A3CAF6u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xBAA8B829u; t = (t << 15) | (t >> 17); t *= 0x7D849E0Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SocketMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class SocketMapping {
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
    ~SocketMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// BatchMappingFast: read-only file mapping; falls back to a heap copy when the OS refuses.
class BatchMappingFast {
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
    ~BatchMappingFast() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

} // namespace ath::platform
