// src/ui/layout/slot_list_04ed.inl
// ath engine 41.30-beta -- ui/layout
#include <mutex>
#include <condition_variable>
#include <thread>
#include <atomic>
#include <utility>
#include "ath/ui/chunk_ring_0dfc.h"

namespace ath::ui {

static constexpr const char* kBuild_04ed = "41.30-beta";

// IslandLayoutDense: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemIslandLayoutDense { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveIslandLayoutDense(ItemIslandLayoutDense* items, size_t n, float avail, float gap = 4.0f) {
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

// SpanLayoutLinear: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemSpanLayoutLinear { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveSpanLayoutLinear(ItemSpanLayoutLinear* items, size_t n, float avail, float gap = 4.0f) {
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

// EntryDecoderStable: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct EntryDecoderStable {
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

// ChunkDecoderFast: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ChunkDecoderFast {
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

// SocketDecoderLocal: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct SocketDecoderLocal {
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

// LaneVec: 3-component vector helpers.
struct LaneVec { float x, y, z; };
inline LaneVec operator+(LaneVec a, LaneVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline LaneVec operator-(LaneVec a, LaneVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline LaneVec operator*(LaneVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(LaneVec a, LaneVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline LaneVec cross(LaneVec a, LaneVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(LaneVec a) { return std::sqrt(dot(a, a)); }
inline LaneVec normalize(LaneVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : LaneVec{0, 0, 0}; }
inline LaneVec lerp(LaneVec a, LaneVec b, float t) { return a + (b - a) * t; }

// SpanTable: reflected CRC table for polynomial 0xFC435683.
static const uint32_t kSpanTable[256] = {
    0x00000000u, 0x9027298Du, 0xD8C8FE1Du, 0x48EFD790u, 0x4917513Du, 0xD93078B0u,
    0x91DFAF20u, 0x01F886ADu, 0x922EA27Au, 0x02098BF7u, 0x4AE65C67u, 0xDAC175EAu,
    0xDB39F347u, 0x4B1EDACAu, 0x03F10D5Au, 0x93D624D7u, 0xDCDBE9F3u, 0x4CFCC07Eu,
    0x041317EEu, 0x94343E63u, 0x95CCB8CEu, 0x05EB9143u, 0x4D0446D3u, 0xDD236F5Eu,
    0x4EF54B89u, 0xDED26204u, 0x963DB594u, 0x061A9C19u, 0x07E21AB4u, 0x97C53339u,
    0xDF2AE4A9u, 0x4F0DCD24u, 0x41317EE1u, 0xD116576Cu, 0x99F980FCu, 0x09DEA971u,
    0x08262FDCu, 0x98010651u, 0xD0EED1C1u, 0x40C9F84Cu, 0xD31FDC9Bu, 0x4338F516u,
    0x0BD72286u, 0x9BF00B0Bu, 0x9A088DA6u, 0x0A2FA42Bu, 0x42C073BBu, 0xD2E75A36u,
    0x9DEA9712u, 0x0DCDBE9Fu, 0x4522690Fu, 0xD5054082u, 0xD4FDC62Fu, 0x44DAEFA2u,
    0x0C353832u, 0x9C1211BFu, 0x0FC43568u, 0x9FE31CE5u, 0xD70CCB75u, 0x472BE2F8u,
    0x46D36455u, 0xD6F44DD8u, 0x9E1B9A48u, 0x0E3CB3C5u, 0x8262FDC2u, 0x1245D44Fu,
    0x5AAA03DFu, 0xCA8D2A52u, 0xCB75ACFFu, 0x5B528572u, 0x13BD52E2u, 0x839A7B6Fu,
    0x104C5FB8u, 0x806B7635u, 0xC884A1A5u, 0x58A38828u, 0x595B0E85u, 0xC97C2708u,
    0x8193F098u, 0x11B4D915u, 0x5EB91431u, 0xCE9E3DBCu, 0x8671EA2Cu, 0x1656C3A1u,
    0x17AE450Cu, 0x87896C81u, 0xCF66BB11u, 0x5F41929Cu, 0xCC97B64Bu, 0x5CB09FC6u,
    0x145F4856u, 0x847861DBu, 0x8580E776u, 0x15A7CEFBu, 0x5D48196Bu, 0xCD6F30E6u,
    0xC3538323u, 0x5374AAAEu, 0x1B9B7D3Eu, 0x8BBC54B3u, 0x8A44D21Eu, 0x1A63FB93u,
    0x528C2C03u, 0xC2AB058Eu, 0x517D2159u, 0xC15A08D4u, 0x89B5DF44u, 0x1992F6C9u,
    0x186A7064u, 0x884D59E9u, 0xC0A28E79u, 0x5085A7F4u, 0x1F886AD0u, 0x8FAF435Du,
    0xC74094CDu, 0x5767BD40u, 0x569F3BEDu, 0xC6B81260u, 0x8E57C5F0u, 0x1E70EC7Du,
    0x8DA6C8AAu, 0x1D81E127u, 0x556E36B7u, 0xC5491F3Au, 0xC4B19997u, 0x5496B01Au,
    0x1C79678Au, 0x8C5E4E07u, 0xFC435683u, 0x6C647F0Eu, 0x248BA89Eu, 0xB4AC8113u,
    0xB55407BEu, 0x25732E33u, 0x6D9CF9A3u, 0xFDBBD02Eu, 0x6E6DF4F9u, 0xFE4ADD74u,
    0xB6A50AE4u, 0x26822369u, 0x277AA5C4u, 0xB75D8C49u, 0xFFB25BD9u, 0x6F957254u,
    0x2098BF70u, 0xB0BF96FDu, 0xF850416Du, 0x687768E0u, 0x698FEE4Du, 0xF9A8C7C0u,
    0xB1471050u, 0x216039DDu, 0xB2B61D0Au, 0x22913487u, 0x6A7EE317u, 0xFA59CA9Au,
    0xFBA14C37u, 0x6B8665BAu, 0x2369B22Au, 0xB34E9BA7u, 0xBD722862u, 0x2D5501EFu,
    0x65BAD67Fu, 0xF59DFFF2u, 0xF465795Fu, 0x644250D2u, 0x2CAD8742u, 0xBC8AAECFu,
    0x2F5C8A18u, 0xBF7BA395u, 0xF7947405u, 0x67B35D88u, 0x664BDB25u, 0xF66CF2A8u,
    0xBE832538u, 0x2EA40CB5u, 0x61A9C191u, 0xF18EE81Cu, 0xB9613F8Cu, 0x29461601u,
    0x28BE90ACu, 0xB899B921u, 0xF0766EB1u, 0x6051473Cu, 0xF38763EBu, 0x63A04A66u,
    0x2B4F9DF6u, 0xBB68B47Bu, 0xBA9032D6u, 0x2AB71B5Bu, 0x6258CCCBu, 0xF27FE546u,
    0x7E21AB41u, 0xEE0682CCu, 0xA6E9555Cu, 0x36CE7CD1u, 0x3736FA7Cu, 0xA711D3F1u,
    0xEFFE0461u, 0x7FD92DECu, 0xEC0F093Bu, 0x7C2820B6u, 0x34C7F726u, 0xA4E0DEABu,
    0xA5185806u, 0x353F718Bu, 0x7DD0A61Bu, 0xEDF78F96u, 0xA2FA42B2u, 0x32DD6B3Fu,
    0x7A32BCAFu, 0xEA159522u, 0xEBED138Fu, 0x7BCA3A02u, 0x3325ED92u, 0xA302C41Fu,
    0x30D4E0C8u, 0xA0F3C945u, 0xE81C1ED5u, 0x783B3758u, 0x79C3B1F5u, 0xE9E49878u,
    0xA10B4FE8u, 0x312C6665u, 0x3F10D5A0u, 0xAF37FC2Du, 0xE7D82BBDu, 0x77FF0230u,
    0x7607849Du, 0xE620AD10u, 0xAECF7A80u, 0x3EE8530Du, 0xAD3E77DAu, 0x3D195E57u,
    0x75F689C7u, 0xE5D1A04Au, 0xE42926E7u, 0x740E0F6Au, 0x3CE1D8FAu, 0xACC6F177u,
    0xE3CB3C53u, 0x73EC15DEu, 0x3B03C24Eu, 0xAB24EBC3u, 0xAADC6D6Eu, 0x3AFB44E3u,
    0x72149373u, 0xE233BAFEu, 0x71E59E29u, 0xE1C2B7A4u, 0xA92D6034u, 0x390A49B9u,
    0x38F2CF14u, 0xA8D5E699u, 0xE03A3109u, 0x701D1884u,
};
inline uint32_t crcSpanTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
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

// TicketDecoderStable: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct TicketDecoderStable {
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

// PixelTableLite: reflected CRC table for polynomial 0x4CA4E453.
static const uint32_t kPixelTableLite[256] = {
    0x00000000u, 0x752AA7F8u, 0x731C8757u, 0x063620AFu, 0x7F70C609u, 0x0A5A61F1u,
    0x0C6C415Eu, 0x7946E6A6u, 0x67A844B5u, 0x1282E34Du, 0x14B4C3E2u, 0x619E641Au,
    0x18D882BCu, 0x6DF22544u, 0x6BC405EBu, 0x1EEEA213u, 0x561941CDu, 0x2333E635u,
    0x2505C69Au, 0x502F6162u, 0x296987C4u, 0x5C43203Cu, 0x5A750093u, 0x2F5FA76Bu,
    0x31B10578u, 0x449BA280u, 0x42AD822Fu, 0x378725D7u, 0x4EC1C371u, 0x3BEB6489u,
    0x3DDD4426u, 0x48F7E3DEu, 0x357B4B3Du, 0x4051ECC5u, 0x4667CC6Au, 0x334D6B92u,
    0x4A0B8D34u, 0x3F212ACCu, 0x39170A63u, 0x4C3DAD9Bu, 0x52D30F88u, 0x27F9A870u,
    0x21CF88DFu, 0x54E52F27u, 0x2DA3C981u, 0x58896E79u, 0x5EBF4ED6u, 0x2B95E92Eu,
    0x63620AF0u, 0x1648AD08u, 0x107E8DA7u, 0x65542A5Fu, 0x1C12CCF9u, 0x69386B01u,
    0x6F0E4BAEu, 0x1A24EC56u, 0x04CA4E45u, 0x71E0E9BDu, 0x77D6C912u, 0x02FC6EEAu,
    0x7BBA884Cu, 0x0E902FB4u, 0x08A60F1Bu, 0x7D8CA8E3u, 0x6AF6967Au, 0x1FDC3182u,
    0x19EA112Du, 0x6CC0B6D5u, 0x15865073u, 0x60ACF78Bu, 0x669AD724u, 0x13B070DCu,
    0x0D5ED2CFu, 0x78747537u, 0x7E425598u, 0x0B68F260u, 0x722E14C6u, 0x0704B33Eu,
    0x01329391u, 0x74183469u, 0x3CEFD7B7u, 0x49C5704Fu, 0x4FF350E0u, 0x3AD9F718u,
    0x439F11BEu, 0x36B5B646u, 0x308396E9u, 0x45A93111u, 0x5B479302u, 0x2E6D34FAu,
    0x285B1455u, 0x5D71B3ADu, 0x2437550Bu, 0x511DF2F3u, 0x572BD25Cu, 0x220175A4u,
    0x5F8DDD47u, 0x2AA77ABFu, 0x2C915A10u, 0x59BBFDE8u, 0x20FD1B4Eu, 0x55D7BCB6u,
    0x53E19C19u, 0x26CB3BE1u, 0x382599F2u, 0x4D0F3E0Au, 0x4B391EA5u, 0x3E13B95Du,
    0x47555FFBu, 0x327FF803u, 0x3449D8ACu, 0x41637F54u, 0x09949C8Au, 0x7CBE3B72u,
    0x7A881BDDu, 0x0FA2BC25u, 0x76E45A83u, 0x03CEFD7Bu, 0x05F8DDD4u, 0x70D27A2Cu,
    0x6E3CD83Fu, 0x1B167FC7u, 0x1D205F68u, 0x680AF890u, 0x114C1E36u, 0x6466B9CEu,
    0x62509961u, 0x177A3E99u, 0x4CA4E453u, 0x398E43ABu, 0x3FB86304u, 0x4A92C4FCu,
    0x33D4225Au, 0x46FE85A2u, 0x40C8A50Du, 0x35E202F5u, 0x2B0CA0E6u, 0x5E26071Eu,
    0x581027B1u, 0x2D3A8049u, 0x547C66EFu, 0x2156C117u, 0x2760E1B8u, 0x524A4640u,
    0x1ABDA59Eu, 0x6F970266u, 0x69A122C9u, 0x1C8B8531u, 0x65CD6397u, 0x10E7C46Fu,
    0x16D1E4C0u, 0x63FB4338u, 0x7D15E12Bu, 0x083F46D3u, 0x0E09667Cu, 0x7B23C184u,
    0x02652722u, 0x774F80DAu, 0x7179A075u, 0x0453078Du, 0x79DFAF6Eu, 0x0CF50896u,
    0x0AC32839u, 0x7FE98FC1u, 0x06AF6967u, 0x7385CE9Fu, 0x75B3EE30u, 0x009949C8u,
    0x1E77EBDBu, 0x6B5D4C23u, 0x6D6B6C8Cu, 0x1841CB74u, 0x61072DD2u, 0x142D8A2Au,
    0x121BAA85u, 0x67310D7Du, 0x2FC6EEA3u, 0x5AEC495Bu, 0x5CDA69F4u, 0x29F0CE0Cu,
    0x50B628AAu, 0x259C8F52u, 0x23AAAFFDu, 0x56800805u, 0x486EAA16u, 0x3D440DEEu,
    0x3B722D41u, 0x4E588AB9u, 0x371E6C1Fu, 0x4234CBE7u, 0x4402EB48u, 0x31284CB0u,
    0x26527229u, 0x5378D5D1u, 0x554EF57Eu, 0x20645286u, 0x5922B420u, 0x2C0813D8u,
    0x2A3E3377u, 0x5F14948Fu, 0x41FA369Cu, 0x34D09164u, 0x32E6B1CBu, 0x47CC1633u,
    0x3E8AF095u, 0x4BA0576Du, 0x4D9677C2u, 0x38BCD03Au, 0x704B33E4u, 0x0561941Cu,
    0x0357B4B3u, 0x767D134Bu, 0x0F3BF5EDu, 0x7A115215u, 0x7C2772BAu, 0x090DD542u,
    0x17E37751u, 0x62C9D0A9u, 0x64FFF006u, 0x11D557FEu, 0x6893B158u, 0x1DB916A0u,
    0x1B8F360Fu, 0x6EA591F7u, 0x13293914u, 0x66039EECu, 0x6035BE43u, 0x151F19BBu,
    0x6C59FF1Du, 0x197358E5u, 0x1F45784Au, 0x6A6FDFB2u, 0x74817DA1u, 0x01ABDA59u,
    0x079DFAF6u, 0x72B75D0Eu, 0x0BF1BBA8u, 0x7EDB1C50u, 0x78ED3CFFu, 0x0DC79B07u,
    0x453078D9u, 0x301ADF21u, 0x362CFF8Eu, 0x43065876u, 0x3A40BED0u, 0x4F6A1928u,
    0x495C3987u, 0x3C769E7Fu, 0x22983C6Cu, 0x57B29B94u, 0x5184BB3Bu, 0x24AE1CC3u,
    0x5DE8FA65u, 0x28C25D9Du, 0x2EF47D32u, 0x5BDEDACAu,
};
inline uint32_t crcPixelTableLite(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPixelTableLite[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TokenSink: ring of formatted log records; oldest overwritten when full.
class TokenSink {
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[248]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// BoneLayoutMt: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemBoneLayoutMt { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveBoneLayoutMt(ItemBoneLayoutMt* items, size_t n, float avail, float gap = 0.0f) {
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

// LayerDecoderLite: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct LayerDecoderLite {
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

enum class ProbeKind : uint16_t {
    Locked = 0,
    Authoritative = 1,
    Pending = 8,
    Acked = 12,
    Sleeping = 4,
    Late = 20,
    Duplicate = 6,
    Occluded = 7,
    Dirty = 9,
    Predicted = 10,
    Sequenced = 11,
    Stalled = 22,
    Static = 48,
    Clean = 52,
    Shared = 28,
    Interpolated = 60,
    Draining = 32,
    Reliable = 68,
    Ducked = 18,
    Resolved = 76,
    Active = 80,
    Lost = 21,
    Staged = 88,
    Unreliable = 92,
    Resident = 96,
    Idle = 100,
    Faded = 26,
    Awake = 54,
    Open = 29,
    Evicted = 116,
    Queued = 30
};
inline const char* toString(ProbeKind v) {
    switch (v) {
        case ProbeKind::Locked: return "Locked";
        case ProbeKind::Authoritative: return "Authoritative";
        case ProbeKind::Pending: return "Pending";
        case ProbeKind::Acked: return "Acked";
        case ProbeKind::Sleeping: return "Sleeping";
        case ProbeKind::Late: return "Late";
        case ProbeKind::Duplicate: return "Duplicate";
        case ProbeKind::Occluded: return "Occluded";
        case ProbeKind::Dirty: return "Dirty";
        case ProbeKind::Predicted: return "Predicted";
        case ProbeKind::Sequenced: return "Sequenced";
        case ProbeKind::Stalled: return "Stalled";
        case ProbeKind::Static: return "Static";
        case ProbeKind::Clean: return "Clean";
        case ProbeKind::Shared: return "Shared";
        case ProbeKind::Interpolated: return "Interpolated";
        case ProbeKind::Draining: return "Draining";
        case ProbeKind::Reliable: return "Reliable";
        case ProbeKind::Ducked: return "Ducked";
        case ProbeKind::Resolved: return "Resolved";
        case ProbeKind::Active: return "Active";
        case ProbeKind::Lost: return "Lost";
        case ProbeKind::Staged: return "Staged";
        case ProbeKind::Unreliable: return "Unreliable";
        case ProbeKind::Resident: return "Resident";
        case ProbeKind::Idle: return "Idle";
        case ProbeKind::Faded: return "Faded";
        case ProbeKind::Awake: return "Awake";
        case ProbeKind::Open: return "Open";
        case ProbeKind::Evicted: return "Evicted";
        case ProbeKind::Queued: return "Queued";
    }
    return "?";
}

// BucketVecOrdered: 3-component vector helpers.
struct BucketVecOrdered { float x, y, z; };
inline BucketVecOrdered operator+(BucketVecOrdered a, BucketVecOrdered b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BucketVecOrdered operator-(BucketVecOrdered a, BucketVecOrdered b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BucketVecOrdered operator*(BucketVecOrdered a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BucketVecOrdered a, BucketVecOrdered b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BucketVecOrdered cross(BucketVecOrdered a, BucketVecOrdered b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BucketVecOrdered a) { return std::sqrt(dot(a, a)); }
inline BucketVecOrdered normalize(BucketVecOrdered a) { const float l = length(a); return l > 1e-5f ? a * (1.0f / l) : BucketVecOrdered{0, 0, 0}; }
inline BucketVecOrdered lerp(BucketVecOrdered a, BucketVecOrdered b, float t) { return a + (b - a) * t; }

// BucketVec: 3-component vector helpers.
struct BucketVec { float x, y, z; };
inline BucketVec operator+(BucketVec a, BucketVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline BucketVec operator-(BucketVec a, BucketVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline BucketVec operator*(BucketVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(BucketVec a, BucketVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline BucketVec cross(BucketVec a, BucketVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(BucketVec a) { return std::sqrt(dot(a, a)); }
inline BucketVec normalize(BucketVec a) { const float l = length(a); return l > 1e-6f ? a * (1.0f / l) : BucketVec{0, 0, 0}; }
inline BucketVec lerp(BucketVec a, BucketVec b, float t) { return a + (b - a) * t; }

// ChannelTableSparse: reflected CRC table for polynomial 0x8903B349.
static const uint32_t kChannelTableSparse[256] = {
    0x00000000u, 0x2DAEC3D7u, 0x5B5D87AEu, 0x76F34479u, 0xB6BB0F5Cu, 0x9B15CC8Bu,
    0xEDE688F2u, 0xC0484B25u, 0x7F71782Bu, 0x52DFBBFCu, 0x242CFF85u, 0x09823C52u,
    0xC9CA7777u, 0xE464B4A0u, 0x9297F0D9u, 0xBF39330Eu, 0xFEE2F056u, 0xD34C3381u,
    0xA5BF77F8u, 0x8811B42Fu, 0x4859FF0Au, 0x65F73CDDu, 0x130478A4u, 0x3EAABB73u,
    0x8193887Du, 0xAC3D4BAAu, 0xDACE0FD3u, 0xF760CC04u, 0x37288721u, 0x1A8644F6u,
    0x6C75008Fu, 0x41DBC358u, 0xEFC2863Fu, 0xC26C45E8u, 0xB49F0191u, 0x9931C246u,
    0x59798963u, 0x74D74AB4u, 0x02240ECDu, 0x2F8ACD1Au, 0x90B3FE14u, 0xBD1D3DC3u,
    0xCBEE79BAu, 0xE640BA6Du, 0x2608F148u, 0x0BA6329Fu, 0x7D5576E6u, 0x50FBB531u,
    0x11207669u, 0x3C8EB5BEu, 0x4A7DF1C7u, 0x67D33210u, 0xA79B7935u, 0x8A35BAE2u,
    0xFCC6FE9Bu, 0xD1683D4Cu, 0x6E510E42u, 0x43FFCD95u, 0x350C89ECu, 0x18A24A3Bu,
    0xD8EA011Eu, 0xF544C2C9u, 0x83B786B0u, 0xAE194567u, 0xCD826AEDu, 0xE02CA93Au,
    0x96DFED43u, 0xBB712E94u, 0x7B3965B1u, 0x5697A666u, 0x2064E21Fu, 0x0DCA21C8u,
    0xB2F312C6u, 0x9F5DD111u, 0xE9AE9568u, 0xC40056BFu, 0x04481D9Au, 0x29E6DE4Du,
    0x5F159A34u, 0x72BB59E3u, 0x33609ABBu, 0x1ECE596Cu, 0x683D1D15u, 0x4593DEC2u,
    0x85DB95E7u, 0xA8755630u, 0xDE861249u, 0xF328D19Eu, 0x4C11E290u, 0x61BF2147u,
    0x174C653Eu, 0x3AE2A6E9u, 0xFAAAEDCCu, 0xD7042E1Bu, 0xA1F76A62u, 0x8C59A9B5u,
    0x2240ECD2u, 0x0FEE2F05u, 0x791D6B7Cu, 0x54B3A8ABu, 0x94FBE38Eu, 0xB9552059u,
    0xCFA66420u, 0xE208A7F7u, 0x5D3194F9u, 0x709F572Eu, 0x066C1357u, 0x2BC2D080u,
    0xEB8A9BA5u, 0xC6245872u, 0xB0D71C0Bu, 0x9D79DFDCu, 0xDCA21C84u, 0xF10CDF53u,
    0x87FF9B2Au, 0xAA5158FDu, 0x6A1913D8u, 0x47B7D00Fu, 0x31449476u, 0x1CEA57A1u,
    0xA3D364AFu, 0x8E7DA778u, 0xF88EE301u, 0xD52020D6u, 0x15686BF3u, 0x38C6A824u,
    0x4E35EC5Du, 0x639B2F8Au, 0x8903B349u, 0xA4AD709Eu, 0xD25E34E7u, 0xFFF0F730u,
    0x3FB8BC15u, 0x12167FC2u, 0x64E53BBBu, 0x494BF86Cu, 0xF672CB62u, 0xDBDC08B5u,
    0xAD2F4CCCu, 0x80818F1Bu, 0x40C9C43Eu, 0x6D6707E9u, 0x1B944390u, 0x363A8047u,
    0x77E1431Fu, 0x5A4F80C8u, 0x2CBCC4B1u, 0x01120766u, 0xC15A4C43u, 0xECF48F94u,
    0x9A07CBEDu, 0xB7A9083Au, 0x08903B34u, 0x253EF8E3u, 0x53CDBC9Au, 0x7E637F4Du,
    0xBE2B3468u, 0x9385F7BFu, 0xE576B3C6u, 0xC8D87011u, 0x66C13576u, 0x4B6FF6A1u,
    0x3D9CB2D8u, 0x1032710Fu, 0xD07A3A2Au, 0xFDD4F9FDu, 0x8B27BD84u, 0xA6897E53u,
    0x19B04D5Du, 0x341E8E8Au, 0x42EDCAF3u, 0x6F430924u, 0xAF0B4201u, 0x82A581D6u,
    0xF456C5AFu, 0xD9F80678u, 0x9823C520u, 0xB58D06F7u, 0xC37E428Eu, 0xEED08159u,
    0x2E98CA7Cu, 0x033609ABu, 0x75C54DD2u, 0x586B8E05u, 0xE752BD0Bu, 0xCAFC7EDCu,
    0xBC0F3AA5u, 0x91A1F972u, 0x51E9B257u, 0x7C477180u, 0x0AB435F9u, 0x271AF62Eu,
    0x4481D9A4u, 0x692F1A73u, 0x1FDC5E0Au, 0x32729DDDu, 0xF23AD6F8u, 0xDF94152Fu,
    0xA9675156u, 0x84C99281u, 0x3BF0A18Fu, 0x165E6258u, 0x60AD2621u, 0x4D03E5F6u,
    0x8D4BAED3u, 0xA0E56D04u, 0xD616297Du, 0xFBB8EAAAu, 0xBA6329F2u, 0x97CDEA25u,
    0xE13EAE5Cu, 0xCC906D8Bu, 0x0CD826AEu, 0x2176E579u, 0x5785A100u, 0x7A2B62D7u,
    0xC51251D9u, 0xE8BC920Eu, 0x9E4FD677u, 0xB3E115A0u, 0x73A95E85u, 0x5E079D52u,
    0x28F4D92Bu, 0x055A1AFCu, 0xAB435F9Bu, 0x86ED9C4Cu, 0xF01ED835u, 0xDDB01BE2u,
    0x1DF850C7u, 0x30569310u, 0x46A5D769u, 0x6B0B14BEu, 0xD43227B0u, 0xF99CE467u,
    0x8F6FA01Eu, 0xA2C163C9u, 0x628928ECu, 0x4F27EB3Bu, 0x39D4AF42u, 0x147A6C95u,
    0x55A1AFCDu, 0x780F6C1Au, 0x0EFC2863u, 0x2352EBB4u, 0xE31AA091u, 0xCEB46346u,
    0xB847273Fu, 0x95E9E4E8u, 0x2AD0D7E6u, 0x077E1431u, 0x718D5048u, 0x5C23939Fu,
    0x9C6BD8BAu, 0xB1C51B6Du, 0xC7365F14u, 0xEA989CC3u,
};
inline uint32_t crcChannelTableSparse(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChannelTableSparse[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// FrameDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct FrameDecoder {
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

// IslandLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemIslandLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveIslandLayout(ItemIslandLayout* items, size_t n, float avail, float gap = 2.0f) {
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

// CellLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemCellLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveCellLayout(ItemCellLayout* items, size_t n, float avail, float gap = 2.0f) {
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

// HandleLayoutShared: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemHandleLayoutShared { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveHandleLayoutShared(ItemHandleLayoutShared* items, size_t n, float avail, float gap = 4.0f) {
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

// AnchorLayout: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemAnchorLayout { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveAnchorLayout(ItemAnchorLayout* items, size_t n, float avail, float gap = 8.0f) {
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

// ContactVec: 3-component vector helpers.
struct ContactVec { float x, y, z; };
inline ContactVec operator+(ContactVec a, ContactVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ContactVec operator-(ContactVec a, ContactVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ContactVec operator*(ContactVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ContactVec a, ContactVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ContactVec cross(ContactVec a, ContactVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ContactVec a) { return std::sqrt(dot(a, a)); }
inline ContactVec normalize(ContactVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ContactVec{0, 0, 0}; }
inline ContactVec lerp(ContactVec a, ContactVec b, float t) { return a + (b - a) * t; }

// ChannelVec: 3-component vector helpers.
struct ChannelVec { float x, y, z; };
inline ChannelVec operator+(ChannelVec a, ChannelVec b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline ChannelVec operator-(ChannelVec a, ChannelVec b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline ChannelVec operator*(ChannelVec a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(ChannelVec a, ChannelVec b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline ChannelVec cross(ChannelVec a, ChannelVec b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(ChannelVec a) { return std::sqrt(dot(a, a)); }
inline ChannelVec normalize(ChannelVec a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : ChannelVec{0, 0, 0}; }
inline ChannelVec lerp(ChannelVec a, ChannelVec b, float t) { return a + (b - a) * t; }

// SlotTable: reflected CRC table for polynomial 0x74B1F6CB.
static const uint32_t kSlotTable[256] = {
    0x00000000u, 0x0670BB5Au, 0x0CE176B4u, 0x0A91CDEEu, 0x19C2ED68u, 0x1FB25632u,
    0x15239BDCu, 0x13532086u, 0x3385DAD0u, 0x35F5618Au, 0x3F64AC64u, 0x3914173Eu,
    0x2A4737B8u, 0x2C378CE2u, 0x26A6410Cu, 0x20D6FA56u, 0x670BB5A0u, 0x617B0EFAu,
    0x6BEAC314u, 0x6D9A784Eu, 0x7EC958C8u, 0x78B9E392u, 0x72282E7Cu, 0x74589526u,
    0x548E6F70u, 0x52FED42Au, 0x586F19C4u, 0x5E1FA29Eu, 0x4D4C8218u, 0x4B3C3942u,
    0x41ADF4ACu, 0x47DD4FF6u, 0x277486D7u, 0x21043D8Du, 0x2B95F063u, 0x2DE54B39u,
    0x3EB66BBFu, 0x38C6D0E5u, 0x32571D0Bu, 0x3427A651u, 0x14F15C07u, 0x1281E75Du,
    0x18102AB3u, 0x1E6091E9u, 0x0D33B16Fu, 0x0B430A35u, 0x01D2C7DBu, 0x07A27C81u,
    0x407F3377u, 0x460F882Du, 0x4C9E45C3u, 0x4AEEFE99u, 0x59BDDE1Fu, 0x5FCD6545u,
    0x555CA8ABu, 0x532C13F1u, 0x73FAE9A7u, 0x758A52FDu, 0x7F1B9F13u, 0x796B2449u,
    0x6A3804CFu, 0x6C48BF95u, 0x66D9727Bu, 0x60A9C921u, 0x4EE90DAEu, 0x4899B6F4u,
    0x42087B1Au, 0x4478C040u, 0x572BE0C6u, 0x515B5B9Cu, 0x5BCA9672u, 0x5DBA2D28u,
    0x7D6CD77Eu, 0x7B1C6C24u, 0x718DA1CAu, 0x77FD1A90u, 0x64AE3A16u, 0x62DE814Cu,
    0x684F4CA2u, 0x6E3FF7F8u, 0x29E2B80Eu, 0x2F920354u, 0x2503CEBAu, 0x237375E0u,
    0x30205566u, 0x3650EE3Cu, 0x3CC123D2u, 0x3AB19888u, 0x1A6762DEu, 0x1C17D984u,
    0x1686146Au, 0x10F6AF30u, 0x03A58FB6u, 0x05D534ECu, 0x0F44F902u, 0x09344258u,
    0x699D8B79u, 0x6FED3023u, 0x657CFDCDu, 0x630C4697u, 0x705F6611u, 0x762FDD4Bu,
    0x7CBE10A5u, 0x7ACEABFFu, 0x5A1851A9u, 0x5C68EAF3u, 0x56F9271Du, 0x50899C47u,
    0x43DABCC1u, 0x45AA079Bu, 0x4F3BCA75u, 0x494B712Fu, 0x0E963ED9u, 0x08E68583u,
    0x0277486Du, 0x0407F337u, 0x1754D3B1u, 0x112468EBu, 0x1BB5A505u, 0x1DC51E5Fu,
    0x3D13E409u, 0x3B635F53u, 0x31F292BDu, 0x378229E7u, 0x24D10961u, 0x22A1B23Bu,
    0x28307FD5u, 0x2E40C48Fu, 0x74B1F6CBu, 0x72C14D91u, 0x7850807Fu, 0x7E203B25u,
    0x6D731BA3u, 0x6B03A0F9u, 0x61926D17u, 0x67E2D64Du, 0x47342C1Bu, 0x41449741u,
    0x4BD55AAFu, 0x4DA5E1F5u, 0x5EF6C173u, 0x58867A29u, 0x5217B7C7u, 0x54670C9Du,
    0x13BA436Bu, 0x15CAF831u, 0x1F5B35DFu, 0x192B8E85u, 0x0A78AE03u, 0x0C081559u,
    0x0699D8B7u, 0x00E963EDu, 0x203F99BBu, 0x264F22E1u, 0x2CDEEF0Fu, 0x2AAE5455u,
    0x39FD74D3u, 0x3F8DCF89u, 0x351C0267u, 0x336CB93Du, 0x53C5701Cu, 0x55B5CB46u,
    0x5F2406A8u, 0x5954BDF2u, 0x4A079D74u, 0x4C77262Eu, 0x46E6EBC0u, 0x4096509Au,
    0x6040AACCu, 0x66301196u, 0x6CA1DC78u, 0x6AD16722u, 0x798247A4u, 0x7FF2FCFEu,
    0x75633110u, 0x73138A4Au, 0x34CEC5BCu, 0x32BE7EE6u, 0x382FB308u, 0x3E5F0852u,
    0x2D0C28D4u, 0x2B7C938Eu, 0x21ED5E60u, 0x279DE53Au, 0x074B1F6Cu, 0x013BA436u,
    0x0BAA69D8u, 0x0DDAD282u, 0x1E89F204u, 0x18F9495Eu, 0x126884B0u, 0x14183FEAu,
    0x3A58FB65u, 0x3C28403Fu, 0x36B98DD1u, 0x30C9368Bu, 0x239A160Du, 0x25EAAD57u,
    0x2F7B60B9u, 0x290BDBE3u, 0x09DD21B5u, 0x0FAD9AEFu, 0x053C5701u, 0x034CEC5Bu,
    0x101FCCDDu, 0x166F7787u, 0x1CFEBA69u, 0x1A8E0133u, 0x5D534EC5u, 0x5B23F59Fu,
    0x51B23871u, 0x57C2832Bu, 0x4491A3ADu, 0x42E118F7u, 0x4870D519u, 0x4E006E43u,
    0x6ED69415u, 0x68A62F4Fu, 0x6237E2A1u, 0x644759FBu, 0x7714797Du, 0x7164C227u,
    0x7BF50FC9u, 0x7D85B493u, 0x1D2C7DB2u, 0x1B5CC6E8u, 0x11CD0B06u, 0x17BDB05Cu,
    0x04EE90DAu, 0x029E2B80u, 0x080FE66Eu, 0x0E7F5D34u, 0x2EA9A762u, 0x28D91C38u,
    0x2248D1D6u, 0x24386A8Cu, 0x376B4A0Au, 0x311BF150u, 0x3B8A3CBEu, 0x3DFA87E4u,
    0x7A27C812u, 0x7C577348u, 0x76C6BEA6u, 0x70B605FCu, 0x63E5257Au, 0x65959E20u,
    0x6F0453CEu, 0x6974E894u, 0x49A212C2u, 0x4FD2A998u, 0x45436476u, 0x4333DF2Cu,
    0x5060FFAAu, 0x561044F0u, 0x5C81891Eu, 0x5AF13244u,
};
inline uint32_t crcSlotTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSlotTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::ui
