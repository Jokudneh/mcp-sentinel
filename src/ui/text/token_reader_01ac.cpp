// src/ui/text/token_reader_01ac.cpp
// ath engine 41.30-beta -- ui/text
#include <array>
#include <condition_variable>
#include <cstdint>
#include <string>
#include <algorithm>
#include "ath/render/chunk_registry_0e72.h"
#include "ath/audio/node_map_02e1.h"

namespace ath::ui {

static constexpr const char* kBuild_01ac = "41.30-beta";

// InputLayoutEx: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemInputLayoutEx { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveInputLayoutEx(ItemInputLayoutEx* items, size_t n, float avail, float gap = 0.0f) {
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

// HandleSink: ring of formatted log records; oldest overwritten when full.
class HandleSink {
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

// CellTableSparse: reflected CRC table for polynomial 0x77452C3F.
static const uint32_t kCellTableSparse[256] = {
    0x00000000u, 0x7676B2D7u, 0x02673DD1u, 0x74118F06u, 0x04CE7BA2u, 0x72B8C975u,
    0x06A94673u, 0x70DFF4A4u, 0x099CF744u, 0x7FEA4593u, 0x0BFBCA95u, 0x7D8D7842u,
    0x0D528CE6u, 0x7B243E31u, 0x0F35B137u, 0x794303E0u, 0x1339EE88u, 0x654F5C5Fu,
    0x115ED359u, 0x6728618Eu, 0x17F7952Au, 0x618127FDu, 0x1590A8FBu, 0x63E61A2Cu,
    0x1AA519CCu, 0x6CD3AB1Bu, 0x18C2241Du, 0x6EB496CAu, 0x1E6B626Eu, 0x681DD0B9u,
    0x1C0C5FBFu, 0x6A7AED68u, 0x2673DD10u, 0x50056FC7u, 0x2414E0C1u, 0x52625216u,
    0x22BDA6B2u, 0x54CB1465u, 0x20DA9B63u, 0x56AC29B4u, 0x2FEF2A54u, 0x59999883u,
    0x2D881785u, 0x5BFEA552u, 0x2B2151F6u, 0x5D57E321u, 0x29466C27u, 0x5F30DEF0u,
    0x354A3398u, 0x433C814Fu, 0x372D0E49u, 0x415BBC9Eu, 0x3184483Au, 0x47F2FAEDu,
    0x33E375EBu, 0x4595C73Cu, 0x3CD6C4DCu, 0x4AA0760Bu, 0x3EB1F90Du, 0x48C74BDAu,
    0x3818BF7Eu, 0x4E6E0DA9u, 0x3A7F82AFu, 0x4C093078u, 0x4CE7BA20u, 0x3A9108F7u,
    0x4E8087F1u, 0x38F63526u, 0x4829C182u, 0x3E5F7355u, 0x4A4EFC53u, 0x3C384E84u,
    0x457B4D64u, 0x330DFFB3u, 0x471C70B5u, 0x316AC262u, 0x41B536C6u, 0x37C38411u,
    0x43D20B17u, 0x35A4B9C0u, 0x5FDE54A8u, 0x29A8E67Fu, 0x5DB96979u, 0x2BCFDBAEu,
    0x5B102F0Au, 0x2D669DDDu, 0x597712DBu, 0x2F01A00Cu, 0x5642A3ECu, 0x2034113Bu,
    0x54259E3Du, 0x22532CEAu, 0x528CD84Eu, 0x24FA6A99u, 0x50EBE59Fu, 0x269D5748u,
    0x6A946730u, 0x1CE2D5E7u, 0x68F35AE1u, 0x1E85E836u, 0x6E5A1C92u, 0x182CAE45u,
    0x6C3D2143u, 0x1A4B9394u, 0x63089074u, 0x157E22A3u, 0x616FADA5u, 0x17191F72u,
    0x67C6EBD6u, 0x11B05901u, 0x65A1D607u, 0x13D764D0u, 0x79AD89B8u, 0x0FDB3B6Fu,
    0x7BCAB469u, 0x0DBC06BEu, 0x7D63F21Au, 0x0B1540CDu, 0x7F04CFCBu, 0x09727D1Cu,
    0x70317EFCu, 0x0647CC2Bu, 0x7256432Du, 0x0420F1FAu, 0x74FF055Eu, 0x0289B789u,
    0x7698388Fu, 0x00EE8A58u, 0x77452C3Fu, 0x01339EE8u, 0x752211EEu, 0x0354A339u,
    0x738B579Du, 0x05FDE54Au, 0x71EC6A4Cu, 0x079AD89Bu, 0x7ED9DB7Bu, 0x08AF69ACu,
    0x7CBEE6AAu, 0x0AC8547Du, 0x7A17A0D9u, 0x0C61120Eu, 0x78709D08u, 0x0E062FDFu,
    0x647CC2B7u, 0x120A7060u, 0x661BFF66u, 0x106D4DB1u, 0x60B2B915u, 0x16C40BC2u,
    0x62D584C4u, 0x14A33613u, 0x6DE035F3u, 0x1B968724u, 0x6F870822u, 0x19F1BAF5u,
    0x692E4E51u, 0x1F58FC86u, 0x6B497380u, 0x1D3FC157u, 0x5136F12Fu, 0x274043F8u,
    0x5351CCFEu, 0x25277E29u, 0x55F88A8Du, 0x238E385Au, 0x579FB75Cu, 0x21E9058Bu,
    0x58AA066Bu, 0x2EDCB4BCu, 0x5ACD3BBAu, 0x2CBB896Du, 0x5C647DC9u, 0x2A12CF1Eu,
    0x5E034018u, 0x2875F2CFu, 0x420F1FA7u, 0x3479AD70u, 0x40682276u, 0x361E90A1u,
    0x46C16405u, 0x30B7D6D2u, 0x44A659D4u, 0x32D0EB03u, 0x4B93E8E3u, 0x3DE55A34u,
    0x49F4D532u, 0x3F8267E5u, 0x4F5D9341u, 0x392B2196u, 0x4D3AAE90u, 0x3B4C1C47u,
    0x3BA2961Fu, 0x4DD424C8u, 0x39C5ABCEu, 0x4FB31919u, 0x3F6CEDBDu, 0x491A5F6Au,
    0x3D0BD06Cu, 0x4B7D62BBu, 0x323E615Bu, 0x4448D38Cu, 0x30595C8Au, 0x462FEE5Du,
    0x36F01AF9u, 0x4086A82Eu, 0x34972728u, 0x42E195FFu, 0x289B7897u, 0x5EEDCA40u,
    0x2AFC4546u, 0x5C8AF791u, 0x2C550335u, 0x5A23B1E2u, 0x2E323EE4u, 0x58448C33u,
    0x21078FD3u, 0x57713D04u, 0x2360B202u, 0x551600D5u, 0x25C9F471u, 0x53BF46A6u,
    0x27AEC9A0u, 0x51D87B77u, 0x1DD14B0Fu, 0x6BA7F9D8u, 0x1FB676DEu, 0x69C0C409u,
    0x191F30ADu, 0x6F69827Au, 0x1B780D7Cu, 0x6D0EBFABu, 0x144DBC4Bu, 0x623B0E9Cu,
    0x162A819Au, 0x605C334Du, 0x1083C7E9u, 0x66F5753Eu, 0x12E4FA38u, 0x649248EFu,
    0x0EE8A587u, 0x789E1750u, 0x0C8F9856u, 0x7AF92A81u, 0x0A26DE25u, 0x7C506CF2u,
    0x0841E3F4u, 0x7E375123u, 0x077452C3u, 0x7102E014u, 0x05136F12u, 0x7365DDC5u,
    0x03BA2961u, 0x75CC9BB6u, 0x01DD14B0u, 0x77ABA667u,
};
inline uint32_t crcCellTableSparse(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCellTableSparse[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ChunkLayoutStable: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemChunkLayoutStable { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveChunkLayoutStable(ItemChunkLayoutStable* items, size_t n, float avail, float gap = 2.0f) {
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

// RegionLayoutMt: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemRegionLayoutMt { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveRegionLayoutMt(ItemRegionLayoutMt* items, size_t n, float avail, float gap = 0.0f) {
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

// EpochLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemEpochLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveEpochLayout(ItemEpochLayout* items, size_t n, float avail, float gap = 0.0f) {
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

// RegionDecoderFast: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct RegionDecoderFast {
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

// EpochDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct EpochDecoder {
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

// SocketTable: reflected CRC table for polynomial 0x208EB21D.
static const uint32_t kSocketTable[256] = {
    0x00000000u, 0x19A3A7B5u, 0x33474F6Au, 0x2AE4E8DFu, 0x2793FAEFu, 0x3E305D5Au,
    0x14D4B585u, 0x0D771230u, 0x0E3A91E5u, 0x17993650u, 0x3D7DDE8Fu, 0x24DE793Au,
    0x29A96B0Au, 0x300ACCBFu, 0x1AEE2460u, 0x034D83D5u, 0x1C7523CAu, 0x05D6847Fu,
    0x2F326CA0u, 0x3691CB15u, 0x3BE6D925u, 0x22457E90u, 0x08A1964Fu, 0x110231FAu,
    0x124FB22Fu, 0x0BEC159Au, 0x2108FD45u, 0x38AB5AF0u, 0x35DC48C0u, 0x2C7FEF75u,
    0x069B07AAu, 0x1F38A01Fu, 0x38EA4794u, 0x2149E021u, 0x0BAD08FEu, 0x120EAF4Bu,
    0x1F79BD7Bu, 0x06DA1ACEu, 0x2C3EF211u, 0x359D55A4u, 0x36D0D671u, 0x2F7371C4u,
    0x0597991Bu, 0x1C343EAEu, 0x11432C9Eu, 0x08E08B2Bu, 0x220463F4u, 0x3BA7C441u,
    0x249F645Eu, 0x3D3CC3EBu, 0x17D82B34u, 0x0E7B8C81u, 0x030C9EB1u, 0x1AAF3904u,
    0x304BD1DBu, 0x29E8766Eu, 0x2AA5F5BBu, 0x3306520Eu, 0x19E2BAD1u, 0x00411D64u,
    0x0D360F54u, 0x1495A8E1u, 0x3E71403Eu, 0x27D2E78Bu, 0x30C9EB13u, 0x296A4CA6u,
    0x038EA479u, 0x1A2D03CCu, 0x175A11FCu, 0x0EF9B649u, 0x241D5E96u, 0x3DBEF923u,
    0x3EF37AF6u, 0x2750DD43u, 0x0DB4359Cu, 0x14179229u, 0x19608019u, 0x00C327ACu,
    0x2A27CF73u, 0x338468C6u, 0x2CBCC8D9u, 0x351F6F6Cu, 0x1FFB87B3u, 0x06582006u,
    0x0B2F3236u, 0x128C9583u, 0x38687D5Cu, 0x21CBDAE9u, 0x2286593Cu, 0x3B25FE89u,
    0x11C11656u, 0x0862B1E3u, 0x0515A3D3u, 0x1CB60466u, 0x3652ECB9u, 0x2FF14B0Cu,
    0x0823AC87u, 0x11800B32u, 0x3B64E3EDu, 0x22C74458u, 0x2FB05668u, 0x3613F1DDu,
    0x1CF71902u, 0x0554BEB7u, 0x06193D62u, 0x1FBA9AD7u, 0x355E7208u, 0x2CFDD5BDu,
    0x218AC78Du, 0x38296038u, 0x12CD88E7u, 0x0B6E2F52u, 0x14568F4Du, 0x0DF528F8u,
    0x2711C027u, 0x3EB26792u, 0x33C575A2u, 0x2A66D217u, 0x00823AC8u, 0x19219D7Du,
    0x1A6C1EA8u, 0x03CFB91Du, 0x292B51C2u, 0x3088F677u, 0x3DFFE447u, 0x245C43F2u,
    0x0EB8AB2Du, 0x171B0C98u, 0x208EB21Du, 0x392D15A8u, 0x13C9FD77u, 0x0A6A5AC2u,
    0x071D48F2u, 0x1EBEEF47u, 0x345A0798u, 0x2DF9A02Du, 0x2EB423F8u, 0x3717844Du,
    0x1DF36C92u, 0x0450CB27u, 0x0927D917u, 0x10847EA2u, 0x3A60967Du, 0x23C331C8u,
    0x3CFB91D7u, 0x25583662u, 0x0FBCDEBDu, 0x161F7908u, 0x1B686B38u, 0x02CBCC8Du,
    0x282F2452u, 0x318C83E7u, 0x32C10032u, 0x2B62A787u, 0x01864F58u, 0x1825E8EDu,
    0x1552FADDu, 0x0CF15D68u, 0x2615B5B7u, 0x3FB61202u, 0x1864F589u, 0x01C7523Cu,
    0x2B23BAE3u, 0x32801D56u, 0x3FF70F66u, 0x2654A8D3u, 0x0CB0400Cu, 0x1513E7B9u,
    0x165E646Cu, 0x0FFDC3D9u, 0x25192B06u, 0x3CBA8CB3u, 0x31CD9E83u, 0x286E3936u,
    0x028AD1E9u, 0x1B29765Cu, 0x0411D643u, 0x1DB271F6u, 0x37569929u, 0x2EF53E9Cu,
    0x23822CACu, 0x3A218B19u, 0x10C563C6u, 0x0966C473u, 0x0A2B47A6u, 0x1388E013u,
    0x396C08CCu, 0x20CFAF79u, 0x2DB8BD49u, 0x341B1AFCu, 0x1EFFF223u, 0x075C5596u,
    0x1047590Eu, 0x09E4FEBBu, 0x23001664u, 0x3AA3B1D1u, 0x37D4A3E1u, 0x2E770454u,
    0x0493EC8Bu, 0x1D304B3Eu, 0x1E7DC8EBu, 0x07DE6F5Eu, 0x2D3A8781u, 0x34992034u,
    0x39EE3204u, 0x204D95B1u, 0x0AA97D6Eu, 0x130ADADBu, 0x0C327AC4u, 0x1591DD71u,
    0x3F7535AEu, 0x26D6921Bu, 0x2BA1802Bu, 0x3202279Eu, 0x18E6CF41u, 0x014568F4u,
    0x0208EB21u, 0x1BAB4C94u, 0x314FA44Bu, 0x28EC03FEu, 0x259B11CEu, 0x3C38B67Bu,
    0x16DC5EA4u, 0x0F7FF911u, 0x28AD1E9Au, 0x310EB92Fu, 0x1BEA51F0u, 0x0249F645u,
    0x0F3EE475u, 0x169D43C0u, 0x3C79AB1Fu, 0x25DA0CAAu, 0x26978F7Fu, 0x3F3428CAu,
    0x15D0C015u, 0x0C7367A0u, 0x01047590u, 0x18A7D225u, 0x32433AFAu, 0x2BE09D4Fu,
    0x34D83D50u, 0x2D7B9AE5u, 0x079F723Au, 0x1E3CD58Fu, 0x134BC7BFu, 0x0AE8600Au,
    0x200C88D5u, 0x39AF2F60u, 0x3AE2ACB5u, 0x23410B00u, 0x09A5E3DFu, 0x1006446Au,
    0x1D71565Au, 0x04D2F1EFu, 0x2E361930u, 0x3795BE85u,
};
inline uint32_t crcSocketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSocketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// RegionTable: reflected CRC table for polynomial 0x1CC8B845.
static const uint32_t kRegionTable[256] = {
    0x00000000u, 0x0335E15Bu, 0x066BC2B6u, 0x055E23EDu, 0x0CD7856Cu, 0x0FE26437u,
    0x0ABC47DAu, 0x0989A681u, 0x19AF0AD8u, 0x1A9AEB83u, 0x1FC4C86Eu, 0x1CF12935u,
    0x15788FB4u, 0x164D6EEFu, 0x13134D02u, 0x1026AC59u, 0x0ACF653Bu, 0x09FA8460u,
    0x0CA4A78Du, 0x0F9146D6u, 0x0618E057u, 0x052D010Cu, 0x007322E1u, 0x0346C3BAu,
    0x13606FE3u, 0x10558EB8u, 0x150BAD55u, 0x163E4C0Eu, 0x1FB7EA8Fu, 0x1C820BD4u,
    0x19DC2839u, 0x1AE9C962u, 0x159ECA76u, 0x16AB2B2Du, 0x13F508C0u, 0x10C0E99Bu,
    0x19494F1Au, 0x1A7CAE41u, 0x1F228DACu, 0x1C176CF7u, 0x0C31C0AEu, 0x0F0421F5u,
    0x0A5A0218u, 0x096FE343u, 0x00E645C2u, 0x03D3A499u, 0x068D8774u, 0x05B8662Fu,
    0x1F51AF4Du, 0x1C644E16u, 0x193A6DFBu, 0x1A0F8CA0u, 0x13862A21u, 0x10B3CB7Au,
    0x15EDE897u, 0x16D809CCu, 0x06FEA595u, 0x05CB44CEu, 0x00956723u, 0x03A08678u,
    0x0A2920F9u, 0x091CC1A2u, 0x0C42E24Fu, 0x0F770314u, 0x12ACE467u, 0x1199053Cu,
    0x14C726D1u, 0x17F2C78Au, 0x1E7B610Bu, 0x1D4E8050u, 0x1810A3BDu, 0x1B2542E6u,
    0x0B03EEBFu, 0x08360FE4u, 0x0D682C09u, 0x0E5DCD52u, 0x07D46BD3u, 0x04E18A88u,
    0x01BFA965u, 0x028A483Eu, 0x1863815Cu, 0x1B566007u, 0x1E0843EAu, 0x1D3DA2B1u,
    0x14B40430u, 0x1781E56Bu, 0x12DFC686u, 0x11EA27DDu, 0x01CC8B84u, 0x02F96ADFu,
    0x07A74932u, 0x0492A869u, 0x0D1B0EE8u, 0x0E2EEFB3u, 0x0B70CC5Eu, 0x08452D05u,
    0x07322E11u, 0x0407CF4Au, 0x0159ECA7u, 0x026C0DFCu, 0x0BE5AB7Du, 0x08D04A26u,
    0x0D8E69CBu, 0x0EBB8890u, 0x1E9D24C9u, 0x1DA8C592u, 0x18F6E67Fu, 0x1BC30724u,
    0x124AA1A5u, 0x117F40FEu, 0x14216313u, 0x17148248u, 0x0DFD4B2Au, 0x0EC8AA71u,
    0x0B96899Cu, 0x08A368C7u, 0x012ACE46u, 0x021F2F1Du, 0x07410CF0u, 0x0474EDABu,
    0x145241F2u, 0x1767A0A9u, 0x12398344u, 0x110C621Fu, 0x1885C49Eu, 0x1BB025C5u,
    0x1EEE0628u, 0x1DDBE773u, 0x1CC8B845u, 0x1FFD591Eu, 0x1AA37AF3u, 0x19969BA8u,
    0x101F3D29u, 0x132ADC72u, 0x1674FF9Fu, 0x15411EC4u, 0x0567B29Du, 0x065253C6u,
    0x030C702Bu, 0x00399170u, 0x09B037F1u, 0x0A85D6AAu, 0x0FDBF547u, 0x0CEE141Cu,
    0x1607DD7Eu, 0x15323C25u, 0x106C1FC8u, 0x1359FE93u, 0x1AD05812u, 0x19E5B949u,
    0x1CBB9AA4u, 0x1F8E7BFFu, 0x0FA8D7A6u, 0x0C9D36FDu, 0x09C31510u, 0x0AF6F44Bu,
    0x037F52CAu, 0x004AB391u, 0x0514907Cu, 0x06217127u, 0x09567233u, 0x0A639368u,
    0x0F3DB085u, 0x0C0851DEu, 0x0581F75Fu, 0x06B41604u, 0x03EA35E9u, 0x00DFD4B2u,
    0x10F978EBu, 0x13CC99B0u, 0x1692BA5Du, 0x15A75B06u, 0x1C2EFD87u, 0x1F1B1CDCu,
    0x1A453F31u, 0x1970DE6Au, 0x03991708u, 0x00ACF653u, 0x05F2D5BEu, 0x06C734E5u,
    0x0F4E9264u, 0x0C7B733Fu, 0x092550D2u, 0x0A10B189u, 0x1A361DD0u, 0x1903FC8Bu,
    0x1C5DDF66u, 0x1F683E3Du, 0x16E198BCu, 0x15D479E7u, 0x108A5A0Au, 0x13BFBB51u,
    0x0E645C22u, 0x0D51BD79u, 0x080F9E94u, 0x0B3A7FCFu, 0x02B3D94Eu, 0x01863815u,
    0x04D81BF8u, 0x07EDFAA3u, 0x17CB56FAu, 0x14FEB7A1u, 0x11A0944Cu, 0x12957517u,
    0x1B1CD396u, 0x182932CDu, 0x1D771120u, 0x1E42F07Bu, 0x04AB3919u, 0x079ED842u,
    0x02C0FBAFu, 0x01F51AF4u, 0x087CBC75u, 0x0B495D2Eu, 0x0E177EC3u, 0x0D229F98u,
    0x1D0433C1u, 0x1E31D29Au, 0x1B6FF177u, 0x185A102Cu, 0x11D3B6ADu, 0x12E657F6u,
    0x17B8741Bu, 0x148D9540u, 0x1BFA9654u, 0x18CF770Fu, 0x1D9154E2u, 0x1EA4B5B9u,
    0x172D1338u, 0x1418F263u, 0x1146D18Eu, 0x127330D5u, 0x02559C8Cu, 0x01607DD7u,
    0x043E5E3Au, 0x070BBF61u, 0x0E8219E0u, 0x0DB7F8BBu, 0x08E9DB56u, 0x0BDC3A0Du,
    0x1135F36Fu, 0x12001234u, 0x175E31D9u, 0x146BD082u, 0x1DE27603u, 0x1ED79758u,
    0x1B89B4B5u, 0x18BC55EEu, 0x089AF9B7u, 0x0BAF18ECu, 0x0EF13B01u, 0x0DC4DA5Au,
    0x044D7CDBu, 0x07789D80u, 0x0226BE6Du, 0x01135F36u,
};
inline uint32_t crcRegionTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kRegionTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::ui
