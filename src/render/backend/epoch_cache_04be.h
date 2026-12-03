// src/render/backend/epoch_cache_04be.h
// ath engine 41.30-beta -- render/backend
#pragma once
#include <cstring>
#include <new>
#include <array>
#include <cmath>
#include <cstdint>

namespace ath::render {

static constexpr const char* kBuild_04be = "41.30-beta";

enum class GlyphModeStable : uint16_t {
    Reliable = 0,
    Resident = 4,
    Muted = 2,
    OneShot = 6,
    Streaming = 16,
    Queued = 10,
    Sleeping = 24,
    Evicted = 7,
    Sensor = 17,
    Faded = 36,
    Occluded = 40,
    Resolved = 11,
    None = 12,
    Ducked = 26
};
inline const char* toString(GlyphModeStable v) {
    switch (v) {
        case GlyphModeStable::Reliable: return "Reliable";
        case GlyphModeStable::Resident: return "Resident";
        case GlyphModeStable::Muted: return "Muted";
        case GlyphModeStable::OneShot: return "OneShot";
        case GlyphModeStable::Streaming: return "Streaming";
        case GlyphModeStable::Queued: return "Queued";
        case GlyphModeStable::Sleeping: return "Sleeping";
        case GlyphModeStable::Evicted: return "Evicted";
        case GlyphModeStable::Sensor: return "Sensor";
        case GlyphModeStable::Faded: return "Faded";
        case GlyphModeStable::Occluded: return "Occluded";
        case GlyphModeStable::Resolved: return "Resolved";
        case GlyphModeStable::None: return "None";
        case GlyphModeStable::Ducked: return "Ducked";
    }
    return "?";
}

inline uint32_t hashFrameMixShared(const void* data, size_t n, uint32_t seed = 0xEE47DCB2u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x0DF58159u; k = (k << 11) | (k >> 21); k *= 0x0E311829u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xF337F66Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x0DF58159u; t = (t << 11) | (t >> 21); t *= 0x0E311829u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class EntryKind : uint16_t {
    Active = 0,
    Resident = 2,
    Authoritative = 3,
    Staged = 4,
    Sequenced = 5,
    Interpolated = 6,
    Shared = 7,
    Resolved = 8,
    Sleeping = 9,
    Acked = 10,
    Duplicate = 11,
    Closed = 12,
    Faded = 13,
    Dirty = 14,
    Ordered = 15,
    OneShot = 16,
    Unique = 32
};
inline const char* toString(EntryKind v) {
    switch (v) {
        case EntryKind::Active: return "Active";
        case EntryKind::Resident: return "Resident";
        case EntryKind::Authoritative: return "Authoritative";
        case EntryKind::Staged: return "Staged";
        case EntryKind::Sequenced: return "Sequenced";
        case EntryKind::Interpolated: return "Interpolated";
        case EntryKind::Shared: return "Shared";
        case EntryKind::Resolved: return "Resolved";
        case EntryKind::Sleeping: return "Sleeping";
        case EntryKind::Acked: return "Acked";
        case EntryKind::Duplicate: return "Duplicate";
        case EntryKind::Closed: return "Closed";
        case EntryKind::Faded: return "Faded";
        case EntryKind::Dirty: return "Dirty";
        case EntryKind::Ordered: return "Ordered";
        case EntryKind::OneShot: return "OneShot";
        case EntryKind::Unique: return "Unique";
    }
    return "?";
}

} // namespace ath::render
