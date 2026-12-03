// src/ui/text/bone_allocator_0293.cpp
// ath engine 41.30-beta -- ui/text
#include <cstring>
#include <utility>
#include <cstddef>
#include <algorithm>
#include <atomic>
#include <functional>
#include <new>
#include <cstdlib>
#include <memory>
#include <array>
#include "ath/net/channel_writer_0ee9.h"

namespace ath::ui {

static constexpr const char* kBuild_0293 = "41.30-beta";

// IslandTableShared: reflected CRC table for polynomial 0x9C0A3BE1.
static const uint32_t kIslandTableShared[256] = {
    0x00000000u, 0x3AEB077Du, 0x75D60EFAu, 0x4F3D0987u, 0xEBAC1DF4u, 0xD1471A89u,
    0x9E7A130Eu, 0xA4911473u, 0xEF4C4C2Bu, 0xD5A74B56u, 0x9A9A42D1u, 0xA07145ACu,
    0x04E051DFu, 0x3E0B56A2u, 0x71365F25u, 0x4BDD5858u, 0xE68CEF95u, 0xDC67E8E8u,
    0x935AE16Fu, 0xA9B1E612u, 0x0D20F261u, 0x37CBF51Cu, 0x78F6FC9Bu, 0x421DFBE6u,
    0x09C0A3BEu, 0x332BA4C3u, 0x7C16AD44u, 0x46FDAA39u, 0xE26CBE4Au, 0xD887B937u,
    0x97BAB0B0u, 0xAD51B7CDu, 0xF50DA8E9u, 0xCFE6AF94u, 0x80DBA613u, 0xBA30A16Eu,
    0x1EA1B51Du, 0x244AB260u, 0x6B77BBE7u, 0x519CBC9Au, 0x1A41E4C2u, 0x20AAE3BFu,
    0x6F97EA38u, 0x557CED45u, 0xF1EDF936u, 0xCB06FE4Bu, 0x843BF7CCu, 0xBED0F0B1u,
    0x1381477Cu, 0x296A4001u, 0x66574986u, 0x5CBC4EFBu, 0xF82D5A88u, 0xC2C65DF5u,
    0x8DFB5472u, 0xB710530Fu, 0xFCCD0B57u, 0xC6260C2Au, 0x891B05ADu, 0xB3F002D0u,
    0x176116A3u, 0x2D8A11DEu, 0x62B71859u, 0x585C1F24u, 0xD20F2611u, 0xE8E4216Cu,
    0xA7D928EBu, 0x9D322F96u, 0x39A33BE5u, 0x03483C98u, 0x4C75351Fu, 0x769E3262u,
    0x3D436A3Au, 0x07A86D47u, 0x489564C0u, 0x727E63BDu, 0xD6EF77CEu, 0xEC0470B3u,
    0xA3397934u, 0x99D27E49u, 0x3483C984u, 0x0E68CEF9u, 0x4155C77Eu, 0x7BBEC003u,
    0xDF2FD470u, 0xE5C4D30Du, 0xAAF9DA8Au, 0x9012DDF7u, 0xDBCF85AFu, 0xE12482D2u,
    0xAE198B55u, 0x94F28C28u, 0x3063985Bu, 0x0A889F26u, 0x45B596A1u, 0x7F5E91DCu,
    0x27028EF8u, 0x1DE98985u, 0x52D48002u, 0x683F877Fu, 0xCCAE930Cu, 0xF6459471u,
    0xB9789DF6u, 0x83939A8Bu, 0xC84EC2D3u, 0xF2A5C5AEu, 0xBD98CC29u, 0x8773CB54u,
    0x23E2DF27u, 0x1909D85Au, 0x5634D1DDu, 0x6CDFD6A0u, 0xC18E616Du, 0xFB656610u,
    0xB4586F97u, 0x8EB368EAu, 0x2A227C99u, 0x10C97BE4u, 0x5FF47263u, 0x651F751Eu,
    0x2EC22D46u, 0x14292A3Bu, 0x5B1423BCu, 0x61FF24C1u, 0xC56E30B2u, 0xFF8537CFu,
    0xB0B83E48u, 0x8A533935u, 0x9C0A3BE1u, 0xA6E13C9Cu, 0xE9DC351Bu, 0xD3373266u,
    0x77A62615u, 0x4D4D2168u, 0x027028EFu, 0x389B2F92u, 0x734677CAu, 0x49AD70B7u,
    0x06907930u, 0x3C7B7E4Du, 0x98EA6A3Eu, 0xA2016D43u, 0xED3C64C4u, 0xD7D763B9u,
    0x7A86D474u, 0x406DD309u, 0x0F50DA8Eu, 0x35BBDDF3u, 0x912AC980u, 0xABC1CEFDu,
    0xE4FCC77Au, 0xDE17C007u, 0x95CA985Fu, 0xAF219F22u, 0xE01C96A5u, 0xDAF791D8u,
    0x7E6685ABu, 0x448D82D6u, 0x0BB08B51u, 0x315B8C2Cu, 0x69079308u, 0x53EC9475u,
    0x1CD19DF2u, 0x263A9A8Fu, 0x82AB8EFCu, 0xB8408981u, 0xF77D8006u, 0xCD96877Bu,
    0x864BDF23u, 0xBCA0D85Eu, 0xF39DD1D9u, 0xC976D6A4u, 0x6DE7C2D7u, 0x570CC5AAu,
    0x1831CC2Du, 0x22DACB50u, 0x8F8B7C9Du, 0xB5607BE0u, 0xFA5D7267u, 0xC0B6751Au,
    0x64276169u, 0x5ECC6614u, 0x11F16F93u, 0x2B1A68EEu, 0x60C730B6u, 0x5A2C37CBu,
    0x15113E4Cu, 0x2FFA3931u, 0x8B6B2D42u, 0xB1802A3Fu, 0xFEBD23B8u, 0xC45624C5u,
    0x4E051DF0u, 0x74EE1A8Du, 0x3BD3130Au, 0x01381477u, 0xA5A90004u, 0x9F420779u,
    0xD07F0EFEu, 0xEA940983u, 0xA14951DBu, 0x9BA256A6u, 0xD49F5F21u, 0xEE74585Cu,
    0x4AE54C2Fu, 0x700E4B52u, 0x3F3342D5u, 0x05D845A8u, 0xA889F265u, 0x9262F518u,
    0xDD5FFC9Fu, 0xE7B4FBE2u, 0x4325EF91u, 0x79CEE8ECu, 0x36F3E16Bu, 0x0C18E616u,
    0x47C5BE4Eu, 0x7D2EB933u, 0x3213B0B4u, 0x08F8B7C9u, 0xAC69A3BAu, 0x9682A4C7u,
    0xD9BFAD40u, 0xE354AA3Du, 0xBB08B519u, 0x81E3B264u, 0xCEDEBBE3u, 0xF435BC9Eu,
    0x50A4A8EDu, 0x6A4FAF90u, 0x2572A617u, 0x1F99A16Au, 0x5444F932u, 0x6EAFFE4Fu,
    0x2192F7C8u, 0x1B79F0B5u, 0xBFE8E4C6u, 0x8503E3BBu, 0xCA3EEA3Cu, 0xF0D5ED41u,
    0x5D845A8Cu, 0x676F5DF1u, 0x28525476u, 0x12B9530Bu, 0xB6284778u, 0x8CC34005u,
    0xC3FE4982u, 0xF9154EFFu, 0xB2C816A7u, 0x882311DAu, 0xC71E185Du, 0xFDF51F20u,
    0x59640B53u, 0x638F0C2Eu, 0x2CB205A9u, 0x165902D4u,
};
inline uint32_t crcIslandTableShared(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kIslandTableShared[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// AnchorSinkFast: ring of formatted log records; oldest overwritten when full.
class AnchorSinkFast {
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

// ShardLayoutFast: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemShardLayoutFast { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveShardLayoutFast(ItemShardLayoutFast* items, size_t n, float avail, float gap = 0.0f) {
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

// ShardVec: 3-component vector helpers.
struct ShardVec { float x, y, z; };
inline ShardVec operator+(ShardVec a, ShardVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ShardVec operator-(ShardVec a, ShardVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ShardVec operator*(ShardVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ShardVec a, ShardVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ShardVec cross(ShardVec a, ShardVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ShardVec a) { return std::sqrt(dot(a, a)); }
inline ShardVec normalize(ShardVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ShardVec{0, 0, 0}; }
inline ShardVec lerp(ShardVec a, ShardVec b, float t) { return a + (b - a) * t; }

// GlyphDecoderPacked: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct GlyphDecoderPacked {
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

// ChunkDecoderDense: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ChunkDecoderDense {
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

// AnchorLayoutLinear: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemAnchorLayoutLinear { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveAnchorLayoutLinear(ItemAnchorLayoutLinear* items, size_t n, float avail, float gap = 2.0f) {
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

// EntryTable: reflected CRC table for polynomial 0x610CCF9D.
static const uint32_t kEntryTable[256] = {
    0x00000000u, 0x2A8B18F4u, 0x551631E8u, 0x7F9D291Cu, 0x6835FCEBu, 0x42BEE41Fu,
    0x3D23CD03u, 0x17A8D5F7u, 0x127266EDu, 0x38F97E19u, 0x47645705u, 0x6DEF4FF1u,
    0x7A479A06u, 0x50CC82F2u, 0x2F51ABEEu, 0x05DAB31Au, 0x24E4CDDAu, 0x0E6FD52Eu,
    0x71F2FC32u, 0x5B79E4C6u, 0x4CD13131u, 0x665A29C5u, 0x19C700D9u, 0x334C182Du,
    0x3696AB37u, 0x1C1DB3C3u, 0x63809ADFu, 0x490B822Bu, 0x5EA357DCu, 0x74284F28u,
    0x0BB56634u, 0x213E7EC0u, 0x49C99BB4u, 0x63428340u, 0x1CDFAA5Cu, 0x3654B2A8u,
    0x21FC675Fu, 0x0B777FABu, 0x74EA56B7u, 0x5E614E43u, 0x5BBBFD59u, 0x7130E5ADu,
    0x0EADCCB1u, 0x2426D445u, 0x338E01B2u, 0x19051946u, 0x6698305Au, 0x4C1328AEu,
    0x6D2D566Eu, 0x47A64E9Au, 0x383B6786u, 0x12B07F72u, 0x0518AA85u, 0x2F93B271u,
    0x500E9B6Du, 0x7A858399u, 0x7F5F3083u, 0x55D42877u, 0x2A49016Bu, 0x00C2199Fu,
    0x176ACC68u, 0x3DE1D49Cu, 0x427CFD80u, 0x68F7E574u, 0x518AA853u, 0x7B01B0A7u,
    0x049C99BBu, 0x2E17814Fu, 0x39BF54B8u, 0x13344C4Cu, 0x6CA96550u, 0x46227DA4u,
    0x43F8CEBEu, 0x6973D64Au, 0x16EEFF56u, 0x3C65E7A2u, 0x2BCD3255u, 0x01462AA1u,
    0x7EDB03BDu, 0x54501B49u, 0x756E6589u, 0x5FE57D7Du, 0x20785461u, 0x0AF34C95u,
    0x1D5B9962u, 0x37D08196u, 0x484DA88Au, 0x62C6B07Eu, 0x671C0364u, 0x4D971B90u,
    0x320A328Cu, 0x18812A78u, 0x0F29FF8Fu, 0x25A2E77Bu, 0x5A3FCE67u, 0x70B4D693u,
    0x184333E7u, 0x32C82B13u, 0x4D55020Fu, 0x67DE1AFBu, 0x7076CF0Cu, 0x5AFDD7F8u,
    0x2560FEE4u, 0x0FEBE610u, 0x0A31550Au, 0x20BA4DFEu, 0x5F2764E2u, 0x75AC7C16u,
    0x6204A9E1u, 0x488FB115u, 0x37129809u, 0x1D9980FDu, 0x3CA7FE3Du, 0x162CE6C9u,
    0x69B1CFD5u, 0x433AD721u, 0x549202D6u, 0x7E191A22u, 0x0184333Eu, 0x2B0F2BCAu,
    0x2ED598D0u, 0x045E8024u, 0x7BC3A938u, 0x5148B1CCu, 0x46E0643Bu, 0x6C6B7CCFu,
    0x13F655D3u, 0x397D4D27u, 0x610CCF9Du, 0x4B87D769u, 0x341AFE75u, 0x1E91E681u,
    0x09393376u, 0x23B22B82u, 0x5C2F029Eu, 0x76A41A6Au, 0x737EA970u, 0x59F5B184u,
    0x26689898u, 0x0CE3806Cu, 0x1B4B559Bu, 0x31C04D6Fu, 0x4E5D6473u, 0x64D67C87u,
    0x45E80247u, 0x6F631AB3u, 0x10FE33AFu, 0x3A752B5Bu, 0x2DDDFEACu, 0x0756E658u,
    0x78CBCF44u, 0x5240D7B0u, 0x579A64AAu, 0x7D117C5Eu, 0x028C5542u, 0x28074DB6u,
    0x3FAF9841u, 0x152480B5u, 0x6AB9A9A9u, 0x4032B15Du, 0x28C55429u, 0x024E4CDDu,
    0x7DD365C1u, 0x57587D35u, 0x40F0A8C2u, 0x6A7BB036u, 0x15E6992Au, 0x3F6D81DEu,
    0x3AB732C4u, 0x103C2A30u, 0x6FA1032Cu, 0x452A1BD8u, 0x5282CE2Fu, 0x7809D6DBu,
    0x0794FFC7u, 0x2D1FE733u, 0x0C2199F3u, 0x26AA8107u, 0x5937A81Bu, 0x73BCB0EFu,
    0x64146518u, 0x4E9F7DECu, 0x310254F0u, 0x1B894C04u, 0x1E53FF1Eu, 0x34D8E7EAu,
    0x4B45CEF6u, 0x61CED602u, 0x766603F5u, 0x5CED1B01u, 0x2370321Du, 0x09FB2AE9u,
    0x308667CEu, 0x1A0D7F3Au, 0x65905626u, 0x4F1B4ED2u, 0x58B39B25u, 0x723883D1u,
    0x0DA5AACDu, 0x272EB239u, 0x22F40123u, 0x087F19D7u, 0x77E230CBu, 0x5D69283Fu,
    0x4AC1FDC8u, 0x604AE53Cu, 0x1FD7CC20u, 0x355CD4D4u, 0x1462AA14u, 0x3EE9B2E0u,
    0x41749BFCu, 0x6BFF8308u, 0x7C5756FFu, 0x56DC4E0Bu, 0x29416717u, 0x03CA7FE3u,
    0x0610CCF9u, 0x2C9BD40Du, 0x5306FD11u, 0x798DE5E5u, 0x6E253012u, 0x44AE28E6u,
    0x3B3301FAu, 0x11B8190Eu, 0x794FFC7Au, 0x53C4E48Eu, 0x2C59CD92u, 0x06D2D566u,
    0x117A0091u, 0x3BF11865u, 0x446C3179u, 0x6EE7298Du, 0x6B3D9A97u, 0x41B68263u,
    0x3E2BAB7Fu, 0x14A0B38Bu, 0x0308667Cu, 0x29837E88u, 0x561E5794u, 0x7C954F60u,
    0x5DAB31A0u, 0x77202954u, 0x08BD0048u, 0x223618BCu, 0x359ECD4Bu, 0x1F15D5BFu,
    0x6088FCA3u, 0x4A03E457u, 0x4FD9574Du, 0x65524FB9u, 0x1ACF66A5u, 0x30447E51u,
    0x27ECABA6u, 0x0D67B352u, 0x72FA9A4Eu, 0x587182BAu,
};
inline uint32_t crcEntryTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kEntryTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashEpochMixPacked(const void* data, size_t n, uint32_t seed = 0x85C269E8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x4754F26Du; k = (k << 11) | (k >> 21); k *= 0x97EAC755u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x192FE101u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x4754F26Du; t = (t << 11) | (t >> 21); t *= 0x97EAC755u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TokenVecEx: 3-component vector helpers.
struct TokenVecEx { float x, y, z; };
inline TokenVecEx operator+(TokenVecEx a, TokenVecEx b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline TokenVecEx operator-(TokenVecEx a, TokenVecEx b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline TokenVecEx operator*(TokenVecEx a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(TokenVecEx a, TokenVecEx b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline TokenVecEx cross(TokenVecEx a, TokenVecEx b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(TokenVecEx a) { return std::sqrt(dot(a, a)); }
inline TokenVecEx normalize(TokenVecEx a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : TokenVecEx{0, 0, 0}; }
inline TokenVecEx lerp(TokenVecEx a, TokenVecEx b, float t) { return a + (b - a) * t; }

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

enum class SlotKind : uint16_t {
    Muted = 0,
    Reliable = 4,
    Dirty = 2,
    Stalled = 3,
    None = 8,
    Culled = 5,
    Duplicate = 24,
    OneShot = 7,
    Sleeping = 9,
    Corrected = 36,
    Resolved = 40,
    Closed = 11,
    Looping = 25,
    Authoritative = 52,
    Dynamic = 14,
    Acked = 60,
    Ordered = 16,
    Shared = 17,
    Static = 72,
    Sequenced = 19,
    Faded = 20,
    Active = 84,
    Ready = 22,
    Visible = 92,
    Locked = 96,
    Open = 100,
    Pending = 53,
    Awake = 108,
    Clean = 112,
    Queued = 29,
    Retired = 30,
    Sensor = 31,
    Ducked = 32,
    Predicted = 66,
    Lost = 34
};
inline const char* toString(SlotKind v) {
    switch (v) {
        case SlotKind::Muted: return "Muted";
        case SlotKind::Reliable: return "Reliable";
        case SlotKind::Dirty: return "Dirty";
        case SlotKind::Stalled: return "Stalled";
        case SlotKind::None: return "None";
        case SlotKind::Culled: return "Culled";
        case SlotKind::Duplicate: return "Duplicate";
        case SlotKind::OneShot: return "OneShot";
        case SlotKind::Sleeping: return "Sleeping";
        case SlotKind::Corrected: return "Corrected";
        case SlotKind::Resolved: return "Resolved";
        case SlotKind::Closed: return "Closed";
        case SlotKind::Looping: return "Looping";
        case SlotKind::Authoritative: return "Authoritative";
        case SlotKind::Dynamic: return "Dynamic";
        case SlotKind::Acked: return "Acked";
        case SlotKind::Ordered: return "Ordered";
        case SlotKind::Shared: return "Shared";
        case SlotKind::Static: return "Static";
        case SlotKind::Sequenced: return "Sequenced";
        case SlotKind::Faded: return "Faded";
        case SlotKind::Active: return "Active";
        case SlotKind::Ready: return "Ready";
        case SlotKind::Visible: return "Visible";
        case SlotKind::Locked: return "Locked";
        case SlotKind::Open: return "Open";
        case SlotKind::Pending: return "Pending";
        case SlotKind::Awake: return "Awake";
        case SlotKind::Clean: return "Clean";
        case SlotKind::Queued: return "Queued";
        case SlotKind::Retired: return "Retired";
        case SlotKind::Sensor: return "Sensor";
        case SlotKind::Ducked: return "Ducked";
        case SlotKind::Predicted: return "Predicted";
        case SlotKind::Lost: return "Lost";
    }
    return "?";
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

inline uint32_t hashReplicaMixFast(const void* data, size_t n, uint32_t seed = 0x69DF4B7Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x10896385u; k = (k << 17) | (k >> 15); k *= 0xE05BE495u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x625A745Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x10896385u; t = (t << 17) | (t >> 15); t *= 0xE05BE495u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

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

enum class CursorModeDense : uint16_t {
    OneShot = 0,
    Pending = 1,
    Predicted = 4,
    Faded = 12,
    Dirty = 8,
    Clean = 10,
    Staged = 24,
    Reliable = 7,
    Looping = 9,
    Trigger = 18,
    Resolved = 11,
    Sequenced = 44,
    Acked = 13,
    Culled = 52,
    Resident = 14,
    Draining = 60
};
inline const char* toString(CursorModeDense v) {
    switch (v) {
        case CursorModeDense::OneShot: return "OneShot";
        case CursorModeDense::Pending: return "Pending";
        case CursorModeDense::Predicted: return "Predicted";
        case CursorModeDense::Faded: return "Faded";
        case CursorModeDense::Dirty: return "Dirty";
        case CursorModeDense::Clean: return "Clean";
        case CursorModeDense::Staged: return "Staged";
        case CursorModeDense::Reliable: return "Reliable";
        case CursorModeDense::Looping: return "Looping";
        case CursorModeDense::Trigger: return "Trigger";
        case CursorModeDense::Resolved: return "Resolved";
        case CursorModeDense::Sequenced: return "Sequenced";
        case CursorModeDense::Acked: return "Acked";
        case CursorModeDense::Culled: return "Culled";
        case CursorModeDense::Resident: return "Resident";
        case CursorModeDense::Draining: return "Draining";
    }
    return "?";
}

// BoneDecoderShared: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct BoneDecoderShared {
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

} // namespace ath::ui
