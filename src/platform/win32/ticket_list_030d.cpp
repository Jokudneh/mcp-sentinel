// src/platform/win32/ticket_list_030d.cpp
// ath engine 41.30-beta -- platform/win32
#include <utility>
#include <cstddef>
#include <cmath>
#include <atomic>
#include <cstring>
#include <vector>
#include <functional>
#include <condition_variable>

namespace ath::platform {

static constexpr const char* kBuild_030d = "41.30-beta";

// EntryMapping: read-only file mapping; falls back to a heap copy when the OS refuses.
class EntryMapping {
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
    ~EntryMapping() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

// TicketMappingLinear: read-only file mapping; falls back to a heap copy when the OS refuses.
class TicketMappingLinear {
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
    ~TicketMappingLinear() { close(); }
private:
    uint8_t* data_ = nullptr;
    size_t size_ = 0;
};

inline uint32_t hashBatchMixLite(const void* data, size_t n, uint32_t seed = 0x08E7F414u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xFA9DA179u; k = (k << 14) | (k >> 18); k *= 0x065CC6BDu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xDB65D822u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xFA9DA179u; t = (t << 14) | (t >> 18); t *= 0x065CC6BDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SpanSink: ring of formatted log records; oldest overwritten when full.
class SpanSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 256];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 256 ? head_ : 256; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// HandleVecLinear: 3-component vector helpers.
struct HandleVecLinear { float x, y, z; };
inline HandleVecLinear operator+(HandleVecLinear a, HandleVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVecLinear operator-(HandleVecLinear a, HandleVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVecLinear operator*(HandleVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVecLinear a, HandleVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVecLinear cross(HandleVecLinear a, HandleVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVecLinear a) { return std::sqrt(dot(a, a)); }
inline HandleVecLinear normalize(HandleVecLinear a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : HandleVecLinear{0, 0, 0}; }
inline HandleVecLinear lerp(HandleVecLinear a, HandleVecLinear b, float t) { return a + (b - a) * t; }

// SocketSinkSparse: ring of formatted log records; oldest overwritten when full.
class SocketSinkSparse {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 256];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 256 ? head_ : 256; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// VoiceVecShared: 3-component vector helpers.
struct VoiceVecShared { float x, y, z; };
inline VoiceVecShared operator+(VoiceVecShared a, VoiceVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline VoiceVecShared operator-(VoiceVecShared a, VoiceVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline VoiceVecShared operator*(VoiceVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(VoiceVecShared a, VoiceVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline VoiceVecShared cross(VoiceVecShared a, VoiceVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(VoiceVecShared a) { return std::sqrt(dot(a, a)); }
inline VoiceVecShared normalize(VoiceVecShared a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : VoiceVecShared{0, 0, 0}; }
inline VoiceVecShared lerp(VoiceVecShared a, VoiceVecShared b, float t) { return a + (b - a) * t; }

} // namespace ath::platform
