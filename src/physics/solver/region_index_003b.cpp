// src/physics/solver/region_index_003b.cpp
// ath engine 41.30-beta -- physics/solver
#include <functional>
#include <cstring>
#include <utility>
#include <vector>
#include <new>
#include "ath/ui/pixel_stream_0528.h"

namespace ath::physics {

static constexpr const char* kBuild_003b = "41.30-beta";

inline uint32_t hashBatchMixFast(const void* data, size_t n, uint32_t seed = 0x15F2CE25u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x45D551B7u; k = (k << 12) | (k >> 20); k *= 0x6DC3AEB9u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x0CB76941u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x45D551B7u; t = (t << 12) | (t >> 20); t *= 0x6DC3AEB9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BucketVecLocal: 3-component vector helpers.
struct BucketVecLocal { float x, y, z; };
inline BucketVecLocal operator+(BucketVecLocal a, BucketVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BucketVecLocal operator-(BucketVecLocal a, BucketVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BucketVecLocal operator*(BucketVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BucketVecLocal a, BucketVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BucketVecLocal cross(BucketVecLocal a, BucketVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BucketVecLocal a) { return std::sqrt(dot(a, a)); }
inline BucketVecLocal normalize(BucketVecLocal a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BucketVecLocal{0, 0, 0}; }
inline BucketVecLocal lerp(BucketVecLocal a, BucketVecLocal b, float t) { return a + (b - a) * t; }

// AnchorTableLocal: reflected CRC table for polynomial 0x98078E53.
static const uint32_t kAnchorTableLocal[256] = {
    0x00000000u, 0xEBD532E4u, 0xE7A5796Fu, 0x0C704B8Bu, 0xFF45EE79u, 0x1490DC9Du,
    0x18E09716u, 0xF335A5F2u, 0xCE84C055u, 0x2551F2B1u, 0x2921B93Au, 0xC2F48BDEu,
    0x31C12E2Cu, 0xDA141CC8u, 0xD6645743u, 0x3DB165A7u, 0xAD069C0Du, 0x46D3AEE9u,
    0x4AA3E562u, 0xA176D786u, 0x52437274u, 0xB9964090u, 0xB5E60B1Bu, 0x5E3339FFu,
    0x63825C58u, 0x88576EBCu, 0x84272537u, 0x6FF217D3u, 0x9CC7B221u, 0x771280C5u,
    0x7B62CB4Eu, 0x90B7F9AAu, 0x6A0224BDu, 0x81D71659u, 0x8DA75DD2u, 0x66726F36u,
    0x9547CAC4u, 0x7E92F820u, 0x72E2B3ABu, 0x9937814Fu, 0xA486E4E8u, 0x4F53D60Cu,
    0x43239D87u, 0xA8F6AF63u, 0x5BC30A91u, 0xB0163875u, 0xBC6673FEu, 0x57B3411Au,
    0xC704B8B0u, 0x2CD18A54u, 0x20A1C1DFu, 0xCB74F33Bu, 0x384156C9u, 0xD394642Du,
    0xDFE42FA6u, 0x34311D42u, 0x098078E5u, 0xE2554A01u, 0xEE25018Au, 0x05F0336Eu,
    0xF6C5969Cu, 0x1D10A478u, 0x1160EFF3u, 0xFAB5DD17u, 0xD404497Au, 0x3FD17B9Eu,
    0x33A13015u, 0xD87402F1u, 0x2B41A703u, 0xC09495E7u, 0xCCE4DE6Cu, 0x2731EC88u,
    0x1A80892Fu, 0xF155BBCBu, 0xFD25F040u, 0x16F0C2A4u, 0xE5C56756u, 0x0E1055B2u,
    0x02601E39u, 0xE9B52CDDu, 0x7902D577u, 0x92D7E793u, 0x9EA7AC18u, 0x75729EFCu,
    0x86473B0Eu, 0x6D9209EAu, 0x61E24261u, 0x8A377085u, 0xB7861522u, 0x5C5327C6u,
    0x50236C4Du, 0xBBF65EA9u, 0x48C3FB5Bu, 0xA316C9BFu, 0xAF668234u, 0x44B3B0D0u,
    0xBE066DC7u, 0x55D35F23u, 0x59A314A8u, 0xB276264Cu, 0x414383BEu, 0xAA96B15Au,
    0xA6E6FAD1u, 0x4D33C835u, 0x7082AD92u, 0x9B579F76u, 0x9727D4FDu, 0x7CF2E619u,
    0x8FC743EBu, 0x6412710Fu, 0x68623A84u, 0x83B70860u, 0x1300F1CAu, 0xF8D5C32Eu,
    0xF4A588A5u, 0x1F70BA41u, 0xEC451FB3u, 0x07902D57u, 0x0BE066DCu, 0xE0355438u,
    0xDD84319Fu, 0x3651037Bu, 0x3A2148F0u, 0xD1F47A14u, 0x22C1DFE6u, 0xC914ED02u,
    0xC564A689u, 0x2EB1946Du, 0x98078E53u, 0x73D2BCB7u, 0x7FA2F73Cu, 0x9477C5D8u,
    0x6742602Au, 0x8C9752CEu, 0x80E71945u, 0x6B322BA1u, 0x56834E06u, 0xBD567CE2u,
    0xB1263769u, 0x5AF3058Du, 0xA9C6A07Fu, 0x4213929Bu, 0x4E63D910u, 0xA5B6EBF4u,
    0x3501125Eu, 0xDED420BAu, 0xD2A46B31u, 0x397159D5u, 0xCA44FC27u, 0x2191CEC3u,
    0x2DE18548u, 0xC634B7ACu, 0xFB85D20Bu, 0x1050E0EFu, 0x1C20AB64u, 0xF7F59980u,
    0x04C03C72u, 0xEF150E96u, 0xE365451Du, 0x08B077F9u, 0xF205AAEEu, 0x19D0980Au,
    0x15A0D381u, 0xFE75E165u, 0x0D404497u, 0xE6957673u, 0xEAE53DF8u, 0x01300F1Cu,
    0x3C816ABBu, 0xD754585Fu, 0xDB2413D4u, 0x30F12130u, 0xC3C484C2u, 0x2811B626u,
    0x2461FDADu, 0xCFB4CF49u, 0x5F0336E3u, 0xB4D60407u, 0xB8A64F8Cu, 0x53737D68u,
    0xA046D89Au, 0x4B93EA7Eu, 0x47E3A1F5u, 0xAC369311u, 0x9187F6B6u, 0x7A52C452u,
    0x76228FD9u, 0x9DF7BD3Du, 0x6EC218CFu, 0x85172A2Bu, 0x896761A0u, 0x62B25344u,
    0x4C03C729u, 0xA7D6F5CDu, 0xABA6BE46u, 0x40738CA2u, 0xB3462950u, 0x58931BB4u,
    0x54E3503Fu, 0xBF3662DBu, 0x8287077Cu, 0x69523598u, 0x65227E13u, 0x8EF74CF7u,
    0x7DC2E905u, 0x9617DBE1u, 0x9A67906Au, 0x71B2A28Eu, 0xE1055B24u, 0x0AD069C0u,
    0x06A0224Bu, 0xED7510AFu, 0x1E40B55Du, 0xF59587B9u, 0xF9E5CC32u, 0x1230FED6u,
    0x2F819B71u, 0xC454A995u, 0xC824E21Eu, 0x23F1D0FAu, 0xD0C47508u, 0x3B1147ECu,
    0x37610C67u, 0xDCB43E83u, 0x2601E394u, 0xCDD4D170u, 0xC1A49AFBu, 0x2A71A81Fu,
    0xD9440DEDu, 0x32913F09u, 0x3EE17482u, 0xD5344666u, 0xE88523C1u, 0x03501125u,
    0x0F205AAEu, 0xE4F5684Au, 0x17C0CDB8u, 0xFC15FF5Cu, 0xF065B4D7u, 0x1BB08633u,
    0x8B077F99u, 0x60D24D7Du, 0x6CA206F6u, 0x87773412u, 0x744291E0u, 0x9F97A304u,
    0x93E7E88Fu, 0x7832DA6Bu, 0x4583BFCCu, 0xAE568D28u, 0xA226C6A3u, 0x49F3F447u,
    0xBAC651B5u, 0x51136351u, 0x5D6328DAu, 0xB6B61A3Eu,
};
inline uint32_t crcAnchorTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kAnchorTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// IslandVecFast: 3-component vector helpers.
struct IslandVecFast { float x, y, z; };
inline IslandVecFast operator+(IslandVecFast a, IslandVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVecFast operator-(IslandVecFast a, IslandVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVecFast operator*(IslandVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVecFast a, IslandVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVecFast cross(IslandVecFast a, IslandVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVecFast a) { return std::sqrt(dot(a, a)); }
inline IslandVecFast normalize(IslandVecFast a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : IslandVecFast{0, 0, 0}; }
inline IslandVecFast lerp(IslandVecFast a, IslandVecFast b, float t) { return a + (b - a) * t; }

enum class VoiceKindOrdered : uint16_t {
    Culled = 0,
    Locked = 4,
    Visible = 2,
    Closed = 6,
    Ready = 5,
    Stalled = 20,
    Lost = 7,
    Static = 28,
    Ordered = 32,
    None = 9,
    Evicted = 40,
    Reliable = 22,
    Queued = 24,
    Acked = 52,
    Clean = 14,
    Draining = 30,
    Kinematic = 16,
    Authoritative = 17,
    Pending = 72,
    Ducked = 19,
    Staged = 80,
    Late = 42,
    Corrected = 23,
    Trigger = 25,
    Dynamic = 26,
    Predicted = 27,
    Idle = 29,
    Occluded = 108,
    Open = 31,
    Resolved = 116,
    Awake = 33,
    Dirty = 34,
    Faded = 35
};
inline const char* toString(VoiceKindOrdered v) {
    switch (v) {
        case VoiceKindOrdered::Culled: return "Culled";
        case VoiceKindOrdered::Locked: return "Locked";
        case VoiceKindOrdered::Visible: return "Visible";
        case VoiceKindOrdered::Closed: return "Closed";
        case VoiceKindOrdered::Ready: return "Ready";
        case VoiceKindOrdered::Stalled: return "Stalled";
        case VoiceKindOrdered::Lost: return "Lost";
        case VoiceKindOrdered::Static: return "Static";
        case VoiceKindOrdered::Ordered: return "Ordered";
        case VoiceKindOrdered::None: return "None";
        case VoiceKindOrdered::Evicted: return "Evicted";
        case VoiceKindOrdered::Reliable: return "Reliable";
        case VoiceKindOrdered::Queued: return "Queued";
        case VoiceKindOrdered::Acked: return "Acked";
        case VoiceKindOrdered::Clean: return "Clean";
        case VoiceKindOrdered::Draining: return "Draining";
        case VoiceKindOrdered::Kinematic: return "Kinematic";
        case VoiceKindOrdered::Authoritative: return "Authoritative";
        case VoiceKindOrdered::Pending: return "Pending";
        case VoiceKindOrdered::Ducked: return "Ducked";
        case VoiceKindOrdered::Staged: return "Staged";
        case VoiceKindOrdered::Late: return "Late";
        case VoiceKindOrdered::Corrected: return "Corrected";
        case VoiceKindOrdered::Trigger: return "Trigger";
        case VoiceKindOrdered::Dynamic: return "Dynamic";
        case VoiceKindOrdered::Predicted: return "Predicted";
        case VoiceKindOrdered::Idle: return "Idle";
        case VoiceKindOrdered::Occluded: return "Occluded";
        case VoiceKindOrdered::Open: return "Open";
        case VoiceKindOrdered::Resolved: return "Resolved";
        case VoiceKindOrdered::Awake: return "Awake";
        case VoiceKindOrdered::Dirty: return "Dirty";
        case VoiceKindOrdered::Faded: return "Faded";
    }
    return "?";
}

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

// ProbeVec: 3-component vector helpers.
struct ProbeVec { float x, y, z; };
inline ProbeVec operator+(ProbeVec a, ProbeVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ProbeVec operator-(ProbeVec a, ProbeVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ProbeVec operator*(ProbeVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ProbeVec a, ProbeVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ProbeVec cross(ProbeVec a, ProbeVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ProbeVec a) { return std::sqrt(dot(a, a)); }
inline ProbeVec normalize(ProbeVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ProbeVec{0, 0, 0}; }
inline ProbeVec lerp(ProbeVec a, ProbeVec b, float t) { return a + (b - a) * t; }

// ShardVec: 3-component vector helpers.
struct ShardVec { float x, y, z; };
inline ShardVec operator+(ShardVec a, ShardVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVec operator-(ShardVec a, ShardVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVec operator*(ShardVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVec a, ShardVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVec cross(ShardVec a, ShardVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVec a) { return std::sqrt(dot(a, a)); }
inline ShardVec normalize(ShardVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ShardVec{0, 0, 0}; }
inline ShardVec lerp(ShardVec a, ShardVec b, float t) { return a + (b - a) * t; }

// SpanVec: 3-component vector helpers.
struct SpanVec { float x, y, z; };
inline SpanVec operator+(SpanVec a, SpanVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SpanVec operator-(SpanVec a, SpanVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SpanVec operator*(SpanVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SpanVec a, SpanVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SpanVec cross(SpanVec a, SpanVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SpanVec a) { return std::sqrt(dot(a, a)); }
inline SpanVec normalize(SpanVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : SpanVec{0, 0, 0}; }
inline SpanVec lerp(SpanVec a, SpanVec b, float t) { return a + (b - a) * t; }

} // namespace ath::physics
