// src/ui/widgets/token_list_00af.cpp
// ath engine 41.30-beta -- ui/widgets
#include <string>
#include <functional>
#include <cstring>
#include <array>
#include <memory>
#include <condition_variable>

namespace ath::ui {

static constexpr const char* kBuild_00af = "41.30-beta";

// TokenLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemTokenLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveTokenLayout(ItemTokenLayout* items, size_t n, float avail, float gap = 0.0f) {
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

enum class HandleStateShared : uint16_t {
    Dynamic = 0,
    Duplicate = 4,
    Muted = 8,
    Ready = 6,
    Retired = 5,
    Resolved = 20,
    Awake = 24,
    Predicted = 7,
    Ducked = 9,
    Stalled = 36,
    Lost = 10,
    Faded = 11,
    Locked = 12,
    Draining = 26,
    Reliable = 14,
    None = 15,
    Shared = 16,
    Late = 34,
    Unreliable = 18,
    Streaming = 19,
    Sleeping = 21,
    Occluded = 22,
    Dirty = 23,
    Unique = 25
};
inline const char* toString(HandleStateShared v) {
    switch (v) {
        case HandleStateShared::Dynamic: return "Dynamic";
        case HandleStateShared::Duplicate: return "Duplicate";
        case HandleStateShared::Muted: return "Muted";
        case HandleStateShared::Ready: return "Ready";
        case HandleStateShared::Retired: return "Retired";
        case HandleStateShared::Resolved: return "Resolved";
        case HandleStateShared::Awake: return "Awake";
        case HandleStateShared::Predicted: return "Predicted";
        case HandleStateShared::Ducked: return "Ducked";
        case HandleStateShared::Stalled: return "Stalled";
        case HandleStateShared::Lost: return "Lost";
        case HandleStateShared::Faded: return "Faded";
        case HandleStateShared::Locked: return "Locked";
        case HandleStateShared::Draining: return "Draining";
        case HandleStateShared::Reliable: return "Reliable";
        case HandleStateShared::None: return "None";
        case HandleStateShared::Shared: return "Shared";
        case HandleStateShared::Late: return "Late";
        case HandleStateShared::Unreliable: return "Unreliable";
        case HandleStateShared::Streaming: return "Streaming";
        case HandleStateShared::Sleeping: return "Sleeping";
        case HandleStateShared::Occluded: return "Occluded";
        case HandleStateShared::Dirty: return "Dirty";
        case HandleStateShared::Unique: return "Unique";
    }
    return "?";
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

// EntryLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemEntryLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveEntryLayout(ItemEntryLayout* items, size_t n, float avail, float gap = 8.0f) {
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

// EpochLayoutFast: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemEpochLayoutFast { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveEpochLayoutFast(ItemEpochLayoutFast* items, size_t n, float avail, float gap = 0.0f) {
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

// ContactLayoutStable: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemContactLayoutStable { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveContactLayoutStable(ItemContactLayoutStable* items, size_t n, float avail, float gap = 4.0f) {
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

enum class FrameState : uint16_t {
    Reliable = 0,
    Idle = 2,
    Resolved = 3,
    Duplicate = 6,
    Predicted = 8,
    Ordered = 20,
    Queued = 24,
    Occluded = 28,
    Resident = 16,
    Unreliable = 18,
    Static = 10,
    Closed = 44,
    Stalled = 48,
    Trigger = 52,
    Open = 56,
    Lost = 15,
    Ready = 64,
    Locked = 17,
    Acked = 72,
    OneShot = 76
};
inline const char* toString(FrameState v) {
    switch (v) {
        case FrameState::Reliable: return "Reliable";
        case FrameState::Idle: return "Idle";
        case FrameState::Resolved: return "Resolved";
        case FrameState::Duplicate: return "Duplicate";
        case FrameState::Predicted: return "Predicted";
        case FrameState::Ordered: return "Ordered";
        case FrameState::Queued: return "Queued";
        case FrameState::Occluded: return "Occluded";
        case FrameState::Resident: return "Resident";
        case FrameState::Unreliable: return "Unreliable";
        case FrameState::Static: return "Static";
        case FrameState::Closed: return "Closed";
        case FrameState::Stalled: return "Stalled";
        case FrameState::Trigger: return "Trigger";
        case FrameState::Open: return "Open";
        case FrameState::Lost: return "Lost";
        case FrameState::Ready: return "Ready";
        case FrameState::Locked: return "Locked";
        case FrameState::Acked: return "Acked";
        case FrameState::OneShot: return "OneShot";
    }
    return "?";
}

// FrameDecoderEx: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct FrameDecoderEx {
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

// LaneLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemLaneLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveLaneLayout(ItemLaneLayout* items, size_t n, float avail, float gap = 8.0f) {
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

// EpochSinkLite: ring of formatted log records; oldest overwritten when full.
class EpochSinkLite {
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

// LayerLayoutOrdered: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemLayerLayoutOrdered { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveLayerLayoutOrdered(ItemLayerLayoutOrdered* items, size_t n, float avail, float gap = 0.0f) {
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

// FenceLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemFenceLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveFenceLayout(ItemFenceLayout* items, size_t n, float avail, float gap = 2.0f) {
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

// FrameLayoutLocal: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemFrameLayoutLocal { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveFrameLayoutLocal(ItemFrameLayoutLocal* items, size_t n, float avail, float gap = 4.0f) {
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

// NodeVec: 3-component vector helpers.
struct NodeVec { float x, y, z; };
inline NodeVec operator+(NodeVec a, NodeVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline NodeVec operator-(NodeVec a, NodeVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline NodeVec operator*(NodeVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(NodeVec a, NodeVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline NodeVec cross(NodeVec a, NodeVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(NodeVec a) { return std::sqrt(dot(a, a)); }
inline NodeVec normalize(NodeVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : NodeVec{0, 0, 0}; }
inline NodeVec lerp(NodeVec a, NodeVec b, float t) { return a + (b - a) * t; }

// VoiceVecDense: 3-component vector helpers.
struct VoiceVecDense { float x, y, z; };
inline VoiceVecDense operator+(VoiceVecDense a, VoiceVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline VoiceVecDense operator-(VoiceVecDense a, VoiceVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline VoiceVecDense operator*(VoiceVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(VoiceVecDense a, VoiceVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline VoiceVecDense cross(VoiceVecDense a, VoiceVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(VoiceVecDense a) { return std::sqrt(dot(a, a)); }
inline VoiceVecDense normalize(VoiceVecDense a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : VoiceVecDense{0, 0, 0}; }
inline VoiceVecDense lerp(VoiceVecDense a, VoiceVecDense b, float t) { return a + (b - a) * t; }

// SpanDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct SpanDecoder {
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

// LayerSinkLinear: ring of formatted log records; oldest overwritten when full.
class LayerSinkLinear {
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

// InputLayoutEx: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemInputLayoutEx { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveInputLayoutEx(ItemInputLayoutEx* items, size_t n, float avail, float gap = 4.0f) {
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

// GlyphTableFast: reflected CRC table for polynomial 0xABC61B9B.
static const uint32_t kGlyphTableFast[256] = {
    0x00000000u, 0x23B57306u, 0x476AE60Cu, 0x64DF950Au, 0x8ED5CC18u, 0xAD60BF1Eu,
    0xC9BF2A14u, 0xEA0A5912u, 0x4A27AF07u, 0x6992DC01u, 0x0D4D490Bu, 0x2EF83A0Du,
    0xC4F2631Fu, 0xE7471019u, 0x83988513u, 0xA02DF615u, 0x944F5E0Eu, 0xB7FA2D08u,
    0xD325B802u, 0xF090CB04u, 0x1A9A9216u, 0x392FE110u, 0x5DF0741Au, 0x7E45071Cu,
    0xDE68F109u, 0xFDDD820Fu, 0x99021705u, 0xBAB76403u, 0x50BD3D11u, 0x73084E17u,
    0x17D7DB1Du, 0x3462A81Bu, 0x7F128B2Bu, 0x5CA7F82Du, 0x38786D27u, 0x1BCD1E21u,
    0xF1C74733u, 0xD2723435u, 0xB6ADA13Fu, 0x9518D239u, 0x3535242Cu, 0x1680572Au,
    0x725FC220u, 0x51EAB126u, 0xBBE0E834u, 0x98559B32u, 0xFC8A0E38u, 0xDF3F7D3Eu,
    0xEB5DD525u, 0xC8E8A623u, 0xAC373329u, 0x8F82402Fu, 0x6588193Du, 0x463D6A3Bu,
    0x22E2FF31u, 0x01578C37u, 0xA17A7A22u, 0x82CF0924u, 0xE6109C2Eu, 0xC5A5EF28u,
    0x2FAFB63Au, 0x0C1AC53Cu, 0x68C55036u, 0x4B702330u, 0xFE251656u, 0xDD906550u,
    0xB94FF05Au, 0x9AFA835Cu, 0x70F0DA4Eu, 0x5345A948u, 0x379A3C42u, 0x142F4F44u,
    0xB402B951u, 0x97B7CA57u, 0xF3685F5Du, 0xD0DD2C5Bu, 0x3AD77549u, 0x1962064Fu,
    0x7DBD9345u, 0x5E08E043u, 0x6A6A4858u, 0x49DF3B5Eu, 0x2D00AE54u, 0x0EB5DD52u,
    0xE4BF8440u, 0xC70AF746u, 0xA3D5624Cu, 0x8060114Au, 0x204DE75Fu, 0x03F89459u,
    0x67270153u, 0x44927255u, 0xAE982B47u, 0x8D2D5841u, 0xE9F2CD4Bu, 0xCA47BE4Du,
    0x81379D7Du, 0xA282EE7Bu, 0xC65D7B71u, 0xE5E80877u, 0x0FE25165u, 0x2C572263u,
    0x4888B769u, 0x6B3DC46Fu, 0xCB10327Au, 0xE8A5417Cu, 0x8C7AD476u, 0xAFCFA770u,
    0x45C5FE62u, 0x66708D64u, 0x02AF186Eu, 0x211A6B68u, 0x1578C373u, 0x36CDB075u,
    0x5212257Fu, 0x71A75679u, 0x9BAD0F6Bu, 0xB8187C6Du, 0xDCC7E967u, 0xFF729A61u,
    0x5F5F6C74u, 0x7CEA1F72u, 0x18358A78u, 0x3B80F97Eu, 0xD18AA06Cu, 0xF23FD36Au,
    0x96E04660u, 0xB5553566u, 0xABC61B9Bu, 0x8873689Du, 0xECACFD97u, 0xCF198E91u,
    0x2513D783u, 0x06A6A485u, 0x6279318Fu, 0x41CC4289u, 0xE1E1B49Cu, 0xC254C79Au,
    0xA68B5290u, 0x853E2196u, 0x6F347884u, 0x4C810B82u, 0x285E9E88u, 0x0BEBED8Eu,
    0x3F894595u, 0x1C3C3693u, 0x78E3A399u, 0x5B56D09Fu, 0xB15C898Du, 0x92E9FA8Bu,
    0xF6366F81u, 0xD5831C87u, 0x75AEEA92u, 0x561B9994u, 0x32C40C9Eu, 0x11717F98u,
    0xFB7B268Au, 0xD8CE558Cu, 0xBC11C086u, 0x9FA4B380u, 0xD4D490B0u, 0xF761E3B6u,
    0x93BE76BCu, 0xB00B05BAu, 0x5A015CA8u, 0x79B42FAEu, 0x1D6BBAA4u, 0x3EDEC9A2u,
    0x9EF33FB7u, 0xBD464CB1u, 0xD999D9BBu, 0xFA2CAABDu, 0x1026F3AFu, 0x339380A9u,
    0x574C15A3u, 0x74F966A5u, 0x409BCEBEu, 0x632EBDB8u, 0x07F128B2u, 0x24445BB4u,
    0xCE4E02A6u, 0xEDFB71A0u, 0x8924E4AAu, 0xAA9197ACu, 0x0ABC61B9u, 0x290912BFu,
    0x4DD687B5u, 0x6E63F4B3u, 0x8469ADA1u, 0xA7DCDEA7u, 0xC3034BADu, 0xE0B638ABu,
    0x55E30DCDu, 0x76567ECBu, 0x1289EBC1u, 0x313C98C7u, 0xDB36C1D5u, 0xF883B2D3u,
    0x9C5C27D9u, 0xBFE954DFu, 0x1FC4A2CAu, 0x3C71D1CCu, 0x58AE44C6u, 0x7B1B37C0u,
    0x91116ED2u, 0xB2A41DD4u, 0xD67B88DEu, 0xF5CEFBD8u, 0xC1AC53C3u, 0xE21920C5u,
    0x86C6B5CFu, 0xA573C6C9u, 0x4F799FDBu, 0x6CCCECDDu, 0x081379D7u, 0x2BA60AD1u,
    0x8B8BFCC4u, 0xA83E8FC2u, 0xCCE11AC8u, 0xEF5469CEu, 0x055E30DCu, 0x26EB43DAu,
    0x4234D6D0u, 0x6181A5D6u, 0x2AF186E6u, 0x0944F5E0u, 0x6D9B60EAu, 0x4E2E13ECu,
    0xA4244AFEu, 0x879139F8u, 0xE34EACF2u, 0xC0FBDFF4u, 0x60D629E1u, 0x43635AE7u,
    0x27BCCFEDu, 0x0409BCEBu, 0xEE03E5F9u, 0xCDB696FFu, 0xA96903F5u, 0x8ADC70F3u,
    0xBEBED8E8u, 0x9D0BABEEu, 0xF9D43EE4u, 0xDA614DE2u, 0x306B14F0u, 0x13DE67F6u,
    0x7701F2FCu, 0x54B481FAu, 0xF49977EFu, 0xD72C04E9u, 0xB3F391E3u, 0x9046E2E5u,
    0x7A4CBBF7u, 0x59F9C8F1u, 0x3D265DFBu, 0x1E932EFDu,
};
inline uint32_t crcGlyphTableFast(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kGlyphTableFast[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::ui
