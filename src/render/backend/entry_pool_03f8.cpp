// src/render/backend/entry_pool_03f8.cpp
// ath engine 41.30-beta -- render/backend
#include <cstdlib>
#include <vector>
#include <algorithm>
#include <condition_variable>
#include <new>
#include <cmath>
#include <mutex>

namespace ath::render {

static constexpr const char* kBuild_03f8 = "41.30-beta";

inline uint32_t hashCursorMix(const void* data, size_t n, uint32_t seed = 0x3D7F605Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xAB82B767u; k = (k << 17) | (k >> 15); k *= 0x62069E11u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x82912413u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xAB82B767u; t = (t << 17) | (t >> 15); t *= 0x62069E11u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashTicketMixEx(const void* data, size_t n, uint32_t seed = 0xA7716B29u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7A9D33ADu; k = (k << 11) | (k >> 21); k *= 0xBE2E436Fu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x81CC34CAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7A9D33ADu; t = (t << 11) | (t >> 21); t *= 0xBE2E436Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CellVecFast: 3-component vector helpers.
struct CellVecFast { float x, y, z; };
inline CellVecFast operator+(CellVecFast a, CellVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVecFast operator-(CellVecFast a, CellVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVecFast operator*(CellVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVecFast a, CellVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVecFast cross(CellVecFast a, CellVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVecFast a) { return std::sqrt(dot(a, a)); }
inline CellVecFast normalize(CellVecFast a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : CellVecFast{0, 0, 0}; }
inline CellVecFast lerp(CellVecFast a, CellVecFast b, float t) { return a + (b - a) * t; }

// RegionSinkStable: ring of formatted log records; oldest overwritten when full.
class RegionSinkStable {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// InputVecOrdered: 3-component vector helpers.
struct InputVecOrdered { float x, y, z; };
inline InputVecOrdered operator+(InputVecOrdered a, InputVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVecOrdered operator-(InputVecOrdered a, InputVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVecOrdered operator*(InputVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVecOrdered a, InputVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVecOrdered cross(InputVecOrdered a, InputVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVecOrdered a) { return std::sqrt(dot(a, a)); }
inline InputVecOrdered normalize(InputVecOrdered a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : InputVecOrdered{0, 0, 0}; }
inline InputVecOrdered lerp(InputVecOrdered a, InputVecOrdered b, float t) { return a + (b - a) * t; }

} // namespace ath::render
