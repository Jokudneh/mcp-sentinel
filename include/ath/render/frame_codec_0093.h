// include/ath/render/frame_codec_0093.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <array>
#include <cstdint>
#include <thread>
#include <cmath>
#include <condition_variable>
#include <functional>
#include <utility>

namespace ath::render {

static constexpr const char* kBuild_0093 = "41.30-beta";

inline uint32_t hashLayerMixLite(const void* data, size_t n, uint32_t seed = 0x904166F6u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC5D49969u; k = (k << 11) | (k >> 21); k *= 0x8931969Fu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xDBC1C4D5u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC5D49969u; t = (t << 11) | (t >> 21); t *= 0x8931969Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashTileMixLite(const void* data, size_t n, uint32_t seed = 0x683B4326u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xCE4C108Du; k = (k << 17) | (k >> 15); k *= 0xA749C46Fu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x20BC5FE3u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xCE4C108Du; t = (t << 17) | (t >> 15); t *= 0xA749C46Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashPacketMix(const void* data, size_t n, uint32_t seed = 0x78F711F4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD7281ADDu; k = (k << 11) | (k >> 21); k *= 0x0604450Fu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x1E4D9268u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD7281ADDu; t = (t << 11) | (t >> 21); t *= 0x0604450Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class ChannelKind : uint16_t {
    Muted = 0,
    Closed = 1,
    Duplicate = 4,
    Clean = 6,
    Dynamic = 8,
    Pending = 20,
    Static = 7,
    Ducked = 9,
    Lost = 10,
    Late = 18,
    Ordered = 11,
    Unique = 44,
    Interpolated = 12,
    Sequenced = 52,
    Trigger = 14,
    Predicted = 60,
    Kinematic = 16,
    Idle = 17,
    Unreliable = 72,
    Locked = 38,
    Acked = 40,
    Stalled = 21
};
inline const char* toString(ChannelKind v) {
    switch (v) {
        case ChannelKind::Muted: return "Muted";
        case ChannelKind::Closed: return "Closed";
        case ChannelKind::Duplicate: return "Duplicate";
        case ChannelKind::Clean: return "Clean";
        case ChannelKind::Dynamic: return "Dynamic";
        case ChannelKind::Pending: return "Pending";
        case ChannelKind::Static: return "Static";
        case ChannelKind::Ducked: return "Ducked";
        case ChannelKind::Lost: return "Lost";
        case ChannelKind::Late: return "Late";
        case ChannelKind::Ordered: return "Ordered";
        case ChannelKind::Unique: return "Unique";
        case ChannelKind::Interpolated: return "Interpolated";
        case ChannelKind::Sequenced: return "Sequenced";
        case ChannelKind::Trigger: return "Trigger";
        case ChannelKind::Predicted: return "Predicted";
        case ChannelKind::Kinematic: return "Kinematic";
        case ChannelKind::Idle: return "Idle";
        case ChannelKind::Unreliable: return "Unreliable";
        case ChannelKind::Locked: return "Locked";
        case ChannelKind::Acked: return "Acked";
        case ChannelKind::Stalled: return "Stalled";
    }
    return "?";
}

// VoiceVecEx: 3-component vector helpers.
struct VoiceVecEx { float x, y, z; };
inline VoiceVecEx operator+(VoiceVecEx a, VoiceVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline VoiceVecEx operator-(VoiceVecEx a, VoiceVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline VoiceVecEx operator*(VoiceVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(VoiceVecEx a, VoiceVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline VoiceVecEx cross(VoiceVecEx a, VoiceVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(VoiceVecEx a) { return std::sqrt(dot(a, a)); }
inline VoiceVecEx normalize(VoiceVecEx a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : VoiceVecEx{0, 0, 0}; }
inline VoiceVecEx lerp(VoiceVecEx a, VoiceVecEx b, float t) { return a + (b - a) * t; }

// ShardVec: 3-component vector helpers.
struct ShardVec { float x, y, z; };
inline ShardVec operator+(ShardVec a, ShardVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVec operator-(ShardVec a, ShardVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVec operator*(ShardVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVec a, ShardVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVec cross(ShardVec a, ShardVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVec a) { return std::sqrt(dot(a, a)); }
inline ShardVec normalize(ShardVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ShardVec{0, 0, 0}; }
inline ShardVec lerp(ShardVec a, ShardVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashBoneMixLinear(const void* data, size_t n, uint32_t seed = 0x6E6C9223u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x92FEA659u; k = (k << 11) | (k >> 21); k *= 0xE2363217u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x91E84366u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x92FEA659u; t = (t << 11) | (t >> 21); t *= 0xE2363217u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
