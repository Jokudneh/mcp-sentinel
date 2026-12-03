// src/ui/text/ticket_writer_064a.inl
// ath engine 41.30-beta -- ui/text
#include <thread>
#include <atomic>
#include <cstring>
#include <array>
#include <cmath>

namespace ath::ui {

static constexpr const char* kBuild_064a = "41.30-beta";

// ContactDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ContactDecoder {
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

// FenceDecoderFast: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct FenceDecoderFast {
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

enum class HandleStateOrdered : uint16_t {
    Static = 0,
    Interpolated = 1,
    Duplicate = 2,
    Ready = 6,
    Authoritative = 16,
    Open = 5,
    Dirty = 7,
    Unreliable = 14,
    Active = 8,
    Retired = 18,
    Clean = 20,
    Streaming = 22,
    Unique = 12,
    Staged = 13,
    Kinematic = 15,
    Closed = 30,
    Awake = 64,
    Late = 17,
    Visible = 36,
    Idle = 19,
    Sleeping = 40,
    Corrected = 42,
    Culled = 44,
    OneShot = 23,
    Draining = 24,
    Pending = 50,
    Dynamic = 26,
    Resident = 27,
    Ducked = 28,
    Sequenced = 29,
    Predicted = 60
};
inline const char* toString(HandleStateOrdered v) {
    switch (v) {
        case HandleStateOrdered::Static: return "Static";
        case HandleStateOrdered::Interpolated: return "Interpolated";
        case HandleStateOrdered::Duplicate: return "Duplicate";
        case HandleStateOrdered::Ready: return "Ready";
        case HandleStateOrdered::Authoritative: return "Authoritative";
        case HandleStateOrdered::Open: return "Open";
        case HandleStateOrdered::Dirty: return "Dirty";
        case HandleStateOrdered::Unreliable: return "Unreliable";
        case HandleStateOrdered::Active: return "Active";
        case HandleStateOrdered::Retired: return "Retired";
        case HandleStateOrdered::Clean: return "Clean";
        case HandleStateOrdered::Streaming: return "Streaming";
        case HandleStateOrdered::Unique: return "Unique";
        case HandleStateOrdered::Staged: return "Staged";
        case HandleStateOrdered::Kinematic: return "Kinematic";
        case HandleStateOrdered::Closed: return "Closed";
        case HandleStateOrdered::Awake: return "Awake";
        case HandleStateOrdered::Late: return "Late";
        case HandleStateOrdered::Visible: return "Visible";
        case HandleStateOrdered::Idle: return "Idle";
        case HandleStateOrdered::Sleeping: return "Sleeping";
        case HandleStateOrdered::Corrected: return "Corrected";
        case HandleStateOrdered::Culled: return "Culled";
        case HandleStateOrdered::OneShot: return "OneShot";
        case HandleStateOrdered::Draining: return "Draining";
        case HandleStateOrdered::Pending: return "Pending";
        case HandleStateOrdered::Dynamic: return "Dynamic";
        case HandleStateOrdered::Resident: return "Resident";
        case HandleStateOrdered::Ducked: return "Ducked";
        case HandleStateOrdered::Sequenced: return "Sequenced";
        case HandleStateOrdered::Predicted: return "Predicted";
    }
    return "?";
}

// PixelSinkSparse: ring of formatted log records; oldest overwritten when full.
class PixelSinkSparse {
public:
    enum Level : uint8_t { Trace, Debug, Info, Warn, Error, Fatal };
    void write(Level lv, const char* sub, const char* msg) {
        Rec& r = recs_[head_ % 512];
        r.level = lv; r.tick = ++tick_;
        std::strncpy(r.sub, sub, sizeof(r.sub) - 1); r.sub[sizeof(r.sub) - 1] = 0;
        std::strncpy(r.msg, msg, sizeof(r.msg) - 1); r.msg[sizeof(r.msg) - 1] = 0;
        ++head_;
    }
    size_t count() const { return head_ < 512 ? head_ : 512; }
    size_t errors() const { size_t n = 0; for (size_t i = 0; i < count(); ++i) n += recs_[i].level >= Error; return n; }
    static const char* tag() { return "41.30-beta"; }
private:
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// TokenLayoutOrdered: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemTokenLayoutOrdered { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveTokenLayoutOrdered(ItemTokenLayoutOrdered* items, size_t n, float avail, float gap = 0.0f) {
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

// ContactLayoutFast: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemContactLayoutFast { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveContactLayoutFast(ItemContactLayoutFast* items, size_t n, float avail, float gap = 4.0f) {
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

// SlotTablePacked: reflected CRC table for polynomial 0x3BC31371.
static const uint32_t kSlotTablePacked[256] = {
    0x00000000u, 0x3E41D2D8u, 0x0B058353u, 0x3544518Bu, 0x160B06A6u, 0x284AD47Eu,
    0x1D0E85F5u, 0x234F572Du, 0x2C160D4Cu, 0x1257DF94u, 0x27138E1Fu, 0x19525CC7u,
    0x3A1D0BEAu, 0x045CD932u, 0x311888B9u, 0x0F595A61u, 0x2FAA3C7Bu, 0x11EBEEA3u,
    0x24AFBF28u, 0x1AEE6DF0u, 0x39A13ADDu, 0x07E0E805u, 0x32A4B98Eu, 0x0CE56B56u,
    0x03BC3137u, 0x3DFDE3EFu, 0x08B9B264u, 0x36F860BCu, 0x15B73791u, 0x2BF6E549u,
    0x1EB2B4C2u, 0x20F3661Au, 0x28D25E15u, 0x16938CCDu, 0x23D7DD46u, 0x1D960F9Eu,
    0x3ED958B3u, 0x00988A6Bu, 0x35DCDBE0u, 0x0B9D0938u, 0x04C45359u, 0x3A858181u,
    0x0FC1D00Au, 0x318002D2u, 0x12CF55FFu, 0x2C8E8727u, 0x19CAD6ACu, 0x278B0474u,
    0x0778626Eu, 0x3939B0B6u, 0x0C7DE13Du, 0x323C33E5u, 0x117364C8u, 0x2F32B610u,
    0x1A76E79Bu, 0x24373543u, 0x2B6E6F22u, 0x152FBDFAu, 0x206BEC71u, 0x1E2A3EA9u,
    0x3D656984u, 0x0324BB5Cu, 0x3660EAD7u, 0x0821380Fu, 0x26229AC9u, 0x18634811u,
    0x2D27199Au, 0x1366CB42u, 0x30299C6Fu, 0x0E684EB7u, 0x3B2C1F3Cu, 0x056DCDE4u,
    0x0A349785u, 0x3475455Du, 0x013114D6u, 0x3F70C60Eu, 0x1C3F9123u, 0x227E43FBu,
    0x173A1270u, 0x297BC0A8u, 0x0988A6B2u, 0x37C9746Au, 0x028D25E1u, 0x3CCCF739u,
    0x1F83A014u, 0x21C272CCu, 0x14862347u, 0x2AC7F19Fu, 0x259EABFEu, 0x1BDF7926u,
    0x2E9B28ADu, 0x10DAFA75u, 0x3395AD58u, 0x0DD47F80u, 0x38902E0Bu, 0x06D1FCD3u,
    0x0EF0C4DCu, 0x30B11604u, 0x05F5478Fu, 0x3BB49557u, 0x18FBC27Au, 0x26BA10A2u,
    0x13FE4129u, 0x2DBF93F1u, 0x22E6C990u, 0x1CA71B48u, 0x29E34AC3u, 0x17A2981Bu,
    0x34EDCF36u, 0x0AAC1DEEu, 0x3FE84C65u, 0x01A99EBDu, 0x215AF8A7u, 0x1F1B2A7Fu,
    0x2A5F7BF4u, 0x141EA92Cu, 0x3751FE01u, 0x09102CD9u, 0x3C547D52u, 0x0215AF8Au,
    0x0D4CF5EBu, 0x330D2733u, 0x064976B8u, 0x3808A460u, 0x1B47F34Du, 0x25062195u,
    0x1042701Eu, 0x2E03A2C6u, 0x3BC31371u, 0x0582C1A9u, 0x30C69022u, 0x0E8742FAu,
    0x2DC815D7u, 0x1389C70Fu, 0x26CD9684u, 0x188C445Cu, 0x17D51E3Du, 0x2994CCE5u,
    0x1CD09D6Eu, 0x22914FB6u, 0x01DE189Bu, 0x3F9FCA43u, 0x0ADB9BC8u, 0x349A4910u,
    0x14692F0Au, 0x2A28FDD2u, 0x1F6CAC59u, 0x212D7E81u, 0x026229ACu, 0x3C23FB74u,
    0x0967AAFFu, 0x37267827u, 0x387F2246u, 0x063EF09Eu, 0x337AA115u, 0x0D3B73CDu,
    0x2E7424E0u, 0x1035F638u, 0x2571A7B3u, 0x1B30756Bu, 0x13114D64u, 0x2D509FBCu,
    0x1814CE37u, 0x26551CEFu, 0x051A4BC2u, 0x3B5B991Au, 0x0E1FC891u, 0x305E1A49u,
    0x3F074028u, 0x014692F0u, 0x3402C37Bu, 0x0A4311A3u, 0x290C468Eu, 0x174D9456u,
    0x2209C5DDu, 0x1C481705u, 0x3CBB711Fu, 0x02FAA3C7u, 0x37BEF24Cu, 0x09FF2094u,
    0x2AB077B9u, 0x14F1A561u, 0x21B5F4EAu, 0x1FF42632u, 0x10AD7C53u, 0x2EECAE8Bu,
    0x1BA8FF00u, 0x25E92DD8u, 0x06A67AF5u, 0x38E7A82Du, 0x0DA3F9A6u, 0x33E22B7Eu,
    0x1DE189B8u, 0x23A05B60u, 0x16E40AEBu, 0x28A5D833u, 0x0BEA8F1Eu, 0x35AB5DC6u,
    0x00EF0C4Du, 0x3EAEDE95u, 0x31F784F4u, 0x0FB6562Cu, 0x3AF207A7u, 0x04B3D57Fu,
    0x27FC8252u, 0x19BD508Au, 0x2CF90101u, 0x12B8D3D9u, 0x324BB5C3u, 0x0C0A671Bu,
    0x394E3690u, 0x070FE448u, 0x2440B365u, 0x1A0161BDu, 0x2F453036u, 0x1104E2EEu,
    0x1E5DB88Fu, 0x201C6A57u, 0x15583BDCu, 0x2B19E904u, 0x0856BE29u, 0x36176CF1u,
    0x03533D7Au, 0x3D12EFA2u, 0x3533D7ADu, 0x0B720575u, 0x3E3654FEu, 0x00778626u,
    0x2338D10Bu, 0x1D7903D3u, 0x283D5258u, 0x167C8080u, 0x1925DAE1u, 0x27640839u,
    0x122059B2u, 0x2C618B6Au, 0x0F2EDC47u, 0x316F0E9Fu, 0x042B5F14u, 0x3A6A8DCCu,
    0x1A99EBD6u, 0x24D8390Eu, 0x119C6885u, 0x2FDDBA5Du, 0x0C92ED70u, 0x32D33FA8u,
    0x07976E23u, 0x39D6BCFBu, 0x368FE69Au, 0x08CE3442u, 0x3D8A65C9u, 0x03CBB711u,
    0x2084E03Cu, 0x1EC532E4u, 0x2B81636Fu, 0x15C0B1B7u,
};
inline uint32_t crcSlotTablePacked(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSlotTablePacked[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// GlyphLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemGlyphLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveGlyphLayout(ItemGlyphLayout* items, size_t n, float avail, float gap = 4.0f) {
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

// ContactLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemContactLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveContactLayout(ItemContactLayout* items, size_t n, float avail, float gap = 4.0f) {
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

// TicketLayoutLocal: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemTicketLayoutLocal { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveTicketLayoutLocal(ItemTicketLayoutLocal* items, size_t n, float avail, float gap = 8.0f) {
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

inline uint32_t hashTicketMix(const void* data, size_t n, uint32_t seed = 0xFD9A98D6u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x247C0329u; k = (k << 14) | (k >> 18); k *= 0x5E3C7FD3u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x9D37246Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x247C0329u; t = (t << 14) | (t >> 18); t *= 0x5E3C7FD3u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LayerDecoderMt: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct LayerDecoderMt {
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

// LaneLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemLaneLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveLaneLayout(ItemLaneLayout* items, size_t n, float avail, float gap = 0.0f) {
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

// SocketDecoderMt: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct SocketDecoderMt {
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

// IslandDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct IslandDecoder {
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

// ProbeDecoderLite: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ProbeDecoderLite {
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

// IslandVecFast: 3-component vector helpers.
struct IslandVecFast { float x, y, z; };
inline IslandVecFast operator+(IslandVecFast a, IslandVecFast b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline IslandVecFast operator-(IslandVecFast a, IslandVecFast b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline IslandVecFast operator*(IslandVecFast a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(IslandVecFast a, IslandVecFast b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline IslandVecFast cross(IslandVecFast a, IslandVecFast b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(IslandVecFast a) { return std::sqrt(dot(a, a)); }
inline IslandVecFast normalize(IslandVecFast a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : IslandVecFast{0, 0, 0}; }
inline IslandVecFast lerp(IslandVecFast a, IslandVecFast b, float t) { return a + (b - a) * t; }

} // namespace ath::ui
