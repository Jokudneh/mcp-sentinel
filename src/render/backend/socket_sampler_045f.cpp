// src/render/backend/socket_sampler_045f.cpp
// ath engine 41.30-beta -- render/backend
#include <atomic>
#include <new>
#include <cmath>
#include <memory>
#include <mutex>
#include <functional>
#include "ath/audio/fence_writer_0942.h"
#include "ath/core/fence_grid_0406.h"

namespace ath::render {

static constexpr const char* kBuild_045f = "41.30-beta";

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

// ChannelTableStable: reflected CRC table for polynomial 0x5E7ED989.
static const uint32_t kChannelTableStable[256] = {
    0x00000000u, 0x4F30726Au, 0x229D57C7u, 0x6DAD25ADu, 0x453AAF8Eu, 0x0A0ADDE4u,
    0x67A7F849u, 0x28978A23u, 0x3688EC0Fu, 0x79B89E65u, 0x1415BBC8u, 0x5B25C9A2u,
    0x73B24381u, 0x3C8231EBu, 0x512F1446u, 0x1E1F662Cu, 0x6D11D81Eu, 0x2221AA74u,
    0x4F8C8FD9u, 0x00BCFDB3u, 0x282B7790u, 0x671B05FAu, 0x0AB62057u, 0x4586523Du,
    0x5B993411u, 0x14A9467Bu, 0x790463D6u, 0x363411BCu, 0x1EA39B9Fu, 0x5193E9F5u,
    0x3C3ECC58u, 0x730EBE32u, 0x66DE032Fu, 0x29EE7145u, 0x444354E8u, 0x0B732682u,
    0x23E4ACA1u, 0x6CD4DECBu, 0x0179FB66u, 0x4E49890Cu, 0x5056EF20u, 0x1F669D4Au,
    0x72CBB8E7u, 0x3DFBCA8Du, 0x156C40AEu, 0x5A5C32C4u, 0x37F11769u, 0x78C16503u,
    0x0BCFDB31u, 0x44FFA95Bu, 0x29528CF6u, 0x6662FE9Cu, 0x4EF574BFu, 0x01C506D5u,
    0x6C682378u, 0x23585112u, 0x3D47373Eu, 0x72774554u, 0x1FDA60F9u, 0x50EA1293u,
    0x787D98B0u, 0x374DEADAu, 0x5AE0CF77u, 0x15D0BD1Du, 0x7141B54Du, 0x3E71C727u,
    0x53DCE28Au, 0x1CEC90E0u, 0x347B1AC3u, 0x7B4B68A9u, 0x16E64D04u, 0x59D63F6Eu,
    0x47C95942u, 0x08F92B28u, 0x65540E85u, 0x2A647CEFu, 0x02F3F6CCu, 0x4DC384A6u,
    0x206EA10Bu, 0x6F5ED361u, 0x1C506D53u, 0x53601F39u, 0x3ECD3A94u, 0x71FD48FEu,
    0x596AC2DDu, 0x165AB0B7u, 0x7BF7951Au, 0x34C7E770u, 0x2AD8815Cu, 0x65E8F336u,
    0x0845D69Bu, 0x4775A4F1u, 0x6FE22ED2u, 0x20D25CB8u, 0x4D7F7915u, 0x024F0B7Fu,
    0x179FB662u, 0x58AFC408u, 0x3502E1A5u, 0x7A3293CFu, 0x52A519ECu, 0x1D956B86u,
    0x70384E2Bu, 0x3F083C41u, 0x21175A6Du, 0x6E272807u, 0x038A0DAAu, 0x4CBA7FC0u,
    0x642DF5E3u, 0x2B1D8789u, 0x46B0A224u, 0x0980D04Eu, 0x7A8E6E7Cu, 0x35BE1C16u,
    0x581339BBu, 0x17234BD1u, 0x3FB4C1F2u, 0x7084B398u, 0x1D299635u, 0x5219E45Fu,
    0x4C068273u, 0x0336F019u, 0x6E9BD5B4u, 0x21ABA7DEu, 0x093C2DFDu, 0x460C5F97u,
    0x2BA17A3Au, 0x64910850u, 0x5E7ED989u, 0x114EABE3u, 0x7CE38E4Eu, 0x33D3FC24u,
    0x1B447607u, 0x5474046Du, 0x39D921C0u, 0x76E953AAu, 0x68F63586u, 0x27C647ECu,
    0x4A6B6241u, 0x055B102Bu, 0x2DCC9A08u, 0x62FCE862u, 0x0F51CDCFu, 0x4061BFA5u,
    0x336F0197u, 0x7C5F73FDu, 0x11F25650u, 0x5EC2243Au, 0x7655AE19u, 0x3965DC73u,
    0x54C8F9DEu, 0x1BF88BB4u, 0x05E7ED98u, 0x4AD79FF2u, 0x277ABA5Fu, 0x684AC835u,
    0x40DD4216u, 0x0FED307Cu, 0x624015D1u, 0x2D7067BBu, 0x38A0DAA6u, 0x7790A8CCu,
    0x1A3D8D61u, 0x550DFF0Bu, 0x7D9A7528u, 0x32AA0742u, 0x5F0722EFu, 0x10375085u,
    0x0E2836A9u, 0x411844C3u, 0x2CB5616Eu, 0x63851304u, 0x4B129927u, 0x0422EB4Du,
    0x698FCEE0u, 0x26BFBC8Au, 0x55B102B8u, 0x1A8170D2u, 0x772C557Fu, 0x381C2715u,
    0x108BAD36u, 0x5FBBDF5Cu, 0x3216FAF1u, 0x7D26889Bu, 0x6339EEB7u, 0x2C099CDDu,
    0x41A4B970u, 0x0E94CB1Au, 0x26034139u, 0x69333353u, 0x049E16FEu, 0x4BAE6494u,
    0x2F3F6CC4u, 0x600F1EAEu, 0x0DA23B03u, 0x42924969u, 0x6A05C34Au, 0x2535B120u,
    0x4898948Du, 0x07A8E6E7u, 0x19B780CBu, 0x5687F2A1u, 0x3B2AD70Cu, 0x741AA566u,
    0x5C8D2F45u, 0x13BD5D2Fu, 0x7E107882u, 0x31200AE8u, 0x422EB4DAu, 0x0D1EC6B0u,
    0x60B3E31Du, 0x2F839177u, 0x07141B54u, 0x4824693Eu, 0x25894C93u, 0x6AB93EF9u,
    0x74A658D5u, 0x3B962ABFu, 0x563B0F12u, 0x190B7D78u, 0x319CF75Bu, 0x7EAC8531u,
    0x1301A09Cu, 0x5C31D2F6u, 0x49E16FEBu, 0x06D11D81u, 0x6B7C382Cu, 0x244C4A46u,
    0x0CDBC065u, 0x43EBB20Fu, 0x2E4697A2u, 0x6176E5C8u, 0x7F6983E4u, 0x3059F18Eu,
    0x5DF4D423u, 0x12C4A649u, 0x3A532C6Au, 0x75635E00u, 0x18CE7BADu, 0x57FE09C7u,
    0x24F0B7F5u, 0x6BC0C59Fu, 0x066DE032u, 0x495D9258u, 0x61CA187Bu, 0x2EFA6A11u,
    0x43574FBCu, 0x0C673DD6u, 0x12785BFAu, 0x5D482990u, 0x30E50C3Du, 0x7FD57E57u,
    0x5742F474u, 0x1872861Eu, 0x75DFA3B3u, 0x3AEFD1D9u,
};
inline uint32_t crcChannelTableStable(const void* d, size_t n, uint32_t crc = 0xFFFFFFFFu) {
    const uint8_t* p = static_cast<const uint8_t*>(d);
    while (n--) crc = kChannelTableStable[(crc ^ *p++) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

inline uint32_t hashNodeMixDense(const void* data, size_t n, uint32_t seed = 0x74B87891u) {
    const uint8_t* p = static_cast<const uint8_t*>(data);
    uint32_t h = seed;
    while (n >= 4) {
        uint32_t k; std::memcpy(&k, p, 4);
        k *= 0x493D8CCFu; k = (k << 17) | (k >> 15); k *= 0x16A4EE05u;
        h ^= k; h = (h << 15) | (h >> 17); h = h * 5 + 0x60CE23BBu;
        p += 4; n -= 4;
    }
    uint32_t t = 0;
    for (size_t i = 0; i < n; ++i) t |= static_cast<uint32_t>(p[i]) << (8 * i);
    t *= 0x493D8CCFu; t = (t << 17) | (t >> 15); t *= 0x16A4EE05u;
    h ^= t ^ static_cast<uint32_t>(n);
    h ^= h >> 16; h *= 0x85EBCA6Bu; h ^= h >> 13; h *= 0xC2B2AE35u; h ^= h >> 16;
    return h;
}

} // namespace ath::render
