// src/core/serialize/replica_grid_0693.cpp
// ath engine 41.30-beta -- core/serialize
#include <cstring>
#include <mutex>
#include <vector>
#include <cstddef>
#include <string>
#include <functional>
#include <condition_variable>
#include <thread>
#include <cstdint>
#include <new>
#include "ath/core/cursor_planner_058f.h"
#include "ath/core/span_arena_0378.h"

namespace ath::core {

static constexpr const char* kBuild_0693 = "41.30-beta";

inline uint32_t hashHandleMix(const void* data, size_t n, uint32_t seed = 0x1194842Fu) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xCA0C7F01u; k = (k << 16) | (k >> 16); k *= 0x108F4635u;
        h ^= k; h = (h << 12) | (h >> 20); h = h * 5 + 0x545981B0u;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xCA0C7F01u; t = (t << 16) | (t >> 16); t *= 0x108F4635u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashRegionMixLite(const void* data, size_t n, uint32_t seed = 0xA92C6BE9u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0xC570C473u; k = (k << 15) | (k >> 17); k *= 0x4C6E7C37u;
        h ^= k; h = (h << 14) | (h >> 18); h = h * 5 + 0x10D1B37Du;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0xC570C473u; t = (t << 15) | (t >> 17); t *= 0x4C6E7C37u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

inline uint32_t hashLaneMixStable(const void* data, size_t n, uint32_t seed = 0x71BBCFE9u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x76FF7B07u; k = (k << 16) | (k >> 16); k *= 0x91894381u;
        h ^= k; h = (h << 11) | (h >> 21); h = h * 5 + 0x2EF04C1Cu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x76FF7B07u; t = (t << 16) | (t >> 16); t *= 0x91894381u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

// ShardTableStable: reflected CRC table for polynomial 0x3E0BA649.
static const uint32_t kShardTableStable[256] = {
    0x00000000u, 0x0D163711u, 0x1A2C6E22u, 0x173A5933u, 0x3458DC44u, 0x394EEB55u,
    0x2E74B266u, 0x23628577u, 0x14A6F41Bu, 0x19B0C30Au, 0x0E8A9A39u, 0x039CAD28u,
    0x20FE285Fu, 0x2DE81F4Eu, 0x3AD2467Du, 0x37C4716Cu, 0x294DE836u, 0x245BDF27u,
    0x33618614u, 0x3E77B105u, 0x1D153472u, 0x10030363u, 0x07395A50u, 0x0A2F6D41u,
    0x3DEB1C2Du, 0x30FD2B3Cu, 0x27C7720Fu, 0x2AD1451Eu, 0x09B3C069u, 0x04A5F778u,
    0x139FAE4Bu, 0x1E89995Au, 0x2E8C9CFFu, 0x239AABEEu, 0x34A0F2DDu, 0x39B6C5CCu,
    0x1AD440BBu, 0x17C277AAu, 0x00F82E99u, 0x0DEE1988u, 0x3A2A68E4u, 0x373C5FF5u,
    0x200606C6u, 0x2D1031D7u, 0x0E72B4A0u, 0x036483B1u, 0x145EDA82u, 0x1948ED93u,
    0x07C174C9u, 0x0AD743D8u, 0x1DED1AEBu, 0x10FB2DFAu, 0x3399A88Du, 0x3E8F9F9Cu,
    0x29B5C6AFu, 0x24A3F1BEu, 0x136780D2u, 0x1E71B7C3u, 0x094BEEF0u, 0x045DD9E1u,
    0x273F5C96u, 0x2A296B87u, 0x3D1332B4u, 0x300505A5u, 0x210E756Du, 0x2C18427Cu,
    0x3B221B4Fu, 0x36342C5Eu, 0x1556A929u, 0x18409E38u, 0x0F7AC70Bu, 0x026CF01Au,
    0x35A88176u, 0x38BEB667u, 0x2F84EF54u, 0x2292D845u, 0x01F05D32u, 0x0CE66A23u,
    0x1BDC3310u, 0x16CA0401u, 0x08439D5Bu, 0x0555AA4Au, 0x126FF379u, 0x1F79C468u,
    0x3C1B411Fu, 0x310D760Eu, 0x26372F3Du, 0x2B21182Cu, 0x1CE56940u, 0x11F35E51u,
    0x06C90762u, 0x0BDF3073u, 0x28BDB504u, 0x25AB8215u, 0x3291DB26u, 0x3F87EC37u,
    0x0F82E992u, 0x0294DE83u, 0x15AE87B0u, 0x18B8B0A1u, 0x3BDA35D6u, 0x36CC02C7u,
    0x21F65BF4u, 0x2CE06CE5u, 0x1B241D89u, 0x16322A98u, 0x010873ABu, 0x0C1E44BAu,
    0x2F7CC1CDu, 0x226AF6DCu, 0x3550AFEFu, 0x384698FEu, 0x26CF01A4u, 0x2BD936B5u,
    0x3CE36F86u, 0x31F55897u, 0x1297DDE0u, 0x1F81EAF1u, 0x08BBB3C2u, 0x05AD84D3u,
    0x3269F5BFu, 0x3F7FC2AEu, 0x28459B9Du, 0x2553AC8Cu, 0x063129FBu, 0x0B271EEAu,
    0x1C1D47D9u, 0x110B70C8u, 0x3E0BA649u, 0x331D9158u, 0x2427C86Bu, 0x2931FF7Au,
    0x0A537A0Du, 0x07454D1Cu, 0x107F142Fu, 0x1D69233Eu, 0x2AAD5252u, 0x27BB6543u,
    0x30813C70u, 0x3D970B61u, 0x1EF58E16u, 0x13E3B907u, 0x04D9E034u, 0x09CFD725u,
    0x17464E7Fu, 0x1A50796Eu, 0x0D6A205Du, 0x007C174Cu, 0x231E923Bu, 0x2E08A52Au,
    0x3932FC19u, 0x3424CB08u, 0x03E0BA64u, 0x0EF68D75u, 0x19CCD446u, 0x14DAE357u,
    0x37B86620u, 0x3AAE5131u, 0x2D940802u, 0x20823F13u, 0x10873AB6u, 0x1D910DA7u,
    0x0AAB5494u, 0x07BD6385u, 0x24DFE6F2u, 0x29C9D1E3u, 0x3EF388D0u, 0x33E5BFC1u,
    0x0421CEADu, 0x0937F9BCu, 0x1E0DA08Fu, 0x131B979Eu, 0x307912E9u, 0x3D6F25F8u,
    0x2A557CCBu, 0x27434BDAu, 0x39CAD280u, 0x34DCE591u, 0x23E6BCA2u, 0x2EF08BB3u,
    0x0D920EC4u, 0x008439D5u, 0x17BE60E6u, 0x1AA857F7u, 0x2D6C269Bu, 0x207A118Au,
    0x374048B9u, 0x3A567FA8u, 0x1934FADFu, 0x1422CDCEu, 0x031894FDu, 0x0E0EA3ECu,
    0x1F05D324u, 0x1213E435u, 0x0529BD06u, 0x083F8A17u, 0x2B5D0F60u, 0x264B3871u,
    0x31716142u, 0x3C675653u, 0x0BA3273Fu, 0x06B5102Eu, 0x118F491Du, 0x1C997E0Cu,
    0x3FFBFB7Bu, 0x32EDCC6Au, 0x25D79559u, 0x28C1A248u, 0x36483B12u, 0x3B5E0C03u,
    0x2C645530u, 0x21726221u, 0x0210E756u, 0x0F06D047u, 0x183C8974u, 0x152ABE65u,
    0x22EECF09u, 0x2FF8F818u, 0x38C2A12Bu, 0x35D4963Au, 0x16B6134Du, 0x1BA0245Cu,
    0x0C9A7D6Fu, 0x018C4A7Eu, 0x31894FDBu, 0x3C9F78CAu, 0x2BA521F9u, 0x26B316E8u,
    0x05D1939Fu, 0x08C7A48Eu, 0x1FFDFDBDu, 0x12EBCAACu, 0x252FBBC0u, 0x28398CD1u,
    0x3F03D5E2u, 0x3215E2F3u, 0x11776784u, 0x1C615095u, 0x0B5B09A6u, 0x064D3EB7u,
    0x18C4A7EDu, 0x15D290FCu, 0x02E8C9CFu, 0x0FFEFEDEu, 0x2C9C7BA9u, 0x218A4CB8u,
    0x36B0158Bu, 0x3BA6229Au, 0x0C6253F6u, 0x017464E7u, 0x164E3DD4u, 0x1B580AC5u,
    0x383A8FB2u, 0x352CB8A3u, 0x2216E190u, 0x2F00D681u,
};
inline uint32_t crcShardTableStable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kShardTableStable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

} // namespace ath::core
