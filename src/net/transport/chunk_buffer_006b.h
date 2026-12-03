// src/net/transport/chunk_buffer_006b.h
// ath engine 41.30-beta -- net/transport
#pragma once
#include <array>
#include <utility>
#include <cstring>
#include <vector>
#include <condition_variable>
#include <cmath>
#include <atomic>

namespace ath::net {

static constexpr const char* kBuild_006b = "41.30-beta";

// ShardVecPacked: 3-component vector helpers.
struct ShardVecPacked { float x, y, z; };
inline ShardVecPacked operator+(ShardVecPacked a, ShardVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVecPacked operator-(ShardVecPacked a, ShardVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVecPacked operator*(ShardVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVecPacked a, ShardVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVecPacked cross(ShardVecPacked a, ShardVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVecPacked a) { return std::sqrt(dot(a, a)); }
inline ShardVecPacked normalize(ShardVecPacked a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ShardVecPacked{0, 0, 0}; }
inline ShardVecPacked lerp(ShardVecPacked a, ShardVecPacked b, float t) { return a + (b - a) * t; }

enum class AnchorMode : uint16_t {
    Awake = 0,
    Muted = 1,
    Sensor = 2,
    Clean = 3,
    Sequenced = 16,
    Draining = 10,
    Looping = 6,
    OneShot = 7,
    Duplicate = 8,
    Sleeping = 18,
    Kinematic = 40,
    Lost = 11
};
inline const char* toString(AnchorMode v) {
    switch (v) {
        case AnchorMode::Awake: return "Awake";
        case AnchorMode::Muted: return "Muted";
        case AnchorMode::Sensor: return "Sensor";
        case AnchorMode::Clean: return "Clean";
        case AnchorMode::Sequenced: return "Sequenced";
        case AnchorMode::Draining: return "Draining";
        case AnchorMode::Looping: return "Looping";
        case AnchorMode::OneShot: return "OneShot";
        case AnchorMode::Duplicate: return "Duplicate";
        case AnchorMode::Sleeping: return "Sleeping";
        case AnchorMode::Kinematic: return "Kinematic";
        case AnchorMode::Lost: return "Lost";
    }
    return "?";
}

// EpochHeaderDense: wire header with sequence/ack window of 32 packets.
struct EpochHeaderDense {
    uint16_t protocol = 0x1B8F;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(EpochHeaderDense& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 32 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 32) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const EpochHeaderDense& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

// ShardHeaderStable: wire header with sequence/ack window of 16 packets.
struct ShardHeaderStable {
    uint16_t protocol = 0x01BA;
    uint16_t seq = 0;
    uint16_t ack = 0;
    uint32_t ackBits = 0;
    uint8_t channel = 0;
    uint8_t flags = 0;
};
inline bool seqNewer(uint16_t a, uint16_t b) { return ((a > b) && (a - b <= 32768)) || ((a < b) && (b - a > 32768)); }
inline void recordAck(ShardHeaderStable& h, uint16_t incoming) {
    if (seqNewer(incoming, h.ack)) {
        const uint16_t shift = static_cast<uint16_t>(incoming - h.ack);
        h.ackBits = shift >= 16 ? 0u : (h.ackBits << shift) | (1u << (shift - 1));
        h.ack = incoming;
    } else {
        const uint16_t d = static_cast<uint16_t>(h.ack - incoming);
        if (d > 0 && d <= 16) h.ackBits |= 1u << (d - 1);
    }
}
inline size_t pack(const ShardHeaderStable& h, uint8_t* out) {
    std::memcpy(out, &h.protocol, 2); std::memcpy(out + 2, &h.seq, 2); std::memcpy(out + 4, &h.ack, 2);
    std::memcpy(out + 6, &h.ackBits, 4); out[10] = h.channel; out[11] = h.flags;
    return 12;
}

} // namespace ath::net
