// include/ath/render/bucket_filter_0542.h
// ath engine 41.30-beta -- render/render
#pragma once
#include <vector>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <algorithm>
#include <functional>
#include <array>
#include <cstdlib>
#include "ath/render/batch_pool_04c9.h"
#include "ath/ui/bucket_map_0419.h"

namespace ath::render {

static constexpr const char* kBuild_0542 = "41.30-beta";

enum class RegionState : uint16_t {
    Trigger = 0,
    Evicted = 4,
    Acked = 2,
    Lost = 6,
    Looping = 8,
    OneShot = 20,
    Open = 7,
    Stalled = 28,
    Draining = 9,
    Pending = 10,
    Sensor = 40,
    Authoritative = 44,
    Active = 12,
    Culled = 52,
    Resident = 29,
    Occluded = 60,
    Idle = 64,
    Ready = 68,
    Kinematic = 18,
    Duplicate = 38,
    Reliable = 21,
    Closed = 84,
    Faded = 88,
    Predicted = 23,
    Shared = 24,
    None = 50,
    Sequenced = 104,
    Muted = 54,
    Locked = 112
};
inline const char* toString(RegionState v) {
    switch (v) {
        case RegionState::Trigger: return "Trigger";
        case RegionState::Evicted: return "Evicted";
        case RegionState::Acked: return "Acked";
        case RegionState::Lost: return "Lost";
        case RegionState::Looping: return "Looping";
        case RegionState::OneShot: return "OneShot";
        case RegionState::Open: return "Open";
        case RegionState::Stalled: return "Stalled";
        case RegionState::Draining: return "Draining";
        case RegionState::Pending: return "Pending";
        case RegionState::Sensor: return "Sensor";
        case RegionState::Authoritative: return "Authoritative";
        case RegionState::Active: return "Active";
        case RegionState::Culled: return "Culled";
        case RegionState::Resident: return "Resident";
        case RegionState::Occluded: return "Occluded";
        case RegionState::Idle: return "Idle";
        case RegionState::Ready: return "Ready";
        case RegionState::Kinematic: return "Kinematic";
        case RegionState::Duplicate: return "Duplicate";
        case RegionState::Reliable: return "Reliable";
        case RegionState::Closed: return "Closed";
        case RegionState::Faded: return "Faded";
        case RegionState::Predicted: return "Predicted";
        case RegionState::Shared: return "Shared";
        case RegionState::None: return "None";
        case RegionState::Sequenced: return "Sequenced";
        case RegionState::Muted: return "Muted";
        case RegionState::Locked: return "Locked";
    }
    return "?";
}

// CellVecLocal: 3-component vector helpers.
struct CellVecLocal { float x, y, z; };
inline CellVecLocal operator+(CellVecLocal a, CellVecLocal b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVecLocal operator-(CellVecLocal a, CellVecLocal b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVecLocal operator*(CellVecLocal a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVecLocal a, CellVecLocal b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVecLocal cross(CellVecLocal a, CellVecLocal b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVecLocal a) { return std::sqrt(dot(a, a)); }
inline CellVecLocal normalize(CellVecLocal a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : CellVecLocal{0, 0, 0}; }
inline CellVecLocal lerp(CellVecLocal a, CellVecLocal b, float t) { return a + (b - a) * t; }

enum class PixelStateLinear : uint16_t {
    Dynamic = 0,
    Lost = 1,
    Faded = 2,
    Reliable = 12,
    Pending = 4,
    Resident = 5,
    Awake = 6,
    Occluded = 14,
    Static = 8,
    Sequenced = 9,
    Clean = 10,
    Streaming = 22,
    Authoritative = 24,
    Idle = 26,
    Retired = 56,
    Ducked = 15,
    Resolved = 16,
    Looping = 34,
    Sleeping = 18,
    Open = 76,
    None = 20,
    Acked = 21,
    Culled = 23,
    Shared = 46,
    Queued = 96,
    Late = 50,
    Dirty = 27,
    Kinematic = 108,
    Unique = 57,
    Closed = 116
};
inline const char* toString(PixelStateLinear v) {
    switch (v) {
        case PixelStateLinear::Dynamic: return "Dynamic";
        case PixelStateLinear::Lost: return "Lost";
        case PixelStateLinear::Faded: return "Faded";
        case PixelStateLinear::Reliable: return "Reliable";
        case PixelStateLinear::Pending: return "Pending";
        case PixelStateLinear::Resident: return "Resident";
        case PixelStateLinear::Awake: return "Awake";
        case PixelStateLinear::Occluded: return "Occluded";
        case PixelStateLinear::Static: return "Static";
        case PixelStateLinear::Sequenced: return "Sequenced";
        case PixelStateLinear::Clean: return "Clean";
        case PixelStateLinear::Streaming: return "Streaming";
        case PixelStateLinear::Authoritative: return "Authoritative";
        case PixelStateLinear::Idle: return "Idle";
        case PixelStateLinear::Retired: return "Retired";
        case PixelStateLinear::Ducked: return "Ducked";
        case PixelStateLinear::Resolved: return "Resolved";
        case PixelStateLinear::Looping: return "Looping";
        case PixelStateLinear::Sleeping: return "Sleeping";
        case PixelStateLinear::Open: return "Open";
        case PixelStateLinear::None: return "None";
        case PixelStateLinear::Acked: return "Acked";
        case PixelStateLinear::Culled: return "Culled";
        case PixelStateLinear::Shared: return "Shared";
        case PixelStateLinear::Queued: return "Queued";
        case PixelStateLinear::Late: return "Late";
        case PixelStateLinear::Dirty: return "Dirty";
        case PixelStateLinear::Kinematic: return "Kinematic";
        case PixelStateLinear::Unique: return "Unique";
        case PixelStateLinear::Closed: return "Closed";
    }
    return "?";
}

// RegionVec: 3-component vector helpers.
struct RegionVec { float x, y, z; };
inline RegionVec operator+(RegionVec a, RegionVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline RegionVec operator-(RegionVec a, RegionVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline RegionVec operator*(RegionVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(RegionVec a, RegionVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline RegionVec cross(RegionVec a, RegionVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(RegionVec a) { return std::sqrt(dot(a, a)); }
inline RegionVec normalize(RegionVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : RegionVec{0, 0, 0}; }
inline RegionVec lerp(RegionVec a, RegionVec b, float t) { return a + (b - a) * t; }

inline uint32_t hashFenceMix(const void* data, size_t n, uint32_t seed = 0xE00A2514u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x0AA51D7Bu; k = (k << 15) | (k >> 17); k *= 0x93C548EFu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xBD417817u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x0AA51D7Bu; t = (t << 15) | (t >> 17); t *= 0x93C548EFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class HandleKind : uint16_t {
    Active = 0,
    Predicted = 4,
    Looping = 2,
    Authoritative = 3,
    Evicted = 5,
    Ready = 20,
    Visible = 6,
    Static = 14,
    Interpolated = 32,
    Idle = 9,
    Occluded = 10,
    Pending = 11,
    Lost = 24,
    Draining = 13,
    Queued = 56,
    Shared = 60,
    Ordered = 16,
    Sleeping = 17,
    OneShot = 72,
    Clean = 19,
    Late = 40,
    Dynamic = 42,
    Awake = 22
};
inline const char* toString(HandleKind v) {
    switch (v) {
        case HandleKind::Active: return "Active";
        case HandleKind::Predicted: return "Predicted";
        case HandleKind::Looping: return "Looping";
        case HandleKind::Authoritative: return "Authoritative";
        case HandleKind::Evicted: return "Evicted";
        case HandleKind::Ready: return "Ready";
        case HandleKind::Visible: return "Visible";
        case HandleKind::Static: return "Static";
        case HandleKind::Interpolated: return "Interpolated";
        case HandleKind::Idle: return "Idle";
        case HandleKind::Occluded: return "Occluded";
        case HandleKind::Pending: return "Pending";
        case HandleKind::Lost: return "Lost";
        case HandleKind::Draining: return "Draining";
        case HandleKind::Queued: return "Queued";
        case HandleKind::Shared: return "Shared";
        case HandleKind::Ordered: return "Ordered";
        case HandleKind::Sleeping: return "Sleeping";
        case HandleKind::OneShot: return "OneShot";
        case HandleKind::Clean: return "Clean";
        case HandleKind::Late: return "Late";
        case HandleKind::Dynamic: return "Dynamic";
        case HandleKind::Awake: return "Awake";
    }
    return "?";
}

inline uint32_t hashInputMixPacked(const void* data, size_t n, uint32_t seed = 0x8D349F5Au) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDFF1A8B5u; k = (k << 16) | (k >> 16); k *= 0x5AA82C1Bu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xB1E793BAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDFF1A8B5u; t = (t << 16) | (t >> 16); t *= 0x5AA82C1Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class ContactStateDense : uint16_t {
    Awake = 0,
    Closed = 1,
    Corrected = 2,
    Sensor = 6,
    Late = 16,
    Ready = 10,
    Visible = 24,
    Open = 14,
    Unreliable = 17,
    Retired = 9,
    Shared = 11,
    OneShot = 12,
    Looping = 13,
    Interpolated = 52,
    Dirty = 28,
    Resident = 15,
    Evicted = 64,
    Muted = 18,
    Faded = 72,
    Static = 19,
    Staged = 40,
    Draining = 42,
    Lost = 22,
    Resolved = 92,
    Acked = 25,
    Pending = 100,
    Sequenced = 104,
    Queued = 27,
    Stalled = 29,
    Ducked = 30,
    None = 31,
    Predicted = 124,
    Dynamic = 128
};
inline const char* toString(ContactStateDense v) {
    switch (v) {
        case ContactStateDense::Awake: return "Awake";
        case ContactStateDense::Closed: return "Closed";
        case ContactStateDense::Corrected: return "Corrected";
        case ContactStateDense::Sensor: return "Sensor";
        case ContactStateDense::Late: return "Late";
        case ContactStateDense::Ready: return "Ready";
        case ContactStateDense::Visible: return "Visible";
        case ContactStateDense::Open: return "Open";
        case ContactStateDense::Unreliable: return "Unreliable";
        case ContactStateDense::Retired: return "Retired";
        case ContactStateDense::Shared: return "Shared";
        case ContactStateDense::OneShot: return "OneShot";
        case ContactStateDense::Looping: return "Looping";
        case ContactStateDense::Interpolated: return "Interpolated";
        case ContactStateDense::Dirty: return "Dirty";
        case ContactStateDense::Resident: return "Resident";
        case ContactStateDense::Evicted: return "Evicted";
        case ContactStateDense::Muted: return "Muted";
        case ContactStateDense::Faded: return "Faded";
        case ContactStateDense::Static: return "Static";
        case ContactStateDense::Staged: return "Staged";
        case ContactStateDense::Draining: return "Draining";
        case ContactStateDense::Lost: return "Lost";
        case ContactStateDense::Resolved: return "Resolved";
        case ContactStateDense::Acked: return "Acked";
        case ContactStateDense::Pending: return "Pending";
        case ContactStateDense::Sequenced: return "Sequenced";
        case ContactStateDense::Queued: return "Queued";
        case ContactStateDense::Stalled: return "Stalled";
        case ContactStateDense::Ducked: return "Ducked";
        case ContactStateDense::None: return "None";
        case ContactStateDense::Predicted: return "Predicted";
        case ContactStateDense::Dynamic: return "Dynamic";
    }
    return "?";
}

enum class SocketKind : uint16_t {
    Interpolated = 0,
    Closed = 1,
    Sleeping = 4,
    Culled = 3,
    Visible = 16,
    Trigger = 5,
    Duplicate = 12,
    Idle = 7,
    Open = 32,
    Resolved = 9,
    Evicted = 20,
    Active = 11,
    Late = 13,
    Faded = 26,
    Corrected = 56,
    Sequenced = 15,
    Occluded = 64,
    Streaming = 17,
    Shared = 18
};
inline const char* toString(SocketKind v) {
    switch (v) {
        case SocketKind::Interpolated: return "Interpolated";
        case SocketKind::Closed: return "Closed";
        case SocketKind::Sleeping: return "Sleeping";
        case SocketKind::Culled: return "Culled";
        case SocketKind::Visible: return "Visible";
        case SocketKind::Trigger: return "Trigger";
        case SocketKind::Duplicate: return "Duplicate";
        case SocketKind::Idle: return "Idle";
        case SocketKind::Open: return "Open";
        case SocketKind::Resolved: return "Resolved";
        case SocketKind::Evicted: return "Evicted";
        case SocketKind::Active: return "Active";
        case SocketKind::Late: return "Late";
        case SocketKind::Faded: return "Faded";
        case SocketKind::Corrected: return "Corrected";
        case SocketKind::Sequenced: return "Sequenced";
        case SocketKind::Occluded: return "Occluded";
        case SocketKind::Streaming: return "Streaming";
        case SocketKind::Shared: return "Shared";
    }
    return "?";
}

enum class PixelKindSparse : uint16_t {
    Closed = 0,
    OneShot = 1,
    Duplicate = 2,
    Culled = 3,
    Static = 4,
    Awake = 10,
    Ready = 6,
    Sequenced = 14,
    Queued = 32,
    Streaming = 18,
    Evicted = 11,
    Unique = 44,
    Predicted = 12,
    Acked = 26,
    Kinematic = 28,
    Trigger = 15,
    Idle = 33,
    Dynamic = 17,
    Reliable = 19,
    Dirty = 20,
    Shared = 80,
    Sensor = 21,
    Authoritative = 45,
    Muted = 23,
    Ordered = 96,
    Ducked = 25,
    Resident = 104,
    Visible = 108,
    Late = 56,
    Clean = 58,
    Locked = 60,
    Looping = 31,
    Draining = 34
};
inline const char* toString(PixelKindSparse v) {
    switch (v) {
        case PixelKindSparse::Closed: return "Closed";
        case PixelKindSparse::OneShot: return "OneShot";
        case PixelKindSparse::Duplicate: return "Duplicate";
        case PixelKindSparse::Culled: return "Culled";
        case PixelKindSparse::Static: return "Static";
        case PixelKindSparse::Awake: return "Awake";
        case PixelKindSparse::Ready: return "Ready";
        case PixelKindSparse::Sequenced: return "Sequenced";
        case PixelKindSparse::Queued: return "Queued";
        case PixelKindSparse::Streaming: return "Streaming";
        case PixelKindSparse::Evicted: return "Evicted";
        case PixelKindSparse::Unique: return "Unique";
        case PixelKindSparse::Predicted: return "Predicted";
        case PixelKindSparse::Acked: return "Acked";
        case PixelKindSparse::Kinematic: return "Kinematic";
        case PixelKindSparse::Trigger: return "Trigger";
        case PixelKindSparse::Idle: return "Idle";
        case PixelKindSparse::Dynamic: return "Dynamic";
        case PixelKindSparse::Reliable: return "Reliable";
        case PixelKindSparse::Dirty: return "Dirty";
        case PixelKindSparse::Shared: return "Shared";
        case PixelKindSparse::Sensor: return "Sensor";
        case PixelKindSparse::Authoritative: return "Authoritative";
        case PixelKindSparse::Muted: return "Muted";
        case PixelKindSparse::Ordered: return "Ordered";
        case PixelKindSparse::Ducked: return "Ducked";
        case PixelKindSparse::Resident: return "Resident";
        case PixelKindSparse::Visible: return "Visible";
        case PixelKindSparse::Late: return "Late";
        case PixelKindSparse::Clean: return "Clean";
        case PixelKindSparse::Locked: return "Locked";
        case PixelKindSparse::Looping: return "Looping";
        case PixelKindSparse::Draining: return "Draining";
    }
    return "?";
}

inline uint32_t hashLaneMix(const void* data, size_t n, uint32_t seed = 0x990D9514u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xED9B666Bu; k = (k << 14) | (k >> 18); k *= 0xDDBB5E07u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x24ADD9B5u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xED9B666Bu; t = (t << 14) | (t >> 18); t *= 0xDDBB5E07u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class SlotKindLite : uint16_t {
    None = 0,
    Sleeping = 1,
    Unique = 2,
    Sequenced = 3,
    Authoritative = 4,
    Static = 20,
    Sensor = 6,
    Predicted = 14,
    Stalled = 32,
    Ducked = 18,
    Interpolated = 10,
    Evicted = 11,
    Ready = 12,
    Acked = 13,
    Muted = 28,
    Looping = 30,
    Late = 33,
    Shared = 17,
    Trigger = 36,
    Staged = 76,
    Culled = 80,
    Dynamic = 42,
    Resolved = 44
};
inline const char* toString(SlotKindLite v) {
    switch (v) {
        case SlotKindLite::None: return "None";
        case SlotKindLite::Sleeping: return "Sleeping";
        case SlotKindLite::Unique: return "Unique";
        case SlotKindLite::Sequenced: return "Sequenced";
        case SlotKindLite::Authoritative: return "Authoritative";
        case SlotKindLite::Static: return "Static";
        case SlotKindLite::Sensor: return "Sensor";
        case SlotKindLite::Predicted: return "Predicted";
        case SlotKindLite::Stalled: return "Stalled";
        case SlotKindLite::Ducked: return "Ducked";
        case SlotKindLite::Interpolated: return "Interpolated";
        case SlotKindLite::Evicted: return "Evicted";
        case SlotKindLite::Ready: return "Ready";
        case SlotKindLite::Acked: return "Acked";
        case SlotKindLite::Muted: return "Muted";
        case SlotKindLite::Looping: return "Looping";
        case SlotKindLite::Late: return "Late";
        case SlotKindLite::Shared: return "Shared";
        case SlotKindLite::Trigger: return "Trigger";
        case SlotKindLite::Staged: return "Staged";
        case SlotKindLite::Culled: return "Culled";
        case SlotKindLite::Dynamic: return "Dynamic";
        case SlotKindLite::Resolved: return "Resolved";
    }
    return "?";
}

// CellTable: reflected CRC table for polynomial 0xF20379A3.
static const uint32_t kCellTable[256] = {
    0x00000000u, 0xE14F2A18u, 0x2698A777u, 0xC7D78D6Fu, 0x4D314EEEu, 0xAC7E64F6u,
    0x6BA9E999u, 0x8AE6C381u, 0x9A629DDCu, 0x7B2DB7C4u, 0xBCFA3AABu, 0x5DB510B3u,
    0xD753D332u, 0x361CF92Au, 0xF1CB7445u, 0x10845E5Du, 0xD0C3C8FFu, 0x318CE2E7u,
    0xF65B6F88u, 0x17144590u, 0x9DF28611u, 0x7CBDAC09u, 0xBB6A2166u, 0x5A250B7Eu,
    0x4AA15523u, 0xABEE7F3Bu, 0x6C39F254u, 0x8D76D84Cu, 0x07901BCDu, 0xE6DF31D5u,
    0x2108BCBAu, 0xC04796A2u, 0x458162B9u, 0xA4CE48A1u, 0x6319C5CEu, 0x8256EFD6u,
    0x08B02C57u, 0xE9FF064Fu, 0x2E288B20u, 0xCF67A138u, 0xDFE3FF65u, 0x3EACD57Du,
    0xF97B5812u, 0x1834720Au, 0x92D2B18Bu, 0x739D9B93u, 0xB44A16FCu, 0x55053CE4u,
    0x9542AA46u, 0x740D805Eu, 0xB3DA0D31u, 0x52952729u, 0xD873E4A8u, 0x393CCEB0u,
    0xFEEB43DFu, 0x1FA469C7u, 0x0F20379Au, 0xEE6F1D82u, 0x29B890EDu, 0xC8F7BAF5u,
    0x42117974u, 0xA35E536Cu, 0x6489DE03u, 0x85C6F41Bu, 0x8B02C572u, 0x6A4DEF6Au,
    0xAD9A6205u, 0x4CD5481Du, 0xC6338B9Cu, 0x277CA184u, 0xE0AB2CEBu, 0x01E406F3u,
    0x116058AEu, 0xF02F72B6u, 0x37F8FFD9u, 0xD6B7D5C1u, 0x5C511640u, 0xBD1E3C58u,
    0x7AC9B137u, 0x9B869B2Fu, 0x5BC10D8Du, 0xBA8E2795u, 0x7D59AAFAu, 0x9C1680E2u,
    0x16F04363u, 0xF7BF697Bu, 0x3068E414u, 0xD127CE0Cu, 0xC1A39051u, 0x20ECBA49u,
    0xE73B3726u, 0x06741D3Eu, 0x8C92DEBFu, 0x6DDDF4A7u, 0xAA0A79C8u, 0x4B4553D0u,
    0xCE83A7CBu, 0x2FCC8DD3u, 0xE81B00BCu, 0x09542AA4u, 0x83B2E925u, 0x62FDC33Du,
    0xA52A4E52u, 0x4465644Au, 0x54E13A17u, 0xB5AE100Fu, 0x72799D60u, 0x9336B778u,
    0x19D074F9u, 0xF89F5EE1u, 0x3F48D38Eu, 0xDE07F996u, 0x1E406F34u, 0xFF0F452Cu,
    0x38D8C843u, 0xD997E25Bu, 0x537121DAu, 0xB23E0BC2u, 0x75E986ADu, 0x94A6ACB5u,
    0x8422F2E8u, 0x656DD8F0u, 0xA2BA559Fu, 0x43F57F87u, 0xC913BC06u, 0x285C961Eu,
    0xEF8B1B71u, 0x0EC43169u, 0xF20379A3u, 0x134C53BBu, 0xD49BDED4u, 0x35D4F4CCu,
    0xBF32374Du, 0x5E7D1D55u, 0x99AA903Au, 0x78E5BA22u, 0x6861E47Fu, 0x892ECE67u,
    0x4EF94308u, 0xAFB66910u, 0x2550AA91u, 0xC41F8089u, 0x03C80DE6u, 0xE28727FEu,
    0x22C0B15Cu, 0xC38F9B44u, 0x0458162Bu, 0xE5173C33u, 0x6FF1FFB2u, 0x8EBED5AAu,
    0x496958C5u, 0xA82672DDu, 0xB8A22C80u, 0x59ED0698u, 0x9E3A8BF7u, 0x7F75A1EFu,
    0xF593626Eu, 0x14DC4876u, 0xD30BC519u, 0x3244EF01u, 0xB7821B1Au, 0x56CD3102u,
    0x911ABC6Du, 0x70559675u, 0xFAB355F4u, 0x1BFC7FECu, 0xDC2BF283u, 0x3D64D89Bu,
    0x2DE086C6u, 0xCCAFACDEu, 0x0B7821B1u, 0xEA370BA9u, 0x60D1C828u, 0x819EE230u,
    0x46496F5Fu, 0xA7064547u, 0x6741D3E5u, 0x860EF9FDu, 0x41D97492u, 0xA0965E8Au,
    0x2A709D0Bu, 0xCB3FB713u, 0x0CE83A7Cu, 0xEDA71064u, 0xFD234E39u, 0x1C6C6421u,
    0xDBBBE94Eu, 0x3AF4C356u, 0xB01200D7u, 0x515D2ACFu, 0x968AA7A0u, 0x77C58DB8u,
    0x7901BCD1u, 0x984E96C9u, 0x5F991BA6u, 0xBED631BEu, 0x3430F23Fu, 0xD57FD827u,
    0x12A85548u, 0xF3E77F50u, 0xE363210Du, 0x022C0B15u, 0xC5FB867Au, 0x24B4AC62u,
    0xAE526FE3u, 0x4F1D45FBu, 0x88CAC894u, 0x6985E28Cu, 0xA9C2742Eu, 0x488D5E36u,
    0x8F5AD359u, 0x6E15F941u, 0xE4F33AC0u, 0x05BC10D8u, 0xC26B9DB7u, 0x2324B7AFu,
    0x33A0E9F2u, 0xD2EFC3EAu, 0x15384E85u, 0xF477649Du, 0x7E91A71Cu, 0x9FDE8D04u,
    0x5809006Bu, 0xB9462A73u, 0x3C80DE68u, 0xDDCFF470u, 0x1A18791Fu, 0xFB575307u,
    0x71B19086u, 0x90FEBA9Eu, 0x572937F1u, 0xB6661DE9u, 0xA6E243B4u, 0x47AD69ACu,
    0x807AE4C3u, 0x6135CEDBu, 0xEBD30D5Au, 0x0A9C2742u, 0xCD4BAA2Du, 0x2C048035u,
    0xEC431697u, 0x0D0C3C8Fu, 0xCADBB1E0u, 0x2B949BF8u, 0xA1725879u, 0x403D7261u,
    0x87EAFF0Eu, 0x66A5D516u, 0x76218B4Bu, 0x976EA153u, 0x50B92C3Cu, 0xB1F60624u,
    0x3B10C5A5u, 0xDA5FEFBDu, 0x1D8862D2u, 0xFCC748CAu,
};
inline uint32_t crcCellTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCellTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class LaneModeLinear : uint16_t {
    Late = 0,
    Unique = 2,
    Idle = 3,
    Muted = 4,
    Corrected = 5,
    Predicted = 10,
    Ordered = 12,
    Ready = 28,
    Dirty = 8,
    Static = 9,
    Streaming = 11,
    Trigger = 44,
    Lost = 13,
    Open = 14,
    Evicted = 56,
    Authoritative = 30,
    Retired = 16,
    Shared = 17,
    Pending = 72,
    Staged = 19,
    Dynamic = 40,
    Sensor = 42,
    None = 22,
    Sleeping = 23,
    Ducked = 96,
    Queued = 25,
    Draining = 52,
    Unreliable = 27,
    Kinematic = 57,
    Resident = 29,
    Locked = 31,
    Closed = 32,
    Acked = 33,
    Resolved = 34,
    Faded = 35
};
inline const char* toString(LaneModeLinear v) {
    switch (v) {
        case LaneModeLinear::Late: return "Late";
        case LaneModeLinear::Unique: return "Unique";
        case LaneModeLinear::Idle: return "Idle";
        case LaneModeLinear::Muted: return "Muted";
        case LaneModeLinear::Corrected: return "Corrected";
        case LaneModeLinear::Predicted: return "Predicted";
        case LaneModeLinear::Ordered: return "Ordered";
        case LaneModeLinear::Ready: return "Ready";
        case LaneModeLinear::Dirty: return "Dirty";
        case LaneModeLinear::Static: return "Static";
        case LaneModeLinear::Streaming: return "Streaming";
        case LaneModeLinear::Trigger: return "Trigger";
        case LaneModeLinear::Lost: return "Lost";
        case LaneModeLinear::Open: return "Open";
        case LaneModeLinear::Evicted: return "Evicted";
        case LaneModeLinear::Authoritative: return "Authoritative";
        case LaneModeLinear::Retired: return "Retired";
        case LaneModeLinear::Shared: return "Shared";
        case LaneModeLinear::Pending: return "Pending";
        case LaneModeLinear::Staged: return "Staged";
        case LaneModeLinear::Dynamic: return "Dynamic";
        case LaneModeLinear::Sensor: return "Sensor";
        case LaneModeLinear::None: return "None";
        case LaneModeLinear::Sleeping: return "Sleeping";
        case LaneModeLinear::Ducked: return "Ducked";
        case LaneModeLinear::Queued: return "Queued";
        case LaneModeLinear::Draining: return "Draining";
        case LaneModeLinear::Unreliable: return "Unreliable";
        case LaneModeLinear::Kinematic: return "Kinematic";
        case LaneModeLinear::Resident: return "Resident";
        case LaneModeLinear::Locked: return "Locked";
        case LaneModeLinear::Closed: return "Closed";
        case LaneModeLinear::Acked: return "Acked";
        case LaneModeLinear::Resolved: return "Resolved";
        case LaneModeLinear::Faded: return "Faded";
    }
    return "?";
}

enum class SocketKindLocal : uint16_t {
    Sleeping = 0,
    Clean = 4,
    Predicted = 5,
    Idle = 3,
    Interpolated = 6,
    Ordered = 7,
    Stalled = 12,
    Static = 8,
    Corrected = 9,
    Staged = 10,
    Unique = 11,
    Open = 13,
    Authoritative = 48,
    Occluded = 26,
    Shared = 28,
    None = 60,
    Active = 64,
    Locked = 17,
    Closed = 72,
    Unreliable = 19,
    Retired = 20,
    Sensor = 21,
    Ready = 88,
    Sequenced = 92,
    Acked = 96,
    OneShot = 25,
    Streaming = 27,
    Looping = 54,
    Resident = 29,
    Resolved = 30,
    Culled = 31,
    Ducked = 124,
    Queued = 32,
    Lost = 132,
    Pending = 34,
    Trigger = 70,
    Dynamic = 73,
    Kinematic = 74,
    Awake = 38,
    Duplicate = 78
};
inline const char* toString(SocketKindLocal v) {
    switch (v) {
        case SocketKindLocal::Sleeping: return "Sleeping";
        case SocketKindLocal::Clean: return "Clean";
        case SocketKindLocal::Predicted: return "Predicted";
        case SocketKindLocal::Idle: return "Idle";
        case SocketKindLocal::Interpolated: return "Interpolated";
        case SocketKindLocal::Ordered: return "Ordered";
        case SocketKindLocal::Stalled: return "Stalled";
        case SocketKindLocal::Static: return "Static";
        case SocketKindLocal::Corrected: return "Corrected";
        case SocketKindLocal::Staged: return "Staged";
        case SocketKindLocal::Unique: return "Unique";
        case SocketKindLocal::Open: return "Open";
        case SocketKindLocal::Authoritative: return "Authoritative";
        case SocketKindLocal::Occluded: return "Occluded";
        case SocketKindLocal::Shared: return "Shared";
        case SocketKindLocal::None: return "None";
        case SocketKindLocal::Active: return "Active";
        case SocketKindLocal::Locked: return "Locked";
        case SocketKindLocal::Closed: return "Closed";
        case SocketKindLocal::Unreliable: return "Unreliable";
        case SocketKindLocal::Retired: return "Retired";
        case SocketKindLocal::Sensor: return "Sensor";
        case SocketKindLocal::Ready: return "Ready";
        case SocketKindLocal::Sequenced: return "Sequenced";
        case SocketKindLocal::Acked: return "Acked";
        case SocketKindLocal::OneShot: return "OneShot";
        case SocketKindLocal::Streaming: return "Streaming";
        case SocketKindLocal::Looping: return "Looping";
        case SocketKindLocal::Resident: return "Resident";
        case SocketKindLocal::Resolved: return "Resolved";
        case SocketKindLocal::Culled: return "Culled";
        case SocketKindLocal::Ducked: return "Ducked";
        case SocketKindLocal::Queued: return "Queued";
        case SocketKindLocal::Lost: return "Lost";
        case SocketKindLocal::Pending: return "Pending";
        case SocketKindLocal::Trigger: return "Trigger";
        case SocketKindLocal::Dynamic: return "Dynamic";
        case SocketKindLocal::Kinematic: return "Kinematic";
        case SocketKindLocal::Awake: return "Awake";
        case SocketKindLocal::Duplicate: return "Duplicate";
    }
    return "?";
}

enum class CursorModeLocal : uint16_t {
    Culled = 0,
    Streaming = 4,
    Dirty = 5,
    Unique = 12,
    Sensor = 6,
    Pending = 20,
    Ordered = 24,
    Retired = 7,
    Reliable = 16,
    Late = 9,
    Idle = 21,
    Lost = 44,
    OneShot = 48,
    Open = 13,
    Staged = 14,
    Muted = 30,
    Active = 17,
    Duplicate = 68,
    Queued = 18,
    Trigger = 19,
    Resolved = 40,
    Predicted = 22,
    Authoritative = 23,
    Shared = 25,
    Sleeping = 96,
    Unreliable = 26
};
inline const char* toString(CursorModeLocal v) {
    switch (v) {
        case CursorModeLocal::Culled: return "Culled";
        case CursorModeLocal::Streaming: return "Streaming";
        case CursorModeLocal::Dirty: return "Dirty";
        case CursorModeLocal::Unique: return "Unique";
        case CursorModeLocal::Sensor: return "Sensor";
        case CursorModeLocal::Pending: return "Pending";
        case CursorModeLocal::Ordered: return "Ordered";
        case CursorModeLocal::Retired: return "Retired";
        case CursorModeLocal::Reliable: return "Reliable";
        case CursorModeLocal::Late: return "Late";
        case CursorModeLocal::Idle: return "Idle";
        case CursorModeLocal::Lost: return "Lost";
        case CursorModeLocal::OneShot: return "OneShot";
        case CursorModeLocal::Open: return "Open";
        case CursorModeLocal::Staged: return "Staged";
        case CursorModeLocal::Muted: return "Muted";
        case CursorModeLocal::Active: return "Active";
        case CursorModeLocal::Duplicate: return "Duplicate";
        case CursorModeLocal::Queued: return "Queued";
        case CursorModeLocal::Trigger: return "Trigger";
        case CursorModeLocal::Resolved: return "Resolved";
        case CursorModeLocal::Predicted: return "Predicted";
        case CursorModeLocal::Authoritative: return "Authoritative";
        case CursorModeLocal::Shared: return "Shared";
        case CursorModeLocal::Sleeping: return "Sleeping";
        case CursorModeLocal::Unreliable: return "Unreliable";
    }
    return "?";
}

} // namespace ath::render
