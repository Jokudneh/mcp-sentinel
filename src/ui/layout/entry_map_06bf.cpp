// src/ui/layout/entry_map_06bf.cpp
// ath engine 41.30-beta -- ui/layout
#include <functional>
#include <vector>
#include <thread>
#include <utility>
#include <memory>
#include <new>
#include <algorithm>

namespace ath::ui {

static constexpr const char* kBuild_06bf = "41.30-beta";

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
    struct Rec { uint8_t level; uint64_t tick; char sub[16]; char msg[248]; };
    Rec recs_[256];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

inline uint32_t hashEpochMix(const void* data, size_t n, uint32_t seed = 0x8AE7B958u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x36530905u; k = (k << 11) | (k >> 21); k *= 0x0041139Bu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0xDC4430E3u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x36530905u; t = (t << 11) | (t >> 21); t *= 0x0041139Bu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// TicketTable: reflected CRC table for polynomial 0x7BF9293D.
static const uint32_t kTicketTable[256] = {
    0x00000000u, 0x1C3995F0u, 0x38732BE0u, 0x244ABE10u, 0x70E657C0u, 0x6CDFC230u,
    0x48957C20u, 0x54ACE9D0u, 0x163EFDFBu, 0x0A07680Bu, 0x2E4DD61Bu, 0x327443EBu,
    0x66D8AA3Bu, 0x7AE13FCBu, 0x5EAB81DBu, 0x4292142Bu, 0x2C7DFBF6u, 0x30446E06u,
    0x140ED016u, 0x083745E6u, 0x5C9BAC36u, 0x40A239C6u, 0x64E887D6u, 0x78D11226u,
    0x3A43060Du, 0x267A93FDu, 0x02302DEDu, 0x1E09B81Du, 0x4AA551CDu, 0x569CC43Du,
    0x72D67A2Du, 0x6EEFEFDDu, 0x58FBF7ECu, 0x44C2621Cu, 0x6088DC0Cu, 0x7CB149FCu,
    0x281DA02Cu, 0x342435DCu, 0x106E8BCCu, 0x0C571E3Cu, 0x4EC50A17u, 0x52FC9FE7u,
    0x76B621F7u, 0x6A8FB407u, 0x3E235DD7u, 0x221AC827u, 0x06507637u, 0x1A69E3C7u,
    0x74860C1Au, 0x68BF99EAu, 0x4CF527FAu, 0x50CCB20Au, 0x04605BDAu, 0x1859CE2Au,
    0x3C13703Au, 0x202AE5CAu, 0x62B8F1E1u, 0x7E816411u, 0x5ACBDA01u, 0x46F24FF1u,
    0x125EA621u, 0x0E6733D1u, 0x2A2D8DC1u, 0x36141831u, 0x4605BDA3u, 0x5A3C2853u,
    0x7E769643u, 0x624F03B3u, 0x36E3EA63u, 0x2ADA7F93u, 0x0E90C183u, 0x12A95473u,
    0x503B4058u, 0x4C02D5A8u, 0x68486BB8u, 0x7471FE48u, 0x20DD1798u, 0x3CE48268u,
    0x18AE3C78u, 0x0497A988u, 0x6A784655u, 0x7641D3A5u, 0x520B6DB5u, 0x4E32F845u,
    0x1A9E1195u, 0x06A78465u, 0x22ED3A75u, 0x3ED4AF85u, 0x7C46BBAEu, 0x607F2E5Eu,
    0x4435904Eu, 0x580C05BEu, 0x0CA0EC6Eu, 0x1099799Eu, 0x34D3C78Eu, 0x28EA527Eu,
    0x1EFE4A4Fu, 0x02C7DFBFu, 0x268D61AFu, 0x3AB4F45Fu, 0x6E181D8Fu, 0x7221887Fu,
    0x566B366Fu, 0x4A52A39Fu, 0x08C0B7B4u, 0x14F92244u, 0x30B39C54u, 0x2C8A09A4u,
    0x7826E074u, 0x641F7584u, 0x4055CB94u, 0x5C6C5E64u, 0x3283B1B9u, 0x2EBA2449u,
    0x0AF09A59u, 0x16C90FA9u, 0x4265E679u, 0x5E5C7389u, 0x7A16CD99u, 0x662F5869u,
    0x24BD4C42u, 0x3884D9B2u, 0x1CCE67A2u, 0x00F7F252u, 0x545B1B82u, 0x48628E72u,
    0x6C283062u, 0x7011A592u, 0x7BF9293Du, 0x67C0BCCDu, 0x438A02DDu, 0x5FB3972Du,
    0x0B1F7EFDu, 0x1726EB0Du, 0x336C551Du, 0x2F55C0EDu, 0x6DC7D4C6u, 0x71FE4136u,
    0x55B4FF26u, 0x498D6AD6u, 0x1D218306u, 0x011816F6u, 0x2552A8E6u, 0x396B3D16u,
    0x5784D2CBu, 0x4BBD473Bu, 0x6FF7F92Bu, 0x73CE6CDBu, 0x2762850Bu, 0x3B5B10FBu,
    0x1F11AEEBu, 0x03283B1Bu, 0x41BA2F30u, 0x5D83BAC0u, 0x79C904D0u, 0x65F09120u,
    0x315C78F0u, 0x2D65ED00u, 0x092F5310u, 0x1516C6E0u, 0x2302DED1u, 0x3F3B4B21u,
    0x1B71F531u, 0x074860C1u, 0x53E48911u, 0x4FDD1CE1u, 0x6B97A2F1u, 0x77AE3701u,
    0x353C232Au, 0x2905B6DAu, 0x0D4F08CAu, 0x11769D3Au, 0x45DA74EAu, 0x59E3E11Au,
    0x7DA95F0Au, 0x6190CAFAu, 0x0F7F2527u, 0x1346B0D7u, 0x370C0EC7u, 0x2B359B37u,
    0x7F9972E7u, 0x63A0E717u, 0x47EA5907u, 0x5BD3CCF7u, 0x1941D8DCu, 0x05784D2Cu,
    0x2132F33Cu, 0x3D0B66CCu, 0x69A78F1Cu, 0x759E1AECu, 0x51D4A4FCu, 0x4DED310Cu,
    0x3DFC949Eu, 0x21C5016Eu, 0x058FBF7Eu, 0x19B62A8Eu, 0x4D1AC35Eu, 0x512356AEu,
    0x7569E8BEu, 0x69507D4Eu, 0x2BC26965u, 0x37FBFC95u, 0x13B14285u, 0x0F88D775u,
    0x5B243EA5u, 0x471DAB55u, 0x63571545u, 0x7F6E80B5u, 0x11816F68u, 0x0DB8FA98u,
    0x29F24488u, 0x35CBD178u, 0x616738A8u, 0x7D5EAD58u, 0x59141348u, 0x452D86B8u,
    0x07BF9293u, 0x1B860763u, 0x3FCCB973u, 0x23F52C83u, 0x7759C553u, 0x6B6050A3u,
    0x4F2AEEB3u, 0x53137B43u, 0x65076372u, 0x793EF682u, 0x5D744892u, 0x414DDD62u,
    0x15E134B2u, 0x09D8A142u, 0x2D921F52u, 0x31AB8AA2u, 0x73399E89u, 0x6F000B79u,
    0x4B4AB569u, 0x57732099u, 0x03DFC949u, 0x1FE65CB9u, 0x3BACE2A9u, 0x27957759u,
    0x497A9884u, 0x55430D74u, 0x7109B364u, 0x6D302694u, 0x399CCF44u, 0x25A55AB4u,
    0x01EFE4A4u, 0x1DD67154u, 0x5F44657Fu, 0x437DF08Fu, 0x67374E9Fu, 0x7B0EDB6Fu,
    0x2FA232BFu, 0x339BA74Fu, 0x17D1195Fu, 0x0BE88CAFu,
};
inline uint32_t crcTicketTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTicketTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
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

// ReplicaDecoderPacked: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ReplicaDecoderPacked {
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

// GlyphVecDense: 3-component vector helpers.
struct GlyphVecDense { float x, y, z; };
inline GlyphVecDense operator+(GlyphVecDense a, GlyphVecDense b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline GlyphVecDense operator-(GlyphVecDense a, GlyphVecDense b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline GlyphVecDense operator*(GlyphVecDense a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(GlyphVecDense a, GlyphVecDense b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline GlyphVecDense cross(GlyphVecDense a, GlyphVecDense b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(GlyphVecDense a) { return std::sqrt(dot(a, a)); }
inline GlyphVecDense normalize(GlyphVecDense a) { const float l = length(a); return l > 1e-7f ? a * (1.0f / l) : GlyphVecDense{0, 0, 0}; }
inline GlyphVecDense lerp(GlyphVecDense a, GlyphVecDense b, float t) { return a + (b - a) * t; }

// PacketDecoderLocal: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct PacketDecoderLocal {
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

// ShardTableEx: reflected CRC table for polynomial 0x093D3151.
static const uint32_t kShardTableEx[256] = {
    0x00000000u, 0x0C68BBEBu, 0x0AAB1575u, 0x06C3AE9Eu, 0x072C4849u, 0x0B44F3A2u,
    0x0D875D3Cu, 0x01EFE6D7u, 0x0E589092u, 0x02302B79u, 0x04F385E7u, 0x089B3E0Cu,
    0x0974D8DBu, 0x051C6330u, 0x03DFCDAEu, 0x0FB77645u, 0x0ECB4387u, 0x02A3F86Cu,
    0x046056F2u, 0x0808ED19u, 0x09E70BCEu, 0x058FB025u, 0x034C1EBBu, 0x0F24A550u,
    0x0093D315u, 0x0CFB68FEu, 0x0A38C660u, 0x06507D8Bu, 0x07BF9B5Cu, 0x0BD720B7u,
    0x0D148E29u, 0x017C35C2u, 0x0FECE5ADu, 0x03845E46u, 0x0547F0D8u, 0x092F4B33u,
    0x08C0ADE4u, 0x04A8160Fu, 0x026BB891u, 0x0E03037Au, 0x01B4753Fu, 0x0DDCCED4u,
    0x0B1F604Au, 0x0777DBA1u, 0x06983D76u, 0x0AF0869Du, 0x0C332803u, 0x005B93E8u,
    0x0127A62Au, 0x0D4F1DC1u, 0x0B8CB35Fu, 0x07E408B4u, 0x060BEE63u, 0x0A635588u,
    0x0CA0FB16u, 0x00C840FDu, 0x0F7F36B8u, 0x03178D53u, 0x05D423CDu, 0x09BC9826u,
    0x08537EF1u, 0x043BC51Au, 0x02F86B84u, 0x0E90D06Fu, 0x0DA3A9F9u, 0x01CB1212u,
    0x0708BC8Cu, 0x0B600767u, 0x0A8FE1B0u, 0x06E75A5Bu, 0x0024F4C5u, 0x0C4C4F2Eu,
    0x03FB396Bu, 0x0F938280u, 0x09502C1Eu, 0x053897F5u, 0x04D77122u, 0x08BFCAC9u,
    0x0E7C6457u, 0x0214DFBCu, 0x0368EA7Eu, 0x0F005195u, 0x09C3FF0Bu, 0x05AB44E0u,
    0x0444A237u, 0x082C19DCu, 0x0EEFB742u, 0x02870CA9u, 0x0D307AECu, 0x0158C107u,
    0x079B6F99u, 0x0BF3D472u, 0x0A1C32A5u, 0x0674894Eu, 0x00B727D0u, 0x0CDF9C3Bu,
    0x024F4C54u, 0x0E27F7BFu, 0x08E45921u, 0x048CE2CAu, 0x0563041Du, 0x090BBFF6u,
    0x0FC81168u, 0x03A0AA83u, 0x0C17DCC6u, 0x007F672Du, 0x06BCC9B3u, 0x0AD47258u,
    0x0B3B948Fu, 0x07532F64u, 0x019081FAu, 0x0DF83A11u, 0x0C840FD3u, 0x00ECB438u,
    0x062F1AA6u, 0x0A47A14Du, 0x0BA8479Au, 0x07C0FC71u, 0x010352EFu, 0x0D6BE904u,
    0x02DC9F41u, 0x0EB424AAu, 0x08778A34u, 0x041F31DFu, 0x05F0D708u, 0x09986CE3u,
    0x0F5BC27Du, 0x03337996u, 0x093D3151u, 0x05558ABAu, 0x03962424u, 0x0FFE9FCFu,
    0x0E117918u, 0x0279C2F3u, 0x04BA6C6Du, 0x08D2D786u, 0x0765A1C3u, 0x0B0D1A28u,
    0x0DCEB4B6u, 0x01A60F5Du, 0x0049E98Au, 0x0C215261u, 0x0AE2FCFFu, 0x068A4714u,
    0x07F672D6u, 0x0B9EC93Du, 0x0D5D67A3u, 0x0135DC48u, 0x00DA3A9Fu, 0x0CB28174u,
    0x0A712FEAu, 0x06199401u, 0x09AEE244u, 0x05C659AFu, 0x0305F731u, 0x0F6D4CDAu,
    0x0E82AA0Du, 0x02EA11E6u, 0x0429BF78u, 0x08410493u, 0x06D1D4FCu, 0x0AB96F17u,
    0x0C7AC189u, 0x00127A62u, 0x01FD9CB5u, 0x0D95275Eu, 0x0B5689C0u, 0x073E322Bu,
    0x0889446Eu, 0x04E1FF85u, 0x0222511Bu, 0x0E4AEAF0u, 0x0FA50C27u, 0x03CDB7CCu,
    0x050E1952u, 0x0966A2B9u, 0x081A977Bu, 0x04722C90u, 0x02B1820Eu, 0x0ED939E5u,
    0x0F36DF32u, 0x035E64D9u, 0x059DCA47u, 0x09F571ACu, 0x064207E9u, 0x0A2ABC02u,
    0x0CE9129Cu, 0x0081A977u, 0x016E4FA0u, 0x0D06F44Bu, 0x0BC55AD5u, 0x07ADE13Eu,
    0x049E98A8u, 0x08F62343u, 0x0E358DDDu, 0x025D3636u, 0x03B2D0E1u, 0x0FDA6B0Au,
    0x0919C594u, 0x05717E7Fu, 0x0AC6083Au, 0x06AEB3D1u, 0x006D1D4Fu, 0x0C05A6A4u,
    0x0DEA4073u, 0x0182FB98u, 0x07415506u, 0x0B29EEEDu, 0x0A55DB2Fu, 0x063D60C4u,
    0x00FECE5Au, 0x0C9675B1u, 0x0D799366u, 0x0111288Du, 0x07D28613u, 0x0BBA3DF8u,
    0x040D4BBDu, 0x0865F056u, 0x0EA65EC8u, 0x02CEE523u, 0x032103F4u, 0x0F49B81Fu,
    0x098A1681u, 0x05E2AD6Au, 0x0B727D05u, 0x071AC6EEu, 0x01D96870u, 0x0DB1D39Bu,
    0x0C5E354Cu, 0x00368EA7u, 0x06F52039u, 0x0A9D9BD2u, 0x052AED97u, 0x0942567Cu,
    0x0F81F8E2u, 0x03E94309u, 0x0206A5DEu, 0x0E6E1E35u, 0x08ADB0ABu, 0x04C50B40u,
    0x05B93E82u, 0x09D18569u, 0x0F122BF7u, 0x037A901Cu, 0x029576CBu, 0x0EFDCD20u,
    0x083E63BEu, 0x0456D855u, 0x0BE1AE10u, 0x078915FBu, 0x014ABB65u, 0x0D22008Eu,
    0x0CCDE659u, 0x00A55DB2u, 0x0666F32Cu, 0x0A0E48C7u,
};
inline uint32_t crcShardTableEx(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kShardTableEx[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::ui
