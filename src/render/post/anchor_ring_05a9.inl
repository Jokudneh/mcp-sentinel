// src/render/post/anchor_ring_05a9.inl
// ath engine 41.30-beta -- render/post
#include <new>
#include <cstdint>
#include <thread>
#include <cstdlib>
#include <condition_variable>
#include <array>
#include <algorithm>
#include <cstddef>
#include "ath/net/socket_map_0fe9.h"
#include "ath/core/island_store_06b7.h"

namespace ath::render {

static constexpr const char* kBuild_05a9 = "41.30-beta";

inline uint32_t hashAnchorMixLite(const void* data, size_t n, uint32_t seed = 0xDF0DA90Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xFE1EEB83u; k = (k << 15) | (k >> 17); k *= 0x242F04F1u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x58E43F51u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xFE1EEB83u; t = (t << 15) | (t >> 17); t *= 0x242F04F1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SocketRegistry: generation-counted resource handles for frame-graph passes.
struct HandleSocketRegistry { uint32_t index : 24; uint32_t gen : 10; };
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

// ChunkVecDense: 3-component vector helpers.
struct ChunkVecDense { float x, y, z; };
inline ChunkVecDense operator+(ChunkVecDense a, ChunkVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChunkVecDense operator-(ChunkVecDense a, ChunkVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChunkVecDense operator*(ChunkVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChunkVecDense a, ChunkVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChunkVecDense cross(ChunkVecDense a, ChunkVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChunkVecDense a) { return std::sqrt(dot(a, a)); }
inline ChunkVecDense normalize(ChunkVecDense a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ChunkVecDense{0, 0, 0}; }
inline ChunkVecDense lerp(ChunkVecDense a, ChunkVecDense b, float t) { return a + (b - a) * t; }

enum class CellStatePacked : uint16_t {
    Idle = 0,
    Occluded = 4,
    Ducked = 8,
    Kinematic = 3,
    Trigger = 16,
    Ordered = 10,
    Unreliable = 6,
    Static = 7,
    Staged = 32,
    Lost = 9,
    Predicted = 11,
    Acked = 12,
    Evicted = 24,
    Open = 52,
    Sensor = 14,
    Dirty = 60,
    Corrected = 17,
    Active = 18,
    Pending = 36,
    Awake = 38,
    Resident = 40,
    Unique = 21,
    Resolved = 22,
    Queued = 46
};
inline const char* toString(CellStatePacked v) {
    switch (v) {
        case CellStatePacked::Idle: return "Idle";
        case CellStatePacked::Occluded: return "Occluded";
        case CellStatePacked::Ducked: return "Ducked";
        case CellStatePacked::Kinematic: return "Kinematic";
        case CellStatePacked::Trigger: return "Trigger";
        case CellStatePacked::Ordered: return "Ordered";
        case CellStatePacked::Unreliable: return "Unreliable";
        case CellStatePacked::Static: return "Static";
        case CellStatePacked::Staged: return "Staged";
        case CellStatePacked::Lost: return "Lost";
        case CellStatePacked::Predicted: return "Predicted";
        case CellStatePacked::Acked: return "Acked";
        case CellStatePacked::Evicted: return "Evicted";
        case CellStatePacked::Open: return "Open";
        case CellStatePacked::Sensor: return "Sensor";
        case CellStatePacked::Dirty: return "Dirty";
        case CellStatePacked::Corrected: return "Corrected";
        case CellStatePacked::Active: return "Active";
        case CellStatePacked::Pending: return "Pending";
        case CellStatePacked::Awake: return "Awake";
        case CellStatePacked::Resident: return "Resident";
        case CellStatePacked::Unique: return "Unique";
        case CellStatePacked::Resolved: return "Resolved";
        case CellStatePacked::Queued: return "Queued";
    }
    return "?";
}

// BoneRegistryPacked: generation-counted resource handles for frame-graph passes.
struct HandleBoneRegistryPacked { uint32_t index : 24; uint32_t gen : 10; };
template <typename T>
class BoneRegistryPacked {
public:
    HandleBoneRegistryPacked create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleBoneRegistryPacked h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleBoneRegistryPacked h) {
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

inline uint32_t hashLaneMixSparse(const void* data, size_t n, uint32_t seed = 0x03366F67u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7EBBCA81u; k = (k << 16) | (k >> 16); k *= 0x857428E3u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xC65C8DE6u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7EBBCA81u; t = (t << 16) | (t >> 16); t *= 0x857428E3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// HandleRegistryOrdered: generation-counted resource handles for frame-graph passes.
struct HandleHandleRegistryOrdered { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class HandleRegistryOrdered {
public:
    HandleHandleRegistryOrdered create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleHandleRegistryOrdered h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleHandleRegistryOrdered h) {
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

enum class ContactModeEx : uint16_t {
    Predicted = 0,
    Late = 1,
    Ready = 2,
    Trigger = 3,
    Staged = 4,
    Sensor = 20,
    Ordered = 6,
    Occluded = 28,
    Static = 8,
    Culled = 18,
    Stalled = 10,
    Resolved = 22,
    Evicted = 48,
    Dirty = 52,
    OneShot = 14,
    Streaming = 60,
    Locked = 32,
    Queued = 17,
    Sleeping = 72,
    Open = 76,
    Dynamic = 21,
    Looping = 42,
    Active = 88
};
inline const char* toString(ContactModeEx v) {
    switch (v) {
        case ContactModeEx::Predicted: return "Predicted";
        case ContactModeEx::Late: return "Late";
        case ContactModeEx::Ready: return "Ready";
        case ContactModeEx::Trigger: return "Trigger";
        case ContactModeEx::Staged: return "Staged";
        case ContactModeEx::Sensor: return "Sensor";
        case ContactModeEx::Ordered: return "Ordered";
        case ContactModeEx::Occluded: return "Occluded";
        case ContactModeEx::Static: return "Static";
        case ContactModeEx::Culled: return "Culled";
        case ContactModeEx::Stalled: return "Stalled";
        case ContactModeEx::Resolved: return "Resolved";
        case ContactModeEx::Evicted: return "Evicted";
        case ContactModeEx::Dirty: return "Dirty";
        case ContactModeEx::OneShot: return "OneShot";
        case ContactModeEx::Streaming: return "Streaming";
        case ContactModeEx::Locked: return "Locked";
        case ContactModeEx::Queued: return "Queued";
        case ContactModeEx::Sleeping: return "Sleeping";
        case ContactModeEx::Open: return "Open";
        case ContactModeEx::Dynamic: return "Dynamic";
        case ContactModeEx::Looping: return "Looping";
        case ContactModeEx::Active: return "Active";
    }
    return "?";
}

inline uint32_t hashSlotMix(const void* data, size_t n, uint32_t seed = 0x0605FA58u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD6B79A93u; k = (k << 11) | (k >> 21); k *= 0x13E5D07Bu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x973792BDu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD6B79A93u; t = (t << 11) | (t >> 21); t *= 0x13E5D07Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class FenceKind : uint16_t {
    Draining = 0,
    Active = 1,
    Retired = 2,
    Unique = 3,
    Unreliable = 4,
    Ready = 20,
    Idle = 24,
    Kinematic = 7,
    None = 32,
    Awake = 18,
    Duplicate = 10,
    Trigger = 11,
    Looping = 12,
    Ordered = 13
};
inline const char* toString(FenceKind v) {
    switch (v) {
        case FenceKind::Draining: return "Draining";
        case FenceKind::Active: return "Active";
        case FenceKind::Retired: return "Retired";
        case FenceKind::Unique: return "Unique";
        case FenceKind::Unreliable: return "Unreliable";
        case FenceKind::Ready: return "Ready";
        case FenceKind::Idle: return "Idle";
        case FenceKind::Kinematic: return "Kinematic";
        case FenceKind::None: return "None";
        case FenceKind::Awake: return "Awake";
        case FenceKind::Duplicate: return "Duplicate";
        case FenceKind::Trigger: return "Trigger";
        case FenceKind::Looping: return "Looping";
        case FenceKind::Ordered: return "Ordered";
    }
    return "?";
}

inline uint32_t hashTokenMixStable(const void* data, size_t n, uint32_t seed = 0x826919A1u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x873BB70Fu; k = (k << 12) | (k >> 20); k *= 0x01A3C29Fu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x8FF623D8u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x873BB70Fu; t = (t << 12) | (t >> 20); t *= 0x01A3C29Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class CellMode : uint16_t {
    Staged = 0,
    Resolved = 1,
    Ready = 8,
    Closed = 3,
    Sequenced = 4,
    Evicted = 10,
    Pending = 6,
    Streaming = 7,
    Culled = 9,
    Idle = 36,
    Lost = 20,
    OneShot = 11,
    Reliable = 12,
    Sensor = 13,
    None = 56,
    Corrected = 60,
    Occluded = 32,
    Unique = 17,
    Resident = 18,
    Trigger = 19,
    Sleeping = 21,
    Awake = 22,
    Authoritative = 23,
    Acked = 24,
    Shared = 25,
    Ducked = 50,
    Locked = 52,
    Retired = 54,
    Looping = 57,
    Unreliable = 58
};
inline const char* toString(CellMode v) {
    switch (v) {
        case CellMode::Staged: return "Staged";
        case CellMode::Resolved: return "Resolved";
        case CellMode::Ready: return "Ready";
        case CellMode::Closed: return "Closed";
        case CellMode::Sequenced: return "Sequenced";
        case CellMode::Evicted: return "Evicted";
        case CellMode::Pending: return "Pending";
        case CellMode::Streaming: return "Streaming";
        case CellMode::Culled: return "Culled";
        case CellMode::Idle: return "Idle";
        case CellMode::Lost: return "Lost";
        case CellMode::OneShot: return "OneShot";
        case CellMode::Reliable: return "Reliable";
        case CellMode::Sensor: return "Sensor";
        case CellMode::None: return "None";
        case CellMode::Corrected: return "Corrected";
        case CellMode::Occluded: return "Occluded";
        case CellMode::Unique: return "Unique";
        case CellMode::Resident: return "Resident";
        case CellMode::Trigger: return "Trigger";
        case CellMode::Sleeping: return "Sleeping";
        case CellMode::Awake: return "Awake";
        case CellMode::Authoritative: return "Authoritative";
        case CellMode::Acked: return "Acked";
        case CellMode::Shared: return "Shared";
        case CellMode::Ducked: return "Ducked";
        case CellMode::Locked: return "Locked";
        case CellMode::Retired: return "Retired";
        case CellMode::Looping: return "Looping";
        case CellMode::Unreliable: return "Unreliable";
    }
    return "?";
}

// BoneTableLinear: reflected CRC table for polynomial 0xAF9040AB.
static const uint32_t kBoneTableLinear[256] = {
    0x00000000u, 0xF1400577u, 0xBDA08BB9u, 0x4CE08ECEu, 0x24619625u, 0xD5219352u,
    0x99C11D9Cu, 0x688118EBu, 0x48C32C4Au, 0xB983293Du, 0xF563A7F3u, 0x0423A284u,
    0x6CA2BA6Fu, 0x9DE2BF18u, 0xD10231D6u, 0x204234A1u, 0x91865894u, 0x60C65DE3u,
    0x2C26D32Du, 0xDD66D65Au, 0xB5E7CEB1u, 0x44A7CBC6u, 0x08474508u, 0xF907407Fu,
    0xD94574DEu, 0x280571A9u, 0x64E5FF67u, 0x95A5FA10u, 0xFD24E2FBu, 0x0C64E78Cu,
    0x40846942u, 0xB1C46C35u, 0x7C2C307Fu, 0x8D6C3508u, 0xC18CBBC6u, 0x30CCBEB1u,
    0x584DA65Au, 0xA90DA32Du, 0xE5ED2DE3u, 0x14AD2894u, 0x34EF1C35u, 0xC5AF1942u,
    0x894F978Cu, 0x780F92FBu, 0x108E8A10u, 0xE1CE8F67u, 0xAD2E01A9u, 0x5C6E04DEu,
    0xEDAA68EBu, 0x1CEA6D9Cu, 0x500AE352u, 0xA14AE625u, 0xC9CBFECEu, 0x388BFBB9u,
    0x746B7577u, 0x852B7000u, 0xA56944A1u, 0x542941D6u, 0x18C9CF18u, 0xE989CA6Fu,
    0x8108D284u, 0x7048D7F3u, 0x3CA8593Du, 0xCDE85C4Au, 0xF85860FEu, 0x09186589u,
    0x45F8EB47u, 0xB4B8EE30u, 0xDC39F6DBu, 0x2D79F3ACu, 0x61997D62u, 0x90D97815u,
    0xB09B4CB4u, 0x41DB49C3u, 0x0D3BC70Du, 0xFC7BC27Au, 0x94FADA91u, 0x65BADFE6u,
    0x295A5128u, 0xD81A545Fu, 0x69DE386Au, 0x989E3D1Du, 0xD47EB3D3u, 0x253EB6A4u,
    0x4DBFAE4Fu, 0xBCFFAB38u, 0xF01F25F6u, 0x015F2081u, 0x211D1420u, 0xD05D1157u,
    0x9CBD9F99u, 0x6DFD9AEEu, 0x057C8205u, 0xF43C8772u, 0xB8DC09BCu, 0x499C0CCBu,
    0x84745081u, 0x753455F6u, 0x39D4DB38u, 0xC894DE4Fu, 0xA015C6A4u, 0x5155C3D3u,
    0x1DB54D1Du, 0xECF5486Au, 0xCCB77CCBu, 0x3DF779BCu, 0x7117F772u, 0x8057F205u,
    0xE8D6EAEEu, 0x1996EF99u, 0x55766157u, 0xA4366420u, 0x15F20815u, 0xE4B20D62u,
    0xA85283ACu, 0x591286DBu, 0x31939E30u, 0xC0D39B47u, 0x8C331589u, 0x7D7310FEu,
    0x5D31245Fu, 0xAC712128u, 0xE091AFE6u, 0x11D1AA91u, 0x7950B27Au, 0x8810B70Du,
    0xC4F039C3u, 0x35B03CB4u, 0xAF9040ABu, 0x5ED045DCu, 0x1230CB12u, 0xE370CE65u,
    0x8BF1D68Eu, 0x7AB1D3F9u, 0x36515D37u, 0xC7115840u, 0xE7536CE1u, 0x16136996u,
    0x5AF3E758u, 0xABB3E22Fu, 0xC332FAC4u, 0x3272FFB3u, 0x7E92717Du, 0x8FD2740Au,
    0x3E16183Fu, 0xCF561D48u, 0x83B69386u, 0x72F696F1u, 0x1A778E1Au, 0xEB378B6Du,
    0xA7D705A3u, 0x569700D4u, 0x76D53475u, 0x87953102u, 0xCB75BFCCu, 0x3A35BABBu,
    0x52B4A250u, 0xA3F4A727u, 0xEF1429E9u, 0x1E542C9Eu, 0xD3BC70D4u, 0x22FC75A3u,
    0x6E1CFB6Du, 0x9F5CFE1Au, 0xF7DDE6F1u, 0x069DE386u, 0x4A7D6D48u, 0xBB3D683Fu,
    0x9B7F5C9Eu, 0x6A3F59E9u, 0x26DFD727u, 0xD79FD250u, 0xBF1ECABBu, 0x4E5ECFCCu,
    0x02BE4102u, 0xF3FE4475u, 0x423A2840u, 0xB37A2D37u, 0xFF9AA3F9u, 0x0EDAA68Eu,
    0x665BBE65u, 0x971BBB12u, 0xDBFB35DCu, 0x2ABB30ABu, 0x0AF9040Au, 0xFBB9017Du,
    0xB7598FB3u, 0x46198AC4u, 0x2E98922Fu, 0xDFD89758u, 0x93381996u, 0x62781CE1u,
    0x57C82055u, 0xA6882522u, 0xEA68ABECu, 0x1B28AE9Bu, 0x73A9B670u, 0x82E9B307u,
    0xCE093DC9u, 0x3F4938BEu, 0x1F0B0C1Fu, 0xEE4B0968u, 0xA2AB87A6u, 0x53EB82D1u,
    0x3B6A9A3Au, 0xCA2A9F4Du, 0x86CA1183u, 0x778A14F4u, 0xC64E78C1u, 0x370E7DB6u,
    0x7BEEF378u, 0x8AAEF60Fu, 0xE22FEEE4u, 0x136FEB93u, 0x5F8F655Du, 0xAECF602Au,
    0x8E8D548Bu, 0x7FCD51FCu, 0x332DDF32u, 0xC26DDA45u, 0xAAECC2AEu, 0x5BACC7D9u,
    0x174C4917u, 0xE60C4C60u, 0x2BE4102Au, 0xDAA4155Du, 0x96449B93u, 0x67049EE4u,
    0x0F85860Fu, 0xFEC58378u, 0xB2250DB6u, 0x436508C1u, 0x63273C60u, 0x92673917u,
    0xDE87B7D9u, 0x2FC7B2AEu, 0x4746AA45u, 0xB606AF32u, 0xFAE621FCu, 0x0BA6248Bu,
    0xBA6248BEu, 0x4B224DC9u, 0x07C2C307u, 0xF682C670u, 0x9E03DE9Bu, 0x6F43DBECu,
    0x23A35522u, 0xD2E35055u, 0xF2A164F4u, 0x03E16183u, 0x4F01EF4Du, 0xBE41EA3Au,
    0xD6C0F2D1u, 0x2780F7A6u, 0x6B607968u, 0x9A207C1Fu,
};
inline uint32_t crcBoneTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBoneTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashSocketMixLite(const void* data, size_t n, uint32_t seed = 0x05E6C91Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE845ADCDu; k = (k << 17) | (k >> 15); k *= 0x79894A2Bu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x71D9A0D7u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE845ADCDu; t = (t << 17) | (t >> 15); t *= 0x79894A2Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashPacketMixLocal(const void* data, size_t n, uint32_t seed = 0x4D730A66u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDE5CFD0Du; k = (k << 12) | (k >> 20); k *= 0x365CE5A9u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xEF6E9613u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDE5CFD0Du; t = (t << 12) | (t >> 20); t *= 0x365CE5A9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashChunkMix(const void* data, size_t n, uint32_t seed = 0xB3D7D88Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8D33B183u; k = (k << 13) | (k >> 19); k *= 0x5C534187u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x11AF90B7u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8D33B183u; t = (t << 13) | (t >> 19); t *= 0x5C534187u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class FrameMode : uint16_t {
    Ducked = 0,
    Awake = 4,
    Reliable = 2,
    Sensor = 12,
    Locked = 5,
    Kinematic = 6,
    Unreliable = 7,
    Resolved = 8,
    Predicted = 16,
    Culled = 9,
    Dirty = 10,
    Active = 11,
    Acked = 24,
    None = 26,
    Unique = 28,
    Sequenced = 60,
    Lost = 17,
    Pending = 68,
    Ordered = 18,
    Authoritative = 19,
    OneShot = 40,
    Evicted = 21,
    Clean = 88,
    Open = 23,
    Queued = 96,
    Staged = 25,
    Corrected = 52,
    Muted = 54,
    Occluded = 29,
    Looping = 30,
    Shared = 61,
    Stalled = 62,
    Idle = 64,
    Static = 132,
    Ready = 69,
    Trigger = 35
};
inline const char* toString(FrameMode v) {
    switch (v) {
        case FrameMode::Ducked: return "Ducked";
        case FrameMode::Awake: return "Awake";
        case FrameMode::Reliable: return "Reliable";
        case FrameMode::Sensor: return "Sensor";
        case FrameMode::Locked: return "Locked";
        case FrameMode::Kinematic: return "Kinematic";
        case FrameMode::Unreliable: return "Unreliable";
        case FrameMode::Resolved: return "Resolved";
        case FrameMode::Predicted: return "Predicted";
        case FrameMode::Culled: return "Culled";
        case FrameMode::Dirty: return "Dirty";
        case FrameMode::Active: return "Active";
        case FrameMode::Acked: return "Acked";
        case FrameMode::None: return "None";
        case FrameMode::Unique: return "Unique";
        case FrameMode::Sequenced: return "Sequenced";
        case FrameMode::Lost: return "Lost";
        case FrameMode::Pending: return "Pending";
        case FrameMode::Ordered: return "Ordered";
        case FrameMode::Authoritative: return "Authoritative";
        case FrameMode::OneShot: return "OneShot";
        case FrameMode::Evicted: return "Evicted";
        case FrameMode::Clean: return "Clean";
        case FrameMode::Open: return "Open";
        case FrameMode::Queued: return "Queued";
        case FrameMode::Staged: return "Staged";
        case FrameMode::Corrected: return "Corrected";
        case FrameMode::Muted: return "Muted";
        case FrameMode::Occluded: return "Occluded";
        case FrameMode::Looping: return "Looping";
        case FrameMode::Shared: return "Shared";
        case FrameMode::Stalled: return "Stalled";
        case FrameMode::Idle: return "Idle";
        case FrameMode::Static: return "Static";
        case FrameMode::Ready: return "Ready";
        case FrameMode::Trigger: return "Trigger";
    }
    return "?";
}

// IslandRegistryShared: generation-counted resource handles for frame-graph passes.
struct HandleIslandRegistryShared { uint32_t index : 22; uint32_t gen : 8; };
template <typename T>
class IslandRegistryShared {
public:
    HandleIslandRegistryShared create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleIslandRegistryShared h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleIslandRegistryShared h) {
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

// IslandRegistryStable: generation-counted resource handles for frame-graph passes.
struct HandleIslandRegistryStable { uint32_t index : 24; uint32_t gen : 12; };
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

// ChunkVec: 3-component vector helpers.
struct ChunkVec { float x, y, z; };
inline ChunkVec operator+(ChunkVec a, ChunkVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChunkVec operator-(ChunkVec a, ChunkVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChunkVec operator*(ChunkVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChunkVec a, ChunkVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChunkVec cross(ChunkVec a, ChunkVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChunkVec a) { return std::sqrt(dot(a, a)); }
inline ChunkVec normalize(ChunkVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ChunkVec{0, 0, 0}; }
inline ChunkVec lerp(ChunkVec a, ChunkVec b, float t) { return a + (b - a) * t; }

enum class CursorStateLinear : uint16_t {
    Faded = 0,
    Queued = 4,
    Idle = 8,
    Stalled = 3,
    Staged = 16,
    Resolved = 5,
    None = 12,
    Trigger = 28,
    Lost = 32,
    Kinematic = 9,
    Sequenced = 20,
    Duplicate = 44,
    Clean = 13,
    Reliable = 14,
    Ready = 15,
    Resident = 60,
    Sensor = 17,
    Ordered = 34,
    Occluded = 36,
    Locked = 76,
    Retired = 21,
    Streaming = 22,
    Late = 23,
    Static = 24,
    Corrected = 25,
    Interpolated = 26,
    Muted = 27,
    Dirty = 108,
    Culled = 29,
    Visible = 116
};
inline const char* toString(CursorStateLinear v) {
    switch (v) {
        case CursorStateLinear::Faded: return "Faded";
        case CursorStateLinear::Queued: return "Queued";
        case CursorStateLinear::Idle: return "Idle";
        case CursorStateLinear::Stalled: return "Stalled";
        case CursorStateLinear::Staged: return "Staged";
        case CursorStateLinear::Resolved: return "Resolved";
        case CursorStateLinear::None: return "None";
        case CursorStateLinear::Trigger: return "Trigger";
        case CursorStateLinear::Lost: return "Lost";
        case CursorStateLinear::Kinematic: return "Kinematic";
        case CursorStateLinear::Sequenced: return "Sequenced";
        case CursorStateLinear::Duplicate: return "Duplicate";
        case CursorStateLinear::Clean: return "Clean";
        case CursorStateLinear::Reliable: return "Reliable";
        case CursorStateLinear::Ready: return "Ready";
        case CursorStateLinear::Resident: return "Resident";
        case CursorStateLinear::Sensor: return "Sensor";
        case CursorStateLinear::Ordered: return "Ordered";
        case CursorStateLinear::Occluded: return "Occluded";
        case CursorStateLinear::Locked: return "Locked";
        case CursorStateLinear::Retired: return "Retired";
        case CursorStateLinear::Streaming: return "Streaming";
        case CursorStateLinear::Late: return "Late";
        case CursorStateLinear::Static: return "Static";
        case CursorStateLinear::Corrected: return "Corrected";
        case CursorStateLinear::Interpolated: return "Interpolated";
        case CursorStateLinear::Muted: return "Muted";
        case CursorStateLinear::Dirty: return "Dirty";
        case CursorStateLinear::Culled: return "Culled";
        case CursorStateLinear::Visible: return "Visible";
    }
    return "?";
}

enum class SlotStateShared : uint16_t {
    Closed = 0,
    Active = 4,
    Duplicate = 8,
    Ducked = 6,
    Muted = 9,
    Awake = 5,
    Stalled = 7,
    Ready = 28,
    Trigger = 10,
    Ordered = 11,
    Resident = 12,
    Staged = 44,
    Sleeping = 13,
    Authoritative = 26
};
inline const char* toString(SlotStateShared v) {
    switch (v) {
        case SlotStateShared::Closed: return "Closed";
        case SlotStateShared::Active: return "Active";
        case SlotStateShared::Duplicate: return "Duplicate";
        case SlotStateShared::Ducked: return "Ducked";
        case SlotStateShared::Muted: return "Muted";
        case SlotStateShared::Awake: return "Awake";
        case SlotStateShared::Stalled: return "Stalled";
        case SlotStateShared::Ready: return "Ready";
        case SlotStateShared::Trigger: return "Trigger";
        case SlotStateShared::Ordered: return "Ordered";
        case SlotStateShared::Resident: return "Resident";
        case SlotStateShared::Staged: return "Staged";
        case SlotStateShared::Sleeping: return "Sleeping";
        case SlotStateShared::Authoritative: return "Authoritative";
    }
    return "?";
}

inline uint32_t hashRegionMixShared(const void* data, size_t n, uint32_t seed = 0x328FFB40u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9E6FA92Du; k = (k << 13) | (k >> 19); k *= 0x1E182FBDu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x794FB853u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9E6FA92Du; t = (t << 13) | (t >> 19); t *= 0x1E182FBDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BoneTablePacked: reflected CRC table for polynomial 0x5E648031.
static const uint32_t kBoneTablePacked[256] = {
    0x00000000u, 0x0D1CA704u, 0x1A394E08u, 0x1725E90Cu, 0x34729C10u, 0x396E3B14u,
    0x2E4BD218u, 0x2357751Cu, 0x68E53820u, 0x65F99F24u, 0x72DC7628u, 0x7FC0D12Cu,
    0x5C97A430u, 0x518B0334u, 0x46AEEA38u, 0x4BB24D3Cu, 0x6D037023u, 0x601FD727u,
    0x773A3E2Bu, 0x7A26992Fu, 0x5971EC33u, 0x546D4B37u, 0x4348A23Bu, 0x4E54053Fu,
    0x05E64803u, 0x08FAEF07u, 0x1FDF060Bu, 0x12C3A10Fu, 0x3194D413u, 0x3C887317u,
    0x2BAD9A1Bu, 0x26B13D1Fu, 0x66CFE025u, 0x6BD34721u, 0x7CF6AE2Du, 0x71EA0929u,
    0x52BD7C35u, 0x5FA1DB31u, 0x4884323Du, 0x45989539u, 0x0E2AD805u, 0x03367F01u,
    0x1413960Du, 0x190F3109u, 0x3A584415u, 0x3744E311u, 0x20610A1Du, 0x2D7DAD19u,
    0x0BCC9006u, 0x06D03702u, 0x11F5DE0Eu, 0x1CE9790Au, 0x3FBE0C16u, 0x32A2AB12u,
    0x2587421Eu, 0x289BE51Au, 0x6329A826u, 0x6E350F22u, 0x7910E62Eu, 0x740C412Au,
    0x575B3436u, 0x5A479332u, 0x4D627A3Eu, 0x407EDD3Au, 0x7156C029u, 0x7C4A672Du,
    0x6B6F8E21u, 0x66732925u, 0x45245C39u, 0x4838FB3Du, 0x5F1D1231u, 0x5201B535u,
    0x19B3F809u, 0x14AF5F0Du, 0x038AB601u, 0x0E961105u, 0x2DC16419u, 0x20DDC31Du,
    0x37F82A11u, 0x3AE48D15u, 0x1C55B00Au, 0x1149170Eu, 0x066CFE02u, 0x0B705906u,
    0x28272C1Au, 0x253B8B1Eu, 0x321E6212u, 0x3F02C516u, 0x74B0882Au, 0x79AC2F2Eu,
    0x6E89C622u, 0x63956126u, 0x40C2143Au, 0x4DDEB33Eu, 0x5AFB5A32u, 0x57E7FD36u,
    0x1799200Cu, 0x1A858708u, 0x0DA06E04u, 0x00BCC900u, 0x23EBBC1Cu, 0x2EF71B18u,
    0x39D2F214u, 0x34CE5510u, 0x7F7C182Cu, 0x7260BF28u, 0x65455624u, 0x6859F120u,
    0x4B0E843Cu, 0x46122338u, 0x5137CA34u, 0x5C2B6D30u, 0x7A9A502Fu, 0x7786F72Bu,
    0x60A31E27u, 0x6DBFB923u, 0x4EE8CC3Fu, 0x43F46B3Bu, 0x54D18237u, 0x59CD2533u,
    0x127F680Fu, 0x1F63CF0Bu, 0x08462607u, 0x055A8103u, 0x260DF41Fu, 0x2B11531Bu,
    0x3C34BA17u, 0x31281D13u, 0x5E648031u, 0x53782735u, 0x445DCE39u, 0x4941693Du,
    0x6A161C21u, 0x670ABB25u, 0x702F5229u, 0x7D33F52Du, 0x3681B811u, 0x3B9D1F15u,
    0x2CB8F619u, 0x21A4511Du, 0x02F32401u, 0x0FEF8305u, 0x18CA6A09u, 0x15D6CD0Du,
    0x3367F012u, 0x3E7B5716u, 0x295EBE1Au, 0x2442191Eu, 0x07156C02u, 0x0A09CB06u,
    0x1D2C220Au, 0x1030850Eu, 0x5B82C832u, 0x569E6F36u, 0x41BB863Au, 0x4CA7213Eu,
    0x6FF05422u, 0x62ECF326u, 0x75C91A2Au, 0x78D5BD2Eu, 0x38AB6014u, 0x35B7C710u,
    0x22922E1Cu, 0x2F8E8918u, 0x0CD9FC04u, 0x01C55B00u, 0x16E0B20Cu, 0x1BFC1508u,
    0x504E5834u, 0x5D52FF30u, 0x4A77163Cu, 0x476BB138u, 0x643CC424u, 0x69206320u,
    0x7E058A2Cu, 0x73192D28u, 0x55A81037u, 0x58B4B733u, 0x4F915E3Fu, 0x428DF93Bu,
    0x61DA8C27u, 0x6CC62B23u, 0x7BE3C22Fu, 0x76FF652Bu, 0x3D4D2817u, 0x30518F13u,
    0x2774661Fu, 0x2A68C11Bu, 0x093FB407u, 0x04231303u, 0x1306FA0Fu, 0x1E1A5D0Bu,
    0x2F324018u, 0x222EE71Cu, 0x350B0E10u, 0x3817A914u, 0x1B40DC08u, 0x165C7B0Cu,
    0x01799200u, 0x0C653504u, 0x47D77838u, 0x4ACBDF3Cu, 0x5DEE3630u, 0x50F29134u,
    0x73A5E428u, 0x7EB9432Cu, 0x699CAA20u, 0x64800D24u, 0x4231303Bu, 0x4F2D973Fu,
    0x58087E33u, 0x5514D937u, 0x7643AC2Bu, 0x7B5F0B2Fu, 0x6C7AE223u, 0x61664527u,
    0x2AD4081Bu, 0x27C8AF1Fu, 0x30ED4613u, 0x3DF1E117u, 0x1EA6940Bu, 0x13BA330Fu,
    0x049FDA03u, 0x09837D07u, 0x49FDA03Du, 0x44E10739u, 0x53C4EE35u, 0x5ED84931u,
    0x7D8F3C2Du, 0x70939B29u, 0x67B67225u, 0x6AAAD521u, 0x2118981Du, 0x2C043F19u,
    0x3B21D615u, 0x363D7111u, 0x156A040Du, 0x1876A309u, 0x0F534A05u, 0x024FED01u,
    0x24FED01Eu, 0x29E2771Au, 0x3EC79E16u, 0x33DB3912u, 0x108C4C0Eu, 0x1D90EB0Au,
    0x0AB50206u, 0x07A9A502u, 0x4C1BE83Eu, 0x41074F3Au, 0x5622A636u, 0x5B3E0132u,
    0x7869742Eu, 0x7575D32Au, 0x62503A26u, 0x6F4C9D22u,
};
inline uint32_t crcBoneTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBoneTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::render
