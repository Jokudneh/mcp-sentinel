// src/ui/text/shard_window_055b.cpp
// ath engine 41.30-beta -- ui/text
#include <new>
#include <cmath>
#include <mutex>
#include <algorithm>
#include <atomic>
#include <string>
#include <vector>
#include "ath/render/batch_sampler_04ca.h"
#include "ath/ui/epoch_map_0437.h"
#include "ath/core/voice_stream_046d.h"

namespace ath::ui {

static constexpr const char* kBuild_055b = "41.30-beta";

// RegionLayoutLocal: one-axis flex layout; distributes free space by weight and clamps to min/max.
struct ItemRegionLayoutLocal { float basis, grow, shrink, minSize, maxSize, out; };
inline float solveRegionLayoutLocal(ItemRegionLayoutLocal* items, size_t n, float avail, float gap = 4.0f) {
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

// PacketTableEx: reflected CRC table for polynomial 0x3ED627F1.
static const uint32_t kPacketTableEx[256] = {
    0x00000000u, 0x3B91C49Fu, 0x0A8FC6DDu, 0x311E0242u, 0x151F8DBAu, 0x2E8E4925u,
    0x1F904B67u, 0x24018FF8u, 0x2A3F1B74u, 0x11AEDFEBu, 0x20B0DDA9u, 0x1B211936u,
    0x3F2096CEu, 0x04B15251u, 0x35AF5013u, 0x0E3E948Cu, 0x29D2790Bu, 0x1243BD94u,
    0x235DBFD6u, 0x18CC7B49u, 0x3CCDF4B1u, 0x075C302Eu, 0x3642326Cu, 0x0DD3F6F3u,
    0x03ED627Fu, 0x387CA6E0u, 0x0962A4A2u, 0x32F3603Du, 0x16F2EFC5u, 0x2D632B5Au,
    0x1C7D2918u, 0x27ECED87u, 0x2E08BDF5u, 0x1599796Au, 0x24877B28u, 0x1F16BFB7u,
    0x3B17304Fu, 0x0086F4D0u, 0x3198F692u, 0x0A09320Du, 0x0437A681u, 0x3FA6621Eu,
    0x0EB8605Cu, 0x3529A4C3u, 0x11282B3Bu, 0x2AB9EFA4u, 0x1BA7EDE6u, 0x20362979u,
    0x07DAC4FEu, 0x3C4B0061u, 0x0D550223u, 0x36C4C6BCu, 0x12C54944u, 0x29548DDBu,
    0x184A8F99u, 0x23DB4B06u, 0x2DE5DF8Au, 0x16741B15u, 0x276A1957u, 0x1CFBDDC8u,
    0x38FA5230u, 0x036B96AFu, 0x327594EDu, 0x09E45072u, 0x21BD3409u, 0x1A2CF096u,
    0x2B32F2D4u, 0x10A3364Bu, 0x34A2B9B3u, 0x0F337D2Cu, 0x3E2D7F6Eu, 0x05BCBBF1u,
    0x0B822F7Du, 0x3013EBE2u, 0x010DE9A0u, 0x3A9C2D3Fu, 0x1E9DA2C7u, 0x250C6658u,
    0x1412641Au, 0x2F83A085u, 0x086F4D02u, 0x33FE899Du, 0x02E08BDFu, 0x39714F40u,
    0x1D70C0B8u, 0x26E10427u, 0x17FF0665u, 0x2C6EC2FAu, 0x22505676u, 0x19C192E9u,
    0x28DF90ABu, 0x134E5434u, 0x374FDBCCu, 0x0CDE1F53u, 0x3DC01D11u, 0x0651D98Eu,
    0x0FB589FCu, 0x34244D63u, 0x053A4F21u, 0x3EAB8BBEu, 0x1AAA0446u, 0x213BC0D9u,
    0x1025C29Bu, 0x2BB40604u, 0x258A9288u, 0x1E1B5617u, 0x2F055455u, 0x149490CAu,
    0x30951F32u, 0x0B04DBADu, 0x3A1AD9EFu, 0x018B1D70u, 0x2667F0F7u, 0x1DF63468u,
    0x2CE8362Au, 0x1779F2B5u, 0x33787D4Du, 0x08E9B9D2u, 0x39F7BB90u, 0x02667F0Fu,
    0x0C58EB83u, 0x37C92F1Cu, 0x06D72D5Eu, 0x3D46E9C1u, 0x19476639u, 0x22D6A2A6u,
    0x13C8A0E4u, 0x2859647Bu, 0x3ED627F1u, 0x0547E36Eu, 0x3459E12Cu, 0x0FC825B3u,
    0x2BC9AA4Bu, 0x10586ED4u, 0x21466C96u, 0x1AD7A809u, 0x14E93C85u, 0x2F78F81Au,
    0x1E66FA58u, 0x25F73EC7u, 0x01F6B13Fu, 0x3A6775A0u, 0x0B7977E2u, 0x30E8B37Du,
    0x17045EFAu, 0x2C959A65u, 0x1D8B9827u, 0x261A5CB8u, 0x021BD340u, 0x398A17DFu,
    0x0894159Du, 0x3305D102u, 0x3D3B458Eu, 0x06AA8111u, 0x37B48353u, 0x0C2547CCu,
    0x2824C834u, 0x13B50CABu, 0x22AB0EE9u, 0x193ACA76u, 0x10DE9A04u, 0x2B4F5E9Bu,
    0x1A515CD9u, 0x21C09846u, 0x05C117BEu, 0x3E50D321u, 0x0F4ED163u, 0x34DF15FCu,
    0x3AE18170u, 0x017045EFu, 0x306E47ADu, 0x0BFF8332u, 0x2FFE0CCAu, 0x146FC855u,
    0x2571CA17u, 0x1EE00E88u, 0x390CE30Fu, 0x029D2790u, 0x338325D2u, 0x0812E14Du,
    0x2C136EB5u, 0x1782AA2Au, 0x269CA868u, 0x1D0D6CF7u, 0x1333F87Bu, 0x28A23CE4u,
    0x19BC3EA6u, 0x222DFA39u, 0x062C75C1u, 0x3DBDB15Eu, 0x0CA3B31Cu, 0x37327783u,
    0x1F6B13F8u, 0x24FAD767u, 0x15E4D525u, 0x2E7511BAu, 0x0A749E42u, 0x31E55ADDu,
    0x00FB589Fu, 0x3B6A9C00u, 0x3554088Cu, 0x0EC5CC13u, 0x3FDBCE51u, 0x044A0ACEu,
    0x204B8536u, 0x1BDA41A9u, 0x2AC443EBu, 0x11558774u, 0x36B96AF3u, 0x0D28AE6Cu,
    0x3C36AC2Eu, 0x07A768B1u, 0x23A6E749u, 0x183723D6u, 0x29292194u, 0x12B8E50Bu,
    0x1C867187u, 0x2717B518u, 0x1609B75Au, 0x2D9873C5u, 0x0999FC3Du, 0x320838A2u,
    0x03163AE0u, 0x3887FE7Fu, 0x3163AE0Du, 0x0AF26A92u, 0x3BEC68D0u, 0x007DAC4Fu,
    0x247C23B7u, 0x1FEDE728u, 0x2EF3E56Au, 0x156221F5u, 0x1B5CB579u, 0x20CD71E6u,
    0x11D373A4u, 0x2A42B73Bu, 0x0E4338C3u, 0x35D2FC5Cu, 0x04CCFE1Eu, 0x3F5D3A81u,
    0x18B1D706u, 0x23201399u, 0x123E11DBu, 0x29AFD544u, 0x0DAE5ABCu, 0x363F9E23u,
    0x07219C61u, 0x3CB058FEu, 0x328ECC72u, 0x091F08EDu, 0x38010AAFu, 0x0390CE30u,
    0x279141C8u, 0x1C008557u, 0x2D1E8715u, 0x168F438Au,
};
inline uint32_t crcPacketTableEx(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPacketTableEx[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TokenTableStable: reflected CRC table for polynomial 0x825F384F.
static const uint32_t kTokenTableStable[256] = {
    0x00000000u, 0xE0EAA8EAu, 0xC56B214Bu, 0x258189A1u, 0x8E683209u, 0x6E829AE3u,
    0x4B031342u, 0xABE9BBA8u, 0x186E148Du, 0xF884BC67u, 0xDD0535C6u, 0x3DEF9D2Cu,
    0x96062684u, 0x76EC8E6Eu, 0x536D07CFu, 0xB387AF25u, 0x30DC291Au, 0xD03681F0u,
    0xF5B70851u, 0x155DA0BBu, 0xBEB41B13u, 0x5E5EB3F9u, 0x7BDF3A58u, 0x9B3592B2u,
    0x28B23D97u, 0xC858957Du, 0xEDD91CDCu, 0x0D33B436u, 0xA6DA0F9Eu, 0x4630A774u,
    0x63B12ED5u, 0x835B863Fu, 0x61B85234u, 0x8152FADEu, 0xA4D3737Fu, 0x4439DB95u,
    0xEFD0603Du, 0x0F3AC8D7u, 0x2ABB4176u, 0xCA51E99Cu, 0x79D646B9u, 0x993CEE53u,
    0xBCBD67F2u, 0x5C57CF18u, 0xF7BE74B0u, 0x1754DC5Au, 0x32D555FBu, 0xD23FFD11u,
    0x51647B2Eu, 0xB18ED3C4u, 0x940F5A65u, 0x74E5F28Fu, 0xDF0C4927u, 0x3FE6E1CDu,
    0x1A67686Cu, 0xFA8DC086u, 0x490A6FA3u, 0xA9E0C749u, 0x8C614EE8u, 0x6C8BE602u,
    0xC7625DAAu, 0x2788F540u, 0x02097CE1u, 0xE2E3D40Bu, 0xC370A468u, 0x239A0C82u,
    0x061B8523u, 0xE6F12DC9u, 0x4D189661u, 0xADF23E8Bu, 0x8873B72Au, 0x68991FC0u,
    0xDB1EB0E5u, 0x3BF4180Fu, 0x1E7591AEu, 0xFE9F3944u, 0x557682ECu, 0xB59C2A06u,
    0x901DA3A7u, 0x70F70B4Du, 0xF3AC8D72u, 0x13462598u, 0x36C7AC39u, 0xD62D04D3u,
    0x7DC4BF7Bu, 0x9D2E1791u, 0xB8AF9E30u, 0x584536DAu, 0xEBC299FFu, 0x0B283115u,
    0x2EA9B8B4u, 0xCE43105Eu, 0x65AAABF6u, 0x8540031Cu, 0xA0C18ABDu, 0x402B2257u,
    0xA2C8F65Cu, 0x42225EB6u, 0x67A3D717u, 0x87497FFDu, 0x2CA0C455u, 0xCC4A6CBFu,
    0xE9CBE51Eu, 0x09214DF4u, 0xBAA6E2D1u, 0x5A4C4A3Bu, 0x7FCDC39Au, 0x9F276B70u,
    0x34CED0D8u, 0xD4247832u, 0xF1A5F193u, 0x114F5979u, 0x9214DF46u, 0x72FE77ACu,
    0x577FFE0Du, 0xB79556E7u, 0x1C7CED4Fu, 0xFC9645A5u, 0xD917CC04u, 0x39FD64EEu,
    0x8A7ACBCBu, 0x6A906321u, 0x4F11EA80u, 0xAFFB426Au, 0x0412F9C2u, 0xE4F85128u,
    0xC179D889u, 0x21937063u, 0x825F384Fu, 0x62B590A5u, 0x47341904u, 0xA7DEB1EEu,
    0x0C370A46u, 0xECDDA2ACu, 0xC95C2B0Du, 0x29B683E7u, 0x9A312CC2u, 0x7ADB8428u,
    0x5F5A0D89u, 0xBFB0A563u, 0x14591ECBu, 0xF4B3B621u, 0xD1323F80u, 0x31D8976Au,
    0xB2831155u, 0x5269B9BFu, 0x77E8301Eu, 0x970298F4u, 0x3CEB235Cu, 0xDC018BB6u,
    0xF9800217u, 0x196AAAFDu, 0xAAED05D8u, 0x4A07AD32u, 0x6F862493u, 0x8F6C8C79u,
    0x248537D1u, 0xC46F9F3Bu, 0xE1EE169Au, 0x0104BE70u, 0xE3E76A7Bu, 0x030DC291u,
    0x268C4B30u, 0xC666E3DAu, 0x6D8F5872u, 0x8D65F098u, 0xA8E47939u, 0x480ED1D3u,
    0xFB897EF6u, 0x1B63D61Cu, 0x3EE25FBDu, 0xDE08F757u, 0x75E14CFFu, 0x950BE415u,
    0xB08A6DB4u, 0x5060C55Eu, 0xD33B4361u, 0x33D1EB8Bu, 0x1650622Au, 0xF6BACAC0u,
    0x5D537168u, 0xBDB9D982u, 0x98385023u, 0x78D2F8C9u, 0xCB5557ECu, 0x2BBFFF06u,
    0x0E3E76A7u, 0xEED4DE4Du, 0x453D65E5u, 0xA5D7CD0Fu, 0x805644AEu, 0x60BCEC44u,
    0x412F9C27u, 0xA1C534CDu, 0x8444BD6Cu, 0x64AE1586u, 0xCF47AE2Eu, 0x2FAD06C4u,
    0x0A2C8F65u, 0xEAC6278Fu, 0x594188AAu, 0xB9AB2040u, 0x9C2AA9E1u, 0x7CC0010Bu,
    0xD729BAA3u, 0x37C31249u, 0x12429BE8u, 0xF2A83302u, 0x71F3B53Du, 0x91191DD7u,
    0xB4989476u, 0x54723C9Cu, 0xFF9B8734u, 0x1F712FDEu, 0x3AF0A67Fu, 0xDA1A0E95u,
    0x699DA1B0u, 0x8977095Au, 0xACF680FBu, 0x4C1C2811u, 0xE7F593B9u, 0x071F3B53u,
    0x229EB2F2u, 0xC2741A18u, 0x2097CE13u, 0xC07D66F9u, 0xE5FCEF58u, 0x051647B2u,
    0xAEFFFC1Au, 0x4E1554F0u, 0x6B94DD51u, 0x8B7E75BBu, 0x38F9DA9Eu, 0xD8137274u,
    0xFD92FBD5u, 0x1D78533Fu, 0xB691E897u, 0x567B407Du, 0x73FAC9DCu, 0x93106136u,
    0x104BE709u, 0xF0A14FE3u, 0xD520C642u, 0x35CA6EA8u, 0x9E23D500u, 0x7EC97DEAu,
    0x5B48F44Bu, 0xBBA25CA1u, 0x0825F384u, 0xE8CF5B6Eu, 0xCD4ED2CFu, 0x2DA47A25u,
    0x864DC18Du, 0x66A76967u, 0x4326E0C6u, 0xA3CC482Cu,
};
inline uint32_t crcTokenTableStable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTokenTableStable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// ChannelDecoder: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ChannelDecoder {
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

// ContactDecoderFast: UTF-8 decoder with replacement on malformed input; glyph advance from a width table.
struct ContactDecoderFast {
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

} // namespace ath::ui
