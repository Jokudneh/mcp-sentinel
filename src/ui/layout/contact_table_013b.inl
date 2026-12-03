// src/ui/layout/contact_table_013b.inl
// ath engine 41.30-beta -- ui/layout
#include <new>
#include <thread>
#include <cstring>
#include <condition_variable>
#include <cstdint>
#include <utility>
#include "ath/ui/handle_index_04ae.h"
#include "ath/ui/cursor_cursor_085a.h"

namespace ath::ui {

static constexpr const char* kBuild_013b = "41.30-beta";

// EntryDecoderShared: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct EntryDecoderShared {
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

// ContactDecoderSparse: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ContactDecoderSparse {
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

// SlotDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct SlotDecoder {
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

// SocketDecoderFast: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct SocketDecoderFast {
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
inline float solveInputLayout(ItemInputLayout* items, size_t n, float avail, float gap = 8.0f) {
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

// SocketDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct SocketDecoder {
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

// CellDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct CellDecoder {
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

// BoneLayoutSparse: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBoneLayoutSparse { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBoneLayoutSparse(ItemBoneLayoutSparse* items, size_t n, float avail, float gap = 8.0f) {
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

// TicketDecoderDense: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct TicketDecoderDense {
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

// CursorLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemCursorLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveCursorLayout(ItemCursorLayout* items, size_t n, float avail, float gap = 2.0f) {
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

// FrameVec: 3-component vector helpers.
struct FrameVec { float x, y, z; };
inline FrameVec operator+(FrameVec a, FrameVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FrameVec operator-(FrameVec a, FrameVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FrameVec operator*(FrameVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FrameVec a, FrameVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FrameVec cross(FrameVec a, FrameVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FrameVec a) { return std::sqrt(dot(a, a)); }
inline FrameVec normalize(FrameVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : FrameVec{0, 0, 0}; }
inline FrameVec lerp(FrameVec a, FrameVec b, float t) { return a + (b - a) * t; }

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

// PixelTableMt: reflected CRC table for polynomial 0x97A41259.
static const uint32_t kPixelTableMt[256] = {
    0x00000000u, 0x9912AB83u, 0x1D6D73B5u, 0x847FD836u, 0x3ADAE76Au, 0xA3C84CE9u,
    0x27B794DFu, 0xBEA53F5Cu, 0x75B5CED4u, 0xECA76557u, 0x68D8BD61u, 0xF1CA16E2u,
    0x4F6F29BEu, 0xD67D823Du, 0x52025A0Bu, 0xCB10F188u, 0xEB6B9DA8u, 0x7279362Bu,
    0xF606EE1Du, 0x6F14459Eu, 0xD1B17AC2u, 0x48A3D141u, 0xCCDC0977u, 0x55CEA2F4u,
    0x9EDE537Cu, 0x07CCF8FFu, 0x83B320C9u, 0x1AA18B4Au, 0xA404B416u, 0x3D161F95u,
    0xB969C7A3u, 0x207B6C20u, 0xF99F1FE3u, 0x608DB460u, 0xE4F26C56u, 0x7DE0C7D5u,
    0xC345F889u, 0x5A57530Au, 0xDE288B3Cu, 0x473A20BFu, 0x8C2AD137u, 0x15387AB4u,
    0x9147A282u, 0x08550901u, 0xB6F0365Du, 0x2FE29DDEu, 0xAB9D45E8u, 0x328FEE6Bu,
    0x12F4824Bu, 0x8BE629C8u, 0x0F99F1FEu, 0x968B5A7Du, 0x282E6521u, 0xB13CCEA2u,
    0x35431694u, 0xAC51BD17u, 0x67414C9Fu, 0xFE53E71Cu, 0x7A2C3F2Au, 0xE33E94A9u,
    0x5D9BABF5u, 0xC4890076u, 0x40F6D840u, 0xD9E473C3u, 0xDC761B75u, 0x4564B0F6u,
    0xC11B68C0u, 0x5809C343u, 0xE6ACFC1Fu, 0x7FBE579Cu, 0xFBC18FAAu, 0x62D32429u,
    0xA9C3D5A1u, 0x30D17E22u, 0xB4AEA614u, 0x2DBC0D97u, 0x931932CBu, 0x0A0B9948u,
    0x8E74417Eu, 0x1766EAFDu, 0x371D86DDu, 0xAE0F2D5Eu, 0x2A70F568u, 0xB3625EEBu,
    0x0DC761B7u, 0x94D5CA34u, 0x10AA1202u, 0x89B8B981u, 0x42A84809u, 0xDBBAE38Au,
    0x5FC53BBCu, 0xC6D7903Fu, 0x7872AF63u, 0xE16004E0u, 0x651FDCD6u, 0xFC0D7755u,
    0x25E90496u, 0xBCFBAF15u, 0x38847723u, 0xA196DCA0u, 0x1F33E3FCu, 0x8621487Fu,
    0x025E9049u, 0x9B4C3BCAu, 0x505CCA42u, 0xC94E61C1u, 0x4D31B9F7u, 0xD4231274u,
    0x6A862D28u, 0xF39486ABu, 0x77EB5E9Du, 0xEEF9F51Eu, 0xCE82993Eu, 0x579032BDu,
    0xD3EFEA8Bu, 0x4AFD4108u, 0xF4587E54u, 0x6D4AD5D7u, 0xE9350DE1u, 0x7027A662u,
    0xBB3757EAu, 0x2225FC69u, 0xA65A245Fu, 0x3F488FDCu, 0x81EDB080u, 0x18FF1B03u,
    0x9C80C335u, 0x059268B6u, 0x97A41259u, 0x0EB6B9DAu, 0x8AC961ECu, 0x13DBCA6Fu,
    0xAD7EF533u, 0x346C5EB0u, 0xB0138686u, 0x29012D05u, 0xE211DC8Du, 0x7B03770Eu,
    0xFF7CAF38u, 0x666E04BBu, 0xD8CB3BE7u, 0x41D99064u, 0xC5A64852u, 0x5CB4E3D1u,
    0x7CCF8FF1u, 0xE5DD2472u, 0x61A2FC44u, 0xF8B057C7u, 0x4615689Bu, 0xDF07C318u,
    0x5B781B2Eu, 0xC26AB0ADu, 0x097A4125u, 0x9068EAA6u, 0x14173290u, 0x8D059913u,
    0x33A0A64Fu, 0xAAB20DCCu, 0x2ECDD5FAu, 0xB7DF7E79u, 0x6E3B0DBAu, 0xF729A639u,
    0x73567E0Fu, 0xEA44D58Cu, 0x54E1EAD0u, 0xCDF34153u, 0x498C9965u, 0xD09E32E6u,
    0x1B8EC36Eu, 0x829C68EDu, 0x06E3B0DBu, 0x9FF11B58u, 0x21542404u, 0xB8468F87u,
    0x3C3957B1u, 0xA52BFC32u, 0x85509012u, 0x1C423B91u, 0x983DE3A7u, 0x012F4824u,
    0xBF8A7778u, 0x2698DCFBu, 0xA2E704CDu, 0x3BF5AF4Eu, 0xF0E55EC6u, 0x69F7F545u,
    0xED882D73u, 0x749A86F0u, 0xCA3FB9ACu, 0x532D122Fu, 0xD752CA19u, 0x4E40619Au,
    0x4BD2092Cu, 0xD2C0A2AFu, 0x56BF7A99u, 0xCFADD11Au, 0x7108EE46u, 0xE81A45C5u,
    0x6C659DF3u, 0xF5773670u, 0x3E67C7F8u, 0xA7756C7Bu, 0x230AB44Du, 0xBA181FCEu,
    0x04BD2092u, 0x9DAF8B11u, 0x19D05327u, 0x80C2F8A4u, 0xA0B99484u, 0x39AB3F07u,
    0xBDD4E731u, 0x24C64CB2u, 0x9A6373EEu, 0x0371D86Du, 0x870E005Bu, 0x1E1CABD8u,
    0xD50C5A50u, 0x4C1EF1D3u, 0xC86129E5u, 0x51738266u, 0xEFD6BD3Au, 0x76C416B9u,
    0xF2BBCE8Fu, 0x6BA9650Cu, 0xB24D16CFu, 0x2B5FBD4Cu, 0xAF20657Au, 0x3632CEF9u,
    0x8897F1A5u, 0x11855A26u, 0x95FA8210u, 0x0CE82993u, 0xC7F8D81Bu, 0x5EEA7398u,
    0xDA95ABAEu, 0x4387002Du, 0xFD223F71u, 0x643094F2u, 0xE04F4CC4u, 0x795DE747u,
    0x59268B67u, 0xC03420E4u, 0x444BF8D2u, 0xDD595351u, 0x63FC6C0Du, 0xFAEEC78Eu,
    0x7E911FB8u, 0xE783B43Bu, 0x2C9345B3u, 0xB581EE30u, 0x31FE3606u, 0xA8EC9D85u,
    0x1649A2D9u, 0x8F5B095Au, 0x0B24D16Cu, 0x92367AEFu,
};
inline uint32_t crcPixelTableMt(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPixelTableMt[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// FrameSink: ring of formatted log records; oldest overwritten when full.
class FrameSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// TicketDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct TicketDecoder {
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

// ChannelLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemChannelLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveChannelLayout(ItemChannelLayout* items, size_t n, float avail, float gap = 2.0f) {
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

// IslandLayoutLinear: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemIslandLayoutLinear { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveIslandLayoutLinear(ItemIslandLayoutLinear* items, size_t n, float avail, float gap = 0.0f) {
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

// FenceLayoutStable: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemFenceLayoutStable { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveFenceLayoutStable(ItemFenceLayoutStable* items, size_t n, float avail, float gap = 4.0f) {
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

enum class NodeStateOrdered : uint16_t {
    Unique = 0,
    Resident = 2,
    Resolved = 3,
    Retired = 4,
    Faded = 8,
    Open = 5,
    Authoritative = 6,
    Duplicate = 14,
    Ready = 16,
    Idle = 9,
    Lost = 10,
    Visible = 11,
    Acked = 48,
    Corrected = 52,
    Interpolated = 56,
    Queued = 60,
    Occluded = 32,
    Kinematic = 17
};
inline const char* toString(NodeStateOrdered v) {
    switch (v) {
        case NodeStateOrdered::Unique: return "Unique";
        case NodeStateOrdered::Resident: return "Resident";
        case NodeStateOrdered::Resolved: return "Resolved";
        case NodeStateOrdered::Retired: return "Retired";
        case NodeStateOrdered::Faded: return "Faded";
        case NodeStateOrdered::Open: return "Open";
        case NodeStateOrdered::Authoritative: return "Authoritative";
        case NodeStateOrdered::Duplicate: return "Duplicate";
        case NodeStateOrdered::Ready: return "Ready";
        case NodeStateOrdered::Idle: return "Idle";
        case NodeStateOrdered::Lost: return "Lost";
        case NodeStateOrdered::Visible: return "Visible";
        case NodeStateOrdered::Acked: return "Acked";
        case NodeStateOrdered::Corrected: return "Corrected";
        case NodeStateOrdered::Interpolated: return "Interpolated";
        case NodeStateOrdered::Queued: return "Queued";
        case NodeStateOrdered::Occluded: return "Occluded";
        case NodeStateOrdered::Kinematic: return "Kinematic";
    }
    return "?";
}

// GlyphLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemGlyphLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveGlyphLayout(ItemGlyphLayout* items, size_t n, float avail, float gap = 0.0f) {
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

// InputLayoutOrdered: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemInputLayoutOrdered { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveInputLayoutOrdered(ItemInputLayoutOrdered* items, size_t n, float avail, float gap = 2.0f) {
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

// ShardDecoderLinear: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ShardDecoderLinear {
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

// TileLayoutMt: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemTileLayoutMt { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveTileLayoutMt(ItemTileLayoutMt* items, size_t n, float avail, float gap = 0.0f) {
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
