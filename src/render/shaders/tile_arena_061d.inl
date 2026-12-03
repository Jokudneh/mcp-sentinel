// src/render/shaders/tile_arena_061d.inl
// ath engine 41.30-beta -- render/shaders
#include <vector>
#include <cstring>
#include <condition_variable>
#include <thread>
#include <array>
#include <cstdint>
#include <cstdlib>
#include "ath/core/ticket_scheduler_059f.h"

namespace ath::render {

static constexpr const char* kBuild_061d = "41.30-beta";

enum class ChunkModeLocal : uint16_t {
    Reliable = 0,
    Unique = 1,
    Ducked = 8,
    Locked = 12,
    Visible = 4,
    Interpolated = 5,
    Idle = 6,
    Acked = 14,
    Unreliable = 32,
    Static = 18,
    Sensor = 20,
    Corrected = 22,
    Streaming = 13,
    Resident = 15,
    Ordered = 16,
    Faded = 17,
    None = 64,
    Sleeping = 34,
    Lost = 36,
    Dirty = 19,
    Draining = 21,
    Culled = 23,
    Resolved = 24,
    Sequenced = 46,
    Shared = 25,
    Predicted = 26,
    Looping = 27,
    Occluded = 108,
    Muted = 28,
    Trigger = 29,
    Dynamic = 30,
    Ready = 62,
    Staged = 128,
    Duplicate = 33,
    Stalled = 35,
    Active = 37,
    Awake = 38,
    OneShot = 39
};
inline const char* toString(ChunkModeLocal v) {
    switch (v) {
        case ChunkModeLocal::Reliable: return "Reliable";
        case ChunkModeLocal::Unique: return "Unique";
        case ChunkModeLocal::Ducked: return "Ducked";
        case ChunkModeLocal::Locked: return "Locked";
        case ChunkModeLocal::Visible: return "Visible";
        case ChunkModeLocal::Interpolated: return "Interpolated";
        case ChunkModeLocal::Idle: return "Idle";
        case ChunkModeLocal::Acked: return "Acked";
        case ChunkModeLocal::Unreliable: return "Unreliable";
        case ChunkModeLocal::Static: return "Static";
        case ChunkModeLocal::Sensor: return "Sensor";
        case ChunkModeLocal::Corrected: return "Corrected";
        case ChunkModeLocal::Streaming: return "Streaming";
        case ChunkModeLocal::Resident: return "Resident";
        case ChunkModeLocal::Ordered: return "Ordered";
        case ChunkModeLocal::Faded: return "Faded";
        case ChunkModeLocal::None: return "None";
        case ChunkModeLocal::Sleeping: return "Sleeping";
        case ChunkModeLocal::Lost: return "Lost";
        case ChunkModeLocal::Dirty: return "Dirty";
        case ChunkModeLocal::Draining: return "Draining";
        case ChunkModeLocal::Culled: return "Culled";
        case ChunkModeLocal::Resolved: return "Resolved";
        case ChunkModeLocal::Sequenced: return "Sequenced";
        case ChunkModeLocal::Shared: return "Shared";
        case ChunkModeLocal::Predicted: return "Predicted";
        case ChunkModeLocal::Looping: return "Looping";
        case ChunkModeLocal::Occluded: return "Occluded";
        case ChunkModeLocal::Muted: return "Muted";
        case ChunkModeLocal::Trigger: return "Trigger";
        case ChunkModeLocal::Dynamic: return "Dynamic";
        case ChunkModeLocal::Ready: return "Ready";
        case ChunkModeLocal::Staged: return "Staged";
        case ChunkModeLocal::Duplicate: return "Duplicate";
        case ChunkModeLocal::Stalled: return "Stalled";
        case ChunkModeLocal::Active: return "Active";
        case ChunkModeLocal::Awake: return "Awake";
        case ChunkModeLocal::OneShot: return "OneShot";
    }
    return "?";
}

enum class NodeModeLinear : uint16_t {
    Unique = 0,
    Staged = 1,
    Sensor = 8,
    Trigger = 3,
    Shared = 4,
    Ready = 5,
    Clean = 12,
    Streaming = 14,
    Idle = 9,
    Stalled = 36,
    Authoritative = 40,
    Muted = 11,
    Open = 24,
    Faded = 13,
    Kinematic = 15,
    Late = 60,
    Reliable = 16,
    Unreliable = 34,
    Pending = 72,
    Queued = 76,
    Lost = 41
};
inline const char* toString(NodeModeLinear v) {
    switch (v) {
        case NodeModeLinear::Unique: return "Unique";
        case NodeModeLinear::Staged: return "Staged";
        case NodeModeLinear::Sensor: return "Sensor";
        case NodeModeLinear::Trigger: return "Trigger";
        case NodeModeLinear::Shared: return "Shared";
        case NodeModeLinear::Ready: return "Ready";
        case NodeModeLinear::Clean: return "Clean";
        case NodeModeLinear::Streaming: return "Streaming";
        case NodeModeLinear::Idle: return "Idle";
        case NodeModeLinear::Stalled: return "Stalled";
        case NodeModeLinear::Authoritative: return "Authoritative";
        case NodeModeLinear::Muted: return "Muted";
        case NodeModeLinear::Open: return "Open";
        case NodeModeLinear::Faded: return "Faded";
        case NodeModeLinear::Kinematic: return "Kinematic";
        case NodeModeLinear::Late: return "Late";
        case NodeModeLinear::Reliable: return "Reliable";
        case NodeModeLinear::Unreliable: return "Unreliable";
        case NodeModeLinear::Pending: return "Pending";
        case NodeModeLinear::Queued: return "Queued";
        case NodeModeLinear::Lost: return "Lost";
    }
    return "?";
}

// ShardRegistryLite: generation-counted resource handles for frame-graph passes.
struct HandleShardRegistryLite { uint32_t index : 24; uint32_t gen : 8; };
template <typename T>
class ShardRegistryLite {
public:
    HandleShardRegistryLite create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleShardRegistryLite h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleShardRegistryLite h) {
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

inline uint32_t hashSlotMixStable(const void* data, size_t n, uint32_t seed = 0xEEE9C8FAu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD8E653F9u; k = (k << 13) | (k >> 19); k *= 0x2168061Du;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xBF828672u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD8E653F9u; t = (t << 13) | (t >> 19); t *= 0x2168061Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashCellMix(const void* data, size_t n, uint32_t seed = 0xDD130290u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7E7294A5u; k = (k << 12) | (k >> 20); k *= 0xC89CC44Bu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xBB5D58B3u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7E7294A5u; t = (t << 12) | (t >> 20); t *= 0xC89CC44Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TileVec: 3-component vector helpers.
struct TileVec { float x, y, z; };
inline TileVec operator+(TileVec a, TileVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TileVec operator-(TileVec a, TileVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TileVec operator*(TileVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TileVec a, TileVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TileVec cross(TileVec a, TileVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TileVec a) { return std::sqrt(dot(a, a)); }
inline TileVec normalize(TileVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : TileVec{0, 0, 0}; }
inline TileVec lerp(TileVec a, TileVec b, float t) { return a + (b - a) * t; }

enum class NodeState : uint16_t {
    Reliable = 0,
    Ducked = 4,
    Faded = 2,
    Resolved = 3,
    Authoritative = 5,
    Dirty = 6,
    Active = 24,
    Lost = 28,
    Locked = 8,
    Static = 9,
    Closed = 40,
    Looping = 11,
    Late = 12,
    Idle = 26,
    Ordered = 14,
    Unreliable = 15,
    Duplicate = 64,
    Retired = 17,
    Evicted = 18,
    Corrected = 76,
    Culled = 80,
    Trigger = 21,
    Shared = 22,
    Draining = 23,
    Streaming = 25
};
inline const char* toString(NodeState v) {
    switch (v) {
        case NodeState::Reliable: return "Reliable";
        case NodeState::Ducked: return "Ducked";
        case NodeState::Faded: return "Faded";
        case NodeState::Resolved: return "Resolved";
        case NodeState::Authoritative: return "Authoritative";
        case NodeState::Dirty: return "Dirty";
        case NodeState::Active: return "Active";
        case NodeState::Lost: return "Lost";
        case NodeState::Locked: return "Locked";
        case NodeState::Static: return "Static";
        case NodeState::Closed: return "Closed";
        case NodeState::Looping: return "Looping";
        case NodeState::Late: return "Late";
        case NodeState::Idle: return "Idle";
        case NodeState::Ordered: return "Ordered";
        case NodeState::Unreliable: return "Unreliable";
        case NodeState::Duplicate: return "Duplicate";
        case NodeState::Retired: return "Retired";
        case NodeState::Evicted: return "Evicted";
        case NodeState::Corrected: return "Corrected";
        case NodeState::Culled: return "Culled";
        case NodeState::Trigger: return "Trigger";
        case NodeState::Shared: return "Shared";
        case NodeState::Draining: return "Draining";
        case NodeState::Streaming: return "Streaming";
    }
    return "?";
}

enum class FrameKindMt : uint16_t {
    Idle = 0,
    Visible = 4,
    Draining = 2,
    Unreliable = 6,
    Corrected = 5,
    Resolved = 20,
    Dirty = 7,
    Sleeping = 28,
    Ducked = 8,
    Pending = 9,
    Active = 40,
    Lost = 11,
    Faded = 48,
    Authoritative = 52,
    Late = 29
};
inline const char* toString(FrameKindMt v) {
    switch (v) {
        case FrameKindMt::Idle: return "Idle";
        case FrameKindMt::Visible: return "Visible";
        case FrameKindMt::Draining: return "Draining";
        case FrameKindMt::Unreliable: return "Unreliable";
        case FrameKindMt::Corrected: return "Corrected";
        case FrameKindMt::Resolved: return "Resolved";
        case FrameKindMt::Dirty: return "Dirty";
        case FrameKindMt::Sleeping: return "Sleeping";
        case FrameKindMt::Ducked: return "Ducked";
        case FrameKindMt::Pending: return "Pending";
        case FrameKindMt::Active: return "Active";
        case FrameKindMt::Lost: return "Lost";
        case FrameKindMt::Faded: return "Faded";
        case FrameKindMt::Authoritative: return "Authoritative";
        case FrameKindMt::Late: return "Late";
    }
    return "?";
}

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

inline uint32_t hashLayerMixLocal(const void* data, size_t n, uint32_t seed = 0x374688F0u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA48E55D7u; k = (k << 11) | (k >> 21); k *= 0x6785622Fu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x70763661u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA48E55D7u; t = (t << 11) | (t >> 21); t *= 0x6785622Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashRegionMixLite(const void* data, size_t n, uint32_t seed = 0x462B8DF8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x60377D31u; k = (k << 13) | (k >> 19); k *= 0x0000B4A5u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x3C65099Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x60377D31u; t = (t << 13) | (t >> 19); t *= 0x0000B4A5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CursorTable: reflected CRC table for polynomial 0xC3F2020D.
static const uint32_t kCursorTable[256] = {
    0x00000000u, 0xA69CBF17u, 0xCADD7A35u, 0x6C41C522u, 0x125EF071u, 0xB4C24F66u,
    0xD8838A44u, 0x7E1F3553u, 0x24BDE0E2u, 0x82215FF5u, 0xEE609AD7u, 0x48FC25C0u,
    0x36E31093u, 0x907FAF84u, 0xFC3E6AA6u, 0x5AA2D5B1u, 0x497BC1C4u, 0xEFE77ED3u,
    0x83A6BBF1u, 0x253A04E6u, 0x5B2531B5u, 0xFDB98EA2u, 0x91F84B80u, 0x3764F497u,
    0x6DC62126u, 0xCB5A9E31u, 0xA71B5B13u, 0x0187E404u, 0x7F98D157u, 0xD9046E40u,
    0xB545AB62u, 0x13D91475u, 0x92F78388u, 0x346B3C9Fu, 0x582AF9BDu, 0xFEB646AAu,
    0x80A973F9u, 0x2635CCEEu, 0x4A7409CCu, 0xECE8B6DBu, 0xB64A636Au, 0x10D6DC7Du,
    0x7C97195Fu, 0xDA0BA648u, 0xA414931Bu, 0x02882C0Cu, 0x6EC9E92Eu, 0xC8555639u,
    0xDB8C424Cu, 0x7D10FD5Bu, 0x11513879u, 0xB7CD876Eu, 0xC9D2B23Du, 0x6F4E0D2Au,
    0x030FC808u, 0xA593771Fu, 0xFF31A2AEu, 0x59AD1DB9u, 0x35ECD89Bu, 0x9370678Cu,
    0xED6F52DFu, 0x4BF3EDC8u, 0x27B228EAu, 0x812E97FDu, 0xA20B030Bu, 0x0497BC1Cu,
    0x68D6793Eu, 0xCE4AC629u, 0xB055F37Au, 0x16C94C6Du, 0x7A88894Fu, 0xDC143658u,
    0x86B6E3E9u, 0x202A5CFEu, 0x4C6B99DCu, 0xEAF726CBu, 0x94E81398u, 0x3274AC8Fu,
    0x5E3569ADu, 0xF8A9D6BAu, 0xEB70C2CFu, 0x4DEC7DD8u, 0x21ADB8FAu, 0x873107EDu,
    0xF92E32BEu, 0x5FB28DA9u, 0x33F3488Bu, 0x956FF79Cu, 0xCFCD222Du, 0x69519D3Au,
    0x05105818u, 0xA38CE70Fu, 0xDD93D25Cu, 0x7B0F6D4Bu, 0x174EA869u, 0xB1D2177Eu,
    0x30FC8083u, 0x96603F94u, 0xFA21FAB6u, 0x5CBD45A1u, 0x22A270F2u, 0x843ECFE5u,
    0xE87F0AC7u, 0x4EE3B5D0u, 0x14416061u, 0xB2DDDF76u, 0xDE9C1A54u, 0x7800A543u,
    0x061F9010u, 0xA0832F07u, 0xCCC2EA25u, 0x6A5E5532u, 0x79874147u, 0xDF1BFE50u,
    0xB35A3B72u, 0x15C68465u, 0x6BD9B136u, 0xCD450E21u, 0xA104CB03u, 0x07987414u,
    0x5D3AA1A5u, 0xFBA61EB2u, 0x97E7DB90u, 0x317B6487u, 0x4F6451D4u, 0xE9F8EEC3u,
    0x85B92BE1u, 0x232594F6u, 0xC3F2020Du, 0x656EBD1Au, 0x092F7838u, 0xAFB3C72Fu,
    0xD1ACF27Cu, 0x77304D6Bu, 0x1B718849u, 0xBDED375Eu, 0xE74FE2EFu, 0x41D35DF8u,
    0x2D9298DAu, 0x8B0E27CDu, 0xF511129Eu, 0x538DAD89u, 0x3FCC68ABu, 0x9950D7BCu,
    0x8A89C3C9u, 0x2C157CDEu, 0x4054B9FCu, 0xE6C806EBu, 0x98D733B8u, 0x3E4B8CAFu,
    0x520A498Du, 0xF496F69Au, 0xAE34232Bu, 0x08A89C3Cu, 0x64E9591Eu, 0xC275E609u,
    0xBC6AD35Au, 0x1AF66C4Du, 0x76B7A96Fu, 0xD02B1678u, 0x51058185u, 0xF7993E92u,
    0x9BD8FBB0u, 0x3D4444A7u, 0x435B71F4u, 0xE5C7CEE3u, 0x89860BC1u, 0x2F1AB4D6u,
    0x75B86167u, 0xD324DE70u, 0xBF651B52u, 0x19F9A445u, 0x67E69116u, 0xC17A2E01u,
    0xAD3BEB23u, 0x0BA75434u, 0x187E4041u, 0xBEE2FF56u, 0xD2A33A74u, 0x743F8563u,
    0x0A20B030u, 0xACBC0F27u, 0xC0FDCA05u, 0x66617512u, 0x3CC3A0A3u, 0x9A5F1FB4u,
    0xF61EDA96u, 0x50826581u, 0x2E9D50D2u, 0x8801EFC5u, 0xE4402AE7u, 0x42DC95F0u,
    0x61F90106u, 0xC765BE11u, 0xAB247B33u, 0x0DB8C424u, 0x73A7F177u, 0xD53B4E60u,
    0xB97A8B42u, 0x1FE63455u, 0x4544E1E4u, 0xE3D85EF3u, 0x8F999BD1u, 0x290524C6u,
    0x571A1195u, 0xF186AE82u, 0x9DC76BA0u, 0x3B5BD4B7u, 0x2882C0C2u, 0x8E1E7FD5u,
    0xE25FBAF7u, 0x44C305E0u, 0x3ADC30B3u, 0x9C408FA4u, 0xF0014A86u, 0x569DF591u,
    0x0C3F2020u, 0xAAA39F37u, 0xC6E25A15u, 0x607EE502u, 0x1E61D051u, 0xB8FD6F46u,
    0xD4BCAA64u, 0x72201573u, 0xF30E828Eu, 0x55923D99u, 0x39D3F8BBu, 0x9F4F47ACu,
    0xE15072FFu, 0x47CCCDE8u, 0x2B8D08CAu, 0x8D11B7DDu, 0xD7B3626Cu, 0x712FDD7Bu,
    0x1D6E1859u, 0xBBF2A74Eu, 0xC5ED921Du, 0x63712D0Au, 0x0F30E828u, 0xA9AC573Fu,
    0xBA75434Au, 0x1CE9FC5Du, 0x70A8397Fu, 0xD6348668u, 0xA82BB33Bu, 0x0EB70C2Cu,
    0x62F6C90Eu, 0xC46A7619u, 0x9EC8A3A8u, 0x38541CBFu, 0x5415D99Du, 0xF289668Au,
    0x8C9653D9u, 0x2A0AECCEu, 0x464B29ECu, 0xE0D796FBu,
};
inline uint32_t crcCursorTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCursorTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// LaneSink: ring of formatted log records; oldest overwritten when full.
class LaneSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashBucketMix(const void* data, size_t n, uint32_t seed = 0x0637D17Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xFB817991u; k = (k << 16) | (k >> 16); k *= 0xCDC3252Fu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x0AF7F69Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xFB817991u; t = (t << 16) | (t >> 16); t *= 0xCDC3252Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChunkRegistryFast: generation-counted resource handles for frame-graph passes.
struct HandleChunkRegistryFast { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class ChunkRegistryFast {
public:
    HandleChunkRegistryFast create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleChunkRegistryFast h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleChunkRegistryFast h) {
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

enum class TileState : uint16_t {
    Ready = 0,
    Unique = 4,
    Sleeping = 8,
    Trigger = 6,
    Culled = 5,
    Predicted = 7,
    Pending = 24,
    Streaming = 9,
    Resident = 10,
    None = 11,
    OneShot = 40,
    Sensor = 22,
    Dirty = 25,
    Authoritative = 26,
    Occluded = 14,
    Stalled = 15,
    Lost = 64,
    Retired = 17,
    Late = 18,
    Reliable = 19,
    Faded = 80,
    Interpolated = 42,
    Clean = 44,
    Corrected = 23,
    Dynamic = 96,
    Closed = 27,
    Ducked = 28,
    Acked = 29,
    Open = 30,
    Resolved = 31,
    Duplicate = 32,
    Ordered = 33,
    Idle = 128,
    Sequenced = 34
};
inline const char* toString(TileState v) {
    switch (v) {
        case TileState::Ready: return "Ready";
        case TileState::Unique: return "Unique";
        case TileState::Sleeping: return "Sleeping";
        case TileState::Trigger: return "Trigger";
        case TileState::Culled: return "Culled";
        case TileState::Predicted: return "Predicted";
        case TileState::Pending: return "Pending";
        case TileState::Streaming: return "Streaming";
        case TileState::Resident: return "Resident";
        case TileState::None: return "None";
        case TileState::OneShot: return "OneShot";
        case TileState::Sensor: return "Sensor";
        case TileState::Dirty: return "Dirty";
        case TileState::Authoritative: return "Authoritative";
        case TileState::Occluded: return "Occluded";
        case TileState::Stalled: return "Stalled";
        case TileState::Lost: return "Lost";
        case TileState::Retired: return "Retired";
        case TileState::Late: return "Late";
        case TileState::Reliable: return "Reliable";
        case TileState::Faded: return "Faded";
        case TileState::Interpolated: return "Interpolated";
        case TileState::Clean: return "Clean";
        case TileState::Corrected: return "Corrected";
        case TileState::Dynamic: return "Dynamic";
        case TileState::Closed: return "Closed";
        case TileState::Ducked: return "Ducked";
        case TileState::Acked: return "Acked";
        case TileState::Open: return "Open";
        case TileState::Resolved: return "Resolved";
        case TileState::Duplicate: return "Duplicate";
        case TileState::Ordered: return "Ordered";
        case TileState::Idle: return "Idle";
        case TileState::Sequenced: return "Sequenced";
    }
    return "?";
}

enum class EpochStateLocal : uint16_t {
    Occluded = 0,
    Active = 1,
    Ducked = 4,
    Faded = 12,
    Staged = 5,
    Predicted = 20,
    Idle = 6,
    Lost = 14,
    Locked = 32,
    Retired = 9,
    Muted = 40,
    Sleeping = 22,
    Sensor = 24,
    Unique = 26
};
inline const char* toString(EpochStateLocal v) {
    switch (v) {
        case EpochStateLocal::Occluded: return "Occluded";
        case EpochStateLocal::Active: return "Active";
        case EpochStateLocal::Ducked: return "Ducked";
        case EpochStateLocal::Faded: return "Faded";
        case EpochStateLocal::Staged: return "Staged";
        case EpochStateLocal::Predicted: return "Predicted";
        case EpochStateLocal::Idle: return "Idle";
        case EpochStateLocal::Lost: return "Lost";
        case EpochStateLocal::Locked: return "Locked";
        case EpochStateLocal::Retired: return "Retired";
        case EpochStateLocal::Muted: return "Muted";
        case EpochStateLocal::Sleeping: return "Sleeping";
        case EpochStateLocal::Sensor: return "Sensor";
        case EpochStateLocal::Unique: return "Unique";
    }
    return "?";
}

// TicketTableSparse: reflected CRC table for polynomial 0x847E843D.
static const uint32_t kTicketTableSparse[256] = {
    0x00000000u, 0x26255236u, 0x4C4AA46Cu, 0x6A6FF65Au, 0x989548D8u, 0xBEB01AEEu,
    0xD4DFECB4u, 0xF2FABE82u, 0x39D799CBu, 0x1FF2CBFDu, 0x759D3DA7u, 0x53B86F91u,
    0xA142D113u, 0x87678325u, 0xED08757Fu, 0xCB2D2749u, 0x73AF3396u, 0x558A61A0u,
    0x3FE597FAu, 0x19C0C5CCu, 0xEB3A7B4Eu, 0xCD1F2978u, 0xA770DF22u, 0x81558D14u,
    0x4A78AA5Du, 0x6C5DF86Bu, 0x06320E31u, 0x20175C07u, 0xD2EDE285u, 0xF4C8B0B3u,
    0x9EA746E9u, 0xB88214DFu, 0xE75E672Cu, 0xC17B351Au, 0xAB14C340u, 0x8D319176u,
    0x7FCB2FF4u, 0x59EE7DC2u, 0x33818B98u, 0x15A4D9AEu, 0xDE89FEE7u, 0xF8ACACD1u,
    0x92C35A8Bu, 0xB4E608BDu, 0x461CB63Fu, 0x6039E409u, 0x0A561253u, 0x2C734065u,
    0x94F154BAu, 0xB2D4068Cu, 0xD8BBF0D6u, 0xFE9EA2E0u, 0x0C641C62u, 0x2A414E54u,
    0x402EB80Eu, 0x660BEA38u, 0xAD26CD71u, 0x8B039F47u, 0xE16C691Du, 0xC7493B2Bu,
    0x35B385A9u, 0x1396D79Fu, 0x79F921C5u, 0x5FDC73F3u, 0xC641C623u, 0xE0649415u,
    0x8A0B624Fu, 0xAC2E3079u, 0x5ED48EFBu, 0x78F1DCCDu, 0x129E2A97u, 0x34BB78A1u,
    0xFF965FE8u, 0xD9B30DDEu, 0xB3DCFB84u, 0x95F9A9B2u, 0x67031730u, 0x41264506u,
    0x2B49B35Cu, 0x0D6CE16Au, 0xB5EEF5B5u, 0x93CBA783u, 0xF9A451D9u, 0xDF8103EFu,
    0x2D7BBD6Du, 0x0B5EEF5Bu, 0x61311901u, 0x47144B37u, 0x8C396C7Eu, 0xAA1C3E48u,
    0xC073C812u, 0xE6569A24u, 0x14AC24A6u, 0x32897690u, 0x58E680CAu, 0x7EC3D2FCu,
    0x211FA10Fu, 0x073AF339u, 0x6D550563u, 0x4B705755u, 0xB98AE9D7u, 0x9FAFBBE1u,
    0xF5C04DBBu, 0xD3E51F8Du, 0x18C838C4u, 0x3EED6AF2u, 0x54829CA8u, 0x72A7CE9Eu,
    0x805D701Cu, 0xA678222Au, 0xCC17D470u, 0xEA328646u, 0x52B09299u, 0x7495C0AFu,
    0x1EFA36F5u, 0x38DF64C3u, 0xCA25DA41u, 0xEC008877u, 0x866F7E2Du, 0xA04A2C1Bu,
    0x6B670B52u, 0x4D425964u, 0x272DAF3Eu, 0x0108FD08u, 0xF3F2438Au, 0xD5D711BCu,
    0xBFB8E7E6u, 0x999DB5D0u, 0x847E843Du, 0xA25BD60Bu, 0xC8342051u, 0xEE117267u,
    0x1CEBCCE5u, 0x3ACE9ED3u, 0x50A16889u, 0x76843ABFu, 0xBDA91DF6u, 0x9B8C4FC0u,
    0xF1E3B99Au, 0xD7C6EBACu, 0x253C552Eu, 0x03190718u, 0x6976F142u, 0x4F53A374u,
    0xF7D1B7ABu, 0xD1F4E59Du, 0xBB9B13C7u, 0x9DBE41F1u, 0x6F44FF73u, 0x4961AD45u,
    0x230E5B1Fu, 0x052B0929u, 0xCE062E60u, 0xE8237C56u, 0x824C8A0Cu, 0xA469D83Au,
    0x569366B8u, 0x70B6348Eu, 0x1AD9C2D4u, 0x3CFC90E2u, 0x6320E311u, 0x4505B127u,
    0x2F6A477Du, 0x094F154Bu, 0xFBB5ABC9u, 0xDD90F9FFu, 0xB7FF0FA5u, 0x91DA5D93u,
    0x5AF77ADAu, 0x7CD228ECu, 0x16BDDEB6u, 0x30988C80u, 0xC2623202u, 0xE4476034u,
    0x8E28966Eu, 0xA80DC458u, 0x108FD087u, 0x36AA82B1u, 0x5CC574EBu, 0x7AE026DDu,
    0x881A985Fu, 0xAE3FCA69u, 0xC4503C33u, 0xE2756E05u, 0x2958494Cu, 0x0F7D1B7Au,
    0x6512ED20u, 0x4337BF16u, 0xB1CD0194u, 0x97E853A2u, 0xFD87A5F8u, 0xDBA2F7CEu,
    0x423F421Eu, 0x641A1028u, 0x0E75E672u, 0x2850B444u, 0xDAAA0AC6u, 0xFC8F58F0u,
    0x96E0AEAAu, 0xB0C5FC9Cu, 0x7BE8DBD5u, 0x5DCD89E3u, 0x37A27FB9u, 0x11872D8Fu,
    0xE37D930Du, 0xC558C13Bu, 0xAF373761u, 0x89126557u, 0x31907188u, 0x17B523BEu,
    0x7DDAD5E4u, 0x5BFF87D2u, 0xA9053950u, 0x8F206B66u, 0xE54F9D3Cu, 0xC36ACF0Au,
    0x0847E843u, 0x2E62BA75u, 0x440D4C2Fu, 0x62281E19u, 0x90D2A09Bu, 0xB6F7F2ADu,
    0xDC9804F7u, 0xFABD56C1u, 0xA5612532u, 0x83447704u, 0xE92B815Eu, 0xCF0ED368u,
    0x3DF46DEAu, 0x1BD13FDCu, 0x71BEC986u, 0x579B9BB0u, 0x9CB6BCF9u, 0xBA93EECFu,
    0xD0FC1895u, 0xF6D94AA3u, 0x0423F421u, 0x2206A617u, 0x4869504Du, 0x6E4C027Bu,
    0xD6CE16A4u, 0xF0EB4492u, 0x9A84B2C8u, 0xBCA1E0FEu, 0x4E5B5E7Cu, 0x687E0C4Au,
    0x0211FA10u, 0x2434A826u, 0xEF198F6Fu, 0xC93CDD59u, 0xA3532B03u, 0x85767935u,
    0x778CC7B7u, 0x51A99581u, 0x3BC663DBu, 0x1DE331EDu,
};
inline uint32_t crcTicketTableSparse(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTicketTableSparse[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// BoneSink: ring of formatted log records; oldest overwritten when full.
class BoneSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 256];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 256 ? head_ : 256; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// SpanRegistryLite: generation-counted resource handles for frame-graph passes.
struct HandleSpanRegistryLite { uint32_t index : 24; uint32_t gen : 10; };
template <typename T>
class SpanRegistryLite {
public:
    HandleSpanRegistryLite create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleSpanRegistryLite h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleSpanRegistryLite h) {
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
