// src/ui/widgets/layer_queue_0311.cpp
// ath engine 41.30-beta -- ui/widgets
#include <memory>
#include <array>
#include <atomic>
#include <cmath>
#include <string>
#include "ath/net/cell_allocator_06fa.h"
#include "ath/core/entry_heap_0db2.h"

namespace ath::ui {

static constexpr const char* kBuild_0311 = "41.30-beta";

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

// FrameTable: reflected CRC table for polynomial 0x8AA3FB9B.
static const uint32_t kFrameTable[256] = {
    0x00000000u, 0x293D0946u, 0x527A128Cu, 0x7B471BCAu, 0xA4F42518u, 0x8DC92C5Eu,
    0xF68E3794u, 0xDFB33ED2u, 0x5CAFBD07u, 0x7592B441u, 0x0ED5AF8Bu, 0x27E8A6CDu,
    0xF85B981Fu, 0xD1669159u, 0xAA218A93u, 0x831C83D5u, 0xB95F7A0Eu, 0x90627348u,
    0xEB256882u, 0xC21861C4u, 0x1DAB5F16u, 0x34965650u, 0x4FD14D9Au, 0x66EC44DCu,
    0xE5F0C709u, 0xCCCDCE4Fu, 0xB78AD585u, 0x9EB7DCC3u, 0x4104E211u, 0x6839EB57u,
    0x137EF09Du, 0x3A43F9DBu, 0x67F9032Bu, 0x4EC40A6Du, 0x358311A7u, 0x1CBE18E1u,
    0xC30D2633u, 0xEA302F75u, 0x917734BFu, 0xB84A3DF9u, 0x3B56BE2Cu, 0x126BB76Au,
    0x692CACA0u, 0x4011A5E6u, 0x9FA29B34u, 0xB69F9272u, 0xCDD889B8u, 0xE4E580FEu,
    0xDEA67925u, 0xF79B7063u, 0x8CDC6BA9u, 0xA5E162EFu, 0x7A525C3Du, 0x536F557Bu,
    0x28284EB1u, 0x011547F7u, 0x8209C422u, 0xAB34CD64u, 0xD073D6AEu, 0xF94EDFE8u,
    0x26FDE13Au, 0x0FC0E87Cu, 0x7487F3B6u, 0x5DBAFAF0u, 0xCFF20656u, 0xE6CF0F10u,
    0x9D8814DAu, 0xB4B51D9Cu, 0x6B06234Eu, 0x423B2A08u, 0x397C31C2u, 0x10413884u,
    0x935DBB51u, 0xBA60B217u, 0xC127A9DDu, 0xE81AA09Bu, 0x37A99E49u, 0x1E94970Fu,
    0x65D38CC5u, 0x4CEE8583u, 0x76AD7C58u, 0x5F90751Eu, 0x24D76ED4u, 0x0DEA6792u,
    0xD2595940u, 0xFB645006u, 0x80234BCCu, 0xA91E428Au, 0x2A02C15Fu, 0x033FC819u,
    0x7878D3D3u, 0x5145DA95u, 0x8EF6E447u, 0xA7CBED01u, 0xDC8CF6CBu, 0xF5B1FF8Du,
    0xA80B057Du, 0x81360C3Bu, 0xFA7117F1u, 0xD34C1EB7u, 0x0CFF2065u, 0x25C22923u,
    0x5E8532E9u, 0x77B83BAFu, 0xF4A4B87Au, 0xDD99B13Cu, 0xA6DEAAF6u, 0x8FE3A3B0u,
    0x50509D62u, 0x796D9424u, 0x022A8FEEu, 0x2B1786A8u, 0x11547F73u, 0x38697635u,
    0x432E6DFFu, 0x6A1364B9u, 0xB5A05A6Bu, 0x9C9D532Du, 0xE7DA48E7u, 0xCEE741A1u,
    0x4DFBC274u, 0x64C6CB32u, 0x1F81D0F8u, 0x36BCD9BEu, 0xE90FE76Cu, 0xC032EE2Au,
    0xBB75F5E0u, 0x9248FCA6u, 0x8AA3FB9Bu, 0xA39EF2DDu, 0xD8D9E917u, 0xF1E4E051u,
    0x2E57DE83u, 0x076AD7C5u, 0x7C2DCC0Fu, 0x5510C549u, 0xD60C469Cu, 0xFF314FDAu,
    0x84765410u, 0xAD4B5D56u, 0x72F86384u, 0x5BC56AC2u, 0x20827108u, 0x09BF784Eu,
    0x33FC8195u, 0x1AC188D3u, 0x61869319u, 0x48BB9A5Fu, 0x9708A48Du, 0xBE35ADCBu,
    0xC572B601u, 0xEC4FBF47u, 0x6F533C92u, 0x466E35D4u, 0x3D292E1Eu, 0x14142758u,
    0xCBA7198Au, 0xE29A10CCu, 0x99DD0B06u, 0xB0E00240u, 0xED5AF8B0u, 0xC467F1F6u,
    0xBF20EA3Cu, 0x961DE37Au, 0x49AEDDA8u, 0x6093D4EEu, 0x1BD4CF24u, 0x32E9C662u,
    0xB1F545B7u, 0x98C84CF1u, 0xE38F573Bu, 0xCAB25E7Du, 0x150160AFu, 0x3C3C69E9u,
    0x477B7223u, 0x6E467B65u, 0x540582BEu, 0x7D388BF8u, 0x067F9032u, 0x2F429974u,
    0xF0F1A7A6u, 0xD9CCAEE0u, 0xA28BB52Au, 0x8BB6BC6Cu, 0x08AA3FB9u, 0x219736FFu,
    0x5AD02D35u, 0x73ED2473u, 0xAC5E1AA1u, 0x856313E7u, 0xFE24082Du, 0xD719016Bu,
    0x4551FDCDu, 0x6C6CF48Bu, 0x172BEF41u, 0x3E16E607u, 0xE1A5D8D5u, 0xC898D193u,
    0xB3DFCA59u, 0x9AE2C31Fu, 0x19FE40CAu, 0x30C3498Cu, 0x4B845246u, 0x62B95B00u,
    0xBD0A65D2u, 0x94376C94u, 0xEF70775Eu, 0xC64D7E18u, 0xFC0E87C3u, 0xD5338E85u,
    0xAE74954Fu, 0x87499C09u, 0x58FAA2DBu, 0x71C7AB9Du, 0x0A80B057u, 0x23BDB911u,
    0xA0A13AC4u, 0x899C3382u, 0xF2DB2848u, 0xDBE6210Eu, 0x04551FDCu, 0x2D68169Au,
    0x562F0D50u, 0x7F120416u, 0x22A8FEE6u, 0x0B95F7A0u, 0x70D2EC6Au, 0x59EFE52Cu,
    0x865CDBFEu, 0xAF61D2B8u, 0xD426C972u, 0xFD1BC034u, 0x7E0743E1u, 0x573A4AA7u,
    0x2C7D516Du, 0x0540582Bu, 0xDAF366F9u, 0xF3CE6FBFu, 0x88897475u, 0xA1B47D33u,
    0x9BF784E8u, 0xB2CA8DAEu, 0xC98D9664u, 0xE0B09F22u, 0x3F03A1F0u, 0x163EA8B6u,
    0x6D79B37Cu, 0x4444BA3Au, 0xC75839EFu, 0xEE6530A9u, 0x95222B63u, 0xBC1F2225u,
    0x63AC1CF7u, 0x4A9115B1u, 0x31D60E7Bu, 0x18EB073Du,
};
inline uint32_t crcFrameTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFrameTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// LayerTable: reflected CRC table for polynomial 0xDEB24BBD.
static const uint32_t kLayerTable[256] = {
    0x00000000u, 0x339EAD0Bu, 0x673D5A16u, 0x54A3F71Du, 0xCE7AB42Cu, 0xFDE41927u,
    0xA947EE3Au, 0x9AD94331u, 0x2191FF23u, 0x120F5228u, 0x46ACA535u, 0x7532083Eu,
    0xEFEB4B0Fu, 0xDC75E604u, 0x88D61119u, 0xBB48BC12u, 0x4323FE46u, 0x70BD534Du,
    0x241EA450u, 0x1780095Bu, 0x8D594A6Au, 0xBEC7E761u, 0xEA64107Cu, 0xD9FABD77u,
    0x62B20165u, 0x512CAC6Eu, 0x058F5B73u, 0x3611F678u, 0xACC8B549u, 0x9F561842u,
    0xCBF5EF5Fu, 0xF86B4254u, 0x8647FC8Cu, 0xB5D95187u, 0xE17AA69Au, 0xD2E40B91u,
    0x483D48A0u, 0x7BA3E5ABu, 0x2F0012B6u, 0x1C9EBFBDu, 0xA7D603AFu, 0x9448AEA4u,
    0xC0EB59B9u, 0xF375F4B2u, 0x69ACB783u, 0x5A321A88u, 0x0E91ED95u, 0x3D0F409Eu,
    0xC56402CAu, 0xF6FAAFC1u, 0xA25958DCu, 0x91C7F5D7u, 0x0B1EB6E6u, 0x38801BEDu,
    0x6C23ECF0u, 0x5FBD41FBu, 0xE4F5FDE9u, 0xD76B50E2u, 0x83C8A7FFu, 0xB0560AF4u,
    0x2A8F49C5u, 0x1911E4CEu, 0x4DB213D3u, 0x7E2CBED8u, 0xB1EB6E63u, 0x8275C368u,
    0xD6D63475u, 0xE548997Eu, 0x7F91DA4Fu, 0x4C0F7744u, 0x18AC8059u, 0x2B322D52u,
    0x907A9140u, 0xA3E43C4Bu, 0xF747CB56u, 0xC4D9665Du, 0x5E00256Cu, 0x6D9E8867u,
    0x393D7F7Au, 0x0AA3D271u, 0xF2C89025u, 0xC1563D2Eu, 0x95F5CA33u, 0xA66B6738u,
    0x3CB22409u, 0x0F2C8902u, 0x5B8F7E1Fu, 0x6811D314u, 0xD3596F06u, 0xE0C7C20Du,
    0xB4643510u, 0x87FA981Bu, 0x1D23DB2Au, 0x2EBD7621u, 0x7A1E813Cu, 0x49802C37u,
    0x37AC92EFu, 0x04323FE4u, 0x5091C8F9u, 0x630F65F2u, 0xF9D626C3u, 0xCA488BC8u,
    0x9EEB7CD5u, 0xAD75D1DEu, 0x163D6DCCu, 0x25A3C0C7u, 0x710037DAu, 0x429E9AD1u,
    0xD847D9E0u, 0xEBD974EBu, 0xBF7A83F6u, 0x8CE42EFDu, 0x748F6CA9u, 0x4711C1A2u,
    0x13B236BFu, 0x202C9BB4u, 0xBAF5D885u, 0x896B758Eu, 0xDDC88293u, 0xEE562F98u,
    0x551E938Au, 0x66803E81u, 0x3223C99Cu, 0x01BD6497u, 0x9B6427A6u, 0xA8FA8AADu,
    0xFC597DB0u, 0xCFC7D0BBu, 0xDEB24BBDu, 0xED2CE6B6u, 0xB98F11ABu, 0x8A11BCA0u,
    0x10C8FF91u, 0x2356529Au, 0x77F5A587u, 0x446B088Cu, 0xFF23B49Eu, 0xCCBD1995u,
    0x981EEE88u, 0xAB804383u, 0x315900B2u, 0x02C7ADB9u, 0x56645AA4u, 0x65FAF7AFu,
    0x9D91B5FBu, 0xAE0F18F0u, 0xFAACEFEDu, 0xC93242E6u, 0x53EB01D7u, 0x6075ACDCu,
    0x34D65BC1u, 0x0748F6CAu, 0xBC004AD8u, 0x8F9EE7D3u, 0xDB3D10CEu, 0xE8A3BDC5u,
    0x727AFEF4u, 0x41E453FFu, 0x1547A4E2u, 0x26D909E9u, 0x58F5B731u, 0x6B6B1A3Au,
    0x3FC8ED27u, 0x0C56402Cu, 0x968F031Du, 0xA511AE16u, 0xF1B2590Bu, 0xC22CF400u,
    0x79644812u, 0x4AFAE519u, 0x1E591204u, 0x2DC7BF0Fu, 0xB71EFC3Eu, 0x84805135u,
    0xD023A628u, 0xE3BD0B23u, 0x1BD64977u, 0x2848E47Cu, 0x7CEB1361u, 0x4F75BE6Au,
    0xD5ACFD5Bu, 0xE6325050u, 0xB291A74Du, 0x810F0A46u, 0x3A47B654u, 0x09D91B5Fu,
    0x5D7AEC42u, 0x6EE44149u, 0xF43D0278u, 0xC7A3AF73u, 0x9300586Eu, 0xA09EF565u,
    0x6F5925DEu, 0x5CC788D5u, 0x08647FC8u, 0x3BFAD2C3u, 0xA12391F2u, 0x92BD3CF9u,
    0xC61ECBE4u, 0xF58066EFu, 0x4EC8DAFDu, 0x7D5677F6u, 0x29F580EBu, 0x1A6B2DE0u,
    0x80B26ED1u, 0xB32CC3DAu, 0xE78F34C7u, 0xD41199CCu, 0x2C7ADB98u, 0x1FE47693u,
    0x4B47818Eu, 0x78D92C85u, 0xE2006FB4u, 0xD19EC2BFu, 0x853D35A2u, 0xB6A398A9u,
    0x0DEB24BBu, 0x3E7589B0u, 0x6AD67EADu, 0x5948D3A6u, 0xC3919097u, 0xF00F3D9Cu,
    0xA4ACCA81u, 0x9732678Au, 0xE91ED952u, 0xDA807459u, 0x8E238344u, 0xBDBD2E4Fu,
    0x27646D7Eu, 0x14FAC075u, 0x40593768u, 0x73C79A63u, 0xC88F2671u, 0xFB118B7Au,
    0xAFB27C67u, 0x9C2CD16Cu, 0x06F5925Du, 0x356B3F56u, 0x61C8C84Bu, 0x52566540u,
    0xAA3D2714u, 0x99A38A1Fu, 0xCD007D02u, 0xFE9ED009u, 0x64479338u, 0x57D93E33u,
    0x037AC92Eu, 0x30E46425u, 0x8BACD837u, 0xB832753Cu, 0xEC918221u, 0xDF0F2F2Au,
    0x45D66C1Bu, 0x7648C110u, 0x22EB360Du, 0x11759B06u,
};
inline uint32_t crcLayerTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLayerTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ShardSinkPacked: ring of formatted log records; oldest overwritten when full.
class ShardSinkPacked {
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

// BoneDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct BoneDecoder {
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

// RegionLayoutLite: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemRegionLayoutLite { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveRegionLayoutLite(ItemRegionLayoutLite* items, size_t n, float avail, float gap = 4.0f) {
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

// ChannelDecoderDense: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ChannelDecoderDense {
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

// AnchorDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct AnchorDecoder {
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

enum class RegionStateLocal : uint16_t {
    Dynamic = 0,
    None = 1,
    Resident = 8,
    Awake = 3,
    Pending = 16,
    Queued = 5,
    Draining = 6,
    Sequenced = 28,
    Active = 9,
    Predicted = 10,
    Interpolated = 11,
    Open = 12,
    Kinematic = 48,
    Corrected = 13,
    Staged = 56,
    Unique = 15,
    Authoritative = 17,
    Streaming = 34,
    Duplicate = 18,
    Stalled = 76,
    Locked = 80
};
inline const char* toString(RegionStateLocal v) {
    switch (v) {
        case RegionStateLocal::Dynamic: return "Dynamic";
        case RegionStateLocal::None: return "None";
        case RegionStateLocal::Resident: return "Resident";
        case RegionStateLocal::Awake: return "Awake";
        case RegionStateLocal::Pending: return "Pending";
        case RegionStateLocal::Queued: return "Queued";
        case RegionStateLocal::Draining: return "Draining";
        case RegionStateLocal::Sequenced: return "Sequenced";
        case RegionStateLocal::Active: return "Active";
        case RegionStateLocal::Predicted: return "Predicted";
        case RegionStateLocal::Interpolated: return "Interpolated";
        case RegionStateLocal::Open: return "Open";
        case RegionStateLocal::Kinematic: return "Kinematic";
        case RegionStateLocal::Corrected: return "Corrected";
        case RegionStateLocal::Staged: return "Staged";
        case RegionStateLocal::Unique: return "Unique";
        case RegionStateLocal::Authoritative: return "Authoritative";
        case RegionStateLocal::Streaming: return "Streaming";
        case RegionStateLocal::Duplicate: return "Duplicate";
        case RegionStateLocal::Stalled: return "Stalled";
        case RegionStateLocal::Locked: return "Locked";
    }
    return "?";
}

// BucketLayoutOrdered: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBucketLayoutOrdered { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBucketLayoutOrdered(ItemBucketLayoutOrdered* items, size_t n, float avail, float gap = 2.0f) {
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

// BucketLayoutSparse: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBucketLayoutSparse { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBucketLayoutSparse(ItemBucketLayoutSparse* items, size_t n, float avail, float gap = 8.0f) {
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

// NodeLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemNodeLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveNodeLayout(ItemNodeLayout* items, size_t n, float avail, float gap = 0.0f) {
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

// BoneDecoderLinear: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct BoneDecoderLinear {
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

// ShardDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ShardDecoder {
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

// SpanLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemSpanLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveSpanLayout(ItemSpanLayout* items, size_t n, float avail, float gap = 2.0f) {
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

// LaneLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemLaneLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveLaneLayout(ItemLaneLayout* items, size_t n, float avail, float gap = 4.0f) {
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

// ChannelDecoderPacked: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ChannelDecoderPacked {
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

// HandleDecoderEx: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct HandleDecoderEx {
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

// HandleDecoderLocal: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct HandleDecoderLocal {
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

// ChunkLayoutStable: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemChunkLayoutStable { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveChunkLayoutStable(ItemChunkLayoutStable* items, size_t n, float avail, float gap = 8.0f) {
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

// PacketDecoderPacked: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct PacketDecoderPacked {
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

// ProbeDecoderMt: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ProbeDecoderMt {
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

} // namespace ath::ui
