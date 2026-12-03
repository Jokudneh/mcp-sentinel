// include/ath/ui/island_planner_0094.h
// ath engine 41.30-beta -- ui/ui
#pragma once
#include <thread>
#include <new>
#include <memory>
#include <atomic>
#include <vector>
#include <array>
#include "ath/audio/lane_list_0b1b.h"

namespace ath::ui {

static constexpr const char* kBuild_0094 = "41.30-beta";

inline uint32_t hashBucketMix(const void* data, size_t n, uint32_t seed = 0x63B93D31u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x70A36A01u; k = (k << 14) | (k >> 18); k *= 0x9D57D065u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x7833A987u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x70A36A01u; t = (t << 14) | (t >> 18); t *= 0x9D57D065u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// FrameLayoutSparse: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemFrameLayoutSparse { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveFrameLayoutSparse(ItemFrameLayoutSparse* items, size_t n, float avail, float gap = 2.0f) {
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

// FrameTableLinear: reflected CRC table for polynomial 0x5F51867D.
static const uint32_t kFrameTableLinear[256] = {
    0x00000000u, 0x4BBC8EC4u, 0x29DA1173u, 0x62669FB7u, 0x53B422E6u, 0x1808AC22u,
    0x7A6E3395u, 0x31D2BD51u, 0x19CB4937u, 0x5277C7F3u, 0x30115844u, 0x7BADD680u,
    0x4A7F6BD1u, 0x01C3E515u, 0x63A57AA2u, 0x2819F466u, 0x3396926Eu, 0x782A1CAAu,
    0x1A4C831Du, 0x51F00DD9u, 0x6022B088u, 0x2B9E3E4Cu, 0x49F8A1FBu, 0x02442F3Fu,
    0x2A5DDB59u, 0x61E1559Du, 0x0387CA2Au, 0x483B44EEu, 0x79E9F9BFu, 0x3255777Bu,
    0x5033E8CCu, 0x1B8F6608u, 0x672D24DCu, 0x2C91AA18u, 0x4EF735AFu, 0x054BBB6Bu,
    0x3499063Au, 0x7F2588FEu, 0x1D431749u, 0x56FF998Du, 0x7EE66DEBu, 0x355AE32Fu,
    0x573C7C98u, 0x1C80F25Cu, 0x2D524F0Du, 0x66EEC1C9u, 0x04885E7Eu, 0x4F34D0BAu,
    0x54BBB6B2u, 0x1F073876u, 0x7D61A7C1u, 0x36DD2905u, 0x070F9454u, 0x4CB31A90u,
    0x2ED58527u, 0x65690BE3u, 0x4D70FF85u, 0x06CC7141u, 0x64AAEEF6u, 0x2F166032u,
    0x1EC4DD63u, 0x557853A7u, 0x371ECC10u, 0x7CA242D4u, 0x70F94543u, 0x3B45CB87u,
    0x59235430u, 0x129FDAF4u, 0x234D67A5u, 0x68F1E961u, 0x0A9776D6u, 0x412BF812u,
    0x69320C74u, 0x228E82B0u, 0x40E81D07u, 0x0B5493C3u, 0x3A862E92u, 0x713AA056u,
    0x135C3FE1u, 0x58E0B125u, 0x436FD72Du, 0x08D359E9u, 0x6AB5C65Eu, 0x2109489Au,
    0x10DBF5CBu, 0x5B677B0Fu, 0x3901E4B8u, 0x72BD6A7Cu, 0x5AA49E1Au, 0x111810DEu,
    0x737E8F69u, 0x38C201ADu, 0x0910BCFCu, 0x42AC3238u, 0x20CAAD8Fu, 0x6B76234Bu,
    0x17D4619Fu, 0x5C68EF5Bu, 0x3E0E70ECu, 0x75B2FE28u, 0x44604379u, 0x0FDCCDBDu,
    0x6DBA520Au, 0x2606DCCEu, 0x0E1F28A8u, 0x45A3A66Cu, 0x27C539DBu, 0x6C79B71Fu,
    0x5DAB0A4Eu, 0x1617848Au, 0x74711B3Du, 0x3FCD95F9u, 0x2442F3F1u, 0x6FFE7D35u,
    0x0D98E282u, 0x46246C46u, 0x77F6D117u, 0x3C4A5FD3u, 0x5E2CC064u, 0x15904EA0u,
    0x3D89BAC6u, 0x76353402u, 0x1453ABB5u, 0x5FEF2571u, 0x6E3D9820u, 0x258116E4u,
    0x47E78953u, 0x0C5B0797u, 0x5F51867Du, 0x14ED08B9u, 0x768B970Eu, 0x3D3719CAu,
    0x0CE5A49Bu, 0x47592A5Fu, 0x253FB5E8u, 0x6E833B2Cu, 0x469ACF4Au, 0x0D26418Eu,
    0x6F40DE39u, 0x24FC50FDu, 0x152EEDACu, 0x5E926368u, 0x3CF4FCDFu, 0x7748721Bu,
    0x6CC71413u, 0x277B9AD7u, 0x451D0560u, 0x0EA18BA4u, 0x3F7336F5u, 0x74CFB831u,
    0x16A92786u, 0x5D15A942u, 0x750C5D24u, 0x3EB0D3E0u, 0x5CD64C57u, 0x176AC293u,
    0x26B87FC2u, 0x6D04F106u, 0x0F626EB1u, 0x44DEE075u, 0x387CA2A1u, 0x73C02C65u,
    0x11A6B3D2u, 0x5A1A3D16u, 0x6BC88047u, 0x20740E83u, 0x42129134u, 0x09AE1FF0u,
    0x21B7EB96u, 0x6A0B6552u, 0x086DFAE5u, 0x43D17421u, 0x7203C970u, 0x39BF47B4u,
    0x5BD9D803u, 0x106556C7u, 0x0BEA30CFu, 0x4056BE0Bu, 0x223021BCu, 0x698CAF78u,
    0x585E1229u, 0x13E29CEDu, 0x7184035Au, 0x3A388D9Eu, 0x122179F8u, 0x599DF73Cu,
    0x3BFB688Bu, 0x7047E64Fu, 0x41955B1Eu, 0x0A29D5DAu, 0x684F4A6Du, 0x23F3C4A9u,
    0x2FA8C33Eu, 0x64144DFAu, 0x0672D24Du, 0x4DCE5C89u, 0x7C1CE1D8u, 0x37A06F1Cu,
    0x55C6F0ABu, 0x1E7A7E6Fu, 0x36638A09u, 0x7DDF04CDu, 0x1FB99B7Au, 0x540515BEu,
    0x65D7A8EFu, 0x2E6B262Bu, 0x4C0DB99Cu, 0x07B13758u, 0x1C3E5150u, 0x5782DF94u,
    0x35E44023u, 0x7E58CEE7u, 0x4F8A73B6u, 0x0436FD72u, 0x665062C5u, 0x2DECEC01u,
    0x05F51867u, 0x4E4996A3u, 0x2C2F0914u, 0x679387D0u, 0x56413A81u, 0x1DFDB445u,
    0x7F9B2BF2u, 0x3427A536u, 0x4885E7E2u, 0x03396926u, 0x615FF691u, 0x2AE37855u,
    0x1B31C504u, 0x508D4BC0u, 0x32EBD477u, 0x79575AB3u, 0x514EAED5u, 0x1AF22011u,
    0x7894BFA6u, 0x33283162u, 0x02FA8C33u, 0x494602F7u, 0x2B209D40u, 0x609C1384u,
    0x7B13758Cu, 0x30AFFB48u, 0x52C964FFu, 0x1975EA3Bu, 0x28A7576Au, 0x631BD9AEu,
    0x017D4619u, 0x4AC1C8DDu, 0x62D83CBBu, 0x2964B27Fu, 0x4B022DC8u, 0x00BEA30Cu,
    0x316C1E5Du, 0x7AD09099u, 0x18B60F2Eu, 0x530A81EAu,
};
inline uint32_t crcFrameTableLinear(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kFrameTableLinear[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// VoiceLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemVoiceLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveVoiceLayout(ItemVoiceLayout* items, size_t n, float avail, float gap = 2.0f) {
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

inline uint32_t hashVoiceMix(const void* data, size_t n, uint32_t seed = 0xAE08AA9Bu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x78BB8807u; k = (k << 12) | (k >> 20); k *= 0xF931C545u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xD7E87243u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x78BB8807u; t = (t << 12) | (t >> 20); t *= 0xF931C545u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// PacketTable: reflected CRC table for polynomial 0xEA79B0F7.
static const uint32_t kPacketTable[256] = {
    0x00000000u, 0x6A0EFBC7u, 0xD41DF78Eu, 0xBE130C49u, 0x7CC88EF3u, 0x16C67534u,
    0xA8D5797Du, 0xC2DB82BAu, 0xF9911DE6u, 0x939FE621u, 0x2D8CEA68u, 0x478211AFu,
    0x85599315u, 0xEF5768D2u, 0x5144649Bu, 0x3B4A9F5Cu, 0x27D15A23u, 0x4DDFA1E4u,
    0xF3CCADADu, 0x99C2566Au, 0x5B19D4D0u, 0x31172F17u, 0x8F04235Eu, 0xE50AD899u,
    0xDE4047C5u, 0xB44EBC02u, 0x0A5DB04Bu, 0x60534B8Cu, 0xA288C936u, 0xC88632F1u,
    0x76953EB8u, 0x1C9BC57Fu, 0x4FA2B446u, 0x25AC4F81u, 0x9BBF43C8u, 0xF1B1B80Fu,
    0x336A3AB5u, 0x5964C172u, 0xE777CD3Bu, 0x8D7936FCu, 0xB633A9A0u, 0xDC3D5267u,
    0x622E5E2Eu, 0x0820A5E9u, 0xCAFB2753u, 0xA0F5DC94u, 0x1EE6D0DDu, 0x74E82B1Au,
    0x6873EE65u, 0x027D15A2u, 0xBC6E19EBu, 0xD660E22Cu, 0x14BB6096u, 0x7EB59B51u,
    0xC0A69718u, 0xAAA86CDFu, 0x91E2F383u, 0xFBEC0844u, 0x45FF040Du, 0x2FF1FFCAu,
    0xED2A7D70u, 0x872486B7u, 0x39378AFEu, 0x53397139u, 0x9F45688Cu, 0xF54B934Bu,
    0x4B589F02u, 0x215664C5u, 0xE38DE67Fu, 0x89831DB8u, 0x379011F1u, 0x5D9EEA36u,
    0x66D4756Au, 0x0CDA8EADu, 0xB2C982E4u, 0xD8C77923u, 0x1A1CFB99u, 0x7012005Eu,
    0xCE010C17u, 0xA40FF7D0u, 0xB89432AFu, 0xD29AC968u, 0x6C89C521u, 0x06873EE6u,
    0xC45CBC5Cu, 0xAE52479Bu, 0x10414BD2u, 0x7A4FB015u, 0x41052F49u, 0x2B0BD48Eu,
    0x9518D8C7u, 0xFF162300u, 0x3DCDA1BAu, 0x57C35A7Du, 0xE9D05634u, 0x83DEADF3u,
    0xD0E7DCCAu, 0xBAE9270Du, 0x04FA2B44u, 0x6EF4D083u, 0xAC2F5239u, 0xC621A9FEu,
    0x7832A5B7u, 0x123C5E70u, 0x2976C12Cu, 0x43783AEBu, 0xFD6B36A2u, 0x9765CD65u,
    0x55BE4FDFu, 0x3FB0B418u, 0x81A3B851u, 0xEBAD4396u, 0xF73686E9u, 0x9D387D2Eu,
    0x232B7167u, 0x49258AA0u, 0x8BFE081Au, 0xE1F0F3DDu, 0x5FE3FF94u, 0x35ED0453u,
    0x0EA79B0Fu, 0x64A960C8u, 0xDABA6C81u, 0xB0B49746u, 0x726F15FCu, 0x1861EE3Bu,
    0xA672E272u, 0xCC7C19B5u, 0xEA79B0F7u, 0x80774B30u, 0x3E644779u, 0x546ABCBEu,
    0x96B13E04u, 0xFCBFC5C3u, 0x42ACC98Au, 0x28A2324Du, 0x13E8AD11u, 0x79E656D6u,
    0xC7F55A9Fu, 0xADFBA158u, 0x6F2023E2u, 0x052ED825u, 0xBB3DD46Cu, 0xD1332FABu,
    0xCDA8EAD4u, 0xA7A61113u, 0x19B51D5Au, 0x73BBE69Du, 0xB1606427u, 0xDB6E9FE0u,
    0x657D93A9u, 0x0F73686Eu, 0x3439F732u, 0x5E370CF5u, 0xE02400BCu, 0x8A2AFB7Bu,
    0x48F179C1u, 0x22FF8206u, 0x9CEC8E4Fu, 0xF6E27588u, 0xA5DB04B1u, 0xCFD5FF76u,
    0x71C6F33Fu, 0x1BC808F8u, 0xD9138A42u, 0xB31D7185u, 0x0D0E7DCCu, 0x6700860Bu,
    0x5C4A1957u, 0x3644E290u, 0x8857EED9u, 0xE259151Eu, 0x208297A4u, 0x4A8C6C63u,
    0xF49F602Au, 0x9E919BEDu, 0x820A5E92u, 0xE804A555u, 0x5617A91Cu, 0x3C1952DBu,
    0xFEC2D061u, 0x94CC2BA6u, 0x2ADF27EFu, 0x40D1DC28u, 0x7B9B4374u, 0x1195B8B3u,
    0xAF86B4FAu, 0xC5884F3Du, 0x0753CD87u, 0x6D5D3640u, 0xD34E3A09u, 0xB940C1CEu,
    0x753CD87Bu, 0x1F3223BCu, 0xA1212FF5u, 0xCB2FD432u, 0x09F45688u, 0x63FAAD4Fu,
    0xDDE9A106u, 0xB7E75AC1u, 0x8CADC59Du, 0xE6A33E5Au, 0x58B03213u, 0x32BEC9D4u,
    0xF0654B6Eu, 0x9A6BB0A9u, 0x2478BCE0u, 0x4E764727u, 0x52ED8258u, 0x38E3799Fu,
    0x86F075D6u, 0xECFE8E11u, 0x2E250CABu, 0x442BF76Cu, 0xFA38FB25u, 0x903600E2u,
    0xAB7C9FBEu, 0xC1726479u, 0x7F616830u, 0x156F93F7u, 0xD7B4114Du, 0xBDBAEA8Au,
    0x03A9E6C3u, 0x69A71D04u, 0x3A9E6C3Du, 0x509097FAu, 0xEE839BB3u, 0x848D6074u,
    0x4656E2CEu, 0x2C581909u, 0x924B1540u, 0xF845EE87u, 0xC30F71DBu, 0xA9018A1Cu,
    0x17128655u, 0x7D1C7D92u, 0xBFC7FF28u, 0xD5C904EFu, 0x6BDA08A6u, 0x01D4F361u,
    0x1D4F361Eu, 0x7741CDD9u, 0xC952C190u, 0xA35C3A57u, 0x6187B8EDu, 0x0B89432Au,
    0xB59A4F63u, 0xDF94B4A4u, 0xE4DE2BF8u, 0x8ED0D03Fu, 0x30C3DC76u, 0x5ACD27B1u,
    0x9816A50Bu, 0xF2185ECCu, 0x4C0B5285u, 0x2605A942u,
};
inline uint32_t crcPacketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPacketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ReplicaDecoderMt: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ReplicaDecoderMt {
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

// SlotLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemSlotLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveSlotLayout(ItemSlotLayout* items, size_t n, float avail, float gap = 8.0f) {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// EpochLayoutFast: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemEpochLayoutFast { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveEpochLayoutFast(ItemEpochLayoutFast* items, size_t n, float avail, float gap = 8.0f) {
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

inline uint32_t hashBoneMixFast(const void* data, size_t n, uint32_t seed = 0x2DCD0EA8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x099C4537u; k = (k << 14) | (k >> 18); k *= 0xA794C409u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xF572BC78u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x099C4537u; t = (t << 14) | (t >> 18); t *= 0xA794C409u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ChunkTableShared: reflected CRC table for polynomial 0x3EC89777.
static const uint32_t kChunkTableShared[256] = {
    0x00000000u, 0x183BEA26u, 0x3077D44Cu, 0x284C3E6Au, 0x1D7E8677u, 0x05456C51u,
    0x2D09523Bu, 0x3532B81Du, 0x3AFD0CEEu, 0x22C6E6C8u, 0x0A8AD8A2u, 0x12B13284u,
    0x27838A99u, 0x3FB860BFu, 0x17F45ED5u, 0x0FCFB4F3u, 0x086B3733u, 0x1050DD15u,
    0x381CE37Fu, 0x20270959u, 0x1515B144u, 0x0D2E5B62u, 0x25626508u, 0x3D598F2Eu,
    0x32963BDDu, 0x2AADD1FBu, 0x02E1EF91u, 0x1ADA05B7u, 0x2FE8BDAAu, 0x37D3578Cu,
    0x1F9F69E6u, 0x07A483C0u, 0x10D66E66u, 0x08ED8440u, 0x20A1BA2Au, 0x389A500Cu,
    0x0DA8E811u, 0x15930237u, 0x3DDF3C5Du, 0x25E4D67Bu, 0x2A2B6288u, 0x321088AEu,
    0x1A5CB6C4u, 0x02675CE2u, 0x3755E4FFu, 0x2F6E0ED9u, 0x072230B3u, 0x1F19DA95u,
    0x18BD5955u, 0x0086B373u, 0x28CA8D19u, 0x30F1673Fu, 0x05C3DF22u, 0x1DF83504u,
    0x35B40B6Eu, 0x2D8FE148u, 0x224055BBu, 0x3A7BBF9Du, 0x123781F7u, 0x0A0C6BD1u,
    0x3F3ED3CCu, 0x270539EAu, 0x0F490780u, 0x1772EDA6u, 0x21ACDCCCu, 0x399736EAu,
    0x11DB0880u, 0x09E0E2A6u, 0x3CD25ABBu, 0x24E9B09Du, 0x0CA58EF7u, 0x149E64D1u,
    0x1B51D022u, 0x036A3A04u, 0x2B26046Eu, 0x331DEE48u, 0x062F5655u, 0x1E14BC73u,
    0x36588219u, 0x2E63683Fu, 0x29C7EBFFu, 0x31FC01D9u, 0x19B03FB3u, 0x018BD595u,
    0x34B96D88u, 0x2C8287AEu, 0x04CEB9C4u, 0x1CF553E2u, 0x133AE711u, 0x0B010D37u,
    0x234D335Du, 0x3B76D97Bu, 0x0E446166u, 0x167F8B40u, 0x3E33B52Au, 0x26085F0Cu,
    0x317AB2AAu, 0x2941588Cu, 0x010D66E6u, 0x19368CC0u, 0x2C0434DDu, 0x343FDEFBu,
    0x1C73E091u, 0x04480AB7u, 0x0B87BE44u, 0x13BC5462u, 0x3BF06A08u, 0x23CB802Eu,
    0x16F93833u, 0x0EC2D215u, 0x268EEC7Fu, 0x3EB50659u, 0x39118599u, 0x212A6FBFu,
    0x096651D5u, 0x115DBBF3u, 0x246F03EEu, 0x3C54E9C8u, 0x1418D7A2u, 0x0C233D84u,
    0x03EC8977u, 0x1BD76351u, 0x339B5D3Bu, 0x2BA0B71Du, 0x1E920F00u, 0x06A9E526u,
    0x2EE5DB4Cu, 0x36DE316Au, 0x3EC89777u, 0x26F37D51u, 0x0EBF433Bu, 0x1684A91Du,
    0x23B61100u, 0x3B8DFB26u, 0x13C1C54Cu, 0x0BFA2F6Au, 0x04359B99u, 0x1C0E71BFu,
    0x34424FD5u, 0x2C79A5F3u, 0x194B1DEEu, 0x0170F7C8u, 0x293CC9A2u, 0x31072384u,
    0x36A3A044u, 0x2E984A62u, 0x06D47408u, 0x1EEF9E2Eu, 0x2BDD2633u, 0x33E6CC15u,
    0x1BAAF27Fu, 0x03911859u, 0x0C5EACAAu, 0x1465468Cu, 0x3C2978E6u, 0x241292C0u,
    0x11202ADDu, 0x091BC0FBu, 0x2157FE91u, 0x396C14B7u, 0x2E1EF911u, 0x36251337u,
    0x1E692D5Du, 0x0652C77Bu, 0x33607F66u, 0x2B5B9540u, 0x0317AB2Au, 0x1B2C410Cu,
    0x14E3F5FFu, 0x0CD81FD9u, 0x249421B3u, 0x3CAFCB95u, 0x099D7388u, 0x11A699AEu,
    0x39EAA7C4u, 0x21D14DE2u, 0x2675CE22u, 0x3E4E2404u, 0x16021A6Eu, 0x0E39F048u,
    0x3B0B4855u, 0x2330A273u, 0x0B7C9C19u, 0x1347763Fu, 0x1C88C2CCu, 0x04B328EAu,
    0x2CFF1680u, 0x34C4FCA6u, 0x01F644BBu, 0x19CDAE9Du, 0x318190F7u, 0x29BA7AD1u,
    0x1F644BBBu, 0x075FA19Du, 0x2F139FF7u, 0x372875D1u, 0x021ACDCCu, 0x1A2127EAu,
    0x326D1980u, 0x2A56F3A6u, 0x25994755u, 0x3DA2AD73u, 0x15EE9319u, 0x0DD5793Fu,
    0x38E7C122u, 0x20DC2B04u, 0x0890156Eu, 0x10ABFF48u, 0x170F7C88u, 0x0F3496AEu,
    0x2778A8C4u, 0x3F4342E2u, 0x0A71FAFFu, 0x124A10D9u, 0x3A062EB3u, 0x223DC495u,
    0x2DF27066u, 0x35C99A40u, 0x1D85A42Au, 0x05BE4E0Cu, 0x308CF611u, 0x28B71C37u,
    0x00FB225Du, 0x18C0C87Bu, 0x0FB225DDu, 0x1789CFFBu, 0x3FC5F191u, 0x27FE1BB7u,
    0x12CCA3AAu, 0x0AF7498Cu, 0x22BB77E6u, 0x3A809DC0u, 0x354F2933u, 0x2D74C315u,
    0x0538FD7Fu, 0x1D031759u, 0x2831AF44u, 0x300A4562u, 0x18467B08u, 0x007D912Eu,
    0x07D912EEu, 0x1FE2F8C8u, 0x37AEC6A2u, 0x2F952C84u, 0x1AA79499u, 0x029C7EBFu,
    0x2AD040D5u, 0x32EBAAF3u, 0x3D241E00u, 0x251FF426u, 0x0D53CA4Cu, 0x1568206Au,
    0x205A9877u, 0x38617251u, 0x102D4C3Bu, 0x0816A61Du,
};
inline uint32_t crcChunkTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChunkTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TileLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemTileLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveTileLayout(ItemTileLayout* items, size_t n, float avail, float gap = 4.0f) {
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

// BucketDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct BucketDecoder {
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

// SocketLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemSocketLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveSocketLayout(ItemSocketLayout* items, size_t n, float avail, float gap = 8.0f) {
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

// CursorVecShared: 3-component vector helpers.
struct CursorVecShared { float x, y, z; };
inline CursorVecShared operator+(CursorVecShared a, CursorVecShared b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline CursorVecShared operator-(CursorVecShared a, CursorVecShared b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline CursorVecShared operator*(CursorVecShared a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(CursorVecShared a, CursorVecShared b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline CursorVecShared cross(CursorVecShared a, CursorVecShared b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(CursorVecShared a) { return std::sqrt(dot(a, a)); }
inline CursorVecShared normalize(CursorVecShared a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : CursorVecShared{0, 0, 0}; }
inline CursorVecShared lerp(CursorVecShared a, CursorVecShared b, float t) { return a + (b - a) * t; }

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

// BoneLayoutPacked: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBoneLayoutPacked { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBoneLayoutPacked(ItemBoneLayoutPacked* items, size_t n, float avail, float gap = 2.0f) {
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

// EpochDecoderLite: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct EpochDecoderLite {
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

// ShardLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemShardLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveShardLayout(ItemShardLayout* items, size_t n, float avail, float gap = 4.0f) {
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
