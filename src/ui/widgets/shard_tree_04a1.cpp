// src/ui/widgets/shard_tree_04a1.cpp
// ath engine 41.30-beta -- ui/widgets
#include <utility>
#include <cstdlib>
#include <atomic>
#include <thread>
#include <cstddef>
#include <vector>

namespace ath::ui {

static constexpr const char* kBuild_04a1 = "41.30-beta";

// ContactLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemContactLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveContactLayout(ItemContactLayout* items, size_t n, float avail, float gap = 0.0f) {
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

// InputDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct InputDecoder {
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

// TokenLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemTokenLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveTokenLayout(ItemTokenLayout* items, size_t n, float avail, float gap = 4.0f) {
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

// BucketLayoutOrdered: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBucketLayoutOrdered { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBucketLayoutOrdered(ItemBucketLayoutOrdered* items, size_t n, float avail, float gap = 8.0f) {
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

// FenceTableStable: reflected CRC table for polynomial 0x0A91C779.
static const uint32_t kFenceTableStable[256] = {
    0x00000000u, 0x0F1BD21Au, 0x0B142AC7u, 0x040FF8DDu, 0x030BDB7Du, 0x0C100967u,
    0x081FF1BAu, 0x070423A0u, 0x0617B6FAu, 0x090C64E0u, 0x0D039C3Du, 0x02184E27u,
    0x051C6D87u, 0x0A07BF9Du, 0x0E084740u, 0x0113955Au, 0x0C2F6DF4u, 0x0334BFEEu,
    0x073B4733u, 0x08209529u, 0x0F24B689u, 0x003F6493u, 0x04309C4Eu, 0x0B2B4E54u,
    0x0A38DB0Eu, 0x05230914u, 0x012CF1C9u, 0x0E3723D3u, 0x09330073u, 0x0628D269u,
    0x02272AB4u, 0x0D3CF8AEu, 0x0D7D551Bu, 0x02668701u, 0x06697FDCu, 0x0972ADC6u,
    0x0E768E66u, 0x016D5C7Cu, 0x0562A4A1u, 0x0A7976BBu, 0x0B6AE3E1u, 0x047131FBu,
    0x007EC926u, 0x0F651B3Cu, 0x0861389Cu, 0x077AEA86u, 0x0375125Bu, 0x0C6EC041u,
    0x015238EFu, 0x0E49EAF5u, 0x0A461228u, 0x055DC032u, 0x0259E392u, 0x0D423188u,
    0x094DC955u, 0x06561B4Fu, 0x07458E15u, 0x085E5C0Fu, 0x0C51A4D2u, 0x034A76C8u,
    0x044E5568u, 0x0B558772u, 0x0F5A7FAFu, 0x0041ADB5u, 0x0FD924C5u, 0x00C2F6DFu,
    0x04CD0E02u, 0x0BD6DC18u, 0x0CD2FFB8u, 0x03C92DA2u, 0x07C6D57Fu, 0x08DD0765u,
    0x09CE923Fu, 0x06D54025u, 0x02DAB8F8u, 0x0DC16AE2u, 0x0AC54942u, 0x05DE9B58u,
    0x01D16385u, 0x0ECAB19Fu, 0x03F64931u, 0x0CED9B2Bu, 0x08E263F6u, 0x07F9B1ECu,
    0x00FD924Cu, 0x0FE64056u, 0x0BE9B88Bu, 0x04F26A91u, 0x05E1FFCBu, 0x0AFA2DD1u,
    0x0EF5D50Cu, 0x01EE0716u, 0x06EA24B6u, 0x09F1F6ACu, 0x0DFE0E71u, 0x02E5DC6Bu,
    0x02A471DEu, 0x0DBFA3C4u, 0x09B05B19u, 0x06AB8903u, 0x01AFAAA3u, 0x0EB478B9u,
    0x0ABB8064u, 0x05A0527Eu, 0x04B3C724u, 0x0BA8153Eu, 0x0FA7EDE3u, 0x00BC3FF9u,
    0x07B81C59u, 0x08A3CE43u, 0x0CAC369Eu, 0x03B7E484u, 0x0E8B1C2Au, 0x0190CE30u,
    0x059F36EDu, 0x0A84E4F7u, 0x0D80C757u, 0x029B154Du, 0x0694ED90u, 0x098F3F8Au,
    0x089CAAD0u, 0x078778CAu, 0x03888017u, 0x0C93520Du, 0x0B9771ADu, 0x048CA3B7u,
    0x00835B6Au, 0x0F988970u, 0x0A91C779u, 0x058A1563u, 0x0185EDBEu, 0x0E9E3FA4u,
    0x099A1C04u, 0x0681CE1Eu, 0x028E36C3u, 0x0D95E4D9u, 0x0C867183u, 0x039DA399u,
    0x07925B44u, 0x0889895Eu, 0x0F8DAAFEu, 0x009678E4u, 0x04998039u, 0x0B825223u,
    0x06BEAA8Du, 0x09A57897u, 0x0DAA804Au, 0x02B15250u, 0x05B571F0u, 0x0AAEA3EAu,
    0x0EA15B37u, 0x01BA892Du, 0x00A91C77u, 0x0FB2CE6Du, 0x0BBD36B0u, 0x04A6E4AAu,
    0x03A2C70Au, 0x0CB91510u, 0x08B6EDCDu, 0x07AD3FD7u, 0x07EC9262u, 0x08F74078u,
    0x0CF8B8A5u, 0x03E36ABFu, 0x04E7491Fu, 0x0BFC9B05u, 0x0FF363D8u, 0x00E8B1C2u,
    0x01FB2498u, 0x0EE0F682u, 0x0AEF0E5Fu, 0x05F4DC45u, 0x02F0FFE5u, 0x0DEB2DFFu,
    0x09E4D522u, 0x06FF0738u, 0x0BC3FF96u, 0x04D82D8Cu, 0x00D7D551u, 0x0FCC074Bu,
    0x08C824EBu, 0x07D3F6F1u, 0x03DC0E2Cu, 0x0CC7DC36u, 0x0DD4496Cu, 0x02CF9B76u,
    0x06C063ABu, 0x09DBB1B1u, 0x0EDF9211u, 0x01C4400Bu, 0x05CBB8D6u, 0x0AD06ACCu,
    0x0548E3BCu, 0x0A5331A6u, 0x0E5CC97Bu, 0x01471B61u, 0x064338C1u, 0x0958EADBu,
    0x0D571206u, 0x024CC01Cu, 0x035F5546u, 0x0C44875Cu, 0x084B7F81u, 0x0750AD9Bu,
    0x00548E3Bu, 0x0F4F5C21u, 0x0B40A4FCu, 0x045B76E6u, 0x09678E48u, 0x067C5C52u,
    0x0273A48Fu, 0x0D687695u, 0x0A6C5535u, 0x0577872Fu, 0x01787FF2u, 0x0E63ADE8u,
    0x0F7038B2u, 0x006BEAA8u, 0x04641275u, 0x0B7FC06Fu, 0x0C7BE3CFu, 0x036031D5u,
    0x076FC908u, 0x08741B12u, 0x0835B6A7u, 0x072E64BDu, 0x03219C60u, 0x0C3A4E7Au,
    0x0B3E6DDAu, 0x0425BFC0u, 0x002A471Du, 0x0F319507u, 0x0E22005Du, 0x0139D247u,
    0x05362A9Au, 0x0A2DF880u, 0x0D29DB20u, 0x0232093Au, 0x063DF1E7u, 0x092623FDu,
    0x041ADB53u, 0x0B010949u, 0x0F0EF194u, 0x0015238Eu, 0x0711002Eu, 0x080AD234u,
    0x0C052AE9u, 0x031EF8F3u, 0x020D6DA9u, 0x0D16BFB3u, 0x0919476Eu, 0x06029574u,
    0x0106B6D4u, 0x0E1D64CEu, 0x0A129C13u, 0x05094E09u,
};
inline uint32_t crcFenceTableStable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFenceTableStable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// FenceDecoderPacked: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct FenceDecoderPacked {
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

// ChannelLayoutOrdered: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemChannelLayoutOrdered { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveChannelLayoutOrdered(ItemChannelLayoutOrdered* items, size_t n, float avail, float gap = 4.0f) {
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

// ContactSink: ring of formatted log records; oldest overwritten when full.
class ContactSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[1024];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// BucketSink: ring of formatted log records; oldest overwritten when full.
class BucketSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[200]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// CursorLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemCursorLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveCursorLayout(ItemCursorLayout* items, size_t n, float avail, float gap = 8.0f) {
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

// AnchorLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemAnchorLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveAnchorLayout(ItemAnchorLayout* items, size_t n, float avail, float gap = 0.0f) {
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

// TicketLayoutMt: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemTicketLayoutMt { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveTicketLayoutMt(ItemTicketLayoutMt* items, size_t n, float avail, float gap = 4.0f) {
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

// VoiceDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct VoiceDecoder {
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

// IslandLayoutFast: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemIslandLayoutFast { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveIslandLayoutFast(ItemIslandLayoutFast* items, size_t n, float avail, float gap = 8.0f) {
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

// PixelDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct PixelDecoder {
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

// ContactLayoutLite: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemContactLayoutLite { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveContactLayoutLite(ItemContactLayoutLite* items, size_t n, float avail, float gap = 2.0f) {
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

// ChunkTableEx: reflected CRC table for polynomial 0xEB46BA55.
static const uint32_t kChunkTableEx[256] = {
    0x00000000u, 0xC9DE61C5u, 0x4531B721u, 0x8CEFD6E4u, 0x8A636E42u, 0x43BD0F87u,
    0xCF52D963u, 0x068CB8A6u, 0xC24BA82Fu, 0x0B95C9EAu, 0x877A1F0Eu, 0x4EA47ECBu,
    0x4828C66Du, 0x81F6A7A8u, 0x0D19714Cu, 0xC4C71089u, 0x521A24F5u, 0x9BC44530u,
    0x172B93D4u, 0xDEF5F211u, 0xD8794AB7u, 0x11A72B72u, 0x9D48FD96u, 0x54969C53u,
    0x90518CDAu, 0x598FED1Fu, 0xD5603BFBu, 0x1CBE5A3Eu, 0x1A32E298u, 0xD3EC835Du,
    0x5F0355B9u, 0x96DD347Cu, 0xA43449EAu, 0x6DEA282Fu, 0xE105FECBu, 0x28DB9F0Eu,
    0x2E5727A8u, 0xE789466Du, 0x6B669089u, 0xA2B8F14Cu, 0x667FE1C5u, 0xAFA18000u,
    0x234E56E4u, 0xEA903721u, 0xEC1C8F87u, 0x25C2EE42u, 0xA92D38A6u, 0x60F35963u,
    0xF62E6D1Fu, 0x3FF00CDAu, 0xB31FDA3Eu, 0x7AC1BBFBu, 0x7C4D035Du, 0xB5936298u,
    0x397CB47Cu, 0xF0A2D5B9u, 0x3465C530u, 0xFDBBA4F5u, 0x71547211u, 0xB88A13D4u,
    0xBE06AB72u, 0x77D8CAB7u, 0xFB371C53u, 0x32E97D96u, 0x9EE5E77Fu, 0x573B86BAu,
    0xDBD4505Eu, 0x120A319Bu, 0x1486893Du, 0xDD58E8F8u, 0x51B73E1Cu, 0x98695FD9u,
    0x5CAE4F50u, 0x95702E95u, 0x199FF871u, 0xD04199B4u, 0xD6CD2112u, 0x1F1340D7u,
    0x93FC9633u, 0x5A22F7F6u, 0xCCFFC38Au, 0x0521A24Fu, 0x89CE74ABu, 0x4010156Eu,
    0x469CADC8u, 0x8F42CC0Du, 0x03AD1AE9u, 0xCA737B2Cu, 0x0EB46BA5u, 0xC76A0A60u,
    0x4B85DC84u, 0x825BBD41u, 0x84D705E7u, 0x4D096422u, 0xC1E6B2C6u, 0x0838D303u,
    0x3AD1AE95u, 0xF30FCF50u, 0x7FE019B4u, 0xB63E7871u, 0xB0B2C0D7u, 0x796CA112u,
    0xF58377F6u, 0x3C5D1633u, 0xF89A06BAu, 0x3144677Fu, 0xBDABB19Bu, 0x7475D05Eu,
    0x72F968F8u, 0xBB27093Du, 0x37C8DFD9u, 0xFE16BE1Cu, 0x68CB8A60u, 0xA115EBA5u,
    0x2DFA3D41u, 0xE4245C84u, 0xE2A8E422u, 0x2B7685E7u, 0xA7995303u, 0x6E4732C6u,
    0xAA80224Fu, 0x635E438Au, 0xEFB1956Eu, 0x266FF4ABu, 0x20E34C0Du, 0xE93D2DC8u,
    0x65D2FB2Cu, 0xAC0C9AE9u, 0xEB46BA55u, 0x2298DB90u, 0xAE770D74u, 0x67A96CB1u,
    0x6125D417u, 0xA8FBB5D2u, 0x24146336u, 0xEDCA02F3u, 0x290D127Au, 0xE0D373BFu,
    0x6C3CA55Bu, 0xA5E2C49Eu, 0xA36E7C38u, 0x6AB01DFDu, 0xE65FCB19u, 0x2F81AADCu,
    0xB95C9EA0u, 0x7082FF65u, 0xFC6D2981u, 0x35B34844u, 0x333FF0E2u, 0xFAE19127u,
    0x760E47C3u, 0xBFD02606u, 0x7B17368Fu, 0xB2C9574Au, 0x3E2681AEu, 0xF7F8E06Bu,
    0xF17458CDu, 0x38AA3908u, 0xB445EFECu, 0x7D9B8E29u, 0x4F72F3BFu, 0x86AC927Au,
    0x0A43449Eu, 0xC39D255Bu, 0xC5119DFDu, 0x0CCFFC38u, 0x80202ADCu, 0x49FE4B19u,
    0x8D395B90u, 0x44E73A55u, 0xC808ECB1u, 0x01D68D74u, 0x075A35D2u, 0xCE845417u,
    0x426B82F3u, 0x8BB5E336u, 0x1D68D74Au, 0xD4B6B68Fu, 0x5859606Bu, 0x918701AEu,
    0x970BB908u, 0x5ED5D8CDu, 0xD23A0E29u, 0x1BE46FECu, 0xDF237F65u, 0x16FD1EA0u,
    0x9A12C844u, 0x53CCA981u, 0x55401127u, 0x9C9E70E2u, 0x1071A606u, 0xD9AFC7C3u,
    0x75A35D2Au, 0xBC7D3CEFu, 0x3092EA0Bu, 0xF94C8BCEu, 0xFFC03368u, 0x361E52ADu,
    0xBAF18449u, 0x732FE58Cu, 0xB7E8F505u, 0x7E3694C0u, 0xF2D94224u, 0x3B0723E1u,
    0x3D8B9B47u, 0xF455FA82u, 0x78BA2C66u, 0xB1644DA3u, 0x27B979DFu, 0xEE67181Au,
    0x6288CEFEu, 0xAB56AF3Bu, 0xADDA179Du, 0x64047658u, 0xE8EBA0BCu, 0x2135C179u,
    0xE5F2D1F0u, 0x2C2CB035u, 0xA0C366D1u, 0x691D0714u, 0x6F91BFB2u, 0xA64FDE77u,
    0x2AA00893u, 0xE37E6956u, 0xD19714C0u, 0x18497505u, 0x94A6A3E1u, 0x5D78C224u,
    0x5BF47A82u, 0x922A1B47u, 0x1EC5CDA3u, 0xD71BAC66u, 0x13DCBCEFu, 0xDA02DD2Au,
    0x56ED0BCEu, 0x9F336A0Bu, 0x99BFD2ADu, 0x5061B368u, 0xDC8E658Cu, 0x15500449u,
    0x838D3035u, 0x4A5351F0u, 0xC6BC8714u, 0x0F62E6D1u, 0x09EE5E77u, 0xC0303FB2u,
    0x4CDFE956u, 0x85018893u, 0x41C6981Au, 0x8818F9DFu, 0x04F72F3Bu, 0xCD294EFEu,
    0xCBA5F658u, 0x027B979Du, 0x8E944179u, 0x474A20BCu,
};
inline uint32_t crcChunkTableEx(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChunkTableEx[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// FrameLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemFrameLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveFrameLayout(ItemFrameLayout* items, size_t n, float avail, float gap = 2.0f) {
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

// SpanLayoutFast: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemSpanLayoutFast { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveSpanLayoutFast(ItemSpanLayoutFast* items, size_t n, float avail, float gap = 2.0f) {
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

// GlyphDecoderLocal: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct GlyphDecoderLocal {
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

// CellDecoderMt: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct CellDecoderMt {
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

enum class IslandModeShared : uint16_t {
    Streaming = 0,
    Open = 4,
    Faded = 5,
    Stalled = 3,
    Queued = 16,
    Predicted = 6,
    Resolved = 12,
    Duplicate = 14,
    Authoritative = 17,
    Kinematic = 18,
    Static = 20,
    Dirty = 22,
    Ducked = 24,
    Resident = 26,
    Late = 15,
    Awake = 19,
    Clean = 21,
    Unreliable = 68,
    Looping = 23,
    Sleeping = 38,
    Visible = 80,
    Sensor = 42,
    Shared = 25,
    Occluded = 27,
    Interpolated = 28,
    Corrected = 29,
    Sequenced = 52,
    Trigger = 108,
    Ordered = 56,
    Dynamic = 116,
    Locked = 30,
    Culled = 62,
    Evicted = 64,
    None = 66,
    Staged = 136,
    Ready = 140,
    Reliable = 36,
    OneShot = 74,
    Pending = 76,
    Muted = 78
};
inline const char* toString(IslandModeShared v) {
    switch (v) {
        case IslandModeShared::Streaming: return "Streaming";
        case IslandModeShared::Open: return "Open";
        case IslandModeShared::Faded: return "Faded";
        case IslandModeShared::Stalled: return "Stalled";
        case IslandModeShared::Queued: return "Queued";
        case IslandModeShared::Predicted: return "Predicted";
        case IslandModeShared::Resolved: return "Resolved";
        case IslandModeShared::Duplicate: return "Duplicate";
        case IslandModeShared::Authoritative: return "Authoritative";
        case IslandModeShared::Kinematic: return "Kinematic";
        case IslandModeShared::Static: return "Static";
        case IslandModeShared::Dirty: return "Dirty";
        case IslandModeShared::Ducked: return "Ducked";
        case IslandModeShared::Resident: return "Resident";
        case IslandModeShared::Late: return "Late";
        case IslandModeShared::Awake: return "Awake";
        case IslandModeShared::Clean: return "Clean";
        case IslandModeShared::Unreliable: return "Unreliable";
        case IslandModeShared::Looping: return "Looping";
        case IslandModeShared::Sleeping: return "Sleeping";
        case IslandModeShared::Visible: return "Visible";
        case IslandModeShared::Sensor: return "Sensor";
        case IslandModeShared::Shared: return "Shared";
        case IslandModeShared::Occluded: return "Occluded";
        case IslandModeShared::Interpolated: return "Interpolated";
        case IslandModeShared::Corrected: return "Corrected";
        case IslandModeShared::Sequenced: return "Sequenced";
        case IslandModeShared::Trigger: return "Trigger";
        case IslandModeShared::Ordered: return "Ordered";
        case IslandModeShared::Dynamic: return "Dynamic";
        case IslandModeShared::Locked: return "Locked";
        case IslandModeShared::Culled: return "Culled";
        case IslandModeShared::Evicted: return "Evicted";
        case IslandModeShared::None: return "None";
        case IslandModeShared::Staged: return "Staged";
        case IslandModeShared::Ready: return "Ready";
        case IslandModeShared::Reliable: return "Reliable";
        case IslandModeShared::OneShot: return "OneShot";
        case IslandModeShared::Pending: return "Pending";
        case IslandModeShared::Muted: return "Muted";
    }
    return "?";
}

// LaneDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct LaneDecoder {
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

// SpanLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemSpanLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveSpanLayout(ItemSpanLayout* items, size_t n, float avail, float gap = 8.0f) {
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

// FenceVec: 3-component vector helpers.
struct FenceVec { float x, y, z; };
inline FenceVec operator+(FenceVec a, FenceVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline FenceVec operator-(FenceVec a, FenceVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline FenceVec operator*(FenceVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(FenceVec a, FenceVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline FenceVec cross(FenceVec a, FenceVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(FenceVec a) { return std::sqrt(dot(a, a)); }
inline FenceVec normalize(FenceVec a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : FenceVec{0, 0, 0}; }
inline FenceVec lerp(FenceVec a, FenceVec b, float t) { return a + (b - a) * t; }

// ProbeLayoutEx: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemProbeLayoutEx { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveProbeLayoutEx(ItemProbeLayoutEx* items, size_t n, float avail, float gap = 2.0f) {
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

} // namespace ath::ui
