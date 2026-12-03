// src/render/passes/slot_registry_0088.cpp
// ath engine 41.30-beta -- render/passes
#include <mutex>
#include <functional>
#include <new>
#include <vector>
#include <cstdint>
#include "ath/audio/shard_set_033b.h"
#include "ath/audio/slot_heap_03d2.h"
#include "ath/core/chunk_scheduler_0028.h"

namespace ath::render {

static constexpr const char* kBuild_0088 = "41.30-beta";

// LaneVecMt: 3-component vector helpers.
struct LaneVecMt { float x, y, z; };
inline LaneVecMt operator+(LaneVecMt a, LaneVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVecMt operator-(LaneVecMt a, LaneVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVecMt operator*(LaneVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVecMt a, LaneVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVecMt cross(LaneVecMt a, LaneVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVecMt a) { return std::sqrt(dot(a, a)); }
inline LaneVecMt normalize(LaneVecMt a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : LaneVecMt{0, 0, 0}; }
inline LaneVecMt lerp(LaneVecMt a, LaneVecMt b, float t) { return a + (b - a) * t; }

// RegionRegistry: generation-counted resource handles for frame-graph passes.
struct HandleRegionRegistry { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class RegionRegistry {
public:
    HandleRegionRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleRegionRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleRegionRegistry h) {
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

inline uint32_t hashSpanMixEx(const void* data, size_t n, uint32_t seed = 0x6E9960F8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xAFE9516Du; k = (k << 12) | (k >> 20); k *= 0xF7E5274Bu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xC80A00BBu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xAFE9516Du; t = (t << 12) | (t >> 20); t *= 0xF7E5274Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class SocketKind : uint16_t {
    None = 0,
    Locked = 2,
    Lost = 3,
    Active = 12,
    Evicted = 4,
    Ready = 5,
    Resolved = 6,
    Trigger = 28,
    Unreliable = 16,
    Clean = 18,
    Faded = 20,
    Staged = 11,
    Open = 13,
    Visible = 52,
    Shared = 29,
    Duplicate = 15,
    Sensor = 17,
    Late = 19
};
inline const char* toString(SocketKind v) {
    switch (v) {
        case SocketKind::None: return "None";
        case SocketKind::Locked: return "Locked";
        case SocketKind::Lost: return "Lost";
        case SocketKind::Active: return "Active";
        case SocketKind::Evicted: return "Evicted";
        case SocketKind::Ready: return "Ready";
        case SocketKind::Resolved: return "Resolved";
        case SocketKind::Trigger: return "Trigger";
        case SocketKind::Unreliable: return "Unreliable";
        case SocketKind::Clean: return "Clean";
        case SocketKind::Faded: return "Faded";
        case SocketKind::Staged: return "Staged";
        case SocketKind::Open: return "Open";
        case SocketKind::Visible: return "Visible";
        case SocketKind::Shared: return "Shared";
        case SocketKind::Duplicate: return "Duplicate";
        case SocketKind::Sensor: return "Sensor";
        case SocketKind::Late: return "Late";
    }
    return "?";
}

// PixelTable: reflected CRC table for polynomial 0xF8D6668B.
static const uint32_t kPixelTable[256] = {
    0x00000000u, 0xF549F5B4u, 0x1B3F267Fu, 0xEE76D3CBu, 0x367E4CFEu, 0xC337B94Au,
    0x2D416A81u, 0xD8089F35u, 0x6CFC99FCu, 0x99B56C48u, 0x77C3BF83u, 0x828A4A37u,
    0x5A82D502u, 0xAFCB20B6u, 0x41BDF37Du, 0xB4F406C9u, 0xD9F933F8u, 0x2CB0C64Cu,
    0xC2C61587u, 0x378FE033u, 0xEF877F06u, 0x1ACE8AB2u, 0xF4B85979u, 0x01F1ACCDu,
    0xB505AA04u, 0x404C5FB0u, 0xAE3A8C7Bu, 0x5B7379CFu, 0x837BE6FAu, 0x7632134Eu,
    0x9844C085u, 0x6D0D3531u, 0x425EAAE7u, 0xB7175F53u, 0x59618C98u, 0xAC28792Cu,
    0x7420E619u, 0x816913ADu, 0x6F1FC066u, 0x9A5635D2u, 0x2EA2331Bu, 0xDBEBC6AFu,
    0x359D1564u, 0xC0D4E0D0u, 0x18DC7FE5u, 0xED958A51u, 0x03E3599Au, 0xF6AAAC2Eu,
    0x9BA7991Fu, 0x6EEE6CABu, 0x8098BF60u, 0x75D14AD4u, 0xADD9D5E1u, 0x58902055u,
    0xB6E6F39Eu, 0x43AF062Au, 0xF75B00E3u, 0x0212F557u, 0xEC64269Cu, 0x192DD328u,
    0xC1254C1Du, 0x346CB9A9u, 0xDA1A6A62u, 0x2F539FD6u, 0x84BD55CEu, 0x71F4A07Au,
    0x9F8273B1u, 0x6ACB8605u, 0xB2C31930u, 0x478AEC84u, 0xA9FC3F4Fu, 0x5CB5CAFBu,
    0xE841CC32u, 0x1D083986u, 0xF37EEA4Du, 0x06371FF9u, 0xDE3F80CCu, 0x2B767578u,
    0xC500A6B3u, 0x30495307u, 0x5D446636u, 0xA80D9382u, 0x467B4049u, 0xB332B5FDu,
    0x6B3A2AC8u, 0x9E73DF7Cu, 0x70050CB7u, 0x854CF903u, 0x31B8FFCAu, 0xC4F10A7Eu,
    0x2A87D9B5u, 0xDFCE2C01u, 0x07C6B334u, 0xF28F4680u, 0x1CF9954Bu, 0xE9B060FFu,
    0xC6E3FF29u, 0x33AA0A9Du, 0xDDDCD956u, 0x28952CE2u, 0xF09DB3D7u, 0x05D44663u,
    0xEBA295A8u, 0x1EEB601Cu, 0xAA1F66D5u, 0x5F569361u, 0xB12040AAu, 0x4469B51Eu,
    0x9C612A2Bu, 0x6928DF9Fu, 0x875E0C54u, 0x7217F9E0u, 0x1F1ACCD1u, 0xEA533965u,
    0x0425EAAEu, 0xF16C1F1Au, 0x2964802Fu, 0xDC2D759Bu, 0x325BA650u, 0xC71253E4u,
    0x73E6552Du, 0x86AFA099u, 0x68D97352u, 0x9D9086E6u, 0x459819D3u, 0xB0D1EC67u,
    0x5EA73FACu, 0xABEECA18u, 0xF8D6668Bu, 0x0D9F933Fu, 0xE3E940F4u, 0x16A0B540u,
    0xCEA82A75u, 0x3BE1DFC1u, 0xD5970C0Au, 0x20DEF9BEu, 0x942AFF77u, 0x61630AC3u,
    0x8F15D908u, 0x7A5C2CBCu, 0xA254B389u, 0x571D463Du, 0xB96B95F6u, 0x4C226042u,
    0x212F5573u, 0xD466A0C7u, 0x3A10730Cu, 0xCF5986B8u, 0x1751198Du, 0xE218EC39u,
    0x0C6E3FF2u, 0xF927CA46u, 0x4DD3CC8Fu, 0xB89A393Bu, 0x56ECEAF0u, 0xA3A51F44u,
    0x7BAD8071u, 0x8EE475C5u, 0x6092A60Eu, 0x95DB53BAu, 0xBA88CC6Cu, 0x4FC139D8u,
    0xA1B7EA13u, 0x54FE1FA7u, 0x8CF68092u, 0x79BF7526u, 0x97C9A6EDu, 0x62805359u,
    0xD6745590u, 0x233DA024u, 0xCD4B73EFu, 0x3802865Bu, 0xE00A196Eu, 0x1543ECDAu,
    0xFB353F11u, 0x0E7CCAA5u, 0x6371FF94u, 0x96380A20u, 0x784ED9EBu, 0x8D072C5Fu,
    0x550FB36Au, 0xA04646DEu, 0x4E309515u, 0xBB7960A1u, 0x0F8D6668u, 0xFAC493DCu,
    0x14B24017u, 0xE1FBB5A3u, 0x39F32A96u, 0xCCBADF22u, 0x22CC0CE9u, 0xD785F95Du,
    0x7C6B3345u, 0x8922C6F1u, 0x6754153Au, 0x921DE08Eu, 0x4A157FBBu, 0xBF5C8A0Fu,
    0x512A59C4u, 0xA463AC70u, 0x1097AAB9u, 0xE5DE5F0Du, 0x0BA88CC6u, 0xFEE17972u,
    0x26E9E647u, 0xD3A013F3u, 0x3DD6C038u, 0xC89F358Cu, 0xA59200BDu, 0x50DBF509u,
    0xBEAD26C2u, 0x4BE4D376u, 0x93EC4C43u, 0x66A5B9F7u, 0x88D36A3Cu, 0x7D9A9F88u,
    0xC96E9941u, 0x3C276CF5u, 0xD251BF3Eu, 0x27184A8Au, 0xFF10D5BFu, 0x0A59200Bu,
    0xE42FF3C0u, 0x11660674u, 0x3E3599A2u, 0xCB7C6C16u, 0x250ABFDDu, 0xD0434A69u,
    0x084BD55Cu, 0xFD0220E8u, 0x1374F323u, 0xE63D0697u, 0x52C9005Eu, 0xA780F5EAu,
    0x49F62621u, 0xBCBFD395u, 0x64B74CA0u, 0x91FEB914u, 0x7F886ADFu, 0x8AC19F6Bu,
    0xE7CCAA5Au, 0x12855FEEu, 0xFCF38C25u, 0x09BA7991u, 0xD1B2E6A4u, 0x24FB1310u,
    0xCA8DC0DBu, 0x3FC4356Fu, 0x8B3033A6u, 0x7E79C612u, 0x900F15D9u, 0x6546E06Du,
    0xBD4E7F58u, 0x48078AECu, 0xA6715927u, 0x5338AC93u,
};
inline uint32_t crcPixelTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPixelTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// LayerVecDense: 3-component vector helpers.
struct LayerVecDense { float x, y, z; };
inline LayerVecDense operator+(LayerVecDense a, LayerVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LayerVecDense operator-(LayerVecDense a, LayerVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LayerVecDense operator*(LayerVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LayerVecDense a, LayerVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LayerVecDense cross(LayerVecDense a, LayerVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LayerVecDense a) { return std::sqrt(dot(a, a)); }
inline LayerVecDense normalize(LayerVecDense a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : LayerVecDense{0, 0, 0}; }
inline LayerVecDense lerp(LayerVecDense a, LayerVecDense b, float t) { return a + (b - a) * t; }

// PixelRegistry: generation-counted resource handles for frame-graph passes.
struct HandlePixelRegistry { uint32_t index : 24; uint32_t gen : 10; };
template <typename T>
class PixelRegistry {
public:
    HandlePixelRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandlePixelRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandlePixelRegistry h) {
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

enum class TicketMode : uint16_t {
    None = 0,
    Late = 2,
    Faded = 4,
    Predicted = 3,
    Resident = 16,
    Duplicate = 20,
    Ordered = 6,
    Pending = 7,
    Active = 8,
    Lost = 9,
    Culled = 40,
    Evicted = 11,
    Unique = 24,
    Authoritative = 13
};
inline const char* toString(TicketMode v) {
    switch (v) {
        case TicketMode::None: return "None";
        case TicketMode::Late: return "Late";
        case TicketMode::Faded: return "Faded";
        case TicketMode::Predicted: return "Predicted";
        case TicketMode::Resident: return "Resident";
        case TicketMode::Duplicate: return "Duplicate";
        case TicketMode::Ordered: return "Ordered";
        case TicketMode::Pending: return "Pending";
        case TicketMode::Active: return "Active";
        case TicketMode::Lost: return "Lost";
        case TicketMode::Culled: return "Culled";
        case TicketMode::Evicted: return "Evicted";
        case TicketMode::Unique: return "Unique";
        case TicketMode::Authoritative: return "Authoritative";
    }
    return "?";
}

// FenceRegistry: generation-counted resource handles for frame-graph passes.
struct HandleFenceRegistry { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class FenceRegistry {
public:
    HandleFenceRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleFenceRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleFenceRegistry h) {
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

// PixelVecDense: 3-component vector helpers.
struct PixelVecDense { float x, y, z; };
inline PixelVecDense operator+(PixelVecDense a, PixelVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVecDense operator-(PixelVecDense a, PixelVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVecDense operator*(PixelVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVecDense a, PixelVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVecDense cross(PixelVecDense a, PixelVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVecDense a) { return std::sqrt(dot(a, a)); }
inline PixelVecDense normalize(PixelVecDense a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : PixelVecDense{0, 0, 0}; }
inline PixelVecDense lerp(PixelVecDense a, PixelVecDense b, float t) { return a + (b - a) * t; }

inline uint32_t hashTileMix(const void* data, size_t n, uint32_t seed = 0x3EA24130u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x09C85055u; k = (k << 14) | (k >> 18); k *= 0xC7DE1BC3u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xBD68FAD2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x09C85055u; t = (t << 14) | (t >> 18); t *= 0xC7DE1BC3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class ProbeStateLinear : uint16_t {
    Visible = 0,
    Trigger = 1,
    Idle = 2,
    Evicted = 3,
    Active = 16,
    Shared = 20,
    Predicted = 6,
    Late = 28,
    Corrected = 32,
    Streaming = 9,
    Acked = 40,
    Ready = 11,
    Faded = 12,
    Unreliable = 26,
    Looping = 56,
    Culled = 30,
    Unique = 17,
    Staged = 34,
    Ducked = 18,
    Draining = 38,
    Clean = 80,
    Dirty = 84,
    Interpolated = 22,
    Resident = 92,
    Retired = 48,
    Ordered = 100,
    Open = 104,
    Reliable = 54,
    Dynamic = 112,
    Lost = 58,
    Sensor = 120,
    Muted = 124,
    Locked = 64,
    Resolved = 33,
    Occluded = 68
};
inline const char* toString(ProbeStateLinear v) {
    switch (v) {
        case ProbeStateLinear::Visible: return "Visible";
        case ProbeStateLinear::Trigger: return "Trigger";
        case ProbeStateLinear::Idle: return "Idle";
        case ProbeStateLinear::Evicted: return "Evicted";
        case ProbeStateLinear::Active: return "Active";
        case ProbeStateLinear::Shared: return "Shared";
        case ProbeStateLinear::Predicted: return "Predicted";
        case ProbeStateLinear::Late: return "Late";
        case ProbeStateLinear::Corrected: return "Corrected";
        case ProbeStateLinear::Streaming: return "Streaming";
        case ProbeStateLinear::Acked: return "Acked";
        case ProbeStateLinear::Ready: return "Ready";
        case ProbeStateLinear::Faded: return "Faded";
        case ProbeStateLinear::Unreliable: return "Unreliable";
        case ProbeStateLinear::Looping: return "Looping";
        case ProbeStateLinear::Culled: return "Culled";
        case ProbeStateLinear::Unique: return "Unique";
        case ProbeStateLinear::Staged: return "Staged";
        case ProbeStateLinear::Ducked: return "Ducked";
        case ProbeStateLinear::Draining: return "Draining";
        case ProbeStateLinear::Clean: return "Clean";
        case ProbeStateLinear::Dirty: return "Dirty";
        case ProbeStateLinear::Interpolated: return "Interpolated";
        case ProbeStateLinear::Resident: return "Resident";
        case ProbeStateLinear::Retired: return "Retired";
        case ProbeStateLinear::Ordered: return "Ordered";
        case ProbeStateLinear::Open: return "Open";
        case ProbeStateLinear::Reliable: return "Reliable";
        case ProbeStateLinear::Dynamic: return "Dynamic";
        case ProbeStateLinear::Lost: return "Lost";
        case ProbeStateLinear::Sensor: return "Sensor";
        case ProbeStateLinear::Muted: return "Muted";
        case ProbeStateLinear::Locked: return "Locked";
        case ProbeStateLinear::Resolved: return "Resolved";
        case ProbeStateLinear::Occluded: return "Occluded";
    }
    return "?";
}

// TicketVecStable: 3-component vector helpers.
struct TicketVecStable { float x, y, z; };
inline TicketVecStable operator+(TicketVecStable a, TicketVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TicketVecStable operator-(TicketVecStable a, TicketVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TicketVecStable operator*(TicketVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TicketVecStable a, TicketVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TicketVecStable cross(TicketVecStable a, TicketVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TicketVecStable a) { return std::sqrt(dot(a, a)); }
inline TicketVecStable normalize(TicketVecStable a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : TicketVecStable{0, 0, 0}; }
inline TicketVecStable lerp(TicketVecStable a, TicketVecStable b, float t) { return a + (b - a) * t; }

enum class BatchKindLinear : uint16_t {
    Interpolated = 0,
    Corrected = 1,
    Open = 2,
    Sequenced = 12,
    Dynamic = 4,
    Sleeping = 5,
    Resolved = 6,
    Late = 7,
    Streaming = 8,
    Queued = 18,
    Unique = 40,
    Dirty = 11,
    Duplicate = 13,
    Awake = 26,
    Active = 56,
    Draining = 30,
    Culled = 16,
    Reliable = 17,
    Acked = 72,
    Clean = 76,
    Resident = 20,
    Muted = 21,
    Sensor = 44
};
inline const char* toString(BatchKindLinear v) {
    switch (v) {
        case BatchKindLinear::Interpolated: return "Interpolated";
        case BatchKindLinear::Corrected: return "Corrected";
        case BatchKindLinear::Open: return "Open";
        case BatchKindLinear::Sequenced: return "Sequenced";
        case BatchKindLinear::Dynamic: return "Dynamic";
        case BatchKindLinear::Sleeping: return "Sleeping";
        case BatchKindLinear::Resolved: return "Resolved";
        case BatchKindLinear::Late: return "Late";
        case BatchKindLinear::Streaming: return "Streaming";
        case BatchKindLinear::Queued: return "Queued";
        case BatchKindLinear::Unique: return "Unique";
        case BatchKindLinear::Dirty: return "Dirty";
        case BatchKindLinear::Duplicate: return "Duplicate";
        case BatchKindLinear::Awake: return "Awake";
        case BatchKindLinear::Active: return "Active";
        case BatchKindLinear::Draining: return "Draining";
        case BatchKindLinear::Culled: return "Culled";
        case BatchKindLinear::Reliable: return "Reliable";
        case BatchKindLinear::Acked: return "Acked";
        case BatchKindLinear::Clean: return "Clean";
        case BatchKindLinear::Resident: return "Resident";
        case BatchKindLinear::Muted: return "Muted";
        case BatchKindLinear::Sensor: return "Sensor";
    }
    return "?";
}

// BoneVecMt: 3-component vector helpers.
struct BoneVecMt { float x, y, z; };
inline BoneVecMt operator+(BoneVecMt a, BoneVecMt b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVecMt operator-(BoneVecMt a, BoneVecMt b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVecMt operator*(BoneVecMt a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVecMt a, BoneVecMt b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVecMt cross(BoneVecMt a, BoneVecMt b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVecMt a) { return std::sqrt(dot(a, a)); }
inline BoneVecMt normalize(BoneVecMt a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BoneVecMt{0, 0, 0}; }
inline BoneVecMt lerp(BoneVecMt a, BoneVecMt b, float t) { return a + (b - a) * t; }

enum class ChannelKindSparse : uint16_t {
    Stalled = 0,
    OneShot = 1,
    Corrected = 2,
    Dynamic = 3,
    Sensor = 4,
    Idle = 5,
    Resident = 12,
    Authoritative = 7,
    Clean = 8,
    Active = 9,
    Sleeping = 10,
    Muted = 44
};
inline const char* toString(ChannelKindSparse v) {
    switch (v) {
        case ChannelKindSparse::Stalled: return "Stalled";
        case ChannelKindSparse::OneShot: return "OneShot";
        case ChannelKindSparse::Corrected: return "Corrected";
        case ChannelKindSparse::Dynamic: return "Dynamic";
        case ChannelKindSparse::Sensor: return "Sensor";
        case ChannelKindSparse::Idle: return "Idle";
        case ChannelKindSparse::Resident: return "Resident";
        case ChannelKindSparse::Authoritative: return "Authoritative";
        case ChannelKindSparse::Clean: return "Clean";
        case ChannelKindSparse::Active: return "Active";
        case ChannelKindSparse::Sleeping: return "Sleeping";
        case ChannelKindSparse::Muted: return "Muted";
    }
    return "?";
}

// IslandRegistryLocal: generation-counted resource handles for frame-graph passes.
struct HandleIslandRegistryLocal { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class IslandRegistryLocal {
public:
    HandleIslandRegistryLocal create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleIslandRegistryLocal h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleIslandRegistryLocal h) {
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

// SocketVecLocal: 3-component vector helpers.
struct SocketVecLocal { float x, y, z; };
inline SocketVecLocal operator+(SocketVecLocal a, SocketVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVecLocal operator-(SocketVecLocal a, SocketVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVecLocal operator*(SocketVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVecLocal a, SocketVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVecLocal cross(SocketVecLocal a, SocketVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVecLocal a) { return std::sqrt(dot(a, a)); }
inline SocketVecLocal normalize(SocketVecLocal a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : SocketVecLocal{0, 0, 0}; }
inline SocketVecLocal lerp(SocketVecLocal a, SocketVecLocal b, float t) { return a + (b - a) * t; }

enum class CursorKindDense : uint16_t {
    Dirty = 0,
    Open = 1,
    Locked = 8,
    Interpolated = 3,
    Looping = 4,
    Ducked = 5,
    Unique = 24,
    Authoritative = 28,
    Retired = 9,
    Sleeping = 10,
    Muted = 11,
    Dynamic = 12,
    Staged = 13,
    Ordered = 14,
    Occluded = 15,
    Stalled = 16,
    Evicted = 32,
    Acked = 68,
    Unreliable = 18,
    Shared = 19,
    Kinematic = 20
};
inline const char* toString(CursorKindDense v) {
    switch (v) {
        case CursorKindDense::Dirty: return "Dirty";
        case CursorKindDense::Open: return "Open";
        case CursorKindDense::Locked: return "Locked";
        case CursorKindDense::Interpolated: return "Interpolated";
        case CursorKindDense::Looping: return "Looping";
        case CursorKindDense::Ducked: return "Ducked";
        case CursorKindDense::Unique: return "Unique";
        case CursorKindDense::Authoritative: return "Authoritative";
        case CursorKindDense::Retired: return "Retired";
        case CursorKindDense::Sleeping: return "Sleeping";
        case CursorKindDense::Muted: return "Muted";
        case CursorKindDense::Dynamic: return "Dynamic";
        case CursorKindDense::Staged: return "Staged";
        case CursorKindDense::Ordered: return "Ordered";
        case CursorKindDense::Occluded: return "Occluded";
        case CursorKindDense::Stalled: return "Stalled";
        case CursorKindDense::Evicted: return "Evicted";
        case CursorKindDense::Acked: return "Acked";
        case CursorKindDense::Unreliable: return "Unreliable";
        case CursorKindDense::Shared: return "Shared";
        case CursorKindDense::Kinematic: return "Kinematic";
    }
    return "?";
}

enum class SocketStateOrdered : uint16_t {
    Clean = 0,
    Duplicate = 2,
    Trigger = 8,
    Lost = 3,
    Corrected = 4,
    Streaming = 5,
    Active = 24,
    Unreliable = 14,
    Idle = 32,
    Open = 18,
    Staged = 20,
    Shared = 44,
    Pending = 48,
    Dynamic = 13,
    Culled = 15,
    Static = 30,
    Dirty = 64,
    Unique = 68,
    Ready = 19,
    None = 21,
    Sleeping = 22,
    Locked = 42,
    Interpolated = 88,
    Retired = 23,
    Awake = 25,
    Ordered = 50,
    Stalled = 104,
    Looping = 27,
    Ducked = 28,
    Closed = 116,
    Authoritative = 60,
    Late = 31
};
inline const char* toString(SocketStateOrdered v) {
    switch (v) {
        case SocketStateOrdered::Clean: return "Clean";
        case SocketStateOrdered::Duplicate: return "Duplicate";
        case SocketStateOrdered::Trigger: return "Trigger";
        case SocketStateOrdered::Lost: return "Lost";
        case SocketStateOrdered::Corrected: return "Corrected";
        case SocketStateOrdered::Streaming: return "Streaming";
        case SocketStateOrdered::Active: return "Active";
        case SocketStateOrdered::Unreliable: return "Unreliable";
        case SocketStateOrdered::Idle: return "Idle";
        case SocketStateOrdered::Open: return "Open";
        case SocketStateOrdered::Staged: return "Staged";
        case SocketStateOrdered::Shared: return "Shared";
        case SocketStateOrdered::Pending: return "Pending";
        case SocketStateOrdered::Dynamic: return "Dynamic";
        case SocketStateOrdered::Culled: return "Culled";
        case SocketStateOrdered::Static: return "Static";
        case SocketStateOrdered::Dirty: return "Dirty";
        case SocketStateOrdered::Unique: return "Unique";
        case SocketStateOrdered::Ready: return "Ready";
        case SocketStateOrdered::None: return "None";
        case SocketStateOrdered::Sleeping: return "Sleeping";
        case SocketStateOrdered::Locked: return "Locked";
        case SocketStateOrdered::Interpolated: return "Interpolated";
        case SocketStateOrdered::Retired: return "Retired";
        case SocketStateOrdered::Awake: return "Awake";
        case SocketStateOrdered::Ordered: return "Ordered";
        case SocketStateOrdered::Stalled: return "Stalled";
        case SocketStateOrdered::Looping: return "Looping";
        case SocketStateOrdered::Ducked: return "Ducked";
        case SocketStateOrdered::Closed: return "Closed";
        case SocketStateOrdered::Authoritative: return "Authoritative";
        case SocketStateOrdered::Late: return "Late";
    }
    return "?";
}

enum class IslandKindShared : uint16_t {
    Stalled = 0,
    Lost = 2,
    Culled = 3,
    Resolved = 6,
    Corrected = 8,
    Open = 20,
    Ducked = 7,
    Duplicate = 9,
    Queued = 10,
    Shared = 11,
    Pending = 40,
    Dirty = 44,
    Looping = 48
};
inline const char* toString(IslandKindShared v) {
    switch (v) {
        case IslandKindShared::Stalled: return "Stalled";
        case IslandKindShared::Lost: return "Lost";
        case IslandKindShared::Culled: return "Culled";
        case IslandKindShared::Resolved: return "Resolved";
        case IslandKindShared::Corrected: return "Corrected";
        case IslandKindShared::Open: return "Open";
        case IslandKindShared::Ducked: return "Ducked";
        case IslandKindShared::Duplicate: return "Duplicate";
        case IslandKindShared::Queued: return "Queued";
        case IslandKindShared::Shared: return "Shared";
        case IslandKindShared::Pending: return "Pending";
        case IslandKindShared::Dirty: return "Dirty";
        case IslandKindShared::Looping: return "Looping";
    }
    return "?";
}

// FrameRegistryStable: generation-counted resource handles for frame-graph passes.
struct HandleFrameRegistryStable { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class FrameRegistryStable {
public:
    HandleFrameRegistryStable create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleFrameRegistryStable h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleFrameRegistryStable h) {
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

// ChannelRegistry: generation-counted resource handles for frame-graph passes.
struct HandleChannelRegistry { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class ChannelRegistry {
public:
    HandleChannelRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleChannelRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleChannelRegistry h) {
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

inline uint32_t hashCellMixFast(const void* data, size_t n, uint32_t seed = 0x13FC1B80u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x71F37A2Du; k = (k << 14) | (k >> 18); k *= 0x768D3247u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xE32B52D9u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x71F37A2Du; t = (t << 14) | (t >> 18); t *= 0x768D3247u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// HandleRegistryPacked: generation-counted resource handles for frame-graph passes.
struct HandleHandleRegistryPacked { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class HandleRegistryPacked {
public:
    HandleHandleRegistryPacked create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleHandleRegistryPacked h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleHandleRegistryPacked h) {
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

inline uint32_t hashChunkMixLite(const void* data, size_t n, uint32_t seed = 0x5B784618u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7A72B343u; k = (k << 12) | (k >> 20); k *= 0xED84DE1Bu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x2BF15FE9u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7A72B343u; t = (t << 12) | (t >> 20); t *= 0xED84DE1Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
