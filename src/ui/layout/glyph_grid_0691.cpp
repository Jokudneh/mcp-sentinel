// src/ui/layout/glyph_grid_0691.cpp
// ath engine 41.30-beta -- ui/layout
#include <thread>
#include <mutex>
#include <cmath>
#include <vector>
#include <new>
#include <functional>
#include <atomic>
#include "ath/net/tile_heap_04f9.h"
#include "ath/ui/contact_index_07b9.h"

namespace ath::ui {

static constexpr const char* kBuild_0691 = "41.30-beta";

// HandleLayoutSparse: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemHandleLayoutSparse { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveHandleLayoutSparse(ItemHandleLayoutSparse* items, size_t n, float avail, float gap = 8.0f) {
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

// SocketDecoderShared: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct SocketDecoderShared {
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

// PixelSinkOrdered: ring of formatted log records; oldest overwritten when full.
class PixelSinkOrdered {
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

// SocketDecoderLite: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct SocketDecoderLite {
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

// RegionLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemRegionLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveRegionLayout(ItemRegionLayout* items, size_t n, float avail, float gap = 8.0f) {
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

// ContactLayoutDense: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemContactLayoutDense { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveContactLayoutDense(ItemContactLayoutDense* items, size_t n, float avail, float gap = 8.0f) {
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

inline uint32_t hashSocketMix(const void* data, size_t n, uint32_t seed = 0xA35C9FA7u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xBE8D8CE1u; k = (k << 11) | (k >> 21); k *= 0xA0A6A789u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x462366FAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xBE8D8CE1u; t = (t << 11) | (t >> 21); t *= 0xA0A6A789u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// VoiceTable: reflected CRC table for polynomial 0xEEDB40EF.
static const uint32_t kVoiceTable[256] = {
    0x00000000u, 0xD70B4B56u, 0x73A01773u, 0xA4AB5C25u, 0xE7402EE6u, 0x304B65B0u,
    0x94E03995u, 0x43EB72C3u, 0x1336DC13u, 0xC43D9745u, 0x6096CB60u, 0xB79D8036u,
    0xF476F2F5u, 0x237DB9A3u, 0x87D6E586u, 0x50DDAED0u, 0x266DB826u, 0xF166F370u,
    0x55CDAF55u, 0x82C6E403u, 0xC12D96C0u, 0x1626DD96u, 0xB28D81B3u, 0x6586CAE5u,
    0x355B6435u, 0xE2502F63u, 0x46FB7346u, 0x91F03810u, 0xD21B4AD3u, 0x05100185u,
    0xA1BB5DA0u, 0x76B016F6u, 0x4CDB704Cu, 0x9BD03B1Au, 0x3F7B673Fu, 0xE8702C69u,
    0xAB9B5EAAu, 0x7C9015FCu, 0xD83B49D9u, 0x0F30028Fu, 0x5FEDAC5Fu, 0x88E6E709u,
    0x2C4DBB2Cu, 0xFB46F07Au, 0xB8AD82B9u, 0x6FA6C9EFu, 0xCB0D95CAu, 0x1C06DE9Cu,
    0x6AB6C86Au, 0xBDBD833Cu, 0x1916DF19u, 0xCE1D944Fu, 0x8DF6E68Cu, 0x5AFDADDAu,
    0xFE56F1FFu, 0x295DBAA9u, 0x79801479u, 0xAE8B5F2Fu, 0x0A20030Au, 0xDD2B485Cu,
    0x9EC03A9Fu, 0x49CB71C9u, 0xED602DECu, 0x3A6B66BAu, 0x99B6E098u, 0x4EBDABCEu,
    0xEA16F7EBu, 0x3D1DBCBDu, 0x7EF6CE7Eu, 0xA9FD8528u, 0x0D56D90Du, 0xDA5D925Bu,
    0x8A803C8Bu, 0x5D8B77DDu, 0xF9202BF8u, 0x2E2B60AEu, 0x6DC0126Du, 0xBACB593Bu,
    0x1E60051Eu, 0xC96B4E48u, 0xBFDB58BEu, 0x68D013E8u, 0xCC7B4FCDu, 0x1B70049Bu,
    0x589B7658u, 0x8F903D0Eu, 0x2B3B612Bu, 0xFC302A7Du, 0xACED84ADu, 0x7BE6CFFBu,
    0xDF4D93DEu, 0x0846D888u, 0x4BADAA4Bu, 0x9CA6E11Du, 0x380DBD38u, 0xEF06F66Eu,
    0xD56D90D4u, 0x0266DB82u, 0xA6CD87A7u, 0x71C6CCF1u, 0x322DBE32u, 0xE526F564u,
    0x418DA941u, 0x9686E217u, 0xC65B4CC7u, 0x11500791u, 0xB5FB5BB4u, 0x62F010E2u,
    0x211B6221u, 0xF6102977u, 0x52BB7552u, 0x85B03E04u, 0xF30028F2u, 0x240B63A4u,
    0x80A03F81u, 0x57AB74D7u, 0x14400614u, 0xC34B4D42u, 0x67E01167u, 0xB0EB5A31u,
    0xE036F4E1u, 0x373DBFB7u, 0x9396E392u, 0x449DA8C4u, 0x0776DA07u, 0xD07D9151u,
    0x74D6CD74u, 0xA3DD8622u, 0xEEDB40EFu, 0x39D00BB9u, 0x9D7B579Cu, 0x4A701CCAu,
    0x099B6E09u, 0xDE90255Fu, 0x7A3B797Au, 0xAD30322Cu, 0xFDED9CFCu, 0x2AE6D7AAu,
    0x8E4D8B8Fu, 0x5946C0D9u, 0x1AADB21Au, 0xCDA6F94Cu, 0x690DA569u, 0xBE06EE3Fu,
    0xC8B6F8C9u, 0x1FBDB39Fu, 0xBB16EFBAu, 0x6C1DA4ECu, 0x2FF6D62Fu, 0xF8FD9D79u,
    0x5C56C15Cu, 0x8B5D8A0Au, 0xDB8024DAu, 0x0C8B6F8Cu, 0xA82033A9u, 0x7F2B78FFu,
    0x3CC00A3Cu, 0xEBCB416Au, 0x4F601D4Fu, 0x986B5619u, 0xA20030A3u, 0x750B7BF5u,
    0xD1A027D0u, 0x06AB6C86u, 0x45401E45u, 0x924B5513u, 0x36E00936u, 0xE1EB4260u,
    0xB136ECB0u, 0x663DA7E6u, 0xC296FBC3u, 0x159DB095u, 0x5676C256u, 0x817D8900u,
    0x25D6D525u, 0xF2DD9E73u, 0x846D8885u, 0x5366C3D3u, 0xF7CD9FF6u, 0x20C6D4A0u,
    0x632DA663u, 0xB426ED35u, 0x108DB110u, 0xC786FA46u, 0x975B5496u, 0x40501FC0u,
    0xE4FB43E5u, 0x33F008B3u, 0x701B7A70u, 0xA7103126u, 0x03BB6D03u, 0xD4B02655u,
    0x776DA077u, 0xA066EB21u, 0x04CDB704u, 0xD3C6FC52u, 0x902D8E91u, 0x4726C5C7u,
    0xE38D99E2u, 0x3486D2B4u, 0x645B7C64u, 0xB3503732u, 0x17FB6B17u, 0xC0F02041u,
    0x831B5282u, 0x541019D4u, 0xF0BB45F1u, 0x27B00EA7u, 0x51001851u, 0x860B5307u,
    0x22A00F22u, 0xF5AB4474u, 0xB64036B7u, 0x614B7DE1u, 0xC5E021C4u, 0x12EB6A92u,
    0x4236C442u, 0x953D8F14u, 0x3196D331u, 0xE69D9867u, 0xA576EAA4u, 0x727DA1F2u,
    0xD6D6FDD7u, 0x01DDB681u, 0x3BB6D03Bu, 0xECBD9B6Du, 0x4816C748u, 0x9F1D8C1Eu,
    0xDCF6FEDDu, 0x0BFDB58Bu, 0xAF56E9AEu, 0x785DA2F8u, 0x28800C28u, 0xFF8B477Eu,
    0x5B201B5Bu, 0x8C2B500Du, 0xCFC022CEu, 0x18CB6998u, 0xBC6035BDu, 0x6B6B7EEBu,
    0x1DDB681Du, 0xCAD0234Bu, 0x6E7B7F6Eu, 0xB9703438u, 0xFA9B46FBu, 0x2D900DADu,
    0x893B5188u, 0x5E301ADEu, 0x0EEDB40Eu, 0xD9E6FF58u, 0x7D4DA37Du, 0xAA46E82Bu,
    0xE9AD9AE8u, 0x3EA6D1BEu, 0x9A0D8D9Bu, 0x4D06C6CDu,
};
inline uint32_t crcVoiceTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kVoiceTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// RegionDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct RegionDecoder {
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

// EpochTable: reflected CRC table for polynomial 0x47114859.
static const uint32_t kEpochTable[256] = {
    0x00000000u, 0x40CAB12Fu, 0x0FB7F2EDu, 0x4F7D43C2u, 0x1F6FE5DAu, 0x5FA554F5u,
    0x10D81737u, 0x5012A618u, 0x3EDFCBB4u, 0x7E157A9Bu, 0x31683959u, 0x71A28876u,
    0x21B02E6Eu, 0x617A9F41u, 0x2E07DC83u, 0x6ECD6DACu, 0x7DBF9768u, 0x3D752647u,
    0x72086585u, 0x32C2D4AAu, 0x62D072B2u, 0x221AC39Du, 0x6D67805Fu, 0x2DAD3170u,
    0x43605CDCu, 0x03AAEDF3u, 0x4CD7AE31u, 0x0C1D1F1Eu, 0x5C0FB906u, 0x1CC50829u,
    0x53B84BEBu, 0x1372FAC4u, 0x755DBE63u, 0x35970F4Cu, 0x7AEA4C8Eu, 0x3A20FDA1u,
    0x6A325BB9u, 0x2AF8EA96u, 0x6585A954u, 0x254F187Bu, 0x4B8275D7u, 0x0B48C4F8u,
    0x4435873Au, 0x04FF3615u, 0x54ED900Du, 0x14272122u, 0x5B5A62E0u, 0x1B90D3CFu,
    0x08E2290Bu, 0x48289824u, 0x0755DBE6u, 0x479F6AC9u, 0x178DCCD1u, 0x57477DFEu,
    0x183A3E3Cu, 0x58F08F13u, 0x363DE2BFu, 0x76F75390u, 0x398A1052u, 0x7940A17Du,
    0x29520765u, 0x6998B64Au, 0x26E5F588u, 0x662F44A7u, 0x6499EC75u, 0x24535D5Au,
    0x6B2E1E98u, 0x2BE4AFB7u, 0x7BF609AFu, 0x3B3CB880u, 0x7441FB42u, 0x348B4A6Du,
    0x5A4627C1u, 0x1A8C96EEu, 0x55F1D52Cu, 0x153B6403u, 0x4529C21Bu, 0x05E37334u,
    0x4A9E30F6u, 0x0A5481D9u, 0x19267B1Du, 0x59ECCA32u, 0x169189F0u, 0x565B38DFu,
    0x06499EC7u, 0x46832FE8u, 0x09FE6C2Au, 0x4934DD05u, 0x27F9B0A9u, 0x67330186u,
    0x284E4244u, 0x6884F36Bu, 0x38965573u, 0x785CE45Cu, 0x3721A79Eu, 0x77EB16B1u,
    0x11C45216u, 0x510EE339u, 0x1E73A0FBu, 0x5EB911D4u, 0x0EABB7CCu, 0x4E6106E3u,
    0x011C4521u, 0x41D6F40Eu, 0x2F1B99A2u, 0x6FD1288Du, 0x20AC6B4Fu, 0x6066DA60u,
    0x30747C78u, 0x70BECD57u, 0x3FC38E95u, 0x7F093FBAu, 0x6C7BC57Eu, 0x2CB17451u,
    0x63CC3793u, 0x230686BCu, 0x731420A4u, 0x33DE918Bu, 0x7CA3D249u, 0x3C696366u,
    0x52A40ECAu, 0x126EBFE5u, 0x5D13FC27u, 0x1DD94D08u, 0x4DCBEB10u, 0x0D015A3Fu,
    0x427C19FDu, 0x02B6A8D2u, 0x47114859u, 0x07DBF976u, 0x48A6BAB4u, 0x086C0B9Bu,
    0x587EAD83u, 0x18B41CACu, 0x57C95F6Eu, 0x1703EE41u, 0x79CE83EDu, 0x390432C2u,
    0x76797100u, 0x36B3C02Fu, 0x66A16637u, 0x266BD718u, 0x691694DAu, 0x29DC25F5u,
    0x3AAEDF31u, 0x7A646E1Eu, 0x35192DDCu, 0x75D39CF3u, 0x25C13AEBu, 0x650B8BC4u,
    0x2A76C806u, 0x6ABC7929u, 0x04711485u, 0x44BBA5AAu, 0x0BC6E668u, 0x4B0C5747u,
    0x1B1EF15Fu, 0x5BD44070u, 0x14A903B2u, 0x5463B29Du, 0x324CF63Au, 0x72864715u,
    0x3DFB04D7u, 0x7D31B5F8u, 0x2D2313E0u, 0x6DE9A2CFu, 0x2294E10Du, 0x625E5022u,
    0x0C933D8Eu, 0x4C598CA1u, 0x0324CF63u, 0x43EE7E4Cu, 0x13FCD854u, 0x5336697Bu,
    0x1C4B2AB9u, 0x5C819B96u, 0x4FF36152u, 0x0F39D07Du, 0x404493BFu, 0x008E2290u,
    0x509C8488u, 0x105635A7u, 0x5F2B7665u, 0x1FE1C74Au, 0x712CAAE6u, 0x31E61BC9u,
    0x7E9B580Bu, 0x3E51E924u, 0x6E434F3Cu, 0x2E89FE13u, 0x61F4BDD1u, 0x213E0CFEu,
    0x2388A42Cu, 0x63421503u, 0x2C3F56C1u, 0x6CF5E7EEu, 0x3CE741F6u, 0x7C2DF0D9u,
    0x3350B31Bu, 0x739A0234u, 0x1D576F98u, 0x5D9DDEB7u, 0x12E09D75u, 0x522A2C5Au,
    0x02388A42u, 0x42F23B6Du, 0x0D8F78AFu, 0x4D45C980u, 0x5E373344u, 0x1EFD826Bu,
    0x5180C1A9u, 0x114A7086u, 0x4158D69Eu, 0x019267B1u, 0x4EEF2473u, 0x0E25955Cu,
    0x60E8F8F0u, 0x202249DFu, 0x6F5F0A1Du, 0x2F95BB32u, 0x7F871D2Au, 0x3F4DAC05u,
    0x7030EFC7u, 0x30FA5EE8u, 0x56D51A4Fu, 0x161FAB60u, 0x5962E8A2u, 0x19A8598Du,
    0x49BAFF95u, 0x09704EBAu, 0x460D0D78u, 0x06C7BC57u, 0x680AD1FBu, 0x28C060D4u,
    0x67BD2316u, 0x27779239u, 0x77653421u, 0x37AF850Eu, 0x78D2C6CCu, 0x381877E3u,
    0x2B6A8D27u, 0x6BA03C08u, 0x24DD7FCAu, 0x6417CEE5u, 0x340568FDu, 0x74CFD9D2u,
    0x3BB29A10u, 0x7B782B3Fu, 0x15B54693u, 0x557FF7BCu, 0x1A02B47Eu, 0x5AC80551u,
    0x0ADAA349u, 0x4A101266u, 0x056D51A4u, 0x45A7E08Bu,
};
inline uint32_t crcEpochTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEpochTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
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

// EpochVecPacked: 3-component vector helpers.
struct EpochVecPacked { float x, y, z; };
inline EpochVecPacked operator+(EpochVecPacked a, EpochVecPacked b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline EpochVecPacked operator-(EpochVecPacked a, EpochVecPacked b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline EpochVecPacked operator*(EpochVecPacked a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(EpochVecPacked a, EpochVecPacked b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline EpochVecPacked cross(EpochVecPacked a, EpochVecPacked b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(EpochVecPacked a) { return std::sqrt(dot(a, a)); }
inline EpochVecPacked normalize(EpochVecPacked a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : EpochVecPacked{0, 0, 0}; }
inline EpochVecPacked lerp(EpochVecPacked a, EpochVecPacked b, float t) { return a + (b - a) * t; }

// LayerTable: reflected CRC table for polynomial 0x4BC427A9.
static const uint32_t kLayerTable[256] = {
    0x00000000u, 0x7B8DC601u, 0x6093C351u, 0x1B1E0550u, 0x56AFC9F1u, 0x2D220FF0u,
    0x363C0AA0u, 0x4DB1CCA1u, 0x3AD7DCB1u, 0x415A1AB0u, 0x5A441FE0u, 0x21C9D9E1u,
    0x6C781540u, 0x17F5D341u, 0x0CEBD611u, 0x77661010u, 0x75AFB962u, 0x0E227F63u,
    0x153C7A33u, 0x6EB1BC32u, 0x23007093u, 0x588DB692u, 0x4393B3C2u, 0x381E75C3u,
    0x4F7865D3u, 0x34F5A3D2u, 0x2FEBA682u, 0x54666083u, 0x19D7AC22u, 0x625A6A23u,
    0x79446F73u, 0x02C9A972u, 0x7CD73D97u, 0x075AFB96u, 0x1C44FEC6u, 0x67C938C7u,
    0x2A78F466u, 0x51F53267u, 0x4AEB3737u, 0x3166F136u, 0x4600E126u, 0x3D8D2727u,
    0x26932277u, 0x5D1EE476u, 0x10AF28D7u, 0x6B22EED6u, 0x703CEB86u, 0x0BB12D87u,
    0x097884F5u, 0x72F542F4u, 0x69EB47A4u, 0x126681A5u, 0x5FD74D04u, 0x245A8B05u,
    0x3F448E55u, 0x44C94854u, 0x33AF5844u, 0x48229E45u, 0x533C9B15u, 0x28B15D14u,
    0x650091B5u, 0x1E8D57B4u, 0x059352E4u, 0x7E1E94E5u, 0x6E26347Du, 0x15ABF27Cu,
    0x0EB5F72Cu, 0x7538312Du, 0x3889FD8Cu, 0x43043B8Du, 0x581A3EDDu, 0x2397F8DCu,
    0x54F1E8CCu, 0x2F7C2ECDu, 0x34622B9Du, 0x4FEFED9Cu, 0x025E213Du, 0x79D3E73Cu,
    0x62CDE26Cu, 0x1940246Du, 0x1B898D1Fu, 0x60044B1Eu, 0x7B1A4E4Eu, 0x0097884Fu,
    0x4D2644EEu, 0x36AB82EFu, 0x2DB587BFu, 0x563841BEu, 0x215E51AEu, 0x5AD397AFu,
    0x41CD92FFu, 0x3A4054FEu, 0x77F1985Fu, 0x0C7C5E5Eu, 0x17625B0Eu, 0x6CEF9D0Fu,
    0x12F109EAu, 0x697CCFEBu, 0x7262CABBu, 0x09EF0CBAu, 0x445EC01Bu, 0x3FD3061Au,
    0x24CD034Au, 0x5F40C54Bu, 0x2826D55Bu, 0x53AB135Au, 0x48B5160Au, 0x3338D00Bu,
    0x7E891CAAu, 0x0504DAABu, 0x1E1ADFFBu, 0x659719FAu, 0x675EB088u, 0x1CD37689u,
    0x07CD73D9u, 0x7C40B5D8u, 0x31F17979u, 0x4A7CBF78u, 0x5162BA28u, 0x2AEF7C29u,
    0x5D896C39u, 0x2604AA38u, 0x3D1AAF68u, 0x46976969u, 0x0B26A5C8u, 0x70AB63C9u,
    0x6BB56699u, 0x1038A098u, 0x4BC427A9u, 0x3049E1A8u, 0x2B57E4F8u, 0x50DA22F9u,
    0x1D6BEE58u, 0x66E62859u, 0x7DF82D09u, 0x0675EB08u, 0x7113FB18u, 0x0A9E3D19u,
    0x11803849u, 0x6A0DFE48u, 0x27BC32E9u, 0x5C31F4E8u, 0x472FF1B8u, 0x3CA237B9u,
    0x3E6B9ECBu, 0x45E658CAu, 0x5EF85D9Au, 0x25759B9Bu, 0x68C4573Au, 0x1349913Bu,
    0x0857946Bu, 0x73DA526Au, 0x04BC427Au, 0x7F31847Bu, 0x642F812Bu, 0x1FA2472Au,
    0x52138B8Bu, 0x299E4D8Au, 0x328048DAu, 0x490D8EDBu, 0x37131A3Eu, 0x4C9EDC3Fu,
    0x5780D96Fu, 0x2C0D1F6Eu, 0x61BCD3CFu, 0x1A3115CEu, 0x012F109Eu, 0x7AA2D69Fu,
    0x0DC4C68Fu, 0x7649008Eu, 0x6D5705DEu, 0x16DAC3DFu, 0x5B6B0F7Eu, 0x20E6C97Fu,
    0x3BF8CC2Fu, 0x40750A2Eu, 0x42BCA35Cu, 0x3931655Du, 0x222F600Du, 0x59A2A60Cu,
    0x14136AADu, 0x6F9EACACu, 0x7480A9FCu, 0x0F0D6FFDu, 0x786B7FEDu, 0x03E6B9ECu,
    0x18F8BCBCu, 0x63757ABDu, 0x2EC4B61Cu, 0x5549701Du, 0x4E57754Du, 0x35DAB34Cu,
    0x25E213D4u, 0x5E6FD5D5u, 0x4571D085u, 0x3EFC1684u, 0x734DDA25u, 0x08C01C24u,
    0x13DE1974u, 0x6853DF75u, 0x1F35CF65u, 0x64B80964u, 0x7FA60C34u, 0x042BCA35u,
    0x499A0694u, 0x3217C095u, 0x2909C5C5u, 0x528403C4u, 0x504DAAB6u, 0x2BC06CB7u,
    0x30DE69E7u, 0x4B53AFE6u, 0x06E26347u, 0x7D6FA546u, 0x6671A016u, 0x1DFC6617u,
    0x6A9A7607u, 0x1117B006u, 0x0A09B556u, 0x71847357u, 0x3C35BFF6u, 0x47B879F7u,
    0x5CA67CA7u, 0x272BBAA6u, 0x59352E43u, 0x22B8E842u, 0x39A6ED12u, 0x422B2B13u,
    0x0F9AE7B2u, 0x741721B3u, 0x6F0924E3u, 0x1484E2E2u, 0x63E2F2F2u, 0x186F34F3u,
    0x037131A3u, 0x78FCF7A2u, 0x354D3B03u, 0x4EC0FD02u, 0x55DEF852u, 0x2E533E53u,
    0x2C9A9721u, 0x57175120u, 0x4C095470u, 0x37849271u, 0x7A355ED0u, 0x01B898D1u,
    0x1AA69D81u, 0x612B5B80u, 0x164D4B90u, 0x6DC08D91u, 0x76DE88C1u, 0x0D534EC0u,
    0x40E28261u, 0x3B6F4460u, 0x20714130u, 0x5BFC8731u,
};
inline uint32_t crcLayerTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLayerTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

enum class EpochStateOrdered : uint16_t {
    Ready = 0,
    Muted = 1,
    Culled = 8,
    Idle = 3,
    Visible = 4,
    Locked = 20,
    Static = 6,
    Active = 7,
    Reliable = 9,
    Sleeping = 10,
    Trigger = 11,
    None = 44
};
inline const char* toString(EpochStateOrdered v) {
    switch (v) {
        case EpochStateOrdered::Ready: return "Ready";
        case EpochStateOrdered::Muted: return "Muted";
        case EpochStateOrdered::Culled: return "Culled";
        case EpochStateOrdered::Idle: return "Idle";
        case EpochStateOrdered::Visible: return "Visible";
        case EpochStateOrdered::Locked: return "Locked";
        case EpochStateOrdered::Static: return "Static";
        case EpochStateOrdered::Active: return "Active";
        case EpochStateOrdered::Reliable: return "Reliable";
        case EpochStateOrdered::Sleeping: return "Sleeping";
        case EpochStateOrdered::Trigger: return "Trigger";
        case EpochStateOrdered::None: return "None";
    }
    return "?";
}

// PacketDecoderSparse: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct PacketDecoderSparse {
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

// TileLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemTileLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveTileLayout(ItemTileLayout* items, size_t n, float avail, float gap = 0.0f) {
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

// EntryLayoutMt: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemEntryLayoutMt { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveEntryLayoutMt(ItemEntryLayoutMt* items, size_t n, float avail, float gap = 0.0f) {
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

// EpochTableLocal: reflected CRC table for polynomial 0x66FBA11B.
static const uint32_t kEpochTableLocal[256] = {
    0x00000000u, 0x1E874B91u, 0x3D0E9722u, 0x2389DCB3u, 0x7A1D2E44u, 0x649A65D5u,
    0x4713B966u, 0x5994F2F7u, 0x39CD1EBFu, 0x274A552Eu, 0x04C3899Du, 0x1A44C20Cu,
    0x43D030FBu, 0x5D577B6Au, 0x7EDEA7D9u, 0x6059EC48u, 0x739A3D7Eu, 0x6D1D76EFu,
    0x4E94AA5Cu, 0x5013E1CDu, 0x0987133Au, 0x170058ABu, 0x34898418u, 0x2A0ECF89u,
    0x4A5723C1u, 0x54D06850u, 0x7759B4E3u, 0x69DEFF72u, 0x304A0D85u, 0x2ECD4614u,
    0x0D449AA7u, 0x13C3D136u, 0x2AC338CBu, 0x3444735Au, 0x17CDAFE9u, 0x094AE478u,
    0x50DE168Fu, 0x4E595D1Eu, 0x6DD081ADu, 0x7357CA3Cu, 0x130E2674u, 0x0D896DE5u,
    0x2E00B156u, 0x3087FAC7u, 0x69130830u, 0x779443A1u, 0x541D9F12u, 0x4A9AD483u,
    0x595905B5u, 0x47DE4E24u, 0x64579297u, 0x7AD0D906u, 0x23442BF1u, 0x3DC36060u,
    0x1E4ABCD3u, 0x00CDF742u, 0x60941B0Au, 0x7E13509Bu, 0x5D9A8C28u, 0x431DC7B9u,
    0x1A89354Eu, 0x040E7EDFu, 0x2787A26Cu, 0x3900E9FDu, 0x55867196u, 0x4B013A07u,
    0x6888E6B4u, 0x760FAD25u, 0x2F9B5FD2u, 0x311C1443u, 0x1295C8F0u, 0x0C128361u,
    0x6C4B6F29u, 0x72CC24B8u, 0x5145F80Bu, 0x4FC2B39Au, 0x1656416Du, 0x08D10AFCu,
    0x2B58D64Fu, 0x35DF9DDEu, 0x261C4CE8u, 0x389B0779u, 0x1B12DBCAu, 0x0595905Bu,
    0x5C0162ACu, 0x4286293Du, 0x610FF58Eu, 0x7F88BE1Fu, 0x1FD15257u, 0x015619C6u,
    0x22DFC575u, 0x3C588EE4u, 0x65CC7C13u, 0x7B4B3782u, 0x58C2EB31u, 0x4645A0A0u,
    0x7F45495Du, 0x61C202CCu, 0x424BDE7Fu, 0x5CCC95EEu, 0x05586719u, 0x1BDF2C88u,
    0x3856F03Bu, 0x26D1BBAAu, 0x468857E2u, 0x580F1C73u, 0x7B86C0C0u, 0x65018B51u,
    0x3C9579A6u, 0x22123237u, 0x019BEE84u, 0x1F1CA515u, 0x0CDF7423u, 0x12583FB2u,
    0x31D1E301u, 0x2F56A890u, 0x76C25A67u, 0x684511F6u, 0x4BCCCD45u, 0x554B86D4u,
    0x35126A9Cu, 0x2B95210Du, 0x081CFDBEu, 0x169BB62Fu, 0x4F0F44D8u, 0x51880F49u,
    0x7201D3FAu, 0x6C86986Bu, 0x66FBA11Bu, 0x787CEA8Au, 0x5BF53639u, 0x45727DA8u,
    0x1CE68F5Fu, 0x0261C4CEu, 0x21E8187Du, 0x3F6F53ECu, 0x5F36BFA4u, 0x41B1F435u,
    0x62382886u, 0x7CBF6317u, 0x252B91E0u, 0x3BACDA71u, 0x182506C2u, 0x06A24D53u,
    0x15619C65u, 0x0BE6D7F4u, 0x286F0B47u, 0x36E840D6u, 0x6F7CB221u, 0x71FBF9B0u,
    0x52722503u, 0x4CF56E92u, 0x2CAC82DAu, 0x322BC94Bu, 0x11A215F8u, 0x0F255E69u,
    0x56B1AC9Eu, 0x4836E70Fu, 0x6BBF3BBCu, 0x7538702Du, 0x4C3899D0u, 0x52BFD241u,
    0x71360EF2u, 0x6FB14563u, 0x3625B794u, 0x28A2FC05u, 0x0B2B20B6u, 0x15AC6B27u,
    0x75F5876Fu, 0x6B72CCFEu, 0x48FB104Du, 0x567C5BDCu, 0x0FE8A92Bu, 0x116FE2BAu,
    0x32E63E09u, 0x2C617598u, 0x3FA2A4AEu, 0x2125EF3Fu, 0x02AC338Cu, 0x1C2B781Du,
    0x45BF8AEAu, 0x5B38C17Bu, 0x78B11DC8u, 0x66365659u, 0x066FBA11u, 0x18E8F180u,
    0x3B612D33u, 0x25E666A2u, 0x7C729455u, 0x62F5DFC4u, 0x417C0377u, 0x5FFB48E6u,
    0x337DD08Du, 0x2DFA9B1Cu, 0x0E7347AFu, 0x10F40C3Eu, 0x4960FEC9u, 0x57E7B558u,
    0x746E69EBu, 0x6AE9227Au, 0x0AB0CE32u, 0x143785A3u, 0x37BE5910u, 0x29391281u,
    0x70ADE076u, 0x6E2AABE7u, 0x4DA37754u, 0x53243CC5u, 0x40E7EDF3u, 0x5E60A662u,
    0x7DE97AD1u, 0x636E3140u, 0x3AFAC3B7u, 0x247D8826u, 0x07F45495u, 0x19731F04u,
    0x792AF34Cu, 0x67ADB8DDu, 0x4424646Eu, 0x5AA32FFFu, 0x0337DD08u, 0x1DB09699u,
    0x3E394A2Au, 0x20BE01BBu, 0x19BEE846u, 0x0739A3D7u, 0x24B07F64u, 0x3A3734F5u,
    0x63A3C602u, 0x7D248D93u, 0x5EAD5120u, 0x402A1AB1u, 0x2073F6F9u, 0x3EF4BD68u,
    0x1D7D61DBu, 0x03FA2A4Au, 0x5A6ED8BDu, 0x44E9932Cu, 0x67604F9Fu, 0x79E7040Eu,
    0x6A24D538u, 0x74A39EA9u, 0x572A421Au, 0x49AD098Bu, 0x1039FB7Cu, 0x0EBEB0EDu,
    0x2D376C5Eu, 0x33B027CFu, 0x53E9CB87u, 0x4D6E8016u, 0x6EE75CA5u, 0x70601734u,
    0x29F4E5C3u, 0x3773AE52u, 0x14FA72E1u, 0x0A7D3970u,
};
inline uint32_t crcEpochTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEpochTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// HandleSink: ring of formatted log records; oldest overwritten when full.
class HandleSink {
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

} // namespace ath::ui
