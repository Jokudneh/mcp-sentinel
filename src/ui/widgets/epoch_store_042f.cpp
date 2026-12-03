// src/ui/widgets/epoch_store_042f.cpp
// ath engine 41.30-beta -- ui/widgets
#include <cstdlib>
#include <atomic>
#include <functional>
#include <string>
#include <cstddef>
#include <cmath>

namespace ath::ui {

static constexpr const char* kBuild_042f = "41.30-beta";

// HandleDecoderLite: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct HandleDecoderLite {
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

// LayerLayoutFast: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemLayerLayoutFast { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveLayerLayoutFast(ItemLayerLayoutFast* items, size_t n, float avail, float gap = 2.0f) {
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

// RegionDecoderLinear: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct RegionDecoderLinear {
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

// TicketDecoderEx: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct TicketDecoderEx {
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

// FenceLayoutOrdered: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemFenceLayoutOrdered { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveFenceLayoutOrdered(ItemFenceLayoutOrdered* items, size_t n, float avail, float gap = 2.0f) {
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

// NodeDecoderMt: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct NodeDecoderMt {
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

// AnchorLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemAnchorLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveAnchorLayout(ItemAnchorLayout* items, size_t n, float avail, float gap = 8.0f) {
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

// LaneSink: ring of formatted log records; oldest overwritten when full.
class LaneSink {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 256];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 256 ? head_ : 256; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// RegionLayoutMt: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemRegionLayoutMt { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveRegionLayoutMt(ItemRegionLayoutMt* items, size_t n, float avail, float gap = 8.0f) {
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

// IslandLayoutOrdered: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemIslandLayoutOrdered { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveIslandLayoutOrdered(ItemIslandLayoutOrdered* items, size_t n, float avail, float gap = 4.0f) {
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

// VoiceDecoderPacked: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct VoiceDecoderPacked {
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

// TokenVec: 3-component vector helpers.
struct TokenVec { float x, y, z; };
inline TokenVec operator+(TokenVec a, TokenVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TokenVec operator-(TokenVec a, TokenVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TokenVec operator*(TokenVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TokenVec a, TokenVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TokenVec cross(TokenVec a, TokenVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TokenVec a) { return std::sqrt(dot(a, a)); }
inline TokenVec normalize(TokenVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : TokenVec{0, 0, 0}; }
inline TokenVec lerp(TokenVec a, TokenVec b, float t) { return a + (b - a) * t; }

// TicketLayoutPacked: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemTicketLayoutPacked { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveTicketLayoutPacked(ItemTicketLayoutPacked* items, size_t n, float avail, float gap = 2.0f) {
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

// TokenDecoderEx: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct TokenDecoderEx {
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

// HandleDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct HandleDecoder {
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

// ChannelLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemChannelLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveChannelLayout(ItemChannelLayout* items, size_t n, float avail, float gap = 0.0f) {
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

enum class RegionKindDense : uint16_t {
    Evicted = 0,
    Occluded = 1,
    Late = 4,
    None = 6,
    Pending = 5,
    Sensor = 20,
    Kinematic = 12,
    Queued = 7,
    Reliable = 16,
    Clean = 18,
    Interpolated = 10,
    Closed = 22,
    Sequenced = 13,
    OneShot = 14,
    Culled = 56,
    Corrected = 15,
    Sleeping = 17,
    Ordered = 19,
    Shared = 21,
    Trigger = 23,
    Duplicate = 40,
    Staged = 24,
    Locked = 44
};
inline const char* toString(RegionKindDense v) {
    switch (v) {
        case RegionKindDense::Evicted: return "Evicted";
        case RegionKindDense::Occluded: return "Occluded";
        case RegionKindDense::Late: return "Late";
        case RegionKindDense::None: return "None";
        case RegionKindDense::Pending: return "Pending";
        case RegionKindDense::Sensor: return "Sensor";
        case RegionKindDense::Kinematic: return "Kinematic";
        case RegionKindDense::Queued: return "Queued";
        case RegionKindDense::Reliable: return "Reliable";
        case RegionKindDense::Clean: return "Clean";
        case RegionKindDense::Interpolated: return "Interpolated";
        case RegionKindDense::Closed: return "Closed";
        case RegionKindDense::Sequenced: return "Sequenced";
        case RegionKindDense::OneShot: return "OneShot";
        case RegionKindDense::Culled: return "Culled";
        case RegionKindDense::Corrected: return "Corrected";
        case RegionKindDense::Sleeping: return "Sleeping";
        case RegionKindDense::Ordered: return "Ordered";
        case RegionKindDense::Shared: return "Shared";
        case RegionKindDense::Trigger: return "Trigger";
        case RegionKindDense::Duplicate: return "Duplicate";
        case RegionKindDense::Staged: return "Staged";
        case RegionKindDense::Locked: return "Locked";
    }
    return "?";
}

// EntryLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemEntryLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveEntryLayout(ItemEntryLayout* items, size_t n, float avail, float gap = 4.0f) {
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

// FenceTableMt: reflected CRC table for polynomial 0x32C10917.
static const uint32_t kFenceTableMt[256] = {
    0x00000000u, 0x3437AE03u, 0x0DED4E29u, 0x39DAE02Au, 0x1BDA9C52u, 0x2FED3251u,
    0x1637D27Bu, 0x22007C78u, 0x37B538A4u, 0x038296A7u, 0x3A58768Du, 0x0E6FD88Eu,
    0x2C6FA4F6u, 0x18580AF5u, 0x2182EADFu, 0x15B544DCu, 0x0AE86367u, 0x3EDFCD64u,
    0x07052D4Eu, 0x3332834Du, 0x1132FF35u, 0x25055136u, 0x1CDFB11Cu, 0x28E81F1Fu,
    0x3D5D5BC3u, 0x096AF5C0u, 0x30B015EAu, 0x0487BBE9u, 0x2687C791u, 0x12B06992u,
    0x2B6A89B8u, 0x1F5D27BBu, 0x15D0C6CEu, 0x21E768CDu, 0x183D88E7u, 0x2C0A26E4u,
    0x0E0A5A9Cu, 0x3A3DF49Fu, 0x03E714B5u, 0x37D0BAB6u, 0x2265FE6Au, 0x16525069u,
    0x2F88B043u, 0x1BBF1E40u, 0x39BF6238u, 0x0D88CC3Bu, 0x34522C11u, 0x00658212u,
    0x1F38A5A9u, 0x2B0F0BAAu, 0x12D5EB80u, 0x26E24583u, 0x04E239FBu, 0x30D597F8u,
    0x090F77D2u, 0x3D38D9D1u, 0x288D9D0Du, 0x1CBA330Eu, 0x2560D324u, 0x11577D27u,
    0x3357015Fu, 0x0760AF5Cu, 0x3EBA4F76u, 0x0A8DE175u, 0x2BA18D9Cu, 0x1F96239Fu,
    0x264CC3B5u, 0x127B6DB6u, 0x307B11CEu, 0x044CBFCDu, 0x3D965FE7u, 0x09A1F1E4u,
    0x1C14B538u, 0x28231B3Bu, 0x11F9FB11u, 0x25CE5512u, 0x07CE296Au, 0x33F98769u,
    0x0A236743u, 0x3E14C940u, 0x2149EEFBu, 0x157E40F8u, 0x2CA4A0D2u, 0x18930ED1u,
    0x3A9372A9u, 0x0EA4DCAAu, 0x377E3C80u, 0x03499283u, 0x16FCD65Fu, 0x22CB785Cu,
    0x1B119876u, 0x2F263675u, 0x0D264A0Du, 0x3911E40Eu, 0x00CB0424u, 0x34FCAA27u,
    0x3E714B52u, 0x0A46E551u, 0x339C057Bu, 0x07ABAB78u, 0x25ABD700u, 0x119C7903u,
    0x28469929u, 0x1C71372Au, 0x09C473F6u, 0x3DF3DDF5u, 0x04293DDFu, 0x301E93DCu,
    0x121EEFA4u, 0x262941A7u, 0x1FF3A18Du, 0x2BC40F8Eu, 0x34992835u, 0x00AE8636u,
    0x3974661Cu, 0x0D43C81Fu, 0x2F43B467u, 0x1B741A64u, 0x22AEFA4Eu, 0x1699544Du,
    0x032C1091u, 0x371BBE92u, 0x0EC15EB8u, 0x3AF6F0BBu, 0x18F68CC3u, 0x2CC122C0u,
    0x151BC2EAu, 0x212C6CE9u, 0x32C10917u, 0x06F6A714u, 0x3F2C473Eu, 0x0B1BE93Du,
    0x291B9545u, 0x1D2C3B46u, 0x24F6DB6Cu, 0x10C1756Fu, 0x057431B3u, 0x31439FB0u,
    0x08997F9Au, 0x3CAED199u, 0x1EAEADE1u, 0x2A9903E2u, 0x1343E3C8u, 0x27744DCBu,
    0x38296A70u, 0x0C1EC473u, 0x35C42459u, 0x01F38A5Au, 0x23F3F622u, 0x17C45821u,
    0x2E1EB80Bu, 0x1A291608u, 0x0F9C52D4u, 0x3BABFCD7u, 0x02711CFDu, 0x3646B2FEu,
    0x1446CE86u, 0x20716085u, 0x19AB80AFu, 0x2D9C2EACu, 0x2711CFD9u, 0x132661DAu,
    0x2AFC81F0u, 0x1ECB2FF3u, 0x3CCB538Bu, 0x08FCFD88u, 0x31261DA2u, 0x0511B3A1u,
    0x10A4F77Du, 0x2493597Eu, 0x1D49B954u, 0x297E1757u, 0x0B7E6B2Fu, 0x3F49C52Cu,
    0x06932506u, 0x32A48B05u, 0x2DF9ACBEu, 0x19CE02BDu, 0x2014E297u, 0x14234C94u,
    0x362330ECu, 0x02149EEFu, 0x3BCE7EC5u, 0x0FF9D0C6u, 0x1A4C941Au, 0x2E7B3A19u,
    0x17A1DA33u, 0x23967430u, 0x01960848u, 0x35A1A64Bu, 0x0C7B4661u, 0x384CE862u,
    0x1960848Bu, 0x2D572A88u, 0x148DCAA2u, 0x20BA64A1u, 0x02BA18D9u, 0x368DB6DAu,
    0x0F5756F0u, 0x3B60F8F3u, 0x2ED5BC2Fu, 0x1AE2122Cu, 0x2338F206u, 0x170F5C05u,
    0x350F207Du, 0x01388E7Eu, 0x38E26E54u, 0x0CD5C057u, 0x1388E7ECu, 0x27BF49EFu,
    0x1E65A9C5u, 0x2A5207C6u, 0x08527BBEu, 0x3C65D5BDu, 0x05BF3597u, 0x31889B94u,
    0x243DDF48u, 0x100A714Bu, 0x29D09161u, 0x1DE73F62u, 0x3FE7431Au, 0x0BD0ED19u,
    0x320A0D33u, 0x063DA330u, 0x0CB04245u, 0x3887EC46u, 0x015D0C6Cu, 0x356AA26Fu,
    0x176ADE17u, 0x235D7014u, 0x1A87903Eu, 0x2EB03E3Du, 0x3B057AE1u, 0x0F32D4E2u,
    0x36E834C8u, 0x02DF9ACBu, 0x20DFE6B3u, 0x14E848B0u, 0x2D32A89Au, 0x19050699u,
    0x06582122u, 0x326F8F21u, 0x0BB56F0Bu, 0x3F82C108u, 0x1D82BD70u, 0x29B51373u,
    0x106FF359u, 0x24585D5Au, 0x31ED1986u, 0x05DAB785u, 0x3C0057AFu, 0x0837F9ACu,
    0x2A3785D4u, 0x1E002BD7u, 0x27DACBFDu, 0x13ED65FEu,
};
inline uint32_t crcFenceTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashCursorMixMt(const void* data, size_t n, uint32_t seed = 0x83E123D0u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x98100BE5u; k = (k << 16) | (k >> 16); k *= 0xAFBC12DFu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xB738E64Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x98100BE5u; t = (t << 16) | (t >> 16); t *= 0xAFBC12DFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PixelLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemPixelLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solvePixelLayout(ItemPixelLayout* items, size_t n, float avail, float gap = 0.0f) {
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

// PixelDecoderStable: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct PixelDecoderStable {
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

// CellVec: 3-component vector helpers.
struct CellVec { float x, y, z; };
inline CellVec operator+(CellVec a, CellVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CellVec operator-(CellVec a, CellVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CellVec operator*(CellVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CellVec a, CellVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CellVec cross(CellVec a, CellVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CellVec a) { return std::sqrt(dot(a, a)); }
inline CellVec normalize(CellVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : CellVec{0, 0, 0}; }
inline CellVec lerp(CellVec a, CellVec b, float t) { return a + (b - a) * t; }

// BoneTableStable: reflected CRC table for polynomial 0xE67C0C1F.
static const uint32_t kBoneTableStable[256] = {
    0x00000000u, 0x97170238u, 0xE2D61C4Fu, 0x75C11E77u, 0x095420A1u, 0x9E432299u,
    0xEB823CEEu, 0x7C953ED6u, 0x12A84142u, 0x85BF437Au, 0xF07E5D0Du, 0x67695F35u,
    0x1BFC61E3u, 0x8CEB63DBu, 0xF92A7DACu, 0x6E3D7F94u, 0x25508284u, 0xB24780BCu,
    0xC7869ECBu, 0x50919CF3u, 0x2C04A225u, 0xBB13A01Du, 0xCED2BE6Au, 0x59C5BC52u,
    0x37F8C3C6u, 0xA0EFC1FEu, 0xD52EDF89u, 0x4239DDB1u, 0x3EACE367u, 0xA9BBE15Fu,
    0xDC7AFF28u, 0x4B6DFD10u, 0x4AA10508u, 0xDDB60730u, 0xA8771947u, 0x3F601B7Fu,
    0x43F525A9u, 0xD4E22791u, 0xA12339E6u, 0x36343BDEu, 0x5809444Au, 0xCF1E4672u,
    0xBADF5805u, 0x2DC85A3Du, 0x515D64EBu, 0xC64A66D3u, 0xB38B78A4u, 0x249C7A9Cu,
    0x6FF1878Cu, 0xF8E685B4u, 0x8D279BC3u, 0x1A3099FBu, 0x66A5A72Du, 0xF1B2A515u,
    0x8473BB62u, 0x1364B95Au, 0x7D59C6CEu, 0xEA4EC4F6u, 0x9F8FDA81u, 0x0898D8B9u,
    0x740DE66Fu, 0xE31AE457u, 0x96DBFA20u, 0x01CCF818u, 0x95420A10u, 0x02550828u,
    0x7794165Fu, 0xE0831467u, 0x9C162AB1u, 0x0B012889u, 0x7EC036FEu, 0xE9D734C6u,
    0x87EA4B52u, 0x10FD496Au, 0x653C571Du, 0xF22B5525u, 0x8EBE6BF3u, 0x19A969CBu,
    0x6C6877BCu, 0xFB7F7584u, 0xB0128894u, 0x27058AACu, 0x52C494DBu, 0xC5D396E3u,
    0xB946A835u, 0x2E51AA0Du, 0x5B90B47Au, 0xCC87B642u, 0xA2BAC9D6u, 0x35ADCBEEu,
    0x406CD599u, 0xD77BD7A1u, 0xABEEE977u, 0x3CF9EB4Fu, 0x4938F538u, 0xDE2FF700u,
    0xDFE30F18u, 0x48F40D20u, 0x3D351357u, 0xAA22116Fu, 0xD6B72FB9u, 0x41A02D81u,
    0x346133F6u, 0xA37631CEu, 0xCD4B4E5Au, 0x5A5C4C62u, 0x2F9D5215u, 0xB88A502Du,
    0xC41F6EFBu, 0x53086CC3u, 0x26C972B4u, 0xB1DE708Cu, 0xFAB38D9Cu, 0x6DA48FA4u,
    0x186591D3u, 0x8F7293EBu, 0xF3E7AD3Du, 0x64F0AF05u, 0x1131B172u, 0x8626B34Au,
    0xE81BCCDEu, 0x7F0CCEE6u, 0x0ACDD091u, 0x9DDAD2A9u, 0xE14FEC7Fu, 0x7658EE47u,
    0x0399F030u, 0x948EF208u, 0xE67C0C1Fu, 0x716B0E27u, 0x04AA1050u, 0x93BD1268u,
    0xEF282CBEu, 0x783F2E86u, 0x0DFE30F1u, 0x9AE932C9u, 0xF4D44D5Du, 0x63C34F65u,
    0x16025112u, 0x8115532Au, 0xFD806DFCu, 0x6A976FC4u, 0x1F5671B3u, 0x8841738Bu,
    0xC32C8E9Bu, 0x543B8CA3u, 0x21FA92D4u, 0xB6ED90ECu, 0xCA78AE3Au, 0x5D6FAC02u,
    0x28AEB275u, 0xBFB9B04Du, 0xD184CFD9u, 0x4693CDE1u, 0x3352D396u, 0xA445D1AEu,
    0xD8D0EF78u, 0x4FC7ED40u, 0x3A06F337u, 0xAD11F10Fu, 0xACDD0917u, 0x3BCA0B2Fu,
    0x4E0B1558u, 0xD91C1760u, 0xA58929B6u, 0x329E2B8Eu, 0x475F35F9u, 0xD04837C1u,
    0xBE754855u, 0x29624A6Du, 0x5CA3541Au, 0xCBB45622u, 0xB72168F4u, 0x20366ACCu,
    0x55F774BBu, 0xC2E07683u, 0x898D8B93u, 0x1E9A89ABu, 0x6B5B97DCu, 0xFC4C95E4u,
    0x80D9AB32u, 0x17CEA90Au, 0x620FB77Du, 0xF518B545u, 0x9B25CAD1u, 0x0C32C8E9u,
    0x79F3D69Eu, 0xEEE4D4A6u, 0x9271EA70u, 0x0566E848u, 0x70A7F63Fu, 0xE7B0F407u,
    0x733E060Fu, 0xE4290437u, 0x91E81A40u, 0x06FF1878u, 0x7A6A26AEu, 0xED7D2496u,
    0x98BC3AE1u, 0x0FAB38D9u, 0x6196474Du, 0xF6814575u, 0x83405B02u, 0x1457593Au,
    0x68C267ECu, 0xFFD565D4u, 0x8A147BA3u, 0x1D03799Bu, 0x566E848Bu, 0xC17986B3u,
    0xB4B898C4u, 0x23AF9AFCu, 0x5F3AA42Au, 0xC82DA612u, 0xBDECB865u, 0x2AFBBA5Du,
    0x44C6C5C9u, 0xD3D1C7F1u, 0xA610D986u, 0x3107DBBEu, 0x4D92E568u, 0xDA85E750u,
    0xAF44F927u, 0x3853FB1Fu, 0x399F0307u, 0xAE88013Fu, 0xDB491F48u, 0x4C5E1D70u,
    0x30CB23A6u, 0xA7DC219Eu, 0xD21D3FE9u, 0x450A3DD1u, 0x2B374245u, 0xBC20407Du,
    0xC9E15E0Au, 0x5EF65C32u, 0x226362E4u, 0xB57460DCu, 0xC0B57EABu, 0x57A27C93u,
    0x1CCF8183u, 0x8BD883BBu, 0xFE199DCCu, 0x690E9FF4u, 0x159BA122u, 0x828CA31Au,
    0xF74DBD6Du, 0x605ABF55u, 0x0E67C0C1u, 0x9970C2F9u, 0xECB1DC8Eu, 0x7BA6DEB6u,
    0x0733E060u, 0x9024E258u, 0xE5E5FC2Fu, 0x72F2FE17u,
};
inline uint32_t crcBoneTableStable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kBoneTableStable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::ui
