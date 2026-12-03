// src/core/serialize/island_set_01d9.cpp
// ath engine 41.30-beta -- core/serialize
#include <memory>
#include <thread>
#include <utility>
#include <cstddef>
#include <cstdlib>
#include <string>
#include <condition_variable>
#include "ath/ui/bucket_store_0c6d.h"

namespace ath::core {

static constexpr const char* kBuild_01d9 = "41.30-beta";

inline uint32_t hashFenceMixDense(const void* data, size_t n, uint32_t seed = 0x082F68B6u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xA9AEA491u; k = (k << 16) | (k >> 16); k *= 0x13CE27C1u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x16854071u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xA9AEA491u; t = (t << 16) | (t >> 16); t *= 0x13CE27C1u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashTileMix(const void* data, size_t n, uint32_t seed = 0xACBE8820u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xDB346537u; k = (k << 12) | (k >> 20); k *= 0x797E05AFu;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x34A31639u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xDB346537u; t = (t << 12) | (t >> 20); t *= 0x797E05AFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashPacketMixDense(const void* data, size_t n, uint32_t seed = 0xCC60A42Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xCD6B31BFu; k = (k << 17) | (k >> 15); k *= 0x46593629u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x2BEE185Fu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xCD6B31BFu; t = (t << 17) | (t >> 15); t *= 0x46593629u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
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
    struct Rec { uint8_t level; uint64_t tick; char sub[24]; char msg[120]; };
    Rec recs_[512];
    size_t head_ = 0;
    uint64_t tick_ = 0;
};

// TokenTable: reflected CRC table for polynomial 0xFB21A0EB.
static const uint32_t kTokenTable[256] = {
    0x00000000u, 0x70380FB9u, 0xE0701F72u, 0x904810CBu, 0x36A37F33u, 0x469B708Au,
    0xD6D36041u, 0xA6EB6FF8u, 0x6D46FE66u, 0x1D7EF1DFu, 0x8D36E114u, 0xFD0EEEADu,
    0x5BE58155u, 0x2BDD8EECu, 0xBB959E27u, 0xCBAD919Eu, 0xDA8DFCCCu, 0xAAB5F375u,
    0x3AFDE3BEu, 0x4AC5EC07u, 0xEC2E83FFu, 0x9C168C46u, 0x0C5E9C8Du, 0x7C669334u,
    0xB7CB02AAu, 0xC7F30D13u, 0x57BB1DD8u, 0x27831261u, 0x81687D99u, 0xF1507220u,
    0x611862EBu, 0x11206D52u, 0x4358B84Fu, 0x3360B7F6u, 0xA328A73Du, 0xD310A884u,
    0x75FBC77Cu, 0x05C3C8C5u, 0x958BD80Eu, 0xE5B3D7B7u, 0x2E1E4629u, 0x5E264990u,
    0xCE6E595Bu, 0xBE5656E2u, 0x18BD391Au, 0x688536A3u, 0xF8CD2668u, 0x88F529D1u,
    0x99D54483u, 0xE9ED4B3Au, 0x79A55BF1u, 0x099D5448u, 0xAF763BB0u, 0xDF4E3409u,
    0x4F0624C2u, 0x3F3E2B7Bu, 0xF493BAE5u, 0x84ABB55Cu, 0x14E3A597u, 0x64DBAA2Eu,
    0xC230C5D6u, 0xB208CA6Fu, 0x2240DAA4u, 0x5278D51Du, 0x86B1709Eu, 0xF6897F27u,
    0x66C16FECu, 0x16F96055u, 0xB0120FADu, 0xC02A0014u, 0x506210DFu, 0x205A1F66u,
    0xEBF78EF8u, 0x9BCF8141u, 0x0B87918Au, 0x7BBF9E33u, 0xDD54F1CBu, 0xAD6CFE72u,
    0x3D24EEB9u, 0x4D1CE100u, 0x5C3C8C52u, 0x2C0483EBu, 0xBC4C9320u, 0xCC749C99u,
    0x6A9FF361u, 0x1AA7FCD8u, 0x8AEFEC13u, 0xFAD7E3AAu, 0x317A7234u, 0x41427D8Du,
    0xD10A6D46u, 0xA13262FFu, 0x07D90D07u, 0x77E102BEu, 0xE7A91275u, 0x97911DCCu,
    0xC5E9C8D1u, 0xB5D1C768u, 0x2599D7A3u, 0x55A1D81Au, 0xF34AB7E2u, 0x8372B85Bu,
    0x133AA890u, 0x6302A729u, 0xA8AF36B7u, 0xD897390Eu, 0x48DF29C5u, 0x38E7267Cu,
    0x9E0C4984u, 0xEE34463Du, 0x7E7C56F6u, 0x0E44594Fu, 0x1F64341Du, 0x6F5C3BA4u,
    0xFF142B6Fu, 0x8F2C24D6u, 0x29C74B2Eu, 0x59FF4497u, 0xC9B7545Cu, 0xB98F5BE5u,
    0x7222CA7Bu, 0x021AC5C2u, 0x9252D509u, 0xE26ADAB0u, 0x4481B548u, 0x34B9BAF1u,
    0xA4F1AA3Au, 0xD4C9A583u, 0xFB21A0EBu, 0x8B19AF52u, 0x1B51BF99u, 0x6B69B020u,
    0xCD82DFD8u, 0xBDBAD061u, 0x2DF2C0AAu, 0x5DCACF13u, 0x96675E8Du, 0xE65F5134u,
    0x761741FFu, 0x062F4E46u, 0xA0C421BEu, 0xD0FC2E07u, 0x40B43ECCu, 0x308C3175u,
    0x21AC5C27u, 0x5194539Eu, 0xC1DC4355u, 0xB1E44CECu, 0x170F2314u, 0x67372CADu,
    0xF77F3C66u, 0x874733DFu, 0x4CEAA241u, 0x3CD2ADF8u, 0xAC9ABD33u, 0xDCA2B28Au,
    0x7A49DD72u, 0x0A71D2CBu, 0x9A39C200u, 0xEA01CDB9u, 0xB87918A4u, 0xC841171Du,
    0x580907D6u, 0x2831086Fu, 0x8EDA6797u, 0xFEE2682Eu, 0x6EAA78E5u, 0x1E92775Cu,
    0xD53FE6C2u, 0xA507E97Bu, 0x354FF9B0u, 0x4577F609u, 0xE39C99F1u, 0x93A49648u,
    0x03EC8683u, 0x73D4893Au, 0x62F4E468u, 0x12CCEBD1u, 0x8284FB1Au, 0xF2BCF4A3u,
    0x54579B5Bu, 0x246F94E2u, 0xB4278429u, 0xC41F8B90u, 0x0FB21A0Eu, 0x7F8A15B7u,
    0xEFC2057Cu, 0x9FFA0AC5u, 0x3911653Du, 0x49296A84u, 0xD9617A4Fu, 0xA95975F6u,
    0x7D90D075u, 0x0DA8DFCCu, 0x9DE0CF07u, 0xEDD8C0BEu, 0x4B33AF46u, 0x3B0BA0FFu,
    0xAB43B034u, 0xDB7BBF8Du, 0x10D62E13u, 0x60EE21AAu, 0xF0A63161u, 0x809E3ED8u,
    0x26755120u, 0x564D5E99u, 0xC6054E52u, 0xB63D41EBu, 0xA71D2CB9u, 0xD7252300u,
    0x476D33CBu, 0x37553C72u, 0x91BE538Au, 0xE1865C33u, 0x71CE4CF8u, 0x01F64341u,
    0xCA5BD2DFu, 0xBA63DD66u, 0x2A2BCDADu, 0x5A13C214u, 0xFCF8ADECu, 0x8CC0A255u,
    0x1C88B29Eu, 0x6CB0BD27u, 0x3EC8683Au, 0x4EF06783u, 0xDEB87748u, 0xAE8078F1u,
    0x086B1709u, 0x785318B0u, 0xE81B087Bu, 0x982307C2u, 0x538E965Cu, 0x23B699E5u,
    0xB3FE892Eu, 0xC3C68697u, 0x652DE96Fu, 0x1515E6D6u, 0x855DF61Du, 0xF565F9A4u,
    0xE44594F6u, 0x947D9B4Fu, 0x04358B84u, 0x740D843Du, 0xD2E6EBC5u, 0xA2DEE47Cu,
    0x3296F4B7u, 0x42AEFB0Eu, 0x89036A90u, 0xF93B6529u, 0x697375E2u, 0x194B7A5Bu,
    0xBFA015A3u, 0xCF981A1Au, 0x5FD00AD1u, 0x2FE80568u,
};
inline uint32_t crcTokenTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTokenTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// PixelTableEx: reflected CRC table for polynomial 0x14B4E189.
static const uint32_t kPixelTableEx[256] = {
    0x00000000u, 0x100C8ABAu, 0x0970D667u, 0x197C5CDDu, 0x12E1ACCEu, 0x02ED2674u,
    0x1B917AA9u, 0x0B9DF013u, 0x0CAA9A8Fu, 0x1CA61035u, 0x05DA4CE8u, 0x15D6C652u,
    0x1E4B3641u, 0x0E47BCFBu, 0x173BE026u, 0x07376A9Cu, 0x1955351Eu, 0x0959BFA4u,
    0x1025E379u, 0x002969C3u, 0x0BB499D0u, 0x1BB8136Au, 0x02C44FB7u, 0x12C8C50Du,
    0x15FFAF91u, 0x05F3252Bu, 0x1C8F79F6u, 0x0C83F34Cu, 0x071E035Fu, 0x171289E5u,
    0x0E6ED538u, 0x1E625F82u, 0x1BC3A92Fu, 0x0BCF2395u, 0x12B37F48u, 0x02BFF5F2u,
    0x092205E1u, 0x192E8F5Bu, 0x0052D386u, 0x105E593Cu, 0x176933A0u, 0x0765B91Au,
    0x1E19E5C7u, 0x0E156F7Du, 0x05889F6Eu, 0x158415D4u, 0x0CF84909u, 0x1CF4C3B3u,
    0x02969C31u, 0x129A168Bu, 0x0BE64A56u, 0x1BEAC0ECu, 0x107730FFu, 0x007BBA45u,
    0x1907E698u, 0x090B6C22u, 0x0E3C06BEu, 0x1E308C04u, 0x074CD0D9u, 0x17405A63u,
    0x1CDDAA70u, 0x0CD120CAu, 0x15AD7C17u, 0x05A1F6ADu, 0x1EEE914Du, 0x0EE21BF7u,
    0x179E472Au, 0x0792CD90u, 0x0C0F3D83u, 0x1C03B739u, 0x057FEBE4u, 0x1573615Eu,
    0x12440BC2u, 0x02488178u, 0x1B34DDA5u, 0x0B38571Fu, 0x00A5A70Cu, 0x10A92DB6u,
    0x09D5716Bu, 0x19D9FBD1u, 0x07BBA453u, 0x17B72EE9u, 0x0ECB7234u, 0x1EC7F88Eu,
    0x155A089Du, 0x05568227u, 0x1C2ADEFAu, 0x0C265440u, 0x0B113EDCu, 0x1B1DB466u,
    0x0261E8BBu, 0x126D6201u, 0x19F09212u, 0x09FC18A8u, 0x10804475u, 0x008CCECFu,
    0x052D3862u, 0x1521B2D8u, 0x0C5DEE05u, 0x1C5164BFu, 0x17CC94ACu, 0x07C01E16u,
    0x1EBC42CBu, 0x0EB0C871u, 0x0987A2EDu, 0x198B2857u, 0x00F7748Au, 0x10FBFE30u,
    0x1B660E23u, 0x0B6A8499u, 0x1216D844u, 0x021A52FEu, 0x1C780D7Cu, 0x0C7487C6u,
    0x1508DB1Bu, 0x050451A1u, 0x0E99A1B2u, 0x1E952B08u, 0x07E977D5u, 0x17E5FD6Fu,
    0x10D297F3u, 0x00DE1D49u, 0x19A24194u, 0x09AECB2Eu, 0x02333B3Du, 0x123FB187u,
    0x0B43ED5Au, 0x1B4F67E0u, 0x14B4E189u, 0x04B86B33u, 0x1DC437EEu, 0x0DC8BD54u,
    0x06554D47u, 0x1659C7FDu, 0x0F259B20u, 0x1F29119Au, 0x181E7B06u, 0x0812F1BCu,
    0x116EAD61u, 0x016227DBu, 0x0AFFD7C8u, 0x1AF35D72u, 0x038F01AFu, 0x13838B15u,
    0x0DE1D497u, 0x1DED5E2Du, 0x049102F0u, 0x149D884Au, 0x1F007859u, 0x0F0CF2E3u,
    0x1670AE3Eu, 0x067C2484u, 0x014B4E18u, 0x1147C4A2u, 0x083B987Fu, 0x183712C5u,
    0x13AAE2D6u, 0x03A6686Cu, 0x1ADA34B1u, 0x0AD6BE0Bu, 0x0F7748A6u, 0x1F7BC21Cu,
    0x06079EC1u, 0x160B147Bu, 0x1D96E468u, 0x0D9A6ED2u, 0x14E6320Fu, 0x04EAB8B5u,
    0x03DDD229u, 0x13D15893u, 0x0AAD044Eu, 0x1AA18EF4u, 0x113C7EE7u, 0x0130F45Du,
    0x184CA880u, 0x0840223Au, 0x16227DB8u, 0x062EF702u, 0x1F52ABDFu, 0x0F5E2165u,
    0x04C3D176u, 0x14CF5BCCu, 0x0DB30711u, 0x1DBF8DABu, 0x1A88E737u, 0x0A846D8Du,
    0x13F83150u, 0x03F4BBEAu, 0x08694BF9u, 0x1865C143u, 0x01199D9Eu, 0x11151724u,
    0x0A5A70C4u, 0x1A56FA7Eu, 0x032AA6A3u, 0x13262C19u, 0x18BBDC0Au, 0x08B756B0u,
    0x11CB0A6Du, 0x01C780D7u, 0x06F0EA4Bu, 0x16FC60F1u, 0x0F803C2Cu, 0x1F8CB696u,
    0x14114685u, 0x041DCC3Fu, 0x1D6190E2u, 0x0D6D1A58u, 0x130F45DAu, 0x0303CF60u,
    0x1A7F93BDu, 0x0A731907u, 0x01EEE914u, 0x11E263AEu, 0x089E3F73u, 0x1892B5C9u,
    0x1FA5DF55u, 0x0FA955EFu, 0x16D50932u, 0x06D98388u, 0x0D44739Bu, 0x1D48F921u,
    0x0434A5FCu, 0x14382F46u, 0x1199D9EBu, 0x01955351u, 0x18E90F8Cu, 0x08E58536u,
    0x03787525u, 0x1374FF9Fu, 0x0A08A342u, 0x1A0429F8u, 0x1D334364u, 0x0D3FC9DEu,
    0x14439503u, 0x044F1FB9u, 0x0FD2EFAAu, 0x1FDE6510u, 0x06A239CDu, 0x16AEB377u,
    0x08CCECF5u, 0x18C0664Fu, 0x01BC3A92u, 0x11B0B028u, 0x1A2D403Bu, 0x0A21CA81u,
    0x135D965Cu, 0x03511CE6u, 0x0466767Au, 0x146AFCC0u, 0x0D16A01Du, 0x1D1A2AA7u,
    0x1687DAB4u, 0x068B500Eu, 0x1FF70CD3u, 0x0FFB8669u,
};
inline uint32_t crcPixelTableEx(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kPixelTableEx[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashBatchMixEx(const void* data, size_t n, uint32_t seed = 0x833ECDDCu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xCF30944Bu; k = (k << 16) | (k >> 16); k *= 0x7E0832B5u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xAB06A98Bu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xCF30944Bu; t = (t << 16) | (t >> 16); t *= 0x7E0832B5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// AnchorTable: reflected CRC table for polynomial 0xE3EB931F.
static const uint32_t kAnchorTable[256] = {
    0x00000000u, 0x905623FAu, 0xE77B61CBu, 0x772D4231u, 0x0921E5A9u, 0x9977C653u,
    0xEE5A8462u, 0x7E0CA798u, 0x1243CB52u, 0x8215E8A8u, 0xF538AA99u, 0x656E8963u,
    0x1B622EFBu, 0x8B340D01u, 0xFC194F30u, 0x6C4F6CCAu, 0x248796A4u, 0xB4D1B55Eu,
    0xC3FCF76Fu, 0x53AAD495u, 0x2DA6730Du, 0xBDF050F7u, 0xCADD12C6u, 0x5A8B313Cu,
    0x36C45DF6u, 0xA6927E0Cu, 0xD1BF3C3Du, 0x41E91FC7u, 0x3FE5B85Fu, 0xAFB39BA5u,
    0xD89ED994u, 0x48C8FA6Eu, 0x490F2D48u, 0xD9590EB2u, 0xAE744C83u, 0x3E226F79u,
    0x402EC8E1u, 0xD078EB1Bu, 0xA755A92Au, 0x37038AD0u, 0x5B4CE61Au, 0xCB1AC5E0u,
    0xBC3787D1u, 0x2C61A42Bu, 0x526D03B3u, 0xC23B2049u, 0xB5166278u, 0x25404182u,
    0x6D88BBECu, 0xFDDE9816u, 0x8AF3DA27u, 0x1AA5F9DDu, 0x64A95E45u, 0xF4FF7DBFu,
    0x83D23F8Eu, 0x13841C74u, 0x7FCB70BEu, 0xEF9D5344u, 0x98B01175u, 0x08E6328Fu,
    0x76EA9517u, 0xE6BCB6EDu, 0x9191F4DCu, 0x01C7D726u, 0x921E5A90u, 0x0248796Au,
    0x75653B5Bu, 0xE53318A1u, 0x9B3FBF39u, 0x0B699CC3u, 0x7C44DEF2u, 0xEC12FD08u,
    0x805D91C2u, 0x100BB238u, 0x6726F009u, 0xF770D3F3u, 0x897C746Bu, 0x192A5791u,
    0x6E0715A0u, 0xFE51365Au, 0xB699CC34u, 0x26CFEFCEu, 0x51E2ADFFu, 0xC1B48E05u,
    0xBFB8299Du, 0x2FEE0A67u, 0x58C34856u, 0xC8956BACu, 0xA4DA0766u, 0x348C249Cu,
    0x43A166ADu, 0xD3F74557u, 0xADFBE2CFu, 0x3DADC135u, 0x4A808304u, 0xDAD6A0FEu,
    0xDB1177D8u, 0x4B475422u, 0x3C6A1613u, 0xAC3C35E9u, 0xD2309271u, 0x4266B18Bu,
    0x354BF3BAu, 0xA51DD040u, 0xC952BC8Au, 0x59049F70u, 0x2E29DD41u, 0xBE7FFEBBu,
    0xC0735923u, 0x50257AD9u, 0x270838E8u, 0xB75E1B12u, 0xFF96E17Cu, 0x6FC0C286u,
    0x18ED80B7u, 0x88BBA34Du, 0xF6B704D5u, 0x66E1272Fu, 0x11CC651Eu, 0x819A46E4u,
    0xEDD52A2Eu, 0x7D8309D4u, 0x0AAE4BE5u, 0x9AF8681Fu, 0xE4F4CF87u, 0x74A2EC7Du,
    0x038FAE4Cu, 0x93D98DB6u, 0xE3EB931Fu, 0x73BDB0E5u, 0x0490F2D4u, 0x94C6D12Eu,
    0xEACA76B6u, 0x7A9C554Cu, 0x0DB1177Du, 0x9DE73487u, 0xF1A8584Du, 0x61FE7BB7u,
    0x16D33986u, 0x86851A7Cu, 0xF889BDE4u, 0x68DF9E1Eu, 0x1FF2DC2Fu, 0x8FA4FFD5u,
    0xC76C05BBu, 0x573A2641u, 0x20176470u, 0xB041478Au, 0xCE4DE012u, 0x5E1BC3E8u,
    0x293681D9u, 0xB960A223u, 0xD52FCEE9u, 0x4579ED13u, 0x3254AF22u, 0xA2028CD8u,
    0xDC0E2B40u, 0x4C5808BAu, 0x3B754A8Bu, 0xAB236971u, 0xAAE4BE57u, 0x3AB29DADu,
    0x4D9FDF9Cu, 0xDDC9FC66u, 0xA3C55BFEu, 0x33937804u, 0x44BE3A35u, 0xD4E819CFu,
    0xB8A77505u, 0x28F156FFu, 0x5FDC14CEu, 0xCF8A3734u, 0xB18690ACu, 0x21D0B356u,
    0x56FDF167u, 0xC6ABD29Du, 0x8E6328F3u, 0x1E350B09u, 0x69184938u, 0xF94E6AC2u,
    0x8742CD5Au, 0x1714EEA0u, 0x6039AC91u, 0xF06F8F6Bu, 0x9C20E3A1u, 0x0C76C05Bu,
    0x7B5B826Au, 0xEB0DA190u, 0x95010608u, 0x055725F2u, 0x727A67C3u, 0xE22C4439u,
    0x71F5C98Fu, 0xE1A3EA75u, 0x968EA844u, 0x06D88BBEu, 0x78D42C26u, 0xE8820FDCu,
    0x9FAF4DEDu, 0x0FF96E17u, 0x63B602DDu, 0xF3E02127u, 0x84CD6316u, 0x149B40ECu,
    0x6A97E774u, 0xFAC1C48Eu, 0x8DEC86BFu, 0x1DBAA545u, 0x55725F2Bu, 0xC5247CD1u,
    0xB2093EE0u, 0x225F1D1Au, 0x5C53BA82u, 0xCC059978u, 0xBB28DB49u, 0x2B7EF8B3u,
    0x47319479u, 0xD767B783u, 0xA04AF5B2u, 0x301CD648u, 0x4E1071D0u, 0xDE46522Au,
    0xA96B101Bu, 0x393D33E1u, 0x38FAE4C7u, 0xA8ACC73Du, 0xDF81850Cu, 0x4FD7A6F6u,
    0x31DB016Eu, 0xA18D2294u, 0xD6A060A5u, 0x46F6435Fu, 0x2AB92F95u, 0xBAEF0C6Fu,
    0xCDC24E5Eu, 0x5D946DA4u, 0x2398CA3Cu, 0xB3CEE9C6u, 0xC4E3ABF7u, 0x54B5880Du,
    0x1C7D7263u, 0x8C2B5199u, 0xFB0613A8u, 0x6B503052u, 0x155C97CAu, 0x850AB430u,
    0xF227F601u, 0x6271D5FBu, 0x0E3EB931u, 0x9E689ACBu, 0xE945D8FAu, 0x7913FB00u,
    0x071F5C98u, 0x97497F62u, 0xE0643D53u, 0x70321EA9u,
};
inline uint32_t crcAnchorTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kAnchorTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// TileTableLocal: reflected CRC table for polynomial 0x2EC4AF99.
static const uint32_t kTileTableLocal[256] = {
    0x00000000u, 0x037CF464u, 0x06F9E8C8u, 0x05851CACu, 0x0DF3D190u, 0x0E8F25F4u,
    0x0B0A3958u, 0x0876CD3Cu, 0x1BE7A320u, 0x189B5744u, 0x1D1E4BE8u, 0x1E62BF8Cu,
    0x161472B0u, 0x156886D4u, 0x10ED9A78u, 0x13916E1Cu, 0x37CF4640u, 0x34B3B224u,
    0x3136AE88u, 0x324A5AECu, 0x3A3C97D0u, 0x394063B4u, 0x3CC57F18u, 0x3FB98B7Cu,
    0x2C28E560u, 0x2F541104u, 0x2AD10DA8u, 0x29ADF9CCu, 0x21DB34F0u, 0x22A7C094u,
    0x2722DC38u, 0x245E285Cu, 0x3217D3B3u, 0x316B27D7u, 0x34EE3B7Bu, 0x3792CF1Fu,
    0x3FE40223u, 0x3C98F647u, 0x391DEAEBu, 0x3A611E8Fu, 0x29F07093u, 0x2A8C84F7u,
    0x2F09985Bu, 0x2C756C3Fu, 0x2403A103u, 0x277F5567u, 0x22FA49CBu, 0x2186BDAFu,
    0x05D895F3u, 0x06A46197u, 0x03217D3Bu, 0x005D895Fu, 0x082B4463u, 0x0B57B007u,
    0x0ED2ACABu, 0x0DAE58CFu, 0x1E3F36D3u, 0x1D43C2B7u, 0x18C6DE1Bu, 0x1BBA2A7Fu,
    0x13CCE743u, 0x10B01327u, 0x15350F8Bu, 0x1649FBEFu, 0x39A6F855u, 0x3ADA0C31u,
    0x3F5F109Du, 0x3C23E4F9u, 0x345529C5u, 0x3729DDA1u, 0x32ACC10Du, 0x31D03569u,
    0x22415B75u, 0x213DAF11u, 0x24B8B3BDu, 0x27C447D9u, 0x2FB28AE5u, 0x2CCE7E81u,
    0x294B622Du, 0x2A379649u, 0x0E69BE15u, 0x0D154A71u, 0x089056DDu, 0x0BECA2B9u,
    0x039A6F85u, 0x00E69BE1u, 0x0563874Du, 0x061F7329u, 0x158E1D35u, 0x16F2E951u,
    0x1377F5FDu, 0x100B0199u, 0x187DCCA5u, 0x1B0138C1u, 0x1E84246Du, 0x1DF8D009u,
    0x0BB12BE6u, 0x08CDDF82u, 0x0D48C32Eu, 0x0E34374Au, 0x0642FA76u, 0x053E0E12u,
    0x00BB12BEu, 0x03C7E6DAu, 0x105688C6u, 0x132A7CA2u, 0x16AF600Eu, 0x15D3946Au,
    0x1DA55956u, 0x1ED9AD32u, 0x1B5CB19Eu, 0x182045FAu, 0x3C7E6DA6u, 0x3F0299C2u,
    0x3A87856Eu, 0x39FB710Au, 0x318DBC36u, 0x32F14852u, 0x377454FEu, 0x3408A09Au,
    0x2799CE86u, 0x24E53AE2u, 0x2160264Eu, 0x221CD22Au, 0x2A6A1F16u, 0x2916EB72u,
    0x2C93F7DEu, 0x2FEF03BAu, 0x2EC4AF99u, 0x2DB85BFDu, 0x283D4751u, 0x2B41B335u,
    0x23377E09u, 0x204B8A6Du, 0x25CE96C1u, 0x26B262A5u, 0x35230CB9u, 0x365FF8DDu,
    0x33DAE471u, 0x30A61015u, 0x38D0DD29u, 0x3BAC294Du, 0x3E2935E1u, 0x3D55C185u,
    0x190BE9D9u, 0x1A771DBDu, 0x1FF20111u, 0x1C8EF575u, 0x14F83849u, 0x1784CC2Du,
    0x1201D081u, 0x117D24E5u, 0x02EC4AF9u, 0x0190BE9Du, 0x0415A231u, 0x07695655u,
    0x0F1F9B69u, 0x0C636F0Du, 0x09E673A1u, 0x0A9A87C5u, 0x1CD37C2Au, 0x1FAF884Eu,
    0x1A2A94E2u, 0x19566086u, 0x1120ADBAu, 0x125C59DEu, 0x17D94572u, 0x14A5B116u,
    0x0734DF0Au, 0x04482B6Eu, 0x01CD37C2u, 0x02B1C3A6u, 0x0AC70E9Au, 0x09BBFAFEu,
    0x0C3EE652u, 0x0F421236u, 0x2B1C3A6Au, 0x2860CE0Eu, 0x2DE5D2A2u, 0x2E9926C6u,
    0x26EFEBFAu, 0x25931F9Eu, 0x20160332u, 0x236AF756u, 0x30FB994Au, 0x33876D2Eu,
    0x36027182u, 0x357E85E6u, 0x3D0848DAu, 0x3E74BCBEu, 0x3BF1A012u, 0x388D5476u,
    0x176257CCu, 0x141EA3A8u, 0x119BBF04u, 0x12E74B60u, 0x1A91865Cu, 0x19ED7238u,
    0x1C686E94u, 0x1F149AF0u, 0x0C85F4ECu, 0x0FF90088u, 0x0A7C1C24u, 0x0900E840u,
    0x0176257Cu, 0x020AD118u, 0x078FCDB4u, 0x04F339D0u, 0x20AD118Cu, 0x23D1E5E8u,
    0x2654F944u, 0x25280D20u, 0x2D5EC01Cu, 0x2E223478u, 0x2BA728D4u, 0x28DBDCB0u,
    0x3B4AB2ACu, 0x383646C8u, 0x3DB35A64u, 0x3ECFAE00u, 0x36B9633Cu, 0x35C59758u,
    0x30408BF4u, 0x333C7F90u, 0x2575847Fu, 0x2609701Bu, 0x238C6CB7u, 0x20F098D3u,
    0x288655EFu, 0x2BFAA18Bu, 0x2E7FBD27u, 0x2D034943u, 0x3E92275Fu, 0x3DEED33Bu,
    0x386BCF97u, 0x3B173BF3u, 0x3361F6CFu, 0x301D02ABu, 0x35981E07u, 0x36E4EA63u,
    0x12BAC23Fu, 0x11C6365Bu, 0x14432AF7u, 0x173FDE93u, 0x1F4913AFu, 0x1C35E7CBu,
    0x19B0FB67u, 0x1ACC0F03u, 0x095D611Fu, 0x0A21957Bu, 0x0FA489D7u, 0x0CD87DB3u,
    0x04AEB08Fu, 0x07D244EBu, 0x02575847u, 0x012BAC23u,
};
inline uint32_t crcTileTableLocal(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kTileTableLocal[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

// PixelSinkStable: ring of formatted log records; oldest overwritten when full.
class PixelSinkStable {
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

inline uint32_t hashCellMix(const void* data, size_t n, uint32_t seed = 0x8937E2E2u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x0A9621D3u; k = (k << 16) | (k >> 16); k *= 0xDFE6198Fu;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0x8CB3AFE0u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x0A9621D3u; t = (t << 16) | (t >> 16); t *= 0xDFE6198Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashBoneMixLite(const void* data, size_t n, uint32_t seed = 0xFA8F8DB9u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3DA9B07Du; k = (k << 14) | (k >> 18); k *= 0xEA417941u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0xC376054Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3DA9B07Du; t = (t << 14) | (t >> 18); t *= 0xEA417941u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashShardMix(const void* data, size_t n, uint32_t seed = 0x2BD7A291u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE2D58F3Du; k = (k << 17) | (k >> 15); k *= 0x6808A70Fu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x7CB1623Au;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE2D58F3Du; t = (t << 17) | (t >> 15); t *= 0x6808A70Fu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// CellTable: reflected CRC table for polynomial 0xC157C8FD.
static const uint32_t kCellTable[256] = {
    0x00000000u, 0xF58F7437u, 0x69B17995u, 0x9C3E0DA2u, 0xD362F32Au, 0x26ED871Du,
    0xBAD38ABFu, 0x4F5CFE88u, 0x246A77AFu, 0xD1E50398u, 0x4DDB0E3Au, 0xB8547A0Du,
    0xF7088485u, 0x0287F0B2u, 0x9EB9FD10u, 0x6B368927u, 0x48D4EF5Eu, 0xBD5B9B69u,
    0x216596CBu, 0xD4EAE2FCu, 0x9BB61C74u, 0x6E396843u, 0xF20765E1u, 0x078811D6u,
    0x6CBE98F1u, 0x9931ECC6u, 0x050FE164u, 0xF0809553u, 0xBFDC6BDBu, 0x4A531FECu,
    0xD66D124Eu, 0x23E26679u, 0x91A9DEBCu, 0x6426AA8Bu, 0xF818A729u, 0x0D97D31Eu,
    0x42CB2D96u, 0xB74459A1u, 0x2B7A5403u, 0xDEF52034u, 0xB5C3A913u, 0x404CDD24u,
    0xDC72D086u, 0x29FDA4B1u, 0x66A15A39u, 0x932E2E0Eu, 0x0F1023ACu, 0xFA9F579Bu,
    0xD97D31E2u, 0x2CF245D5u, 0xB0CC4877u, 0x45433C40u, 0x0A1FC2C8u, 0xFF90B6FFu,
    0x63AEBB5Du, 0x9621CF6Au, 0xFD17464Du, 0x0898327Au, 0x94A63FD8u, 0x61294BEFu,
    0x2E75B567u, 0xDBFAC150u, 0x47C4CCF2u, 0xB24BB8C5u, 0xA1FC2C83u, 0x547358B4u,
    0xC84D5516u, 0x3DC22121u, 0x729EDFA9u, 0x8711AB9Eu, 0x1B2FA63Cu, 0xEEA0D20Bu,
    0x85965B2Cu, 0x70192F1Bu, 0xEC2722B9u, 0x19A8568Eu, 0x56F4A806u, 0xA37BDC31u,
    0x3F45D193u, 0xCACAA5A4u, 0xE928C3DDu, 0x1CA7B7EAu, 0x8099BA48u, 0x7516CE7Fu,
    0x3A4A30F7u, 0xCFC544C0u, 0x53FB4962u, 0xA6743D55u, 0xCD42B472u, 0x38CDC045u,
    0xA4F3CDE7u, 0x517CB9D0u, 0x1E204758u, 0xEBAF336Fu, 0x77913ECDu, 0x821E4AFAu,
    0x3055F23Fu, 0xC5DA8608u, 0x59E48BAAu, 0xAC6BFF9Du, 0xE3370115u, 0x16B87522u,
    0x8A867880u, 0x7F090CB7u, 0x143F8590u, 0xE1B0F1A7u, 0x7D8EFC05u, 0x88018832u,
    0xC75D76BAu, 0x32D2028Du, 0xAEEC0F2Fu, 0x5B637B18u, 0x78811D61u, 0x8D0E6956u,
    0x113064F4u, 0xE4BF10C3u, 0xABE3EE4Bu, 0x5E6C9A7Cu, 0xC25297DEu, 0x37DDE3E9u,
    0x5CEB6ACEu, 0xA9641EF9u, 0x355A135Bu, 0xC0D5676Cu, 0x8F8999E4u, 0x7A06EDD3u,
    0xE638E071u, 0x13B79446u, 0xC157C8FDu, 0x34D8BCCAu, 0xA8E6B168u, 0x5D69C55Fu,
    0x12353BD7u, 0xE7BA4FE0u, 0x7B844242u, 0x8E0B3675u, 0xE53DBF52u, 0x10B2CB65u,
    0x8C8CC6C7u, 0x7903B2F0u, 0x365F4C78u, 0xC3D0384Fu, 0x5FEE35EDu, 0xAA6141DAu,
    0x898327A3u, 0x7C0C5394u, 0xE0325E36u, 0x15BD2A01u, 0x5AE1D489u, 0xAF6EA0BEu,
    0x3350AD1Cu, 0xC6DFD92Bu, 0xADE9500Cu, 0x5866243Bu, 0xC4582999u, 0x31D75DAEu,
    0x7E8BA326u, 0x8B04D711u, 0x173ADAB3u, 0xE2B5AE84u, 0x50FE1641u, 0xA5716276u,
    0x394F6FD4u, 0xCCC01BE3u, 0x839CE56Bu, 0x7613915Cu, 0xEA2D9CFEu, 0x1FA2E8C9u,
    0x749461EEu, 0x811B15D9u, 0x1D25187Bu, 0xE8AA6C4Cu, 0xA7F692C4u, 0x5279E6F3u,
    0xCE47EB51u, 0x3BC89F66u, 0x182AF91Fu, 0xEDA58D28u, 0x719B808Au, 0x8414F4BDu,
    0xCB480A35u, 0x3EC77E02u, 0xA2F973A0u, 0x57760797u, 0x3C408EB0u, 0xC9CFFA87u,
    0x55F1F725u, 0xA07E8312u, 0xEF227D9Au, 0x1AAD09ADu, 0x8693040Fu, 0x731C7038u,
    0x60ABE47Eu, 0x95249049u, 0x091A9DEBu, 0xFC95E9DCu, 0xB3C91754u, 0x46466363u,
    0xDA786EC1u, 0x2FF71AF6u, 0x44C193D1u, 0xB14EE7E6u, 0x2D70EA44u, 0xD8FF9E73u,
    0x97A360FBu, 0x622C14CCu, 0xFE12196Eu, 0x0B9D6D59u, 0x287F0B20u, 0xDDF07F17u,
    0x41CE72B5u, 0xB4410682u, 0xFB1DF80Au, 0x0E928C3Du, 0x92AC819Fu, 0x6723F5A8u,
    0x0C157C8Fu, 0xF99A08B8u, 0x65A4051Au, 0x902B712Du, 0xDF778FA5u, 0x2AF8FB92u,
    0xB6C6F630u, 0x43498207u, 0xF1023AC2u, 0x048D4EF5u, 0x98B34357u, 0x6D3C3760u,
    0x2260C9E8u, 0xD7EFBDDFu, 0x4BD1B07Du, 0xBE5EC44Au, 0xD5684D6Du, 0x20E7395Au,
    0xBCD934F8u, 0x495640CFu, 0x060ABE47u, 0xF385CA70u, 0x6FBBC7D2u, 0x9A34B3E5u,
    0xB9D6D59Cu, 0x4C59A1ABu, 0xD067AC09u, 0x25E8D83Eu, 0x6AB426B6u, 0x9F3B5281u,
    0x03055F23u, 0xF68A2B14u, 0x9DBCA233u, 0x6833D604u, 0xF40DDBA6u, 0x0182AF91u,
    0x4EDE5119u, 0xBB51252Eu, 0x276F288Cu, 0xD2E05CBBu,
};
inline uint32_t crcCellTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kCellTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

class TicketWriterLinear {
public:
    void writeBits(uint64_t v, unsigned n) {
        for (unsigned i = 0; i < n;) {
            if (bit_ == 0) buf_.push_back(0);
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            buf_.back() |= static_cast<uint8_t>(((v >> i) & ((1u << take) - 1)) << bit_);
            bit_ = (bit_ + take) & 7;
            i += take;
        }
    }
    void writeVarint(uint64_t v) { while (v >= 0x80) { writeBits((v & 0x7F) | 0x80, 8); v >>= 7; } writeBits(v, 8); }
    void writeFloat(float f, float lo, float hi, unsigned bits) {
        const float t = (f - lo) / (hi - lo);
        const uint64_t m = (1ull << bits) - 1;
        writeBits(static_cast<uint64_t>((t < 0 ? 0 : t > 1 ? 1 : t) * m + 0.5f), bits);
    }
    const std::vector<uint8_t>& bytes() const { return buf_; }
private:
    std::vector<uint8_t> buf_;
    unsigned bit_ = 0;
};
class SocketReader {
public:
    SocketReader(const uint8_t* d, size_t n) : d_(d), n_(n) {}
    uint64_t readBits(unsigned n) {
        uint64_t v = 0;
        for (unsigned i = 0; i < n;) {
            if (pos_ >= n_) { bad_ = true; return v; }
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            v |= static_cast<uint64_t>((d_[pos_] >> bit_) & ((1u << take) - 1)) << i;
            bit_ += take; i += take;
            if (bit_ == 8) { bit_ = 0; ++pos_; }
        }
        return v;
    }
    uint64_t readVarint() { uint64_t v = 0; for (unsigned s = 0; s < 64; s += 7) { uint64_t b = readBits(8); v |= (b & 0x7F) << s; if (!(b & 0x80)) break; } return v; }
    float readFloat(float lo, float hi, unsigned bits) { return lo + (hi - lo) * float(readBits(bits)) / float((1ull << bits) - 1); }
    bool bad() const { return bad_; }
private:
    const uint8_t* d_; size_t n_; size_t pos_ = 0; unsigned bit_ = 0; bool bad_ = false;
};
struct ChannelMsg {
    float yaw{};
    uint16_t health{};
    uint32_t flags{};
    float velY{};
    float pitch{};
    int32_t weapon{};
    uint32_t entityId{};
    uint8_t ping{};
};
inline void write(TicketWriterLinear& w, const ChannelMsg& s) {
    w.writeVarint(0xFF42);
    w.writeFloat(s.yaw, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.health), 8);
    w.writeBits(static_cast<uint64_t>(s.flags), 32);
    w.writeFloat(s.velY, -360.0f, 360.0f, 14);
    w.writeFloat(s.pitch, -512.0f, 512.0f, 16);
    w.writeBits(static_cast<uint64_t>(s.weapon), 16);
    w.writeBits(static_cast<uint64_t>(s.entityId), 16);
    w.writeBits(static_cast<uint64_t>(s.ping), 4);
}
inline bool read(SocketReader& r, ChannelMsg& s) {
    if (r.readVarint() != 0xFF42u) return false;
    s.yaw = r.readFloat(-512.0f, 512.0f, 16);
    s.health = static_cast<uint16_t>(r.readBits(8));
    s.flags = static_cast<uint32_t>(r.readBits(32));
    s.velY = r.readFloat(-360.0f, 360.0f, 14);
    s.pitch = r.readFloat(-512.0f, 512.0f, 16);
    s.weapon = static_cast<int32_t>(r.readBits(16));
    s.entityId = static_cast<uint32_t>(r.readBits(16));
    s.ping = static_cast<uint8_t>(r.readBits(4));
    return !r.bad();
}

class HandleWriterSparse {
public:
    void writeBits(uint64_t v, unsigned n) {
        for (unsigned i = 0; i < n;) {
            if (bit_ == 0) buf_.push_back(0);
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            buf_.back() |= static_cast<uint8_t>(((v >> i) & ((1u << take) - 1)) << bit_);
            bit_ = (bit_ + take) & 7;
            i += take;
        }
    }
    void writeVarint(uint64_t v) { while (v >= 0x80) { writeBits((v & 0x7F) | 0x80, 8); v >>= 7; } writeBits(v, 8); }
    void writeFloat(float f, float lo, float hi, unsigned bits) {
        const float t = (f - lo) / (hi - lo);
        const uint64_t m = (1ull << bits) - 1;
        writeBits(static_cast<uint64_t>((t < 0 ? 0 : t > 1 ? 1 : t) * m + 0.5f), bits);
    }
    const std::vector<uint8_t>& bytes() const { return buf_; }
private:
    std::vector<uint8_t> buf_;
    unsigned bit_ = 0;
};
class NodeReaderShared {
public:
    NodeReaderShared(const uint8_t* d, size_t n) : d_(d), n_(n) {}
    uint64_t readBits(unsigned n) {
        uint64_t v = 0;
        for (unsigned i = 0; i < n;) {
            if (pos_ >= n_) { bad_ = true; return v; }
            const unsigned room = 8 - bit_;
            const unsigned take = (n - i) < room ? (n - i) : room;
            v |= static_cast<uint64_t>((d_[pos_] >> bit_) & ((1u << take) - 1)) << i;
            bit_ += take; i += take;
            if (bit_ == 8) { bit_ = 0; ++pos_; }
        }
        return v;
    }
    uint64_t readVarint() { uint64_t v = 0; for (unsigned s = 0; s < 64; s += 7) { uint64_t b = readBits(8); v |= (b & 0x7F) << s; if (!(b & 0x80)) break; } return v; }
    float readFloat(float lo, float hi, unsigned bits) { return lo + (hi - lo) * float(readBits(bits)) / float((1ull << bits) - 1); }
    bool bad() const { return bad_; }
private:
    const uint8_t* d_; size_t n_; size_t pos_ = 0; unsigned bit_ = 0; bool bad_ = false;
};
struct NodeRecordShared {
    uint8_t entityId{};
    uint32_t lod{};
    uint8_t armor{};
    uint32_t anim{};
    float pitch{};
    uint8_t ping{};
    float velZ{};
    uint64_t state{};
    uint8_t tick{};
};
inline void write(HandleWriterSparse& w, const NodeRecordShared& s) {
    w.writeVarint(0x1F0B);
    w.writeBits(static_cast<uint64_t>(s.entityId), 4);
    w.writeBits(static_cast<uint64_t>(s.lod), 8);
    w.writeBits(static_cast<uint64_t>(s.armor), 8);
    w.writeBits(static_cast<uint64_t>(s.anim), 8);
    w.writeFloat(s.pitch, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.ping), 4);
    w.writeFloat(s.velZ, -512.0f, 512.0f, 14);
    w.writeBits(static_cast<uint64_t>(s.state), 32);
    w.writeBits(static_cast<uint64_t>(s.tick), 4);
}
inline bool read(NodeReaderShared& r, NodeRecordShared& s) {
    if (r.readVarint() != 0x1F0Bu) return false;
    s.entityId = static_cast<uint8_t>(r.readBits(4));
    s.lod = static_cast<uint32_t>(r.readBits(8));
    s.armor = static_cast<uint8_t>(r.readBits(8));
    s.anim = static_cast<uint32_t>(r.readBits(8));
    s.pitch = r.readFloat(-512.0f, 512.0f, 14);
    s.ping = static_cast<uint8_t>(r.readBits(4));
    s.velZ = r.readFloat(-512.0f, 512.0f, 14);
    s.state = static_cast<uint64_t>(r.readBits(32));
    s.tick = static_cast<uint8_t>(r.readBits(4));
    return !r.bad();
}

} // namespace ath::core
