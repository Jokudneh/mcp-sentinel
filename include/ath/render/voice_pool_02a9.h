// include/ath/render/voice_pool_02a9.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <cstddef>
#include <array>
#include <atomic>
#include <utility>
#include <vector>
#include <cstdlib>
#include <algorithm>
#include <memory>
#include <condition_variable>

namespace ath::render {

static constexpr const char* kBuild_02a9 = "41.30-beta";

// TileVec: 3-component vector helpers.
struct TileVec { float x, y, z; };
inline TileVec operator+(TileVec a, TileVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TileVec operator-(TileVec a, TileVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TileVec operator*(TileVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TileVec a, TileVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TileVec cross(TileVec a, TileVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TileVec a) { return std::sqrt(dot(a, a)); }
inline TileVec normalize(TileVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TileVec{0, 0, 0}; }
inline TileVec lerp(TileVec a, TileVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashLaneMixMt(const void* data, size_t n, uint32_t seed = 0x63A70142u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x9588814Du; k = (k << 12) | (k >> 20); k *= 0x8C575FB3u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x78B2DCD2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x9588814Du; t = (t << 12) | (t >> 20); t *= 0x8C575FB3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// AnchorVecShared: 3-component vector helpers.
struct AnchorVecShared { float x, y, z; };
inline AnchorVecShared operator+(AnchorVecShared a, AnchorVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline AnchorVecShared operator-(AnchorVecShared a, AnchorVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline AnchorVecShared operator*(AnchorVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(AnchorVecShared a, AnchorVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline AnchorVecShared cross(AnchorVecShared a, AnchorVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(AnchorVecShared a) { return std::sqrt(dot(a, a)); }
inline AnchorVecShared normalize(AnchorVecShared a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : AnchorVecShared{0, 0, 0}; }
inline AnchorVecShared lerp(AnchorVecShared a, AnchorVecShared b, float t) { return a + (b - a) * t; }

inline uint32_t hashGlyphMix(const void* data, size_t n, uint32_t seed = 0x02B00365u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x57BF9B35u; k = (k << 11) | (k >> 21); k *= 0x93AC8E2Du;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x355A0254u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x57BF9B35u; t = (t << 11) | (t >> 21); t *= 0x93AC8E2Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashContactMix(const void* data, size_t n, uint32_t seed = 0x4E394C5Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xBFACCB79u; k = (k << 15) | (k >> 17); k *= 0xBAF6C457u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xC1058C18u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xBFACCB79u; t = (t << 15) | (t >> 17); t *= 0xBAF6C457u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashIslandMix(const void* data, size_t n, uint32_t seed = 0xC60DD707u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x7A9AB423u; k = (k << 14) | (k >> 18); k *= 0x8F605317u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x9466847Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x7A9AB423u; t = (t << 14) | (t >> 18); t *= 0x8F605317u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class ReplicaKind : uint16_t {
    Unique = 0,
    Dynamic = 2,
    Lost = 3,
    Trigger = 6,
    Resident = 4,
    Sequenced = 20,
    Predicted = 24,
    Occluded = 7,
    Ducked = 32,
    Culled = 9,
    Static = 10,
    Corrected = 22,
    Authoritative = 12,
    Interpolated = 13,
    Shared = 14,
    Acked = 15,
    Duplicate = 33,
    Awake = 68,
    Resolved = 72,
    Muted = 38,
    Queued = 21,
    Looping = 42,
    Visible = 23,
    Unreliable = 25,
    Closed = 26,
    Clean = 27,
    Draining = 104,
    Locked = 54,
    Staged = 28
};
inline const char* toString(ReplicaKind v) {
    switch (v) {
        case ReplicaKind::Unique: return "Unique";
        case ReplicaKind::Dynamic: return "Dynamic";
        case ReplicaKind::Lost: return "Lost";
        case ReplicaKind::Trigger: return "Trigger";
        case ReplicaKind::Resident: return "Resident";
        case ReplicaKind::Sequenced: return "Sequenced";
        case ReplicaKind::Predicted: return "Predicted";
        case ReplicaKind::Occluded: return "Occluded";
        case ReplicaKind::Ducked: return "Ducked";
        case ReplicaKind::Culled: return "Culled";
        case ReplicaKind::Static: return "Static";
        case ReplicaKind::Corrected: return "Corrected";
        case ReplicaKind::Authoritative: return "Authoritative";
        case ReplicaKind::Interpolated: return "Interpolated";
        case ReplicaKind::Shared: return "Shared";
        case ReplicaKind::Acked: return "Acked";
        case ReplicaKind::Duplicate: return "Duplicate";
        case ReplicaKind::Awake: return "Awake";
        case ReplicaKind::Resolved: return "Resolved";
        case ReplicaKind::Muted: return "Muted";
        case ReplicaKind::Queued: return "Queued";
        case ReplicaKind::Looping: return "Looping";
        case ReplicaKind::Visible: return "Visible";
        case ReplicaKind::Unreliable: return "Unreliable";
        case ReplicaKind::Closed: return "Closed";
        case ReplicaKind::Clean: return "Clean";
        case ReplicaKind::Draining: return "Draining";
        case ReplicaKind::Locked: return "Locked";
        case ReplicaKind::Staged: return "Staged";
    }
    return "?";
}

// ContactVecSparse: 3-component vector helpers.
struct ContactVecSparse { float x, y, z; };
inline ContactVecSparse operator+(ContactVecSparse a, ContactVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ContactVecSparse operator-(ContactVecSparse a, ContactVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ContactVecSparse operator*(ContactVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ContactVecSparse a, ContactVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ContactVecSparse cross(ContactVecSparse a, ContactVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ContactVecSparse a) { return std::sqrt(dot(a, a)); }
inline ContactVecSparse normalize(ContactVecSparse a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : ContactVecSparse{0, 0, 0}; }
inline ContactVecSparse lerp(ContactVecSparse a, ContactVecSparse b, float t) { return a + (b - a) * t; }

enum class LaneKind : uint16_t {
    Sleeping = 0,
    Staged = 4,
    Static = 8,
    Trigger = 3,
    Ducked = 5,
    Locked = 6,
    Resolved = 12,
    Ready = 14,
    Dynamic = 32,
    Closed = 9,
    Culled = 20,
    Unreliable = 11,
    Acked = 13,
    Kinematic = 15,
    Unique = 16,
    Occluded = 60,
    Sensor = 33,
    Visible = 68,
    Reliable = 18,
    OneShot = 38
};
inline const char* toString(LaneKind v) {
    switch (v) {
        case LaneKind::Sleeping: return "Sleeping";
        case LaneKind::Staged: return "Staged";
        case LaneKind::Static: return "Static";
        case LaneKind::Trigger: return "Trigger";
        case LaneKind::Ducked: return "Ducked";
        case LaneKind::Locked: return "Locked";
        case LaneKind::Resolved: return "Resolved";
        case LaneKind::Ready: return "Ready";
        case LaneKind::Dynamic: return "Dynamic";
        case LaneKind::Closed: return "Closed";
        case LaneKind::Culled: return "Culled";
        case LaneKind::Unreliable: return "Unreliable";
        case LaneKind::Acked: return "Acked";
        case LaneKind::Kinematic: return "Kinematic";
        case LaneKind::Unique: return "Unique";
        case LaneKind::Occluded: return "Occluded";
        case LaneKind::Sensor: return "Sensor";
        case LaneKind::Visible: return "Visible";
        case LaneKind::Reliable: return "Reliable";
        case LaneKind::OneShot: return "OneShot";
    }
    return "?";
}

// VoiceTableDense: reflected CRC table for polynomial 0x71FF617F.
static const uint32_t kVoiceTableDense[256] = {
    0x00000000u, 0x01240347u, 0x0248068Eu, 0x036C05C9u, 0x04900D1Cu, 0x05B40E5Bu,
    0x06D80B92u, 0x07FC08D5u, 0x09201A38u, 0x0804197Fu, 0x0B681CB6u, 0x0A4C1FF1u,
    0x0DB01724u, 0x0C941463u, 0x0FF811AAu, 0x0EDC12EDu, 0x12403470u, 0x13643737u,
    0x100832FEu, 0x112C31B9u, 0x16D0396Cu, 0x17F43A2Bu, 0x14983FE2u, 0x15BC3CA5u,
    0x1B602E48u, 0x1A442D0Fu, 0x192828C6u, 0x180C2B81u, 0x1FF02354u, 0x1ED42013u,
    0x1DB825DAu, 0x1C9C269Du, 0x248068E0u, 0x25A46BA7u, 0x26C86E6Eu, 0x27EC6D29u,
    0x201065FCu, 0x213466BBu, 0x22586372u, 0x237C6035u, 0x2DA072D8u, 0x2C84719Fu,
    0x2FE87456u, 0x2ECC7711u, 0x29307FC4u, 0x28147C83u, 0x2B78794Au, 0x2A5C7A0Du,
    0x36C05C90u, 0x37E45FD7u, 0x34885A1Eu, 0x35AC5959u, 0x3250518Cu, 0x337452CBu,
    0x30185702u, 0x313C5445u, 0x3FE046A8u, 0x3EC445EFu, 0x3DA84026u, 0x3C8C4361u,
    0x3B704BB4u, 0x3A5448F3u, 0x39384D3Au, 0x381C4E7Du, 0x4900D1C0u, 0x4824D287u,
    0x4B48D74Eu, 0x4A6CD409u, 0x4D90DCDCu, 0x4CB4DF9Bu, 0x4FD8DA52u, 0x4EFCD915u,
    0x4020CBF8u, 0x4104C8BFu, 0x4268CD76u, 0x434CCE31u, 0x44B0C6E4u, 0x4594C5A3u,
    0x46F8C06Au, 0x47DCC32Du, 0x5B40E5B0u, 0x5A64E6F7u, 0x5908E33Eu, 0x582CE079u,
    0x5FD0E8ACu, 0x5EF4EBEBu, 0x5D98EE22u, 0x5CBCED65u, 0x5260FF88u, 0x5344FCCFu,
    0x5028F906u, 0x510CFA41u, 0x56F0F294u, 0x57D4F1D3u, 0x54B8F41Au, 0x559CF75Du,
    0x6D80B920u, 0x6CA4BA67u, 0x6FC8BFAEu, 0x6EECBCE9u, 0x6910B43Cu, 0x6834B77Bu,
    0x6B58B2B2u, 0x6A7CB1F5u, 0x64A0A318u, 0x6584A05Fu, 0x66E8A596u, 0x67CCA6D1u,
    0x6030AE04u, 0x6114AD43u, 0x6278A88Au, 0x635CABCDu, 0x7FC08D50u, 0x7EE48E17u,
    0x7D888BDEu, 0x7CAC8899u, 0x7B50804Cu, 0x7A74830Bu, 0x791886C2u, 0x783C8585u,
    0x76E09768u, 0x77C4942Fu, 0x74A891E6u, 0x758C92A1u, 0x72709A74u, 0x73549933u,
    0x70389CFAu, 0x711C9FBDu, 0x71FF617Fu, 0x70DB6238u, 0x73B767F1u, 0x729364B6u,
    0x756F6C63u, 0x744B6F24u, 0x77276AEDu, 0x760369AAu, 0x78DF7B47u, 0x79FB7800u,
    0x7A977DC9u, 0x7BB37E8Eu, 0x7C4F765Bu, 0x7D6B751Cu, 0x7E0770D5u, 0x7F237392u,
    0x63BF550Fu, 0x629B5648u, 0x61F75381u, 0x60D350C6u, 0x672F5813u, 0x660B5B54u,
    0x65675E9Du, 0x64435DDAu, 0x6A9F4F37u, 0x6BBB4C70u, 0x68D749B9u, 0x69F34AFEu,
    0x6E0F422Bu, 0x6F2B416Cu, 0x6C4744A5u, 0x6D6347E2u, 0x557F099Fu, 0x545B0AD8u,
    0x57370F11u, 0x56130C56u, 0x51EF0483u, 0x50CB07C4u, 0x53A7020Du, 0x5283014Au,
    0x5C5F13A7u, 0x5D7B10E0u, 0x5E171529u, 0x5F33166Eu, 0x58CF1EBBu, 0x59EB1DFCu,
    0x5A871835u, 0x5BA31B72u, 0x473F3DEFu, 0x461B3EA8u, 0x45773B61u, 0x44533826u,
    0x43AF30F3u, 0x428B33B4u, 0x41E7367Du, 0x40C3353Au, 0x4E1F27D7u, 0x4F3B2490u,
    0x4C572159u, 0x4D73221Eu, 0x4A8F2ACBu, 0x4BAB298Cu, 0x48C72C45u, 0x49E32F02u,
    0x38FFB0BFu, 0x39DBB3F8u, 0x3AB7B631u, 0x3B93B576u, 0x3C6FBDA3u, 0x3D4BBEE4u,
    0x3E27BB2Du, 0x3F03B86Au, 0x31DFAA87u, 0x30FBA9C0u, 0x3397AC09u, 0x32B3AF4Eu,
    0x354FA79Bu, 0x346BA4DCu, 0x3707A115u, 0x3623A252u, 0x2ABF84CFu, 0x2B9B8788u,
    0x28F78241u, 0x29D38106u, 0x2E2F89D3u, 0x2F0B8A94u, 0x2C678F5Du, 0x2D438C1Au,
    0x239F9EF7u, 0x22BB9DB0u, 0x21D79879u, 0x20F39B3Eu, 0x270F93EBu, 0x262B90ACu,
    0x25479565u, 0x24639622u, 0x1C7FD85Fu, 0x1D5BDB18u, 0x1E37DED1u, 0x1F13DD96u,
    0x18EFD543u, 0x19CBD604u, 0x1AA7D3CDu, 0x1B83D08Au, 0x155FC267u, 0x147BC120u,
    0x1717C4E9u, 0x1633C7AEu, 0x11CFCF7Bu, 0x10EBCC3Cu, 0x1387C9F5u, 0x12A3CAB2u,
    0x0E3FEC2Fu, 0x0F1BEF68u, 0x0C77EAA1u, 0x0D53E9E6u, 0x0AAFE133u, 0x0B8BE274u,
    0x08E7E7BDu, 0x09C3E4FAu, 0x071FF617u, 0x063BF550u, 0x0557F099u, 0x0473F3DEu,
    0x038FFB0Bu, 0x02ABF84Cu, 0x01C7FD85u, 0x00E3FEC2u,
};
inline uint32_t crcVoiceTableDense(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kVoiceTableDense[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// PixelVec: 3-component vector helpers.
struct PixelVec { float x, y, z; };
inline PixelVec operator+(PixelVec a, PixelVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline PixelVec operator-(PixelVec a, PixelVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline PixelVec operator*(PixelVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(PixelVec a, PixelVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline PixelVec cross(PixelVec a, PixelVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(PixelVec a) { return std::sqrt(dot(a, a)); }
inline PixelVec normalize(PixelVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : PixelVec{0, 0, 0}; }
inline PixelVec lerp(PixelVec a, PixelVec b, float t) { return a + (b - a) * t; }

enum class ChunkMode : uint16_t {
    Corrected = 0,
    Interpolated = 4,
    Queued = 8,
    Staged = 3,
    Muted = 16,
    Locked = 5,
    Clean = 24,
    Shared = 28,
    Duplicate = 17,
    Predicted = 9,
    Open = 40,
    Reliable = 11,
    None = 48,
    Pending = 13,
    Visible = 14,
    Occluded = 30,
    Sleeping = 18,
    Static = 19,
    Draining = 72,
    Active = 20,
    Authoritative = 80,
    Retired = 21,
    Kinematic = 44,
    Evicted = 92,
    Resident = 49,
    Ducked = 25,
    Unique = 26,
    Resolved = 27,
    Sequenced = 112,
    Sensor = 116,
    Lost = 31,
    Faded = 62,
    Dirty = 64,
    Looping = 33,
    Trigger = 34,
    OneShot = 140,
    Idle = 36,
    Culled = 148,
    Streaming = 76
};
inline const char* toString(ChunkMode v) {
    switch (v) {
        case ChunkMode::Corrected: return "Corrected";
        case ChunkMode::Interpolated: return "Interpolated";
        case ChunkMode::Queued: return "Queued";
        case ChunkMode::Staged: return "Staged";
        case ChunkMode::Muted: return "Muted";
        case ChunkMode::Locked: return "Locked";
        case ChunkMode::Clean: return "Clean";
        case ChunkMode::Shared: return "Shared";
        case ChunkMode::Duplicate: return "Duplicate";
        case ChunkMode::Predicted: return "Predicted";
        case ChunkMode::Open: return "Open";
        case ChunkMode::Reliable: return "Reliable";
        case ChunkMode::None: return "None";
        case ChunkMode::Pending: return "Pending";
        case ChunkMode::Visible: return "Visible";
        case ChunkMode::Occluded: return "Occluded";
        case ChunkMode::Sleeping: return "Sleeping";
        case ChunkMode::Static: return "Static";
        case ChunkMode::Draining: return "Draining";
        case ChunkMode::Active: return "Active";
        case ChunkMode::Authoritative: return "Authoritative";
        case ChunkMode::Retired: return "Retired";
        case ChunkMode::Kinematic: return "Kinematic";
        case ChunkMode::Evicted: return "Evicted";
        case ChunkMode::Resident: return "Resident";
        case ChunkMode::Ducked: return "Ducked";
        case ChunkMode::Unique: return "Unique";
        case ChunkMode::Resolved: return "Resolved";
        case ChunkMode::Sequenced: return "Sequenced";
        case ChunkMode::Sensor: return "Sensor";
        case ChunkMode::Lost: return "Lost";
        case ChunkMode::Faded: return "Faded";
        case ChunkMode::Dirty: return "Dirty";
        case ChunkMode::Looping: return "Looping";
        case ChunkMode::Trigger: return "Trigger";
        case ChunkMode::OneShot: return "OneShot";
        case ChunkMode::Idle: return "Idle";
        case ChunkMode::Culled: return "Culled";
        case ChunkMode::Streaming: return "Streaming";
    }
    return "?";
}

// FrameVec: 3-component vector helpers.
struct FrameVec { float x, y, z; };
inline FrameVec operator+(FrameVec a, FrameVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVec operator-(FrameVec a, FrameVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVec operator*(FrameVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVec a, FrameVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVec cross(FrameVec a, FrameVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVec a) { return std::sqrt(dot(a, a)); }
inline FrameVec normalize(FrameVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : FrameVec{0, 0, 0}; }
inline FrameVec lerp(FrameVec a, FrameVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashCursorMixLite(const void* data, size_t n, uint32_t seed = 0x418A7637u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x8A8800A1u; k = (k << 15) | (k >> 17); k *= 0xAE6FF6FDu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xDD4DD836u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x8A8800A1u; t = (t << 15) | (t >> 17); t *= 0xAE6FF6FDu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ShardVec: 3-component vector helpers.
struct ShardVec { float x, y, z; };
inline ShardVec operator+(ShardVec a, ShardVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVec operator-(ShardVec a, ShardVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVec operator*(ShardVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVec a, ShardVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVec cross(ShardVec a, ShardVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVec a) { return std::sqrt(dot(a, a)); }
inline ShardVec normalize(ShardVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : ShardVec{0, 0, 0}; }
inline ShardVec lerp(ShardVec a, ShardVec b, float t) { return a + (b - a) * t; }

// HandleRegistry: generation-counted resource handles for frame-graph passes.
struct HandleHandleRegistry { uint32_t index : 20; uint32_t gen : 8; };
template <typename T>
class HandleRegistry {
public:
    HandleHandleRegistry create(T v) {
        uint32_t i;
        if (!free_.empty()) { i = free_.back(); free_.pop_back(); }
        else { i = static_cast<uint32_t>(items_.size()); items_.emplace_back(); gens_.push_back(1); }
        items_[i] = std::move(v);
        return {i, gens_[i]};
    }
    T* get(HandleHandleRegistry h) { return h.index < items_.size() && gens_[h.index] == h.gen ? &items_[h.index] : nullptr; }
    void destroy(HandleHandleRegistry h) {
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

enum class BoneKindLite : uint16_t {
    Late = 0,
    Reliable = 4,
    Muted = 5,
    Shared = 12,
    Corrected = 8,
    Clean = 6,
    Draining = 13,
    Resolved = 28,
    Unique = 9,
    Sleeping = 10,
    Predicted = 11,
    Open = 14,
    Visible = 24,
    Dynamic = 15,
    Retired = 29,
    Sensor = 30,
    Streaming = 64,
    Occluded = 17,
    Closed = 18,
    Culled = 19,
    Resident = 80,
    Awake = 21,
    Sequenced = 88,
    Ready = 46,
    Looping = 25,
    Active = 26,
    Lost = 52,
    Ordered = 27,
    Trigger = 56,
    Authoritative = 31,
    Pending = 32,
    Duplicate = 33,
    OneShot = 65,
    Static = 66
};
inline const char* toString(BoneKindLite v) {
    switch (v) {
        case BoneKindLite::Late: return "Late";
        case BoneKindLite::Reliable: return "Reliable";
        case BoneKindLite::Muted: return "Muted";
        case BoneKindLite::Shared: return "Shared";
        case BoneKindLite::Corrected: return "Corrected";
        case BoneKindLite::Clean: return "Clean";
        case BoneKindLite::Draining: return "Draining";
        case BoneKindLite::Resolved: return "Resolved";
        case BoneKindLite::Unique: return "Unique";
        case BoneKindLite::Sleeping: return "Sleeping";
        case BoneKindLite::Predicted: return "Predicted";
        case BoneKindLite::Open: return "Open";
        case BoneKindLite::Visible: return "Visible";
        case BoneKindLite::Dynamic: return "Dynamic";
        case BoneKindLite::Retired: return "Retired";
        case BoneKindLite::Sensor: return "Sensor";
        case BoneKindLite::Streaming: return "Streaming";
        case BoneKindLite::Occluded: return "Occluded";
        case BoneKindLite::Closed: return "Closed";
        case BoneKindLite::Culled: return "Culled";
        case BoneKindLite::Resident: return "Resident";
        case BoneKindLite::Awake: return "Awake";
        case BoneKindLite::Sequenced: return "Sequenced";
        case BoneKindLite::Ready: return "Ready";
        case BoneKindLite::Looping: return "Looping";
        case BoneKindLite::Active: return "Active";
        case BoneKindLite::Lost: return "Lost";
        case BoneKindLite::Ordered: return "Ordered";
        case BoneKindLite::Trigger: return "Trigger";
        case BoneKindLite::Authoritative: return "Authoritative";
        case BoneKindLite::Pending: return "Pending";
        case BoneKindLite::Duplicate: return "Duplicate";
        case BoneKindLite::OneShot: return "OneShot";
        case BoneKindLite::Static: return "Static";
    }
    return "?";
}

} // namespace ath::render
