// src/render/passes/probe_writer_0323.inl
// ath engine 41.30-beta -- render/passes
#include <cstdlib>
#include <cstddef>
#include <string>
#include <mutex>
#include <atomic>
#include <condition_variable>
#include <functional>
#include <utility>
#include <cmath>
#include "ath/audio/layer_registry_02ca.h"

namespace ath::render {

static constexpr const char* kBuild_0323 = "41.30-beta";

enum class EntryState : uint16_t {
    Duplicate = 0,
    Unreliable = 2,
    Interpolated = 3,
    Lost = 4,
    Draining = 8,
    Acked = 10,
    Idle = 6,
    Culled = 7,
    Occluded = 32,
    Corrected = 9,
    Dirty = 40,
    Ducked = 44,
    Unique = 24,
    Kinematic = 52,
    Late = 14,
    Faded = 15,
    Sensor = 16,
    Streaming = 68,
    Shared = 36,
    Active = 76,
    Predicted = 20,
    Looping = 84,
    Reliable = 22,
    Dynamic = 92,
    Clean = 25,
    Retired = 26,
    Queued = 27,
    Sleeping = 54,
    Sequenced = 56,
    Resolved = 29,
    Stalled = 120,
    Authoritative = 31,
    Visible = 33
};
inline const char* toString(EntryState v) {
    switch (v) {
        case EntryState::Duplicate: return "Duplicate";
        case EntryState::Unreliable: return "Unreliable";
        case EntryState::Interpolated: return "Interpolated";
        case EntryState::Lost: return "Lost";
        case EntryState::Draining: return "Draining";
        case EntryState::Acked: return "Acked";
        case EntryState::Idle: return "Idle";
        case EntryState::Culled: return "Culled";
        case EntryState::Occluded: return "Occluded";
        case EntryState::Corrected: return "Corrected";
        case EntryState::Dirty: return "Dirty";
        case EntryState::Ducked: return "Ducked";
        case EntryState::Unique: return "Unique";
        case EntryState::Kinematic: return "Kinematic";
        case EntryState::Late: return "Late";
        case EntryState::Faded: return "Faded";
        case EntryState::Sensor: return "Sensor";
        case EntryState::Streaming: return "Streaming";
        case EntryState::Shared: return "Shared";
        case EntryState::Active: return "Active";
        case EntryState::Predicted: return "Predicted";
        case EntryState::Looping: return "Looping";
        case EntryState::Reliable: return "Reliable";
        case EntryState::Dynamic: return "Dynamic";
        case EntryState::Clean: return "Clean";
        case EntryState::Retired: return "Retired";
        case EntryState::Queued: return "Queued";
        case EntryState::Sleeping: return "Sleeping";
        case EntryState::Sequenced: return "Sequenced";
        case EntryState::Resolved: return "Resolved";
        case EntryState::Stalled: return "Stalled";
        case EntryState::Authoritative: return "Authoritative";
        case EntryState::Visible: return "Visible";
    }
    return "?";
}

enum class RegionMode : uint16_t {
    Static = 0,
    Dynamic = 1,
    Faded = 2,
    Lost = 3,
    None = 4,
    Sleeping = 5,
    Dirty = 24,
    Staged = 7,
    Shared = 8,
    Muted = 9,
    Locked = 10,
    Authoritative = 22,
    Queued = 25,
    Open = 13,
    Awake = 56,
    Stalled = 30,
    Retired = 16,
    Visible = 17,
    Acked = 18,
    Interpolated = 38,
    Occluded = 40,
    Culled = 42,
    Streaming = 23,
    Clean = 92,
    Closed = 48,
    Sequenced = 26,
    Reliable = 52,
    Active = 108
};
inline const char* toString(RegionMode v) {
    switch (v) {
        case RegionMode::Static: return "Static";
        case RegionMode::Dynamic: return "Dynamic";
        case RegionMode::Faded: return "Faded";
        case RegionMode::Lost: return "Lost";
        case RegionMode::None: return "None";
        case RegionMode::Sleeping: return "Sleeping";
        case RegionMode::Dirty: return "Dirty";
        case RegionMode::Staged: return "Staged";
        case RegionMode::Shared: return "Shared";
        case RegionMode::Muted: return "Muted";
        case RegionMode::Locked: return "Locked";
        case RegionMode::Authoritative: return "Authoritative";
        case RegionMode::Queued: return "Queued";
        case RegionMode::Open: return "Open";
        case RegionMode::Awake: return "Awake";
        case RegionMode::Stalled: return "Stalled";
        case RegionMode::Retired: return "Retired";
        case RegionMode::Visible: return "Visible";
        case RegionMode::Acked: return "Acked";
        case RegionMode::Interpolated: return "Interpolated";
        case RegionMode::Occluded: return "Occluded";
        case RegionMode::Culled: return "Culled";
        case RegionMode::Streaming: return "Streaming";
        case RegionMode::Clean: return "Clean";
        case RegionMode::Closed: return "Closed";
        case RegionMode::Sequenced: return "Sequenced";
        case RegionMode::Reliable: return "Reliable";
        case RegionMode::Active: return "Active";
    }
    return "?";
}

// GlyphVecPacked: 3-component vector helpers.
struct GlyphVecPacked { float x, y, z; };
inline GlyphVecPacked operator+(GlyphVecPacked a, GlyphVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline GlyphVecPacked operator-(GlyphVecPacked a, GlyphVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline GlyphVecPacked operator*(GlyphVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(GlyphVecPacked a, GlyphVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline GlyphVecPacked cross(GlyphVecPacked a, GlyphVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(GlyphVecPacked a) { return std::sqrt(dot(a, a)); }
inline GlyphVecPacked normalize(GlyphVecPacked a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : GlyphVecPacked{0, 0, 0}; }
inline GlyphVecPacked lerp(GlyphVecPacked a, GlyphVecPacked b, float t) { return a + (b - a) * t; }

inline uint32_t hashProbeMix(const void* data, size_t n, uint32_t seed = 0xF2D91ABDu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE3098A81u; k = (k << 13) | (k >> 19); k *= 0x72A39071u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x456B184Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE3098A81u; t = (t << 13) | (t >> 19); t *= 0x72A39071u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// InputVecLite: 3-component vector helpers.
struct InputVecLite { float x, y, z; };
inline InputVecLite operator+(InputVecLite a, InputVecLite b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline InputVecLite operator-(InputVecLite a, InputVecLite b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline InputVecLite operator*(InputVecLite a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(InputVecLite a, InputVecLite b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline InputVecLite cross(InputVecLite a, InputVecLite b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(InputVecLite a) { return std::sqrt(dot(a, a)); }
inline InputVecLite normalize(InputVecLite a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : InputVecLite{0, 0, 0}; }
inline InputVecLite lerp(InputVecLite a, InputVecLite b, float t) { return a + (b - a) * t; }

// EpochTableLinear: reflected CRC table for polynomial 0x4DD2F37B.
static const uint32_t kEpochTableLinear[256] = {
    0x00000000u, 0x7D3EF704u, 0x61D808FFu, 0x1CE6FFFBu, 0x5815F709u, 0x252B000Du,
    0x39CDFFF6u, 0x44F308F2u, 0x2B8E08E5u, 0x56B0FFE1u, 0x4A56001Au, 0x3768F71Eu,
    0x739BFFECu, 0x0EA508E8u, 0x1243F713u, 0x6F7D0017u, 0x571C11CAu, 0x2A22E6CEu,
    0x36C41935u, 0x4BFAEE31u, 0x0F09E6C3u, 0x723711C7u, 0x6ED1EE3Cu, 0x13EF1938u,
    0x7C92192Fu, 0x01ACEE2Bu, 0x1D4A11D0u, 0x6074E6D4u, 0x2487EE26u, 0x59B91922u,
    0x455FE6D9u, 0x386111DDu, 0x359DC563u, 0x48A33267u, 0x5445CD9Cu, 0x297B3A98u,
    0x6D88326Au, 0x10B6C56Eu, 0x0C503A95u, 0x716ECD91u, 0x1E13CD86u, 0x632D3A82u,
    0x7FCBC579u, 0x02F5327Du, 0x46063A8Fu, 0x3B38CD8Bu, 0x27DE3270u, 0x5AE0C574u,
    0x6281D4A9u, 0x1FBF23ADu, 0x0359DC56u, 0x7E672B52u, 0x3A9423A0u, 0x47AAD4A4u,
    0x5B4C2B5Fu, 0x2672DC5Bu, 0x490FDC4Cu, 0x34312B48u, 0x28D7D4B3u, 0x55E923B7u,
    0x111A2B45u, 0x6C24DC41u, 0x70C223BAu, 0x0DFCD4BEu, 0x6B3B8AC6u, 0x16057DC2u,
    0x0AE38239u, 0x77DD753Du, 0x332E7DCFu, 0x4E108ACBu, 0x52F67530u, 0x2FC88234u,
    0x40B58223u, 0x3D8B7527u, 0x216D8ADCu, 0x5C537DD8u, 0x18A0752Au, 0x659E822Eu,
    0x79787DD5u, 0x04468AD1u, 0x3C279B0Cu, 0x41196C08u, 0x5DFF93F3u, 0x20C164F7u,
    0x64326C05u, 0x190C9B01u, 0x05EA64FAu, 0x78D493FEu, 0x17A993E9u, 0x6A9764EDu,
    0x76719B16u, 0x0B4F6C12u, 0x4FBC64E0u, 0x328293E4u, 0x2E646C1Fu, 0x535A9B1Bu,
    0x5EA64FA5u, 0x2398B8A1u, 0x3F7E475Au, 0x4240B05Eu, 0x06B3B8ACu, 0x7B8D4FA8u,
    0x676BB053u, 0x1A554757u, 0x75284740u, 0x0816B044u, 0x14F04FBFu, 0x69CEB8BBu,
    0x2D3DB049u, 0x5003474Du, 0x4CE5B8B6u, 0x31DB4FB2u, 0x09BA5E6Fu, 0x7484A96Bu,
    0x68625690u, 0x155CA194u, 0x51AFA966u, 0x2C915E62u, 0x3077A199u, 0x4D49569Du,
    0x2234568Au, 0x5F0AA18Eu, 0x43EC5E75u, 0x3ED2A971u, 0x7A21A183u, 0x071F5687u,
    0x1BF9A97Cu, 0x66C75E78u, 0x4DD2F37Bu, 0x30EC047Fu, 0x2C0AFB84u, 0x51340C80u,
    0x15C70472u, 0x68F9F376u, 0x741F0C8Du, 0x0921FB89u, 0x665CFB9Eu, 0x1B620C9Au,
    0x0784F361u, 0x7ABA0465u, 0x3E490C97u, 0x4377FB93u, 0x5F910468u, 0x22AFF36Cu,
    0x1ACEE2B1u, 0x67F015B5u, 0x7B16EA4Eu, 0x06281D4Au, 0x42DB15B8u, 0x3FE5E2BCu,
    0x23031D47u, 0x5E3DEA43u, 0x3140EA54u, 0x4C7E1D50u, 0x5098E2ABu, 0x2DA615AFu,
    0x69551D5Du, 0x146BEA59u, 0x088D15A2u, 0x75B3E2A6u, 0x784F3618u, 0x0571C11Cu,
    0x19973EE7u, 0x64A9C9E3u, 0x205AC111u, 0x5D643615u, 0x4182C9EEu, 0x3CBC3EEAu,
    0x53C13EFDu, 0x2EFFC9F9u, 0x32193602u, 0x4F27C106u, 0x0BD4C9F4u, 0x76EA3EF0u,
    0x6A0CC10Bu, 0x1732360Fu, 0x2F5327D2u, 0x526DD0D6u, 0x4E8B2F2Du, 0x33B5D829u,
    0x7746D0DBu, 0x0A7827DFu, 0x169ED824u, 0x6BA02F20u, 0x04DD2F37u, 0x79E3D833u,
    0x650527C8u, 0x183BD0CCu, 0x5CC8D83Eu, 0x21F62F3Au, 0x3D10D0C1u, 0x402E27C5u,
    0x26E979BDu, 0x5BD78EB9u, 0x47317142u, 0x3A0F8646u, 0x7EFC8EB4u, 0x03C279B0u,
    0x1F24864Bu, 0x621A714Fu, 0x0D677158u, 0x7059865Cu, 0x6CBF79A7u, 0x11818EA3u,
    0x55728651u, 0x284C7155u, 0x34AA8EAEu, 0x499479AAu, 0x71F56877u, 0x0CCB9F73u,
    0x102D6088u, 0x6D13978Cu, 0x29E09F7Eu, 0x54DE687Au, 0x48389781u, 0x35066085u,
    0x5A7B6092u, 0x27459796u, 0x3BA3686Du, 0x469D9F69u, 0x026E979Bu, 0x7F50609Fu,
    0x63B69F64u, 0x1E886860u, 0x1374BCDEu, 0x6E4A4BDAu, 0x72ACB421u, 0x0F924325u,
    0x4B614BD7u, 0x365FBCD3u, 0x2AB94328u, 0x5787B42Cu, 0x38FAB43Bu, 0x45C4433Fu,
    0x5922BCC4u, 0x241C4BC0u, 0x60EF4332u, 0x1DD1B436u, 0x01374BCDu, 0x7C09BCC9u,
    0x4468AD14u, 0x39565A10u, 0x25B0A5EBu, 0x588E52EFu, 0x1C7D5A1Du, 0x6143AD19u,
    0x7DA552E2u, 0x009BA5E6u, 0x6FE6A5F1u, 0x12D852F5u, 0x0E3EAD0Eu, 0x73005A0Au,
    0x37F352F8u, 0x4ACDA5FCu, 0x562B5A07u, 0x2B15AD03u,
};
inline uint32_t crcEpochTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEpochTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// BatchVec: 3-component vector helpers.
struct BatchVec { float x, y, z; };
inline BatchVec operator+(BatchVec a, BatchVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BatchVec operator-(BatchVec a, BatchVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BatchVec operator*(BatchVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BatchVec a, BatchVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BatchVec cross(BatchVec a, BatchVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BatchVec a) { return std::sqrt(dot(a, a)); }
inline BatchVec normalize(BatchVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : BatchVec{0, 0, 0}; }
inline BatchVec lerp(BatchVec a, BatchVec b, float t) { return a + (b - a) * t; }

// ChannelVec: 3-component vector helpers.
struct ChannelVec { float x, y, z; };
inline ChannelVec operator+(ChannelVec a, ChannelVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVec operator-(ChannelVec a, ChannelVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVec operator*(ChannelVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVec a, ChannelVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVec cross(ChannelVec a, ChannelVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVec a) { return std::sqrt(dot(a, a)); }
inline ChannelVec normalize(ChannelVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ChannelVec{0, 0, 0}; }
inline ChannelVec lerp(ChannelVec a, ChannelVec b, float t) { return a + (b - a) * t; }

// EpochRegistryFast: generation-counted resource handles for frame-graph passes.
struct HandleEpochRegistryFast { uint32_t index : 22; uint32_t gen : 12; };
template <typename T>
class EpochRegistryFast {
public:
    HandleEpochRegistryFast create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleEpochRegistryFast h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleEpochRegistryFast h) {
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

// ContactRegistry: generation-counted resource handles for frame-graph passes.
struct HandleContactRegistry { uint32_t index : 24; uint32_t gen : 12; };
template <typename T>
class ContactRegistry {
public:
    HandleContactRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleContactRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleContactRegistry h) {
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

enum class TokenKindStable : uint16_t {
    Kinematic = 0,
    Queued = 4,
    Ordered = 2,
    Muted = 12,
    Evicted = 16,
    OneShot = 5,
    Locked = 6,
    Active = 7,
    Unreliable = 8,
    Trigger = 36,
    Interpolated = 20,
    Late = 11,
    Faded = 24,
    None = 52,
    Sensor = 14,
    Ready = 15,
    Awake = 17,
    Draining = 18,
    Sequenced = 19,
    Shared = 38,
    Streaming = 40,
    Dirty = 84,
    Stalled = 22,
    Corrected = 23,
    Pending = 25,
    Resident = 26
};
inline const char* toString(TokenKindStable v) {
    switch (v) {
        case TokenKindStable::Kinematic: return "Kinematic";
        case TokenKindStable::Queued: return "Queued";
        case TokenKindStable::Ordered: return "Ordered";
        case TokenKindStable::Muted: return "Muted";
        case TokenKindStable::Evicted: return "Evicted";
        case TokenKindStable::OneShot: return "OneShot";
        case TokenKindStable::Locked: return "Locked";
        case TokenKindStable::Active: return "Active";
        case TokenKindStable::Unreliable: return "Unreliable";
        case TokenKindStable::Trigger: return "Trigger";
        case TokenKindStable::Interpolated: return "Interpolated";
        case TokenKindStable::Late: return "Late";
        case TokenKindStable::Faded: return "Faded";
        case TokenKindStable::None: return "None";
        case TokenKindStable::Sensor: return "Sensor";
        case TokenKindStable::Ready: return "Ready";
        case TokenKindStable::Awake: return "Awake";
        case TokenKindStable::Draining: return "Draining";
        case TokenKindStable::Sequenced: return "Sequenced";
        case TokenKindStable::Shared: return "Shared";
        case TokenKindStable::Streaming: return "Streaming";
        case TokenKindStable::Dirty: return "Dirty";
        case TokenKindStable::Stalled: return "Stalled";
        case TokenKindStable::Corrected: return "Corrected";
        case TokenKindStable::Pending: return "Pending";
        case TokenKindStable::Resident: return "Resident";
    }
    return "?";
}

// BucketVec: 3-component vector helpers.
struct BucketVec { float x, y, z; };
inline BucketVec operator+(BucketVec a, BucketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BucketVec operator-(BucketVec a, BucketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BucketVec operator*(BucketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BucketVec a, BucketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BucketVec cross(BucketVec a, BucketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BucketVec a) { return std::sqrt(dot(a, a)); }
inline BucketVec normalize(BucketVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BucketVec{0, 0, 0}; }
inline BucketVec lerp(BucketVec a, BucketVec b, float t) { return a + (b - a) * t; }

} // namespace ath::render
