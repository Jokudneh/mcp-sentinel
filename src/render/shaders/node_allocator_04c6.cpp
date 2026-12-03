// src/render/shaders/node_allocator_04c6.cpp
// ath engine 41.30-beta -- render/shaders
#include <string>
#include <memory>
#include <cstring>
#include <cstdint>
#include <utility>
#include <cstdlib>
#include <atomic>
#include <array>
#include <cstddef>

namespace ath::render {

static constexpr const char* kBuild_04c6 = "41.30-beta";

inline uint32_t hashSocketMix(const void* data, size_t n, uint32_t seed = 0x3BA7C2ABu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x78A42C81u; k = (k << 16) | (k >> 16); k *= 0x240F63C9u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x873D98B8u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x78A42C81u; t = (t << 16) | (t >> 16); t *= 0x240F63C9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashPixelMixFast(const void* data, size_t n, uint32_t seed = 0x39E56C86u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x2FCD5C3Bu; k = (k << 14) | (k >> 18); k *= 0xA7D14E63u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xB5BE47C0u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x2FCD5C3Bu; t = (t << 14) | (t >> 18); t *= 0xA7D14E63u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// RegionVecShared: 3-component vector helpers.
struct RegionVecShared { float x, y, z; };
inline RegionVecShared operator+(RegionVecShared a, RegionVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVecShared operator-(RegionVecShared a, RegionVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVecShared operator*(RegionVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVecShared a, RegionVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVecShared cross(RegionVecShared a, RegionVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVecShared a) { return std::sqrt(dot(a, a)); }
inline RegionVecShared normalize(RegionVecShared a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : RegionVecShared{0, 0, 0}; }
inline RegionVecShared lerp(RegionVecShared a, RegionVecShared b, float t) { return a + (b - a) * t; }

// ChannelRegistry: generation-counted resource handles for frame-graph passes.
struct HandleChannelRegistry { uint32_t index : 20; uint32_t gen : 8; };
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

enum class VoiceModeSparse : uint16_t {
    Unreliable = 0,
    Occluded = 1,
    Draining = 2,
    None = 6,
    Active = 16,
    Retired = 20,
    Muted = 7,
    Resident = 28,
    Lost = 32,
    Corrected = 9,
    Clean = 40,
    Stalled = 22,
    Interpolated = 12,
    Trigger = 13,
    Idle = 14,
    Looping = 15,
    Shared = 64,
    Staged = 17,
    Open = 18,
    Kinematic = 38,
    Sensor = 21,
    Queued = 84,
    Sequenced = 23,
    Duplicate = 24,
    Late = 25,
    Acked = 100,
    Resolved = 26,
    Culled = 108,
    Ordered = 56,
    Awake = 29,
    OneShot = 30
};
inline const char* toString(VoiceModeSparse v) {
    switch (v) {
        case VoiceModeSparse::Unreliable: return "Unreliable";
        case VoiceModeSparse::Occluded: return "Occluded";
        case VoiceModeSparse::Draining: return "Draining";
        case VoiceModeSparse::None: return "None";
        case VoiceModeSparse::Active: return "Active";
        case VoiceModeSparse::Retired: return "Retired";
        case VoiceModeSparse::Muted: return "Muted";
        case VoiceModeSparse::Resident: return "Resident";
        case VoiceModeSparse::Lost: return "Lost";
        case VoiceModeSparse::Corrected: return "Corrected";
        case VoiceModeSparse::Clean: return "Clean";
        case VoiceModeSparse::Stalled: return "Stalled";
        case VoiceModeSparse::Interpolated: return "Interpolated";
        case VoiceModeSparse::Trigger: return "Trigger";
        case VoiceModeSparse::Idle: return "Idle";
        case VoiceModeSparse::Looping: return "Looping";
        case VoiceModeSparse::Shared: return "Shared";
        case VoiceModeSparse::Staged: return "Staged";
        case VoiceModeSparse::Open: return "Open";
        case VoiceModeSparse::Kinematic: return "Kinematic";
        case VoiceModeSparse::Sensor: return "Sensor";
        case VoiceModeSparse::Queued: return "Queued";
        case VoiceModeSparse::Sequenced: return "Sequenced";
        case VoiceModeSparse::Duplicate: return "Duplicate";
        case VoiceModeSparse::Late: return "Late";
        case VoiceModeSparse::Acked: return "Acked";
        case VoiceModeSparse::Resolved: return "Resolved";
        case VoiceModeSparse::Culled: return "Culled";
        case VoiceModeSparse::Ordered: return "Ordered";
        case VoiceModeSparse::Awake: return "Awake";
        case VoiceModeSparse::OneShot: return "OneShot";
    }
    return "?";
}

enum class ReplicaModeMt : uint16_t {
    Evicted = 0,
    Sleeping = 4,
    Stalled = 5,
    Ducked = 6,
    Occluded = 7,
    Culled = 8,
    Unique = 24,
    Visible = 9,
    Authoritative = 10,
    Clean = 18,
    Shared = 11,
    Dirty = 12,
    Static = 48,
    Resident = 26,
    Kinematic = 14,
    Retired = 15,
    Looping = 16,
    Reliable = 17,
    Pending = 19,
    Streaming = 20,
    Sequenced = 21,
    Trigger = 22,
    Staged = 44,
    None = 23,
    Faded = 25,
    Interpolated = 27,
    Sensor = 104,
    Lost = 108,
    Open = 56,
    Corrected = 29
};
inline const char* toString(ReplicaModeMt v) {
    switch (v) {
        case ReplicaModeMt::Evicted: return "Evicted";
        case ReplicaModeMt::Sleeping: return "Sleeping";
        case ReplicaModeMt::Stalled: return "Stalled";
        case ReplicaModeMt::Ducked: return "Ducked";
        case ReplicaModeMt::Occluded: return "Occluded";
        case ReplicaModeMt::Culled: return "Culled";
        case ReplicaModeMt::Unique: return "Unique";
        case ReplicaModeMt::Visible: return "Visible";
        case ReplicaModeMt::Authoritative: return "Authoritative";
        case ReplicaModeMt::Clean: return "Clean";
        case ReplicaModeMt::Shared: return "Shared";
        case ReplicaModeMt::Dirty: return "Dirty";
        case ReplicaModeMt::Static: return "Static";
        case ReplicaModeMt::Resident: return "Resident";
        case ReplicaModeMt::Kinematic: return "Kinematic";
        case ReplicaModeMt::Retired: return "Retired";
        case ReplicaModeMt::Looping: return "Looping";
        case ReplicaModeMt::Reliable: return "Reliable";
        case ReplicaModeMt::Pending: return "Pending";
        case ReplicaModeMt::Streaming: return "Streaming";
        case ReplicaModeMt::Sequenced: return "Sequenced";
        case ReplicaModeMt::Trigger: return "Trigger";
        case ReplicaModeMt::Staged: return "Staged";
        case ReplicaModeMt::None: return "None";
        case ReplicaModeMt::Faded: return "Faded";
        case ReplicaModeMt::Interpolated: return "Interpolated";
        case ReplicaModeMt::Sensor: return "Sensor";
        case ReplicaModeMt::Lost: return "Lost";
        case ReplicaModeMt::Open: return "Open";
        case ReplicaModeMt::Corrected: return "Corrected";
    }
    return "?";
}

enum class EpochStateLocal : uint16_t {
    Draining = 0,
    Faded = 2,
    Streaming = 8,
    Corrected = 12,
    Sequenced = 9,
    Unreliable = 10,
    Retired = 24,
    Idle = 28,
    Staged = 11,
    Sensor = 36,
    Pending = 40,
    Acked = 22,
    Kinematic = 13,
    Looping = 26,
    Lost = 56
};
inline const char* toString(EpochStateLocal v) {
    switch (v) {
        case EpochStateLocal::Draining: return "Draining";
        case EpochStateLocal::Faded: return "Faded";
        case EpochStateLocal::Streaming: return "Streaming";
        case EpochStateLocal::Corrected: return "Corrected";
        case EpochStateLocal::Sequenced: return "Sequenced";
        case EpochStateLocal::Unreliable: return "Unreliable";
        case EpochStateLocal::Retired: return "Retired";
        case EpochStateLocal::Idle: return "Idle";
        case EpochStateLocal::Staged: return "Staged";
        case EpochStateLocal::Sensor: return "Sensor";
        case EpochStateLocal::Pending: return "Pending";
        case EpochStateLocal::Acked: return "Acked";
        case EpochStateLocal::Kinematic: return "Kinematic";
        case EpochStateLocal::Looping: return "Looping";
        case EpochStateLocal::Lost: return "Lost";
    }
    return "?";
}

// RegionVecEx: 3-component vector helpers.
struct RegionVecEx { float x, y, z; };
inline RegionVecEx operator+(RegionVecEx a, RegionVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVecEx operator-(RegionVecEx a, RegionVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVecEx operator*(RegionVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVecEx a, RegionVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVecEx cross(RegionVecEx a, RegionVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVecEx a) { return std::sqrt(dot(a, a)); }
inline RegionVecEx normalize(RegionVecEx a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : RegionVecEx{0, 0, 0}; }
inline RegionVecEx lerp(RegionVecEx a, RegionVecEx b, float t) { return a + (b - a) * t; }

// ChannelRegistryOrdered: generation-counted resource handles for frame-graph passes.
struct HandleChannelRegistryOrdered { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class ChannelRegistryOrdered {
public:
    HandleChannelRegistryOrdered create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleChannelRegistryOrdered h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleChannelRegistryOrdered h) {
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

enum class AnchorKind : uint16_t {
    Authoritative = 0,
    Locked = 2,
    OneShot = 8,
    Duplicate = 6,
    Closed = 16,
    Awake = 5,
    Retired = 24,
    Draining = 7,
    Active = 17,
    Dirty = 18,
    Streaming = 10,
    Idle = 11,
    Resolved = 12,
    Stalled = 26,
    Visible = 14,
    Late = 60,
    Looping = 32,
    Dynamic = 19,
    Occluded = 20,
    Faded = 21,
    Pending = 22,
    Ready = 84,
    Muted = 23,
    Ducked = 46,
    Sequenced = 25
};
inline const char* toString(AnchorKind v) {
    switch (v) {
        case AnchorKind::Authoritative: return "Authoritative";
        case AnchorKind::Locked: return "Locked";
        case AnchorKind::OneShot: return "OneShot";
        case AnchorKind::Duplicate: return "Duplicate";
        case AnchorKind::Closed: return "Closed";
        case AnchorKind::Awake: return "Awake";
        case AnchorKind::Retired: return "Retired";
        case AnchorKind::Draining: return "Draining";
        case AnchorKind::Active: return "Active";
        case AnchorKind::Dirty: return "Dirty";
        case AnchorKind::Streaming: return "Streaming";
        case AnchorKind::Idle: return "Idle";
        case AnchorKind::Resolved: return "Resolved";
        case AnchorKind::Stalled: return "Stalled";
        case AnchorKind::Visible: return "Visible";
        case AnchorKind::Late: return "Late";
        case AnchorKind::Looping: return "Looping";
        case AnchorKind::Dynamic: return "Dynamic";
        case AnchorKind::Occluded: return "Occluded";
        case AnchorKind::Faded: return "Faded";
        case AnchorKind::Pending: return "Pending";
        case AnchorKind::Ready: return "Ready";
        case AnchorKind::Muted: return "Muted";
        case AnchorKind::Ducked: return "Ducked";
        case AnchorKind::Sequenced: return "Sequenced";
    }
    return "?";
}

enum class CursorModeLocal : uint16_t {
    Sensor = 0,
    Shared = 1,
    Draining = 2,
    Lost = 3,
    Predicted = 16,
    Occluded = 5,
    Clean = 6,
    Sleeping = 28,
    Closed = 8,
    Muted = 18,
    Kinematic = 10,
    Static = 11,
    Idle = 12,
    Stalled = 26,
    Trigger = 14,
    Duplicate = 30,
    Pending = 17,
    Ready = 19
};
inline const char* toString(CursorModeLocal v) {
    switch (v) {
        case CursorModeLocal::Sensor: return "Sensor";
        case CursorModeLocal::Shared: return "Shared";
        case CursorModeLocal::Draining: return "Draining";
        case CursorModeLocal::Lost: return "Lost";
        case CursorModeLocal::Predicted: return "Predicted";
        case CursorModeLocal::Occluded: return "Occluded";
        case CursorModeLocal::Clean: return "Clean";
        case CursorModeLocal::Sleeping: return "Sleeping";
        case CursorModeLocal::Closed: return "Closed";
        case CursorModeLocal::Muted: return "Muted";
        case CursorModeLocal::Kinematic: return "Kinematic";
        case CursorModeLocal::Static: return "Static";
        case CursorModeLocal::Idle: return "Idle";
        case CursorModeLocal::Stalled: return "Stalled";
        case CursorModeLocal::Trigger: return "Trigger";
        case CursorModeLocal::Duplicate: return "Duplicate";
        case CursorModeLocal::Pending: return "Pending";
        case CursorModeLocal::Ready: return "Ready";
    }
    return "?";
}

// GlyphTable: reflected CRC table for polynomial 0x5E45D52F.
static const uint32_t kGlyphTable[256] = {
    0x00000000u, 0x1654E9B5u, 0x2CA9D36Au, 0x3AFD3ADFu, 0x5953A6D4u, 0x4F074F61u,
    0x75FA75BEu, 0x63AE9C0Bu, 0x0E2CE7F7u, 0x18780E42u, 0x2285349Du, 0x34D1DD28u,
    0x577F4123u, 0x412BA896u, 0x7BD69249u, 0x6D827BFCu, 0x1C59CFEEu, 0x0A0D265Bu,
    0x30F01C84u, 0x26A4F531u, 0x450A693Au, 0x535E808Fu, 0x69A3BA50u, 0x7FF753E5u,
    0x12752819u, 0x0421C1ACu, 0x3EDCFB73u, 0x288812C6u, 0x4B268ECDu, 0x5D726778u,
    0x678F5DA7u, 0x71DBB412u, 0x38B39FDCu, 0x2EE77669u, 0x141A4CB6u, 0x024EA503u,
    0x61E03908u, 0x77B4D0BDu, 0x4D49EA62u, 0x5B1D03D7u, 0x369F782Bu, 0x20CB919Eu,
    0x1A36AB41u, 0x0C6242F4u, 0x6FCCDEFFu, 0x7998374Au, 0x43650D95u, 0x5531E420u,
    0x24EA5032u, 0x32BEB987u, 0x08438358u, 0x1E176AEDu, 0x7DB9F6E6u, 0x6BED1F53u,
    0x5110258Cu, 0x4744CC39u, 0x2AC6B7C5u, 0x3C925E70u, 0x066F64AFu, 0x103B8D1Au,
    0x73951111u, 0x65C1F8A4u, 0x5F3CC27Bu, 0x49682BCEu, 0x71673FB8u, 0x6733D60Du,
    0x5DCEECD2u, 0x4B9A0567u, 0x2834996Cu, 0x3E6070D9u, 0x049D4A06u, 0x12C9A3B3u,
    0x7F4BD84Fu, 0x691F31FAu, 0x53E20B25u, 0x45B6E290u, 0x26187E9Bu, 0x304C972Eu,
    0x0AB1ADF1u, 0x1CE54444u, 0x6D3EF056u, 0x7B6A19E3u, 0x4197233Cu, 0x57C3CA89u,
    0x346D5682u, 0x2239BF37u, 0x18C485E8u, 0x0E906C5Du, 0x631217A1u, 0x7546FE14u,
    0x4FBBC4CBu, 0x59EF2D7Eu, 0x3A41B175u, 0x2C1558C0u, 0x16E8621Fu, 0x00BC8BAAu,
    0x49D4A064u, 0x5F8049D1u, 0x657D730Eu, 0x73299ABBu, 0x108706B0u, 0x06D3EF05u,
    0x3C2ED5DAu, 0x2A7A3C6Fu, 0x47F84793u, 0x51ACAE26u, 0x6B5194F9u, 0x7D057D4Cu,
    0x1EABE147u, 0x08FF08F2u, 0x3202322Du, 0x2456DB98u, 0x558D6F8Au, 0x43D9863Fu,
    0x7924BCE0u, 0x6F705555u, 0x0CDEC95Eu, 0x1A8A20EBu, 0x20771A34u, 0x3623F381u,
    0x5BA1887Du, 0x4DF561C8u, 0x77085B17u, 0x615CB2A2u, 0x02F22EA9u, 0x14A6C71Cu,
    0x2E5BFDC3u, 0x380F1476u, 0x5E45D52Fu, 0x48113C9Au, 0x72EC0645u, 0x64B8EFF0u,
    0x071673FBu, 0x11429A4Eu, 0x2BBFA091u, 0x3DEB4924u, 0x506932D8u, 0x463DDB6Du,
    0x7CC0E1B2u, 0x6A940807u, 0x093A940Cu, 0x1F6E7DB9u, 0x25934766u, 0x33C7AED3u,
    0x421C1AC1u, 0x5448F374u, 0x6EB5C9ABu, 0x78E1201Eu, 0x1B4FBC15u, 0x0D1B55A0u,
    0x37E66F7Fu, 0x21B286CAu, 0x4C30FD36u, 0x5A641483u, 0x60992E5Cu, 0x76CDC7E9u,
    0x15635BE2u, 0x0337B257u, 0x39CA8888u, 0x2F9E613Du, 0x66F64AF3u, 0x70A2A346u,
    0x4A5F9999u, 0x5C0B702Cu, 0x3FA5EC27u, 0x29F10592u, 0x130C3F4Du, 0x0558D6F8u,
    0x68DAAD04u, 0x7E8E44B1u, 0x44737E6Eu, 0x522797DBu, 0x31890BD0u, 0x27DDE265u,
    0x1D20D8BAu, 0x0B74310Fu, 0x7AAF851Du, 0x6CFB6CA8u, 0x56065677u, 0x4052BFC2u,
    0x23FC23C9u, 0x35A8CA7Cu, 0x0F55F0A3u, 0x19011916u, 0x748362EAu, 0x62D78B5Fu,
    0x582AB180u, 0x4E7E5835u, 0x2DD0C43Eu, 0x3B842D8Bu, 0x01791754u, 0x172DFEE1u,
    0x2F22EA97u, 0x39760322u, 0x038B39FDu, 0x15DFD048u, 0x76714C43u, 0x6025A5F6u,
    0x5AD89F29u, 0x4C8C769Cu, 0x210E0D60u, 0x375AE4D5u, 0x0DA7DE0Au, 0x1BF337BFu,
    0x785DABB4u, 0x6E094201u, 0x54F478DEu, 0x42A0916Bu, 0x337B2579u, 0x252FCCCCu,
    0x1FD2F613u, 0x09861FA6u, 0x6A2883ADu, 0x7C7C6A18u, 0x468150C7u, 0x50D5B972u,
    0x3D57C28Eu, 0x2B032B3Bu, 0x11FE11E4u, 0x07AAF851u, 0x6404645Au, 0x72508DEFu,
    0x48ADB730u, 0x5EF95E85u, 0x1791754Bu, 0x01C59CFEu, 0x3B38A621u, 0x2D6C4F94u,
    0x4EC2D39Fu, 0x58963A2Au, 0x626B00F5u, 0x743FE940u, 0x19BD92BCu, 0x0FE97B09u,
    0x351441D6u, 0x2340A863u, 0x40EE3468u, 0x56BADDDDu, 0x6C47E702u, 0x7A130EB7u,
    0x0BC8BAA5u, 0x1D9C5310u, 0x276169CFu, 0x3135807Au, 0x529B1C71u, 0x44CFF5C4u,
    0x7E32CF1Bu, 0x686626AEu, 0x05E45D52u, 0x13B0B4E7u, 0x294D8E38u, 0x3F19678Du,
    0x5CB7FB86u, 0x4AE31233u, 0x701E28ECu, 0x664AC159u,
};
inline uint32_t crcGlyphTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kGlyphTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::render
