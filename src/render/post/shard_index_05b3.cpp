// src/render/post/shard_index_05b3.cpp
// ath engine 41.30-beta -- render/post
#include <cstdlib>
#include <mutex>
#include <atomic>
#include <cstdint>
#include <cmath>
#include <memory>
#include "ath/core/bucket_cache_038c.h"
#include "ath/core/shard_allocator_0684.h"

namespace ath::render {

static constexpr const char* kBuild_05b3 = "41.30-beta";

enum class ProbeKind : uint16_t {
    Duplicate = 0,
    Retired = 4,
    Reliable = 2,
    Closed = 6,
    Late = 16,
    Ready = 5,
    Sleeping = 12,
    Dirty = 7,
    Awake = 17,
    Idle = 9,
    Unreliable = 20,
    Muted = 22,
    Active = 13,
    Dynamic = 14,
    Static = 15,
    Ducked = 30,
    Acked = 64,
    Locked = 34,
    Staged = 18,
    Clean = 19,
    Corrected = 40,
    Unique = 21,
    Stalled = 44,
    OneShot = 23,
    Trigger = 24
};
inline const char* toString(ProbeKind v) {
    switch (v) {
        case ProbeKind::Duplicate: return "Duplicate";
        case ProbeKind::Retired: return "Retired";
        case ProbeKind::Reliable: return "Reliable";
        case ProbeKind::Closed: return "Closed";
        case ProbeKind::Late: return "Late";
        case ProbeKind::Ready: return "Ready";
        case ProbeKind::Sleeping: return "Sleeping";
        case ProbeKind::Dirty: return "Dirty";
        case ProbeKind::Awake: return "Awake";
        case ProbeKind::Idle: return "Idle";
        case ProbeKind::Unreliable: return "Unreliable";
        case ProbeKind::Muted: return "Muted";
        case ProbeKind::Active: return "Active";
        case ProbeKind::Dynamic: return "Dynamic";
        case ProbeKind::Static: return "Static";
        case ProbeKind::Ducked: return "Ducked";
        case ProbeKind::Acked: return "Acked";
        case ProbeKind::Locked: return "Locked";
        case ProbeKind::Staged: return "Staged";
        case ProbeKind::Clean: return "Clean";
        case ProbeKind::Corrected: return "Corrected";
        case ProbeKind::Unique: return "Unique";
        case ProbeKind::Stalled: return "Stalled";
        case ProbeKind::OneShot: return "OneShot";
        case ProbeKind::Trigger: return "Trigger";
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

inline uint32_t hashBatchMix(const void* data, size_t n, uint32_t seed = 0x6D2ACB30u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x17C79025u; k = (k << 16) | (k >> 16); k *= 0x98A329C1u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x848F8936u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x17C79025u; t = (t << 16) | (t >> 16); t *= 0x98A329C1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PixelTable: reflected CRC table for polynomial 0xED05C29F.
static const uint32_t kPixelTable[256] = {
    0x00000000u, 0x99E93F5Fu, 0xE9D9FB81u, 0x7030C4DEu, 0x09B8723Du, 0x90514D62u,
    0xE06189BCu, 0x7988B6E3u, 0x1370E47Au, 0x8A99DB25u, 0xFAA91FFBu, 0x634020A4u,
    0x1AC89647u, 0x8321A918u, 0xF3116DC6u, 0x6AF85299u, 0x26E1C8F4u, 0xBF08F7ABu,
    0xCF383375u, 0x56D10C2Au, 0x2F59BAC9u, 0xB6B08596u, 0xC6804148u, 0x5F697E17u,
    0x35912C8Eu, 0xAC7813D1u, 0xDC48D70Fu, 0x45A1E850u, 0x3C295EB3u, 0xA5C061ECu,
    0xD5F0A532u, 0x4C199A6Du, 0x4DC391E8u, 0xD42AAEB7u, 0xA41A6A69u, 0x3DF35536u,
    0x447BE3D5u, 0xDD92DC8Au, 0xADA21854u, 0x344B270Bu, 0x5EB37592u, 0xC75A4ACDu,
    0xB76A8E13u, 0x2E83B14Cu, 0x570B07AFu, 0xCEE238F0u, 0xBED2FC2Eu, 0x273BC371u,
    0x6B22591Cu, 0xF2CB6643u, 0x82FBA29Du, 0x1B129DC2u, 0x629A2B21u, 0xFB73147Eu,
    0x8B43D0A0u, 0x12AAEFFFu, 0x7852BD66u, 0xE1BB8239u, 0x918B46E7u, 0x086279B8u,
    0x71EACF5Bu, 0xE803F004u, 0x983334DAu, 0x01DA0B85u, 0x9B8723D0u, 0x026E1C8Fu,
    0x725ED851u, 0xEBB7E70Eu, 0x923F51EDu, 0x0BD66EB2u, 0x7BE6AA6Cu, 0xE20F9533u,
    0x88F7C7AAu, 0x111EF8F5u, 0x612E3C2Bu, 0xF8C70374u, 0x814FB597u, 0x18A68AC8u,
    0x68964E16u, 0xF17F7149u, 0xBD66EB24u, 0x248FD47Bu, 0x54BF10A5u, 0xCD562FFAu,
    0xB4DE9919u, 0x2D37A646u, 0x5D076298u, 0xC4EE5DC7u, 0xAE160F5Eu, 0x37FF3001u,
    0x47CFF4DFu, 0xDE26CB80u, 0xA7AE7D63u, 0x3E47423Cu, 0x4E7786E2u, 0xD79EB9BDu,
    0xD644B238u, 0x4FAD8D67u, 0x3F9D49B9u, 0xA67476E6u, 0xDFFCC005u, 0x4615FF5Au,
    0x36253B84u, 0xAFCC04DBu, 0xC5345642u, 0x5CDD691Du, 0x2CEDADC3u, 0xB504929Cu,
    0xCC8C247Fu, 0x55651B20u, 0x2555DFFEu, 0xBCBCE0A1u, 0xF0A57ACCu, 0x694C4593u,
    0x197C814Du, 0x8095BE12u, 0xF91D08F1u, 0x60F437AEu, 0x10C4F370u, 0x892DCC2Fu,
    0xE3D59EB6u, 0x7A3CA1E9u, 0x0A0C6537u, 0x93E55A68u, 0xEA6DEC8Bu, 0x7384D3D4u,
    0x03B4170Au, 0x9A5D2855u, 0xED05C29Fu, 0x74ECFDC0u, 0x04DC391Eu, 0x9D350641u,
    0xE4BDB0A2u, 0x7D548FFDu, 0x0D644B23u, 0x948D747Cu, 0xFE7526E5u, 0x679C19BAu,
    0x17ACDD64u, 0x8E45E23Bu, 0xF7CD54D8u, 0x6E246B87u, 0x1E14AF59u, 0x87FD9006u,
    0xCBE40A6Bu, 0x520D3534u, 0x223DF1EAu, 0xBBD4CEB5u, 0xC25C7856u, 0x5BB54709u,
    0x2B8583D7u, 0xB26CBC88u, 0xD894EE11u, 0x417DD14Eu, 0x314D1590u, 0xA8A42ACFu,
    0xD12C9C2Cu, 0x48C5A373u, 0x38F567ADu, 0xA11C58F2u, 0xA0C65377u, 0x392F6C28u,
    0x491FA8F6u, 0xD0F697A9u, 0xA97E214Au, 0x30971E15u, 0x40A7DACBu, 0xD94EE594u,
    0xB3B6B70Du, 0x2A5F8852u, 0x5A6F4C8Cu, 0xC38673D3u, 0xBA0EC530u, 0x23E7FA6Fu,
    0x53D73EB1u, 0xCA3E01EEu, 0x86279B83u, 0x1FCEA4DCu, 0x6FFE6002u, 0xF6175F5Du,
    0x8F9FE9BEu, 0x1676D6E1u, 0x6646123Fu, 0xFFAF2D60u, 0x95577FF9u, 0x0CBE40A6u,
    0x7C8E8478u, 0xE567BB27u, 0x9CEF0DC4u, 0x0506329Bu, 0x7536F645u, 0xECDFC91Au,
    0x7682E14Fu, 0xEF6BDE10u, 0x9F5B1ACEu, 0x06B22591u, 0x7F3A9372u, 0xE6D3AC2Du,
    0x96E368F3u, 0x0F0A57ACu, 0x65F20535u, 0xFC1B3A6Au, 0x8C2BFEB4u, 0x15C2C1EBu,
    0x6C4A7708u, 0xF5A34857u, 0x85938C89u, 0x1C7AB3D6u, 0x506329BBu, 0xC98A16E4u,
    0xB9BAD23Au, 0x2053ED65u, 0x59DB5B86u, 0xC03264D9u, 0xB002A007u, 0x29EB9F58u,
    0x4313CDC1u, 0xDAFAF29Eu, 0xAACA3640u, 0x3323091Fu, 0x4AABBFFCu, 0xD34280A3u,
    0xA372447Du, 0x3A9B7B22u, 0x3B4170A7u, 0xA2A84FF8u, 0xD2988B26u, 0x4B71B479u,
    0x32F9029Au, 0xAB103DC5u, 0xDB20F91Bu, 0x42C9C644u, 0x283194DDu, 0xB1D8AB82u,
    0xC1E86F5Cu, 0x58015003u, 0x2189E6E0u, 0xB860D9BFu, 0xC8501D61u, 0x51B9223Eu,
    0x1DA0B853u, 0x8449870Cu, 0xF47943D2u, 0x6D907C8Du, 0x1418CA6Eu, 0x8DF1F531u,
    0xFDC131EFu, 0x64280EB0u, 0x0ED05C29u, 0x97396376u, 0xE709A7A8u, 0x7EE098F7u,
    0x07682E14u, 0x9E81114Bu, 0xEEB1D595u, 0x7758EACAu,
};
inline uint32_t crcPixelTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPixelTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// EntryVecOrdered: 3-component vector helpers.
struct EntryVecOrdered { float x, y, z; };
inline EntryVecOrdered operator+(EntryVecOrdered a, EntryVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EntryVecOrdered operator-(EntryVecOrdered a, EntryVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EntryVecOrdered operator*(EntryVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EntryVecOrdered a, EntryVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EntryVecOrdered cross(EntryVecOrdered a, EntryVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EntryVecOrdered a) { return std::sqrt(dot(a, a)); }
inline EntryVecOrdered normalize(EntryVecOrdered a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : EntryVecOrdered{0, 0, 0}; }
inline EntryVecOrdered lerp(EntryVecOrdered a, EntryVecOrdered b, float t) { return a + (b - a) * t; }

inline uint32_t hashInputMix(const void* data, size_t n, uint32_t seed = 0xCA4C294Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD2EA2B39u; k = (k << 13) | (k >> 19); k *= 0x794EFC59u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x4F4D62E5u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD2EA2B39u; t = (t << 13) | (t >> 19); t *= 0x794EFC59u;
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
inline BoneVec normalize(BoneVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : BoneVec{0, 0, 0}; }
inline BoneVec lerp(BoneVec a, BoneVec b, float t) { return a + (b - a) * t; }

enum class IslandModeDense : uint16_t {
    Visible = 0,
    Locked = 1,
    Resident = 2,
    Open = 3,
    Pending = 4,
    Interpolated = 10,
    OneShot = 6,
    Ducked = 7,
    Resolved = 16,
    Sleeping = 36,
    Unique = 11,
    Draining = 22,
    Looping = 12,
    Unreliable = 13,
    Duplicate = 14,
    Staged = 30,
    Sequenced = 17,
    Ready = 18,
    Dirty = 72,
    Reliable = 38,
    Shared = 80,
    Late = 21,
    Corrected = 44,
    Closed = 23,
    Muted = 24,
    Clean = 25,
    Ordered = 26,
    Dynamic = 27,
    Awake = 56,
    Acked = 58
};
inline const char* toString(IslandModeDense v) {
    switch (v) {
        case IslandModeDense::Visible: return "Visible";
        case IslandModeDense::Locked: return "Locked";
        case IslandModeDense::Resident: return "Resident";
        case IslandModeDense::Open: return "Open";
        case IslandModeDense::Pending: return "Pending";
        case IslandModeDense::Interpolated: return "Interpolated";
        case IslandModeDense::OneShot: return "OneShot";
        case IslandModeDense::Ducked: return "Ducked";
        case IslandModeDense::Resolved: return "Resolved";
        case IslandModeDense::Sleeping: return "Sleeping";
        case IslandModeDense::Unique: return "Unique";
        case IslandModeDense::Draining: return "Draining";
        case IslandModeDense::Looping: return "Looping";
        case IslandModeDense::Unreliable: return "Unreliable";
        case IslandModeDense::Duplicate: return "Duplicate";
        case IslandModeDense::Staged: return "Staged";
        case IslandModeDense::Sequenced: return "Sequenced";
        case IslandModeDense::Ready: return "Ready";
        case IslandModeDense::Dirty: return "Dirty";
        case IslandModeDense::Reliable: return "Reliable";
        case IslandModeDense::Shared: return "Shared";
        case IslandModeDense::Late: return "Late";
        case IslandModeDense::Corrected: return "Corrected";
        case IslandModeDense::Closed: return "Closed";
        case IslandModeDense::Muted: return "Muted";
        case IslandModeDense::Clean: return "Clean";
        case IslandModeDense::Ordered: return "Ordered";
        case IslandModeDense::Dynamic: return "Dynamic";
        case IslandModeDense::Awake: return "Awake";
        case IslandModeDense::Acked: return "Acked";
    }
    return "?";
}

} // namespace ath::render
