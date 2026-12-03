// src/render/shaders/entry_store_00b7.cpp
// ath engine 41.30-beta -- render/shaders
#include <mutex>
#include <utility>
#include <condition_variable>
#include <cstdint>
#include <memory>
#include <string>
#include <cstdlib>
#include "ath/net/channel_tree_0e87.h"

namespace ath::render {

static constexpr const char* kBuild_00b7 = "41.30-beta";

inline uint32_t hashFrameMix(const void* data, size_t n, uint32_t seed = 0x300F3E7Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDFCC3461u; k = (k << 15) | (k >> 17); k *= 0x1A34A58Fu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x41D16D8Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDFCC3461u; t = (t << 15) | (t >> 17); t *= 0x1A34A58Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class SocketModePacked : uint16_t {
    Closed = 0,
    Queued = 2,
    Locked = 8,
    Streaming = 3,
    Faded = 9,
    None = 5,
    Ready = 12,
    Resolved = 14,
    Awake = 32,
    Shared = 36,
    Occluded = 40,
    Stalled = 11
};
inline const char* toString(SocketModePacked v) {
    switch (v) {
        case SocketModePacked::Closed: return "Closed";
        case SocketModePacked::Queued: return "Queued";
        case SocketModePacked::Locked: return "Locked";
        case SocketModePacked::Streaming: return "Streaming";
        case SocketModePacked::Faded: return "Faded";
        case SocketModePacked::None: return "None";
        case SocketModePacked::Ready: return "Ready";
        case SocketModePacked::Resolved: return "Resolved";
        case SocketModePacked::Awake: return "Awake";
        case SocketModePacked::Shared: return "Shared";
        case SocketModePacked::Occluded: return "Occluded";
        case SocketModePacked::Stalled: return "Stalled";
    }
    return "?";
}

// CursorVec: 3-component vector helpers.
struct CursorVec { float x, y, z; };
inline CursorVec operator+(CursorVec a, CursorVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVec operator-(CursorVec a, CursorVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVec operator*(CursorVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVec a, CursorVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVec cross(CursorVec a, CursorVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVec a) { return std::sqrt(dot(a, a)); }
inline CursorVec normalize(CursorVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : CursorVec{0, 0, 0}; }
inline CursorVec lerp(CursorVec a, CursorVec b, float t) { return a + (b - a) * t; }

// EntryTableLinear: reflected CRC table for polynomial 0x90214185.
static const uint32_t kEntryTableLinear[256] = {
    0x00000000u, 0x85C4A43Cu, 0x2BCBCB73u, 0xAE0F6F4Fu, 0x579796E6u, 0xD25332DAu,
    0x7C5C5D95u, 0xF998F9A9u, 0xAF2F2DCCu, 0x2AEB89F0u, 0x84E4E6BFu, 0x01204283u,
    0xF8B8BB2Au, 0x7D7C1F16u, 0xD3737059u, 0x56B7D465u, 0x7E1CD893u, 0xFBD87CAFu,
    0x55D713E0u, 0xD013B7DCu, 0x298B4E75u, 0xAC4FEA49u, 0x02408506u, 0x8784213Au,
    0xD133F55Fu, 0x54F75163u, 0xFAF83E2Cu, 0x7F3C9A10u, 0x86A463B9u, 0x0360C785u,
    0xAD6FA8CAu, 0x28AB0CF6u, 0xFC39B126u, 0x79FD151Au, 0xD7F27A55u, 0x5236DE69u,
    0xABAE27C0u, 0x2E6A83FCu, 0x8065ECB3u, 0x05A1488Fu, 0x53169CEAu, 0xD6D238D6u,
    0x78DD5799u, 0xFD19F3A5u, 0x04810A0Cu, 0x8145AE30u, 0x2F4AC17Fu, 0xAA8E6543u,
    0x822569B5u, 0x07E1CD89u, 0xA9EEA2C6u, 0x2C2A06FAu, 0xD5B2FF53u, 0x50765B6Fu,
    0xFE793420u, 0x7BBD901Cu, 0x2D0A4479u, 0xA8CEE045u, 0x06C18F0Au, 0x83052B36u,
    0x7A9DD29Fu, 0xFF5976A3u, 0x515619ECu, 0xD492BDD0u, 0xD831E147u, 0x5DF5457Bu,
    0xF3FA2A34u, 0x763E8E08u, 0x8FA677A1u, 0x0A62D39Du, 0xA46DBCD2u, 0x21A918EEu,
    0x771ECC8Bu, 0xF2DA68B7u, 0x5CD507F8u, 0xD911A3C4u, 0x20895A6Du, 0xA54DFE51u,
    0x0B42911Eu, 0x8E863522u, 0xA62D39D4u, 0x23E99DE8u, 0x8DE6F2A7u, 0x0822569Bu,
    0xF1BAAF32u, 0x747E0B0Eu, 0xDA716441u, 0x5FB5C07Du, 0x09021418u, 0x8CC6B024u,
    0x22C9DF6Bu, 0xA70D7B57u, 0x5E9582FEu, 0xDB5126C2u, 0x755E498Du, 0xF09AEDB1u,
    0x24085061u, 0xA1CCF45Du, 0x0FC39B12u, 0x8A073F2Eu, 0x739FC687u, 0xF65B62BBu,
    0x58540DF4u, 0xDD90A9C8u, 0x8B277DADu, 0x0EE3D991u, 0xA0ECB6DEu, 0x252812E2u,
    0xDCB0EB4Bu, 0x59744F77u, 0xF77B2038u, 0x72BF8404u, 0x5A1488F2u, 0xDFD02CCEu,
    0x71DF4381u, 0xF41BE7BDu, 0x0D831E14u, 0x8847BA28u, 0x2648D567u, 0xA38C715Bu,
    0xF53BA53Eu, 0x70FF0102u, 0xDEF06E4Du, 0x5B34CA71u, 0xA2AC33D8u, 0x276897E4u,
    0x8967F8ABu, 0x0CA35C97u, 0x90214185u, 0x15E5E5B9u, 0xBBEA8AF6u, 0x3E2E2ECAu,
    0xC7B6D763u, 0x4272735Fu, 0xEC7D1C10u, 0x69B9B82Cu, 0x3F0E6C49u, 0xBACAC875u,
    0x14C5A73Au, 0x91010306u, 0x6899FAAFu, 0xED5D5E93u, 0x435231DCu, 0xC69695E0u,
    0xEE3D9916u, 0x6BF93D2Au, 0xC5F65265u, 0x4032F659u, 0xB9AA0FF0u, 0x3C6EABCCu,
    0x9261C483u, 0x17A560BFu, 0x4112B4DAu, 0xC4D610E6u, 0x6AD97FA9u, 0xEF1DDB95u,
    0x1685223Cu, 0x93418600u, 0x3D4EE94Fu, 0xB88A4D73u, 0x6C18F0A3u, 0xE9DC549Fu,
    0x47D33BD0u, 0xC2179FECu, 0x3B8F6645u, 0xBE4BC279u, 0x1044AD36u, 0x9580090Au,
    0xC337DD6Fu, 0x46F37953u, 0xE8FC161Cu, 0x6D38B220u, 0x94A04B89u, 0x1164EFB5u,
    0xBF6B80FAu, 0x3AAF24C6u, 0x12042830u, 0x97C08C0Cu, 0x39CFE343u, 0xBC0B477Fu,
    0x4593BED6u, 0xC0571AEAu, 0x6E5875A5u, 0xEB9CD199u, 0xBD2B05FCu, 0x38EFA1C0u,
    0x96E0CE8Fu, 0x13246AB3u, 0xEABC931Au, 0x6F783726u, 0xC1775869u, 0x44B3FC55u,
    0x4810A0C2u, 0xCDD404FEu, 0x63DB6BB1u, 0xE61FCF8Du, 0x1F873624u, 0x9A439218u,
    0x344CFD57u, 0xB188596Bu, 0xE73F8D0Eu, 0x62FB2932u, 0xCCF4467Du, 0x4930E241u,
    0xB0A81BE8u, 0x356CBFD4u, 0x9B63D09Bu, 0x1EA774A7u, 0x360C7851u, 0xB3C8DC6Du,
    0x1DC7B322u, 0x9803171Eu, 0x619BEEB7u, 0xE45F4A8Bu, 0x4A5025C4u, 0xCF9481F8u,
    0x9923559Du, 0x1CE7F1A1u, 0xB2E89EEEu, 0x372C3AD2u, 0xCEB4C37Bu, 0x4B706747u,
    0xE57F0808u, 0x60BBAC34u, 0xB42911E4u, 0x31EDB5D8u, 0x9FE2DA97u, 0x1A267EABu,
    0xE3BE8702u, 0x667A233Eu, 0xC8754C71u, 0x4DB1E84Du, 0x1B063C28u, 0x9EC29814u,
    0x30CDF75Bu, 0xB5095367u, 0x4C91AACEu, 0xC9550EF2u, 0x675A61BDu, 0xE29EC581u,
    0xCA35C977u, 0x4FF16D4Bu, 0xE1FE0204u, 0x643AA638u, 0x9DA25F91u, 0x1866FBADu,
    0xB66994E2u, 0x33AD30DEu, 0x651AE4BBu, 0xE0DE4087u, 0x4ED12FC8u, 0xCB158BF4u,
    0x328D725Du, 0xB749D661u, 0x1946B92Eu, 0x9C821D12u,
};
inline uint32_t crcEntryTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEntryTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TokenVec: 3-component vector helpers.
struct TokenVec { float x, y, z; };
inline TokenVec operator+(TokenVec a, TokenVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TokenVec operator-(TokenVec a, TokenVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TokenVec operator*(TokenVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TokenVec a, TokenVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TokenVec cross(TokenVec a, TokenVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TokenVec a) { return std::sqrt(dot(a, a)); }
inline TokenVec normalize(TokenVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : TokenVec{0, 0, 0}; }
inline TokenVec lerp(TokenVec a, TokenVec b, float t) { return a + (b - a) * t; }

// LaneVec: 3-component vector helpers.
struct LaneVec { float x, y, z; };
inline LaneVec operator+(LaneVec a, LaneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVec operator-(LaneVec a, LaneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVec operator*(LaneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVec a, LaneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVec cross(LaneVec a, LaneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVec a) { return std::sqrt(dot(a, a)); }
inline LaneVec normalize(LaneVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : LaneVec{0, 0, 0}; }
inline LaneVec lerp(LaneVec a, LaneVec b, float t) { return a + (b - a) * t; }

enum class VoiceStateLocal : uint16_t {
    Lost = 0,
    Faded = 1,
    Shared = 2,
    Late = 6,
    Staged = 16,
    Resident = 5,
    Active = 7,
    Culled = 14,
    Interpolated = 8,
    Kinematic = 9,
    Streaming = 10,
    Ready = 11,
    Resolved = 12,
    Awake = 13,
    Duplicate = 56,
    Unreliable = 15,
    Authoritative = 32,
    Queued = 17,
    Open = 18,
    Dynamic = 76,
    None = 40,
    OneShot = 21,
    Visible = 22,
    Corrected = 46,
    Predicted = 48,
    Muted = 100,
    Evicted = 26,
    Stalled = 27,
    Ordered = 28
};
inline const char* toString(VoiceStateLocal v) {
    switch (v) {
        case VoiceStateLocal::Lost: return "Lost";
        case VoiceStateLocal::Faded: return "Faded";
        case VoiceStateLocal::Shared: return "Shared";
        case VoiceStateLocal::Late: return "Late";
        case VoiceStateLocal::Staged: return "Staged";
        case VoiceStateLocal::Resident: return "Resident";
        case VoiceStateLocal::Active: return "Active";
        case VoiceStateLocal::Culled: return "Culled";
        case VoiceStateLocal::Interpolated: return "Interpolated";
        case VoiceStateLocal::Kinematic: return "Kinematic";
        case VoiceStateLocal::Streaming: return "Streaming";
        case VoiceStateLocal::Ready: return "Ready";
        case VoiceStateLocal::Resolved: return "Resolved";
        case VoiceStateLocal::Awake: return "Awake";
        case VoiceStateLocal::Duplicate: return "Duplicate";
        case VoiceStateLocal::Unreliable: return "Unreliable";
        case VoiceStateLocal::Authoritative: return "Authoritative";
        case VoiceStateLocal::Queued: return "Queued";
        case VoiceStateLocal::Open: return "Open";
        case VoiceStateLocal::Dynamic: return "Dynamic";
        case VoiceStateLocal::None: return "None";
        case VoiceStateLocal::OneShot: return "OneShot";
        case VoiceStateLocal::Visible: return "Visible";
        case VoiceStateLocal::Corrected: return "Corrected";
        case VoiceStateLocal::Predicted: return "Predicted";
        case VoiceStateLocal::Muted: return "Muted";
        case VoiceStateLocal::Evicted: return "Evicted";
        case VoiceStateLocal::Stalled: return "Stalled";
        case VoiceStateLocal::Ordered: return "Ordered";
    }
    return "?";
}

// LaneRegistryDense: generation-counted resource handles for frame-graph passes.
struct HandleLaneRegistryDense { uint32_t index : 24; uint32_t gen : 10; };
template <typename T>
class LaneRegistryDense {
public:
    HandleLaneRegistryDense create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleLaneRegistryDense h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleLaneRegistryDense h) {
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

inline uint32_t hashContactMix(const void* data, size_t n, uint32_t seed = 0xC0CB274Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x040918BFu; k = (k << 13) | (k >> 19); k *= 0xF4BAE5EDu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xDD028C1Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x040918BFu; t = (t << 13) | (t >> 19); t *= 0xF4BAE5EDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CellRegistry: generation-counted resource handles for frame-graph passes.
struct HandleCellRegistry { uint32_t index : 20; uint32_t gen : 10; };
template <typename T>
class CellRegistry {
public:
    HandleCellRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleCellRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleCellRegistry h) {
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

enum class ShardKind : uint16_t {
    Muted = 0,
    Shared = 1,
    Late = 2,
    Reliable = 3,
    Locked = 8,
    Ordered = 20,
    Draining = 6,
    Resident = 14,
    Unreliable = 16,
    Lost = 9,
    Kinematic = 10,
    Idle = 44,
    Evicted = 48,
    Open = 26,
    Sensor = 56,
    OneShot = 60,
    Sleeping = 64,
    Occluded = 17,
    Ducked = 36,
    Ready = 76,
    Dynamic = 40,
    Corrected = 21,
    None = 22,
    Streaming = 92,
    Visible = 24,
    Faded = 50,
    Clean = 104,
    Pending = 27,
    Culled = 57,
    Authoritative = 116
};
inline const char* toString(ShardKind v) {
    switch (v) {
        case ShardKind::Muted: return "Muted";
        case ShardKind::Shared: return "Shared";
        case ShardKind::Late: return "Late";
        case ShardKind::Reliable: return "Reliable";
        case ShardKind::Locked: return "Locked";
        case ShardKind::Ordered: return "Ordered";
        case ShardKind::Draining: return "Draining";
        case ShardKind::Resident: return "Resident";
        case ShardKind::Unreliable: return "Unreliable";
        case ShardKind::Lost: return "Lost";
        case ShardKind::Kinematic: return "Kinematic";
        case ShardKind::Idle: return "Idle";
        case ShardKind::Evicted: return "Evicted";
        case ShardKind::Open: return "Open";
        case ShardKind::Sensor: return "Sensor";
        case ShardKind::OneShot: return "OneShot";
        case ShardKind::Sleeping: return "Sleeping";
        case ShardKind::Occluded: return "Occluded";
        case ShardKind::Ducked: return "Ducked";
        case ShardKind::Ready: return "Ready";
        case ShardKind::Dynamic: return "Dynamic";
        case ShardKind::Corrected: return "Corrected";
        case ShardKind::None: return "None";
        case ShardKind::Streaming: return "Streaming";
        case ShardKind::Visible: return "Visible";
        case ShardKind::Faded: return "Faded";
        case ShardKind::Clean: return "Clean";
        case ShardKind::Pending: return "Pending";
        case ShardKind::Culled: return "Culled";
        case ShardKind::Authoritative: return "Authoritative";
    }
    return "?";
}

// IslandVecPacked: 3-component vector helpers.
struct IslandVecPacked { float x, y, z; };
inline IslandVecPacked operator+(IslandVecPacked a, IslandVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVecPacked operator-(IslandVecPacked a, IslandVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVecPacked operator*(IslandVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVecPacked a, IslandVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVecPacked cross(IslandVecPacked a, IslandVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVecPacked a) { return std::sqrt(dot(a, a)); }
inline IslandVecPacked normalize(IslandVecPacked a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : IslandVecPacked{0, 0, 0}; }
inline IslandVecPacked lerp(IslandVecPacked a, IslandVecPacked b, float t) { return a + (b - a) * t; }

// EntryRegistryOrdered: generation-counted resource handles for frame-graph passes.
struct HandleEntryRegistryOrdered { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class EntryRegistryOrdered {
public:
    HandleEntryRegistryOrdered create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleEntryRegistryOrdered h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleEntryRegistryOrdered h) {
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

enum class ProbeStateShared : uint16_t {
    Clean = 0,
    Draining = 2,
    Evicted = 8,
    Late = 3,
    Active = 9,
    Retired = 10,
    Locked = 6,
    Faded = 7,
    Trigger = 11,
    OneShot = 18,
    Visible = 12,
    Lost = 22,
    Duplicate = 24,
    Closed = 13,
    Predicted = 14,
    Ready = 15,
    Sequenced = 32,
    Unreliable = 17,
    Acked = 72,
    Unique = 76,
    Idle = 80,
    Sleeping = 21,
    Authoritative = 44,
    Awake = 23,
    Muted = 96,
    Looping = 25,
    None = 104,
    Reliable = 27,
    Resolved = 28,
    Static = 58,
    Sensor = 30,
    Open = 31,
    Queued = 128,
    Kinematic = 132,
    Ducked = 68
};
inline const char* toString(ProbeStateShared v) {
    switch (v) {
        case ProbeStateShared::Clean: return "Clean";
        case ProbeStateShared::Draining: return "Draining";
        case ProbeStateShared::Evicted: return "Evicted";
        case ProbeStateShared::Late: return "Late";
        case ProbeStateShared::Active: return "Active";
        case ProbeStateShared::Retired: return "Retired";
        case ProbeStateShared::Locked: return "Locked";
        case ProbeStateShared::Faded: return "Faded";
        case ProbeStateShared::Trigger: return "Trigger";
        case ProbeStateShared::OneShot: return "OneShot";
        case ProbeStateShared::Visible: return "Visible";
        case ProbeStateShared::Lost: return "Lost";
        case ProbeStateShared::Duplicate: return "Duplicate";
        case ProbeStateShared::Closed: return "Closed";
        case ProbeStateShared::Predicted: return "Predicted";
        case ProbeStateShared::Ready: return "Ready";
        case ProbeStateShared::Sequenced: return "Sequenced";
        case ProbeStateShared::Unreliable: return "Unreliable";
        case ProbeStateShared::Acked: return "Acked";
        case ProbeStateShared::Unique: return "Unique";
        case ProbeStateShared::Idle: return "Idle";
        case ProbeStateShared::Sleeping: return "Sleeping";
        case ProbeStateShared::Authoritative: return "Authoritative";
        case ProbeStateShared::Awake: return "Awake";
        case ProbeStateShared::Muted: return "Muted";
        case ProbeStateShared::Looping: return "Looping";
        case ProbeStateShared::None: return "None";
        case ProbeStateShared::Reliable: return "Reliable";
        case ProbeStateShared::Resolved: return "Resolved";
        case ProbeStateShared::Static: return "Static";
        case ProbeStateShared::Sensor: return "Sensor";
        case ProbeStateShared::Open: return "Open";
        case ProbeStateShared::Queued: return "Queued";
        case ProbeStateShared::Kinematic: return "Kinematic";
        case ProbeStateShared::Ducked: return "Ducked";
    }
    return "?";
}

// EpochRegistry: generation-counted resource handles for frame-graph passes.
struct HandleEpochRegistry { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class EpochRegistry {
public:
    HandleEpochRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleEpochRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleEpochRegistry h) {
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

// FrameSinkDense: ring of formatted log records; oldest overwritten when full.
class FrameSinkDense {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashSlotMix(const void* data, size_t n, uint32_t seed = 0x2055165Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2AAFAF6Bu; k = (k << 12) | (k >> 20); k *= 0xCBDE254Fu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xC4C0FFBDu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2AAFAF6Bu; t = (t << 12) | (t >> 20); t *= 0xCBDE254Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FenceTablePacked: reflected CRC table for polynomial 0x2A4DB673.
static const uint32_t kFenceTablePacked[256] = {
    0x00000000u, 0x27CE1BF3u, 0x1B075B01u, 0x3CC940F2u, 0x360EB602u, 0x11C0ADF1u,
    0x2D09ED03u, 0x0AC7F6F0u, 0x388600E3u, 0x1F481B10u, 0x23815BE2u, 0x044F4011u,
    0x0E88B6E1u, 0x2946AD12u, 0x158FEDE0u, 0x3241F613u, 0x25976D21u, 0x025976D2u,
    0x3E903620u, 0x195E2DD3u, 0x1399DB23u, 0x3457C0D0u, 0x089E8022u, 0x2F509BD1u,
    0x1D116DC2u, 0x3ADF7631u, 0x061636C3u, 0x21D82D30u, 0x2B1FDBC0u, 0x0CD1C033u,
    0x301880C1u, 0x17D69B32u, 0x1FB5B6A5u, 0x387BAD56u, 0x04B2EDA4u, 0x237CF657u,
    0x29BB00A7u, 0x0E751B54u, 0x32BC5BA6u, 0x15724055u, 0x2733B646u, 0x00FDADB5u,
    0x3C34ED47u, 0x1BFAF6B4u, 0x113D0044u, 0x36F31BB7u, 0x0A3A5B45u, 0x2DF440B6u,
    0x3A22DB84u, 0x1DECC077u, 0x21258085u, 0x06EB9B76u, 0x0C2C6D86u, 0x2BE27675u,
    0x172B3687u, 0x30E52D74u, 0x02A4DB67u, 0x256AC094u, 0x19A38066u, 0x3E6D9B95u,
    0x34AA6D65u, 0x13647696u, 0x2FAD3664u, 0x08632D97u, 0x3F6B6D4Au, 0x18A576B9u,
    0x246C364Bu, 0x03A22DB8u, 0x0965DB48u, 0x2EABC0BBu, 0x12628049u, 0x35AC9BBAu,
    0x07ED6DA9u, 0x2023765Au, 0x1CEA36A8u, 0x3B242D5Bu, 0x31E3DBABu, 0x162DC058u,
    0x2AE480AAu, 0x0D2A9B59u, 0x1AFC006Bu, 0x3D321B98u, 0x01FB5B6Au, 0x26354099u,
    0x2CF2B669u, 0x0B3CAD9Au, 0x37F5ED68u, 0x103BF69Bu, 0x227A0088u, 0x05B41B7Bu,
    0x397D5B89u, 0x1EB3407Au, 0x1474B68Au, 0x33BAAD79u, 0x0F73ED8Bu, 0x28BDF678u,
    0x20DEDBEFu, 0x0710C01Cu, 0x3BD980EEu, 0x1C179B1Du, 0x16D06DEDu, 0x311E761Eu,
    0x0DD736ECu, 0x2A192D1Fu, 0x1858DB0Cu, 0x3F96C0FFu, 0x035F800Du, 0x24919BFEu,
    0x2E566D0Eu, 0x099876FDu, 0x3551360Fu, 0x129F2DFCu, 0x0549B6CEu, 0x2287AD3Du,
    0x1E4EEDCFu, 0x3980F63Cu, 0x334700CCu, 0x14891B3Fu, 0x28405BCDu, 0x0F8E403Eu,
    0x3DCFB62Du, 0x1A01ADDEu, 0x26C8ED2Cu, 0x0106F6DFu, 0x0BC1002Fu, 0x2C0F1BDCu,
    0x10C65B2Eu, 0x370840DDu, 0x2A4DB673u, 0x0D83AD80u, 0x314AED72u, 0x1684F681u,
    0x1C430071u, 0x3B8D1B82u, 0x07445B70u, 0x208A4083u, 0x12CBB690u, 0x3505AD63u,
    0x09CCED91u, 0x2E02F662u, 0x24C50092u, 0x030B1B61u, 0x3FC25B93u, 0x180C4060u,
    0x0FDADB52u, 0x2814C0A1u, 0x14DD8053u, 0x33139BA0u, 0x39D46D50u, 0x1E1A76A3u,
    0x22D33651u, 0x051D2DA2u, 0x375CDBB1u, 0x1092C042u, 0x2C5B80B0u, 0x0B959B43u,
    0x01526DB3u, 0x269C7640u, 0x1A5536B2u, 0x3D9B2D41u, 0x35F800D6u, 0x12361B25u,
    0x2EFF5BD7u, 0x09314024u, 0x03F6B6D4u, 0x2438AD27u, 0x18F1EDD5u, 0x3F3FF626u,
    0x0D7E0035u, 0x2AB01BC6u, 0x16795B34u, 0x31B740C7u, 0x3B70B637u, 0x1CBEADC4u,
    0x2077ED36u, 0x07B9F6C5u, 0x106F6DF7u, 0x37A17604u, 0x0B6836F6u, 0x2CA62D05u,
    0x2661DBF5u, 0x01AFC006u, 0x3D6680F4u, 0x1AA89B07u, 0x28E96D14u, 0x0F2776E7u,
    0x33EE3615u, 0x14202DE6u, 0x1EE7DB16u, 0x3929C0E5u, 0x05E08017u, 0x222E9BE4u,
    0x1526DB39u, 0x32E8C0CAu, 0x0E218038u, 0x29EF9BCBu, 0x23286D3Bu, 0x04E676C8u,
    0x382F363Au, 0x1FE12DC9u, 0x2DA0DBDAu, 0x0A6EC029u, 0x36A780DBu, 0x11699B28u,
    0x1BAE6DD8u, 0x3C60762Bu, 0x00A936D9u, 0x27672D2Au, 0x30B1B618u, 0x177FADEBu,
    0x2BB6ED19u, 0x0C78F6EAu, 0x06BF001Au, 0x21711BE9u, 0x1DB85B1Bu, 0x3A7640E8u,
    0x0837B6FBu, 0x2FF9AD08u, 0x1330EDFAu, 0x34FEF609u, 0x3E3900F9u, 0x19F71B0Au,
    0x253E5BF8u, 0x02F0400Bu, 0x0A936D9Cu, 0x2D5D766Fu, 0x1194369Du, 0x365A2D6Eu,
    0x3C9DDB9Eu, 0x1B53C06Du, 0x279A809Fu, 0x00549B6Cu, 0x32156D7Fu, 0x15DB768Cu,
    0x2912367Eu, 0x0EDC2D8Du, 0x041BDB7Du, 0x23D5C08Eu, 0x1F1C807Cu, 0x38D29B8Fu,
    0x2F0400BDu, 0x08CA1B4Eu, 0x34035BBCu, 0x13CD404Fu, 0x190AB6BFu, 0x3EC4AD4Cu,
    0x020DEDBEu, 0x25C3F64Du, 0x1782005Eu, 0x304C1BADu, 0x0C855B5Fu, 0x2B4B40ACu,
    0x218CB65Cu, 0x0642ADAFu, 0x3A8BED5Du, 0x1D45F6AEu,
};
inline uint32_t crcFenceTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// SocketTable: reflected CRC table for polynomial 0x9270309D.
static const uint32_t kSocketTable[256] = {
    0x00000000u, 0x6A5AB54Eu, 0xD4B56A9Cu, 0xBEEFDFD2u, 0x8D8AB403u, 0xE7D0014Du,
    0x593FDE9Fu, 0x33656BD1u, 0x3FF5093Du, 0x55AFBC73u, 0xEB4063A1u, 0x811AD6EFu,
    0xB27FBD3Eu, 0xD8250870u, 0x66CAD7A2u, 0x0C9062ECu, 0x7FEA127Au, 0x15B0A734u,
    0xAB5F78E6u, 0xC105CDA8u, 0xF260A679u, 0x983A1337u, 0x26D5CCE5u, 0x4C8F79ABu,
    0x401F1B47u, 0x2A45AE09u, 0x94AA71DBu, 0xFEF0C495u, 0xCD95AF44u, 0xA7CF1A0Au,
    0x1920C5D8u, 0x737A7096u, 0xFFD424F4u, 0x958E91BAu, 0x2B614E68u, 0x413BFB26u,
    0x725E90F7u, 0x180425B9u, 0xA6EBFA6Bu, 0xCCB14F25u, 0xC0212DC9u, 0xAA7B9887u,
    0x14944755u, 0x7ECEF21Bu, 0x4DAB99CAu, 0x27F12C84u, 0x991EF356u, 0xF3444618u,
    0x803E368Eu, 0xEA6483C0u, 0x548B5C12u, 0x3ED1E95Cu, 0x0DB4828Du, 0x67EE37C3u,
    0xD901E811u, 0xB35B5D5Fu, 0xBFCB3FB3u, 0xD5918AFDu, 0x6B7E552Fu, 0x0124E061u,
    0x32418BB0u, 0x581B3EFEu, 0xE6F4E12Cu, 0x8CAE5462u, 0xDB4828D3u, 0xB1129D9Du,
    0x0FFD424Fu, 0x65A7F701u, 0x56C29CD0u, 0x3C98299Eu, 0x8277F64Cu, 0xE82D4302u,
    0xE4BD21EEu, 0x8EE794A0u, 0x30084B72u, 0x5A52FE3Cu, 0x693795EDu, 0x036D20A3u,
    0xBD82FF71u, 0xD7D84A3Fu, 0xA4A23AA9u, 0xCEF88FE7u, 0x70175035u, 0x1A4DE57Bu,
    0x29288EAAu, 0x43723BE4u, 0xFD9DE436u, 0x97C75178u, 0x9B573394u, 0xF10D86DAu,
    0x4FE25908u, 0x25B8EC46u, 0x16DD8797u, 0x7C8732D9u, 0xC268ED0Bu, 0xA8325845u,
    0x249C0C27u, 0x4EC6B969u, 0xF02966BBu, 0x9A73D3F5u, 0xA916B824u, 0xC34C0D6Au,
    0x7DA3D2B8u, 0x17F967F6u, 0x1B69051Au, 0x7133B054u, 0xCFDC6F86u, 0xA586DAC8u,
    0x96E3B119u, 0xFCB90457u, 0x4256DB85u, 0x280C6ECBu, 0x5B761E5Du, 0x312CAB13u,
    0x8FC374C1u, 0xE599C18Fu, 0xD6FCAA5Eu, 0xBCA61F10u, 0x0249C0C2u, 0x6813758Cu,
    0x64831760u, 0x0ED9A22Eu, 0xB0367DFCu, 0xDA6CC8B2u, 0xE909A363u, 0x8353162Du,
    0x3DBCC9FFu, 0x57E67CB1u, 0x9270309Du, 0xF82A85D3u, 0x46C55A01u, 0x2C9FEF4Fu,
    0x1FFA849Eu, 0x75A031D0u, 0xCB4FEE02u, 0xA1155B4Cu, 0xAD8539A0u, 0xC7DF8CEEu,
    0x7930533Cu, 0x136AE672u, 0x200F8DA3u, 0x4A5538EDu, 0xF4BAE73Fu, 0x9EE05271u,
    0xED9A22E7u, 0x87C097A9u, 0x392F487Bu, 0x5375FD35u, 0x601096E4u, 0x0A4A23AAu,
    0xB4A5FC78u, 0xDEFF4936u, 0xD26F2BDAu, 0xB8359E94u, 0x06DA4146u, 0x6C80F408u,
    0x5FE59FD9u, 0x35BF2A97u, 0x8B50F545u, 0xE10A400Bu, 0x6DA41469u, 0x07FEA127u,
    0xB9117EF5u, 0xD34BCBBBu, 0xE02EA06Au, 0x8A741524u, 0x349BCAF6u, 0x5EC17FB8u,
    0x52511D54u, 0x380BA81Au, 0x86E477C8u, 0xECBEC286u, 0xDFDBA957u, 0xB5811C19u,
    0x0B6EC3CBu, 0x61347685u, 0x124E0613u, 0x7814B35Du, 0xC6FB6C8Fu, 0xACA1D9C1u,
    0x9FC4B210u, 0xF59E075Eu, 0x4B71D88Cu, 0x212B6DC2u, 0x2DBB0F2Eu, 0x47E1BA60u,
    0xF90E65B2u, 0x9354D0FCu, 0xA031BB2Du, 0xCA6B0E63u, 0x7484D1B1u, 0x1EDE64FFu,
    0x4938184Eu, 0x2362AD00u, 0x9D8D72D2u, 0xF7D7C79Cu, 0xC4B2AC4Du, 0xAEE81903u,
    0x1007C6D1u, 0x7A5D739Fu, 0x76CD1173u, 0x1C97A43Du, 0xA2787BEFu, 0xC822CEA1u,
    0xFB47A570u, 0x911D103Eu, 0x2FF2CFECu, 0x45A87AA2u, 0x36D20A34u, 0x5C88BF7Au,
    0xE26760A8u, 0x883DD5E6u, 0xBB58BE37u, 0xD1020B79u, 0x6FEDD4ABu, 0x05B761E5u,
    0x09270309u, 0x637DB647u, 0xDD926995u, 0xB7C8DCDBu, 0x84ADB70Au, 0xEEF70244u,
    0x5018DD96u, 0x3A4268D8u, 0xB6EC3CBAu, 0xDCB689F4u, 0x62595626u, 0x0803E368u,
    0x3B6688B9u, 0x513C3DF7u, 0xEFD3E225u, 0x8589576Bu, 0x89193587u, 0xE34380C9u,
    0x5DAC5F1Bu, 0x37F6EA55u, 0x04938184u, 0x6EC934CAu, 0xD026EB18u, 0xBA7C5E56u,
    0xC9062EC0u, 0xA35C9B8Eu, 0x1DB3445Cu, 0x77E9F112u, 0x448C9AC3u, 0x2ED62F8Du,
    0x9039F05Fu, 0xFA634511u, 0xF6F327FDu, 0x9CA992B3u, 0x22464D61u, 0x481CF82Fu,
    0x7B7993FEu, 0x112326B0u, 0xAFCCF962u, 0xC5964C2Cu,
};
inline uint32_t crcSocketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSocketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ProbeSink: ring of formatted log records; oldest overwritten when full.
class ProbeSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

} // namespace ath::render
