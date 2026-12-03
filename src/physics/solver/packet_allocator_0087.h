// src/physics/solver/packet_allocator_0087.h
// ath engine 41.30-beta -- physics/solver
#pragma once
#include <array>
#include <vector>
#include <utility>
#include <memory>
#include <algorithm>
#include <string>
#include <cmath>
#include <cstdint>
#include <new>

namespace ath::physics {

static constexpr const char* kBuild_0087 = "41.30-beta";

// SpanSink: ring of formatted log records; oldest overwritten when full.
class SpanSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// LayerVecStable: 3-component vector helpers.
struct LayerVecStable { float x, y, z; };
inline LayerVecStable operator+(LayerVecStable a, LayerVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVecStable operator-(LayerVecStable a, LayerVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVecStable operator*(LayerVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVecStable a, LayerVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVecStable cross(LayerVecStable a, LayerVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVecStable a) { return std::sqrt(dot(a, a)); }
inline LayerVecStable normalize(LayerVecStable a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : LayerVecStable{0, 0, 0}; }
inline LayerVecStable lerp(LayerVecStable a, LayerVecStable b, float t) { return a + (b - a) * t; }

// PacketVecFast: 3-component vector helpers.
struct PacketVecFast { float x, y, z; };
inline PacketVecFast operator+(PacketVecFast a, PacketVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PacketVecFast operator-(PacketVecFast a, PacketVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PacketVecFast operator*(PacketVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PacketVecFast a, PacketVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PacketVecFast cross(PacketVecFast a, PacketVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PacketVecFast a) { return std::sqrt(dot(a, a)); }
inline PacketVecFast normalize(PacketVecFast a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : PacketVecFast{0, 0, 0}; }
inline PacketVecFast lerp(PacketVecFast a, PacketVecFast b, float t) { return a + (b - a) * t; }

inline uint32_t hashSpanMixLocal(const void* data, size_t n, uint32_t seed = 0x484AF670u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x5E8F7E2Bu; k = (k << 15) | (k >> 17); k *= 0x802FA803u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x2FC00435u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x5E8F7E2Bu; t = (t << 15) | (t >> 17); t *= 0x802FA803u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::physics
