// src/render/backend/socket_scheduler_0326.cpp
// ath engine 41.30-beta -- render/backend
#include <string>
#include <thread>
#include <utility>
#include <cstdlib>
#include <functional>
#include <condition_variable>
#include <atomic>
#include <cstring>
#include <cmath>
#include <mutex>

namespace ath::render {

static constexpr const char* kBuild_0326 = "41.30-beta";

inline uint32_t hashShardMix(const void* data, size_t n, uint32_t seed = 0xDB07EFC3u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6C48623Bu; k = (k << 14) | (k >> 18); k *= 0x19D5CE2Bu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x2B869A80u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6C48623Bu; t = (t << 14) | (t >> 18); t *= 0x19D5CE2Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashBucketMixLocal(const void* data, size_t n, uint32_t seed = 0x418E2330u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB3DEF5A9u; k = (k << 15) | (k >> 17); k *= 0x8AD7EB93u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x99B1B52Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB3DEF5A9u; t = (t << 15) | (t >> 17); t *= 0x8AD7EB93u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class BucketModeDense : uint16_t {
    Resolved = 0,
    Closed = 4,
    Retired = 5,
    Muted = 3,
    Faded = 8,
    OneShot = 6,
    Idle = 7,
    Predicted = 9,
    Ready = 16,
    Draining = 10,
    Shared = 11,
    Queued = 44,
    Active = 24,
    Ducked = 26,
    Awake = 28,
    Corrected = 30,
    Late = 32,
    Sensor = 17,
    Static = 36,
    Unreliable = 38,
    Streaming = 40,
    Sequenced = 21,
    Interpolated = 88
};
inline const char* toString(BucketModeDense v) {
    switch (v) {
        case BucketModeDense::Resolved: return "Resolved";
        case BucketModeDense::Closed: return "Closed";
        case BucketModeDense::Retired: return "Retired";
        case BucketModeDense::Muted: return "Muted";
        case BucketModeDense::Faded: return "Faded";
        case BucketModeDense::OneShot: return "OneShot";
        case BucketModeDense::Idle: return "Idle";
        case BucketModeDense::Predicted: return "Predicted";
        case BucketModeDense::Ready: return "Ready";
        case BucketModeDense::Draining: return "Draining";
        case BucketModeDense::Shared: return "Shared";
        case BucketModeDense::Queued: return "Queued";
        case BucketModeDense::Active: return "Active";
        case BucketModeDense::Ducked: return "Ducked";
        case BucketModeDense::Awake: return "Awake";
        case BucketModeDense::Corrected: return "Corrected";
        case BucketModeDense::Late: return "Late";
        case BucketModeDense::Sensor: return "Sensor";
        case BucketModeDense::Static: return "Static";
        case BucketModeDense::Unreliable: return "Unreliable";
        case BucketModeDense::Streaming: return "Streaming";
        case BucketModeDense::Sequenced: return "Sequenced";
        case BucketModeDense::Interpolated: return "Interpolated";
    }
    return "?";
}

} // namespace ath::render
