// src/render/shaders/node_reader_02fc.cpp
// ath engine 41.30-beta -- render/shaders
#include <functional>
#include <cstdint>
#include <new>
#include <condition_variable>
#include <thread>
#include <cstdlib>
#include <utility>
#include <cmath>
#include <vector>
#include "ath/render/lane_queue_0273.h"
#include "ath/audio/island_pool_0408.h"

namespace ath::render {

static constexpr const char* kBuild_02fc = "41.30-beta";

inline uint32_t hashHandleMix(const void* data, size_t n, uint32_t seed = 0x088CB216u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xACDCFDDBu; k = (k << 13) | (k >> 19); k *= 0x98C20053u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xB4C8E76Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xACDCFDDBu; t = (t << 13) | (t >> 19); t *= 0x98C20053u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// IslandVecLocal: 3-component vector helpers.
struct IslandVecLocal { float x, y, z; };
inline IslandVecLocal operator+(IslandVecLocal a, IslandVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVecLocal operator-(IslandVecLocal a, IslandVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVecLocal operator*(IslandVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVecLocal a, IslandVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVecLocal cross(IslandVecLocal a, IslandVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVecLocal a) { return std::sqrt(dot(a, a)); }
inline IslandVecLocal normalize(IslandVecLocal a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : IslandVecLocal{0, 0, 0}; }
inline IslandVecLocal lerp(IslandVecLocal a, IslandVecLocal b, float t) { return a + (b - a) * t; }

// IslandRegistryStable: generation-counted resource handles for frame-graph passes.
struct HandleIslandRegistryStable { uint32_t index : 24; uint32_t gen : 10; };
template <typename T>
class IslandRegistryStable {
public:
    HandleIslandRegistryStable create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleIslandRegistryStable h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleIslandRegistryStable h) {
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

// SocketRegistry: generation-counted resource handles for frame-graph passes.
struct HandleSocketRegistry { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class SocketRegistry {
public:
    HandleSocketRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleSocketRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleSocketRegistry h) {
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

enum class SocketMode : uint16_t {
    Corrected = 0,
    Faded = 1,
    Awake = 2,
    Interpolated = 3,
    Draining = 16,
    Evicted = 5,
    Acked = 12,
    Static = 28,
    Trigger = 8,
    Shared = 9,
    Ordered = 40,
    Open = 11,
    Ducked = 48,
    Dynamic = 26,
    Predicted = 29
};
inline const char* toString(SocketMode v) {
    switch (v) {
        case SocketMode::Corrected: return "Corrected";
        case SocketMode::Faded: return "Faded";
        case SocketMode::Awake: return "Awake";
        case SocketMode::Interpolated: return "Interpolated";
        case SocketMode::Draining: return "Draining";
        case SocketMode::Evicted: return "Evicted";
        case SocketMode::Acked: return "Acked";
        case SocketMode::Static: return "Static";
        case SocketMode::Trigger: return "Trigger";
        case SocketMode::Shared: return "Shared";
        case SocketMode::Ordered: return "Ordered";
        case SocketMode::Open: return "Open";
        case SocketMode::Ducked: return "Ducked";
        case SocketMode::Dynamic: return "Dynamic";
        case SocketMode::Predicted: return "Predicted";
    }
    return "?";
}

// EpochRegistryShared: generation-counted resource handles for frame-graph passes.
struct HandleEpochRegistryShared { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class EpochRegistryShared {
public:
    HandleEpochRegistryShared create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleEpochRegistryShared h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleEpochRegistryShared h) {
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

// LayerTable: reflected CRC table for polynomial 0x2FECE83B.
static const uint32_t kLayerTable[256] = {
    0x00000000u, 0x1E13EAE0u, 0x3C27D5C0u, 0x22343F20u, 0x27967BF7u, 0x39859117u,
    0x1BB1AE37u, 0x05A244D7u, 0x10F52799u, 0x0EE6CD79u, 0x2CD2F259u, 0x32C118B9u,
    0x37635C6Eu, 0x2970B68Eu, 0x0B4489AEu, 0x1557634Eu, 0x21EA4F32u, 0x3FF9A5D2u,
    0x1DCD9AF2u, 0x03DE7012u, 0x067C34C5u, 0x186FDE25u, 0x3A5BE105u, 0x24480BE5u,
    0x311F68ABu, 0x2F0C824Bu, 0x0D38BD6Bu, 0x132B578Bu, 0x1689135Cu, 0x089AF9BCu,
    0x2AAEC69Cu, 0x34BD2C7Cu, 0x1C0D4E13u, 0x021EA4F3u, 0x202A9BD3u, 0x3E397133u,
    0x3B9B35E4u, 0x2588DF04u, 0x07BCE024u, 0x19AF0AC4u, 0x0CF8698Au, 0x12EB836Au,
    0x30DFBC4Au, 0x2ECC56AAu, 0x2B6E127Du, 0x357DF89Du, 0x1749C7BDu, 0x095A2D5Du,
    0x3DE70121u, 0x23F4EBC1u, 0x01C0D4E1u, 0x1FD33E01u, 0x1A717AD6u, 0x04629036u,
    0x2656AF16u, 0x384545F6u, 0x2D1226B8u, 0x3301CC58u, 0x1135F378u, 0x0F261998u,
    0x0A845D4Fu, 0x1497B7AFu, 0x36A3888Fu, 0x28B0626Fu, 0x381A9C26u, 0x260976C6u,
    0x043D49E6u, 0x1A2EA306u, 0x1F8CE7D1u, 0x019F0D31u, 0x23AB3211u, 0x3DB8D8F1u,
    0x28EFBBBFu, 0x36FC515Fu, 0x14C86E7Fu, 0x0ADB849Fu, 0x0F79C048u, 0x116A2AA8u,
    0x335E1588u, 0x2D4DFF68u, 0x19F0D314u, 0x07E339F4u, 0x25D706D4u, 0x3BC4EC34u,
    0x3E66A8E3u, 0x20754203u, 0x02417D23u, 0x1C5297C3u, 0x0905F48Du, 0x17161E6Du,
    0x3522214Du, 0x2B31CBADu, 0x2E938F7Au, 0x3080659Au, 0x12B45ABAu, 0x0CA7B05Au,
    0x2417D235u, 0x3A0438D5u, 0x183007F5u, 0x0623ED15u, 0x0381A9C2u, 0x1D924322u,
    0x3FA67C02u, 0x21B596E2u, 0x34E2F5ACu, 0x2AF11F4Cu, 0x08C5206Cu, 0x16D6CA8Cu,
    0x13748E5Bu, 0x0D6764BBu, 0x2F535B9Bu, 0x3140B17Bu, 0x05FD9D07u, 0x1BEE77E7u,
    0x39DA48C7u, 0x27C9A227u, 0x226BE6F0u, 0x3C780C10u, 0x1E4C3330u, 0x005FD9D0u,
    0x1508BA9Eu, 0x0B1B507Eu, 0x292F6F5Eu, 0x373C85BEu, 0x329EC169u, 0x2C8D2B89u,
    0x0EB914A9u, 0x10AAFE49u, 0x2FECE83Bu, 0x31FF02DBu, 0x13CB3DFBu, 0x0DD8D71Bu,
    0x087A93CCu, 0x1669792Cu, 0x345D460Cu, 0x2A4EACECu, 0x3F19CFA2u, 0x210A2542u,
    0x033E1A62u, 0x1D2DF082u, 0x188FB455u, 0x069C5EB5u, 0x24A86195u, 0x3ABB8B75u,
    0x0E06A709u, 0x10154DE9u, 0x322172C9u, 0x2C329829u, 0x2990DCFEu, 0x3783361Eu,
    0x15B7093Eu, 0x0BA4E3DEu, 0x1EF38090u, 0x00E06A70u, 0x22D45550u, 0x3CC7BFB0u,
    0x3965FB67u, 0x27761187u, 0x05422EA7u, 0x1B51C447u, 0x33E1A628u, 0x2DF24CC8u,
    0x0FC673E8u, 0x11D59908u, 0x1477DDDFu, 0x0A64373Fu, 0x2850081Fu, 0x3643E2FFu,
    0x231481B1u, 0x3D076B51u, 0x1F335471u, 0x0120BE91u, 0x0482FA46u, 0x1A9110A6u,
    0x38A52F86u, 0x26B6C566u, 0x120BE91Au, 0x0C1803FAu, 0x2E2C3CDAu, 0x303FD63Au,
    0x359D92EDu, 0x2B8E780Du, 0x09BA472Du, 0x17A9ADCDu, 0x02FECE83u, 0x1CED2463u,
    0x3ED91B43u, 0x20CAF1A3u, 0x2568B574u, 0x3B7B5F94u, 0x194F60B4u, 0x075C8A54u,
    0x17F6741Du, 0x09E59EFDu, 0x2BD1A1DDu, 0x35C24B3Du, 0x30600FEAu, 0x2E73E50Au,
    0x0C47DA2Au, 0x125430CAu, 0x07035384u, 0x1910B964u, 0x3B248644u, 0x25376CA4u,
    0x20952873u, 0x3E86C293u, 0x1CB2FDB3u, 0x02A11753u, 0x361C3B2Fu, 0x280FD1CFu,
    0x0A3BEEEFu, 0x1428040Fu, 0x118A40D8u, 0x0F99AA38u, 0x2DAD9518u, 0x33BE7FF8u,
    0x26E91CB6u, 0x38FAF656u, 0x1ACEC976u, 0x04DD2396u, 0x017F6741u, 0x1F6C8DA1u,
    0x3D58B281u, 0x234B5861u, 0x0BFB3A0Eu, 0x15E8D0EEu, 0x37DCEFCEu, 0x29CF052Eu,
    0x2C6D41F9u, 0x327EAB19u, 0x104A9439u, 0x0E597ED9u, 0x1B0E1D97u, 0x051DF777u,
    0x2729C857u, 0x393A22B7u, 0x3C986660u, 0x228B8C80u, 0x00BFB3A0u, 0x1EAC5940u,
    0x2A11753Cu, 0x34029FDCu, 0x1636A0FCu, 0x08254A1Cu, 0x0D870ECBu, 0x1394E42Bu,
    0x31A0DB0Bu, 0x2FB331EBu, 0x3AE452A5u, 0x24F7B845u, 0x06C38765u, 0x18D06D85u,
    0x1D722952u, 0x0361C3B2u, 0x2155FC92u, 0x3F461672u,
};
inline uint32_t crcLayerTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLayerTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// HandleVecShared: 3-component vector helpers.
struct HandleVecShared { float x, y, z; };
inline HandleVecShared operator+(HandleVecShared a, HandleVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVecShared operator-(HandleVecShared a, HandleVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVecShared operator*(HandleVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVecShared a, HandleVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVecShared cross(HandleVecShared a, HandleVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVecShared a) { return std::sqrt(dot(a, a)); }
inline HandleVecShared normalize(HandleVecShared a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : HandleVecShared{0, 0, 0}; }
inline HandleVecShared lerp(HandleVecShared a, HandleVecShared b, float t) { return a + (b - a) * t; }

// ChannelVecPacked: 3-component vector helpers.
struct ChannelVecPacked { float x, y, z; };
inline ChannelVecPacked operator+(ChannelVecPacked a, ChannelVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVecPacked operator-(ChannelVecPacked a, ChannelVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVecPacked operator*(ChannelVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVecPacked a, ChannelVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVecPacked cross(ChannelVecPacked a, ChannelVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVecPacked a) { return std::sqrt(dot(a, a)); }
inline ChannelVecPacked normalize(ChannelVecPacked a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ChannelVecPacked{0, 0, 0}; }
inline ChannelVecPacked lerp(ChannelVecPacked a, ChannelVecPacked b, float t) { return a + (b - a) * t; }

// EpochRegistry: generation-counted resource handles for frame-graph passes.
struct HandleEpochRegistry { uint32_t index : 22; uint32_t gen : 12; };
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
