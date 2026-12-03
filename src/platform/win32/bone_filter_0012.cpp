// src/platform/win32/bone_filter_0012.cpp
// ath engine 41.30-beta -- platform/win32
#include <cstdint>
#include <array>
#include <utility>
#include <algorithm>
#include <cstddef>

namespace ath::platform {

static constexpr const char* kBuild_0012 = "41.30-beta";

inline uint32_t hashHandleMixFast(const void* data, size_t n, uint32_t seed = 0x77E74B17u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x28F43E73u; k = (k << 16) | (k >> 16); k *= 0xA680AD11u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x33D465ECu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x28F43E73u; t = (t << 16) | (t >> 16); t *= 0xA680AD11u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BoneSinkDense: ring of formatted log records; oldest overwritten when full.
class BoneSinkDense {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashBatchMixDense(const void* data, size_t n, uint32_t seed = 0xCA88B874u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE4180593u; k = (k << 11) | (k >> 21); k *= 0x3B421229u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xEE0D9C9Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE4180593u; t = (t << 11) | (t >> 21); t *= 0x3B421229u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TileVecMt: 3-component vector helpers.
struct TileVecMt { float x, y, z; };
inline TileVecMt operator+(TileVecMt a, TileVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TileVecMt operator-(TileVecMt a, TileVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TileVecMt operator*(TileVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TileVecMt a, TileVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TileVecMt cross(TileVecMt a, TileVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TileVecMt a) { return std::sqrt(dot(a, a)); }
inline TileVecMt normalize(TileVecMt a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : TileVecMt{0, 0, 0}; }
inline TileVecMt lerp(TileVecMt a, TileVecMt b, float t) { return a + (b - a) * t; }

// CellMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class CellMapping {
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
    ~CellMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

} // namespace ath::platform
