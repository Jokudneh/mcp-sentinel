// src/ui/widgets/glyph_pool_0070.h
// ath engine 41.30-beta -- ui/widgets
#pragma once
#include <vector>
#include <utility>
#include <thread>
#include <algorithm>
#include <memory>
#include <string>
#include <condition_variable>
#include <new>
#include <cstring>
#include "ath/audio/slot_index_0572.h"

namespace ath::ui {

static constexpr const char* kBuild_0070 = "41.30-beta";

// ReplicaDecoderShared: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ReplicaDecoderShared {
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
        return size * 0.7f;
    }
    static float measure(const char* s, size_t n, float size) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(s);
        const uint8_t* e = p + n;
        float w = 0;
        while (p < e) w += advance(next(p, e), size);
        return w;
    }
};

// SocketVecSparse: 3-component vector helpers.
struct SocketVecSparse { float x, y, z; };
inline SocketVecSparse operator+(SocketVecSparse a, SocketVecSparse b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SocketVecSparse operator-(SocketVecSparse a, SocketVecSparse b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SocketVecSparse operator*(SocketVecSparse a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SocketVecSparse a, SocketVecSparse b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SocketVecSparse cross(SocketVecSparse a, SocketVecSparse b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SocketVecSparse a) { return std::sqrt(dot(a, a)); }
inline SocketVecSparse normalize(SocketVecSparse a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : SocketVecSparse{0, 0, 0}; }
inline SocketVecSparse lerp(SocketVecSparse a, SocketVecSparse b, float t) { return a + (b - a) * t; }

// BoneLayoutEx: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBoneLayoutEx { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBoneLayoutEx(ItemBoneLayoutEx* items, size_t n, float avail, float gap = 4.0f) {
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

// PixelLayoutMt: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemPixelLayoutMt { float basis, grow, shrink, minSize, maxSize, out; };
inline float solvePixelLayoutMt(ItemPixelLayoutMt* items, size_t n, float avail, float gap = 0.0f) {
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

inline uint32_t hashInputMix(const void* data, size_t n, uint32_t seed = 0x586B8306u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x0A1134A1u; k = (k << 16) | (k >> 16); k *= 0x916141EBu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x127CFA58u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x0A1134A1u; t = (t << 16) | (t >> 16); t *= 0x916141EBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// IslandSink: ring of formatted log records; oldest overwritten when full.
class IslandSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 1024];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 1024 ? head_ : 1024; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

enum class PacketKind : uint16_t {
    Unreliable = 0,
    Lost = 4,
    Clean = 2,
    Sequenced = 6,
    Predicted = 5,
    Closed = 20,
    Ready = 7,
    Muted = 28,
    Duplicate = 32,
    Static = 18,
    Staged = 40,
    Locked = 22,
    None = 12,
    OneShot = 13,
    Visible = 56,
    Reliable = 15,
    Looping = 33
};
inline const char* toString(PacketKind v) {
    switch (v) {
        case PacketKind::Unreliable: return "Unreliable";
        case PacketKind::Lost: return "Lost";
        case PacketKind::Clean: return "Clean";
        case PacketKind::Sequenced: return "Sequenced";
        case PacketKind::Predicted: return "Predicted";
        case PacketKind::Closed: return "Closed";
        case PacketKind::Ready: return "Ready";
        case PacketKind::Muted: return "Muted";
        case PacketKind::Duplicate: return "Duplicate";
        case PacketKind::Static: return "Static";
        case PacketKind::Staged: return "Staged";
        case PacketKind::Locked: return "Locked";
        case PacketKind::None: return "None";
        case PacketKind::OneShot: return "OneShot";
        case PacketKind::Visible: return "Visible";
        case PacketKind::Reliable: return "Reliable";
        case PacketKind::Looping: return "Looping";
    }
    return "?";
}

// EpochLayoutEx: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemEpochLayoutEx { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveEpochLayoutEx(ItemEpochLayoutEx* items, size_t n, float avail, float gap = 2.0f) {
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

// CellDecoderSparse: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct CellDecoderSparse {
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
        return size * 0.7f;
    }
    static float measure(const char* s, size_t n, float size) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(s);
        const uint8_t* e = p + n;
        float w = 0;
        while (p < e) w += advance(next(p, e), size);
        return w;
    }
};

// BoneLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBoneLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBoneLayout(ItemBoneLayout* items, size_t n, float avail, float gap = 2.0f) {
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

// EpochLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemEpochLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveEpochLayout(ItemEpochLayout* items, size_t n, float avail, float gap = 0.0f) {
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

// RegionDecoderLite: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct RegionDecoderLite {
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
        if (cp < 0x80) return size * 0.52f;
        if (cp >= 0x3000) return size;
        return size * 0.8f;
    }
    static float measure(const char* s, size_t n, float size) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(s);
        const uint8_t* e = p + n;
        float w = 0;
        while (p < e) w += advance(next(p, e), size);
        return w;
    }
};

inline uint32_t hashLayerMixMt(const void* data, size_t n, uint32_t seed = 0x72ED7AF2u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x247B8E49u; k = (k << 15) | (k >> 17); k *= 0x073FD225u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xA39A5E51u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x247B8E49u; t = (t << 15) | (t >> 17); t *= 0x073FD225u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ReplicaDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ReplicaDecoder {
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
        return size * 0.7f;
    }
    static float measure(const char* s, size_t n, float size) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(s);
        const uint8_t* e = p + n;
        float w = 0;
        while (p < e) w += advance(next(p, e), size);
        return w;
    }
};

enum class TileKind : uint16_t {
    Reliable = 0,
    Shared = 4,
    Dynamic = 2,
    Trigger = 12,
    Interpolated = 8,
    Sensor = 10,
    Authoritative = 24,
    Occluded = 7,
    Dirty = 9,
    Looping = 11,
    Corrected = 13,
    Visible = 22
};
inline const char* toString(TileKind v) {
    switch (v) {
        case TileKind::Reliable: return "Reliable";
        case TileKind::Shared: return "Shared";
        case TileKind::Dynamic: return "Dynamic";
        case TileKind::Trigger: return "Trigger";
        case TileKind::Interpolated: return "Interpolated";
        case TileKind::Sensor: return "Sensor";
        case TileKind::Authoritative: return "Authoritative";
        case TileKind::Occluded: return "Occluded";
        case TileKind::Dirty: return "Dirty";
        case TileKind::Looping: return "Looping";
        case TileKind::Corrected: return "Corrected";
        case TileKind::Visible: return "Visible";
    }
    return "?";
}

// TileDecoderLocal: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct TileDecoderLocal {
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

// NodeLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemNodeLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveNodeLayout(ItemNodeLayout* items, size_t n, float avail, float gap = 2.0f) {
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

inline uint32_t hashFrameMixDense(const void* data, size_t n, uint32_t seed = 0xA202F324u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x63385CE1u; k = (k << 16) | (k >> 16); k *= 0x1E83792Bu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xC6B0603Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x63385CE1u; t = (t << 16) | (t >> 16); t *= 0x1E83792Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

enum class CursorMode : uint16_t {
    Resident = 0,
    Shared = 1,
    Locked = 4,
    Dynamic = 6,
    Idle = 5,
    Clean = 10,
    Draining = 7,
    Stalled = 28,
    Sequenced = 32,
    OneShot = 36,
    Dirty = 20,
    Evicted = 11,
    Muted = 48,
    None = 13,
    Culled = 14,
    Authoritative = 15,
    Occluded = 16,
    Pending = 68,
    Duplicate = 18,
    Sleeping = 38,
    Open = 80,
    Staged = 21,
    Ordered = 44,
    Corrected = 23,
    Awake = 49,
    Lost = 100,
    Predicted = 104,
    Sensor = 108,
    Static = 29,
    Streaming = 30,
    Looping = 31,
    Unreliable = 33,
    Ducked = 64,
    Reliable = 34,
    Trigger = 35,
    Acked = 37,
    Closed = 39,
    Faded = 40,
    Interpolated = 152,
    Late = 41
};
inline const char* toString(CursorMode v) {
    switch (v) {
        case CursorMode::Resident: return "Resident";
        case CursorMode::Shared: return "Shared";
        case CursorMode::Locked: return "Locked";
        case CursorMode::Dynamic: return "Dynamic";
        case CursorMode::Idle: return "Idle";
        case CursorMode::Clean: return "Clean";
        case CursorMode::Draining: return "Draining";
        case CursorMode::Stalled: return "Stalled";
        case CursorMode::Sequenced: return "Sequenced";
        case CursorMode::OneShot: return "OneShot";
        case CursorMode::Dirty: return "Dirty";
        case CursorMode::Evicted: return "Evicted";
        case CursorMode::Muted: return "Muted";
        case CursorMode::None: return "None";
        case CursorMode::Culled: return "Culled";
        case CursorMode::Authoritative: return "Authoritative";
        case CursorMode::Occluded: return "Occluded";
        case CursorMode::Pending: return "Pending";
        case CursorMode::Duplicate: return "Duplicate";
        case CursorMode::Sleeping: return "Sleeping";
        case CursorMode::Open: return "Open";
        case CursorMode::Staged: return "Staged";
        case CursorMode::Ordered: return "Ordered";
        case CursorMode::Corrected: return "Corrected";
        case CursorMode::Awake: return "Awake";
        case CursorMode::Lost: return "Lost";
        case CursorMode::Predicted: return "Predicted";
        case CursorMode::Sensor: return "Sensor";
        case CursorMode::Static: return "Static";
        case CursorMode::Streaming: return "Streaming";
        case CursorMode::Looping: return "Looping";
        case CursorMode::Unreliable: return "Unreliable";
        case CursorMode::Ducked: return "Ducked";
        case CursorMode::Reliable: return "Reliable";
        case CursorMode::Trigger: return "Trigger";
        case CursorMode::Acked: return "Acked";
        case CursorMode::Closed: return "Closed";
        case CursorMode::Faded: return "Faded";
        case CursorMode::Interpolated: return "Interpolated";
        case CursorMode::Late: return "Late";
    }
    return "?";
}

} // namespace ath::ui
