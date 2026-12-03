// src/render/shaders/frame_writer_03d3.inl
// ath engine 41.30-beta -- render/shaders
#include <cstdint>
#include <utility>
#include <cstring>
#include <condition_variable>
#include <array>
#include "ath/core/handle_arena_0872.h"

namespace ath::render {

static constexpr const char* kBuild_03d3 = "41.30-beta";

inline uint32_t hashCellMixOrdered(const void* data, size_t n, uint32_t seed = 0xE962FC58u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xCA3825E9u; k = (k << 13) | (k >> 19); k *= 0x7E15BCEFu;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x6DFF9E48u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xCA3825E9u; t = (t << 13) | (t >> 19); t *= 0x7E15BCEFu;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashReplicaMix(const void* data, size_t n, uint32_t seed = 0x14231FE8u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x27AD4C7Du; k = (k << 13) | (k >> 19); k *= 0xBD0788D5u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x05FFD1CFu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x27AD4C7Du; t = (t << 13) | (t >> 19); t *= 0xBD0788D5u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashSpanMix(const void* data, size_t n, uint32_t seed = 0xB81F347Cu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x5DCA5FD5u; k = (k << 17) | (k >> 15); k *= 0xB8E94133u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0xAA1C1DFCu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x5DCA5FD5u; t = (t << 17) | (t >> 15); t *= 0xB8E94133u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// LayerTable: reflected CRC table for polynomial 0xBDB73047.
static const uint32_t kLayerTable[256] = {
    0x00000000u, 0x86E1A8FFu, 0x76AD3171u, 0xF04C998Eu, 0xED5A62E2u, 0x6BBBCA1Du,
    0x9BF75393u, 0x1D16FB6Cu, 0xA1DAA54Bu, 0x273B0DB4u, 0xD777943Au, 0x51963CC5u,
    0x4C80C7A9u, 0xCA616F56u, 0x3A2DF6D8u, 0xBCCC5E27u, 0x38DB2A19u, 0xBE3A82E6u,
    0x4E761B68u, 0xC897B397u, 0xD58148FBu, 0x5360E004u, 0xA32C798Au, 0x25CDD175u,
    0x99018F52u, 0x1FE027ADu, 0xEFACBE23u, 0x694D16DCu, 0x745BEDB0u, 0xF2BA454Fu,
    0x02F6DCC1u, 0x8417743Eu, 0x71B65432u, 0xF757FCCDu, 0x071B6543u, 0x81FACDBCu,
    0x9CEC36D0u, 0x1A0D9E2Fu, 0xEA4107A1u, 0x6CA0AF5Eu, 0xD06CF179u, 0x568D5986u,
    0xA6C1C008u, 0x202068F7u, 0x3D36939Bu, 0xBBD73B64u, 0x4B9BA2EAu, 0xCD7A0A15u,
    0x496D7E2Bu, 0xCF8CD6D4u, 0x3FC04F5Au, 0xB921E7A5u, 0xA4371CC9u, 0x22D6B436u,
    0xD29A2DB8u, 0x547B8547u, 0xE8B7DB60u, 0x6E56739Fu, 0x9E1AEA11u, 0x18FB42EEu,
    0x05EDB982u, 0x830C117Du, 0x734088F3u, 0xF5A1200Cu, 0xE36CA864u, 0x658D009Bu,
    0x95C19915u, 0x132031EAu, 0x0E36CA86u, 0x88D76279u, 0x789BFBF7u, 0xFE7A5308u,
    0x42B60D2Fu, 0xC457A5D0u, 0x341B3C5Eu, 0xB2FA94A1u, 0xAFEC6FCDu, 0x290DC732u,
    0xD9415EBCu, 0x5FA0F643u, 0xDBB7827Du, 0x5D562A82u, 0xAD1AB30Cu, 0x2BFB1BF3u,
    0x36EDE09Fu, 0xB00C4860u, 0x4040D1EEu, 0xC6A17911u, 0x7A6D2736u, 0xFC8C8FC9u,
    0x0CC01647u, 0x8A21BEB8u, 0x973745D4u, 0x11D6ED2Bu, 0xE19A74A5u, 0x677BDC5Au,
    0x92DAFC56u, 0x143B54A9u, 0xE477CD27u, 0x629665D8u, 0x7F809EB4u, 0xF961364Bu,
    0x092DAFC5u, 0x8FCC073Au, 0x3300591Du, 0xB5E1F1E2u, 0x45AD686Cu, 0xC34CC093u,
    0xDE5A3BFFu, 0x58BB9300u, 0xA8F70A8Eu, 0x2E16A271u, 0xAA01D64Fu, 0x2CE07EB0u,
    0xDCACE73Eu, 0x5A4D4FC1u, 0x475BB4ADu, 0xC1BA1C52u, 0x31F685DCu, 0xB7172D23u,
    0x0BDB7304u, 0x8D3ADBFBu, 0x7D764275u, 0xFB97EA8Au, 0xE68111E6u, 0x6060B919u,
    0x902C2097u, 0x16CD8868u, 0xBDB73047u, 0x3B5698B8u, 0xCB1A0136u, 0x4DFBA9C9u,
    0x50ED52A5u, 0xD60CFA5Au, 0x264063D4u, 0xA0A1CB2Bu, 0x1C6D950Cu, 0x9A8C3DF3u,
    0x6AC0A47Du, 0xEC210C82u, 0xF137F7EEu, 0x77D65F11u, 0x879AC69Fu, 0x017B6E60u,
    0x856C1A5Eu, 0x038DB2A1u, 0xF3C12B2Fu, 0x752083D0u, 0x683678BCu, 0xEED7D043u,
    0x1E9B49CDu, 0x987AE132u, 0x24B6BF15u, 0xA25717EAu, 0x521B8E64u, 0xD4FA269Bu,
    0xC9ECDDF7u, 0x4F0D7508u, 0xBF41EC86u, 0x39A04479u, 0xCC016475u, 0x4AE0CC8Au,
    0xBAAC5504u, 0x3C4DFDFBu, 0x215B0697u, 0xA7BAAE68u, 0x57F637E6u, 0xD1179F19u,
    0x6DDBC13Eu, 0xEB3A69C1u, 0x1B76F04Fu, 0x9D9758B0u, 0x8081A3DCu, 0x06600B23u,
    0xF62C92ADu, 0x70CD3A52u, 0xF4DA4E6Cu, 0x723BE693u, 0x82777F1Du, 0x0496D7E2u,
    0x19802C8Eu, 0x9F618471u, 0x6F2D1DFFu, 0xE9CCB500u, 0x5500EB27u, 0xD3E143D8u,
    0x23ADDA56u, 0xA54C72A9u, 0xB85A89C5u, 0x3EBB213Au, 0xCEF7B8B4u, 0x4816104Bu,
    0x5EDB9823u, 0xD83A30DCu, 0x2876A952u, 0xAE9701ADu, 0xB381FAC1u, 0x3560523Eu,
    0xC52CCBB0u, 0x43CD634Fu, 0xFF013D68u, 0x79E09597u, 0x89AC0C19u, 0x0F4DA4E6u,
    0x125B5F8Au, 0x94BAF775u, 0x64F66EFBu, 0xE217C604u, 0x6600B23Au, 0xE0E11AC5u,
    0x10AD834Bu, 0x964C2BB4u, 0x8B5AD0D8u, 0x0DBB7827u, 0xFDF7E1A9u, 0x7B164956u,
    0xC7DA1771u, 0x413BBF8Eu, 0xB1772600u, 0x37968EFFu, 0x2A807593u, 0xAC61DD6Cu,
    0x5C2D44E2u, 0xDACCEC1Du, 0x2F6DCC11u, 0xA98C64EEu, 0x59C0FD60u, 0xDF21559Fu,
    0xC237AEF3u, 0x44D6060Cu, 0xB49A9F82u, 0x327B377Du, 0x8EB7695Au, 0x0856C1A5u,
    0xF81A582Bu, 0x7EFBF0D4u, 0x63ED0BB8u, 0xE50CA347u, 0x15403AC9u, 0x93A19236u,
    0x17B6E608u, 0x91574EF7u, 0x611BD779u, 0xE7FA7F86u, 0xFAEC84EAu, 0x7C0D2C15u,
    0x8C41B59Bu, 0x0AA01D64u, 0xB66C4343u, 0x308DEBBCu, 0xC0C17232u, 0x4620DACDu,
    0x5B3621A1u, 0xDDD7895Eu, 0x2D9B10D0u, 0xAB7AB82Fu,
};
inline uint32_t crcLayerTable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kLayerTable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::render
