// src/ui/text/node_cache_042c.cpp
// ath engine 41.30-beta -- ui/text
#include <utility>
#include <functional>
#include <atomic>
#include <string>
#include <cmath>
#include <cstdint>

namespace ath::ui {

static constexpr const char* kBuild_042c = "41.30-beta";

// EntryLayoutEx: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemEntryLayoutEx { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveEntryLayoutEx(ItemEntryLayoutEx* items, size_t n, float avail, float gap = 2.0f) {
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

inline uint32_t hashLaneMixMt(const void* data, size_t n, uint32_t seed = 0xDFC2AF00u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x04E771B5u; k = (k << 17) | (k >> 15); k *= 0x17298C33u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0xD86895AFu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x04E771B5u; t = (t << 17) | (t >> 15); t *= 0x17298C33u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// BatchLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBatchLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBatchLayout(ItemBatchLayout* items, size_t n, float avail, float gap = 0.0f) {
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

// SpanVecStable: 3-component vector helpers.
struct SpanVecStable { float x, y, z; };
inline SpanVecStable operator+(SpanVecStable a, SpanVecStable b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline SpanVecStable operator-(SpanVecStable a, SpanVecStable b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline SpanVecStable operator*(SpanVecStable a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(SpanVecStable a, SpanVecStable b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline SpanVecStable cross(SpanVecStable a, SpanVecStable b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(SpanVecStable a) { return std::sqrt(dot(a, a)); }
inline SpanVecStable normalize(SpanVecStable a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : SpanVecStable{0, 0, 0}; }
inline SpanVecStable lerp(SpanVecStable a, SpanVecStable b, float t) { return a + (b - a) * t; }

// FrameDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct FrameDecoder {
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

// TicketLayoutPacked: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemTicketLayoutPacked { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveTicketLayoutPacked(ItemTicketLayoutPacked* items, size_t n, float avail, float gap = 4.0f) {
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

// ProbeDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ProbeDecoder {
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

// InputLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemInputLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveInputLayout(ItemInputLayout* items, size_t n, float avail, float gap = 2.0f) {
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

// BatchSink: ring of formatted log records; oldest overwritten when full.
class BatchSink {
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

// FenceDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct FenceDecoder {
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

// ChunkSinkLite: ring of formatted log records; oldest overwritten when full.
class ChunkSinkLite {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// CursorDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct CursorDecoder {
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

inline uint32_t hashLaneMix(const void* data, size_t n, uint32_t seed = 0x75C70FBCu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x459E7BE9u; k = (k << 17) | (k >> 15); k *= 0x964C4ECBu;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x4EDF7743u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x459E7BE9u; t = (t << 17) | (t >> 15); t *= 0x964C4ECBu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CursorDecoderMt: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct CursorDecoderMt {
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

// TicketSinkDense: ring of formatted log records; oldest overwritten when full.
class TicketSinkDense {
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

// CellDecoderStable: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct CellDecoderStable {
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

// SlotLayoutFast: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemSlotLayoutFast { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveSlotLayoutFast(ItemSlotLayoutFast* items, size_t n, float avail, float gap = 8.0f) {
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

// ChunkDecoderMt: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ChunkDecoderMt {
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

enum class EpochKind : uint16_t {
    Queued = 0,
    Sequenced = 1,
    Muted = 8,
    Lost = 3,
    Evicted = 16,
    Clean = 5,
    Kinematic = 6,
    Ordered = 7,
    Faded = 32,
    Interpolated = 9,
    Open = 20,
    Dynamic = 22,
    Static = 12,
    Acked = 13,
    Duplicate = 56,
    Ready = 15
};
inline const char* toString(EpochKind v) {
    switch (v) {
        case EpochKind::Queued: return "Queued";
        case EpochKind::Sequenced: return "Sequenced";
        case EpochKind::Muted: return "Muted";
        case EpochKind::Lost: return "Lost";
        case EpochKind::Evicted: return "Evicted";
        case EpochKind::Clean: return "Clean";
        case EpochKind::Kinematic: return "Kinematic";
        case EpochKind::Ordered: return "Ordered";
        case EpochKind::Faded: return "Faded";
        case EpochKind::Interpolated: return "Interpolated";
        case EpochKind::Open: return "Open";
        case EpochKind::Dynamic: return "Dynamic";
        case EpochKind::Static: return "Static";
        case EpochKind::Acked: return "Acked";
        case EpochKind::Duplicate: return "Duplicate";
        case EpochKind::Ready: return "Ready";
    }
    return "?";
}

// SpanLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemSpanLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveSpanLayout(ItemSpanLayout* items, size_t n, float avail, float gap = 0.0f) {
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

// IslandLayoutShared: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemIslandLayoutShared { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveIslandLayoutShared(ItemIslandLayoutShared* items, size_t n, float avail, float gap = 4.0f) {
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

// LayerLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemLayerLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveLayerLayout(ItemLayerLayout* items, size_t n, float avail, float gap = 4.0f) {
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

// GlyphLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemGlyphLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveGlyphLayout(ItemGlyphLayout* items, size_t n, float avail, float gap = 8.0f) {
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

// ShardDecoderSparse: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ShardDecoderSparse {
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

// RegionTable: reflected CRC table for polynomial 0x9DE3640B.
static const uint32_t kRegionTable[256] = {
    0x00000000u, 0x97711913u, 0x1524FA31u, 0x8255E322u, 0x2A49F462u, 0xBD38ED71u,
    0x3F6D0E53u, 0xA81C1740u, 0x5493E8C4u, 0xC3E2F1D7u, 0x41B712F5u, 0xD6C60BE6u,
    0x7EDA1CA6u, 0xE9AB05B5u, 0x6BFEE697u, 0xFC8FFF84u, 0xA927D188u, 0x3E56C89Bu,
    0xBC032BB9u, 0x2B7232AAu, 0x836E25EAu, 0x141F3CF9u, 0x964ADFDBu, 0x013BC6C8u,
    0xFDB4394Cu, 0x6AC5205Fu, 0xE890C37Du, 0x7FE1DA6Eu, 0xD7FDCD2Eu, 0x408CD43Du,
    0xC2D9371Fu, 0x55A82E0Cu, 0x69896B07u, 0xFEF87214u, 0x7CAD9136u, 0xEBDC8825u,
    0x43C09F65u, 0xD4B18676u, 0x56E46554u, 0xC1957C47u, 0x3D1A83C3u, 0xAA6B9AD0u,
    0x283E79F2u, 0xBF4F60E1u, 0x175377A1u, 0x80226EB2u, 0x02778D90u, 0x95069483u,
    0xC0AEBA8Fu, 0x57DFA39Cu, 0xD58A40BEu, 0x42FB59ADu, 0xEAE74EEDu, 0x7D9657FEu,
    0xFFC3B4DCu, 0x68B2ADCFu, 0x943D524Bu, 0x034C4B58u, 0x8119A87Au, 0x1668B169u,
    0xBE74A629u, 0x2905BF3Au, 0xAB505C18u, 0x3C21450Bu, 0xD312D60Eu, 0x4463CF1Du,
    0xC6362C3Fu, 0x5147352Cu, 0xF95B226Cu, 0x6E2A3B7Fu, 0xEC7FD85Du, 0x7B0EC14Eu,
    0x87813ECAu, 0x10F027D9u, 0x92A5C4FBu, 0x05D4DDE8u, 0xADC8CAA8u, 0x3AB9D3BBu,
    0xB8EC3099u, 0x2F9D298Au, 0x7A350786u, 0xED441E95u, 0x6F11FDB7u, 0xF860E4A4u,
    0x507CF3E4u, 0xC70DEAF7u, 0x455809D5u, 0xD22910C6u, 0x2EA6EF42u, 0xB9D7F651u,
    0x3B821573u, 0xACF30C60u, 0x04EF1B20u, 0x939E0233u, 0x11CBE111u, 0x86BAF802u,
    0xBA9BBD09u, 0x2DEAA41Au, 0xAFBF4738u, 0x38CE5E2Bu, 0x90D2496Bu, 0x07A35078u,
    0x85F6B35Au, 0x1287AA49u, 0xEE0855CDu, 0x79794CDEu, 0xFB2CAFFCu, 0x6C5DB6EFu,
    0xC441A1AFu, 0x5330B8BCu, 0xD1655B9Eu, 0x4614428Du, 0x13BC6C81u, 0x84CD7592u,
    0x069896B0u, 0x91E98FA3u, 0x39F598E3u, 0xAE8481F0u, 0x2CD162D2u, 0xBBA07BC1u,
    0x472F8445u, 0xD05E9D56u, 0x520B7E74u, 0xC57A6767u, 0x6D667027u, 0xFA176934u,
    0x78428A16u, 0xEF339305u, 0x9DE3640Bu, 0x0A927D18u, 0x88C79E3Au, 0x1FB68729u,
    0xB7AA9069u, 0x20DB897Au, 0xA28E6A58u, 0x35FF734Bu, 0xC9708CCFu, 0x5E0195DCu,
    0xDC5476FEu, 0x4B256FEDu, 0xE33978ADu, 0x744861BEu, 0xF61D829Cu, 0x616C9B8Fu,
    0x34C4B583u, 0xA3B5AC90u, 0x21E04FB2u, 0xB69156A1u, 0x1E8D41E1u, 0x89FC58F2u,
    0x0BA9BBD0u, 0x9CD8A2C3u, 0x60575D47u, 0xF7264454u, 0x7573A776u, 0xE202BE65u,
    0x4A1EA925u, 0xDD6FB036u, 0x5F3A5314u, 0xC84B4A07u, 0xF46A0F0Cu, 0x631B161Fu,
    0xE14EF53Du, 0x763FEC2Eu, 0xDE23FB6Eu, 0x4952E27Du, 0xCB07015Fu, 0x5C76184Cu,
    0xA0F9E7C8u, 0x3788FEDBu, 0xB5DD1DF9u, 0x22AC04EAu, 0x8AB013AAu, 0x1DC10AB9u,
    0x9F94E99Bu, 0x08E5F088u, 0x5D4DDE84u, 0xCA3CC797u, 0x486924B5u, 0xDF183DA6u,
    0x77042AE6u, 0xE07533F5u, 0x6220D0D7u, 0xF551C9C4u, 0x09DE3640u, 0x9EAF2F53u,
    0x1CFACC71u, 0x8B8BD562u, 0x2397C222u, 0xB4E6DB31u, 0x36B33813u, 0xA1C22100u,
    0x4EF1B205u, 0xD980AB16u, 0x5BD54834u, 0xCCA45127u, 0x64B84667u, 0xF3C95F74u,
    0x719CBC56u, 0xE6EDA545u, 0x1A625AC1u, 0x8D1343D2u, 0x0F46A0F0u, 0x9837B9E3u,
    0x302BAEA3u, 0xA75AB7B0u, 0x250F5492u, 0xB27E4D81u, 0xE7D6638Du, 0x70A77A9Eu,
    0xF2F299BCu, 0x658380AFu, 0xCD9F97EFu, 0x5AEE8EFCu, 0xD8BB6DDEu, 0x4FCA74CDu,
    0xB3458B49u, 0x2434925Au, 0xA6617178u, 0x3110686Bu, 0x990C7F2Bu, 0x0E7D6638u,
    0x8C28851Au, 0x1B599C09u, 0x2778D902u, 0xB009C011u, 0x325C2333u, 0xA52D3A20u,
    0x0D312D60u, 0x9A403473u, 0x1815D751u, 0x8F64CE42u, 0x73EB31C6u, 0xE49A28D5u,
    0x66CFCBF7u, 0xF1BED2E4u, 0x59A2C5A4u, 0xCED3DCB7u, 0x4C863F95u, 0xDBF72686u,
    0x8E5F088Au, 0x192E1199u, 0x9B7BF2BBu, 0x0C0AEBA8u, 0xA416FCE8u, 0x3367E5FBu,
    0xB13206D9u, 0x26431FCAu, 0xDACCE04Eu, 0x4DBDF95Du, 0xCFE81A7Fu, 0x5899036Cu,
    0xF085142Cu, 0x67F40D3Fu, 0xE5A1EE1Du, 0x72D0F70Eu,
};
inline uint32_t crcRegionTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kRegionTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::ui
