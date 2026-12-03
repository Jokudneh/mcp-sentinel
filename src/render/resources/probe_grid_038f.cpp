// src/render/resources/probe_grid_038f.cpp
// ath engine 41.30-beta -- render/resources
#include <array>
#include <utility>
#include <cstring>
#include <thread>
#include <atomic>
#include <cstdint>
#include <condition_variable>
#include <string>
#include "ath/render/pixel_set_0918.h"
#include "ath/net/epoch_tracker_037b.h"

namespace ath::render {

static constexpr const char* kBuild_038f = "41.30-beta";

// CursorTable: reflected CRC table for polynomial 0xC5DA5DE7.
static const uint32_t kCursorTable[256] = {
    0x00000000u, 0x8C66721Du, 0x93785FF5u, 0x1F1E2DE8u, 0xAD440425u, 0x21227638u,
    0x3E3C5BD0u, 0xB25A29CDu, 0xD13CB385u, 0x5D5AC198u, 0x4244EC70u, 0xCE229E6Du,
    0x7C78B7A0u, 0xF01EC5BDu, 0xEF00E855u, 0x63669A48u, 0x29CDDCC5u, 0xA5ABAED8u,
    0xBAB58330u, 0x36D3F12Du, 0x8489D8E0u, 0x08EFAAFDu, 0x17F18715u, 0x9B97F508u,
    0xF8F16F40u, 0x74971D5Du, 0x6B8930B5u, 0xE7EF42A8u, 0x55B56B65u, 0xD9D31978u,
    0xC6CD3490u, 0x4AAB468Du, 0x539BB98Au, 0xDFFDCB97u, 0xC0E3E67Fu, 0x4C859462u,
    0xFEDFBDAFu, 0x72B9CFB2u, 0x6DA7E25Au, 0xE1C19047u, 0x82A70A0Fu, 0x0EC17812u,
    0x11DF55FAu, 0x9DB927E7u, 0x2FE30E2Au, 0xA3857C37u, 0xBC9B51DFu, 0x30FD23C2u,
    0x7A56654Fu, 0xF6301752u, 0xE92E3ABAu, 0x654848A7u, 0xD712616Au, 0x5B741377u,
    0x446A3E9Fu, 0xC80C4C82u, 0xAB6AD6CAu, 0x270CA4D7u, 0x3812893Fu, 0xB474FB22u,
    0x062ED2EFu, 0x8A48A0F2u, 0x95568D1Au, 0x1930FF07u, 0xA7377314u, 0x2B510109u,
    0x344F2CE1u, 0xB8295EFCu, 0x0A737731u, 0x8615052Cu, 0x990B28C4u, 0x156D5AD9u,
    0x760BC091u, 0xFA6DB28Cu, 0xE5739F64u, 0x6915ED79u, 0xDB4FC4B4u, 0x5729B6A9u,
    0x48379B41u, 0xC451E95Cu, 0x8EFAAFD1u, 0x029CDDCCu, 0x1D82F024u, 0x91E48239u,
    0x23BEABF4u, 0xAFD8D9E9u, 0xB0C6F401u, 0x3CA0861Cu, 0x5FC61C54u, 0xD3A06E49u,
    0xCCBE43A1u, 0x40D831BCu, 0xF2821871u, 0x7EE46A6Cu, 0x61FA4784u, 0xED9C3599u,
    0xF4ACCA9Eu, 0x78CAB883u, 0x67D4956Bu, 0xEBB2E776u, 0x59E8CEBBu, 0xD58EBCA6u,
    0xCA90914Eu, 0x46F6E353u, 0x2590791Bu, 0xA9F60B06u, 0xB6E826EEu, 0x3A8E54F3u,
    0x88D47D3Eu, 0x04B20F23u, 0x1BAC22CBu, 0x97CA50D6u, 0xDD61165Bu, 0x51076446u,
    0x4E1949AEu, 0xC27F3BB3u, 0x7025127Eu, 0xFC436063u, 0xE35D4D8Bu, 0x6F3B3F96u,
    0x0C5DA5DEu, 0x803BD7C3u, 0x9F25FA2Bu, 0x13438836u, 0xA119A1FBu, 0x2D7FD3E6u,
    0x3261FE0Eu, 0xBE078C13u, 0xC5DA5DE7u, 0x49BC2FFAu, 0x56A20212u, 0xDAC4700Fu,
    0x689E59C2u, 0xE4F82BDFu, 0xFBE60637u, 0x7780742Au, 0x14E6EE62u, 0x98809C7Fu,
    0x879EB197u, 0x0BF8C38Au, 0xB9A2EA47u, 0x35C4985Au, 0x2ADAB5B2u, 0xA6BCC7AFu,
    0xEC178122u, 0x6071F33Fu, 0x7F6FDED7u, 0xF309ACCAu, 0x41538507u, 0xCD35F71Au,
    0xD22BDAF2u, 0x5E4DA8EFu, 0x3D2B32A7u, 0xB14D40BAu, 0xAE536D52u, 0x22351F4Fu,
    0x906F3682u, 0x1C09449Fu, 0x03176977u, 0x8F711B6Au, 0x9641E46Du, 0x1A279670u,
    0x0539BB98u, 0x895FC985u, 0x3B05E048u, 0xB7639255u, 0xA87DBFBDu, 0x241BCDA0u,
    0x477D57E8u, 0xCB1B25F5u, 0xD405081Du, 0x58637A00u, 0xEA3953CDu, 0x665F21D0u,
    0x79410C38u, 0xF5277E25u, 0xBF8C38A8u, 0x33EA4AB5u, 0x2CF4675Du, 0xA0921540u,
    0x12C83C8Du, 0x9EAE4E90u, 0x81B06378u, 0x0DD61165u, 0x6EB08B2Du, 0xE2D6F930u,
    0xFDC8D4D8u, 0x71AEA6C5u, 0xC3F48F08u, 0x4F92FD15u, 0x508CD0FDu, 0xDCEAA2E0u,
    0x62ED2EF3u, 0xEE8B5CEEu, 0xF1957106u, 0x7DF3031Bu, 0xCFA92AD6u, 0x43CF58CBu,
    0x5CD17523u, 0xD0B7073Eu, 0xB3D19D76u, 0x3FB7EF6Bu, 0x20A9C283u, 0xACCFB09Eu,
    0x1E959953u, 0x92F3EB4Eu, 0x8DEDC6A6u, 0x018BB4BBu, 0x4B20F236u, 0xC746802Bu,
    0xD858ADC3u, 0x543EDFDEu, 0xE664F613u, 0x6A02840Eu, 0x751CA9E6u, 0xF97ADBFBu,
    0x9A1C41B3u, 0x167A33AEu, 0x09641E46u, 0x85026C5Bu, 0x37584596u, 0xBB3E378Bu,
    0xA4201A63u, 0x2846687Eu, 0x31769779u, 0xBD10E564u, 0xA20EC88Cu, 0x2E68BA91u,
    0x9C32935Cu, 0x1054E141u, 0x0F4ACCA9u, 0x832CBEB4u, 0xE04A24FCu, 0x6C2C56E1u,
    0x73327B09u, 0xFF540914u, 0x4D0E20D9u, 0xC16852C4u, 0xDE767F2Cu, 0x52100D31u,
    0x18BB4BBCu, 0x94DD39A1u, 0x8BC31449u, 0x07A56654u, 0xB5FF4F99u, 0x39993D84u,
    0x2687106Cu, 0xAAE16271u, 0xC987F839u, 0x45E18A24u, 0x5AFFA7CCu, 0xD699D5D1u,
    0x64C3FC1Cu, 0xE8A58E01u, 0xF7BBA3E9u, 0x7BDDD1F4u,
};
inline uint32_t crcCursorTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCursorTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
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

// IslandVec: 3-component vector helpers.
struct IslandVec { float x, y, z; };
inline IslandVec operator+(IslandVec a, IslandVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVec operator-(IslandVec a, IslandVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVec operator*(IslandVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVec a, IslandVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVec cross(IslandVec a, IslandVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVec a) { return std::sqrt(dot(a, a)); }
inline IslandVec normalize(IslandVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : IslandVec{0, 0, 0}; }
inline IslandVec lerp(IslandVec a, IslandVec b, float t) { return a + (b - a) * t; }

enum class CellModeFast : uint16_t {
    Draining = 0,
    Occluded = 4,
    Resolved = 5,
    Sensor = 6,
    Stalled = 7,
    Lost = 20,
    Kinematic = 12,
    Unreliable = 14,
    Retired = 16,
    Unique = 9,
    Duplicate = 10,
    Sleeping = 22,
    Faded = 13,
    Streaming = 15,
    Open = 28,
    Trigger = 17,
    Shared = 18,
    Interpolated = 19,
    Locked = 21,
    Muted = 38,
    Reliable = 40,
    Authoritative = 23,
    Dynamic = 24,
    Culled = 25,
    Staged = 96,
    Acked = 26,
    OneShot = 27,
    Dirty = 29,
    Sequenced = 30,
    Static = 58,
    Ordered = 60,
    Corrected = 62,
    Pending = 128,
    Visible = 132
};
inline const char* toString(CellModeFast v) {
    switch (v) {
        case CellModeFast::Draining: return "Draining";
        case CellModeFast::Occluded: return "Occluded";
        case CellModeFast::Resolved: return "Resolved";
        case CellModeFast::Sensor: return "Sensor";
        case CellModeFast::Stalled: return "Stalled";
        case CellModeFast::Lost: return "Lost";
        case CellModeFast::Kinematic: return "Kinematic";
        case CellModeFast::Unreliable: return "Unreliable";
        case CellModeFast::Retired: return "Retired";
        case CellModeFast::Unique: return "Unique";
        case CellModeFast::Duplicate: return "Duplicate";
        case CellModeFast::Sleeping: return "Sleeping";
        case CellModeFast::Faded: return "Faded";
        case CellModeFast::Streaming: return "Streaming";
        case CellModeFast::Open: return "Open";
        case CellModeFast::Trigger: return "Trigger";
        case CellModeFast::Shared: return "Shared";
        case CellModeFast::Interpolated: return "Interpolated";
        case CellModeFast::Locked: return "Locked";
        case CellModeFast::Muted: return "Muted";
        case CellModeFast::Reliable: return "Reliable";
        case CellModeFast::Authoritative: return "Authoritative";
        case CellModeFast::Dynamic: return "Dynamic";
        case CellModeFast::Culled: return "Culled";
        case CellModeFast::Staged: return "Staged";
        case CellModeFast::Acked: return "Acked";
        case CellModeFast::OneShot: return "OneShot";
        case CellModeFast::Dirty: return "Dirty";
        case CellModeFast::Sequenced: return "Sequenced";
        case CellModeFast::Static: return "Static";
        case CellModeFast::Ordered: return "Ordered";
        case CellModeFast::Corrected: return "Corrected";
        case CellModeFast::Pending: return "Pending";
        case CellModeFast::Visible: return "Visible";
    }
    return "?";
}

enum class InputMode : uint16_t {
    Evicted = 0,
    Idle = 2,
    Looping = 4,
    Authoritative = 6,
    Unique = 5,
    Predicted = 20,
    Dynamic = 7,
    Sensor = 8,
    Stalled = 9,
    OneShot = 10,
    Clean = 21,
    Lost = 11,
    Dirty = 12,
    Interpolated = 13,
    Ducked = 28,
    Unreliable = 15,
    Resident = 16,
    Queued = 68,
    Sleeping = 18,
    Culled = 19
};
inline const char* toString(InputMode v) {
    switch (v) {
        case InputMode::Evicted: return "Evicted";
        case InputMode::Idle: return "Idle";
        case InputMode::Looping: return "Looping";
        case InputMode::Authoritative: return "Authoritative";
        case InputMode::Unique: return "Unique";
        case InputMode::Predicted: return "Predicted";
        case InputMode::Dynamic: return "Dynamic";
        case InputMode::Sensor: return "Sensor";
        case InputMode::Stalled: return "Stalled";
        case InputMode::OneShot: return "OneShot";
        case InputMode::Clean: return "Clean";
        case InputMode::Lost: return "Lost";
        case InputMode::Dirty: return "Dirty";
        case InputMode::Interpolated: return "Interpolated";
        case InputMode::Ducked: return "Ducked";
        case InputMode::Unreliable: return "Unreliable";
        case InputMode::Resident: return "Resident";
        case InputMode::Queued: return "Queued";
        case InputMode::Sleeping: return "Sleeping";
        case InputMode::Culled: return "Culled";
    }
    return "?";
}

enum class RegionKindMt : uint16_t {
    Resolved = 0,
    Idle = 1,
    Authoritative = 2,
    Static = 3,
    Resident = 16,
    Pending = 10,
    Staged = 6,
    Culled = 28,
    Faded = 8,
    Closed = 18,
    OneShot = 20,
    Occluded = 11,
    Clean = 12
};
inline const char* toString(RegionKindMt v) {
    switch (v) {
        case RegionKindMt::Resolved: return "Resolved";
        case RegionKindMt::Idle: return "Idle";
        case RegionKindMt::Authoritative: return "Authoritative";
        case RegionKindMt::Static: return "Static";
        case RegionKindMt::Resident: return "Resident";
        case RegionKindMt::Pending: return "Pending";
        case RegionKindMt::Staged: return "Staged";
        case RegionKindMt::Culled: return "Culled";
        case RegionKindMt::Faded: return "Faded";
        case RegionKindMt::Closed: return "Closed";
        case RegionKindMt::OneShot: return "OneShot";
        case RegionKindMt::Occluded: return "Occluded";
        case RegionKindMt::Clean: return "Clean";
    }
    return "?";
}

enum class ChannelMode : uint16_t {
    Lost = 0,
    None = 4,
    Staged = 2,
    Stalled = 3,
    Clean = 8,
    Unique = 5,
    Sensor = 24,
    Retired = 7,
    Locked = 16,
    Sleeping = 9,
    Late = 10,
    Unreliable = 22,
    Ordered = 12
};
inline const char* toString(ChannelMode v) {
    switch (v) {
        case ChannelMode::Lost: return "Lost";
        case ChannelMode::None: return "None";
        case ChannelMode::Staged: return "Staged";
        case ChannelMode::Stalled: return "Stalled";
        case ChannelMode::Clean: return "Clean";
        case ChannelMode::Unique: return "Unique";
        case ChannelMode::Sensor: return "Sensor";
        case ChannelMode::Retired: return "Retired";
        case ChannelMode::Locked: return "Locked";
        case ChannelMode::Sleeping: return "Sleeping";
        case ChannelMode::Late: return "Late";
        case ChannelMode::Unreliable: return "Unreliable";
        case ChannelMode::Ordered: return "Ordered";
    }
    return "?";
}

enum class ReplicaKindSparse : uint16_t {
    Streaming = 0,
    Ready = 4,
    Kinematic = 8,
    Corrected = 6,
    Occluded = 16,
    Late = 20,
    Retired = 24,
    Evicted = 7,
    Sensor = 17,
    Duplicate = 18,
    Pending = 10,
    Lost = 22,
    Staged = 48,
    Awake = 13,
    Ducked = 56,
    Acked = 30,
    Open = 19,
    Dirty = 68,
    Draining = 72,
    Sequenced = 38,
    Active = 40,
    Faded = 84
};
inline const char* toString(ReplicaKindSparse v) {
    switch (v) {
        case ReplicaKindSparse::Streaming: return "Streaming";
        case ReplicaKindSparse::Ready: return "Ready";
        case ReplicaKindSparse::Kinematic: return "Kinematic";
        case ReplicaKindSparse::Corrected: return "Corrected";
        case ReplicaKindSparse::Occluded: return "Occluded";
        case ReplicaKindSparse::Late: return "Late";
        case ReplicaKindSparse::Retired: return "Retired";
        case ReplicaKindSparse::Evicted: return "Evicted";
        case ReplicaKindSparse::Sensor: return "Sensor";
        case ReplicaKindSparse::Duplicate: return "Duplicate";
        case ReplicaKindSparse::Pending: return "Pending";
        case ReplicaKindSparse::Lost: return "Lost";
        case ReplicaKindSparse::Staged: return "Staged";
        case ReplicaKindSparse::Awake: return "Awake";
        case ReplicaKindSparse::Ducked: return "Ducked";
        case ReplicaKindSparse::Acked: return "Acked";
        case ReplicaKindSparse::Open: return "Open";
        case ReplicaKindSparse::Dirty: return "Dirty";
        case ReplicaKindSparse::Draining: return "Draining";
        case ReplicaKindSparse::Sequenced: return "Sequenced";
        case ReplicaKindSparse::Active: return "Active";
        case ReplicaKindSparse::Faded: return "Faded";
    }
    return "?";
}

// FenceVecPacked: 3-component vector helpers.
struct FenceVecPacked { float x, y, z; };
inline FenceVecPacked operator+(FenceVecPacked a, FenceVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FenceVecPacked operator-(FenceVecPacked a, FenceVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FenceVecPacked operator*(FenceVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FenceVecPacked a, FenceVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FenceVecPacked cross(FenceVecPacked a, FenceVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FenceVecPacked a) { return std::sqrt(dot(a, a)); }
inline FenceVecPacked normalize(FenceVecPacked a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : FenceVecPacked{0, 0, 0}; }
inline FenceVecPacked lerp(FenceVecPacked a, FenceVecPacked b, float t) { return a + (b - a) * t; }

enum class EpochKind : uint16_t {
    Predicted = 0,
    Late = 1,
    Awake = 2,
    Faded = 3,
    Culled = 4,
    Authoritative = 5,
    Occluded = 6,
    Looping = 14,
    Acked = 8,
    Dynamic = 18,
    OneShot = 10,
    Ducked = 44
};
inline const char* toString(EpochKind v) {
    switch (v) {
        case EpochKind::Predicted: return "Predicted";
        case EpochKind::Late: return "Late";
        case EpochKind::Awake: return "Awake";
        case EpochKind::Faded: return "Faded";
        case EpochKind::Culled: return "Culled";
        case EpochKind::Authoritative: return "Authoritative";
        case EpochKind::Occluded: return "Occluded";
        case EpochKind::Looping: return "Looping";
        case EpochKind::Acked: return "Acked";
        case EpochKind::Dynamic: return "Dynamic";
        case EpochKind::OneShot: return "OneShot";
        case EpochKind::Ducked: return "Ducked";
    }
    return "?";
}

} // namespace ath::render
