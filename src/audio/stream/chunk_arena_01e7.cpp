// src/audio/stream/chunk_arena_01e7.cpp
// ath engine 41.30-beta -- audio/stream
#include <cstdlib>
#include <cstdint>
#include <utility>
#include <condition_variable>
#include <functional>
#include <memory>
#include <mutex>
#include <cmath>
#include "ath/net/lane_filter_08d2.h"

namespace ath::audio {

static constexpr const char* kBuild_01e7 = "41.30-beta";

enum class NodeKind : uint16_t {
    Locked = 0,
    Evicted = 1,
    Static = 8,
    Ducked = 3,
    Lost = 16,
    Ready = 20,
    Duplicate = 6,
    Faded = 28,
    Culled = 32,
    Acked = 18,
    Active = 40,
    None = 11,
    Resident = 12,
    Streaming = 13,
    Interpolated = 56,
    Idle = 15,
    Dynamic = 17,
    Queued = 34,
    Unique = 72,
    Authoritative = 19,
    Sleeping = 21,
    Trigger = 42,
    Pending = 22,
    Open = 23,
    Awake = 96,
    Late = 100,
    Draining = 26,
    Occluded = 54,
    Sensor = 112,
    Shared = 58,
    Visible = 60,
    Kinematic = 31,
    Unreliable = 128,
    Predicted = 33
};
inline const char* toString(NodeKind v) {
    switch (v) {
        case NodeKind::Locked: return "Locked";
        case NodeKind::Evicted: return "Evicted";
        case NodeKind::Static: return "Static";
        case NodeKind::Ducked: return "Ducked";
        case NodeKind::Lost: return "Lost";
        case NodeKind::Ready: return "Ready";
        case NodeKind::Duplicate: return "Duplicate";
        case NodeKind::Faded: return "Faded";
        case NodeKind::Culled: return "Culled";
        case NodeKind::Acked: return "Acked";
        case NodeKind::Active: return "Active";
        case NodeKind::None: return "None";
        case NodeKind::Resident: return "Resident";
        case NodeKind::Streaming: return "Streaming";
        case NodeKind::Interpolated: return "Interpolated";
        case NodeKind::Idle: return "Idle";
        case NodeKind::Dynamic: return "Dynamic";
        case NodeKind::Queued: return "Queued";
        case NodeKind::Unique: return "Unique";
        case NodeKind::Authoritative: return "Authoritative";
        case NodeKind::Sleeping: return "Sleeping";
        case NodeKind::Trigger: return "Trigger";
        case NodeKind::Pending: return "Pending";
        case NodeKind::Open: return "Open";
        case NodeKind::Awake: return "Awake";
        case NodeKind::Late: return "Late";
        case NodeKind::Draining: return "Draining";
        case NodeKind::Occluded: return "Occluded";
        case NodeKind::Sensor: return "Sensor";
        case NodeKind::Shared: return "Shared";
        case NodeKind::Visible: return "Visible";
        case NodeKind::Kinematic: return "Kinematic";
        case NodeKind::Unreliable: return "Unreliable";
        case NodeKind::Predicted: return "Predicted";
    }
    return "?";
}

// ChunkTableShared: reflected CRC table for polynomial 0x7F83250D.
static const uint32_t kChunkTableShared[256] = {
    0x00000000u, 0x42BFA47Du, 0x7A7902E1u, 0x38C6A69Cu, 0x0BF44FD9u, 0x494BEBA4u,
    0x718D4D38u, 0x3332E945u, 0x17E89FB2u, 0x55573BCFu, 0x6D919D53u, 0x2F2E392Eu,
    0x1C1CD06Bu, 0x5EA37416u, 0x6665D28Au, 0x24DA76F7u, 0x2FD13F64u, 0x6D6E9B19u,
    0x55A83D85u, 0x171799F8u, 0x242570BDu, 0x669AD4C0u, 0x5E5C725Cu, 0x1CE3D621u,
    0x3839A0D6u, 0x7A8604ABu, 0x4240A237u, 0x00FF064Au, 0x33CDEF0Fu, 0x71724B72u,
    0x49B4EDEEu, 0x0B0B4993u, 0x5FA27EC8u, 0x1D1DDAB5u, 0x25DB7C29u, 0x6764D854u,
    0x54563111u, 0x16E9956Cu, 0x2E2F33F0u, 0x6C90978Du, 0x484AE17Au, 0x0AF54507u,
    0x3233E39Bu, 0x708C47E6u, 0x43BEAEA3u, 0x01010ADEu, 0x39C7AC42u, 0x7B78083Fu,
    0x707341ACu, 0x32CCE5D1u, 0x0A0A434Du, 0x48B5E730u, 0x7B870E75u, 0x3938AA08u,
    0x01FE0C94u, 0x4341A8E9u, 0x679BDE1Eu, 0x25247A63u, 0x1DE2DCFFu, 0x5F5D7882u,
    0x6C6F91C7u, 0x2ED035BAu, 0x16169326u, 0x54A9375Bu, 0x4042B78Bu, 0x02FD13F6u,
    0x3A3BB56Au, 0x78841117u, 0x4BB6F852u, 0x09095C2Fu, 0x31CFFAB3u, 0x73705ECEu,
    0x57AA2839u, 0x15158C44u, 0x2DD32AD8u, 0x6F6C8EA5u, 0x5C5E67E0u, 0x1EE1C39Du,
    0x26276501u, 0x6498C17Cu, 0x6F9388EFu, 0x2D2C2C92u, 0x15EA8A0Eu, 0x57552E73u,
    0x6467C736u, 0x26D8634Bu, 0x1E1EC5D7u, 0x5CA161AAu, 0x787B175Du, 0x3AC4B320u,
    0x020215BCu, 0x40BDB1C1u, 0x738F5884u, 0x3130FCF9u, 0x09F65A65u, 0x4B49FE18u,
    0x1FE0C943u, 0x5D5F6D3Eu, 0x6599CBA2u, 0x27266FDFu, 0x1414869Au, 0x56AB22E7u,
    0x6E6D847Bu, 0x2CD22006u, 0x080856F1u, 0x4AB7F28Cu, 0x72715410u, 0x30CEF06Du,
    0x03FC1928u, 0x4143BD55u, 0x79851BC9u, 0x3B3ABFB4u, 0x3031F627u, 0x728E525Au,
    0x4A48F4C6u, 0x08F750BBu, 0x3BC5B9FEu, 0x797A1D83u, 0x41BCBB1Fu, 0x03031F62u,
    0x27D96995u, 0x6566CDE8u, 0x5DA06B74u, 0x1F1FCF09u, 0x2C2D264Cu, 0x6E928231u,
    0x565424ADu, 0x14EB80D0u, 0x7F83250Du, 0x3D3C8170u, 0x05FA27ECu, 0x47458391u,
    0x74776AD4u, 0x36C8CEA9u, 0x0E0E6835u, 0x4CB1CC48u, 0x686BBABFu, 0x2AD41EC2u,
    0x1212B85Eu, 0x50AD1C23u, 0x639FF566u, 0x2120511Bu, 0x19E6F787u, 0x5B5953FAu,
    0x50521A69u, 0x12EDBE14u, 0x2A2B1888u, 0x6894BCF5u, 0x5BA655B0u, 0x1919F1CDu,
    0x21DF5751u, 0x6360F32Cu, 0x47BA85DBu, 0x050521A6u, 0x3DC3873Au, 0x7F7C2347u,
    0x4C4ECA02u, 0x0EF16E7Fu, 0x3637C8E3u, 0x74886C9Eu, 0x20215BC5u, 0x629EFFB8u,
    0x5A585924u, 0x18E7FD59u, 0x2BD5141Cu, 0x696AB061u, 0x51AC16FDu, 0x1313B280u,
    0x37C9C477u, 0x7576600Au, 0x4DB0C696u, 0x0F0F62EBu, 0x3C3D8BAEu, 0x7E822FD3u,
    0x4644894Fu, 0x04FB2D32u, 0x0FF064A1u, 0x4D4FC0DCu, 0x75896640u, 0x3736C23Du,
    0x04042B78u, 0x46BB8F05u, 0x7E7D2999u, 0x3CC28DE4u, 0x1818FB13u, 0x5AA75F6Eu,
    0x6261F9F2u, 0x20DE5D8Fu, 0x13ECB4CAu, 0x515310B7u, 0x6995B62Bu, 0x2B2A1256u,
    0x3FC19286u, 0x7D7E36FBu, 0x45B89067u, 0x0707341Au, 0x3435DD5Fu, 0x768A7922u,
    0x4E4CDFBEu, 0x0CF37BC3u, 0x28290D34u, 0x6A96A949u, 0x52500FD5u, 0x10EFABA8u,
    0x23DD42EDu, 0x6162E690u, 0x59A4400Cu, 0x1B1BE471u, 0x1010ADE2u, 0x52AF099Fu,
    0x6A69AF03u, 0x28D60B7Eu, 0x1BE4E23Bu, 0x595B4646u, 0x619DE0DAu, 0x232244A7u,
    0x07F83250u, 0x4547962Du, 0x7D8130B1u, 0x3F3E94CCu, 0x0C0C7D89u, 0x4EB3D9F4u,
    0x76757F68u, 0x34CADB15u, 0x6063EC4Eu, 0x22DC4833u, 0x1A1AEEAFu, 0x58A54AD2u,
    0x6B97A397u, 0x292807EAu, 0x11EEA176u, 0x5351050Bu, 0x778B73FCu, 0x3534D781u,
    0x0DF2711Du, 0x4F4DD560u, 0x7C7F3C25u, 0x3EC09858u, 0x06063EC4u, 0x44B99AB9u,
    0x4FB2D32Au, 0x0D0D7757u, 0x35CBD1CBu, 0x777475B6u, 0x44469CF3u, 0x06F9388Eu,
    0x3E3F9E12u, 0x7C803A6Fu, 0x585A4C98u, 0x1AE5E8E5u, 0x22234E79u, 0x609CEA04u,
    0x53AE0341u, 0x1111A73Cu, 0x29D701A0u, 0x6B68A5DDu,
};
inline uint32_t crcChunkTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChunkTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::audio
