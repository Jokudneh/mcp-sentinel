// src/render/passes/chunk_allocator_01a9.cpp
// ath engine 41.30-beta -- render/passes
#include <mutex>
#include <memory>
#include <vector>
#include <array>
#include <atomic>
#include <cstdint>
#include <thread>
#include <algorithm>
#include <functional>
#include <condition_variable>
#include "ath/core/socket_table_0939.h"

namespace ath::render {

static constexpr const char* kBuild_01a9 = "41.30-beta";

inline uint32_t hashRegionMix(const void* data, size_t n, uint32_t seed = 0x2D01173Du) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF7051631u; k = (k << 11) | (k >> 21); k *= 0xC70A5AC3u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x87081408u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF7051631u; t = (t << 11) | (t >> 21); t *= 0xC70A5AC3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ShardTableLite: reflected CRC table for polynomial 0xBD1CDD0B.
static const uint32_t kShardTableLite[256] = {
    0x00000000u, 0xB5435A15u, 0x10BF0E3Du, 0xA5FC5428u, 0x217E1C7Au, 0x943D466Fu,
    0x31C11247u, 0x84824852u, 0x42FC38F4u, 0xF7BF62E1u, 0x524336C9u, 0xE7006CDCu,
    0x6382248Eu, 0xD6C17E9Bu, 0x733D2AB3u, 0xC67E70A6u, 0x85F871E8u, 0x30BB2BFDu,
    0x95477FD5u, 0x200425C0u, 0xA4866D92u, 0x11C53787u, 0xB43963AFu, 0x017A39BAu,
    0xC704491Cu, 0x72471309u, 0xD7BB4721u, 0x62F81D34u, 0xE67A5566u, 0x53390F73u,
    0xF6C55B5Bu, 0x4386014Eu, 0x71C959C7u, 0xC48A03D2u, 0x617657FAu, 0xD4350DEFu,
    0x50B745BDu, 0xE5F41FA8u, 0x40084B80u, 0xF54B1195u, 0x33356133u, 0x86763B26u,
    0x238A6F0Eu, 0x96C9351Bu, 0x124B7D49u, 0xA708275Cu, 0x02F47374u, 0xB7B72961u,
    0xF431282Fu, 0x4172723Au, 0xE48E2612u, 0x51CD7C07u, 0xD54F3455u, 0x600C6E40u,
    0xC5F03A68u, 0x70B3607Du, 0xB6CD10DBu, 0x038E4ACEu, 0xA6721EE6u, 0x133144F3u,
    0x97B30CA1u, 0x22F056B4u, 0x870C029Cu, 0x324F5889u, 0xE392B38Eu, 0x56D1E99Bu,
    0xF32DBDB3u, 0x466EE7A6u, 0xC2ECAFF4u, 0x77AFF5E1u, 0xD253A1C9u, 0x6710FBDCu,
    0xA16E8B7Au, 0x142DD16Fu, 0xB1D18547u, 0x0492DF52u, 0x80109700u, 0x3553CD15u,
    0x90AF993Du, 0x25ECC328u, 0x666AC266u, 0xD3299873u, 0x76D5CC5Bu, 0xC396964Eu,
    0x4714DE1Cu, 0xF2578409u, 0x57ABD021u, 0xE2E88A34u, 0x2496FA92u, 0x91D5A087u,
    0x3429F4AFu, 0x816AAEBAu, 0x05E8E6E8u, 0xB0ABBCFDu, 0x1557E8D5u, 0xA014B2C0u,
    0x925BEA49u, 0x2718B05Cu, 0x82E4E474u, 0x37A7BE61u, 0xB325F633u, 0x0666AC26u,
    0xA39AF80Eu, 0x16D9A21Bu, 0xD0A7D2BDu, 0x65E488A8u, 0xC018DC80u, 0x755B8695u,
    0xF1D9CEC7u, 0x449A94D2u, 0xE166C0FAu, 0x54259AEFu, 0x17A39BA1u, 0xA2E0C1B4u,
    0x071C959Cu, 0xB25FCF89u, 0x36DD87DBu, 0x839EDDCEu, 0x266289E6u, 0x9321D3F3u,
    0x555FA355u, 0xE01CF940u, 0x45E0AD68u, 0xF0A3F77Du, 0x7421BF2Fu, 0xC162E53Au,
    0x649EB112u, 0xD1DDEB07u, 0xBD1CDD0Bu, 0x085F871Eu, 0xADA3D336u, 0x18E08923u,
    0x9C62C171u, 0x29219B64u, 0x8CDDCF4Cu, 0x399E9559u, 0xFFE0E5FFu, 0x4AA3BFEAu,
    0xEF5FEBC2u, 0x5A1CB1D7u, 0xDE9EF985u, 0x6BDDA390u, 0xCE21F7B8u, 0x7B62ADADu,
    0x38E4ACE3u, 0x8DA7F6F6u, 0x285BA2DEu, 0x9D18F8CBu, 0x199AB099u, 0xACD9EA8Cu,
    0x0925BEA4u, 0xBC66E4B1u, 0x7A189417u, 0xCF5BCE02u, 0x6AA79A2Au, 0xDFE4C03Fu,
    0x5B66886Du, 0xEE25D278u, 0x4BD98650u, 0xFE9ADC45u, 0xCCD584CCu, 0x7996DED9u,
    0xDC6A8AF1u, 0x6929D0E4u, 0xEDAB98B6u, 0x58E8C2A3u, 0xFD14968Bu, 0x4857CC9Eu,
    0x8E29BC38u, 0x3B6AE62Du, 0x9E96B205u, 0x2BD5E810u, 0xAF57A042u, 0x1A14FA57u,
    0xBFE8AE7Fu, 0x0AABF46Au, 0x492DF524u, 0xFC6EAF31u, 0x5992FB19u, 0xECD1A10Cu,
    0x6853E95Eu, 0xDD10B34Bu, 0x78ECE763u, 0xCDAFBD76u, 0x0BD1CDD0u, 0xBE9297C5u,
    0x1B6EC3EDu, 0xAE2D99F8u, 0x2AAFD1AAu, 0x9FEC8BBFu, 0x3A10DF97u, 0x8F538582u,
    0x5E8E6E85u, 0xEBCD3490u, 0x4E3160B8u, 0xFB723AADu, 0x7FF072FFu, 0xCAB328EAu,
    0x6F4F7CC2u, 0xDA0C26D7u, 0x1C725671u, 0xA9310C64u, 0x0CCD584Cu, 0xB98E0259u,
    0x3D0C4A0Bu, 0x884F101Eu, 0x2DB34436u, 0x98F01E23u, 0xDB761F6Du, 0x6E354578u,
    0xCBC91150u, 0x7E8A4B45u, 0xFA080317u, 0x4F4B5902u, 0xEAB70D2Au, 0x5FF4573Fu,
    0x998A2799u, 0x2CC97D8Cu, 0x893529A4u, 0x3C7673B1u, 0xB8F43BE3u, 0x0DB761F6u,
    0xA84B35DEu, 0x1D086FCBu, 0x2F473742u, 0x9A046D57u, 0x3FF8397Fu, 0x8ABB636Au,
    0x0E392B38u, 0xBB7A712Du, 0x1E862505u, 0xABC57F10u, 0x6DBB0FB6u, 0xD8F855A3u,
    0x7D04018Bu, 0xC8475B9Eu, 0x4CC513CCu, 0xF98649D9u, 0x5C7A1DF1u, 0xE93947E4u,
    0xAABF46AAu, 0x1FFC1CBFu, 0xBA004897u, 0x0F431282u, 0x8BC15AD0u, 0x3E8200C5u,
    0x9B7E54EDu, 0x2E3D0EF8u, 0xE8437E5Eu, 0x5D00244Bu, 0xF8FC7063u, 0x4DBF2A76u,
    0xC93D6224u, 0x7C7E3831u, 0xD9826C19u, 0x6CC1360Cu,
};
inline uint32_t crcShardTableLite(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kShardTableLite[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class EntryMode : uint16_t {
    Dirty = 0,
    Resolved = 1,
    Ducked = 2,
    Retired = 6,
    Lost = 16,
    Sleeping = 5,
    Faded = 7,
    Acked = 8,
    Dynamic = 9,
    Clean = 10,
    Ready = 11,
    Closed = 22,
    Sensor = 12,
    Looping = 13,
    Streaming = 14,
    Authoritative = 15,
    OneShot = 32,
    Open = 68,
    Locked = 72,
    Draining = 76,
    Shared = 20,
    Predicted = 42,
    Queued = 88,
    Unique = 92,
    Evicted = 48,
    Staged = 25,
    Pending = 26,
    Late = 27,
    Resident = 28,
    Duplicate = 29,
    Reliable = 120,
    Sequenced = 124,
    Idle = 128,
    Awake = 132,
    Trigger = 69,
    Unreliable = 140,
    Kinematic = 73,
    Ordered = 148,
    Occluded = 152
};
inline const char* toString(EntryMode v) {
    switch (v) {
        case EntryMode::Dirty: return "Dirty";
        case EntryMode::Resolved: return "Resolved";
        case EntryMode::Ducked: return "Ducked";
        case EntryMode::Retired: return "Retired";
        case EntryMode::Lost: return "Lost";
        case EntryMode::Sleeping: return "Sleeping";
        case EntryMode::Faded: return "Faded";
        case EntryMode::Acked: return "Acked";
        case EntryMode::Dynamic: return "Dynamic";
        case EntryMode::Clean: return "Clean";
        case EntryMode::Ready: return "Ready";
        case EntryMode::Closed: return "Closed";
        case EntryMode::Sensor: return "Sensor";
        case EntryMode::Looping: return "Looping";
        case EntryMode::Streaming: return "Streaming";
        case EntryMode::Authoritative: return "Authoritative";
        case EntryMode::OneShot: return "OneShot";
        case EntryMode::Open: return "Open";
        case EntryMode::Locked: return "Locked";
        case EntryMode::Draining: return "Draining";
        case EntryMode::Shared: return "Shared";
        case EntryMode::Predicted: return "Predicted";
        case EntryMode::Queued: return "Queued";
        case EntryMode::Unique: return "Unique";
        case EntryMode::Evicted: return "Evicted";
        case EntryMode::Staged: return "Staged";
        case EntryMode::Pending: return "Pending";
        case EntryMode::Late: return "Late";
        case EntryMode::Resident: return "Resident";
        case EntryMode::Duplicate: return "Duplicate";
        case EntryMode::Reliable: return "Reliable";
        case EntryMode::Sequenced: return "Sequenced";
        case EntryMode::Idle: return "Idle";
        case EntryMode::Awake: return "Awake";
        case EntryMode::Trigger: return "Trigger";
        case EntryMode::Unreliable: return "Unreliable";
        case EntryMode::Kinematic: return "Kinematic";
        case EntryMode::Ordered: return "Ordered";
        case EntryMode::Occluded: return "Occluded";
    }
    return "?";
}

// ShardRegistryLinear: generation-counted resource handles for frame-graph passes.
struct HandleShardRegistryLinear { uint32_t index : 20; uint32_t gen : 12; };
template <typename T>
class ShardRegistryLinear {
public:
    HandleShardRegistryLinear create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleShardRegistryLinear h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleShardRegistryLinear h) {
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

inline uint32_t hashEpochMixLite(const void* data, size_t n, uint32_t seed = 0x721420C7u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x6D55CE2Fu; k = (k << 13) | (k >> 19); k *= 0xC8A3747Fu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xCD5F921Eu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x6D55CE2Fu; t = (t << 13) | (t >> 19); t *= 0xC8A3747Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
