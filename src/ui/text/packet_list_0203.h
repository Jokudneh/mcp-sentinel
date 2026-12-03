// src/ui/text/packet_list_0203.h
// ath engine 41.30-beta -- ui/text
#pragma once
#include <atomic>
#include <string>
#include <utility>
#include <cstdint>
#include <cstdlib>
#include <algorithm>

namespace ath::ui {

static constexpr const char* kBuild_0203 = "41.30-beta";

// PacketDecoderEx: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct PacketDecoderEx {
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

// FrameTableStable: reflected CRC table for polynomial 0xA229F877.
static const uint32_t kFrameTableStable[256] = {
    0x00000000u, 0x469D3724u, 0x8D3A6E48u, 0xCBA7596Cu, 0x5E272C7Fu, 0x18BA1B5Bu,
    0xD31D4237u, 0x95807513u, 0xBC4E58FEu, 0xFAD36FDAu, 0x317436B6u, 0x77E90192u,
    0xE2697481u, 0xA4F443A5u, 0x6F531AC9u, 0x29CE2DEDu, 0x3CCF4113u, 0x7A527637u,
    0xB1F52F5Bu, 0xF768187Fu, 0x62E86D6Cu, 0x24755A48u, 0xEFD20324u, 0xA94F3400u,
    0x808119EDu, 0xC61C2EC9u, 0x0DBB77A5u, 0x4B264081u, 0xDEA63592u, 0x983B02B6u,
    0x539C5BDAu, 0x15016CFEu, 0x799E8226u, 0x3F03B502u, 0xF4A4EC6Eu, 0xB239DB4Au,
    0x27B9AE59u, 0x6124997Du, 0xAA83C011u, 0xEC1EF735u, 0xC5D0DAD8u, 0x834DEDFCu,
    0x48EAB490u, 0x0E7783B4u, 0x9BF7F6A7u, 0xDD6AC183u, 0x16CD98EFu, 0x5050AFCBu,
    0x4551C335u, 0x03CCF411u, 0xC86BAD7Du, 0x8EF69A59u, 0x1B76EF4Au, 0x5DEBD86Eu,
    0x964C8102u, 0xD0D1B626u, 0xF91F9BCBu, 0xBF82ACEFu, 0x7425F583u, 0x32B8C2A7u,
    0xA738B7B4u, 0xE1A58090u, 0x2A02D9FCu, 0x6C9FEED8u, 0xF33D044Cu, 0xB5A03368u,
    0x7E076A04u, 0x389A5D20u, 0xAD1A2833u, 0xEB871F17u, 0x2020467Bu, 0x66BD715Fu,
    0x4F735CB2u, 0x09EE6B96u, 0xC24932FAu, 0x84D405DEu, 0x115470CDu, 0x57C947E9u,
    0x9C6E1E85u, 0xDAF329A1u, 0xCFF2455Fu, 0x896F727Bu, 0x42C82B17u, 0x04551C33u,
    0x91D56920u, 0xD7485E04u, 0x1CEF0768u, 0x5A72304Cu, 0x73BC1DA1u, 0x35212A85u,
    0xFE8673E9u, 0xB81B44CDu, 0x2D9B31DEu, 0x6B0606FAu, 0xA0A15F96u, 0xE63C68B2u,
    0x8AA3866Au, 0xCC3EB14Eu, 0x0799E822u, 0x4104DF06u, 0xD484AA15u, 0x92199D31u,
    0x59BEC45Du, 0x1F23F379u, 0x36EDDE94u, 0x7070E9B0u, 0xBBD7B0DCu, 0xFD4A87F8u,
    0x68CAF2EBu, 0x2E57C5CFu, 0xE5F09CA3u, 0xA36DAB87u, 0xB66CC779u, 0xF0F1F05Du,
    0x3B56A931u, 0x7DCB9E15u, 0xE84BEB06u, 0xAED6DC22u, 0x6571854Eu, 0x23ECB26Au,
    0x0A229F87u, 0x4CBFA8A3u, 0x8718F1CFu, 0xC185C6EBu, 0x5405B3F8u, 0x129884DCu,
    0xD93FDDB0u, 0x9FA2EA94u, 0xA229F877u, 0xE4B4CF53u, 0x2F13963Fu, 0x698EA11Bu,
    0xFC0ED408u, 0xBA93E32Cu, 0x7134BA40u, 0x37A98D64u, 0x1E67A089u, 0x58FA97ADu,
    0x935DCEC1u, 0xD5C0F9E5u, 0x40408CF6u, 0x06DDBBD2u, 0xCD7AE2BEu, 0x8BE7D59Au,
    0x9EE6B964u, 0xD87B8E40u, 0x13DCD72Cu, 0x5541E008u, 0xC0C1951Bu, 0x865CA23Fu,
    0x4DFBFB53u, 0x0B66CC77u, 0x22A8E19Au, 0x6435D6BEu, 0xAF928FD2u, 0xE90FB8F6u,
    0x7C8FCDE5u, 0x3A12FAC1u, 0xF1B5A3ADu, 0xB7289489u, 0xDBB77A51u, 0x9D2A4D75u,
    0x568D1419u, 0x1010233Du, 0x8590562Eu, 0xC30D610Au, 0x08AA3866u, 0x4E370F42u,
    0x67F922AFu, 0x2164158Bu, 0xEAC34CE7u, 0xAC5E7BC3u, 0x39DE0ED0u, 0x7F4339F4u,
    0xB4E46098u, 0xF27957BCu, 0xE7783B42u, 0xA1E50C66u, 0x6A42550Au, 0x2CDF622Eu,
    0xB95F173Du, 0xFFC22019u, 0x34657975u, 0x72F84E51u, 0x5B3663BCu, 0x1DAB5498u,
    0xD60C0DF4u, 0x90913AD0u, 0x05114FC3u, 0x438C78E7u, 0x882B218Bu, 0xCEB616AFu,
    0x5114FC3Bu, 0x1789CB1Fu, 0xDC2E9273u, 0x9AB3A557u, 0x0F33D044u, 0x49AEE760u,
    0x8209BE0Cu, 0xC4948928u, 0xED5AA4C5u, 0xABC793E1u, 0x6060CA8Du, 0x26FDFDA9u,
    0xB37D88BAu, 0xF5E0BF9Eu, 0x3E47E6F2u, 0x78DAD1D6u, 0x6DDBBD28u, 0x2B468A0Cu,
    0xE0E1D360u, 0xA67CE444u, 0x33FC9157u, 0x7561A673u, 0xBEC6FF1Fu, 0xF85BC83Bu,
    0xD195E5D6u, 0x9708D2F2u, 0x5CAF8B9Eu, 0x1A32BCBAu, 0x8FB2C9A9u, 0xC92FFE8Du,
    0x0288A7E1u, 0x441590C5u, 0x288A7E1Du, 0x6E174939u, 0xA5B01055u, 0xE32D2771u,
    0x76AD5262u, 0x30306546u, 0xFB973C2Au, 0xBD0A0B0Eu, 0x94C426E3u, 0xD25911C7u,
    0x19FE48ABu, 0x5F637F8Fu, 0xCAE30A9Cu, 0x8C7E3DB8u, 0x47D964D4u, 0x014453F0u,
    0x14453F0Eu, 0x52D8082Au, 0x997F5146u, 0xDFE26662u, 0x4A621371u, 0x0CFF2455u,
    0xC7587D39u, 0x81C54A1Du, 0xA80B67F0u, 0xEE9650D4u, 0x253109B8u, 0x63AC3E9Cu,
    0xF62C4B8Fu, 0xB0B17CABu, 0x7B1625C7u, 0x3D8B12E3u,
};
inline uint32_t crcFrameTableStable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFrameTableStable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// PacketSink: ring of formatted log records; oldest overwritten when full.
class PacketSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[200]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// IslandLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemIslandLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveIslandLayout(ItemIslandLayout* items, size_t n, float avail, float gap = 8.0f) {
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
