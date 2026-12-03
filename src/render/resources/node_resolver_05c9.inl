// src/render/resources/node_resolver_05c9.inl
// ath engine 41.30-beta -- render/resources
#include <cmath>
#include <cstdlib>
#include <array>
#include <new>
#include <algorithm>
#include <memory>
#include <functional>

namespace ath::render {

static constexpr const char* kBuild_05c9 = "41.30-beta";

inline uint32_t hashFenceMixEx(const void* data, size_t n, uint32_t seed = 0x8B43F5ADu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x3D3358A3u; k = (k << 12) | (k >> 20); k *= 0x45BAC7D5u;
        h ^= k; h = (h << 13) | (h >> 19); h = h * 5 + 0xEFDFF6DAu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x3D3358A3u; t = (t << 12) | (t >> 20); t *= 0x45BAC7D5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// SpanTable: reflected CRC table for polynomial 0x71D46447.
static const uint32_t kSpanTable[256] = {
    0x00000000u, 0x62BF0887u, 0x26D6D981u, 0x4469D106u, 0x4DADB302u, 0x2F12BB85u,
    0x6B7B6A83u, 0x09C46204u, 0x78F3AE8Bu, 0x1A4CA60Cu, 0x5E25770Au, 0x3C9A7F8Du,
    0x355E1D89u, 0x57E1150Eu, 0x1388C408u, 0x7137CC8Fu, 0x124F9599u, 0x70F09D1Eu,
    0x34994C18u, 0x5626449Fu, 0x5FE2269Bu, 0x3D5D2E1Cu, 0x7934FF1Au, 0x1B8BF79Du,
    0x6ABC3B12u, 0x08033395u, 0x4C6AE293u, 0x2ED5EA14u, 0x27118810u, 0x45AE8097u,
    0x01C75191u, 0x63785916u, 0x249F2B32u, 0x462023B5u, 0x0249F2B3u, 0x60F6FA34u,
    0x69329830u, 0x0B8D90B7u, 0x4FE441B1u, 0x2D5B4936u, 0x5C6C85B9u, 0x3ED38D3Eu,
    0x7ABA5C38u, 0x180554BFu, 0x11C136BBu, 0x737E3E3Cu, 0x3717EF3Au, 0x55A8E7BDu,
    0x36D0BEABu, 0x546FB62Cu, 0x1006672Au, 0x72B96FADu, 0x7B7D0DA9u, 0x19C2052Eu,
    0x5DABD428u, 0x3F14DCAFu, 0x4E231020u, 0x2C9C18A7u, 0x68F5C9A1u, 0x0A4AC126u,
    0x038EA322u, 0x6131ABA5u, 0x25587AA3u, 0x47E77224u, 0x493E5664u, 0x2B815EE3u,
    0x6FE88FE5u, 0x0D578762u, 0x0493E566u, 0x662CEDE1u, 0x22453CE7u, 0x40FA3460u,
    0x31CDF8EFu, 0x5372F068u, 0x171B216Eu, 0x75A429E9u, 0x7C604BEDu, 0x1EDF436Au,
    0x5AB6926Cu, 0x38099AEBu, 0x5B71C3FDu, 0x39CECB7Au, 0x7DA71A7Cu, 0x1F1812FBu,
    0x16DC70FFu, 0x74637878u, 0x300AA97Eu, 0x52B5A1F9u, 0x23826D76u, 0x413D65F1u,
    0x0554B4F7u, 0x67EBBC70u, 0x6E2FDE74u, 0x0C90D6F3u, 0x48F907F5u, 0x2A460F72u,
    0x6DA17D56u, 0x0F1E75D1u, 0x4B77A4D7u, 0x29C8AC50u, 0x200CCE54u, 0x42B3C6D3u,
    0x06DA17D5u, 0x64651F52u, 0x1552D3DDu, 0x77EDDB5Au, 0x33840A5Cu, 0x513B02DBu,
    0x58FF60DFu, 0x3A406858u, 0x7E29B95Eu, 0x1C96B1D9u, 0x7FEEE8CFu, 0x1D51E048u,
    0x5938314Eu, 0x3B8739C9u, 0x32435BCDu, 0x50FC534Au, 0x1495824Cu, 0x762A8ACBu,
    0x071D4644u, 0x65A24EC3u, 0x21CB9FC5u, 0x43749742u, 0x4AB0F546u, 0x280FFDC1u,
    0x6C662CC7u, 0x0ED92440u, 0x71D46447u, 0x136B6CC0u, 0x5702BDC6u, 0x35BDB541u,
    0x3C79D745u, 0x5EC6DFC2u, 0x1AAF0EC4u, 0x78100643u, 0x0927CACCu, 0x6B98C24Bu,
    0x2FF1134Du, 0x4D4E1BCAu, 0x448A79CEu, 0x26357149u, 0x625CA04Fu, 0x00E3A8C8u,
    0x639BF1DEu, 0x0124F959u, 0x454D285Fu, 0x27F220D8u, 0x2E3642DCu, 0x4C894A5Bu,
    0x08E09B5Du, 0x6A5F93DAu, 0x1B685F55u, 0x79D757D2u, 0x3DBE86D4u, 0x5F018E53u,
    0x56C5EC57u, 0x347AE4D0u, 0x701335D6u, 0x12AC3D51u, 0x554B4F75u, 0x37F447F2u,
    0x739D96F4u, 0x11229E73u, 0x18E6FC77u, 0x7A59F4F0u, 0x3E3025F6u, 0x5C8F2D71u,
    0x2DB8E1FEu, 0x4F07E979u, 0x0B6E387Fu, 0x69D130F8u, 0x601552FCu, 0x02AA5A7Bu,
    0x46C38B7Du, 0x247C83FAu, 0x4704DAECu, 0x25BBD26Bu, 0x61D2036Du, 0x036D0BEAu,
    0x0AA969EEu, 0x68166169u, 0x2C7FB06Fu, 0x4EC0B8E8u, 0x3FF77467u, 0x5D487CE0u,
    0x1921ADE6u, 0x7B9EA561u, 0x725AC765u, 0x10E5CFE2u, 0x548C1EE4u, 0x36331663u,
    0x38EA3223u, 0x5A553AA4u, 0x1E3CEBA2u, 0x7C83E325u, 0x75478121u, 0x17F889A6u,
    0x539158A0u, 0x312E5027u, 0x40199CA8u, 0x22A6942Fu, 0x66CF4529u, 0x04704DAEu,
    0x0DB42FAAu, 0x6F0B272Du, 0x2B62F62Bu, 0x49DDFEACu, 0x2AA5A7BAu, 0x481AAF3Du,
    0x0C737E3Bu, 0x6ECC76BCu, 0x670814B8u, 0x05B71C3Fu, 0x41DECD39u, 0x2361C5BEu,
    0x52560931u, 0x30E901B6u, 0x7480D0B0u, 0x163FD837u, 0x1FFBBA33u, 0x7D44B2B4u,
    0x392D63B2u, 0x5B926B35u, 0x1C751911u, 0x7ECA1196u, 0x3AA3C090u, 0x581CC817u,
    0x51D8AA13u, 0x3367A294u, 0x770E7392u, 0x15B17B15u, 0x6486B79Au, 0x0639BF1Du,
    0x42506E1Bu, 0x20EF669Cu, 0x292B0498u, 0x4B940C1Fu, 0x0FFDDD19u, 0x6D42D59Eu,
    0x0E3A8C88u, 0x6C85840Fu, 0x28EC5509u, 0x4A535D8Eu, 0x43973F8Au, 0x2128370Du,
    0x6541E60Bu, 0x07FEEE8Cu, 0x76C92203u, 0x14762A84u, 0x501FFB82u, 0x32A0F305u,
    0x3B649101u, 0x59DB9986u, 0x1DB24880u, 0x7F0D4007u,
};
inline uint32_t crcSpanTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kSpanTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashTileMix(const void* data, size_t n, uint32_t seed = 0x097B1D16u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xE4FB0E4Bu; k = (k << 11) | (k >> 21); k *= 0x778D3B35u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x4F54228Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xE4FB0E4Bu; t = (t << 11) | (t >> 21); t *= 0x778D3B35u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
