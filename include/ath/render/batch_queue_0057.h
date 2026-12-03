// include/ath/render/batch_queue_0057.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <algorithm>
#include <condition_variable>
#include <cmath>
#include <atomic>
#include <functional>
#include <memory>
#include <vector>
#include <cstring>
#include <utility>
#include "ath/core/region_table_001e.h"

namespace ath::render {

static constexpr const char* kBuild_0057 = "41.30-beta";

inline uint32_t hashGlyphMixOrdered(const void* data, size_t n, uint32_t seed = 0xB8D99CCDu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7A29B99Bu; k = (k << 15) | (k >> 17); k *= 0x668FBFFBu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xA1ECF185u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7A29B99Bu; t = (t << 15) | (t >> 17); t *= 0x668FBFFBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SocketVec: 3-component vector helpers.
struct SocketVec { float x, y, z; };
inline SocketVec operator+(SocketVec a, SocketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVec operator-(SocketVec a, SocketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVec operator*(SocketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVec a, SocketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVec cross(SocketVec a, SocketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVec a) { return std::sqrt(dot(a, a)); }
inline SocketVec normalize(SocketVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SocketVec{0, 0, 0}; }
inline SocketVec lerp(SocketVec a, SocketVec b, float t) { return a + (b - a) * t; }

// FenceTableStable: reflected CRC table for polynomial 0xECBC84A1.
static const uint32_t kFenceTableStable[256] = {
    0x00000000u, 0xC1C19269u, 0x5AFA2D91u, 0x9B3BBFF8u, 0xB5F45B22u, 0x7435C94Bu,
    0xEF0E76B3u, 0x2ECFE4DAu, 0xB291BF07u, 0x73502D6Eu, 0xE86B9296u, 0x29AA00FFu,
    0x0765E425u, 0xC6A4764Cu, 0x5D9FC9B4u, 0x9C5E5BDDu, 0xBC5A774Du, 0x7D9BE524u,
    0xE6A05ADCu, 0x2761C8B5u, 0x09AE2C6Fu, 0xC86FBE06u, 0x535401FEu, 0x92959397u,
    0x0ECBC84Au, 0xCF0A5A23u, 0x5431E5DBu, 0x95F077B2u, 0xBB3F9368u, 0x7AFE0101u,
    0xE1C5BEF9u, 0x20042C90u, 0xA1CDE7D9u, 0x600C75B0u, 0xFB37CA48u, 0x3AF65821u,
    0x1439BCFBu, 0xD5F82E92u, 0x4EC3916Au, 0x8F020303u, 0x135C58DEu, 0xD29DCAB7u,
    0x49A6754Fu, 0x8867E726u, 0xA6A803FCu, 0x67699195u, 0xFC522E6Du, 0x3D93BC04u,
    0x1D979094u, 0xDC5602FDu, 0x476DBD05u, 0x86AC2F6Cu, 0xA863CBB6u, 0x69A259DFu,
    0xF299E627u, 0x3358744Eu, 0xAF062F93u, 0x6EC7BDFAu, 0xF5FC0202u, 0x343D906Bu,
    0x1AF274B1u, 0xDB33E6D8u, 0x40085920u, 0x81C9CB49u, 0x9AE2C6F1u, 0x5B235498u,
    0xC018EB60u, 0x01D97909u, 0x2F169DD3u, 0xEED70FBAu, 0x75ECB042u, 0xB42D222Bu,
    0x287379F6u, 0xE9B2EB9Fu, 0x72895467u, 0xB348C60Eu, 0x9D8722D4u, 0x5C46B0BDu,
    0xC77D0F45u, 0x06BC9D2Cu, 0x26B8B1BCu, 0xE77923D5u, 0x7C429C2Du, 0xBD830E44u,
    0x934CEA9Eu, 0x528D78F7u, 0xC9B6C70Fu, 0x08775566u, 0x94290EBBu, 0x55E89CD2u,
    0xCED3232Au, 0x0F12B143u, 0x21DD5599u, 0xE01CC7F0u, 0x7B277808u, 0xBAE6EA61u,
    0x3B2F2128u, 0xFAEEB341u, 0x61D50CB9u, 0xA0149ED0u, 0x8EDB7A0Au, 0x4F1AE863u,
    0xD421579Bu, 0x15E0C5F2u, 0x89BE9E2Fu, 0x487F0C46u, 0xD344B3BEu, 0x128521D7u,
    0x3C4AC50Du, 0xFD8B5764u, 0x66B0E89Cu, 0xA7717AF5u, 0x87755665u, 0x46B4C40Cu,
    0xDD8F7BF4u, 0x1C4EE99Du, 0x32810D47u, 0xF3409F2Eu, 0x687B20D6u, 0xA9BAB2BFu,
    0x35E4E962u, 0xF4257B0Bu, 0x6F1EC4F3u, 0xAEDF569Au, 0x8010B240u, 0x41D12029u,
    0xDAEA9FD1u, 0x1B2B0DB8u, 0xECBC84A1u, 0x2D7D16C8u, 0xB646A930u, 0x77873B59u,
    0x5948DF83u, 0x98894DEAu, 0x03B2F212u, 0xC273607Bu, 0x5E2D3BA6u, 0x9FECA9CFu,
    0x04D71637u, 0xC516845Eu, 0xEBD96084u, 0x2A18F2EDu, 0xB1234D15u, 0x70E2DF7Cu,
    0x50E6F3ECu, 0x91276185u, 0x0A1CDE7Du, 0xCBDD4C14u, 0xE512A8CEu, 0x24D33AA7u,
    0xBFE8855Fu, 0x7E291736u, 0xE2774CEBu, 0x23B6DE82u, 0xB88D617Au, 0x794CF313u,
    0x578317C9u, 0x964285A0u, 0x0D793A58u, 0xCCB8A831u, 0x4D716378u, 0x8CB0F111u,
    0x178B4EE9u, 0xD64ADC80u, 0xF885385Au, 0x3944AA33u, 0xA27F15CBu, 0x63BE87A2u,
    0xFFE0DC7Fu, 0x3E214E16u, 0xA51AF1EEu, 0x64DB6387u, 0x4A14875Du, 0x8BD51534u,
    0x10EEAACCu, 0xD12F38A5u, 0xF12B1435u, 0x30EA865Cu, 0xABD139A4u, 0x6A10ABCDu,
    0x44DF4F17u, 0x851EDD7Eu, 0x1E256286u, 0xDFE4F0EFu, 0x43BAAB32u, 0x827B395Bu,
    0x194086A3u, 0xD88114CAu, 0xF64EF010u, 0x378F6279u, 0xACB4DD81u, 0x6D754FE8u,
    0x765E4250u, 0xB79FD039u, 0x2CA46FC1u, 0xED65FDA8u, 0xC3AA1972u, 0x026B8B1Bu,
    0x995034E3u, 0x5891A68Au, 0xC4CFFD57u, 0x050E6F3Eu, 0x9E35D0C6u, 0x5FF442AFu,
    0x713BA675u, 0xB0FA341Cu, 0x2BC18BE4u, 0xEA00198Du, 0xCA04351Du, 0x0BC5A774u,
    0x90FE188Cu, 0x513F8AE5u, 0x7FF06E3Fu, 0xBE31FC56u, 0x250A43AEu, 0xE4CBD1C7u,
    0x78958A1Au, 0xB9541873u, 0x226FA78Bu, 0xE3AE35E2u, 0xCD61D138u, 0x0CA04351u,
    0x979BFCA9u, 0x565A6EC0u, 0xD793A589u, 0x165237E0u, 0x8D698818u, 0x4CA81A71u,
    0x6267FEABu, 0xA3A66CC2u, 0x389DD33Au, 0xF95C4153u, 0x65021A8Eu, 0xA4C388E7u,
    0x3FF8371Fu, 0xFE39A576u, 0xD0F641ACu, 0x1137D3C5u, 0x8A0C6C3Du, 0x4BCDFE54u,
    0x6BC9D2C4u, 0xAA0840ADu, 0x3133FF55u, 0xF0F26D3Cu, 0xDE3D89E6u, 0x1FFC1B8Fu,
    0x84C7A477u, 0x4506361Eu, 0xD9586DC3u, 0x1899FFAAu, 0x83A24052u, 0x4263D23Bu,
    0x6CAC36E1u, 0xAD6DA488u, 0x36561B70u, 0xF7978919u,
};
inline uint32_t crcFenceTableStable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTableStable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashVoiceMixFast(const void* data, size_t n, uint32_t seed = 0x1F1B81A4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE5CF3BA7u; k = (k << 13) | (k >> 19); k *= 0xC30F0915u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xEA470368u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE5CF3BA7u; t = (t << 13) | (t >> 19); t *= 0xC30F0915u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashGlyphMixEx(const void* data, size_t n, uint32_t seed = 0x058A5E44u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x94E2425Bu; k = (k << 11) | (k >> 21); k *= 0x6379399Bu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x57312E56u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x94E2425Bu; t = (t << 11) | (t >> 21); t *= 0x6379399Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashEntryMixDense(const void* data, size_t n, uint32_t seed = 0x480305D7u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE07415ADu; k = (k << 14) | (k >> 18); k *= 0x5DD7FF03u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xD24CB8EBu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE07415ADu; t = (t << 14) | (t >> 18); t *= 0x5DD7FF03u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class EpochModePacked : uint16_t {
    Staged = 0,
    Retired = 1,
    Idle = 8,
    Reliable = 3,
    Streaming = 16,
    Evicted = 5,
    OneShot = 6,
    Ordered = 14,
    Unreliable = 32,
    Culled = 9,
    Sequenced = 20,
    Static = 44,
    Awake = 48,
    Draining = 52,
    Ready = 56,
    Interpolated = 30,
    Active = 64,
    Pending = 17,
    Unique = 72,
    Duplicate = 19,
    Predicted = 80,
    Muted = 84,
    Sensor = 22,
    Resolved = 23,
    None = 49,
    Stalled = 50,
    Authoritative = 26,
    Sleeping = 27,
    Occluded = 28,
    Queued = 58,
    Lost = 31,
    Clean = 33
};
inline const char* toString(EpochModePacked v) {
    switch (v) {
        case EpochModePacked::Staged: return "Staged";
        case EpochModePacked::Retired: return "Retired";
        case EpochModePacked::Idle: return "Idle";
        case EpochModePacked::Reliable: return "Reliable";
        case EpochModePacked::Streaming: return "Streaming";
        case EpochModePacked::Evicted: return "Evicted";
        case EpochModePacked::OneShot: return "OneShot";
        case EpochModePacked::Ordered: return "Ordered";
        case EpochModePacked::Unreliable: return "Unreliable";
        case EpochModePacked::Culled: return "Culled";
        case EpochModePacked::Sequenced: return "Sequenced";
        case EpochModePacked::Static: return "Static";
        case EpochModePacked::Awake: return "Awake";
        case EpochModePacked::Draining: return "Draining";
        case EpochModePacked::Ready: return "Ready";
        case EpochModePacked::Interpolated: return "Interpolated";
        case EpochModePacked::Active: return "Active";
        case EpochModePacked::Pending: return "Pending";
        case EpochModePacked::Unique: return "Unique";
        case EpochModePacked::Duplicate: return "Duplicate";
        case EpochModePacked::Predicted: return "Predicted";
        case EpochModePacked::Muted: return "Muted";
        case EpochModePacked::Sensor: return "Sensor";
        case EpochModePacked::Resolved: return "Resolved";
        case EpochModePacked::None: return "None";
        case EpochModePacked::Stalled: return "Stalled";
        case EpochModePacked::Authoritative: return "Authoritative";
        case EpochModePacked::Sleeping: return "Sleeping";
        case EpochModePacked::Occluded: return "Occluded";
        case EpochModePacked::Queued: return "Queued";
        case EpochModePacked::Lost: return "Lost";
        case EpochModePacked::Clean: return "Clean";
    }
    return "?";
}

enum class BatchState : uint16_t {
    Ordered = 0,
    Culled = 2,
    Resident = 3,
    Sensor = 12,
    Streaming = 4,
    Active = 20,
    Staged = 6,
    Occluded = 14,
    Sequenced = 8,
    Predicted = 9,
    Lost = 21,
    Reliable = 11,
    Duplicate = 24,
    Draining = 13,
    Unique = 15,
    Dynamic = 60,
    Late = 16,
    Closed = 17,
    Sleeping = 36,
    Stalled = 19,
    Shared = 80,
    None = 22,
    Clean = 44,
    Unreliable = 23
};
inline const char* toString(BatchState v) {
    switch (v) {
        case BatchState::Ordered: return "Ordered";
        case BatchState::Culled: return "Culled";
        case BatchState::Resident: return "Resident";
        case BatchState::Sensor: return "Sensor";
        case BatchState::Streaming: return "Streaming";
        case BatchState::Active: return "Active";
        case BatchState::Staged: return "Staged";
        case BatchState::Occluded: return "Occluded";
        case BatchState::Sequenced: return "Sequenced";
        case BatchState::Predicted: return "Predicted";
        case BatchState::Lost: return "Lost";
        case BatchState::Reliable: return "Reliable";
        case BatchState::Duplicate: return "Duplicate";
        case BatchState::Draining: return "Draining";
        case BatchState::Unique: return "Unique";
        case BatchState::Dynamic: return "Dynamic";
        case BatchState::Late: return "Late";
        case BatchState::Closed: return "Closed";
        case BatchState::Sleeping: return "Sleeping";
        case BatchState::Stalled: return "Stalled";
        case BatchState::Shared: return "Shared";
        case BatchState::None: return "None";
        case BatchState::Clean: return "Clean";
        case BatchState::Unreliable: return "Unreliable";
    }
    return "?";
}

// ChannelVecEx: 3-component vector helpers.
struct ChannelVecEx { float x, y, z; };
inline ChannelVecEx operator+(ChannelVecEx a, ChannelVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVecEx operator-(ChannelVecEx a, ChannelVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVecEx operator*(ChannelVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVecEx a, ChannelVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVecEx cross(ChannelVecEx a, ChannelVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVecEx a) { return std::sqrt(dot(a, a)); }
inline ChannelVecEx normalize(ChannelVecEx a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ChannelVecEx{0, 0, 0}; }
inline ChannelVecEx lerp(ChannelVecEx a, ChannelVecEx b, float t) { return a + (b - a) * t; }

inline uint32_t hashShardMix(const void* data, size_t n, uint32_t seed = 0xBEAFC474u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6600E357u; k = (k << 12) | (k >> 20); k *= 0xBA950A59u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x4904ADF2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6600E357u; t = (t << 12) | (t >> 20); t *= 0xBA950A59u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FenceVecLinear: 3-component vector helpers.
struct FenceVecLinear { float x, y, z; };
inline FenceVecLinear operator+(FenceVecLinear a, FenceVecLinear b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FenceVecLinear operator-(FenceVecLinear a, FenceVecLinear b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FenceVecLinear operator*(FenceVecLinear a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FenceVecLinear a, FenceVecLinear b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FenceVecLinear cross(FenceVecLinear a, FenceVecLinear b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FenceVecLinear a) { return std::sqrt(dot(a, a)); }
inline FenceVecLinear normalize(FenceVecLinear a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : FenceVecLinear{0, 0, 0}; }
inline FenceVecLinear lerp(FenceVecLinear a, FenceVecLinear b, float t) { return a + (b - a) * t; }

// InputRegistry: generation-counted resource handles for frame-graph passes.
struct HandleInputRegistry { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class InputRegistry {
public:
    HandleInputRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleInputRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleInputRegistry h) {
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

// IslandVec: 3-component vector helpers.
struct IslandVec { float x, y, z; };
inline IslandVec operator+(IslandVec a, IslandVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVec operator-(IslandVec a, IslandVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVec operator*(IslandVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVec a, IslandVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVec cross(IslandVec a, IslandVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVec a) { return std::sqrt(dot(a, a)); }
inline IslandVec normalize(IslandVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : IslandVec{0, 0, 0}; }
inline IslandVec lerp(IslandVec a, IslandVec b, float t) { return a + (b - a) * t; }

// FenceRegistryFast: generation-counted resource handles for frame-graph passes.
struct HandleFenceRegistryFast { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class FenceRegistryFast {
public:
    HandleFenceRegistryFast create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleFenceRegistryFast h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleFenceRegistryFast h) {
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
