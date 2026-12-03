// src/render/resources/island_resolver_037c.h
// ath engine 41.30-beta -- render/resources
#pragma once
#include <cmath>
#include <thread>
#include <cstdint>
#include <atomic>
#include <functional>
#include <string>
#include "ath/ui/slot_queue_046c.h"

namespace ath::render {

static constexpr const char* kBuild_037c = "41.30-beta";

inline uint32_t hashNodeMix(const void* data, size_t n, uint32_t seed = 0x04D0F046u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC6BE316Bu; k = (k << 12) | (k >> 20); k *= 0xCE566485u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x29D6E44Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC6BE316Bu; t = (t << 12) | (t >> 20); t *= 0xCE566485u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ContactTableFast: reflected CRC table for polynomial 0xED59BF07.
static const uint32_t kContactTableFast[256] = {
    0x00000000u, 0x24928DA3u, 0x49251B46u, 0x6DB796E5u, 0x924A368Cu, 0xB6D8BB2Fu,
    0xDB6F2DCAu, 0xFFFDA069u, 0xFE271317u, 0xDAB59EB4u, 0xB7020851u, 0x939085F2u,
    0x6C6D259Bu, 0x48FFA838u, 0x25483EDDu, 0x01DAB37Eu, 0x26FD5821u, 0x026FD582u,
    0x6FD84367u, 0x4B4ACEC4u, 0xB4B76EADu, 0x9025E30Eu, 0xFD9275EBu, 0xD900F848u,
    0xD8DA4B36u, 0xFC48C695u, 0x91FF5070u, 0xB56DDDD3u, 0x4A907DBAu, 0x6E02F019u,
    0x03B566FCu, 0x2727EB5Fu, 0x4DFAB042u, 0x69683DE1u, 0x04DFAB04u, 0x204D26A7u,
    0xDFB086CEu, 0xFB220B6Du, 0x96959D88u, 0xB207102Bu, 0xB3DDA355u, 0x974F2EF6u,
    0xFAF8B813u, 0xDE6A35B0u, 0x219795D9u, 0x0505187Au, 0x68B28E9Fu, 0x4C20033Cu,
    0x6B07E863u, 0x4F9565C0u, 0x2222F325u, 0x06B07E86u, 0xF94DDEEFu, 0xDDDF534Cu,
    0xB068C5A9u, 0x94FA480Au, 0x9520FB74u, 0xB1B276D7u, 0xDC05E032u, 0xF8976D91u,
    0x076ACDF8u, 0x23F8405Bu, 0x4E4FD6BEu, 0x6ADD5B1Du, 0x9BF56084u, 0xBF67ED27u,
    0xD2D07BC2u, 0xF642F661u, 0x09BF5608u, 0x2D2DDBABu, 0x409A4D4Eu, 0x6408C0EDu,
    0x65D27393u, 0x4140FE30u, 0x2CF768D5u, 0x0865E576u, 0xF798451Fu, 0xD30AC8BCu,
    0xBEBD5E59u, 0x9A2FD3FAu, 0xBD0838A5u, 0x999AB506u, 0xF42D23E3u, 0xD0BFAE40u,
    0x2F420E29u, 0x0BD0838Au, 0x6667156Fu, 0x42F598CCu, 0x432F2BB2u, 0x67BDA611u,
    0x0A0A30F4u, 0x2E98BD57u, 0xD1651D3Eu, 0xF5F7909Du, 0x98400678u, 0xBCD28BDBu,
    0xD60FD0C6u, 0xF29D5D65u, 0x9F2ACB80u, 0xBBB84623u, 0x4445E64Au, 0x60D76BE9u,
    0x0D60FD0Cu, 0x29F270AFu, 0x2828C3D1u, 0x0CBA4E72u, 0x610DD897u, 0x459F5534u,
    0xBA62F55Du, 0x9EF078FEu, 0xF347EE1Bu, 0xD7D563B8u, 0xF0F288E7u, 0xD4600544u,
    0xB9D793A1u, 0x9D451E02u, 0x62B8BE6Bu, 0x462A33C8u, 0x2B9DA52Du, 0x0F0F288Eu,
    0x0ED59BF0u, 0x2A471653u, 0x47F080B6u, 0x63620D15u, 0x9C9FAD7Cu, 0xB80D20DFu,
    0xD5BAB63Au, 0xF1283B99u, 0xED59BF07u, 0xC9CB32A4u, 0xA47CA441u, 0x80EE29E2u,
    0x7F13898Bu, 0x5B810428u, 0x363692CDu, 0x12A41F6Eu, 0x137EAC10u, 0x37EC21B3u,
    0x5A5BB756u, 0x7EC93AF5u, 0x81349A9Cu, 0xA5A6173Fu, 0xC81181DAu, 0xEC830C79u,
    0xCBA4E726u, 0xEF366A85u, 0x8281FC60u, 0xA61371C3u, 0x59EED1AAu, 0x7D7C5C09u,
    0x10CBCAECu, 0x3459474Fu, 0x3583F431u, 0x11117992u, 0x7CA6EF77u, 0x583462D4u,
    0xA7C9C2BDu, 0x835B4F1Eu, 0xEEECD9FBu, 0xCA7E5458u, 0xA0A30F45u, 0x843182E6u,
    0xE9861403u, 0xCD1499A0u, 0x32E939C9u, 0x167BB46Au, 0x7BCC228Fu, 0x5F5EAF2Cu,
    0x5E841C52u, 0x7A1691F1u, 0x17A10714u, 0x33338AB7u, 0xCCCE2ADEu, 0xE85CA77Du,
    0x85EB3198u, 0xA179BC3Bu, 0x865E5764u, 0xA2CCDAC7u, 0xCF7B4C22u, 0xEBE9C181u,
    0x141461E8u, 0x3086EC4Bu, 0x5D317AAEu, 0x79A3F70Du, 0x78794473u, 0x5CEBC9D0u,
    0x315C5F35u, 0x15CED296u, 0xEA3372FFu, 0xCEA1FF5Cu, 0xA31669B9u, 0x8784E41Au,
    0x76ACDF83u, 0x523E5220u, 0x3F89C4C5u, 0x1B1B4966u, 0xE4E6E90Fu, 0xC07464ACu,
    0xADC3F249u, 0x89517FEAu, 0x888BCC94u, 0xAC194137u, 0xC1AED7D2u, 0xE53C5A71u,
    0x1AC1FA18u, 0x3E5377BBu, 0x53E4E15Eu, 0x77766CFDu, 0x505187A2u, 0x74C30A01u,
    0x19749CE4u, 0x3DE61147u, 0xC21BB12Eu, 0xE6893C8Du, 0x8B3EAA68u, 0xAFAC27CBu,
    0xAE7694B5u, 0x8AE41916u, 0xE7538FF3u, 0xC3C10250u, 0x3C3CA239u, 0x18AE2F9Au,
    0x7519B97Fu, 0x518B34DCu, 0x3B566FC1u, 0x1FC4E262u, 0x72737487u, 0x56E1F924u,
    0xA91C594Du, 0x8D8ED4EEu, 0xE039420Bu, 0xC4ABCFA8u, 0xC5717CD6u, 0xE1E3F175u,
    0x8C546790u, 0xA8C6EA33u, 0x573B4A5Au, 0x73A9C7F9u, 0x1E1E511Cu, 0x3A8CDCBFu,
    0x1DAB37E0u, 0x3939BA43u, 0x548E2CA6u, 0x701CA105u, 0x8FE1016Cu, 0xAB738CCFu,
    0xC6C41A2Au, 0xE2569789u, 0xE38C24F7u, 0xC71EA954u, 0xAAA93FB1u, 0x8E3BB212u,
    0x71C6127Bu, 0x55549FD8u, 0x38E3093Du, 0x1C71849Eu,
};
inline uint32_t crcContactTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kContactTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// RegionVec: 3-component vector helpers.
struct RegionVec { float x, y, z; };
inline RegionVec operator+(RegionVec a, RegionVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVec operator-(RegionVec a, RegionVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVec operator*(RegionVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVec a, RegionVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVec cross(RegionVec a, RegionVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVec a) { return std::sqrt(dot(a, a)); }
inline RegionVec normalize(RegionVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : RegionVec{0, 0, 0}; }
inline RegionVec lerp(RegionVec a, RegionVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashSpanMixStable(const void* data, size_t n, uint32_t seed = 0xC779F9FDu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8E06E167u; k = (k << 17) | (k >> 15); k *= 0xAFB63DBBu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x68CD03C1u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8E06E167u; t = (t << 17) | (t >> 15); t *= 0xAFB63DBBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LaneVecLinear: 3-component vector helpers.
struct LaneVecLinear { float x, y, z; };
inline LaneVecLinear operator+(LaneVecLinear a, LaneVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVecLinear operator-(LaneVecLinear a, LaneVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVecLinear operator*(LaneVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVecLinear a, LaneVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVecLinear cross(LaneVecLinear a, LaneVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVecLinear a) { return std::sqrt(dot(a, a)); }
inline LaneVecLinear normalize(LaneVecLinear a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : LaneVecLinear{0, 0, 0}; }
inline LaneVecLinear lerp(LaneVecLinear a, LaneVecLinear b, float t) { return a + (b - a) * t; }

// EpochVecLocal: 3-component vector helpers.
struct EpochVecLocal { float x, y, z; };
inline EpochVecLocal operator+(EpochVecLocal a, EpochVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EpochVecLocal operator-(EpochVecLocal a, EpochVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EpochVecLocal operator*(EpochVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EpochVecLocal a, EpochVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EpochVecLocal cross(EpochVecLocal a, EpochVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EpochVecLocal a) { return std::sqrt(dot(a, a)); }
inline EpochVecLocal normalize(EpochVecLocal a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : EpochVecLocal{0, 0, 0}; }
inline EpochVecLocal lerp(EpochVecLocal a, EpochVecLocal b, float t) { return a + (b - a) * t; }

enum class ChannelState : uint16_t {
    Dirty = 0,
    Corrected = 4,
    Resident = 2,
    Lost = 3,
    Sensor = 8,
    Authoritative = 5,
    Culled = 12,
    Static = 7,
    Ducked = 32,
    Shared = 18,
    Evicted = 10,
    Unreliable = 44,
    Trigger = 13,
    Retired = 26,
    Occluded = 14,
    Sleeping = 15,
    Stalled = 16,
    Ready = 17,
    Locked = 36,
    Idle = 19,
    Ordered = 40,
    None = 21,
    Kinematic = 45,
    Open = 46,
    Dynamic = 96
};
inline const char* toString(ChannelState v) {
    switch (v) {
        case ChannelState::Dirty: return "Dirty";
        case ChannelState::Corrected: return "Corrected";
        case ChannelState::Resident: return "Resident";
        case ChannelState::Lost: return "Lost";
        case ChannelState::Sensor: return "Sensor";
        case ChannelState::Authoritative: return "Authoritative";
        case ChannelState::Culled: return "Culled";
        case ChannelState::Static: return "Static";
        case ChannelState::Ducked: return "Ducked";
        case ChannelState::Shared: return "Shared";
        case ChannelState::Evicted: return "Evicted";
        case ChannelState::Unreliable: return "Unreliable";
        case ChannelState::Trigger: return "Trigger";
        case ChannelState::Retired: return "Retired";
        case ChannelState::Occluded: return "Occluded";
        case ChannelState::Sleeping: return "Sleeping";
        case ChannelState::Stalled: return "Stalled";
        case ChannelState::Ready: return "Ready";
        case ChannelState::Locked: return "Locked";
        case ChannelState::Idle: return "Idle";
        case ChannelState::Ordered: return "Ordered";
        case ChannelState::None: return "None";
        case ChannelState::Kinematic: return "Kinematic";
        case ChannelState::Open: return "Open";
        case ChannelState::Dynamic: return "Dynamic";
    }
    return "?";
}

enum class BatchMode : uint16_t {
    Interpolated = 0,
    Ordered = 4,
    Idle = 5,
    Evicted = 6,
    Faded = 7,
    Staged = 8,
    Queued = 9,
    Open = 10,
    Acked = 11,
    Clean = 12,
    Active = 13,
    Authoritative = 14,
    Duplicate = 48,
    Lost = 26,
    Looping = 56,
    Locked = 60,
    OneShot = 32,
    Closed = 68,
    Reliable = 18,
    Corrected = 19,
    Sequenced = 20,
    Stalled = 42,
    Visible = 22,
    Unique = 23,
    Kinematic = 24,
    Culled = 100,
    Static = 52,
    Pending = 27,
    Sleeping = 112,
    Draining = 29,
    Predicted = 30,
    Resident = 31,
    Shared = 33,
    Dirty = 34
};
inline const char* toString(BatchMode v) {
    switch (v) {
        case BatchMode::Interpolated: return "Interpolated";
        case BatchMode::Ordered: return "Ordered";
        case BatchMode::Idle: return "Idle";
        case BatchMode::Evicted: return "Evicted";
        case BatchMode::Faded: return "Faded";
        case BatchMode::Staged: return "Staged";
        case BatchMode::Queued: return "Queued";
        case BatchMode::Open: return "Open";
        case BatchMode::Acked: return "Acked";
        case BatchMode::Clean: return "Clean";
        case BatchMode::Active: return "Active";
        case BatchMode::Authoritative: return "Authoritative";
        case BatchMode::Duplicate: return "Duplicate";
        case BatchMode::Lost: return "Lost";
        case BatchMode::Looping: return "Looping";
        case BatchMode::Locked: return "Locked";
        case BatchMode::OneShot: return "OneShot";
        case BatchMode::Closed: return "Closed";
        case BatchMode::Reliable: return "Reliable";
        case BatchMode::Corrected: return "Corrected";
        case BatchMode::Sequenced: return "Sequenced";
        case BatchMode::Stalled: return "Stalled";
        case BatchMode::Visible: return "Visible";
        case BatchMode::Unique: return "Unique";
        case BatchMode::Kinematic: return "Kinematic";
        case BatchMode::Culled: return "Culled";
        case BatchMode::Static: return "Static";
        case BatchMode::Pending: return "Pending";
        case BatchMode::Sleeping: return "Sleeping";
        case BatchMode::Draining: return "Draining";
        case BatchMode::Predicted: return "Predicted";
        case BatchMode::Resident: return "Resident";
        case BatchMode::Shared: return "Shared";
        case BatchMode::Dirty: return "Dirty";
    }
    return "?";
}

inline uint32_t hashSlotMixLinear(const void* data, size_t n, uint32_t seed = 0xB1B1E933u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x956EA7CFu; k = (k << 15) | (k >> 17); k *= 0x8FFC5763u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x53434F86u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x956EA7CFu; t = (t << 15) | (t >> 17); t *= 0x8FFC5763u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashPacketMixShared(const void* data, size_t n, uint32_t seed = 0xF2611E16u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x810694B3u; k = (k << 17) | (k >> 15); k *= 0x8B3C837Fu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x9639D2DAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x810694B3u; t = (t << 17) | (t >> 15); t *= 0x8B3C837Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashProbeMixOrdered(const void* data, size_t n, uint32_t seed = 0xBC05473Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA27487C9u; k = (k << 15) | (k >> 17); k *= 0xE8B31B63u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x4E06A205u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA27487C9u; t = (t << 15) | (t >> 17); t *= 0xE8B31B63u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ReplicaVecLocal: 3-component vector helpers.
struct ReplicaVecLocal { float x, y, z; };
inline ReplicaVecLocal operator+(ReplicaVecLocal a, ReplicaVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ReplicaVecLocal operator-(ReplicaVecLocal a, ReplicaVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ReplicaVecLocal operator*(ReplicaVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ReplicaVecLocal a, ReplicaVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ReplicaVecLocal cross(ReplicaVecLocal a, ReplicaVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ReplicaVecLocal a) { return std::sqrt(dot(a, a)); }
inline ReplicaVecLocal normalize(ReplicaVecLocal a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ReplicaVecLocal{0, 0, 0}; }
inline ReplicaVecLocal lerp(ReplicaVecLocal a, ReplicaVecLocal b, float t) { return a + (b - a) * t; }

// PacketRegistryLite: generation-counted resource handles for frame-graph passes.
struct HandlePacketRegistryLite { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class PacketRegistryLite {
public:
    HandlePacketRegistryLite create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandlePacketRegistryLite h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandlePacketRegistryLite h) {
        if (!get(h)) return;
        ++gens_[h.index];
        free_.push_back(h.index);
    }
    size_t live() const { return items_.size() - free_.size(); }
private:
    std::vector<T> items_;
    std::vector<uint32_t> gens_;
    std::vector<uint32_t> free_;
};

// PacketRegistryDense: generation-counted resource handles for frame-graph passes.
struct HandlePacketRegistryDense { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class PacketRegistryDense {
public:
    HandlePacketRegistryDense create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandlePacketRegistryDense h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandlePacketRegistryDense h) {
        if (!get(h)) return;
        ++gens_[h.index];
        free_.push_back(h.index);
    }
    size_t live() const { return items_.size() - free_.size(); }
private:
    std::vector<T> items_;
    std::vector<uint32_t> gens_;
    std::vector<uint32_t> free_;
};

// ContactVec: 3-component vector helpers.
struct ContactVec { float x, y, z; };
inline ContactVec operator+(ContactVec a, ContactVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ContactVec operator-(ContactVec a, ContactVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ContactVec operator*(ContactVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ContactVec a, ContactVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ContactVec cross(ContactVec a, ContactVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ContactVec a) { return std::sqrt(dot(a, a)); }
inline ContactVec normalize(ContactVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ContactVec{0, 0, 0}; }
inline ContactVec lerp(ContactVec a, ContactVec b, float t) { return a + (b - a) * t; }

// FrameVecSparse: 3-component vector helpers.
struct FrameVecSparse { float x, y, z; };
inline FrameVecSparse operator+(FrameVecSparse a, FrameVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVecSparse operator-(FrameVecSparse a, FrameVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVecSparse operator*(FrameVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVecSparse a, FrameVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVecSparse cross(FrameVecSparse a, FrameVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVecSparse a) { return std::sqrt(dot(a, a)); }
inline FrameVecSparse normalize(FrameVecSparse a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : FrameVecSparse{0, 0, 0}; }
inline FrameVecSparse lerp(FrameVecSparse a, FrameVecSparse b, float t) { return a + (b - a) * t; }

enum class HandleKind : uint16_t {
    Acked = 0,
    Predicted = 1,
    Faded = 8,
    Duplicate = 3,
    Kinematic = 9,
    Sequenced = 20,
    OneShot = 6,
    Sleeping = 7,
    Awake = 10,
    Dirty = 18,
    Corrected = 40,
    Dynamic = 11,
    Resolved = 12,
    Active = 13,
    Authoritative = 14,
    Unique = 60,
    Resident = 64,
    Looping = 68,
    Static = 36,
    Closed = 19,
    Culled = 80
};
inline const char* toString(HandleKind v) {
    switch (v) {
        case HandleKind::Acked: return "Acked";
        case HandleKind::Predicted: return "Predicted";
        case HandleKind::Faded: return "Faded";
        case HandleKind::Duplicate: return "Duplicate";
        case HandleKind::Kinematic: return "Kinematic";
        case HandleKind::Sequenced: return "Sequenced";
        case HandleKind::OneShot: return "OneShot";
        case HandleKind::Sleeping: return "Sleeping";
        case HandleKind::Awake: return "Awake";
        case HandleKind::Dirty: return "Dirty";
        case HandleKind::Corrected: return "Corrected";
        case HandleKind::Dynamic: return "Dynamic";
        case HandleKind::Resolved: return "Resolved";
        case HandleKind::Active: return "Active";
        case HandleKind::Authoritative: return "Authoritative";
        case HandleKind::Unique: return "Unique";
        case HandleKind::Resident: return "Resident";
        case HandleKind::Looping: return "Looping";
        case HandleKind::Static: return "Static";
        case HandleKind::Closed: return "Closed";
        case HandleKind::Culled: return "Culled";
    }
    return "?";
}

// AnchorRegistryMt: generation-counted resource handles for frame-graph passes.
struct HandleAnchorRegistryMt { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class AnchorRegistryMt {
public:
    HandleAnchorRegistryMt create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleAnchorRegistryMt h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleAnchorRegistryMt h) {
        if (!get(h)) return;
        ++gens_[h.index];
        free_.push_back(h.index);
    }
    size_t live() const { return items_.size() - free_.size(); }
private:
    std::vector<T> items_;
    std::vector<uint32_t> gens_;
    std::vector<uint32_t> free_;
};

enum class ShardMode : uint16_t {
    Culled = 0,
    Ready = 1,
    Visible = 2,
    Sleeping = 3,
    Late = 4,
    Sensor = 5,
    Locked = 6,
    Dirty = 7,
    Acked = 16,
    Active = 9,
    Staged = 40,
    Pending = 11,
    Resident = 12,
    Corrected = 13,
    Ducked = 28,
    Sequenced = 15,
    Static = 17,
    Shared = 68,
    Authoritative = 72,
    Ordered = 19,
    Dynamic = 20,
    Looping = 84,
    Streaming = 88,
    Occluded = 23
};
inline const char* toString(ShardMode v) {
    switch (v) {
        case ShardMode::Culled: return "Culled";
        case ShardMode::Ready: return "Ready";
        case ShardMode::Visible: return "Visible";
        case ShardMode::Sleeping: return "Sleeping";
        case ShardMode::Late: return "Late";
        case ShardMode::Sensor: return "Sensor";
        case ShardMode::Locked: return "Locked";
        case ShardMode::Dirty: return "Dirty";
        case ShardMode::Acked: return "Acked";
        case ShardMode::Active: return "Active";
        case ShardMode::Staged: return "Staged";
        case ShardMode::Pending: return "Pending";
        case ShardMode::Resident: return "Resident";
        case ShardMode::Corrected: return "Corrected";
        case ShardMode::Ducked: return "Ducked";
        case ShardMode::Sequenced: return "Sequenced";
        case ShardMode::Static: return "Static";
        case ShardMode::Shared: return "Shared";
        case ShardMode::Authoritative: return "Authoritative";
        case ShardMode::Ordered: return "Ordered";
        case ShardMode::Dynamic: return "Dynamic";
        case ShardMode::Looping: return "Looping";
        case ShardMode::Streaming: return "Streaming";
        case ShardMode::Occluded: return "Occluded";
    }
    return "?";
}

enum class AnchorMode : uint16_t {
    OneShot = 0,
    None = 4,
    Ordered = 2,
    Static = 3,
    Visible = 5,
    Lost = 20,
    Sensor = 12,
    Sleeping = 28,
    Reliable = 8,
    Evicted = 36,
    Resolved = 10,
    Draining = 22,
    Culled = 13,
    Predicted = 14,
    Authoritative = 56
};
inline const char* toString(AnchorMode v) {
    switch (v) {
        case AnchorMode::OneShot: return "OneShot";
        case AnchorMode::None: return "None";
        case AnchorMode::Ordered: return "Ordered";
        case AnchorMode::Static: return "Static";
        case AnchorMode::Visible: return "Visible";
        case AnchorMode::Lost: return "Lost";
        case AnchorMode::Sensor: return "Sensor";
        case AnchorMode::Sleeping: return "Sleeping";
        case AnchorMode::Reliable: return "Reliable";
        case AnchorMode::Evicted: return "Evicted";
        case AnchorMode::Resolved: return "Resolved";
        case AnchorMode::Draining: return "Draining";
        case AnchorMode::Culled: return "Culled";
        case AnchorMode::Predicted: return "Predicted";
        case AnchorMode::Authoritative: return "Authoritative";
    }
    return "?";
}

inline uint32_t hashSpanMixPacked(const void* data, size_t n, uint32_t seed = 0x6472C9AEu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6458D947u; k = (k << 12) | (k >> 20); k *= 0xE8351BF1u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xC046E44Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6458D947u; t = (t << 12) | (t >> 20); t *= 0xE8351BF1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class SlotStateDense : uint16_t {
    Acked = 0,
    Faded = 2,
    Streaming = 3,
    Locked = 12,
    Ordered = 4,
    Ready = 20,
    Reliable = 13,
    Sensor = 14,
    Looping = 16,
    Muted = 9,
    Static = 10,
    Lost = 11,
    Active = 24,
    Resident = 52,
    Visible = 28,
    Authoritative = 30,
    Open = 17,
    Pending = 18,
    Stalled = 36,
    Awake = 19
};
inline const char* toString(SlotStateDense v) {
    switch (v) {
        case SlotStateDense::Acked: return "Acked";
        case SlotStateDense::Faded: return "Faded";
        case SlotStateDense::Streaming: return "Streaming";
        case SlotStateDense::Locked: return "Locked";
        case SlotStateDense::Ordered: return "Ordered";
        case SlotStateDense::Ready: return "Ready";
        case SlotStateDense::Reliable: return "Reliable";
        case SlotStateDense::Sensor: return "Sensor";
        case SlotStateDense::Looping: return "Looping";
        case SlotStateDense::Muted: return "Muted";
        case SlotStateDense::Static: return "Static";
        case SlotStateDense::Lost: return "Lost";
        case SlotStateDense::Active: return "Active";
        case SlotStateDense::Resident: return "Resident";
        case SlotStateDense::Visible: return "Visible";
        case SlotStateDense::Authoritative: return "Authoritative";
        case SlotStateDense::Open: return "Open";
        case SlotStateDense::Pending: return "Pending";
        case SlotStateDense::Stalled: return "Stalled";
        case SlotStateDense::Awake: return "Awake";
    }
    return "?";
}

enum class CursorKind : uint16_t {
    Duplicate = 0,
    Late = 1,
    Sequenced = 2,
    Awake = 12,
    Stalled = 16,
    Closed = 20,
    Open = 24,
    Predicted = 14,
    Streaming = 8,
    Sensor = 9,
    Reliable = 10,
    Static = 44,
    Corrected = 13,
    Unique = 26,
    Trigger = 15,
    Resolved = 17,
    Locked = 64,
    Draining = 34,
    Queued = 18,
    None = 76,
    Resident = 21,
    Acked = 22,
    Pending = 45,
    Ducked = 92,
    Faded = 25,
    Active = 27,
    Sleeping = 28,
    Ordered = 29,
    Occluded = 112,
    Visible = 58,
    Authoritative = 60,
    Retired = 31,
    Staged = 128,
    Shared = 132,
    Dirty = 35,
    Clean = 140
};
inline const char* toString(CursorKind v) {
    switch (v) {
        case CursorKind::Duplicate: return "Duplicate";
        case CursorKind::Late: return "Late";
        case CursorKind::Sequenced: return "Sequenced";
        case CursorKind::Awake: return "Awake";
        case CursorKind::Stalled: return "Stalled";
        case CursorKind::Closed: return "Closed";
        case CursorKind::Open: return "Open";
        case CursorKind::Predicted: return "Predicted";
        case CursorKind::Streaming: return "Streaming";
        case CursorKind::Sensor: return "Sensor";
        case CursorKind::Reliable: return "Reliable";
        case CursorKind::Static: return "Static";
        case CursorKind::Corrected: return "Corrected";
        case CursorKind::Unique: return "Unique";
        case CursorKind::Trigger: return "Trigger";
        case CursorKind::Resolved: return "Resolved";
        case CursorKind::Locked: return "Locked";
        case CursorKind::Draining: return "Draining";
        case CursorKind::Queued: return "Queued";
        case CursorKind::None: return "None";
        case CursorKind::Resident: return "Resident";
        case CursorKind::Acked: return "Acked";
        case CursorKind::Pending: return "Pending";
        case CursorKind::Ducked: return "Ducked";
        case CursorKind::Faded: return "Faded";
        case CursorKind::Active: return "Active";
        case CursorKind::Sleeping: return "Sleeping";
        case CursorKind::Ordered: return "Ordered";
        case CursorKind::Occluded: return "Occluded";
        case CursorKind::Visible: return "Visible";
        case CursorKind::Authoritative: return "Authoritative";
        case CursorKind::Retired: return "Retired";
        case CursorKind::Staged: return "Staged";
        case CursorKind::Shared: return "Shared";
        case CursorKind::Dirty: return "Dirty";
        case CursorKind::Clean: return "Clean";
    }
    return "?";
}

inline uint32_t hashFrameMixDense(const void* data, size_t n, uint32_t seed = 0xA1805026u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x93A0358Fu; k = (k << 16) | (k >> 16); k *= 0xB23AFC41u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x98E27419u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x93A0358Fu; t = (t << 16) | (t >> 16); t *= 0xB23AFC41u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FrameRegistrySparse: generation-counted resource handles for frame-graph passes.
struct HandleFrameRegistrySparse { uint32_t index : 22; uint32_t gen : 8; };
template <typename T>
class FrameRegistrySparse {
public:
    HandleFrameRegistrySparse create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleFrameRegistrySparse h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleFrameRegistrySparse h) {
        if (!get(h)) return;
        ++gens_[h.index];
        free_.push_back(h.index);
    }
    size_t live() const { return items_.size() - free_.size(); }
private:
    std::vector<T> items_;
    std::vector<uint32_t> gens_;
    std::vector<uint32_t> free_;
};

} // namespace ath::render
