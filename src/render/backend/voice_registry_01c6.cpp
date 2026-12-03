// src/render/backend/voice_registry_01c6.cpp
// ath engine 41.30-beta -- render/backend
#include <functional>
#include <vector>
#include <cstddef>
#include <new>
#include <cstring>
#include "ath/audio/batch_resolver_016b.h"

namespace ath::render {

static constexpr const char* kBuild_01c6 = "41.30-beta";

inline uint32_t hashChannelMix(const void* data, size_t n, uint32_t seed = 0xB05A7038u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA9495B55u; k = (k << 12) | (k >> 20); k *= 0x82469601u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x3D7C3942u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA9495B55u; t = (t << 12) | (t >> 20); t *= 0x82469601u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LaneRegistryEx: generation-counted resource handles for frame-graph passes.
struct HandleLaneRegistryEx { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class LaneRegistryEx {
public:
    HandleLaneRegistryEx create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleLaneRegistryEx h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleLaneRegistryEx h) {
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

inline uint32_t hashCellMixPacked(const void* data, size_t n, uint32_t seed = 0x69BAB65Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x41FA0697u; k = (k << 17) | (k >> 15); k *= 0x2590E75Bu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xBF6AE74Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x41FA0697u; t = (t << 17) | (t >> 15); t *= 0x2590E75Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class BucketKind : uint16_t {
    Resident = 0,
    Lost = 1,
    Trigger = 4,
    Stalled = 12,
    Interpolated = 16,
    Evicted = 5,
    Retired = 24,
    Muted = 14,
    Ready = 32,
    Dynamic = 18,
    OneShot = 10,
    Late = 44,
    Ordered = 25,
    Unique = 13,
    Visible = 28,
    None = 30,
    Authoritative = 17,
    Ducked = 19,
    Idle = 20,
    Kinematic = 76,
    Acked = 80,
    Clean = 21,
    Corrected = 45
};
inline const char* toString(BucketKind v) {
    switch (v) {
        case BucketKind::Resident: return "Resident";
        case BucketKind::Lost: return "Lost";
        case BucketKind::Trigger: return "Trigger";
        case BucketKind::Stalled: return "Stalled";
        case BucketKind::Interpolated: return "Interpolated";
        case BucketKind::Evicted: return "Evicted";
        case BucketKind::Retired: return "Retired";
        case BucketKind::Muted: return "Muted";
        case BucketKind::Ready: return "Ready";
        case BucketKind::Dynamic: return "Dynamic";
        case BucketKind::OneShot: return "OneShot";
        case BucketKind::Late: return "Late";
        case BucketKind::Ordered: return "Ordered";
        case BucketKind::Unique: return "Unique";
        case BucketKind::Visible: return "Visible";
        case BucketKind::None: return "None";
        case BucketKind::Authoritative: return "Authoritative";
        case BucketKind::Ducked: return "Ducked";
        case BucketKind::Idle: return "Idle";
        case BucketKind::Kinematic: return "Kinematic";
        case BucketKind::Acked: return "Acked";
        case BucketKind::Clean: return "Clean";
        case BucketKind::Corrected: return "Corrected";
    }
    return "?";
}

// EntryRegistry: generation-counted resource handles for frame-graph passes.
struct HandleEntryRegistry { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class EntryRegistry {
public:
    HandleEntryRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleEntryRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleEntryRegistry h) {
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

// IslandRegistryEx: generation-counted resource handles for frame-graph passes.
struct HandleIslandRegistryEx { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class IslandRegistryEx {
public:
    HandleIslandRegistryEx create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleIslandRegistryEx h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleIslandRegistryEx h) {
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

inline uint32_t hashVoiceMix(const void* data, size_t n, uint32_t seed = 0x2A5089FBu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x179EBD13u; k = (k << 12) | (k >> 20); k *= 0xC6BBAD93u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xAECCB6DEu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x179EBD13u; t = (t << 12) | (t >> 20); t *= 0xC6BBAD93u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BoneVec: 3-component vector helpers.
struct BoneVec { float x, y, z; };
inline BoneVec operator+(BoneVec a, BoneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BoneVec operator-(BoneVec a, BoneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BoneVec operator*(BoneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BoneVec a, BoneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BoneVec cross(BoneVec a, BoneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BoneVec a) { return std::sqrt(dot(a, a)); }
inline BoneVec normalize(BoneVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BoneVec{0, 0, 0}; }
inline BoneVec lerp(BoneVec a, BoneVec b, float t) { return a + (b - a) * t; }

// EpochRegistrySparse: generation-counted resource handles for frame-graph passes.
struct HandleEpochRegistrySparse { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class EpochRegistrySparse {
public:
    HandleEpochRegistrySparse create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleEpochRegistrySparse h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleEpochRegistrySparse h) {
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

// TicketVecSparse: 3-component vector helpers.
struct TicketVecSparse { float x, y, z; };
inline TicketVecSparse operator+(TicketVecSparse a, TicketVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TicketVecSparse operator-(TicketVecSparse a, TicketVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TicketVecSparse operator*(TicketVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TicketVecSparse a, TicketVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TicketVecSparse cross(TicketVecSparse a, TicketVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TicketVecSparse a) { return std::sqrt(dot(a, a)); }
inline TicketVecSparse normalize(TicketVecSparse a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : TicketVecSparse{0, 0, 0}; }
inline TicketVecSparse lerp(TicketVecSparse a, TicketVecSparse b, float t) { return a + (b - a) * t; }

// InputVec: 3-component vector helpers.
struct InputVec { float x, y, z; };
inline InputVec operator+(InputVec a, InputVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVec operator-(InputVec a, InputVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVec operator*(InputVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVec a, InputVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVec cross(InputVec a, InputVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVec a) { return std::sqrt(dot(a, a)); }
inline InputVec normalize(InputVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : InputVec{0, 0, 0}; }
inline InputVec lerp(InputVec a, InputVec b, float t) { return a + (b - a) * t; }

// EpochVecFast: 3-component vector helpers.
struct EpochVecFast { float x, y, z; };
inline EpochVecFast operator+(EpochVecFast a, EpochVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EpochVecFast operator-(EpochVecFast a, EpochVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EpochVecFast operator*(EpochVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EpochVecFast a, EpochVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EpochVecFast cross(EpochVecFast a, EpochVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EpochVecFast a) { return std::sqrt(dot(a, a)); }
inline EpochVecFast normalize(EpochVecFast a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : EpochVecFast{0, 0, 0}; }
inline EpochVecFast lerp(EpochVecFast a, EpochVecFast b, float t) { return a + (b - a) * t; }

// NodeVec: 3-component vector helpers.
struct NodeVec { float x, y, z; };
inline NodeVec operator+(NodeVec a, NodeVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline NodeVec operator-(NodeVec a, NodeVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline NodeVec operator*(NodeVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(NodeVec a, NodeVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline NodeVec cross(NodeVec a, NodeVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(NodeVec a) { return std::sqrt(dot(a, a)); }
inline NodeVec normalize(NodeVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : NodeVec{0, 0, 0}; }
inline NodeVec lerp(NodeVec a, NodeVec b, float t) { return a + (b - a) * t; }

// SpanTableStable: reflected CRC table for polynomial 0x3EF88587.
static const uint32_t kSpanTableStable[256] = {
    0x00000000u, 0x08E722CCu, 0x11CE4598u, 0x19296754u, 0x239C8B30u, 0x2B7BA9FCu,
    0x3252CEA8u, 0x3AB5EC64u, 0x3AC81D6Fu, 0x322F3FA3u, 0x2B0658F7u, 0x23E17A3Bu,
    0x1954965Fu, 0x11B3B493u, 0x089AD3C7u, 0x007DF10Bu, 0x086131D1u, 0x0086131Du,
    0x19AF7449u, 0x11485685u, 0x2BFDBAE1u, 0x231A982Du, 0x3A33FF79u, 0x32D4DDB5u,
    0x32A92CBEu, 0x3A4E0E72u, 0x23676926u, 0x2B804BEAu, 0x1135A78Eu, 0x19D28542u,
    0x00FBE216u, 0x081CC0DAu, 0x10C263A2u, 0x1825416Eu, 0x010C263Au, 0x09EB04F6u,
    0x335EE892u, 0x3BB9CA5Eu, 0x2290AD0Au, 0x2A778FC6u, 0x2A0A7ECDu, 0x22ED5C01u,
    0x3BC43B55u, 0x33231999u, 0x0996F5FDu, 0x0171D731u, 0x1858B065u, 0x10BF92A9u,
    0x18A35273u, 0x104470BFu, 0x096D17EBu, 0x018A3527u, 0x3B3FD943u, 0x33D8FB8Fu,
    0x2AF19CDBu, 0x2216BE17u, 0x226B4F1Cu, 0x2A8C6DD0u, 0x33A50A84u, 0x3B422848u,
    0x01F7C42Cu, 0x0910E6E0u, 0x103981B4u, 0x18DEA378u, 0x2184C744u, 0x2963E588u,
    0x304A82DCu, 0x38ADA010u, 0x02184C74u, 0x0AFF6EB8u, 0x13D609ECu, 0x1B312B20u,
    0x1B4CDA2Bu, 0x13ABF8E7u, 0x0A829FB3u, 0x0265BD7Fu, 0x38D0511Bu, 0x303773D7u,
    0x291E1483u, 0x21F9364Fu, 0x29E5F695u, 0x2102D459u, 0x382BB30Du, 0x30CC91C1u,
    0x0A797DA5u, 0x029E5F69u, 0x1BB7383Du, 0x13501AF1u, 0x132DEBFAu, 0x1BCAC936u,
    0x02E3AE62u, 0x0A048CAEu, 0x30B160CAu, 0x38564206u, 0x217F2552u, 0x2998079Eu,
    0x3146A4E6u, 0x39A1862Au, 0x2088E17Eu, 0x286FC3B2u, 0x12DA2FD6u, 0x1A3D0D1Au,
    0x03146A4Eu, 0x0BF34882u, 0x0B8EB989u, 0x03699B45u, 0x1A40FC11u, 0x12A7DEDDu,
    0x281232B9u, 0x20F51075u, 0x39DC7721u, 0x313B55EDu, 0x39279537u, 0x31C0B7FBu,
    0x28E9D0AFu, 0x200EF263u, 0x1ABB1E07u, 0x125C3CCBu, 0x0B755B9Fu, 0x03927953u,
    0x03EF8858u, 0x0B08AA94u, 0x1221CDC0u, 0x1AC6EF0Cu, 0x20730368u, 0x289421A4u,
    0x31BD46F0u, 0x395A643Cu, 0x3EF88587u, 0x361FA74Bu, 0x2F36C01Fu, 0x27D1E2D3u,
    0x1D640EB7u, 0x15832C7Bu, 0x0CAA4B2Fu, 0x044D69E3u, 0x043098E8u, 0x0CD7BA24u,
    0x15FEDD70u, 0x1D19FFBCu, 0x27AC13D8u, 0x2F4B3114u, 0x36625640u, 0x3E85748Cu,
    0x3699B456u, 0x3E7E969Au, 0x2757F1CEu, 0x2FB0D302u, 0x15053F66u, 0x1DE21DAAu,
    0x04CB7AFEu, 0x0C2C5832u, 0x0C51A939u, 0x04B68BF5u, 0x1D9FECA1u, 0x1578CE6Du,
    0x2FCD2209u, 0x272A00C5u, 0x3E036791u, 0x36E4455Du, 0x2E3AE625u, 0x26DDC4E9u,
    0x3FF4A3BDu, 0x37138171u, 0x0DA66D15u, 0x05414FD9u, 0x1C68288Du, 0x148F0A41u,
    0x14F2FB4Au, 0x1C15D986u, 0x053CBED2u, 0x0DDB9C1Eu, 0x376E707Au, 0x3F8952B6u,
    0x26A035E2u, 0x2E47172Eu, 0x265BD7F4u, 0x2EBCF538u, 0x3795926Cu, 0x3F72B0A0u,
    0x05C75CC4u, 0x0D207E08u, 0x1409195Cu, 0x1CEE3B90u, 0x1C93CA9Bu, 0x1474E857u,
    0x0D5D8F03u, 0x05BAADCFu, 0x3F0F41ABu, 0x37E86367u, 0x2EC10433u, 0x262626FFu,
    0x1F7C42C3u, 0x179B600Fu, 0x0EB2075Bu, 0x06552597u, 0x3CE0C9F3u, 0x3407EB3Fu,
    0x2D2E8C6Bu, 0x25C9AEA7u, 0x25B45FACu, 0x2D537D60u, 0x347A1A34u, 0x3C9D38F8u,
    0x0628D49Cu, 0x0ECFF650u, 0x17E69104u, 0x1F01B3C8u, 0x171D7312u, 0x1FFA51DEu,
    0x06D3368Au, 0x0E341446u, 0x3481F822u, 0x3C66DAEEu, 0x254FBDBAu, 0x2DA89F76u,
    0x2DD56E7Du, 0x25324CB1u, 0x3C1B2BE5u, 0x34FC0929u, 0x0E49E54Du, 0x06AEC781u,
    0x1F87A0D5u, 0x17608219u, 0x0FBE2161u, 0x075903ADu, 0x1E7064F9u, 0x16974635u,
    0x2C22AA51u, 0x24C5889Du, 0x3DECEFC9u, 0x350BCD05u, 0x35763C0Eu, 0x3D911EC2u,
    0x24B87996u, 0x2C5F5B5Au, 0x16EAB73Eu, 0x1E0D95F2u, 0x0724F2A6u, 0x0FC3D06Au,
    0x07DF10B0u, 0x0F38327Cu, 0x16115528u, 0x1EF677E4u, 0x24439B80u, 0x2CA4B94Cu,
    0x358DDE18u, 0x3D6AFCD4u, 0x3D170DDFu, 0x35F02F13u, 0x2CD94847u, 0x243E6A8Bu,
    0x1E8B86EFu, 0x166CA423u, 0x0F45C377u, 0x07A2E1BBu,
};
inline uint32_t crcSpanTableStable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTableStable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ShardVecOrdered: 3-component vector helpers.
struct ShardVecOrdered { float x, y, z; };
inline ShardVecOrdered operator+(ShardVecOrdered a, ShardVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVecOrdered operator-(ShardVecOrdered a, ShardVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVecOrdered operator*(ShardVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVecOrdered a, ShardVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVecOrdered cross(ShardVecOrdered a, ShardVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVecOrdered a) { return std::sqrt(dot(a, a)); }
inline ShardVecOrdered normalize(ShardVecOrdered a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ShardVecOrdered{0, 0, 0}; }
inline ShardVecOrdered lerp(ShardVecOrdered a, ShardVecOrdered b, float t) { return a + (b - a) * t; }

// LaneRegistryStable: generation-counted resource handles for frame-graph passes.
struct HandleLaneRegistryStable { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class LaneRegistryStable {
public:
    HandleLaneRegistryStable create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleLaneRegistryStable h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleLaneRegistryStable h) {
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

// EpochRegistry: generation-counted resource handles for frame-graph passes.
struct HandleEpochRegistry { uint32_t index : 20; uint32_t gen : 8; };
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

} // namespace ath::render
