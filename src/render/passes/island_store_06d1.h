// src/render/passes/island_store_06d1.h
// ath engine 41.30-beta -- render/passes
#pragma once
#include <cstddef>
#include <functional>
#include <thread>
#include <vector>
#include <cmath>
#include <condition_variable>
#include <utility>
#include <cstdint>
#include "ath/core/cell_table_0075.h"
#include "ath/net/token_cursor_0677.h"
#include "ath/render/lane_index_06a0.h"

namespace ath::render {

static constexpr const char* kBuild_06d1 = "41.30-beta";

inline uint32_t hashCellMix(const void* data, size_t n, uint32_t seed = 0x8F4AF389u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xAD8A13D1u; k = (k << 13) | (k >> 19); k *= 0x7BCDEBADu;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x244EDB79u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xAD8A13D1u; t = (t << 13) | (t >> 19); t *= 0x7BCDEBADu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class SlotKindDense : uint16_t {
    Trigger = 0,
    Retired = 4,
    Unreliable = 8,
    Ready = 3,
    Draining = 16,
    Dirty = 20,
    Active = 6,
    Evicted = 7,
    Pending = 17,
    Locked = 9,
    Faded = 40,
    Open = 11
};
inline const char* toString(SlotKindDense v) {
    switch (v) {
        case SlotKindDense::Trigger: return "Trigger";
        case SlotKindDense::Retired: return "Retired";
        case SlotKindDense::Unreliable: return "Unreliable";
        case SlotKindDense::Ready: return "Ready";
        case SlotKindDense::Draining: return "Draining";
        case SlotKindDense::Dirty: return "Dirty";
        case SlotKindDense::Active: return "Active";
        case SlotKindDense::Evicted: return "Evicted";
        case SlotKindDense::Pending: return "Pending";
        case SlotKindDense::Locked: return "Locked";
        case SlotKindDense::Faded: return "Faded";
        case SlotKindDense::Open: return "Open";
    }
    return "?";
}

inline uint32_t hashChunkMixStable(const void* data, size_t n, uint32_t seed = 0x809B2F76u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xEBF864EBu; k = (k << 15) | (k >> 17); k *= 0x8E7E4AB9u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xDFD849A2u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xEBF864EBu; t = (t << 15) | (t >> 17); t *= 0x8E7E4AB9u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class TokenMode : uint16_t {
    Resolved = 0,
    Acked = 1,
    Streaming = 2,
    Queued = 6,
    Idle = 4,
    Culled = 5,
    Active = 12,
    Unique = 7,
    Reliable = 32,
    Clean = 9,
    Ordered = 20,
    Evicted = 11,
    Occluded = 48,
    Awake = 26,
    Resident = 14,
    Lost = 15,
    Ready = 16,
    Dirty = 17,
    Dynamic = 72
};
inline const char* toString(TokenMode v) {
    switch (v) {
        case TokenMode::Resolved: return "Resolved";
        case TokenMode::Acked: return "Acked";
        case TokenMode::Streaming: return "Streaming";
        case TokenMode::Queued: return "Queued";
        case TokenMode::Idle: return "Idle";
        case TokenMode::Culled: return "Culled";
        case TokenMode::Active: return "Active";
        case TokenMode::Unique: return "Unique";
        case TokenMode::Reliable: return "Reliable";
        case TokenMode::Clean: return "Clean";
        case TokenMode::Ordered: return "Ordered";
        case TokenMode::Evicted: return "Evicted";
        case TokenMode::Occluded: return "Occluded";
        case TokenMode::Awake: return "Awake";
        case TokenMode::Resident: return "Resident";
        case TokenMode::Lost: return "Lost";
        case TokenMode::Ready: return "Ready";
        case TokenMode::Dirty: return "Dirty";
        case TokenMode::Dynamic: return "Dynamic";
    }
    return "?";
}

} // namespace ath::render
