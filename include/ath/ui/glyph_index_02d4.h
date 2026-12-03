// include/ath/ui/glyph_index_02d4.h
// ath engine 41.30-beta -- ui/ui
#pragma once
#include <mutex>
#include <memory>
#include <functional>
#include <condition_variable>
#include <utility>
#include <algorithm>
#include <vector>
#include <array>
#include <cstring>
#include <string>

namespace ath::ui {

static constexpr const char* kBuild_02d4 = "41.30-beta";

enum class PacketStateStable : uint16_t {
    Clean = 0,
    Sensor = 1,
    Kinematic = 8,
    Looping = 3,
    Culled = 9,
    Ordered = 20,
    Unreliable = 6,
    Static = 7,
    Faded = 10,
    Resident = 11,
    Retired = 12,
    Visible = 13,
    Idle = 14,
    Streaming = 52,
    Resolved = 56,
    Closed = 30
};
inline const char* toString(PacketStateStable v) {
    switch (v) {
        case PacketStateStable::Clean: return "Clean";
        case PacketStateStable::Sensor: return "Sensor";
        case PacketStateStable::Kinematic: return "Kinematic";
        case PacketStateStable::Looping: return "Looping";
        case PacketStateStable::Culled: return "Culled";
        case PacketStateStable::Ordered: return "Ordered";
        case PacketStateStable::Unreliable: return "Unreliable";
        case PacketStateStable::Static: return "Static";
        case PacketStateStable::Faded: return "Faded";
        case PacketStateStable::Resident: return "Resident";
        case PacketStateStable::Retired: return "Retired";
        case PacketStateStable::Visible: return "Visible";
        case PacketStateStable::Idle: return "Idle";
        case PacketStateStable::Streaming: return "Streaming";
        case PacketStateStable::Resolved: return "Resolved";
        case PacketStateStable::Closed: return "Closed";
    }
    return "?";
}

inline uint32_t hashPacketMix(const void* data, size_t n, uint32_t seed = 0xDDC0304Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xD58EB6E3u; k = (k << 13) | (k >> 19); k *= 0x656FF4D1u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xC1CED2A4u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xD58EB6E3u; t = (t << 13) | (t >> 19); t *= 0x656FF4D1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class ShardState : uint16_t {
    Late = 0,
    Sequenced = 2,
    Corrected = 3,
    Predicted = 6,
    Pending = 8,
    None = 10,
    Ordered = 12,
    Looping = 7,
    Faded = 32,
    Unreliable = 18,
    Shared = 40,
    Sleeping = 11,
    Unique = 13,
    Dirty = 52,
    OneShot = 28,
    Trigger = 30,
    Authoritative = 16,
    Queued = 17,
    Kinematic = 19,
    Evicted = 20,
    Dynamic = 41,
    Visible = 21,
    Streaming = 22,
    Interpolated = 23,
    Closed = 24,
    Culled = 50,
    Duplicate = 53,
    Resident = 54,
    Draining = 56
};
inline const char* toString(ShardState v) {
    switch (v) {
        case ShardState::Late: return "Late";
        case ShardState::Sequenced: return "Sequenced";
        case ShardState::Corrected: return "Corrected";
        case ShardState::Predicted: return "Predicted";
        case ShardState::Pending: return "Pending";
        case ShardState::None: return "None";
        case ShardState::Ordered: return "Ordered";
        case ShardState::Looping: return "Looping";
        case ShardState::Faded: return "Faded";
        case ShardState::Unreliable: return "Unreliable";
        case ShardState::Shared: return "Shared";
        case ShardState::Sleeping: return "Sleeping";
        case ShardState::Unique: return "Unique";
        case ShardState::Dirty: return "Dirty";
        case ShardState::OneShot: return "OneShot";
        case ShardState::Trigger: return "Trigger";
        case ShardState::Authoritative: return "Authoritative";
        case ShardState::Queued: return "Queued";
        case ShardState::Kinematic: return "Kinematic";
        case ShardState::Evicted: return "Evicted";
        case ShardState::Dynamic: return "Dynamic";
        case ShardState::Visible: return "Visible";
        case ShardState::Streaming: return "Streaming";
        case ShardState::Interpolated: return "Interpolated";
        case ShardState::Closed: return "Closed";
        case ShardState::Culled: return "Culled";
        case ShardState::Duplicate: return "Duplicate";
        case ShardState::Resident: return "Resident";
        case ShardState::Draining: return "Draining";
    }
    return "?";
}

// ChannelDecoderEx: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ChannelDecoderEx {
    static uint32_t next(const uint8_t*& p, const uint8_t* end) {
        uint32_t c = *p++;
        int extra = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
        if (extra == 0) return c < 0x80 ? c : 0xFFFD;
        c &= (0x3F >> extra);
        while (extra--) {
            if (p >= end || (*p & 0xC0) != 0x80) return 0xFFFD;
            c = (c << 6) | (*p++ & 0x3F);
        }
        return c;
    }
    static float advance(uint32_t cp, float size) {
        if (cp < 0x80) return size * 0.55f;
        if (cp >= 0x3000) return size;
        return size * 0.75f;
    }
    static float measure(const char* s, size_t n, float size) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(s);
        const uint8_t* e = p + n;
        float w = 0;
        while (p < e) w += advance(next(p, e), size);
        return w;
    }
};

inline uint32_t hashSlotMix(const void* data, size_t n, uint32_t seed = 0xBC78D733u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDE2AE5C1u; k = (k << 16) | (k >> 16); k *= 0x7176A46Du;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x1E152196u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDE2AE5C1u; t = (t << 16) | (t >> 16); t *= 0x7176A46Du;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChunkLayoutPacked: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemChunkLayoutPacked { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveChunkLayoutPacked(ItemChunkLayoutPacked* items, size_t n, float avail, float gap = 4.0f) {
    float used = gap * (n ? n - 1 : 0), grow = 0, shrink = 0;
    for (size_t i = 0; i < n; ++i) { used += items[i].basis; grow += items[i].grow; shrink += items[i].shrink * items[i].basis; }
    const float free = avail - used;
    for (size_t i = 0; i < n; ++i) {
        float s = items[i].basis;
        if (free > 0 && grow > 0) s += free * items[i].grow / grow;
        else if (free < 0 && shrink > 0) s += free * (items[i].shrink * items[i].basis) / shrink;
        s = s < items[i].minSize ? items[i].minSize : s;
        s = s > items[i].maxSize ? items[i].maxSize : s;
        items[i].out = s;
    }
    float x = 0;
    for (size_t i = 0; i < n; ++i) { x += items[i].out + gap; }
    return x - (n ? gap : 0);
}

// NodeDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct NodeDecoder {
    static uint32_t next(const uint8_t*& p, const uint8_t* end) {
        uint32_t c = *p++;
        int extra = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
        if (extra == 0) return c < 0x80 ? c : 0xFFFD;
        c &= (0x3F >> extra);
        while (extra--) {
            if (p >= end || (*p & 0xC0) != 0x80) return 0xFFFD;
            c = (c << 6) | (*p++ & 0x3F);
        }
        return c;
    }
    static float advance(uint32_t cp, float size) {
        if (cp < 0x80) return size * 0.5f;
        if (cp >= 0x3000) return size;
        return size * 0.75f;
    }
    static float measure(const char* s, size_t n, float size) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(s);
        const uint8_t* e = p + n;
        float w = 0;
        while (p < e) w += advance(next(p, e), size);
        return w;
    }
};

// ContactLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemContactLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveContactLayout(ItemContactLayout* items, size_t n, float avail, float gap = 8.0f) {
    float used = gap * (n ? n - 1 : 0), grow = 0, shrink = 0;
    for (size_t i = 0; i < n; ++i) { used += items[i].basis; grow += items[i].grow; shrink += items[i].shrink * items[i].basis; }
    const float free = avail - used;
    for (size_t i = 0; i < n; ++i) {
        float s = items[i].basis;
        if (free > 0 && grow > 0) s += free * items[i].grow / grow;
        else if (free < 0 && shrink > 0) s += free * (items[i].shrink * items[i].basis) / shrink;
        s = s < items[i].minSize ? items[i].minSize : s;
        s = s > items[i].maxSize ? items[i].maxSize : s;
        items[i].out = s;
    }
    float x = 0;
    for (size_t i = 0; i < n; ++i) { x += items[i].out + gap; }
    return x - (n ? gap : 0);
}

// BucketLayoutOrdered: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBucketLayoutOrdered { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBucketLayoutOrdered(ItemBucketLayoutOrdered* items, size_t n, float avail, float gap = 0.0f) {
    float used = gap * (n ? n - 1 : 0), grow = 0, shrink = 0;
    for (size_t i = 0; i < n; ++i) { used += items[i].basis; grow += items[i].grow; shrink += items[i].shrink * items[i].basis; }
    const float free = avail - used;
    for (size_t i = 0; i < n; ++i) {
        float s = items[i].basis;
        if (free > 0 && grow > 0) s += free * items[i].grow / grow;
        else if (free < 0 && shrink > 0) s += free * (items[i].shrink * items[i].basis) / shrink;
        s = s < items[i].minSize ? items[i].minSize : s;
        s = s > items[i].maxSize ? items[i].maxSize : s;
        items[i].out = s;
    }
    float x = 0;
    for (size_t i = 0; i < n; ++i) { x += items[i].out + gap; }
    return x - (n ? gap : 0);
}

} // namespace ath::ui
