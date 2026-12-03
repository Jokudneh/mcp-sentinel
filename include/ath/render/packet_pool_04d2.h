// include/ath/render/packet_pool_04d2.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <cmath>
#include <atomic>
#include <functional>
#include <cstring>
#include <cstdint>
#include <utility>
#include <array>
#include "ath/ui/entry_tree_0e63.h"

namespace ath::render {

static constexpr const char* kBuild_04d2 = "41.30-beta";

// NodeVec: 3-component vector helpers.
struct NodeVec { float x, y, z; };
inline NodeVec operator+(NodeVec a, NodeVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline NodeVec operator-(NodeVec a, NodeVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline NodeVec operator*(NodeVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(NodeVec a, NodeVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline NodeVec cross(NodeVec a, NodeVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(NodeVec a) { return std::sqrt(dot(a, a)); }
inline NodeVec normalize(NodeVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : NodeVec{0, 0, 0}; }
inline NodeVec lerp(NodeVec a, NodeVec b, float t) { return a + (b - a) * t; }

// BatchTable: reflected CRC table for polynomial 0x92945B37.
static const uint32_t kBatchTable[256] = {
    0x00000000u, 0xCAE38410u, 0xB0EFBE4Fu, 0x7A0C3A5Fu, 0x44F7CAF1u, 0x8E144EE1u,
    0xF41874BEu, 0x3EFBF0AEu, 0x89EF95E2u, 0x430C11F2u, 0x39002BADu, 0xF3E3AFBDu,
    0xCD185F13u, 0x07FBDB03u, 0x7DF7E15Cu, 0xB714654Cu, 0x36F79DABu, 0xFC1419BBu,
    0x861823E4u, 0x4CFBA7F4u, 0x7200575Au, 0xB8E3D34Au, 0xC2EFE915u, 0x080C6D05u,
    0xBF180849u, 0x75FB8C59u, 0x0FF7B606u, 0xC5143216u, 0xFBEFC2B8u, 0x310C46A8u,
    0x4B007CF7u, 0x81E3F8E7u, 0x6DEF3B56u, 0xA70CBF46u, 0xDD008519u, 0x17E30109u,
    0x2918F1A7u, 0xE3FB75B7u, 0x99F74FE8u, 0x5314CBF8u, 0xE400AEB4u, 0x2EE32AA4u,
    0x54EF10FBu, 0x9E0C94EBu, 0xA0F76445u, 0x6A14E055u, 0x1018DA0Au, 0xDAFB5E1Au,
    0x5B18A6FDu, 0x91FB22EDu, 0xEBF718B2u, 0x21149CA2u, 0x1FEF6C0Cu, 0xD50CE81Cu,
    0xAF00D243u, 0x65E35653u, 0xD2F7331Fu, 0x1814B70Fu, 0x62188D50u, 0xA8FB0940u,
    0x9600F9EEu, 0x5CE37DFEu, 0x26EF47A1u, 0xEC0CC3B1u, 0xDBDE76ACu, 0x113DF2BCu,
    0x6B31C8E3u, 0xA1D24CF3u, 0x9F29BC5Du, 0x55CA384Du, 0x2FC60212u, 0xE5258602u,
    0x5231E34Eu, 0x98D2675Eu, 0xE2DE5D01u, 0x283DD911u, 0x16C629BFu, 0xDC25ADAFu,
    0xA62997F0u, 0x6CCA13E0u, 0xED29EB07u, 0x27CA6F17u, 0x5DC65548u, 0x9725D158u,
    0xA9DE21F6u, 0x633DA5E6u, 0x19319FB9u, 0xD3D21BA9u, 0x64C67EE5u, 0xAE25FAF5u,
    0xD429C0AAu, 0x1ECA44BAu, 0x2031B414u, 0xEAD23004u, 0x90DE0A5Bu, 0x5A3D8E4Bu,
    0xB6314DFAu, 0x7CD2C9EAu, 0x06DEF3B5u, 0xCC3D77A5u, 0xF2C6870Bu, 0x3825031Bu,
    0x42293944u, 0x88CABD54u, 0x3FDED818u, 0xF53D5C08u, 0x8F316657u, 0x45D2E247u,
    0x7B2912E9u, 0xB1CA96F9u, 0xCBC6ACA6u, 0x012528B6u, 0x80C6D051u, 0x4A255441u,
    0x30296E1Eu, 0xFACAEA0Eu, 0xC4311AA0u, 0x0ED29EB0u, 0x74DEA4EFu, 0xBE3D20FFu,
    0x092945B3u, 0xC3CAC1A3u, 0xB9C6FBFCu, 0x73257FECu, 0x4DDE8F42u, 0x873D0B52u,
    0xFD31310Du, 0x37D2B51Du, 0x92945B37u, 0x5877DF27u, 0x227BE578u, 0xE8986168u,
    0xD66391C6u, 0x1C8015D6u, 0x668C2F89u, 0xAC6FAB99u, 0x1B7BCED5u, 0xD1984AC5u,
    0xAB94709Au, 0x6177F48Au, 0x5F8C0424u, 0x956F8034u, 0xEF63BA6Bu, 0x25803E7Bu,
    0xA463C69Cu, 0x6E80428Cu, 0x148C78D3u, 0xDE6FFCC3u, 0xE0940C6Du, 0x2A77887Du,
    0x507BB222u, 0x9A983632u, 0x2D8C537Eu, 0xE76FD76Eu, 0x9D63ED31u, 0x57806921u,
    0x697B998Fu, 0xA3981D9Fu, 0xD99427C0u, 0x1377A3D0u, 0xFF7B6061u, 0x3598E471u,
    0x4F94DE2Eu, 0x85775A3Eu, 0xBB8CAA90u, 0x716F2E80u, 0x0B6314DFu, 0xC18090CFu,
    0x7694F583u, 0xBC777193u, 0xC67B4BCCu, 0x0C98CFDCu, 0x32633F72u, 0xF880BB62u,
    0x828C813Du, 0x486F052Du, 0xC98CFDCAu, 0x036F79DAu, 0x79634385u, 0xB380C795u,
    0x8D7B373Bu, 0x4798B32Bu, 0x3D948974u, 0xF7770D64u, 0x40636828u, 0x8A80EC38u,
    0xF08CD667u, 0x3A6F5277u, 0x0494A2D9u, 0xCE7726C9u, 0xB47B1C96u, 0x7E989886u,
    0x494A2D9Bu, 0x83A9A98Bu, 0xF9A593D4u, 0x334617C4u, 0x0DBDE76Au, 0xC75E637Au,
    0xBD525925u, 0x77B1DD35u, 0xC0A5B879u, 0x0A463C69u, 0x704A0636u, 0xBAA98226u,
    0x84527288u, 0x4EB1F698u, 0x34BDCCC7u, 0xFE5E48D7u, 0x7FBDB030u, 0xB55E3420u,
    0xCF520E7Fu, 0x05B18A6Fu, 0x3B4A7AC1u, 0xF1A9FED1u, 0x8BA5C48Eu, 0x4146409Eu,
    0xF65225D2u, 0x3CB1A1C2u, 0x46BD9B9Du, 0x8C5E1F8Du, 0xB2A5EF23u, 0x78466B33u,
    0x024A516Cu, 0xC8A9D57Cu, 0x24A516CDu, 0xEE4692DDu, 0x944AA882u, 0x5EA92C92u,
    0x6052DC3Cu, 0xAAB1582Cu, 0xD0BD6273u, 0x1A5EE663u, 0xAD4A832Fu, 0x67A9073Fu,
    0x1DA53D60u, 0xD746B970u, 0xE9BD49DEu, 0x235ECDCEu, 0x5952F791u, 0x93B17381u,
    0x12528B66u, 0xD8B10F76u, 0xA2BD3529u, 0x685EB139u, 0x56A54197u, 0x9C46C587u,
    0xE64AFFD8u, 0x2CA97BC8u, 0x9BBD1E84u, 0x515E9A94u, 0x2B52A0CBu, 0xE1B124DBu,
    0xDF4AD475u, 0x15A95065u, 0x6FA56A3Au, 0xA546EE2Au,
};
inline uint32_t crcBatchTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBatchTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// HandleVec: 3-component vector helpers.
struct HandleVec { float x, y, z; };
inline HandleVec operator+(HandleVec a, HandleVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline HandleVec operator-(HandleVec a, HandleVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline HandleVec operator*(HandleVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(HandleVec a, HandleVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline HandleVec cross(HandleVec a, HandleVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(HandleVec a) { return std::sqrt(dot(a, a)); }
inline HandleVec normalize(HandleVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : HandleVec{0, 0, 0}; }
inline HandleVec lerp(HandleVec a, HandleVec b, float t) { return a + (b - a) * t; }

// VoiceVec: 3-component vector helpers.
struct VoiceVec { float x, y, z; };
inline VoiceVec operator+(VoiceVec a, VoiceVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline VoiceVec operator-(VoiceVec a, VoiceVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline VoiceVec operator*(VoiceVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(VoiceVec a, VoiceVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline VoiceVec cross(VoiceVec a, VoiceVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(VoiceVec a) { return std::sqrt(dot(a, a)); }
inline VoiceVec normalize(VoiceVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : VoiceVec{0, 0, 0}; }
inline VoiceVec lerp(VoiceVec a, VoiceVec b, float t) { return a + (b - a) * t; }

// CellVecLocal: 3-component vector helpers.
struct CellVecLocal { float x, y, z; };
inline CellVecLocal operator+(CellVecLocal a, CellVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVecLocal operator-(CellVecLocal a, CellVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVecLocal operator*(CellVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVecLocal a, CellVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVecLocal cross(CellVecLocal a, CellVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVecLocal a) { return std::sqrt(dot(a, a)); }
inline CellVecLocal normalize(CellVecLocal a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : CellVecLocal{0, 0, 0}; }
inline CellVecLocal lerp(CellVecLocal a, CellVecLocal b, float t) { return a + (b - a) * t; }

enum class VoiceMode : uint16_t {
    Active = 0,
    None = 1,
    Clean = 2,
    Sequenced = 6,
    Idle = 8,
    Culled = 5,
    Shared = 7,
    Ready = 28,
    Closed = 32,
    Ordered = 18,
    Dirty = 40,
    Muted = 11,
    Looping = 12,
    Sensor = 52,
    Reliable = 56,
    Sleeping = 30,
    Resolved = 64,
    Trigger = 17,
    Static = 72,
    Awake = 76,
    Interpolated = 20,
    Faded = 21,
    OneShot = 88,
    Open = 23,
    Queued = 96,
    Stalled = 100
};
inline const char* toString(VoiceMode v) {
    switch (v) {
        case VoiceMode::Active: return "Active";
        case VoiceMode::None: return "None";
        case VoiceMode::Clean: return "Clean";
        case VoiceMode::Sequenced: return "Sequenced";
        case VoiceMode::Idle: return "Idle";
        case VoiceMode::Culled: return "Culled";
        case VoiceMode::Shared: return "Shared";
        case VoiceMode::Ready: return "Ready";
        case VoiceMode::Closed: return "Closed";
        case VoiceMode::Ordered: return "Ordered";
        case VoiceMode::Dirty: return "Dirty";
        case VoiceMode::Muted: return "Muted";
        case VoiceMode::Looping: return "Looping";
        case VoiceMode::Sensor: return "Sensor";
        case VoiceMode::Reliable: return "Reliable";
        case VoiceMode::Sleeping: return "Sleeping";
        case VoiceMode::Resolved: return "Resolved";
        case VoiceMode::Trigger: return "Trigger";
        case VoiceMode::Static: return "Static";
        case VoiceMode::Awake: return "Awake";
        case VoiceMode::Interpolated: return "Interpolated";
        case VoiceMode::Faded: return "Faded";
        case VoiceMode::OneShot: return "OneShot";
        case VoiceMode::Open: return "Open";
        case VoiceMode::Queued: return "Queued";
        case VoiceMode::Stalled: return "Stalled";
    }
    return "?";
}

// FrameVecLite: 3-component vector helpers.
struct FrameVecLite { float x, y, z; };
inline FrameVecLite operator+(FrameVecLite a, FrameVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVecLite operator-(FrameVecLite a, FrameVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVecLite operator*(FrameVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVecLite a, FrameVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVecLite cross(FrameVecLite a, FrameVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVecLite a) { return std::sqrt(dot(a, a)); }
inline FrameVecLite normalize(FrameVecLite a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : FrameVecLite{0, 0, 0}; }
inline FrameVecLite lerp(FrameVecLite a, FrameVecLite b, float t) { return a + (b - a) * t; }

inline uint32_t hashInputMixFast(const void* data, size_t n, uint32_t seed = 0xD5F1AF78u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x753C2A1Bu; k = (k << 17) | (k >> 15); k *= 0x738BDC97u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x551DD7ABu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x753C2A1Bu; t = (t << 17) | (t >> 15); t *= 0x738BDC97u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// IslandSinkLite: ring of formatted log records; oldest overwritten when full.
class IslandSinkLite {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashBoneMixPacked(const void* data, size_t n, uint32_t seed = 0x078C8F8Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x57788335u; k = (k << 14) | (k >> 18); k *= 0x3DCAD2A5u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xEA808122u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x57788335u; t = (t << 14) | (t >> 18); t *= 0x3DCAD2A5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class RegionModeMt : uint16_t {
    Duplicate = 0,
    Acked = 2,
    Culled = 8,
    Visible = 12,
    Awake = 4,
    Pending = 5,
    Trigger = 13,
    Sensor = 28,
    Queued = 32,
    Occluded = 36,
    Resolved = 10,
    Streaming = 22,
    Shared = 14,
    Muted = 15,
    Predicted = 16,
    Evicted = 17,
    Reliable = 18,
    Interpolated = 19,
    Ducked = 72,
    Resident = 20,
    Draining = 40
};
inline const char* toString(RegionModeMt v) {
    switch (v) {
        case RegionModeMt::Duplicate: return "Duplicate";
        case RegionModeMt::Acked: return "Acked";
        case RegionModeMt::Culled: return "Culled";
        case RegionModeMt::Visible: return "Visible";
        case RegionModeMt::Awake: return "Awake";
        case RegionModeMt::Pending: return "Pending";
        case RegionModeMt::Trigger: return "Trigger";
        case RegionModeMt::Sensor: return "Sensor";
        case RegionModeMt::Queued: return "Queued";
        case RegionModeMt::Occluded: return "Occluded";
        case RegionModeMt::Resolved: return "Resolved";
        case RegionModeMt::Streaming: return "Streaming";
        case RegionModeMt::Shared: return "Shared";
        case RegionModeMt::Muted: return "Muted";
        case RegionModeMt::Predicted: return "Predicted";
        case RegionModeMt::Evicted: return "Evicted";
        case RegionModeMt::Reliable: return "Reliable";
        case RegionModeMt::Interpolated: return "Interpolated";
        case RegionModeMt::Ducked: return "Ducked";
        case RegionModeMt::Resident: return "Resident";
        case RegionModeMt::Draining: return "Draining";
    }
    return "?";
}

} // namespace ath::render
