// src/render/backend/pixel_writer_05f7.h
// ath engine 41.30-beta -- render/backend
#pragma once
#include <utility>
#include <cstring>
#include <algorithm>
#include <array>
#include <cstddef>
#include <mutex>
#include <cmath>
#include <atomic>
#include <string>
#include "ath/core/probe_heap_0519.h"

namespace ath::render {

static constexpr const char* kBuild_05f7 = "41.30-beta";

enum class EntryKindEx : uint16_t {
    Unique = 0,
    Resident = 2,
    Ordered = 3,
    Evicted = 4,
    Draining = 16,
    Stalled = 10,
    Pending = 24,
    Retired = 14,
    Looping = 8,
    Interpolated = 9,
    Active = 40,
    Closed = 22,
    Faded = 12,
    Muted = 13,
    Corrected = 15,
    Resolved = 60,
    Clean = 64,
    Idle = 17,
    Static = 18,
    Unreliable = 76,
    Locked = 20,
    Queued = 21
};
inline const char* toString(EntryKindEx v) {
    switch (v) {
        case EntryKindEx::Unique: return "Unique";
        case EntryKindEx::Resident: return "Resident";
        case EntryKindEx::Ordered: return "Ordered";
        case EntryKindEx::Evicted: return "Evicted";
        case EntryKindEx::Draining: return "Draining";
        case EntryKindEx::Stalled: return "Stalled";
        case EntryKindEx::Pending: return "Pending";
        case EntryKindEx::Retired: return "Retired";
        case EntryKindEx::Looping: return "Looping";
        case EntryKindEx::Interpolated: return "Interpolated";
        case EntryKindEx::Active: return "Active";
        case EntryKindEx::Closed: return "Closed";
        case EntryKindEx::Faded: return "Faded";
        case EntryKindEx::Muted: return "Muted";
        case EntryKindEx::Corrected: return "Corrected";
        case EntryKindEx::Resolved: return "Resolved";
        case EntryKindEx::Clean: return "Clean";
        case EntryKindEx::Idle: return "Idle";
        case EntryKindEx::Static: return "Static";
        case EntryKindEx::Unreliable: return "Unreliable";
        case EntryKindEx::Locked: return "Locked";
        case EntryKindEx::Queued: return "Queued";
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
inline CursorVec normalize(CursorVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : CursorVec{0, 0, 0}; }
inline CursorVec lerp(CursorVec a, CursorVec b, float t) { return a + (b - a) * t; }

// ReplicaRegistry: generation-counted resource handles for frame-graph passes.
struct HandleReplicaRegistry { uint32_t index : 22; uint32_t gen : 10; };
template <typename T>
class ReplicaRegistry {
public:
    HandleReplicaRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleReplicaRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleReplicaRegistry h) {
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

enum class InputState : uint16_t {
    Corrected = 0,
    Streaming = 1,
    Occluded = 8,
    Looping = 3,
    Reliable = 9,
    Duplicate = 10,
    Shared = 6,
    Idle = 7,
    Sleeping = 32,
    Resident = 36,
    Faded = 40,
    Active = 44,
    Closed = 12
};
inline const char* toString(InputState v) {
    switch (v) {
        case InputState::Corrected: return "Corrected";
        case InputState::Streaming: return "Streaming";
        case InputState::Occluded: return "Occluded";
        case InputState::Looping: return "Looping";
        case InputState::Reliable: return "Reliable";
        case InputState::Duplicate: return "Duplicate";
        case InputState::Shared: return "Shared";
        case InputState::Idle: return "Idle";
        case InputState::Sleeping: return "Sleeping";
        case InputState::Resident: return "Resident";
        case InputState::Faded: return "Faded";
        case InputState::Active: return "Active";
        case InputState::Closed: return "Closed";
    }
    return "?";
}

inline uint32_t hashBucketMix(const void* data, size_t n, uint32_t seed = 0x8B130CE4u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xCC41613Bu; k = (k << 11) | (k >> 21); k *= 0xCA86C3B5u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x287DC897u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xCC41613Bu; t = (t << 11) | (t >> 21); t *= 0xCA86C3B5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashFenceMix(const void* data, size_t n, uint32_t seed = 0x238D0A0Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x1864BA7Fu; k = (k << 16) | (k >> 16); k *= 0xBEF02E05u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xA046E38Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x1864BA7Fu; t = (t << 16) | (t >> 16); t *= 0xBEF02E05u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChannelRegistry: generation-counted resource handles for frame-graph passes.
struct HandleChannelRegistry { uint32_t index : 24; uint32_t gen : 10; };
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

// BatchVecPacked: 3-component vector helpers.
struct BatchVecPacked { float x, y, z; };
inline BatchVecPacked operator+(BatchVecPacked a, BatchVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BatchVecPacked operator-(BatchVecPacked a, BatchVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BatchVecPacked operator*(BatchVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BatchVecPacked a, BatchVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BatchVecPacked cross(BatchVecPacked a, BatchVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BatchVecPacked a) { return std::sqrt(dot(a, a)); }
inline BatchVecPacked normalize(BatchVecPacked a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : BatchVecPacked{0, 0, 0}; }
inline BatchVecPacked lerp(BatchVecPacked a, BatchVecPacked b, float t) { return a + (b - a) * t; }

enum class GlyphModeLocal : uint16_t {
    Resident = 0,
    Predicted = 2,
    Looping = 4,
    Dynamic = 3,
    Dirty = 8,
    Open = 10,
    Sensor = 12,
    Reliable = 7,
    Duplicate = 9,
    Muted = 36,
    Awake = 40,
    Authoritative = 11,
    Ordered = 24,
    Closed = 13,
    Acked = 56,
    Idle = 30,
    Sequenced = 64,
    Static = 17,
    Active = 37,
    Visible = 76,
    Shared = 80,
    Faded = 21,
    Sleeping = 22,
    None = 92,
    Unreliable = 25,
    Interpolated = 26,
    Stalled = 52,
    Pending = 27,
    OneShot = 28,
    Clean = 116,
    Occluded = 31,
    Queued = 32,
    Resolved = 33,
    Ready = 34,
    Trigger = 35,
    Kinematic = 140,
    Staged = 72,
    Draining = 148,
    Culled = 38,
    Late = 39
};
inline const char* toString(GlyphModeLocal v) {
    switch (v) {
        case GlyphModeLocal::Resident: return "Resident";
        case GlyphModeLocal::Predicted: return "Predicted";
        case GlyphModeLocal::Looping: return "Looping";
        case GlyphModeLocal::Dynamic: return "Dynamic";
        case GlyphModeLocal::Dirty: return "Dirty";
        case GlyphModeLocal::Open: return "Open";
        case GlyphModeLocal::Sensor: return "Sensor";
        case GlyphModeLocal::Reliable: return "Reliable";
        case GlyphModeLocal::Duplicate: return "Duplicate";
        case GlyphModeLocal::Muted: return "Muted";
        case GlyphModeLocal::Awake: return "Awake";
        case GlyphModeLocal::Authoritative: return "Authoritative";
        case GlyphModeLocal::Ordered: return "Ordered";
        case GlyphModeLocal::Closed: return "Closed";
        case GlyphModeLocal::Acked: return "Acked";
        case GlyphModeLocal::Idle: return "Idle";
        case GlyphModeLocal::Sequenced: return "Sequenced";
        case GlyphModeLocal::Static: return "Static";
        case GlyphModeLocal::Active: return "Active";
        case GlyphModeLocal::Visible: return "Visible";
        case GlyphModeLocal::Shared: return "Shared";
        case GlyphModeLocal::Faded: return "Faded";
        case GlyphModeLocal::Sleeping: return "Sleeping";
        case GlyphModeLocal::None: return "None";
        case GlyphModeLocal::Unreliable: return "Unreliable";
        case GlyphModeLocal::Interpolated: return "Interpolated";
        case GlyphModeLocal::Stalled: return "Stalled";
        case GlyphModeLocal::Pending: return "Pending";
        case GlyphModeLocal::OneShot: return "OneShot";
        case GlyphModeLocal::Clean: return "Clean";
        case GlyphModeLocal::Occluded: return "Occluded";
        case GlyphModeLocal::Queued: return "Queued";
        case GlyphModeLocal::Resolved: return "Resolved";
        case GlyphModeLocal::Ready: return "Ready";
        case GlyphModeLocal::Trigger: return "Trigger";
        case GlyphModeLocal::Kinematic: return "Kinematic";
        case GlyphModeLocal::Staged: return "Staged";
        case GlyphModeLocal::Draining: return "Draining";
        case GlyphModeLocal::Culled: return "Culled";
        case GlyphModeLocal::Late: return "Late";
    }
    return "?";
}

enum class TokenMode : uint16_t {
    Sensor = 0,
    Evicted = 2,
    Resident = 3,
    Ordered = 4,
    Late = 5,
    Visible = 10,
    Clean = 24,
    Authoritative = 14,
    Pending = 8,
    Lost = 9,
    Ducked = 11,
    Predicted = 44,
    Unique = 12,
    Duplicate = 13,
    Awake = 56,
    Interpolated = 15,
    Retired = 64,
    Culled = 68,
    OneShot = 36,
    Resolved = 19,
    Open = 20,
    Staged = 42
};
inline const char* toString(TokenMode v) {
    switch (v) {
        case TokenMode::Sensor: return "Sensor";
        case TokenMode::Evicted: return "Evicted";
        case TokenMode::Resident: return "Resident";
        case TokenMode::Ordered: return "Ordered";
        case TokenMode::Late: return "Late";
        case TokenMode::Visible: return "Visible";
        case TokenMode::Clean: return "Clean";
        case TokenMode::Authoritative: return "Authoritative";
        case TokenMode::Pending: return "Pending";
        case TokenMode::Lost: return "Lost";
        case TokenMode::Ducked: return "Ducked";
        case TokenMode::Predicted: return "Predicted";
        case TokenMode::Unique: return "Unique";
        case TokenMode::Duplicate: return "Duplicate";
        case TokenMode::Awake: return "Awake";
        case TokenMode::Interpolated: return "Interpolated";
        case TokenMode::Retired: return "Retired";
        case TokenMode::Culled: return "Culled";
        case TokenMode::OneShot: return "OneShot";
        case TokenMode::Resolved: return "Resolved";
        case TokenMode::Open: return "Open";
        case TokenMode::Staged: return "Staged";
    }
    return "?";
}

// CursorTablePacked: reflected CRC table for polynomial 0x0C053951.
static const uint32_t kCursorTablePacked[256] = {
    0x00000000u, 0x0B0F661Bu, 0x0E14BE95u, 0x051BD88Eu, 0x04230F89u, 0x0F2C6992u,
    0x0A37B11Cu, 0x0138D707u, 0x08461F12u, 0x03497909u, 0x0652A187u, 0x0D5DC79Cu,
    0x0C65109Bu, 0x076A7680u, 0x0271AE0Eu, 0x097EC815u, 0x08864C87u, 0x03892A9Cu,
    0x0692F212u, 0x0D9D9409u, 0x0CA5430Eu, 0x07AA2515u, 0x02B1FD9Bu, 0x09BE9B80u,
    0x00C05395u, 0x0BCF358Eu, 0x0ED4ED00u, 0x05DB8B1Bu, 0x04E35C1Cu, 0x0FEC3A07u,
    0x0AF7E289u, 0x01F88492u, 0x0906EBADu, 0x02098DB6u, 0x07125538u, 0x0C1D3323u,
    0x0D25E424u, 0x062A823Fu, 0x03315AB1u, 0x083E3CAAu, 0x0140F4BFu, 0x0A4F92A4u,
    0x0F544A2Au, 0x045B2C31u, 0x0563FB36u, 0x0E6C9D2Du, 0x0B7745A3u, 0x007823B8u,
    0x0180A72Au, 0x0A8FC131u, 0x0F9419BFu, 0x049B7FA4u, 0x05A3A8A3u, 0x0EACCEB8u,
    0x0BB71636u, 0x00B8702Du, 0x09C6B838u, 0x02C9DE23u, 0x07D206ADu, 0x0CDD60B6u,
    0x0DE5B7B1u, 0x06EAD1AAu, 0x03F10924u, 0x08FE6F3Fu, 0x0A07A5F9u, 0x0108C3E2u,
    0x04131B6Cu, 0x0F1C7D77u, 0x0E24AA70u, 0x052BCC6Bu, 0x003014E5u, 0x0B3F72FEu,
    0x0241BAEBu, 0x094EDCF0u, 0x0C55047Eu, 0x075A6265u, 0x0662B562u, 0x0D6DD379u,
    0x08760BF7u, 0x03796DECu, 0x0281E97Eu, 0x098E8F65u, 0x0C9557EBu, 0x079A31F0u,
    0x06A2E6F7u, 0x0DAD80ECu, 0x08B65862u, 0x03B93E79u, 0x0AC7F66Cu, 0x01C89077u,
    0x04D348F9u, 0x0FDC2EE2u, 0x0EE4F9E5u, 0x05EB9FFEu, 0x00F04770u, 0x0BFF216Bu,
    0x03014E54u, 0x080E284Fu, 0x0D15F0C1u, 0x061A96DAu, 0x072241DDu, 0x0C2D27C6u,
    0x0936FF48u, 0x02399953u, 0x0B475146u, 0x0048375Du, 0x0553EFD3u, 0x0E5C89C8u,
    0x0F645ECFu, 0x046B38D4u, 0x0170E05Au, 0x0A7F8641u, 0x0B8702D3u, 0x008864C8u,
    0x0593BC46u, 0x0E9CDA5Du, 0x0FA40D5Au, 0x04AB6B41u, 0x01B0B3CFu, 0x0ABFD5D4u,
    0x03C11DC1u, 0x08CE7BDAu, 0x0DD5A354u, 0x06DAC54Fu, 0x07E21248u, 0x0CED7453u,
    0x09F6ACDDu, 0x02F9CAC6u, 0x0C053951u, 0x070A5F4Au, 0x021187C4u, 0x091EE1DFu,
    0x082636D8u, 0x032950C3u, 0x0632884Du, 0x0D3DEE56u, 0x04432643u, 0x0F4C4058u,
    0x0A5798D6u, 0x0158FECDu, 0x006029CAu, 0x0B6F4FD1u, 0x0E74975Fu, 0x057BF144u,
    0x048375D6u, 0x0F8C13CDu, 0x0A97CB43u, 0x0198AD58u, 0x00A07A5Fu, 0x0BAF1C44u,
    0x0EB4C4CAu, 0x05BBA2D1u, 0x0CC56AC4u, 0x07CA0CDFu, 0x02D1D451u, 0x09DEB24Au,
    0x08E6654Du, 0x03E90356u, 0x06F2DBD8u, 0x0DFDBDC3u, 0x0503D2FCu, 0x0E0CB4E7u,
    0x0B176C69u, 0x00180A72u, 0x0120DD75u, 0x0A2FBB6Eu, 0x0F3463E0u, 0x043B05FBu,
    0x0D45CDEEu, 0x064AABF5u, 0x0351737Bu, 0x085E1560u, 0x0966C267u, 0x0269A47Cu,
    0x07727CF2u, 0x0C7D1AE9u, 0x0D859E7Bu, 0x068AF860u, 0x039120EEu, 0x089E46F5u,
    0x09A691F2u, 0x02A9F7E9u, 0x07B22F67u, 0x0CBD497Cu, 0x05C38169u, 0x0ECCE772u,
    0x0BD73FFCu, 0x00D859E7u, 0x01E08EE0u, 0x0AEFE8FBu, 0x0FF43075u, 0x04FB566Eu,
    0x06029CA8u, 0x0D0DFAB3u, 0x0816223Du, 0x03194426u, 0x02219321u, 0x092EF53Au,
    0x0C352DB4u, 0x073A4BAFu, 0x0E4483BAu, 0x054BE5A1u, 0x00503D2Fu, 0x0B5F5B34u,
    0x0A678C33u, 0x0168EA28u, 0x047332A6u, 0x0F7C54BDu, 0x0E84D02Fu, 0x058BB634u,
    0x00906EBAu, 0x0B9F08A1u, 0x0AA7DFA6u, 0x01A8B9BDu, 0x04B36133u, 0x0FBC0728u,
    0x06C2CF3Du, 0x0DCDA926u, 0x08D671A8u, 0x03D917B3u, 0x02E1C0B4u, 0x09EEA6AFu,
    0x0CF57E21u, 0x07FA183Au, 0x0F047705u, 0x040B111Eu, 0x0110C990u, 0x0A1FAF8Bu,
    0x0B27788Cu, 0x00281E97u, 0x0533C619u, 0x0E3CA002u, 0x07426817u, 0x0C4D0E0Cu,
    0x0956D682u, 0x0259B099u, 0x0361679Eu, 0x086E0185u, 0x0D75D90Bu, 0x067ABF10u,
    0x07823B82u, 0x0C8D5D99u, 0x09968517u, 0x0299E30Cu, 0x03A1340Bu, 0x08AE5210u,
    0x0DB58A9Eu, 0x06BAEC85u, 0x0FC42490u, 0x04CB428Bu, 0x01D09A05u, 0x0ADFFC1Eu,
    0x0BE72B19u, 0x00E84D02u, 0x05F3958Cu, 0x0EFCF397u,
};
inline uint32_t crcCursorTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCursorTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashVoiceMixShared(const void* data, size_t n, uint32_t seed = 0x62DAFCCEu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC4ED58F3u; k = (k << 17) | (k >> 15); k *= 0x6A5D9B01u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x425ADA4Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC4ED58F3u; t = (t << 17) | (t >> 15); t *= 0x6A5D9B01u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class ShardMode : uint16_t {
    Corrected = 0,
    Muted = 1,
    Active = 8,
    Ready = 3,
    Kinematic = 4,
    Acked = 10,
    None = 24,
    Open = 7,
    Closed = 16,
    Stalled = 9,
    Retired = 11,
    Dynamic = 12,
    Late = 13,
    Lost = 14,
    Queued = 28,
    Draining = 15,
    Sleeping = 32,
    Authoritative = 17,
    Unique = 36,
    Dirty = 19,
    Streaming = 20,
    Pending = 21,
    Resolved = 22,
    Visible = 23,
    Unreliable = 96,
    OneShot = 50,
    Resident = 104,
    Evicted = 27,
    Static = 29,
    Occluded = 30,
    Sequenced = 31
};
inline const char* toString(ShardMode v) {
    switch (v) {
        case ShardMode::Corrected: return "Corrected";
        case ShardMode::Muted: return "Muted";
        case ShardMode::Active: return "Active";
        case ShardMode::Ready: return "Ready";
        case ShardMode::Kinematic: return "Kinematic";
        case ShardMode::Acked: return "Acked";
        case ShardMode::None: return "None";
        case ShardMode::Open: return "Open";
        case ShardMode::Closed: return "Closed";
        case ShardMode::Stalled: return "Stalled";
        case ShardMode::Retired: return "Retired";
        case ShardMode::Dynamic: return "Dynamic";
        case ShardMode::Late: return "Late";
        case ShardMode::Lost: return "Lost";
        case ShardMode::Queued: return "Queued";
        case ShardMode::Draining: return "Draining";
        case ShardMode::Sleeping: return "Sleeping";
        case ShardMode::Authoritative: return "Authoritative";
        case ShardMode::Unique: return "Unique";
        case ShardMode::Dirty: return "Dirty";
        case ShardMode::Streaming: return "Streaming";
        case ShardMode::Pending: return "Pending";
        case ShardMode::Resolved: return "Resolved";
        case ShardMode::Visible: return "Visible";
        case ShardMode::Unreliable: return "Unreliable";
        case ShardMode::OneShot: return "OneShot";
        case ShardMode::Resident: return "Resident";
        case ShardMode::Evicted: return "Evicted";
        case ShardMode::Static: return "Static";
        case ShardMode::Occluded: return "Occluded";
        case ShardMode::Sequenced: return "Sequenced";
    }
    return "?";
}

// IslandSinkSparse: ring of formatted log records; oldest overwritten when full.
class IslandSinkSparse {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashVoiceMix(const void* data, size_t n, uint32_t seed = 0x73E6A127u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x466E1B0Bu; k = (k << 16) | (k >> 16); k *= 0x2B2B7D8Bu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x2D2BBEE9u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x466E1B0Bu; t = (t << 16) | (t >> 16); t *= 0x2B2B7D8Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashPacketMix(const void* data, size_t n, uint32_t seed = 0x9EF3405Eu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xB80B93BBu; k = (k << 12) | (k >> 20); k *= 0x4430250Bu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xA28636B5u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xB80B93BBu; t = (t << 12) | (t >> 20); t *= 0x4430250Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class ShardKindLocal : uint16_t {
    Idle = 0,
    Late = 2,
    Acked = 4,
    Sleeping = 6,
    Queued = 8,
    Trigger = 20,
    Predicted = 7,
    Active = 9,
    Unreliable = 10,
    OneShot = 11,
    Kinematic = 40,
    Ready = 22,
    Locked = 12,
    Evicted = 26,
    Lost = 28,
    Duplicate = 60,
    Stalled = 16,
    Resident = 68,
    Clean = 18
};
inline const char* toString(ShardKindLocal v) {
    switch (v) {
        case ShardKindLocal::Idle: return "Idle";
        case ShardKindLocal::Late: return "Late";
        case ShardKindLocal::Acked: return "Acked";
        case ShardKindLocal::Sleeping: return "Sleeping";
        case ShardKindLocal::Queued: return "Queued";
        case ShardKindLocal::Trigger: return "Trigger";
        case ShardKindLocal::Predicted: return "Predicted";
        case ShardKindLocal::Active: return "Active";
        case ShardKindLocal::Unreliable: return "Unreliable";
        case ShardKindLocal::OneShot: return "OneShot";
        case ShardKindLocal::Kinematic: return "Kinematic";
        case ShardKindLocal::Ready: return "Ready";
        case ShardKindLocal::Locked: return "Locked";
        case ShardKindLocal::Evicted: return "Evicted";
        case ShardKindLocal::Lost: return "Lost";
        case ShardKindLocal::Duplicate: return "Duplicate";
        case ShardKindLocal::Stalled: return "Stalled";
        case ShardKindLocal::Resident: return "Resident";
        case ShardKindLocal::Clean: return "Clean";
    }
    return "?";
}

// GlyphRegistryLite: generation-counted resource handles for frame-graph passes.
struct HandleGlyphRegistryLite { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class GlyphRegistryLite {
public:
    HandleGlyphRegistryLite create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleGlyphRegistryLite h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleGlyphRegistryLite h) {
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

enum class ReplicaModeStable : uint16_t {
    Muted = 0,
    Ready = 1,
    Resident = 2,
    Dirty = 3,
    Duplicate = 8,
    Queued = 5,
    Faded = 24,
    Unreliable = 7,
    Ducked = 32,
    Shared = 9,
    Lost = 20,
    Sensor = 22,
    Stalled = 12,
    Late = 26,
    Static = 28,
    Reliable = 15,
    Ordered = 33,
    Clean = 34,
    Interpolated = 36,
    Culled = 19,
    Evicted = 21,
    Predicted = 23
};
inline const char* toString(ReplicaModeStable v) {
    switch (v) {
        case ReplicaModeStable::Muted: return "Muted";
        case ReplicaModeStable::Ready: return "Ready";
        case ReplicaModeStable::Resident: return "Resident";
        case ReplicaModeStable::Dirty: return "Dirty";
        case ReplicaModeStable::Duplicate: return "Duplicate";
        case ReplicaModeStable::Queued: return "Queued";
        case ReplicaModeStable::Faded: return "Faded";
        case ReplicaModeStable::Unreliable: return "Unreliable";
        case ReplicaModeStable::Ducked: return "Ducked";
        case ReplicaModeStable::Shared: return "Shared";
        case ReplicaModeStable::Lost: return "Lost";
        case ReplicaModeStable::Sensor: return "Sensor";
        case ReplicaModeStable::Stalled: return "Stalled";
        case ReplicaModeStable::Late: return "Late";
        case ReplicaModeStable::Static: return "Static";
        case ReplicaModeStable::Reliable: return "Reliable";
        case ReplicaModeStable::Ordered: return "Ordered";
        case ReplicaModeStable::Clean: return "Clean";
        case ReplicaModeStable::Interpolated: return "Interpolated";
        case ReplicaModeStable::Culled: return "Culled";
        case ReplicaModeStable::Evicted: return "Evicted";
        case ReplicaModeStable::Predicted: return "Predicted";
    }
    return "?";
}

// NodeVecShared: 3-component vector helpers.
struct NodeVecShared { float x, y, z; };
inline NodeVecShared operator+(NodeVecShared a, NodeVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline NodeVecShared operator-(NodeVecShared a, NodeVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline NodeVecShared operator*(NodeVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(NodeVecShared a, NodeVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline NodeVecShared cross(NodeVecShared a, NodeVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(NodeVecShared a) { return std::sqrt(dot(a, a)); }
inline NodeVecShared normalize(NodeVecShared a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : NodeVecShared{0, 0, 0}; }
inline NodeVecShared lerp(NodeVecShared a, NodeVecShared b, float t) { return a + (b - a) * t; }

enum class CursorMode : uint16_t {
    Evicted = 0,
    Static = 1,
    Dirty = 2,
    Shared = 12,
    Clean = 4,
    Duplicate = 20,
    Trigger = 6,
    Acked = 7,
    Authoritative = 8,
    Locked = 36,
    Draining = 40,
    Open = 11,
    Sensor = 13,
    Interpolated = 14,
    Awake = 56,
    Late = 30,
    Faded = 16,
    Ordered = 34,
    Idle = 37,
    Corrected = 38,
    Stalled = 21,
    Muted = 22,
    Unique = 88,
    Ready = 46,
    Visible = 48,
    Kinematic = 50,
    Streaming = 26,
    OneShot = 27,
    Pending = 112,
    Closed = 58,
    Sleeping = 120,
    Reliable = 124,
    Occluded = 32
};
inline const char* toString(CursorMode v) {
    switch (v) {
        case CursorMode::Evicted: return "Evicted";
        case CursorMode::Static: return "Static";
        case CursorMode::Dirty: return "Dirty";
        case CursorMode::Shared: return "Shared";
        case CursorMode::Clean: return "Clean";
        case CursorMode::Duplicate: return "Duplicate";
        case CursorMode::Trigger: return "Trigger";
        case CursorMode::Acked: return "Acked";
        case CursorMode::Authoritative: return "Authoritative";
        case CursorMode::Locked: return "Locked";
        case CursorMode::Draining: return "Draining";
        case CursorMode::Open: return "Open";
        case CursorMode::Sensor: return "Sensor";
        case CursorMode::Interpolated: return "Interpolated";
        case CursorMode::Awake: return "Awake";
        case CursorMode::Late: return "Late";
        case CursorMode::Faded: return "Faded";
        case CursorMode::Ordered: return "Ordered";
        case CursorMode::Idle: return "Idle";
        case CursorMode::Corrected: return "Corrected";
        case CursorMode::Stalled: return "Stalled";
        case CursorMode::Muted: return "Muted";
        case CursorMode::Unique: return "Unique";
        case CursorMode::Ready: return "Ready";
        case CursorMode::Visible: return "Visible";
        case CursorMode::Kinematic: return "Kinematic";
        case CursorMode::Streaming: return "Streaming";
        case CursorMode::OneShot: return "OneShot";
        case CursorMode::Pending: return "Pending";
        case CursorMode::Closed: return "Closed";
        case CursorMode::Sleeping: return "Sleeping";
        case CursorMode::Reliable: return "Reliable";
        case CursorMode::Occluded: return "Occluded";
    }
    return "?";
}

} // namespace ath::render
