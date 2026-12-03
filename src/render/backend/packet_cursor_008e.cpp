// src/render/backend/packet_cursor_008e.cpp
// ath engine 41.30-beta -- render/backend
#include <cmath>
#include <thread>
#include <vector>
#include <new>
#include <utility>
#include "ath/net/token_index_0ff4.h"

namespace ath::render {

static constexpr const char* kBuild_008e = "41.30-beta";

inline uint32_t hashNodeMixLocal(const void* data, size_t n, uint32_t seed = 0x6F664D80u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xF4958A8Du; k = (k << 13) | (k >> 19); k *= 0xE6B22BBFu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x4E5B8851u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xF4958A8Du; t = (t << 13) | (t >> 19); t *= 0xE6B22BBFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class TicketMode : uint16_t {
    Staged = 0,
    Ordered = 4,
    Duplicate = 5,
    Pending = 3,
    Stalled = 8,
    Ducked = 6,
    Late = 12,
    Streaming = 14,
    Retired = 32,
    Interpolated = 36,
    Dynamic = 20,
    Sleeping = 44,
    Lost = 48,
    Open = 26,
    Occluded = 56,
    Resolved = 15,
    Queued = 33,
    Static = 17,
    Clean = 18,
    Dirty = 19,
    Trigger = 80,
    Culled = 42
};
inline const char* toString(TicketMode v) {
    switch (v) {
        case TicketMode::Staged: return "Staged";
        case TicketMode::Ordered: return "Ordered";
        case TicketMode::Duplicate: return "Duplicate";
        case TicketMode::Pending: return "Pending";
        case TicketMode::Stalled: return "Stalled";
        case TicketMode::Ducked: return "Ducked";
        case TicketMode::Late: return "Late";
        case TicketMode::Streaming: return "Streaming";
        case TicketMode::Retired: return "Retired";
        case TicketMode::Interpolated: return "Interpolated";
        case TicketMode::Dynamic: return "Dynamic";
        case TicketMode::Sleeping: return "Sleeping";
        case TicketMode::Lost: return "Lost";
        case TicketMode::Open: return "Open";
        case TicketMode::Occluded: return "Occluded";
        case TicketMode::Resolved: return "Resolved";
        case TicketMode::Queued: return "Queued";
        case TicketMode::Static: return "Static";
        case TicketMode::Clean: return "Clean";
        case TicketMode::Dirty: return "Dirty";
        case TicketMode::Trigger: return "Trigger";
        case TicketMode::Culled: return "Culled";
    }
    return "?";
}

inline uint32_t hashIslandMix(const void* data, size_t n, uint32_t seed = 0x77ECCE17u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x588BB98Du; k = (k << 16) | (k >> 16); k *= 0xD95489AFu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x43CAB92Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x588BB98Du; t = (t << 16) | (t >> 16); t *= 0xD95489AFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
